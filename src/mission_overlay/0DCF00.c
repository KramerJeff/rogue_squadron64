#include "common.h"
#include "PR/ultratypes.h"

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0DCF00", npcRadarDishComputeAimMotion);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0DCF00", npcRadarDishUpdate);

struct UnkMinimalNpcStats {
    u8 pad00[0x6C];
    u8 unk6C[0x20];
    s32 unk8C;
    u8 pad90[4];
    f32 unk94;
    u8 pad98[8];
    s32 unkA0;
    s32 unkA4;
};

struct UnkMinimalNpcCtx {
    u8 pad00[0x34];
    struct UnkMinimalNpcStats *unk34;
    void *unk38;
    u8 pad3C[0x24];
    f32 unk60;
    u8 pad64[0x4D];
    u8 unkB1;
};

struct UnkMinimalNpcOwner {
    u8 pad0[4];
    struct UnkMinimalNpcCtx *unk4;
};

void setNpcHealth(void *, u8 *, struct UnkMinimalNpcStats *);
void initActorMotionParams(void *, s32, s32, f32, f32);
void setObjectDetailLevel(void *, s32);

void npcInitMinimalNoAnim(struct UnkMinimalNpcOwner *arg0) {
    struct UnkMinimalNpcCtx *ctx = arg0->unk4;

    ctx->unkB1 = 1;
    ctx->unk60 = ctx->unk34->unk94;
    setNpcHealth(ctx->unk38, ctx->unk34->unk6C, ctx->unk34);
    initActorMotionParams(ctx->unk38, ctx->unk34->unkA0, ctx->unk34->unkA4, 0.0f, 0.0f);
    setObjectDetailLevel(ctx->unk38, ctx->unk34->unk8C);
}

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0DCF00", fake_func_800DD2C4);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0DCF00", D_mission_overlay_800A7DD0);
