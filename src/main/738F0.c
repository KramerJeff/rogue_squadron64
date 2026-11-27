#include "common.h"
#include "PR/ultratypes.h"
#include "common_types.h"
#include "main/1D000.h"
#include "main/3F160.h"

INCLUDE_ASM("asm/nonmatchings/main/738F0", initWaterSprayParticles);

INCLUDE_RODATA("asm/nonmatchings/main/738F0", D_main_8003CF04);

INCLUDE_RODATA("asm/nonmatchings/main/738F0", D_main_8003CF10);

INCLUDE_RODATA("asm/nonmatchings/main/738F0", D_main_8003CF20);

INCLUDE_RODATA("asm/nonmatchings/main/738F0", D_main_8003CF38);

INCLUDE_RODATA("asm/nonmatchings/main/738F0", D_main_8003CF3C);

INCLUDE_RODATA("asm/nonmatchings/main/738F0", D_main_8003CF40);

INCLUDE_RODATA("asm/nonmatchings/main/738F0", D_main_8003CF44);

INCLUDE_ASM("asm/nonmatchings/main/738F0", npcWaterSprayUpdate);

INCLUDE_ASM("asm/nonmatchings/main/738F0", spawnDestructionEffectBurst);

INCLUDE_ASM("asm/nonmatchings/main/738F0", spawnDistanceScaledDebrisBurst);

INCLUDE_ASM("asm/nonmatchings/main/738F0", spawnDirectionalDebrisBurst);

INCLUDE_ASM("asm/nonmatchings/main/738F0", distanceAndDopplerNpcHelper);

INCLUDE_RODATA("asm/nonmatchings/main/738F0", D_main_8003D088);

INCLUDE_ASM("asm/nonmatchings/main/738F0", explosionEffectNpcHandler);

INCLUDE_RODATA("asm/nonmatchings/main/738F0", D_main_8003D0C8);

INCLUDE_RODATA("asm/nonmatchings/main/738F0", D_main_8003D0CC);

INCLUDE_ASM("asm/nonmatchings/main/738F0", triggerDistanceScaledExplosion);

INCLUDE_ASM("asm/nonmatchings/main/738F0", triggerObjectDestructionEffects);

INCLUDE_ASM("asm/nonmatchings/main/738F0", transformLimbStrideAnchorsLocal);

INCLUDE_ASM("asm/nonmatchings/main/738F0", randomParticleWithParentNpcHandler);

INCLUDE_RODATA("asm/nonmatchings/main/738F0", D_main_8003D15C);

INCLUDE_ASM("asm/nonmatchings/main/738F0", buildRandomCameraFacingOrientation);

INCLUDE_RODATA("asm/nonmatchings/main/738F0", D_main_8003D170);

INCLUDE_ASM("asm/nonmatchings/main/738F0", spawnScaledOrientedEffectTriple);

INCLUDE_ASM("asm/nonmatchings/main/738F0", heavyRandomBurstNpcHandler);

INCLUDE_ASM("asm/nonmatchings/main/738F0", buildNpcAnchoredCameraEffectTransform);

INCLUDE_ASM("asm/nonmatchings/main/738F0", computeWalkerLimbStrideTargets);

INCLUDE_ASM("asm/nonmatchings/main/738F0", extrapolateNpcPositionForCurrentMode);

INCLUDE_RODATA("asm/nonmatchings/main/738F0", D_main_8003D220);

INCLUDE_RODATA("asm/nonmatchings/main/738F0", D_main_8003D224);

INCLUDE_ASM("asm/nonmatchings/main/738F0", npcPowerGeneratorHandleDestruction);

INCLUDE_ASM("asm/nonmatchings/main/738F0", spawnDirectionalDebrisBurstAnchored);

INCLUDE_ASM("asm/nonmatchings/main/738F0", npcWakeUpdate);

INCLUDE_RODATA("asm/nonmatchings/main/738F0", D_main_8003D2D4);

INCLUDE_ASM("asm/nonmatchings/main/738F0", spawnGatedDistanceEffectPair);

struct UnkParentParticleTemplate {
    f32 unk00;
    f32 unk04;
    s16 unk08;
    u8 pad0A[6];
};

void spawnRandomScaleColoredEffectFromCaller(s32, f32, f32, s32);
s32 randomParticleWithParentNpcHandler(struct D_80130BB8_type *, u16, void *);

