#include <pthread.h>
#include <time.h>

#include "os_internal.h"
#include <PR/os_vi.h>

OSViMode osViModeTable[56];

static pthread_mutex_t vi_lock = PTHREAD_MUTEX_INITIALIZER;
static int started;
static OSMesgQueue *vi_mq;
static OSMesg vi_msg;
static u32 vi_retrace = 1;
static u32 swap_count;
static void *current_fb;
static OSViMode *current_mode;
static u8 black;

void (*rs64_vi_swap_hook)(void *frame_buffer);

static void *vi_main(void *p) {
    struct timespec next;
    unsigned long tick = 0;
    clock_gettime(CLOCK_MONOTONIC, &next);
    for (;;) {
        OSMesgQueue *mq;
        OSMesg msg;
        u32 retrace;
        next.tv_nsec += 1000000000L / 60;
        if (next.tv_nsec >= 1000000000L) {
            next.tv_nsec -= 1000000000L;
            next.tv_sec++;
        }
        clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &next, NULL);
        tick++;
        pthread_mutex_lock(&vi_lock);
        mq = vi_mq;
        msg = vi_msg;
        retrace = vi_retrace;
        pthread_mutex_unlock(&vi_lock);
        if (mq != NULL && retrace != 0 && tick % retrace == 0) {
            rs64_os_post_mesg(mq, msg, 0);
        }
    }
    return NULL;
}

void osCreateViManager(OSPri pri) {
    pthread_t t;
    pthread_mutex_lock(&vi_lock);
    if (!started) {
        started = 1;
        pthread_create(&t, NULL, vi_main, NULL);
        pthread_detach(t);
    }
    pthread_mutex_unlock(&vi_lock);
}

void osViSetEvent(OSMesgQueue *mq, OSMesg msg, u32 retraceCount) {
    pthread_mutex_lock(&vi_lock);
    vi_mq = mq;
    vi_msg = msg;
    vi_retrace = retraceCount;
    pthread_mutex_unlock(&vi_lock);
}

void osViSetMode(OSViMode *mode) {
    current_mode = mode;
    black = 0;
}

void osViBlack(u8 active) {
    black = active;
}

void osViSetSpecialFeatures(u32 func) {
}

void osViSwapBuffer(void *frameBufPtr) {
    rs64_os_mark_progress();
    pthread_mutex_lock(&vi_lock);
    current_fb = frameBufPtr;
    swap_count++;
    pthread_mutex_unlock(&vi_lock);
    if (rs64_vi_swap_hook != NULL) {
        rs64_vi_swap_hook(frameBufPtr);
    }
}

u32 osViGetCurrentField(void) {
    return 0;
}

u32 rs64_vi_swap_count(void) {
    u32 n;
    pthread_mutex_lock(&vi_lock);
    n = swap_count;
    pthread_mutex_unlock(&vi_lock);
    return n;
}

void *rs64_vi_current_fb(void) {
    void *fb;
    pthread_mutex_lock(&vi_lock);
    fb = current_fb;
    pthread_mutex_unlock(&vi_lock);
    return fb;
}
