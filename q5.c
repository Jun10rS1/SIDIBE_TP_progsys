#define _POSIX_C_SOURCE 200809L // for clock_gettime(), CLOCK_MONOTONIC, strnlen()

#include <stdio.h>     // for perror(), snprintf()
#include <stdlib.h>    // for EXIT_SUCCESS, EXIT_FAILURE, exit()
#include <string.h>    // for strnlen(), strncmp()
#include <sys/types.h> // for pid_t, ssize_t
#include <sys/wait.h>  // for wait(), WIFEXITED, WEXITSTATUS, WIFSIGNALED, WTERMSIG
#include <time.h>      // for clock_gettime(), struct timespec, CLOCK_MONOTONIC
#include <unistd.h>    // for read(), write(), fork(), execlp(), STDIN_FILENO, STDOUT_FILENO

#define WELCOME_MSG "Bienvenue dans le Shell ENSEA.\nPour quitter, tapez 'exit'.\n"
#define BASE_PROMPT "enseash % "
#define EXIT_PROMPT_FMT "enseash [exit:%d|%ldms] %% "
#define SIGN_PROMPT_FMT "enseash [sign:%d|%ldms] %% "
#define BYE_MSG "see you soon \n"
#define EXIT_CMD "exit"

#define MAX_MSG_LEN 256
#define MAX_CMD_LEN 256
#define MAX_PROMPT_LEN 64

#define MS_PER_SEC 1000L
#define NS_PER_MS 1000000L


void display_message(const char *message) {
    size_t length = strnlen(message, MAX_MSG_LEN);
    if (write(STDOUT_FILENO, message, length) == -1) {
        perror("write");
        exit(EXIT_FAILURE);
    }
}


void display_prompt(int has_status, int status, long elapsed_ms) {
    if (!has_status) {
        display_message(BASE_PROMPT);
        return;
    }

    char prompt_buf[MAX_PROMPT_LEN];

    if (WIFEXITED(status)) {
        snprintf(prompt_buf, MAX_PROMPT_LEN, EXIT_PROMPT_FMT, WEXITSTATUS(status), elapsed_ms);
    } else if (WIFSIGNALED(status)) {
        snprintf(prompt_buf, MAX_PROMPT_LEN, SIGN_PROMPT_FMT, WTERMSIG(status), elapsed_ms);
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
        return 1; 
    }
    if (strncmp(command, EXIT_CMD, MAX_CMD_LEN) == 0) {
        return 1; 
    }
    return 0;
}

/*
on fait la difference en sec complete et celle en nanoseconde et on les somme
*/
long compute_elapsed_ms(struct timespec start, struct timespec end) {
    long sec_diff = end.tv_sec - start.tv_sec;
    long nsec_diff = end.tv_nsec - start.tv_nsec;
    return (sec_diff * MS_PER_SEC) + (nsec_diff / NS_PER_MS);
}


void execute_command(const char *command, int *status, long *elapsed_ms) {
    struct timespec start_time;
    struct timespec end_time;

/*
on lance notre start time avant notre fork 
*/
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
        execlp(command, command, (char *)NULL);
        perror("execlp");
        exit(EXIT_FAILURE);
    } else {
        if (wait(status) == -1) {
            perror("wait");
            exit(EXIT_FAILURE);
        }
/*
on lance notre stop time apres que notre parent est arrété le wait et on a le temps qu'a pris la commande en faisant la différence entre le debut et la fin  
*/
        if (clock_gettime(CLOCK_MONOTONIC, &end_time) == -1) {
            perror("clock_gettime");
            exit(EXIT_FAILURE);
        }

        *elapsed_ms = compute_elapsed_ms(start_time, end_time);
    }
}

int main(void) {
    char command[MAX_CMD_LEN];
    int last_status = 0;
    int has_status = 0;
    long last_elapsed_ms = 0;

    display_message(WELCOME_MSG);

    while (1) {
        display_prompt(has_status, last_status, last_elapsed_ms);

        ssize_t bytes_read = read_command(command, MAX_CMD_LEN);

        if (is_exit_command(command, bytes_read)) {
            display_message(BYE_MSG);
            break;
        }

        if (command[0] == '\0') {
            continue;
        }

        execute_command(command, &last_status, &last_elapsed_ms);
        has_status = 1;
    }

    return EXIT_SUCCESS;
}


