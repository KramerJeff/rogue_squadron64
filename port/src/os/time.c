#include <time.h>

#include "os_internal.h"
#include <PR/os_time.h>

u64 osClockRate = 46875000;

static long long start_ns;

static long long now_ns(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (long long)ts.tv_sec * 1000000000LL + ts.tv_nsec;
}

OSTime osGetTime(void) {
    rs64_os_mark_progress();
    long long now = now_ns();
    if (start_ns == 0) {
        start_ns = now;
    }
    return (OSTime)(now - start_ns) * 3 / 64;
}

int osSetTimer(OSTimer *timer, OSTime countdown, OSTime interval, OSMesgQueue *mq, OSMesg msg) {
    rs64_unimplemented("osSetTimer");
    return -1;
}
