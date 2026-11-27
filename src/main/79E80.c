#include "common.h"

#include "main/79E80.h"
#include "main/3F160.h"

INCLUDE_ASM("asm/nonmatchings/main/79E80", heavyMechSubEffectNpcHandler);

INCLUDE_ASM("asm/nonmatchings/main/79E80", concatChildTransformAlongChain);

void loadSfxAsset(void);
void initWaterSprayParticles(void);

void initWaterSprayEffectAndSfx(void) {
    loadSfxAsset();
    initWaterSprayParticles();
}

INCLUDE_ASM("asm/nonmatchings/main/79E80", spawnNpcWithRandomRotation);

struct UnkHeavyMechTemplate {
    u16 unk0;
    u8 pad2[2];
    s32 unk4;
};

struct UnkHeavyMechSource {
    u8 pad00[0x16];
    u16 unk16;
    u8 pad18;
    u8 unk19;
};

s32 heavyMechSubEffectNpcHandler(struct D_80130BB8_type *, u16, void *);

u16 spawnHeavyMechSubEffect(struct UnkHeavyMechTemplate *arg0, struct UnkHeavyMechSource *arg1, s32 arg2) {
    arg0->unk0 = arg1->unk16;
    arg0->unk4 = arg2;
    return spawnNpcOfType(heavyMechSubEffectNpcHandler, arg0, 2, arg1->unk19 + 1);
}

INCLUDE_ASM("asm/nonmatchings/main/79E80", setRandomFacingDirection);

INCLUDE_ASM("asm/nonmatchings/main/79E80", fake_func_80079CD8);
