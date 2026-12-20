#include <pthread.h>
#include <stddef.h>

#include "rumble.h"

void (*rs64_rumble_sink)(int on);

static pthread_mutex_t rumble_lock = PTHREAD_MUTEX_INITIALIZER;
static int motor;
static int held;

void rs64_rumble_set(int on) {
    on = on != 0;
    pthread_mutex_lock(&rumble_lock);
    if (on != motor) {
        motor = on;
        if (!held && rs64_rumble_sink != NULL) {
            rs64_rumble_sink(on);
        }
    }
    pthread_mutex_unlock(&rumble_lock);
}

void rs64_rumble_pause(int paused) {
    paused = paused != 0;
    pthread_mutex_lock(&rumble_lock);
    if (paused != held) {
        held = paused;
        if (motor && rs64_rumble_sink != NULL) {
            rs64_rumble_sink(!paused);
        }
    }
    pthread_mutex_unlock(&rumble_lock);
}

static int device_on;

void rs64_rumble_route(int on, int (*pad)(int on), void (*device)(int on)) {
    if (pad(on) != 0 && on) {
        device(1);
        device_on = 1;
    } else if (device_on) {
        device(0);
        device_on = 0;
    }
}
