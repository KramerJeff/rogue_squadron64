#include "common.h"
#include "PR/ultratypes.h"

struct UnkVoiceLine {
    f32 unk00;
    f32 unk04;
    u16 unk08[8];
    u16 unk18;
    u8 unk1A;
    u8 unk1B;
    u8 unk1C;
    u8 unk1D;
    u8 unk1E;
    u8 pad1F;
    f32 unk20;
};

void *rs_malloc(u32, u16);
void rs_free(void *);
void applySpeechVolumeScalar(f32);
u8 enqueueSpeechClip(u32, u8);
u8 isSpeechSlotActive(u8);
void stopSpeechSlotIfActive(u8);

/* The gotos (into the free block, and to a shared return 0) are needed to match the block layout. */
s32 tickMultiPartVoiceLine(struct UnkVoiceLine *line, f32 dt) {
    if (line == 0) {
        return 1;
    }
    if (line->unk1E == 1) {
        if (line->unk1C == 0) {
            goto done;
        }
        line->unk20 += dt;
        if (line->unk20 > 1.0f) {
            line->unk20 = 1.0f;
        }
        applySpeechVolumeScalar(1.0f - line->unk20);
        if (line->unk20 == 1.0f) {
            stopSpeechSlotIfActive(line->unk1C);
            return 1;
        }
        return 0;
    }
    if (line->unk1D != 0) {
        if (line->unk1C != 0) {
            if (isSpeechSlotActive(line->unk1C)) {
                return 0;
            }
            line->unk1C = 0;
        } else {
            line->unk04 += dt;
            if (line->unk00 < line->unk04) {
                line->unk04 = 0;
                line->unk1D = 0;
            }
        }
        goto ret0;
    }
    if (line->unk1A == line->unk18) {
    done:
        rs_free(line);
        return 1;
    }
    line->unk1C = enqueueSpeechClip(line->unk08[line->unk1A], line->unk1B);
    line->unk1D = 1;
    line->unk1A++;
ret0:
    return 0;
}

struct UnkVoiceLine *mallocVoiceLineStruct(u16 *arg0, f32 arg1, u8 arg2) {
    struct UnkVoiceLine *line = rs_malloc(sizeof(struct UnkVoiceLine), 0);
    u16 i;

    line->unk1B = arg2;
    line->unk04 = 0;
    line->unk1A = 0;
    line->unk1C = 0;
    line->unk1D = 0;
    line->unk1E = 0;
    line->unk20 = 0;
    line->unk00 = arg1;
    applySpeechVolumeScalar(1.0f);
    for (i = 0; arg0[i] != 0xFFFF; i++) {
        line->unk08[i] = arg0[i];
    }
    line->unk18 = i;
    return line;
}

void setVoiceLineLoopFlag(u8 *arg0) {
    arg0[0x1E] = 1;
}

INCLUDE_ASM("asm/nonmatchings/menu_overlay/132FA0", fake_func_800CC038);

const u32 D_menu_overlay_800A7BD8[] = { 0x00220821, 0x94223BF8 };
