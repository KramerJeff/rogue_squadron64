#include <pthread.h>
#include <time.h>

#include "os_internal.h"
#include <PR/os_vi.h>

static pthread_mutex_t vi_lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t vi_resumed = PTHREAD_COND_INITIALIZER;
static int paused;
static int started;
static int posting;
static OSMesgQueue *vi_mq;
static OSMesg vi_msg;
static u32 vi_retrace = 1;
static u32 swap_count;
static void *current_fb;
static OSViMode current_mode;
static int mode_set;
static u32 features;
static u8 black;

void (*rs64_vi_swap_hook)(void *frame_buffer);

static unsigned long tick;

void rs64_vi_retrace(void) {
    OSMesgQueue *mq;
    OSMesg msg;
    u32 retrace;
    pthread_mutex_lock(&vi_lock);
    if (paused) {
        pthread_mutex_unlock(&vi_lock);
        return;
    }
    tick++;
    mq = vi_mq;
    msg = vi_msg;
    retrace = vi_retrace;
    if (mq == NULL || retrace == 0 || tick % retrace != 0) {
        pthread_mutex_unlock(&vi_lock);
        return;
    }
    posting++;
    pthread_mutex_unlock(&vi_lock);
    rs64_os_post_retrace(mq, msg);
    pthread_mutex_lock(&vi_lock);
    posting--;
    pthread_cond_broadcast(&vi_resumed);
    pthread_mutex_unlock(&vi_lock);
}

void rs64_vi_pause(int on) {
    pthread_mutex_lock(&vi_lock);
    paused = on;
    pthread_cond_broadcast(&vi_resumed);
    while (on && posting > 0) {
        pthread_cond_wait(&vi_resumed, &vi_lock);
    }
    pthread_mutex_unlock(&vi_lock);
}

unsigned long rs64_vi_ticks(void) {
    unsigned long n;
    pthread_mutex_lock(&vi_lock);
    n = tick;
    pthread_mutex_unlock(&vi_lock);
    return n;
}

static void *vi_main(void *p) {
    struct timespec next;
    clock_gettime(CLOCK_MONOTONIC, &next);
    for (;;) {
        pthread_mutex_lock(&vi_lock);
        if (paused) {
            while (paused) {
                pthread_cond_wait(&vi_resumed, &vi_lock);
            }
            clock_gettime(CLOCK_MONOTONIC, &next);
        }
        pthread_mutex_unlock(&vi_lock);
        next.tv_nsec += 1000000000L / 60;
        if (next.tv_nsec >= 1000000000L) {
            next.tv_nsec -= 1000000000L;
            next.tv_sec++;
        }
        clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &next, NULL);
        rs64_vi_retrace();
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
    pthread_mutex_lock(&vi_lock);
    current_mode = *mode;
    mode_set = 1;
    features = 0;
    black = 0;
    pthread_mutex_unlock(&vi_lock);
}

void osViBlack(u8 active) {
    black = active;
}

void osViSetSpecialFeatures(u32 func) {
    static const u32 pairs[4][2] = {{OS_VI_GAMMA_ON, OS_VI_GAMMA_OFF},
                                    {OS_VI_GAMMA_DITHER_ON, OS_VI_GAMMA_DITHER_OFF},
                                    {OS_VI_DIVOT_ON, OS_VI_DIVOT_OFF},
                                    {OS_VI_DITHER_FILTER_ON, OS_VI_DITHER_FILTER_OFF}};
    int i;

    pthread_mutex_lock(&vi_lock);
    for (i = 0; i < 4; i++) {
        if (func & pairs[i][0]) {
            features = (features & ~pairs[i][1]) | pairs[i][0];
        }
        if (func & pairs[i][1]) {
            features = (features & ~pairs[i][0]) | pairs[i][1];
        }
    }
    pthread_mutex_unlock(&vi_lock);
}

int rs64_vi_mode(OSViMode *mode, u32 *special_features) {
    int set;

    pthread_mutex_lock(&vi_lock);
    set = mode_set;
    if (set) {
        *mode = current_mode;
    }
    *special_features = features;
    pthread_mutex_unlock(&vi_lock);
    return set;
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
