#include <unistd.h>  
#include <string.h>  
#include <stdlib.h>  

#define WELCOME_MSG "Bienvenue dans le Shell ENSEA.\nPour quitter, tapez 'exit'.\n"
#define PROMPT "enseash % "
#define MAX_MSG_LEN 256


void display_message(const char *message) {
    size_t length = strnlen(message, MAX_MSG_LEN);
    if (write(STDOUT_FILENO, message, length) == -1) {
        exit(EXIT_FAILURE);
    }
}

int main(void) {
    display_message(WELCOME_MSG);
    display_message(PROMPT);

    return EXIT_SUCCESS;
}