void spawnRandomParticleWithParent(s32 arg0, s16 arg1, f32 arg2, u8 arg3) {
    struct UnkParentParticleTemplate tmpl;

    if (arg0 != 0) {
        spawnRandomScaleColoredEffectFromCaller(arg0, arg2, arg2 + arg2, 0);
    }
    if (arg3 != 0) {
        tmpl.unk00 = 0.6f;
        tmpl.unk08 = arg1;
        tmpl.unk04 = arg2;
        spawnNpcOfType(randomParticleWithParentNpcHandler, &tmpl, 4, 10);
    }
}

struct UnkCameraView {
    u8 pad00[0x24];
    f32 unk24;
    f32 unk28;
    f32 unk2C;
};

struct UnkCameraObject {
    u8 pad00[0x28];
    struct UnkCameraView view;
};

extern struct UnkCameraObject *D_main_bss_80138D1C;

f32 distanceFromCameraToPoint(Vec3f arg0) {
    Vec3f delta;
    struct UnkCameraView *view = &D_main_bss_80138D1C->view;

    delta[0] = arg0[0] - view->unk24;
    delta[1] = arg0[1] - view->unk28;
    delta[2] = arg0[2] - view->unk2C;
    return vec3Length(delta);
}

INCLUDE_ASM("asm/nonmatchings/main/738F0", spawnEffectNpcWithRampedScale);

INCLUDE_ASM("asm/nonmatchings/main/738F0", spawnEffectNpcWithRampedScaleExt);

void vec3ExtrapolateFirstOrder(f32 *arg0, s32 arg1, f32 *arg2, f32 arg3) {
    arg2[0] = arg0[0] - arg0[3] * arg3;
    arg2[1] = arg0[1] - arg0[4] * arg3;
    arg2[2] = arg0[2] - arg0[5] * arg3;
}

void buildNpcAnchoredCameraEffectTransform(u16, void *, s32, f32);

void buildNpcAnchoredCameraEffectTransformWrapper(u16 arg0, void *arg1, f32 arg2) {
    buildNpcAnchoredCameraEffectTransform(arg0, arg1, 0, arg2);
}

INCLUDE_ASM("asm/nonmatchings/main/738F0", spawnWaterSprayNpc);

INCLUDE_ASM("asm/nonmatchings/main/738F0", spawnWaterSprayDebrisAndBurst);

INCLUDE_ASM("asm/nonmatchings/main/738F0", spawnSpeedGatedTrailEffect);

void forwardToNpcGeneratorSpawn(u16 arg0, s32 arg1, f32 arg2) {
    u8 transform[0x10];

    buildNpcAnchoredCameraEffectTransform(arg0, transform, arg1, arg2);
}

INCLUDE_ASM("asm/nonmatchings/main/738F0", func_main_80077AF0);

INCLUDE_RODATA("asm/nonmatchings/main/738F0", D_main_8003D448);

INCLUDE_RODATA("asm/nonmatchings/main/738F0", D_main_8003D454);

INCLUDE_ASM("asm/nonmatchings/main/738F0", spawnDebrisBurstFromTemplate);

struct UnkSpawnedNpcStats {
    u8 pad00[0x6C];
    s32 unk6C[8];
    s32 unk8C;
};

struct UnkSpawnedNpcCtx {
    u8 pad000[0x68];
    struct UnkSpawnedNpcStats *unk68;
    void *unk6C;
    u8 pad070[0x64];
    s32 unkD4[8];
    u8 padF4[0x31];
    u8 unk125;
};

struct UnkSpawnedNpcOwner {
    u8 pad0[4];
    struct UnkSpawnedNpcCtx *unk4;
};

extern s32 D_main_bss_80137CE4;
void setNpcHealth(void *, s32 *, struct UnkSpawnedNpcStats *);
void setObjectDetailLevel(void *, s32);

void initSpawnedNpcHealthAndDetail(struct UnkSpawnedNpcOwner *arg0) {
    struct UnkSpawnedNpcCtx *ctx = arg0->unk4;
    s32 i;

    ctx->unk125 = 0;
    for (i = 0; i < 8; i++) {
        ctx->unkD4[i] = *(D_main_bss_80137CE4 + ctx->unk68->unk6C);
    }
    setNpcHealth(ctx->unk6C, ctx->unk68->unk6C, ctx->unk68);
    setObjectDetailLevel(ctx->unk6C, ctx->unk68->unk8C);
}

INCLUDE_ASM("asm/nonmatchings/main/738F0", fake_func_80079278);
