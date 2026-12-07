// A second, simple heap: a doubly linked list of struct RsHeapBlock in one buffer (gRsHeapBuffer, set up by
// asset_dma_manifest.c). Each allocation records an owner pointer that freeRsHeapBlock zeroes on free.
// Entry points: initRsMallocHeap, getRsHeapMaxAllocSize, allocRsHeapBlock, freeRsHeapBlock.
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

s32 initRsMallocHeap(struct RsHeapBlock *first, s32 bufferSize) {
    s32 size;

    if (first != NULL) {
        size = bufferSize - 0x10;
        gRsHeapBase = (s32)first;
        gRsHeapTail = (struct RsHeapBlock *)((u8 *)first + size);
        gRsHeapTotalFree = size;
        gRsHeapMaxAlloc = bufferSize - 0x36;
        first->next = gRsHeapTail;
        first->prev = NULL;
        first->size = size;
        first->owner = NULL;
        gRsHeapTail->next = NULL;
        gRsHeapTail->prev = first;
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

void *allocRsHeapBlock(u32 size, s32 *owner) {
    struct RsHeapBlock *block;
    struct RsHeapBlock *rest;
    u32 blockSize;
    void *result;

    if (gRsHeapBase != 0) {
        block = (struct RsHeapBlock *)gRsHeapBase;
        blockSize = ((size + 15) & ~15) + 16;
        while (block->next != NULL) {
            if (block->size >= blockSize && block->owner == NULL) {
                rest = (struct RsHeapBlock *)((u8 *)block + blockSize);
                rest->size = block->size - blockSize;
                rest->prev = block;
                rest->next = block->next;
                rest->owner = NULL;
                gRsHeapMaxAlloc -= blockSize;
                block->next->prev = block;
                block->size = blockSize;
                block->owner = owner;
                block->next = rest;
                result = block + 1;
                goto done;
            }
            block = block->next;
        }
        result = NULL;
    done:
        return result;
    }
    return NULL;
}

void freeRsHeapBlock(void *ptr) {
    struct RsHeapBlock *block;

    if (ptr != NULL) {
        block = (struct RsHeapBlock *)ptr - 1;
        gRsHeapMaxAlloc += block->size;
        *block->owner = 0;
        block->owner = NULL;
        if (block->next->owner == NULL) {
            block->size += block->next->size;
            if (block->next->next != NULL) {
                block->next = block->next->next;
            } else {
                block->next->prev = block;
            }
        }
        if (block->prev != NULL && block->prev->owner == NULL) {
            block->prev->size += block->size;
            block->prev->next = block->next;
        }
    }
}

void noopHandler_80005560(void) {
}

INCLUDE_ASM("asm/nonmatchings/main/rs_heap_blocks", fake_func_80005568);
