#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>
#include <sys/wait.h>

#define NUM_WORKERS 3

pid_t children[NUM_WORKERS];
int running = 1;
int restarting = 0;

// Example worker program (replace with real command)
const char *worker_cmd = "/bin/sleep";
const char *worker_arg = "1000";

// Spawn child processes
void spawn_children() {
    printf("Spawning %d workers...\n", NUM_WORKERS);
    for (int i = 0; i < NUM_WORKERS; i++) {
        pid_t pid = fork();
        if (pid < 0) {
            perror("fork failed");
            exit(1);
        } else if (pid == 0) {
            // Child process
            execl(worker_cmd, worker_cmd, worker_arg, NULL);
            perror("execl failed");
            exit(1);
        } else {
            // Parent stores child PID
            children[i] = pid;
            printf("Spawned worker PID %d\n", pid);
        }
    }
}

// Stop all children gracefully
void stop_children() {
    printf("Stopping all workers...\n");
    for (int i = 0; i < NUM_WORKERS; i++) {
        if (children[i] > 0) {
            kill(children[i], SIGTERM);
        }
    }
    for (int i = 0; i < NUM_WORKERS; i++) {
        if (children[i] > 0) {
            int status;
            waitpid(children[i], &status, 0);
            printf("Worker PID %d exited.\n", children[i]);
        }
    }
}

// Restart all children
void restart_children() {
    printf("Restarting workers...\n");
    stop_children();
    spawn_children();
}

// Signal handlers
void handle_sigterm(int signum) {
    printf("Received %s, shutting down...\n", strsignal(signum));
    running = 0;
    stop_children();
    exit(0);
}

void handle_sighup(int signum) {
    printf("Received SIGHUP, scheduling restart...\n");
    restarting = 1;
}

int main() {
    // Setup signal handlers
    signal(SIGTERM, handle_sigterm);
    signal(SIGINT, handle_sigterm);
    signal(SIGHUP, handle_sighup);

    spawn_children();
    printf("Job controller running. Send SIGHUP to restart or SIGTERM/SIGINT to stop.\n");

    while (running) {
        sleep(1);
        if (restarting) {
            restart_children();
            restarting = 0;
        }
    }

    return 0;
}
