#include "common.h"
#include "game_config.h"
#include "main/bss_8010D200.h"

#include "PR/os.h"
#include "main/main_heap.h"
#include "main/video_scheduler.h"
#include "main/bss_801128E0.h"


OSMesgQueue D_main_8010FEE0;
OSMesg D_main_bss_8010FEF8;
struct heapBlockHeader *D_main_bss_8010FEFC;
struct heapBlockHeader *D_main_bss_8010FF00;
u32 bss_pad_02420;
struct D_main_bss_8010FF08_type *D_main_bss_8010FF08;
u32 D_main_bss_8010FF0C;
struct heapBlockHeader *D_main_bss_8010FF10;
struct heapBlockHeader *D_main_bss_8010FF14;
struct heapBlockHeader *D_main_bss_8010FF18;

s32 queueDeferredClearRequest(struct heapBlockHeader *arg0, s32 arg1) {
    if ((arg0 != 0) & (arg1 != 0)) {
        buildHeapFreeList(&D_main_bss_8010FF00, 0, NULL, arg0, (struct heapBlockHeader *)((u32)arg0 + arg1), 1);
    } else {
        D_main_bss_8010FF00 = NULL;
    }
    return 1;
}

void clearFrameReadyFlag(void) {
    D_main_bss_8010FEFC = NULL;
}

void ensureHeapInitialized(void) {
    struct heapBlockHeader *base;
    struct D_main_bss_8010FF08_type region;

    if (D_main_bss_8010FEFC == NULL && D_main_bss_8011A870.sched.unk0 == 0 && !(D_main_bss_8010FCB0->unk2C.unk18 & 0x80)) {
        base = (struct heapBlockHeader *)acquireFreeBufferSlot();
        if (D_main_bss_8010FCB0->unk2C.unk18 & 0x200) {
            buildHeapFreeList(&D_main_bss_8010FEFC, 0, NULL, base, (struct heapBlockHeader *)((u32)base + computeFramebufferByteSize()), 1);
        } else {
            u32 *end; // matching artifact: reading the global directly changes the code

            region.dataAddress = (u32)base + computeFramebufferByteSize();
            end = (u32 *)&D_main_bss_801163D8[3];
            region.dataSize = *end - region.dataAddress;
            if (region.dataSize == 0) {
                buildHeapFreeList(&D_main_bss_8010FEFC, 0, NULL, base, (struct heapBlockHeader *)((u32)base + computeFramebufferByteSize()), 1);
            } else {
                buildHeapFreeList(&D_main_bss_8010FEFC, 1, &region, base, (struct heapBlockHeader *)(*end + computeFramebufferByteSize()), 1);
            }
        }
    }
}

u32 getTotalFreeHeapSize(void) {
    u32 var_a1;
    struct heapBlockHeader *var_a0;
    u32 var_a2;

    var_a0 = D_main_bss_8010FF18;
    var_a1 = 0;
    var_a2 = 0;
    while ((var_a2 < 2) & (var_a0 != NULL)) {
        while (!(var_a0->unk00 & 8)) {
            if (var_a0->unk00 & 1) var_a1 += var_a0->size;
            var_a0 = (struct heapBlockHeader*)((u32)var_a0 + var_a0->size + sizeof(struct heapBlockHeader));
        }
        var_a0 = D_main_bss_8010FF00;
        var_a2++;
    }
    return var_a1;
}

u32 findLargestFreeHeapChunk(void) {
    s32 var_a1;
    struct heapBlockHeader *var_a0;
    u32 var_a2;

    var_a0 = D_main_bss_8010FF18;
    var_a1 = 0;
    var_a2 = 0;
    while ((var_a2 < 2) & (var_a0 != NULL)) {
        while (!(var_a0->unk00 & 8)) {
            if ((var_a0->unk00 & 1) && (var_a1 < var_a0->size)) var_a1 = var_a0->size;
            var_a0 = (struct heapBlockHeader*)((u32)var_a0 + var_a0->size + sizeof(struct heapBlockHeader));
        }
        var_a0 = D_main_bss_8010FF00;
        var_a2++;
    }
    return var_a1;
}

