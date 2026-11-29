#include "common.h"

#include "main/55250.h"
#include "main/02420.h"

INCLUDE_ASM("asm/nonmatchings/main/55250", tickWrappingTimerAccumulatorList);

INCLUDE_ASM("asm/nonmatchings/main/55250", loadAssetIntoNewSlot);

struct UnkPoolEntry {
    void *unk0;
    s16 unk4;
    u16 unk6;
    u32 unk8;
    u32 unkC;
};

extern s32 D_main_bss_80137C80;
extern struct UnkPoolEntry *D_main_bss_80137C84;

void allocAnimationPhasePool(s32 arg0) {
    s32 i;

    D_main_bss_80137C80 = arg0;
    D_main_bss_80137C84 = rs_malloc(arg0 * 28, 0);
    for (i = 0; i < arg0; i++) {
        D_main_bss_80137C84[i].unk6 = 0;
    }
}

void freeAnimationPhasePool(void) {
    s32 i;

    for (i = 0; i < D_main_bss_80137C80; i++) {
        if (D_main_bss_80137C84[i].unk6 & 0x8000) {
            rs_free(D_main_bss_80137C84[i].unk0);
        }
    }
    rs_free(D_main_bss_80137C84);
}

INCLUDE_ASM("asm/nonmatchings/main/55250", setPoolEntryPhaseAndMarkActive);

void setPoolEntryPhase(u16 idx, f32 phase) {
    if (idx < D_main_bss_80137C80) {
        D_main_bss_80137C84[idx].unkC = phase * 256.0f;
    }
}

u32 getPoolEntryFrameIndex(u16 arg0) {
    return (D_main_bss_80137C84[arg0].unk8 >> 8) % D_main_bss_80137C84[arg0].unk4;
}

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

INCLUDE_RODATA("asm/nonmatchings/main/55250", D_main_8003AD14);
