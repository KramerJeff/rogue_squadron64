#include "common.h"
#include "PR/os.h"

extern OSMesgQueue D_main_bss_80112910;
extern void (*D_main_bss_801128E0)(void);
extern u8 *D_main_bss_801128E4;
extern u32 D_main_bss_801128E8;
void *rs_malloc(u32, u16);
void periodicCallbackWorker(void *arg0);

void installPeriodicCallback(void (*cb)(void), s32 ms) {
    u8 *q = (u8 *)&D_main_bss_80112910;

    osCreateMesgQueue((OSMesgQueue *)q, (OSMesg *)(q + 0x18), 2);
    D_main_bss_801128E4 = rs_malloc(0x2000, 0x80);
    osCreateThread((OSThread *)(q + 0x20), 0, periodicCallbackWorker, 0, D_main_bss_801128E4 + 0x400, 20);
    osStartThread((OSThread *)(q + 0x20));
    D_main_bss_801128E0 = cb;
    D_main_bss_801128E8 = ms * 46875;
    osSetTimer((OSTimer *)(q - 0x20), 0, D_main_bss_801128E8, (OSMesgQueue *)q, 0);
}

void osYieldThread(void);

void periodicCallbackWorker(void *arg0) {
    OSMesgQueue *queue = &D_main_bss_80112910;

    while (1) {
        osRecvMesg(queue, NULL, 1);
        osYieldThread();
        D_main_bss_801128E0();
    }
}

INCLUDE_ASM("asm/nonmatchings/main/07F80", fake_func_800074D8);
