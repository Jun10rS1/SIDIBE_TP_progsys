#include <stdio.h>     // for perror()
#include <stdlib.h>    // for EXIT_SUCCESS, EXIT_FAILURE, exit()
#include <string.h>    // for strnlen(), strncmp()
#include <sys/types.h> // for pid_t, ssize_t
#include <sys/wait.h>  // for wait()
#include <unistd.h>    // for read(), write(), fork(), execlp(), STDIN_FILENO, STDOUT_FILENO

#define WELCOME_MSG "Bienvenue dans le Shell ENSEA.\nPour quitter, tapez 'exit'.\n"
#define PROMPT "enseash % "
#define BYE_MSG "see you soon \n"
#define EXIT_CMD "exit"
#define MAX_MSG_LEN 256
#define MAX_CMD_LEN 256


void display_message(const char *message) {
    size_t length = strnlen(message, MAX_MSG_LEN);
    if (write(STDOUT_FILENO, message, length) == -1) {
        perror("write");
        exit(EXIT_FAILURE);
    }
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
        return 1; 
    }
    if (strncmp(command, EXIT_CMD, MAX_CMD_LEN) == 0) {
        return 1; 
    }
    return 0;
}


void execute_command(const char *command) {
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

    while (1) {
        display_message(PROMPT);

        ssize_t bytes_read = read_command(command, MAX_CMD_LEN);

        if (is_exit_command(command, bytes_read)) {
            display_message(BYE_MSG);
            break;
        }


        if (command[0] == '\0') {
            continue;
        }

        execute_command(command);
    }

    return EXIT_SUCCESS;
}

