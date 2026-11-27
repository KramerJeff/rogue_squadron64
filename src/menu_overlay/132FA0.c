#include "common.h"
#include "PR/ultratypes.h"

INCLUDE_ASM("asm/nonmatchings/menu_overlay/132FA0", tickMultiPartVoiceLine);

struct UnkVoiceLine {
    f32 unk00;
    s32 unk04;
    u16 unk08[8];
    u16 unk18;
    u8 unk1A;
    u8 unk1B;
    u8 unk1C;
    u8 unk1D;
    u8 unk1E;
    u8 pad1F;
    s32 unk20;
};

void *rs_malloc(u32, u16);
void applySpeechVolumeScalar(f32);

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
