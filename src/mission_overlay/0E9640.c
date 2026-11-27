#include "common.h"
#include "PR/ultratypes.h"

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0E9640", runDestructionPhaseSequence);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0E9640", tickCraftWithPhasedDestruction);

struct UnkChildNpcStats {
    u8 pad00[0x6C];
    u8 unk6C[0x28];
    f32 unk94;
    u8 pad98[0x14];
    s32 unkAC;
};

struct UnkChildNpcCtx {
    u8 pad00[0x34];
    struct UnkChildNpcStats *unk34;
    void *unk38;
    u8 pad3C[2];
    s16 unk3E;
    u8 pad40[0x10];
    f32 unk50;
};

struct UnkChildNpcOwner {
    u8 pad0[4];
    struct UnkChildNpcCtx *unk4;
};

void setNpcHealth(void *, u8 *, struct UnkChildNpcStats *);
void setObjectDetailLevel(void *, s32);

void initNpcHealthAndDetailFromChild(struct UnkChildNpcOwner *arg0) {
    struct UnkChildNpcCtx *ctx = arg0->unk4;

    ctx->unk3E = 0;
    ctx->unk50 = ctx->unk34->unk94;
    setNpcHealth(ctx->unk38, ctx->unk34->unk6C, ctx->unk34);
    setObjectDetailLevel(ctx->unk38, ctx->unk34->unkAC);
}

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0E9640", fake_func_800E9AD8);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0E9640", D_mission_overlay_800A86C8);
