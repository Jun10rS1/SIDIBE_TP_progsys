#define _POSIX_C_SOURCE 200809L // for clock_gettime(), CLOCK_MONOTONIC, strnlen()

#include <stdio.h>     // for perror(), snprintf()
#include <stdlib.h>    // for EXIT_SUCCESS, EXIT_FAILURE, exit()
#include <string.h>    // for strnlen(), strncmp(), strtok()
#include <sys/types.h> // for pid_t, ssize_t
#include <sys/wait.h>  // for wait(), WIFEXITED, WEXITSTATUS, WIFSIGNALED, WTERMSIG
#include <time.h>      // for clock_gettime(), struct timespec, CLOCK_MONOTONIC
#include <unistd.h>    // for read(), write(), fork(), execvp(), STDIN_FILENO, STDOUT_FILENO

// Define messages, prompt formats, and buffer sizes as constants to avoid magic numbers
#define WELCOME_MSG "Bienvenue dans le Shell ENSEA.\nPour quitter, tapez 'exit'.\n"
#define BASE_PROMPT "enseash % "
#define EXIT_PROMPT_FMT "enseash [exit:%d|%ldms] %% "
#define SIGN_PROMPT_FMT "enseash [sign:%d|%ldms] %% "
#define BYE_MSG "Bye bye...\n"
#define EXIT_CMD "exit"
#define ARG_DELIMITERS " \t"

#define MAX_MSG_LEN 256
#define MAX_CMD_LEN 256
#define MAX_PROMPT_LEN 64
#define MAX_ARGS 64

// Time conversion constants
#define MS_PER_SEC 1000L
#define NS_PER_MS 1000000L

/**
 * Displays a message on standard output using the write() syscall.
 * Uses strnlen() to safely compute the string length instead of printf().
 */
void display_message(const char *message) {
    size_t length = strnlen(message, MAX_MSG_LEN);
    if (write(STDOUT_FILENO, message, length) == -1) {
        perror("write");
        exit(EXIT_FAILURE);
    }
}

/**
 * Formats and displays the shell prompt.
 * Includes the exit code or terminating signal and execution time (in ms)
 * of the previous command if available.
 */
void display_prompt(int has_status, int status, long elapsed_ms) {
    if (!has_status) {
        display_message(BASE_PROMPT);
        return;
    }

    char prompt_buf[MAX_PROMPT_LEN];

    // Inspect the status bitfield using sys/wait.h macros
    if (WIFEXITED(status)) {
        snprintf(prompt_buf, MAX_PROMPT_LEN, EXIT_PROMPT_FMT, WEXITSTATUS(status), elapsed_ms);
    } else if (WIFSIGNALED(status)) {
        snprintf(prompt_buf, MAX_PROMPT_LEN, SIGN_PROMPT_FMT, WTERMSIG(status), elapsed_ms);
    } else {
        snprintf(prompt_buf, MAX_PROMPT_LEN, "%s", BASE_PROMPT);
    }

    display_message(prompt_buf);
}

/**
 * Reads a command from standard input and removes the trailing newline character.
 * Returns the raw number of bytes read by read() (0 indicates EOF / Ctrl+D).
 */
ssize_t read_command(char *buffer, size_t max_size) {
    // Keep one byte reserved for the null terminator '\0'
    ssize_t bytes_read = read(STDIN_FILENO, buffer, max_size - 1);
    if (bytes_read == -1) {
        perror("read");
        exit(EXIT_FAILURE);
    }
    if (bytes_read == 0) {
        return 0; // End of File (Ctrl+D)
    }

    // Replace trailing newline with '\0' to form a valid C string
    if (buffer[bytes_read - 1] == '\n') {
        buffer[bytes_read - 1] = '\0';
    } else {
        buffer[bytes_read] = '\0';
    }

    return bytes_read;
}

/**
 * Splits the input command line into an array of arguments (argv) using spaces/tabs.
 * Each delimiter is replaced in-place by '\0' via strtok().
 * Returns the number of parsed arguments (argc).
 */
int parse_command(char *command, char *argv[], int max_args) {
    int argc = 0;
    char *token = strtok(command, ARG_DELIMITERS);

    // Reserve the last slot of argv for the NULL terminator
    while (token != NULL && argc < max_args - 1) {
        argv[argc] = token;
        argc++;
        token = strtok(NULL, ARG_DELIMITERS);
    }

    argv[argc] = NULL; // execvp() requires a NULL-terminated array
    return argc;
}

/**
 * Checks whether the user wants to exit the shell, either via Ctrl+D (EOF)
 * or by typing the built-in "exit" command.
 */
int is_exit_command(const char *first_arg, ssize_t bytes_read) {
    if (bytes_read == 0) {
        return 1; // Ctrl+D pressed
    }
    if (first_arg != NULL && strncmp(first_arg, EXIT_CMD, MAX_CMD_LEN) == 0) {
        return 1; // "exit" command typed
    }
    return 0;
}

/**
 * Computes the elapsed duration in milliseconds between two monotonic timestamps.
 */
long compute_elapsed_ms(struct timespec start, struct timespec end) {
    long sec_diff = end.tv_sec - start.tv_sec;
    long nsec_diff = end.tv_nsec - start.tv_nsec;
    return (sec_diff * MS_PER_SEC) + (nsec_diff / NS_PER_MS);
}

/**
 * Creates a child process to execute a command with its arguments using execvp(),
 * waits for its termination, and records both its status and execution time.
 */
void execute_command(char *argv[], int *status, long *elapsed_ms) {
    struct timespec start_time;
    struct timespec end_time;

    // Record start time using CLOCK_MONOTONIC to prevent system clock jumps
    if (clock_gettime(CLOCK_MONOTONIC, &start_time) == -1) {
        perror("clock_gettime");
        exit(EXIT_FAILURE);
    }

    pid_t pid = fork();
    if (pid == -1) {
        perror("fork");
        exit(EXIT_FAILURE);
    }

    if (pid == 0) {
        // Child process: execute the command with its full argument vector
        execvp(argv[0], argv);
        // Only reached if execvp() fails 
        perror("execvp");
        exit(EXIT_FAILURE);
    } else {
        // Parent process: wait for the child and measure total execution duration
        if (wait(status) == -1) {
            perror("wait");
            exit(EXIT_FAILURE);
        }

        if (clock_gettime(CLOCK_MONOTONIC, &end_time) == -1) {
            perror("clock_gettime");
            exit(EXIT_FAILURE);
        }

        *elapsed_ms = compute_elapsed_ms(start_time, end_time);
    }
}

int main(void) {
    char command[MAX_CMD_LEN];
    char *argv[MAX_ARGS];
    int last_status = 0;
    int has_status = 0;
    long last_elapsed_ms = 0;

    display_message(WELCOME_MSG);

    // Main REPL (Read-Eval-Print Loop)
    while (1) {
        display_prompt(has_status, last_status, last_elapsed_ms);

        ssize_t bytes_read = read_command(command, MAX_CMD_LEN);
        if (bytes_read == 0) {
            display_message(BYE_MSG);
            break;
        }


        int argc = parse_command(command, argv, MAX_ARGS);
        if (argc == 0) {
            continue; // Ignore empty lines or spaces-only input
        }

        // Handle shell exit directly in the parent process
        if (is_exit_command(argv[0], bytes_read)) {
            display_message(BYE_MSG);
            break;
        }

        execute_command(argv, &last_status, &last_elapsed_ms);
        has_status = 1;
    }

    return EXIT_SUCCESS;
}
