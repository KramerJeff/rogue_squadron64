#include "common.h"
#include "PR/os.h"

INCLUDE_ASM("asm/nonmatchings/main/07F80", installPeriodicCallback);

extern OSMesgQueue D_main_bss_80112910;
extern void (*D_main_bss_801128E0)(void);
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