void *rs_malloc(u32 size, u16 flags) {
    struct heapBlockHeader *sp10[2];
    struct heapBlockHeader *var_a0;
    struct heapBlockHeader *var_a1;
    struct heapBlockHeader *var_s2;
    u32 blockSize;
    u32 var_a2;
    u32 var_t0;
    struct heapBlockHeader *temp_a0;

    var_s2 = NULL;
    if (size != 0) {
        osRecvMesg(&D_main_8010FEE0, NULL, 1);
        blockSize = (size + 0xF) & ~0xF;
        if (flags & 4) {
            ensureHeapInitialized();
            var_t0 = 1;
            if (D_main_bss_8010FEFC == NULL) goto why;
            sp10[0] = D_main_bss_8010FEFC;
        } else {
            if (D_main_bss_8010FF00 != NULL) {
                if (flags & 0x10) {
                    sp10[0] = D_main_bss_8010FF00;
                    sp10[1] = D_main_bss_8010FF18;
                } else {
                    sp10[0] = D_main_bss_8010FF18;
                    sp10[1] = D_main_bss_8010FF00;
                }
                var_t0 = 2;
            } else {
                var_t0 = 1;
                sp10[0] = D_main_bss_8010FF18;
            }
        }
        var_a1 = NULL;
        for (var_a2 = 0; var_a2 < var_t0; var_a2++) {
            var_a0 = sp10[var_a2];
            while(!(var_a0->unk00 & 8)) {
                // I hate this, but I can't get it to match any other way...
                if ((var_a0->unk00 & 1) && (var_a0->size >= blockSize) && (var_a1 = var_a0, ((flags & 0x88) != 8))) break;
                var_a0 = (struct heapBlockHeader *)((u32)var_a0 + var_a0->size + sizeof(struct heapBlockHeader));
            }
            if (var_a1 == NULL) continue;
            var_s2 = var_a1 + 1;
            var_a1->unk00 = 2;
            var_a1->flags = flags;
            if (blockSize != var_a1->size) {
                temp_a0 = (struct heapBlockHeader *)((u32)var_s2 + blockSize);
                if ((u32) (var_a1->size - blockSize) >= 0x20U) {
                    temp_a0->unk00 = 1;
                    temp_a0->size = (s32) ((var_a1->size - blockSize) - 0x10);
                    var_a1->size = blockSize;
                }
            }
            break;
        }
why:
        osSendMesg(&D_main_8010FEE0, NULL, 0);
    }
    return var_s2;
}

static inline u8 freeBlockInHeap(struct heapBlockHeader *p, struct heapBlockHeader *blk) {
    struct heapBlockHeader *prev;
    struct heapBlockHeader *next;

    prev = NULL;
    while (!(p->unk00 & 8)) {
        next = (struct heapBlockHeader *)((u32)p + p->size + sizeof(struct heapBlockHeader));
        if (p->unk00 & 2) {
            if (blk == p) {
                u8 ok = !(p->unk00 & 4); // matching artifact: a plain bit test gives shorter code
                if (!ok) {
                    return 0;
                }
                blk->unk00 = 1;
                if ((next->unk00 & 1) && !(next->unk00 & 4)) {
                    blk->size += sizeof(struct heapBlockHeader) + next->size;
                }
                if (prev != NULL) {
                    if ((prev->unk00 & 1) && !(prev->unk00 & 4)) {
                        prev->size += sizeof(struct heapBlockHeader) + p->size;
                    }
                }
                return 1;
            }
        }
        prev = p;
        p = next;
    }
    return 0;
}

void rs_free(void *ptr) {
    struct heapBlockHeader *blk;

    if (ptr != NULL) {
        osRecvMesg(&D_main_8010FEE0, NULL, 1);
        blk = (struct heapBlockHeader *)ptr - 1;
        if (!freeBlockInHeap(D_main_bss_8010FF18, blk)) {
            if (D_main_bss_8010FF00 == NULL || !freeBlockInHeap(D_main_bss_8010FF00, blk)) {
                if (D_main_bss_8010FEFC != NULL) {
                    freeBlockInHeap(D_main_bss_8010FEFC, blk);
                }
            }
        }
        osSendMesg(&D_main_8010FEE0, NULL, 0);
    }
}

static inline void initHeapLock(void) {
    osCreateMesgQueue(&D_main_8010FEE0, &D_main_bss_8010FEF8, 1);
    osSendMesg(&D_main_8010FEE0, NULL, 0);
}

