#include "common.h"

#include "PR/ultratypes.h"

#include "main/rs_heap_blocks.h"

extern s32 gRsHeapBase;
extern s32 gRsHeapMaxAlloc;

struct RsHeapBlock {
    struct RsHeapBlock *next;
    struct RsHeapBlock *prev;
    u32 size;
    s32 *owner;
};

extern struct RsHeapBlock *gRsHeapTail;
extern s32 gRsHeapTotalFree;

s32 initRsMallocHeap(struct RsHeapBlock *arg0, s32 arg1) {
    s32 size;

    if (arg0 != NULL) {
        size = arg1 - 0x10;
        gRsHeapBase = (s32)arg0;
        gRsHeapTail = (struct RsHeapBlock *)((u8 *)arg0 + size);
        gRsHeapTotalFree = size;
        gRsHeapMaxAlloc = arg1 - 0x36;
        arg0->next = gRsHeapTail;
        arg0->prev = NULL;
        arg0->size = size;
        arg0->owner = NULL;
        gRsHeapTail->next = NULL;
        gRsHeapTail->prev = arg0;
        gRsHeapTail->size = 0;
        gRsHeapTail->owner = NULL;
        return 1;
    }
    gRsHeapBase = 0;
    return 0;
}

s32 getRsHeapMaxAllocSize(void) {
    if (gRsHeapBase != 0) {
        return gRsHeapMaxAlloc - 0x23;
    }
    return 0;
}

void *allocRsHeapBlock(u32 arg0, s32 *arg1) {
    struct RsHeapBlock *b;
    struct RsHeapBlock *nb;
    u32 need;
    void *result;

    if (gRsHeapBase != 0) {
        b = (struct RsHeapBlock *)gRsHeapBase;
        need = ((arg0 + 15) & ~15) + 16;
        while (b->next != NULL) {
            if (b->size >= need && b->owner == NULL) {
                nb = (struct RsHeapBlock *)((u8 *)b + need);
                nb->size = b->size - need;
                nb->prev = b;
                nb->next = b->next;
                nb->owner = NULL;
                gRsHeapMaxAlloc -= need;
                b->next->prev = b;
                b->size = need;
                b->owner = arg1;
                b->next = nb;
                result = b + 1;
                goto done;
            }
            b = b->next;
        }
        result = NULL;
    done:
        return result;
    }
    return NULL;
}

void freeRsHeapBlock(void *arg0) {
    struct RsHeapBlock *b;

    if (arg0 != NULL) {
        b = (struct RsHeapBlock *)arg0 - 1;
        gRsHeapMaxAlloc += b->size;
        *b->owner = 0;
        b->owner = NULL;
        if (b->next->owner == NULL) {
            b->size += b->next->size;
            if (b->next->next != NULL) {
                b->next = b->next->next;
            } else {
                b->next->prev = b;
            }
        }
        if (b->prev != NULL && b->prev->owner == NULL) {
            b->prev->size += b->size;
            b->prev->next = b->next;
        }
    }
}

void noopHandler_80005560(void) {
}

INCLUDE_ASM("asm/nonmatchings/main/rs_heap_blocks", fake_func_80005568);
