#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#include "rs64_native.h"

static int out_fd;
static pthread_barrier_t gate;

static void slow_handler(void) {
    struct timespec t = {0, 200 * 1000 * 1000};
    if (write(out_fd, "x", 1) != 1) {
        _exit(9);
    }
    nanosleep(&t, NULL);
}

static void *second_exit(void *unused) {
    struct timespec t = {0, 50 * 1000 * 1000};
    pthread_barrier_wait(&gate);
    nanosleep(&t, NULL);
    rs64_exit(7);
    return NULL;
}

int main(void) {
    int fds[2];
    pid_t pid;
    int status;
    char got[16];
    ssize_t n;
    size_t total = 0;

    if (pipe(fds) != 0) {
        return 1;
    }
    pid = fork();
    if (pid == 0) {
        pthread_t t;
        close(fds[0]);
        out_fd = fds[1];
        atexit(slow_handler);
        pthread_barrier_init(&gate, NULL, 2);
        pthread_create(&t, NULL, second_exit, NULL);
        pthread_barrier_wait(&gate);
        rs64_exit(5);
    }
    close(fds[1]);
    while ((n = read(fds[0], got + total, sizeof(got) - total)) > 0) {
        total += (size_t)n;
    }
    waitpid(pid, &status, 0);
    if (total != 1 || !WIFEXITED(status) || WEXITSTATUS(status) != 5) {
        fprintf(stderr, "FAIL two threads exiting: handlers ran %zu times, status 0x%x\n", total, status);
        return 1;
    }
    return 0;
}
