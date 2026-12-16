#include <stdio.h>     // for perror(), snprintf()
#include <stdlib.h>    // for EXIT_SUCCESS, EXIT_FAILURE, exit()
#include <string.h>    // for strnlen(), strncmp()
#include <sys/types.h> // for pid_t, ssize_t
#include <sys/wait.h>  // for wait(), WIFEXITED, WEXITSTATUS, WIFSIGNALED, WTERMSIG
#include <unistd.h>    // for read(), write(), fork(), execlp(), STDIN_FILENO, STDOUT_FILENO

// Define messages, prompt formats, and buffer sizes as constants to avoid magic numbers
#define WELCOME_MSG "Bienvenue dans le Shell ENSEA.\nPour quitter, tapez 'exit'.\n"
#define BASE_PROMPT "enseash % "
#define EXIT_PROMPT_FMT "enseash [exit:%d] %% "
#define SIGN_PROMPT_FMT "enseash [sign:%d] %% "
#define BYE_MSG "Bye bye...\n"
#define EXIT_CMD "exit"

#define MAX_MSG_LEN 256
#define MAX_CMD_LEN 256
#define MAX_PROMPT_LEN 64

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
 * Includes the exit code or terminating signal of the previous command if available.
 */
void display_prompt(int has_status, int status) {
    if (!has_status) {
        display_message(BASE_PROMPT);
        return;
    }

    char prompt_buf[MAX_PROMPT_LEN];

    // Inspect the status bitfield using sys/wait.h macros
    if (WIFEXITED(status)) {
        snprintf(prompt_buf, MAX_PROMPT_LEN, EXIT_PROMPT_FMT, WEXITSTATUS(status));
    } else if (WIFSIGNALED(status)) {
        snprintf(prompt_buf, MAX_PROMPT_LEN, SIGN_PROMPT_FMT, WTERMSIG(status));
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
 * Checks whether the user wants to exit the shell, either via Ctrl+D (EOF)
 * or by typing the built-in "exit" command.
 */
int is_exit_command(const char *command, ssize_t bytes_read) {
    if (bytes_read == 0) {
        return 1; // Ctrl+D pressed
    }
    if (strncmp(command, EXIT_CMD, MAX_CMD_LEN) == 0) {
        return 1; // "exit" command typed
    }
    return 0;
}

/**
 * Creates a child process to execute a simple command (no arguments),
 * waits for its termination, and stores its raw status in *status.
 */
void execute_command(const char *command, int *status) {
    pid_t pid = fork();
    if (pid == -1) {
        perror("fork");
        exit(EXIT_FAILURE);
    }

    if (pid == 0) {
        // Child process: replace current process image with the requested command
        execlp(command, command, (char *)NULL);
        // Only reached if execlp() fails (e.g., command not found)
        perror("execlp");
        exit(EXIT_FAILURE);
    } else {
        // Parent process: wait for the child and retrieve its termination status
        if (wait(status) == -1) {
            perror("wait");
            exit(EXIT_FAILURE);
        }
    }
}

int main(void) {
    char command[MAX_CMD_LEN];
    int last_status = 0;
    int has_status = 0; // Flag indicating whether at least one command has been executed

    display_message(WELCOME_MSG);

    // Main REPL (Read-Eval-Print Loop)
    while (1) {
        display_prompt(has_status, last_status);

        ssize_t bytes_read = read_command(command, MAX_CMD_LEN);

        // Handle shell exit directly in the parent process
        if (is_exit_command(command, bytes_read)) {
            display_message(BYE_MSG);
            break;
        }

        // Ignore empty lines when the user only presses Enter
        if (command[0] == '\0') {
            continue;
        }

        execute_command(command, &last_status);
        has_status = 1;
    }

    return EXIT_SUCCESS;
}
