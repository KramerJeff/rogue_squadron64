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

extern struct PeriodicCallbackState D_main_bss_801128E0;
void *rs_malloc(u32, u16);
void periodicCallbackWorker(void *arg0);

void installPeriodicCallback(void (*cb)(void), s32 ms) {
    osCreateMesgQueue(&D_main_bss_801128E0.queue, D_main_bss_801128E0.messages, 2);
    D_main_bss_801128E0.stack = rs_malloc(0x2000, 0x80);
    osCreateThread(&D_main_bss_801128E0.thread, 0, periodicCallbackWorker, 0, D_main_bss_801128E0.stack + 0x400, 20);
    osStartThread(&D_main_bss_801128E0.thread);
    D_main_bss_801128E0.callback = cb;
    D_main_bss_801128E0.period = ms * 46875;
    osSetTimer(&D_main_bss_801128E0.timer, 0, D_main_bss_801128E0.period, &D_main_bss_801128E0.queue, 0);
}

void osYieldThread(void);

void periodicCallbackWorker(void *arg0) {
    OSMesgQueue *queue = &D_main_bss_801128E0.queue;

    while (1) {
        osRecvMesg(queue, NULL, 1);
        osYieldThread();
        D_main_bss_801128E0.callback();
    }
}

INCLUDE_ASM("asm/nonmatchings/main/periodic_callback", fake_func_800074D8);