inline void buildHeapFreeList(struct heapBlockHeader **listHead, u32 regionCount, struct D_main_bss_8010FF08_type *regions, struct heapBlockHeader *start, struct heapBlockHeader *end, u8 isNewList) {
    struct heapBlockHeader *block;
    struct heapBlockHeader *target;
    struct heapBlockHeader *next;
    struct D_main_bss_8010FF08_type *region;
    s32 size;
    s32 avail;
    u32 idx;

    initHeapLock();
    if (isNewList != 0) {
        *listHead = start;
        start->unk00 = 1;
        (*listHead)->flags = 0;
        (*listHead)->size = (u32)end - (u32)start - 0x20;
    } else {
        block = start;
        do {
            target = block;
            block = (struct heapBlockHeader *)((u8 *)block + block->size + 0x10);
        } while (!(block->unk00 & 8));
        target->size = (u32)end - (u32)target - 0x20;
    }
    end[-1].unk00 = 8;
    end[-1].flags = 0;
    end[-1].size = 0;
    for (idx = 0; idx < regionCount; idx++) {
        region = &regions[idx];
        block = *listHead;
        target = (struct heapBlockHeader *)(region->dataAddress - 0x10);
        size = (region->dataSize + 0xF) & ~0xF;
        while (!(block->unk00 & 8)) {
            next = (struct heapBlockHeader *)((u32)block + block->size) + 1;
            if (((u32)target >= (u32)block) & ((u32)target < (u32)next)) {
                target->unk00 = 6;
                target->flags = 0;
                if (target != block) {
                    block->size = (u32)target - (u32)block - 0x10;
                }
                avail = (u32)next - (u32)target - 0x10;
                if (avail != size) {
                    if ((u32)(avail - size) >= 0x21) {
                        struct heapBlockHeader *n = (struct heapBlockHeader *)((u8 *)target + size);
                        n[1].unk00 = 1;
                        n[1].flags = 0;
                        n[1].size = avail - size - 0x10;
                    } else {
                        size = avail;
                    }
                }
                target->size = size;
                break;
            }
            block = next;
        }
    }
}

void initMainHeap(u32 arg0, struct D_main_bss_8010FF08_type *arg1, struct heapBlockHeader *arg2, struct heapBlockHeader *arg3) {
    u32 pad[2]; // unused; the target frame has these 8 bytes

    D_main_bss_8010FF08 = arg1;
    D_main_bss_8010FF0C = arg0;
    D_main_bss_8010FF10 = arg2;
    D_main_bss_8010FF14 = arg3;
    buildHeapFreeList(&D_main_bss_8010FF18, arg0, arg1, arg2, arg3, 1);
    D_main_bss_8010FF00 = NULL;
    D_main_bss_8010FEFC = NULL;
}

static inline void releaseFixedBlock(struct heapBlockHeader *p, struct heapBlockHeader *blk) {
    struct heapBlockHeader *prev;
    struct heapBlockHeader *next;

    prev = NULL;
    while (!(p->unk00 & 8)) {
        next = (struct heapBlockHeader *)((u32)p + p->size + sizeof(struct heapBlockHeader));
        if (p->unk00 & 2) {
            if (blk == p) {
                blk->unk00 = 1;
                if ((next->unk00 & 1) && !(next->unk00 & 4)) {
                    blk->size += sizeof(struct heapBlockHeader) + next->size;
                }
                if (prev != NULL) {
                    if ((prev->unk00 & 1) && !(prev->unk00 & 4)) {
                        prev->size += sizeof(struct heapBlockHeader) + p->size;
                    }
                }
                return;
            }
        }
        prev = p;
        p = next;
    }
}

void coalesceFreeHeapBlocks(u32 n, struct D_main_bss_8010FF08_type *regions, struct heapBlockHeader *start, struct heapBlockHeader *end) {
    struct heapBlockHeader *b;
    u32 pad[2]; // unused; the target frame has these 8 bytes

    D_main_bss_8010FF08 = regions;
    D_main_bss_8010FF0C = n;
    D_main_bss_8010FF10 = start;
    D_main_bss_8010FF14 = end;
    b = D_main_bss_8010FF18;
    // matching artifact: the scalar (non-struct) access keeps this load below the global stores in gcc 2.7.2
    while (!(*(u16 *)b & 8)) {
        if ((b->unk00 & 6) && !(b->flags & 0x80)) {
            releaseFixedBlock(D_main_bss_8010FF18, b);
        }
        b = (struct heapBlockHeader *)((u32)b + b->size + sizeof(struct heapBlockHeader));
    }
    buildHeapFreeList(&D_main_bss_8010FF18, n, regions, start, end, 0);
    D_main_bss_8010FF00 = NULL;
    D_main_bss_8010FEFC = NULL;
}
