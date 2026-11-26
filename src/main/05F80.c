#include "common.h"

#include "PR/ultratypes.h"

extern s32 gRsHeapBase;
extern s32 gRsHeapMaxAlloc;

INCLUDE_ASM("asm/nonmatchings/main/05F80", initRsMallocHeap);

s32 getRsHeapMaxAllocSize(void) {
    if (gRsHeapBase != 0) {
        return gRsHeapMaxAlloc - 0x23;
    }
    return 0;
}

INCLUDE_ASM("asm/nonmatchings/main/05F80", allocRsHeapBlock);

INCLUDE_ASM("asm/nonmatchings/main/05F80", freeRsHeapBlock);

void noopHandler_80005560(void) {
}

INCLUDE_ASM("asm/nonmatchings/main/05F80", fake_func_80005568);
