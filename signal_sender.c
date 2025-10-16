#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>

int main(int argc, char *argv[]) {
    if (argc != 3) {
        fprintf(stderr, "Usage: %s <controller_pid> <signal>\n", argv[0]);
        fprintf(stderr, "Signals: HUP = restart, TERM = stop\n");
        return 1;
    }

    pid_t pid = atoi(argv[1]);
    int sig;

    if (strcmp(argv[2], "HUP") == 0)
        sig = SIGHUP;
    else if (strcmp(argv[2], "TERM") == 0)
        sig = SIGTERM;
    else {
        fprintf(stderr, "Unknown signal: %s\n", argv[2]);
        return 1;
    }

    if (kill(pid, sig) == -1) {
        perror("kill");
        return 1;
    }

    printf("Sent %s to PID %d\n", argv[2], pid);
    return 0;
}

