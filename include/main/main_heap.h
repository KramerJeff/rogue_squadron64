#ifndef MAIN_MAIN_HEAP_H
#define MAIN_MAIN_HEAP_H

#include "PR/ultratypes.h"
#include "PR/os.h"

struct HeapFixedRegion {
    u32 dataAddress; /* 0x0 */
    u32 dataSize;    /* 0x4 */
}; // size 0x8

struct heapBlockHeader {
    u16 state;  /* 0x00: bits 1 free, 2 allocated, 4 fixed, 8 end sentinel */
    u16 flags;  /* 0x02 */
    u32 size;   /* 0x04 */
    u32 pad[2]; /* 0x08 */
}; // size 0x10;

s32   setOverlayGapHeap(struct heapBlockHeader*, s32);
void  discardFramebufferHeap(void);
void  ensureFramebufferHeap(void);
u32   getTotalFreeHeapSize(void);
u32   findLargestFreeHeapChunk(void);
void *rs_malloc(u32, u16);
void  rs_free(void*);
void buildHeapFreeList(struct heapBlockHeader**, u32, struct HeapFixedRegion*, struct heapBlockHeader*, struct heapBlockHeader*, u8);

void initMainHeap(u32, struct HeapFixedRegion *, struct heapBlockHeader *, struct heapBlockHeader *);
void rebuildMainHeap(u32, struct HeapFixedRegion *, struct heapBlockHeader *, struct heapBlockHeader *);

#endif
