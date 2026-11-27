#include "common.h"
#include "main/3F160.h"

INCLUDE_ASM("asm/nonmatchings/main/61290", randomlyScaledEffectNpcHandler);

INCLUDE_ASM("asm/nonmatchings/main/61290", randomlyScaledColoredEffectNpcHandler);

INCLUDE_ASM("asm/nonmatchings/main/61290", minimalRandomNpcHandler);

INCLUDE_ASM("asm/nonmatchings/main/61290", loadExplosionTextures);

struct UnkScaledEffectTemplate {
    s32 unk0;
    s32 unk4;
    f32 unk8;
    f32 unkC;
    u8 pad10[8];
};

s32 randomlyScaledEffectNpcHandler(struct D_80130BB8_type *, u16, void *);

void spawnRandomScaleEffectDefault(s32 arg0) {
    struct UnkScaledEffectTemplate tmpl;

    tmpl.unk0 = arg0;
    tmpl.unk8 = 1.0f;
    spawnNpcOfType(randomlyScaledEffectNpcHandler, &tmpl, 1, 10);
}

void spawnNpcType0xAFromTemplate(s32 arg0, f32 arg1) {
    struct UnkScaledEffectTemplate tmpl;

    tmpl.unk0 = arg0;
    tmpl.unk8 = arg1;
    tmpl.unkC = arg1;
    spawnNpcOfType(randomlyScaledEffectNpcHandler, &tmpl, 1, 10);
}

s32 randomlyScaledColoredEffectNpcHandler(struct D_80130BB8_type *, u16, void *);

struct UnkColoredEffectTemplateF {
    s32 unk0;
    s32 unk4;
    f32 unk8;
    f32 unkC;
    u8 unk10;
    u8 pad11[7];
};

void spawnRandomScaleColoredEffectAltVariant(s32 arg0, f32 arg1) {
    struct UnkColoredEffectTemplateF tmpl;

    tmpl.unk0 = arg0;
    tmpl.unk10 = 0;
    tmpl.unk4 = 0;
    tmpl.unk8 = arg1 * 0.4f;
    tmpl.unkC = arg1 * 0.85f;
    spawnNpcOfType(randomlyScaledColoredEffectNpcHandler, &tmpl, 1, 10);
}

struct UnkColoredEffectTemplate {
    s32 unk0;
    s32 unk4;
    s32 unk8;
    s32 unkC;
    u8 unk10;
    u8 pad11[7];
};

void spawnRandomScaleColoredEffectFromCaller(s32 arg0, s32 arg1, s32 arg2, s32 arg3) {
    struct UnkColoredEffectTemplate tmpl;

    tmpl.unk0 = arg0;
    tmpl.unk8 = arg1;
    tmpl.unkC = arg2;
    tmpl.unk4 = arg3;
    tmpl.unk10 = 1;
    spawnNpcOfType(randomlyScaledColoredEffectNpcHandler, &tmpl, 1, 10);
}

struct UnkMinimalRandomTemplate {
    s32 unk0;
    s32 unk4;
    s32 unk8;
    u8 padC[4];
};

s32 minimalRandomNpcHandler(struct D_80130BB8_type *, u16, void *);

void spawnMinimalRandomNpc(s32 arg0, s32 arg1, s32 arg2) {
    struct UnkMinimalRandomTemplate tmpl;

    tmpl.unk0 = arg0;
    tmpl.unk4 = arg1;
    tmpl.unk8 = arg2;
    spawnNpcOfType(minimalRandomNpcHandler, &tmpl, 1, 10);
}

INCLUDE_ASM("asm/nonmatchings/main/61290", fake_func_800613B8);

INCLUDE_RODATA("asm/nonmatchings/main/61290", strLoTx);

INCLUDE_RODATA("asm/nonmatchings/main/61290", junk_8003B40C);
