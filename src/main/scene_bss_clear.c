// Lends the vram between the loaded overlay's end and main BSS to the heap as gOverlayGapHeap (main_heap.c).
// addOverlayGapToHeap(1) is called by the menu overlay, (2) by the cinematic overlay; releaseOverlayGapHeap drops it.
#include "common.h"

#include "main/main_heap.h"
#include "main/scene_bss_clear.h"
#include "main/bss_8010D200.h"

extern u8 D_800B1EF0[];
extern u8 D_800D03E0[];


void addOverlayGapToHeap(u8 overlay) {
    u8 *start = NULL;
    s32 size = 0;

    if (overlay == 2) {
        start = D_800B1EF0;
        size = (u8 *)gBootHeapFixedRegion - start;
    } else if (overlay == 1) {
        start = D_800D03E0;
        size = (u8 *)gBootHeapFixedRegion - start;
    }
    setOverlayGapHeap((struct heapBlockHeader *)start, size);
}

void releaseOverlayGapHeap(void) {
    setOverlayGapHeap(NULL, 0);
}

INCLUDE_ASM("asm/nonmatchings/main/scene_bss_clear", fake_func_8003DF98);
