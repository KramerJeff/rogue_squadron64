#include "common.h"
#include "PR/ultratypes.h"

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0D8450", npcWingmanResetState);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0D8450", func_mission_overlay_800D7974);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0D8450", npcWingmanStateEffectShared);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0D8450", D_mission_overlay_800A781C);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0D8450", D_mission_overlay_800A7820);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0D8450", D_mission_overlay_800A7824);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0D8450", npcWingmanState0);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0D8450", D_mission_overlay_800A7834);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0D8450", npcWingmanState1);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0D8450", D_mission_overlay_800A7844);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0D8450", D_mission_overlay_800A7848);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0D8450", D_mission_overlay_800A784C);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0D8450", npcWingmanBehaviorByMode);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0D8450", npcWingmanSpawnBurstEffects);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0D8450", D_mission_overlay_800A7954);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0D8450", npcWingmanSteerToward);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0D8450", npcWingmanUpdateEngineAudio);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0D8450", npcWingmanUpdate);

struct UnkWingmanCtx {
    u8 pad00[0x24];
    f32 unk24[3];
    void *unk30;
    u8 pad34[0x1F];
    u8 unk53;
    u8 pad54[0xA];
    u8 unk5E;
};

struct UnkWingmanOwner {
    u8 pad0[4];
    struct UnkWingmanCtx *unk4;
};

extern char D_mission_overlay_800A781C[];
extern char D_mission_overlay_800A7820[];
void lookupHmtTextureByName(void *, char *, s32, u8 *, s32, s32);
u8 npcWingmanStateEffectShared(struct UnkWingmanCtx *, u8 *, f32, u8);
void play3DSoundEvent(s32, void *, f32 *, f32, f32, s32, s32, s32, s32);

s32 npcWingmanState2(struct UnkWingmanOwner *arg0) {
    struct UnkWingmanCtx *ctx = arg0->unk4;
    char *name = NULL;
    u8 buf[0x30];

    switch (ctx->unk5E) {
        case 0:
            name = D_mission_overlay_800A781C;
            break;
        case 1:
            name = D_mission_overlay_800A7820;
            break;
    }
    ctx->unk5E ^= 1;
    lookupHmtTextureByName(ctx->unk30, name, 0, buf, 0, 0);
    if (npcWingmanStateEffectShared(ctx, buf, 0.0f, ctx->unk53) == 1) {
        play3DSoundEvent(0, ctx, ctx->unk24, 20.0f, 0.2f, 0, 2, 0x5A, 0x28);
    }
    return 0;
}

extern char D_mission_overlay_800A7844[];

s32 npcWingmanState3(struct UnkWingmanOwner *arg0) {
    struct UnkWingmanCtx *ctx = arg0->unk4;
    char *name = NULL;
    s32 idx = 0;
    u8 buf[0x30];

    switch (ctx->unk5E) {
        case 0:
            name = D_mission_overlay_800A7844;
            break;
        case 1:
            name = D_mission_overlay_800A7844;
            idx = 1;
            break;
    }
    ctx->unk5E ^= 1;
    lookupHmtTextureByName(ctx->unk30, name, idx, buf, 0, 0);
    if (npcWingmanStateEffectShared(ctx, buf, 0.0f, ctx->unk53) == 1) {
        play3DSoundEvent(0, ctx, ctx->unk24, 20.0f, 0.2f, 0, 2, 0x5A, 0x28);
    }
    return 0;
}

extern char D_mission_overlay_800A7848[];

s32 npcWingmanState4(struct UnkWingmanOwner *arg0) {
    struct UnkWingmanCtx *ctx = arg0->unk4;
    u8 buf[0x30];
    u8 hit;

    lookupHmtTextureByName(ctx->unk30, D_mission_overlay_800A7848, 0, buf, 0, 0);
    hit = npcWingmanStateEffectShared(ctx, buf, 0.0f, ctx->unk53);
    lookupHmtTextureByName(ctx->unk30, D_mission_overlay_800A7848, 1, buf, 0, 0);
    hit |= npcWingmanStateEffectShared(ctx, buf, 0.0f, ctx->unk53);
    if (hit == 1) {
        play3DSoundEvent(0, ctx, ctx->unk24, 20.0f, 0.2f, 0, 2, 0x5A, 0x28);
    }
    return 0;
}

extern char D_mission_overlay_800A784C[];

