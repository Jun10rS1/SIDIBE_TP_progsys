#include <stdio.h>     // for perror()
#include <stdlib.h>    // for EXIT_SUCCESS, EXIT_FAILURE, exit()
#include <string.h>    // for strnlen(), strncmp()
#include <sys/types.h> // for pid_t, ssize_t
#include <sys/wait.h>  // for wait()
#include <unistd.h>    // for read(), write(), fork(), execlp(), STDIN_FILENO, STDOUT_FILENO

// Define messages, commands, and buffer sizes as constants to avoid magic numbers
#define WELCOME_MSG "Bienvenue dans le Shell ENSEA.\nPour quitter, tapez 'exit'.\n"
#define PROMPT "enseash % "
#define BYE_MSG "Bye bye...\n"
#define EXIT_CMD "exit"
#define MAX_MSG_LEN 256
#define MAX_CMD_LEN 256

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
 * Creates a child process to execute a simple command (no arguments)
 * and waits for its termination in the parent process to prevent zombies.
 */
void execute_command(const char *command) {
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
        // Parent process: wait for the child process to complete
        int status;
        if (wait(&status) == -1) {
            perror("wait");
            exit(EXIT_FAILURE);
        }
    }
}

int main(void) {
    char command[MAX_CMD_LEN];

    display_message(WELCOME_MSG);

    // Main REPL (Read-Eval-Print Loop)
    while (1) {
        display_message(PROMPT);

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

        execute_command(command);
    }

    return EXIT_SUCCESS;
}
