#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>

#define MAX_INPUT 1024
#define MAX_ARGS 64

int main() {
    char input[MAX_INPUT];
    char *argv[MAX_ARGS];

    while (1) {
        printf("my shell> ");
        fflush(stdout);

        // Read command from user
        if (!fgets(input, sizeof(input), stdin)) {
            break; // EOF (Ctrl+D)
        }

        // Remove newline at the end
        input[strcspn(input, "\n")] = '\0';

        // Exit command
        if (strcmp(input, "exit") == 0) {
            printf("Exiting shell...\n");
            break;
        }

        // Split input into tokens (arguments)
        int argc = 0;
        char *token = strtok(input, " ");
        while (token != NULL && argc < MAX_ARGS - 1) {
            argv[argc++] = token;
            token = strtok(NULL, " ");
        }
        argv[argc] = NULL; // Null terminate for execvp()

        // Skip empty command
        if (argc == 0)
            continue;

        // Create a child process
        pid_t pid = fork();

        if (pid == 0) {
            // Child process: execute command
            execvp(argv[0], argv);
            perror("exec failed");  // only reached if exec fails
            exit(EXIT_FAILURE);
        } else if (pid > 0) {
            // Parent process: wait for the child to finish
            wait(NULL);
        } else {
            // Fork failed
            perror("fork failed");
        }
    }

    return 0;
}
