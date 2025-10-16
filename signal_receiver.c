#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>
#include <sys/wait.h>

volatile sig_atomic_t stop_flag = 0;
volatile sig_atomic_t restart_flag = 0;
pid_t child_pid = -1;

/* Child signal handler to exit cleanly */
void handle_child_term(int sig) {
    printf("Child [%d] exiting due to SIGTERM\n", getpid());
    _exit(0);
}

/* Controller signal handlers */
void handle_sigterm(int sig) { stop_flag = 1; }
void handle_sighup(int sig)  { restart_flag = 1; }

/* Spawn worker child process */
void spawn_child() {
    pid_t pid = fork();
    if (pid == 0) {
        // Child process: install SIGTERM handler
        struct sigaction sa;
        sa.sa_handler = handle_child_term;
        sigemptyset(&sa.sa_mask);
        sa.sa_flags = 0;
        sigaction(SIGTERM, &sa, NULL);

        // Worker loop
        while (1) {
            printf("Child [%d] working...\n", getpid());
            sleep(1);
        }
    } else if (pid > 0) {
        child_pid = pid;
        printf("Spawned child PID: %d\n", pid);
    } else {
        perror("fork");
        exit(1);
    }
}

/* Stop worker child */
void stop_child() {
    if (child_pid > 0) {
        printf("Stopping child %d...\n", child_pid);
        kill(child_pid, SIGTERM);
        waitpid(child_pid, NULL, 0);
        child_pid = -1;
    }
}

int main() {
    printf("Controller PID: %d\n", getpid());

    struct sigaction sa_term, sa_hup;

    sa_term.sa_handler = handle_sigterm;
    sigemptyset(&sa_term.sa_mask);
    sa_term.sa_flags = 0;
    sigaction(SIGTERM, &sa_term, NULL);

    sa_hup.sa_handler = handle_sighup;
    sigemptyset(&sa_hup.sa_mask);
    sa_hup.sa_flags = 0;
    sigaction(SIGHUP, &sa_hup, NULL);

    spawn_child();

    while (1) {
        if (stop_flag) {
            stop_child();
            printf("Controller exiting.\n");
            break;
        }

        if (restart_flag) {
            printf("Restarting worker...\n");
            stop_child();
            spawn_child();
            restart_flag = 0;
        }

        pause();  // wait for signal
    }

    return 0;
}

