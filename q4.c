#include <stdio.h>     // for perror(), snprintf()
#include <stdlib.h>    // for EXIT_SUCCESS, EXIT_FAILURE, exit()
#include <string.h>    // for strnlen(), strncmp()
#include <sys/types.h> // for pid_t, ssize_t
#include <sys/wait.h>  // for wait(), WIFEXITED, WEXITSTATUS, WIFSIGNALED, WTERMSIG
#include <unistd.h>    // for read(), write(), fork(), execlp(), STDIN_FILENO, STDOUT_FILENO

#define WELCOME_MSG "Bienvenue dans le Shell ENSEA.\nPour quitter, tapez 'exit'.\n"
#define BASE_PROMPT "enseash % "
#define EXIT_PROMPT_FMT "enseash [exit:%d] %% "
#define SIGN_PROMPT_FMT "enseash [sign:%d] %% "
#define BYE_MSG "see you soon \n"
#define EXIT_CMD "exit"

#define MAX_MSG_LEN 256
#define MAX_CMD_LEN 256
#define MAX_PROMPT_LEN 64


void display_message(const char *message) {
    size_t length = strnlen(message, MAX_MSG_LEN);
    if (write(STDOUT_FILENO, message, length) == -1) {
        perror("write");
        exit(EXIT_FAILURE);
    }
}


void display_prompt(int has_status, int status) {
    if (!has_status) {
        display_message(BASE_PROMPT);
        return;
    }

    char prompt_buf[MAX_PROMPT_LEN];

    if (WIFEXITED(status)) {
        snprintf(prompt_buf, MAX_PROMPT_LEN, EXIT_PROMPT_FMT, WEXITSTATUS(status));
    } else if (WIFSIGNALED(status)) {
        snprintf(prompt_buf, MAX_PROMPT_LEN, SIGN_PROMPT_FMT, WTERMSIG(status));
    } else {
        snprintf(prompt_buf, MAX_PROMPT_LEN, "%s", BASE_PROMPT);
    }

    display_message(prompt_buf);
}

ssize_t read_command(char *buffer, size_t max_size) {
    ssize_t bytes_read = read(STDIN_FILENO, buffer, max_size - 1);
    if (bytes_read == -1) {
        perror("read");
        exit(EXIT_FAILURE);
    }
    if (bytes_read == 0) {
        return 0; 
    }

    if (buffer[bytes_read - 1] == '\n') {
        buffer[bytes_read - 1] = '\0';
    } else {
        buffer[bytes_read] = '\0';
    }

    return bytes_read;
}


int is_exit_command(const char *command, ssize_t bytes_read) {
    if (bytes_read == 0) {
        return 1; // Ctrl+D
    }
    if (strncmp(command, EXIT_CMD, MAX_CMD_LEN) == 0) {
        return 1; 
    }
    return 0;
}


void execute_command(const char *command, int *status) {
    pid_t pid = fork();
    if (pid == -1) {
        perror("fork");
        exit(EXIT_FAILURE);
    }

    if (pid == 0) {
        execlp(command, command, (char *)NULL);
        perror("execlp");
        exit(EXIT_FAILURE);
    } else {
        if (wait(status) == -1) {
            perror("wait");
            exit(EXIT_FAILURE);
        }
    }
}

int main(void) {
    char command[MAX_CMD_LEN];
    int last_status = 0;
    int has_status = 0;

    display_message(WELCOME_MSG);

    while (1) {
        display_prompt(has_status, last_status);

        ssize_t bytes_read = read_command(command, MAX_CMD_LEN);

        if (is_exit_command(command, bytes_read)) {
            display_message(BYE_MSG);
            break;
        }

        if (command[0] == '\0') {
            continue;
        }

        execute_command(command, &last_status);
        has_status = 1;
    }

    return EXIT_SUCCESS;
}
