#include "common.h"

#include "main/55250.h"

INCLUDE_ASM("asm/nonmatchings/main/55250", tickWrappingTimerAccumulatorList);

INCLUDE_ASM("asm/nonmatchings/main/55250", loadAssetIntoNewSlot);

INCLUDE_ASM("asm/nonmatchings/main/55250", allocAnimationPhasePool);

INCLUDE_ASM("asm/nonmatchings/main/55250", freeAnimationPhasePool);

INCLUDE_ASM("asm/nonmatchings/main/55250", setPoolEntryPhaseAndMarkActive);

INCLUDE_ASM("asm/nonmatchings/main/55250", setPoolEntryPhase);

INCLUDE_ASM("asm/nonmatchings/main/55250", getPoolEntryFrameIndex);

struct UnkTextureAnimSlot {
    u16 unk0;
    u16 unk2;
    s16 unk4;
    u16 unk6;
    u16 unk8;
};

extern struct UnkTextureAnimSlot D_main_bss_80137C90[8];

void resetTextureAnimSlots(void) {
    s32 i;

    for (i = 7; i >= 0; i--) {
        D_main_bss_80137C90[i].unk4 = 0;
    }
}

INCLUDE_ASM("asm/nonmatchings/main/55250", registerTextureAnimSlot);

INCLUDE_ASM("asm/nonmatchings/main/55250", tickTextureAnimSlots);
