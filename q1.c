#include <stdio.h>  // for perror()
#include <stdlib.h> // for EXIT_SUCCESS, EXIT_FAILURE, exit()
#include <string.h> // for strnlen()
#include <unistd.h> // for write(), STDOUT_FILENO

// Define messages and maximum buffer size as constants to avoid magic numbers
#define WELCOME_MSG "Bienvenue dans le Shell ENSEA.\nPour quitter, tapez 'exit'.\n"
#define PROMPT "enseash % "
#define MAX_MSG_LEN 256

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

int main(void) {
    // Display the welcome message followed by the initial shell prompt
    display_message(WELCOME_MSG);
    display_message(PROMPT);

    return EXIT_SUCCESS;
}
