#include "common.h"

#include "main/98960.h"
#include "main/84830.h"
#include "main/8F970.h"

struct UnkStreamedVoice {
    u8 unk00;
    u8 pad01[7];
    s32 unk08;
    s32 unk0C;
    u8 pad10[8];
};

extern u8 D_main_bss_80141AD0;
extern struct UnkStreamedVoice D_main_bss_80152A20[];

void clearStreamedVoiceFlags(void) {
    s32 i;

    for (i = 0; i < D_main_bss_80141AD0; i++) {
        D_main_bss_80152A20[i].unk00 = 0;
    }
}

INCLUDE_ASM("asm/nonmatchings/main/98960", serviceStreamedVoices);

void copyFourHalfwordsWriteback(s32, s32);

void flushStreamedVoiceBuffers(void) {
    s32 i;

    for (i = 0; i < D_main_bss_80141AD0; i++) {
        if (D_main_bss_80152A20[i].unk00 == 1) {
            copyFourHalfwordsWriteback(D_main_bss_80152A20[i].unk08, D_main_bss_80152A20[i].unk0C);
        }
    }
}

INCLUDE_ASM("asm/nonmatchings/main/98960", startStreamedSampleVoice);

INCLUDE_ASM("asm/nonmatchings/main/98960", streamSampleCountToByteSize);

INCLUDE_ASM("asm/nonmatchings/main/98960", setVoiceVolumePanLocked);

void silenceVoiceSlot(s32);

void stopStreamedVoice(s32 arg0) {
    if (gMusyXActiveFlag != 0) {
        factor5MutexAcquire();
        if (D_main_bss_80152A20[arg0].unk00 == 1) {
            D_main_bss_80152A20[arg0].unk00 = 0;
            silenceVoiceSlot(arg0);
        }
        factor5MutexRelease();
    }
}

INCLUDE_ASM("asm/nonmatchings/main/98960", compute3DSourceSpatialMix);

INCLUDE_ASM("asm/nonmatchings/main/98960", applyVoice3DMixParams);

INCLUDE_ASM("asm/nonmatchings/main/98960", updateActive3DAudioSource);

INCLUDE_ASM("asm/nonmatchings/main/98960", isAudioVoiceActive);

INCLUDE_ASM("asm/nonmatchings/main/98960", play3DSoundEvent);

INCLUDE_ASM("asm/nonmatchings/main/98960", play3DSoundEventVariant);

INCLUDE_ASM("asm/nonmatchings/main/98960", factor5RemoveListNode);

struct UnkMusyxGatedObject {
    u8 pad00[8];
    u32 unk08;
    u8 pad0C[0x28];
    s32 unk34;
};

s32 mostlyMusyxFlagGatedHelper(struct UnkMusyxGatedObject *arg0) {
    s32 result = -1;

    if (gMusyXActiveFlag != 0) {
        factor5MutexAcquire();
        if (arg0->unk08 & 0x10000) {
            result = arg0->unk34;
        }
        factor5MutexRelease();
    }
    return result;
}

INCLUDE_ASM("asm/nonmatchings/main/98960", tickAndReap3DAudioVoices);

INCLUDE_ASM("asm/nonmatchings/main/98960", setMusyX3DProperties);

INCLUDE_ASM("asm/nonmatchings/main/98960", register3DAudioListenerNode);

INCLUDE_ASM("asm/nonmatchings/main/98960", unlinkMusyXListNode);

INCLUDE_ASM("asm/nonmatchings/main/98960", enqueueSoundInPriorityGroup);

INCLUDE_ASM("asm/nonmatchings/main/98960", enqueueSpatialSoundInPriorityGroup);

INCLUDE_ASM("asm/nonmatchings/main/98960", dispatchPrioritizedSoundQueue);

INCLUDE_ASM("asm/nonmatchings/main/98960", update3DAudioFrame);

extern s32 D_main_bss_80153414;
extern s32 D_main_bss_80153418;

void reset3DAudioLists(void) {
    D_main_bss_80153414 = 0;
    D_main_bss_80153418 = 0;
}

void noopHandler_80099C44(void) {
}

INCLUDE_ASM("asm/nonmatchings/main/98960", fake_func_80099C4C);
