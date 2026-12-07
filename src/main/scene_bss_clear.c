#include "common.h"

#include "main/main_heap.h"
#include "main/scene_bss_clear.h"
#include "main/bss_8010D200.h"

extern u8 D_800B1EF0[];
extern u8 D_800D03E0[];


void clearSceneBssRegion(u8 arg0) {
    u8 *start = NULL;
    s32 size = 0;

    if (arg0 == 2) {
        start = D_800B1EF0;
        size = (u8 *)D_main_bss_8010D200 - start;
    } else if (arg0 == 1) {
        start = D_800D03E0;
        size = (u8 *)D_main_bss_8010D200 - start;
    }
    queueDeferredClearRequest((struct heapBlockHeader *)start, size);
}

void clearDeferredClearRequest(void) {
    queueDeferredClearRequest(NULL, 0);
}

INCLUDE_ASM("asm/nonmatchings/main/scene_bss_clear", fake_func_8003DF98);
