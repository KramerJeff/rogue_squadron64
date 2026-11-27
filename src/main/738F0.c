#include "common.h"
#include "PR/ultratypes.h"
#include "common_types.h"
#include "main/1D000.h"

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

INCLUDE_ASM("asm/nonmatchings/main/738F0", spawnRandomParticleWithParent);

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

INCLUDE_ASM("asm/nonmatchings/main/738F0", buildNpcAnchoredCameraEffectTransformWrapper);

INCLUDE_ASM("asm/nonmatchings/main/738F0", spawnWaterSprayNpc);

INCLUDE_ASM("asm/nonmatchings/main/738F0", spawnWaterSprayDebrisAndBurst);

INCLUDE_ASM("asm/nonmatchings/main/738F0", spawnSpeedGatedTrailEffect);

INCLUDE_ASM("asm/nonmatchings/main/738F0", forwardToNpcGeneratorSpawn);

INCLUDE_ASM("asm/nonmatchings/main/738F0", func_main_80077AF0);

INCLUDE_RODATA("asm/nonmatchings/main/738F0", D_main_8003D448);

INCLUDE_RODATA("asm/nonmatchings/main/738F0", D_main_8003D454);

INCLUDE_ASM("asm/nonmatchings/main/738F0", spawnDebrisBurstFromTemplate);

INCLUDE_ASM("asm/nonmatchings/main/738F0", initSpawnedNpcHealthAndDetail);

INCLUDE_ASM("asm/nonmatchings/main/738F0", fake_func_80079278);