s32 npcWingmanState5(struct UnkWingmanOwner *arg0) {
    struct UnkWingmanCtx *ctx = arg0->unk4;
    char *name = NULL;
    u8 buf[0x30];
    u8 hit;

    switch (ctx->unk5E) {
        case 0:
            name = D_mission_overlay_800A7844;
            break;
        case 1:
            name = D_mission_overlay_800A784C;
            break;
    }
    ctx->unk5E ^= 1;
    lookupHmtTextureByName(ctx->unk30, name, 0, buf, 0, 0);
    hit = npcWingmanStateEffectShared(ctx, buf, 0.0f, ctx->unk53);
    lookupHmtTextureByName(ctx->unk30, name, 1, buf, 0, 0);
    hit |= npcWingmanStateEffectShared(ctx, buf, 0.0f, ctx->unk53);
    if (hit == 1) {
        play3DSoundEvent(0, ctx, ctx->unk24, 20.0f, 0.2f, 0, 0x2F, 0x6E, 0x3C);
    }
    return 0;
}

s32 npcWingmanStateNoop(void) {
    return 1;
}

s32 npcWingmanState6(struct UnkWingmanOwner *arg0) {
    struct UnkWingmanCtx *ctx = arg0->unk4;
    char *name = NULL;
    s32 idx = 0;
    u8 buf[0x30];

    switch (ctx->unk5E) {
        case 0:
            name = D_mission_overlay_800A7844;
            break;
        case 1:
            name = D_mission_overlay_800A7844;
            idx = 1;
            break;
    }
    ctx->unk5E ^= 1;
    lookupHmtTextureByName(ctx->unk30, name, idx, buf, 0, 0);
    if (npcWingmanStateEffectShared(ctx, buf, 0.0f, ctx->unk53) == 1) {
        play3DSoundEvent(0, ctx, ctx->unk24, 20.0f, 0.2f, 0, 0x31, 0x64, 0x32);
    }
    return 0;
}

const u32 D_mission_overlay_800A7B04[] = { 0x10600001, 0x00000000, 0x8FC2001C };

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0D8450", npcTieVariantTickEffects);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0D8450", npcTieVariantSteerToward);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0D8450", npcTieVariantTickAttachmentEffect);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0D8450", npcTieVariantHandleDestruction);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0D8450", npcTieVariantUpdate);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0D8450", D_mission_overlay_800A7C0C);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0D8450", jtbl_mission_overlay_800A7C10);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0D8450", D_mission_overlay_800A7C34);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0D8450", D_mission_overlay_800A7C38);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0D8450", D_mission_overlay_800A7C3C);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0D8450", D_mission_overlay_800A7C40);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0D8450", D_mission_overlay_800A7C44);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0D8450", jtbl_mission_overlay_800A7C48);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0D8450", D_mission_overlay_800A7C5C);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0D8450", D_mission_overlay_800A7C60);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0D8450", D_mission_overlay_800A7C64);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0D8450", D_mission_overlay_800A7C68);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0D8450", D_mission_overlay_800A7C6C);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0D8450", D_mission_overlay_800A7C70);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0D8450", D_mission_overlay_800A7C74);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0D8450", D_mission_overlay_800A7C78);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0D8450", D_mission_overlay_800A7C7C);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0D8450", jtbl_mission_overlay_800A7C80);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0D8450", D_mission_overlay_800A7C98);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0D8450", D_mission_overlay_800A7C9C);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0D8450", D_mission_overlay_800A7CA0);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0D8450", D_mission_overlay_800A7CA4);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0D8450", D_mission_overlay_800A7CA8);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0D8450", D_mission_overlay_800A7CAC);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0D8450", D_mission_overlay_800A7CB0);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0D8450", D_mission_overlay_800A7CB4);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0D8450", D_mission_overlay_800A7CB8);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0D8450", D_mission_overlay_800A7CBC);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0D8450", D_mission_overlay_800A7CC0);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0D8450", D_mission_overlay_800A7CC4);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0D8450", D_mission_overlay_800A7CC8);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0D8450", D_mission_overlay_800A7CCC);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0D8450", D_mission_overlay_800A7CD0);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0D8450", D_mission_overlay_800A7CD4);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0D8450", D_mission_overlay_800A7CD8);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0D8450", D_mission_overlay_800A7CDC);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0D8450", D_mission_overlay_800A7CE0);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0D8450", D_mission_overlay_800A7CE4);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0D8450", D_mission_overlay_800A7CE8);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0D8450", D_mission_overlay_800A7CEC);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0D8450", D_mission_overlay_800A7CF0);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0D8450", D_mission_overlay_800A7CF4);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0D8450", D_mission_overlay_800A7CF8);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0D8450", npcRadarDishInit);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0D8450", D_mission_overlay_800A7D00);
