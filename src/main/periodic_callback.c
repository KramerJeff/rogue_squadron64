// A timer-driven callback thread: installPeriodicCallback (called by mainBootstrapWorker with the boot config's
// periodicCallback and its period in ms) starts periodicCallbackWorker, which runs the callback each time the
// OSTimer fires. State: struct PeriodicCallbackState gPeriodicCallbackState.
#include "common.h"
#include "PR/os.h"

/*
 * This file's state, 0x801128E0 to 0x80112AE0. installPeriodicCallback reaches the timer from the queue's
 * address (queue - 0x20), so the target treats them as parts of one object.
 */
struct PeriodicCallbackState {
    /* 0x000 */ void (*callback)(void);
    /* 0x004 */ u8 *stack;
    /* 0x008 */ u32 period;
    /* 0x010 */ OSTimer timer;
    /* 0x030 */ OSMesgQueue queue;
    /* 0x048 */ OSMesg messages[2];
    /* 0x050 */ OSThread thread;
}; // size 0x200

extern struct PeriodicCallbackState gPeriodicCallbackState;
void *rs_malloc(u32, u16);
void periodicCallbackWorker(void *unused);

void installPeriodicCallback(void (*cb)(void), s32 ms) {
    osCreateMesgQueue(&gPeriodicCallbackState.queue, gPeriodicCallbackState.messages, 2);
    gPeriodicCallbackState.stack = rs_malloc(0x2000, 0x80);
    osCreateThread(&gPeriodicCallbackState.thread, 0, periodicCallbackWorker, 0, gPeriodicCallbackState.stack + 0x400, 20);
    osStartThread(&gPeriodicCallbackState.thread);
    gPeriodicCallbackState.callback = cb;
    gPeriodicCallbackState.period = ms * 46875;
    osSetTimer(&gPeriodicCallbackState.timer, 0, gPeriodicCallbackState.period, &gPeriodicCallbackState.queue, 0);
}

void osYieldThread(void);

void periodicCallbackWorker(void *unused UNUSED) {
    OSMesgQueue *queue = &gPeriodicCallbackState.queue;

    while (1) {
        osRecvMesg(queue, NULL, 1);
        osYieldThread();
        gPeriodicCallbackState.callback();
    }
}

INCLUDE_ASM("asm/nonmatchings/main/periodic_callback", fake_func_800074D8);
