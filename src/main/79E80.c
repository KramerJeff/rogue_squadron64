#include "common.h"

#include "main/79E80.h"
#include "main/3F160.h"

INCLUDE_ASM("asm/nonmatchings/main/79E80", heavyMechSubEffectNpcHandler);

struct UnkChainNode {
    u8 pad00[8];
    struct UnkChainNode *next;
    u8 pad0C[0x10];
    f32 mtx[12];
};
void zmemcpy(u8 *, u8 *, u32);
void mat3x4Multiply(f32 *, f32 *, f32 *);

void concatChildTransformAlongChain(struct UnkChainNode *arg0, f32 *arg1) {
    f32 tmp[2][12];
    f32 *base;
    s32 n = 0;
    f32 *src;
    f32 *dst;
    f32 *prev;

    if (arg0->next == NULL) {
        zmemcpy((u8 *)arg1, (u8 *)arg0->mtx, 0x30);
        return;
    }
    src = arg0->mtx;
    for (arg0 = arg0->next; arg0 != NULL; arg0 = arg0->next) {
        base = tmp[0];
        dst = arg1;
        prev = src;
        if (arg0->next != NULL) {
            n++;
            src = base + ((n & 1) * 12);
            dst = src;
        }
        mat3x4Multiply(arg0->mtx, prev, dst);
        src = dst;
    }
}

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

void buildRotationMatrixSlot0(f32 (*)[3], f32);
void composeRotationMatrixSlot1(f32 (*)[3], f32);
s16 rand(void);

void setRandomFacingDirection(f32 *arg0, s16 arg1) {
    f32 m[4][3];

    buildRotationMatrixSlot0(m, rand() % arg1);
    composeRotationMatrixSlot1(m, rand());
    arg0[0] = -m[0][1];
    arg0[1] = -m[1][1];
    arg0[2] = -m[2][1];
}

INCLUDE_ASM("asm/nonmatchings/main/79E80", fake_func_80079CD8);
