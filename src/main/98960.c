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

s32 streamSampleCountToByteSize(s32 arg0) {
    return (arg0 + 4) * 2;
}

void setVoiceModulationParams(s32, s32, s32, s32, s32);

void setVoiceVolumePanLocked(s32 arg0, u8 arg1, u8 arg2, u8 arg3, u8 arg4) {
    if ((gMusyXActiveFlag != 0) & (arg0 != -1)) {
        factor5MutexAcquire();
        setVoiceModulationParams(arg0, arg1 << 16, arg2 << 16, arg3 << 16, arg4 << 16);
        factor5MutexRelease();
    }
}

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

struct Unk3DVec {
    f32 x;
    f32 y;
    f32 z;
};

struct Unk3DAudioSource {
    u8 pad00[0xC];
    struct Unk3DVec pos;
    struct Unk3DVec vel;
    f32 unk24;
    f32 unk28;
    f32 unk2C;
};

extern f32 D_main_8003DEC0;

s32 updateActive3DAudioSource(struct Unk3DAudioSource *arg0, struct Unk3DVec *arg1, struct Unk3DVec *arg2, u8 arg3) {
    f32 volume;

    if (gMusyXActiveFlag != 0) {
        factor5MutexAcquire();
        volume = arg3 / D_main_8003DEC0;
        arg0->pos = *arg1;
        arg0->vel = *arg2;
        arg0->unk28 = volume;
        if (volume < arg0->unk2C) {
            arg0->unk2C = volume;
        }
        factor5MutexRelease();
        return 1;
    }
    return 0;
}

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

struct Unk3DAudioNode {
    struct Unk3DAudioNode *next;
    struct Unk3DAudioNode *prev;
    s32 unk8;
    u8 padC[0x28];
    s32 unk34;
};

extern struct Unk3DAudioNode *D_main_bss_80153414;

void tickAndReap3DAudioVoices(void) {
    struct Unk3DAudioNode *node = D_main_bss_80153414;
    struct Unk3DAudioNode *next;

    while (node != NULL) {
        next = node->next;
        if (gMusyXActiveFlag != 0) {
            factor5MutexAcquire();
            if (node->next != NULL) {
                node->next->prev = node->prev;
            }
            if (node->prev != NULL) {
                node->prev->next = node->next;
            } else {
                D_main_bss_80153414 = node->next;
            }
            node->unk8 = (u16)node->unk8;
            if (node->unk34 != -1) {
                flagVoiceChainForStop(node->unk34);
            }
            factor5MutexRelease();
        }
        node = next;
    }
}

INCLUDE_ASM("asm/nonmatchings/main/98960", setMusyX3DProperties);

INCLUDE_ASM("asm/nonmatchings/main/98960", register3DAudioListenerNode);

INCLUDE_ASM("asm/nonmatchings/main/98960", unlinkMusyXListNode);

INCLUDE_ASM("asm/nonmatchings/main/98960", enqueueSoundInPriorityGroup);

INCLUDE_ASM("asm/nonmatchings/main/98960", enqueueSpatialSoundInPriorityGroup);

INCLUDE_ASM("asm/nonmatchings/main/98960", dispatchPrioritizedSoundQueue);

INCLUDE_ASM("asm/nonmatchings/main/98960", update3DAudioFrame);

extern s32 D_main_bss_80153418;

void reset3DAudioLists(void) {
    D_main_bss_80153414 = NULL;
    D_main_bss_80153418 = 0;
}

void noopHandler_80099C44(void) {
}

INCLUDE_ASM("asm/nonmatchings/main/98960", fake_func_80099C4C);
