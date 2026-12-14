#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>

#include "rs64_native.h"

static pthread_mutex_t exit_lock = PTHREAD_MUTEX_INITIALIZER;

void rs64_exit(int code) {
    pthread_mutex_lock(&exit_lock);
    fflush(NULL);
    exit(code);
}
