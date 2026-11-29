#include "common.h"
#include "common_types.h"

#include "main/7CEA0.h"

typedef struct {
    f32 x, y, z;
} Vec3s_7CEA0;

Vec3f D_main_800A0D90 = {0.0f, 0.0f, 1.0f};

struct D_main_800A0D9C_type {
    char *unk00[3];
    Vec3f unk0C;
    Vec3f unk18;
    f32 unk24;
    f32 unk28;
    f32 unk2C;
    f32 unk30;
    f32 unk34;
    f32 unk38;
};

struct D_main_800A0D9C_type D_main_800A0D9C[] = {
    {{"top_tran", "barrel_t", "rohr_tra"},
     {0.064567f, 7.99805f, -0.1937f}, {1.0f, 1.0f, 1.0f},
     10.0f, -181.0f, 181.0f, 0.0f, 60.0f, -2.0f},
    {{"top_tran", "barrel_t", "rohr_tra"},
     {1.74563f, 6.63377f, 0.0f}, {1.0f, 1.0f, 1.0f},
     10.0f, -181.0f, 181.0f, -10.0f, 181.0f, -2.0f},
    {{"top_tran", "barrel_t", "rohr_tra"},
     {0.0f, 0.0f, 0.802509f}, {1.0f, 1.0f, 1.0f},
     10.0f, -25.0f, 25.0f, -7.0f, 7.0f, -2.0f},
    {{"top_tran", "barrel_t", "rohr_tra"}, 
     {-3.30829f, 13.6873f, 0.0f}, {1.0f, 1.0f, 1.0f},
     10.0f, -181.0f, 181.0f, -20.0f, 70.0f, -2.0f},
    {{"top_tran", "larm_tra", "rarm_tra"},
     {-3.27379f, 5.40009f, 0.0f}, {1.0f, 1.0f, 1.0f},
     5.0f, -181.0f, 181.0f, 0.0f, 70.0f, 0.0f},
};

u32 data_pad_7CEA0[] = {
    0x00000000,
    0x24020271,
};

struct NpcTexEffectCtx {
    u8 pad00[0x24];
    f32 unk24[3];
    void *unk30;
    void *unk34;
    void *unk38;
    u8 pad3C[0x98 - 0x3C];
    s32 unk98;
    u8 pad9C[0xA4 - 0x9C];
    s16 unkA4;
};

struct NpcTexEffectOwner {
    u8 pad0[4];
    struct NpcTexEffectCtx *unk4;
};

extern char D_main_8003D69C[];
void lookupHmtTextureByName(void *, char *, s32, u8 *, void *, s32);
void setObjectSubstructF10IfReady(void *, f32, s32);
u8 stepAndTickProgressChannel(void *, u8 *, f32, s32, f32 *);
u16 triggerCueWithSlotEffect(void *, s32, u8 *, f32 *, s32, f32, f32);
struct Unk3DAudioNode;
struct Unk3DVecCopy;
s32 play3DSoundEvent(struct Unk3DAudioNode *, struct Unk3DVecCopy *, struct Unk3DVecCopy *, f32, f32, s32, u16, u8, u8);

struct TexEffTmpl_7CEA0 {
    u8 pad00[0x60];
    u8 unk60[0x98 - 0x60];
    f32 unk98;
    f32 unk9C;
    f32 unkA0;
    f32 unkA4;
};

struct TexEffObj_7CEA0 {
    u8 pad000[0x1A7];
    u8 unk1A7;
};

struct TexEffCtx_7CEA0 {
    u8 pad00[0x34];
    struct TexEffTmpl_7CEA0 *unk34;
    struct TexEffObj_7CEA0 *unk38;
    u8 pad3C[0x94 - 0x3C];
    f32 unk94;
    f32 unk98;
    s32 unk9C;
    s32 unkA0;
    s16 unkA4;
    u8 padA6[0xAC - 0xA6];
    s16 unkAC;
    s16 unkAE;
};

struct TexEffOwner_7CEA0 {
    u8 pad0[4];
    struct TexEffCtx_7CEA0 *unk4;
};

extern s32 D_main_bss_80137CE4;
s32 setNpcHealth();
void setObjectDetailLevel();
struct UnkActorMotion;
void initActorMotionParams(struct UnkActorMotion *, f32, f32, f32, f32);
void initObjectAnimSubstruct(u8 *, f32, f32, f32, f32, void *, s32, f32, f32, f32);
s32 npcTexturedEffectUpdate();
s32 npcTexturedEffectUpdateVariant();
s32 npcTexturedEffectUpdateConditional();
s32 npcTexturedEffectUpdateConditionalAlt();
s32 npcTexturedEffectUpdateWithSlotChain();

void initNpcTexturedEffectFromTemplate(struct TexEffOwner_7CEA0 *arg0) {
    struct TexEffCtx_7CEA0 *ctx = arg0->unk4;
    struct TexEffTmpl_7CEA0 *tmpl = ctx->unk34;
    f32 b;
    f32 a;
    f32 c;
    f32 d;

    ctx->unkAC = 0;
    ctx->unk38->unk1A7 = 1;
    setNpcHealth(ctx->unk38, tmpl->unk60, 0);
    ctx->unk94 = (D_main_bss_80137CE4 + (f32 *)tmpl)[0x88 / 4] * 30.0f;
    ctx->unk9C = 0;
    ctx->unkAE = 0;
    ctx->unk98 = 1.0f;
    a = (D_main_bss_80137CE4 + (f32 *)tmpl)[0x84 / 4];
    b = (D_main_bss_80137CE4 + (f32 *)tmpl)[0x8C / 4];
    c = (D_main_bss_80137CE4 + (f32 *)tmpl)[0x90 / 4];
    d = (D_main_bss_80137CE4 + (f32 *)tmpl)[0x94 / 4];
    if (ctx->unkA4 != 4) {
        if (b > 50.0f) {
            b = 50.0f;
        }
        if (d > 50.0f) {
            d = 50.0f;
        }
        if (a > 70.0f) {
            a = 70.0f;
        }
        if (c > 70.0f) {
            c = 70.0f;
        }
    }
    initActorMotionParams((struct UnkActorMotion *)ctx->unk38, a, b, c, d);
    switch (ctx->unkA4) {
        case 0:
            initObjectAnimSubstruct((u8 *)ctx->unk38, tmpl->unk98, tmpl->unk9C, tmpl->unkA0, tmpl->unkA4,
                                    npcTexturedEffectUpdate, 0, D_main_800A0D9C[ctx->unkA4].unk24, 15.0f, 0);
            break;
        case 1:
            initObjectAnimSubstruct((u8 *)ctx->unk38, tmpl->unk98, tmpl->unk9C, tmpl->unkA0, tmpl->unkA4,
                                    npcTexturedEffectUpdateConditionalAlt, 0, D_main_800A0D9C[ctx->unkA4].unk24,
                                    15.0f, 0);
            break;
        case 2:
            initObjectAnimSubstruct((u8 *)ctx->unk38, tmpl->unk98, tmpl->unk9C, tmpl->unkA0, tmpl->unkA4,
                                    npcTexturedEffectUpdateVariant, 0, D_main_800A0D9C[ctx->unkA4].unk24, 15.0f, 0);
            break;
        case 3:
            initObjectAnimSubstruct((u8 *)ctx->unk38, tmpl->unk98, tmpl->unk9C, tmpl->unkA0, tmpl->unkA4,
                                    npcTexturedEffectUpdateConditional, 0, D_main_800A0D9C[ctx->unkA4].unk24,
                                    15.0f, 0);
            break;
        case 4:
            initObjectAnimSubstruct((u8 *)ctx->unk38, tmpl->unk98, tmpl->unk9C, tmpl->unkA0, tmpl->unkA4,
                                    npcTexturedEffectUpdateWithSlotChain, 0, D_main_800A0D9C[ctx->unkA4].unk24,
                                    50.0f, 0);
            ctx->unkA0 = (D_main_bss_80137CE4 + (s32 *)tmpl)[0xA8 / 4];
            break;
    }
    setObjectDetailLevel(ctx->unk38, 1);
}

INCLUDE_RODATA("asm/nonmatchings/main/7CEA0", D_main_8003D69C);

s32 npcTexturedEffectUpdate(struct NpcTexEffectOwner *arg0) {
    struct NpcTexEffectCtx *ctx = arg0->unk4;
    u8 buf0[0x30];
    u8 buf1[0x30];
    u8 buf2[0x30];
    f32 t0;
    f32 t1;
    u8 r;

    lookupHmtTextureByName(ctx->unk30, D_main_8003D69C, 0, buf0, buf2, 0);
    lookupHmtTextureByName(ctx->unk30, D_main_8003D69C, 1, buf1, buf2, 1);
    r = stepAndTickProgressChannel(ctx->unk38, buf0, 0.5f, 0, &t0);
    if (r == 1 && stepAndTickProgressChannel(ctx->unk38, buf1, 0.5f, 0, &t1) == r) {
        triggerCueWithSlotEffect(ctx->unk38, 2, buf0, D_main_800A0D9C[ctx->unkA4].unk18, 0,
                                 D_main_800A0D9C[ctx->unkA4].unk24, t0);
        triggerCueWithSlotEffect(ctx->unk38, 2, buf1, D_main_800A0D9C[ctx->unkA4].unk18, 0,
                                 D_main_800A0D9C[ctx->unkA4].unk24, t1);
        play3DSoundEvent(0, (struct Unk3DVecCopy *)ctx, (struct Unk3DVecCopy *)ctx->unk24, 12.0f, 0.3f, 0, 0x16, 0x6E, 0x3C);
        ctx->unk98 = 0;
    }
    return 0;
}

s32 npcTexturedEffectUpdateVariant(struct NpcTexEffectOwner *arg0) {
    struct NpcTexEffectCtx *ctx = arg0->unk4;
    u8 buf0[0x30];
    u8 buf1[0x30];
    u8 buf2[0x30];
    f32 t0;
    f32 t1;
    u8 r;

    lookupHmtTextureByName(ctx->unk30, D_main_8003D69C, 0, buf0, buf2, 0);
    lookupHmtTextureByName(ctx->unk30, D_main_8003D69C, 1, buf1, buf2, 1);
    r = stepAndTickProgressChannel(ctx->unk38, buf0, 0.5f, 0, &t0);
    if (r == 1 && stepAndTickProgressChannel(ctx->unk38, buf1, 0.5f, 0, &t1) == r) {
        triggerCueWithSlotEffect(ctx->unk38, 2, buf0, D_main_800A0D9C[ctx->unkA4].unk18, 0,
                                 D_main_800A0D9C[ctx->unkA4].unk24, t0);
        triggerCueWithSlotEffect(ctx->unk38, 2, buf1, D_main_800A0D9C[ctx->unkA4].unk18, 0,
                                 D_main_800A0D9C[ctx->unkA4].unk24, t1);
        play3DSoundEvent(0, (struct Unk3DVecCopy *)ctx, (struct Unk3DVecCopy *)ctx->unk24, 12.0f, 0.3f, 0, 0x16, 0x6E, 0x3C);
        ctx->unk98 = 0;
    }
    return 0;
}

s32 npcTexturedEffectUpdateConditional(struct NpcTexEffectOwner *arg0, s32 arg1) {
    struct NpcTexEffectCtx *ctx = arg0->unk4;
    u8 buf[0x30];
    f32 t;

    if (arg1 != 2) {
        setObjectSubstructF10IfReady(ctx->unk38, 0.06666667f, 0);
        lookupHmtTextureByName(ctx->unk30, "a_b_c", arg1, buf, 0, 0);
    } else {
        lookupHmtTextureByName(ctx->unk30, "a_b_c", 2, buf, 0, 0);
    }
    if (stepAndTickProgressChannel(ctx->unk38, buf, 0.5f, 0, &t) == 1) {
        triggerCueWithSlotEffect(ctx->unk38, 2, buf, D_main_800A0D9C[ctx->unkA4].unk18, 0,
                                 D_main_800A0D9C[ctx->unkA4].unk24, t);
        play3DSoundEvent(0, (struct Unk3DVecCopy *)ctx, (struct Unk3DVecCopy *)ctx->unk24, 12.0f, 0.3f, 0, 0x16, 0x6E, 0x3C);
        ctx->unk98 = 0;
    }
    return 0;
}

s32 npcTexturedEffectUpdateConditionalAlt(struct NpcTexEffectOwner *arg0, s32 arg1) {
    struct NpcTexEffectCtx *ctx = arg0->unk4;
    u8 buf[0x30];
    f32 t;

    switch (arg1) {
        case 0:
            setObjectSubstructF10IfReady(ctx->unk38, 0.033333335f, 0);
        case 1:
            lookupHmtTextureByName(ctx->unk30, D_main_8003D69C, arg1, buf, 0, 0);
    }
    if (stepAndTickProgressChannel(ctx->unk38, buf, 0.5f, 0, &t) == 1) {
        triggerCueWithSlotEffect(ctx->unk38, 2, buf, D_main_800A0D9C[ctx->unkA4].unk18, 0,
                                 D_main_800A0D9C[ctx->unkA4].unk24, t);
        play3DSoundEvent(0, (struct Unk3DVecCopy *)ctx, (struct Unk3DVecCopy *)ctx->unk24, 12.0f, 0.3f, 0, 0x16, 0x6E, 0x3C);
        ctx->unk98 = 0;
    }
    return 0;
}

struct SlotChainTmpl_7CEA0 {
    u8 pad00[0xAC];
    s32 unkAC;
    s32 unkB0[1];
    f32 unkB4;
    f32 unkB8;
    s32 unkBC;
    s32 unkC0;
    s32 unkC4;
};

struct SlotChainCtx_7CEA0 {
    u8 pad00[0x24];
    f32 unk24[3];
    void *unk30;
    struct SlotChainTmpl_7CEA0 *unk34;
    void *unk38;
    u8 pad3C[0xA0 - 0x3C];
    s32 unkA0;
    s16 unkA4;
    u8 padA6[0xAE - 0xA6];
    s16 unkAE;
};

struct SlotChainOwner_7CEA0 {
    u8 pad0[4];
    struct SlotChainCtx_7CEA0 *unk4;
};

struct SlotChainEvent_7CEA0 {
    s16 unk0;
    s16 unk2;
    f32 unk4;
    s32 unk8;
    s32 unkC;
    f32 unk10;
    u8 unk14;
    f32 unk18;
};

extern s32 gObjectiveCounts[0x80];
extern u8 gObjectiveBooleans[0x80];
extern s32 D_main_bss_80137CE4;
f32 *getObjectMeshTransformOrLocal(void *, u8 *);
s16 getObjectNpcTypeId(void *);
s32 slotDispatcherIter(u16, s32, void *);

s32 npcTexturedEffectUpdateWithSlotChain(struct SlotChainOwner_7CEA0 *arg0) {
    struct SlotChainCtx_7CEA0 *ctx = arg0->unk4;
    struct SlotChainTmpl_7CEA0 *tmpl;
    u8 buf[0x30];
    struct SlotChainEvent_7CEA0 ev;
    f32 t;
    char done; /* needed to match: char, not s32 */
    u16 slot;
    f32 *m;
    f32 f;

    tmpl = ctx->unk34;
    done = 0;
    if (tmpl->unkBC != 0 && gObjectiveBooleans[tmpl->unkBC - 1] == 0) {
        return done;
    }
    if (tmpl->unkC0 != 0 && gObjectiveCounts[tmpl->unkC0 - 1] < tmpl->unkC4) {
        return 0;
    }
    m = getObjectMeshTransformOrLocal(ctx->unk38, buf);
    if (ctx->unk34->unkB4 * 0.25f < m[1]) {
        return 0;
    }
    lookupHmtTextureByName(ctx->unk30, ctx->unkAE < 2 ? D_main_8003D69C : "c_d", ctx->unkAE & 1, buf, 0, 0);
    ctx->unkAE = (ctx->unkAE + 1) % 4;
    if (stepAndTickProgressChannel(ctx->unk38, buf, 0.5f, 0, &t) != 1) {
        return done;
    }
    ev.unk0 = 0;
    ev.unk2 = getObjectNpcTypeId(ctx->unk38);
    ev.unk4 = 0.0f;
    f = (D_main_bss_80137CE4 + (s32 *)ctx->unk34)[0xB0 / 4] * 0.033333335f;
    ev.unk8 = 0;
    ev.unkC = 0;
    ev.unk10 = -1.0f;
    ev.unk14 = 0;
    ev.unk4 = f;
    slot = triggerCueWithSlotEffect(ctx->unk38, 0xB, buf, D_main_800A0D9C[ctx->unkA4].unk18, 0,
                                    D_main_800A0D9C[ctx->unkA4].unk24, t);
    if (ctx->unk34->unkAC != 0) {
        slotDispatcherIter(slot, 0xA, &ev);
        ev.unk0 = 4;
        ev.unk18 = ctx->unk34->unkB8;
        slotDispatcherIter(slot, 0xA, &ev);
    }
    play3DSoundEvent(0, (struct Unk3DVecCopy *)ctx, (struct Unk3DVecCopy *)ctx->unk24, 12.0f, 0.3f, 0, 0x16, 0x6E, 0x3C);
    if (--ctx->unkA0 == 0) {
        done = 1;
    }
    return done;
}

struct AimCtx_7CEA0 {
    u8 pad00[0x38];
    void *unk38;
    u8 pad3C[0x84 - 0x3C];
    f32 unk84;
    u8 pad88[4];
    f32 unk8C;
    f32 unk90;
    f32 unk94;
    u8 pad98[0xA4 - 0x98];
    s16 unkA4;
};

u8 isPendingChildNpcActive(void *);
u8 computeActorAnchorDeltaAfterLOS(void *);
void clearPendingChildNpc(void *);
void computeAnchorRelativePositionByDistanceRatio(void *, f32 *, f32, f32 *);
void mat34CrossRowsAndCopyPos(void *, void *, f32);
void mat3x3InverseInto(void *, void *);
void transformVec3ByMat34(void *, f32 *, f32 *);
void vec3NormalizeInto(f32 *, f32 *);
void buildRotationMatrixSlot0(void *, f32);
void buildRotationMatrixSlot1(void *, f32);
void composeRotationMatrixSlot1(f32 (*)[3], f32);
f32 vec3Dot(Vec3f, Vec3f);
void vec3Cross(Vec3f, Vec3f, Vec3f);
f32 vec3Length(Vec3f);
f32 constMinusSinfApprox(f32);
f32 normalize_vector(f32 *);
void quatFromAxisAngle(f32 *, f32 *, f32);
void rotateVec3ByQuat(Vec4f, Vec3f, Vec3f);

void aimOrientNpcTowardTarget(struct AimCtx_7CEA0 *arg0, f32 arg1) {
    f32 m[4][3];
    f32 inv[4][3];
    f32 dir[3];
    f32 fwd[3];
    f32 rel[3];
    u8 buf[0x30];
    f32 axis[3];
    f32 q[4];
    f32 cr[3];
    Vec3s_7CEA0 a;
    Vec3s_7CEA0 b;
    f32 ang;
    f32 lim;
    f32 dot;
    f32 len;
    u8 r;

    r = isPendingChildNpcActive(arg0->unk38);
    if (r == 1 && computeActorAnchorDeltaAfterLOS(arg0->unk38) == r) {
        computeAnchorRelativePositionByDistanceRatio(arg0, getObjectMeshTransformOrLocal(arg0->unk38, buf),
                                                     D_main_800A0D9C[arg0->unkA4].unk24, rel);
        mat34CrossRowsAndCopyPos(m, arg0, 1.0f);
        mat3x3InverseInto(inv, m);
        transformVec3ByMat34(inv, rel, fwd);
        fwd[0] += D_main_800A0D9C[arg0->unkA4].unk0C[0] * arg0->unk84;
        fwd[1] += D_main_800A0D9C[arg0->unkA4].unk0C[1] * arg0->unk84;
        fwd[2] += D_main_800A0D9C[arg0->unkA4].unk0C[2] * arg0->unk84;
        vec3NormalizeInto(dir, fwd);
        buildRotationMatrixSlot0(m, arg0->unk90);
        composeRotationMatrixSlot1(m, arg0->unk8C);
        transformVec3ByMat34(m, D_main_800A0D90, fwd);
        ang = constMinusSinfApprox(vec3Dot(fwd, dir)) * 57.29578f;
        if (ang > 0.001f) {
            lim = arg0->unk94 * arg1;
            if (lim < ang) {
                ang = lim;
            }
            vec3Cross(axis, fwd, dir);
            normalize_vector(axis);
            quatFromAxisAngle(q, axis, ang);
            rotateVec3ByQuat(q, fwd, dir);
            axis[1] = 0.0f;
            axis[0] = dir[0];
            axis[2] = dir[2];
            ang = constMinusSinfApprox(vec3Dot(D_main_800A0D90, axis) / (vec3Length(D_main_800A0D90) * vec3Length(axis))) * 57.29578f;
            a = *(Vec3s_7CEA0 *)D_main_800A0D90;
            a.y = 0.0f;
            b = *(Vec3s_7CEA0 *)axis;
            b.y = 0.0f;
            vec3Cross(cr, (f32 *)&a, (f32 *)&b);
            if (!(cr[1] >= 0.0f)) {
                ang = -ang;
            }
            buildRotationMatrixSlot1(m, -ang);
            transformVec3ByMat34(m, dir, axis);
            axis[0] = 0.0f;
            arg0->unk8C = ang;
            len = constMinusSinfApprox(vec3Dot(D_main_800A0D90, axis) / (vec3Length(D_main_800A0D90) * vec3Length(axis))) * 57.29578f;
            if (!(axis[1] <= 0.0f)) {
                len = -len;
            }
            arg0->unk90 = len;
            if (D_main_800A0D9C[arg0->unkA4].unk2C < arg0->unk8C) {
                arg0->unk8C = D_main_800A0D9C[arg0->unkA4].unk2C;
            } else if (arg0->unk8C < D_main_800A0D9C[arg0->unkA4].unk28) {
                arg0->unk8C = D_main_800A0D9C[arg0->unkA4].unk28;
            }
            if (D_main_800A0D9C[arg0->unkA4].unk34 < arg0->unk90) {
                arg0->unk90 = D_main_800A0D9C[arg0->unkA4].unk34;
            } else if (arg0->unk90 < D_main_800A0D9C[arg0->unkA4].unk30) {
                arg0->unk90 = D_main_800A0D9C[arg0->unkA4].unk30;
            }
        }
    } else {
        clearPendingChildNpc(arg0->unk38);
    }
}

struct WalkerObj_7CEA0 {
    u8 pad000[0x198];
    u16 unk198;
};

void zmemcpy(u8 *, u8 *, u32);

struct DatEmitterTmpl_7CEA0 {
    u8 pad00[0x28];
    f32 unk28;
    u8 pad2C[0xBC - 0x2C];
    u8 unkBC[0x10];
    u8 padCC[0xE4 - 0xCC];
    s32 unkE4;
    s32 unkE8;
    s32 unkEC;
    s32 unkF0;
    s32 unkF4;
};

struct DatEmitterCtx_7CEA0 {
    u8 pad00[0x30];
    void *unk30;
    struct DatEmitterTmpl_7CEA0 *unk34;
    struct WalkerObj_7CEA0 *unk38;
    u8 pad3C[0x1B4 - 0x3C];
    u16 unk1B4;
    u16 unk1B6[0x20];
    u16 unk1F6;
};

struct AVEmitterSpawn_7CEA0 {
    void *unk00;
    u8 unk04[0x30];
    f32 unk34;
    u16 unk38;
    s16 unk3A;
    u8 pad3C[4];
};

struct ShieldSpawn_7CEA0 {
    u8 unk00[0x30];
    f32 unk30;
    u8 unk34[0x10];
    u16 unk44;
    u8 pad46[2];
};

struct NpcCtx19_7CEA0 {
    u8 pad00[0xC];
    void *unk0C;
    u8 pad10[0x19 - 0x10];
    u8 unk19;
};

void *getLevelDatItemByName(char *);
struct NpcCtx19_7CEA0 *getNpcContextByIndex(u16);
u8 readFirstNameTreeEntry(void *, u8 *);
u8 readFirstNameTreeEntryFromNode(u8 *);
struct D_80130BB8_type;
u16 spawnNpcOfType(s32 (*)(struct D_80130BB8_type *, u16, void *), void *, u32, u8);
s32 attachedAudioVisualEmitterNpcHandler(u8 *, u16, u8 *);
struct VortexSelf_7CEA0;
s32 npcShieldGeneratorUpdate(struct VortexSelf_7CEA0 *, u16, void *);

INCLUDE_ASM("asm/nonmatchings/main/7CEA0", spawnDatDrivenAudioVisualEmitters);

#if 0
// NON_MATCHING: score 15 - only the loop-invariant lui of attachedAudioVisualEmitterNpcHandler is not hoisted into s3 (frame 0xE0 vs 0xE8); rate store order and &av hoist are right
void spawnDatDrivenAudioVisualEmitters(struct DatEmitterCtx_7CEA0 *arg0) {
    u8 name[0x10];
    struct AVEmitterSpawn_7CEA0 av;
    struct ShieldSpawn_7CEA0 sh;
    void *items[5];
    f32 rate;
    s32 i;
    u16 slot;
    u32 tag;
    u8 ok;
    struct AVEmitterSpawn_7CEA0 *pav;

    rate = 0.033333335f;
    do { // needed to match: keeps the rate store first and its lwc1 above the prologue
        av.unk34 = arg0->unk34->unk28;
    } while (0);
    items[0] = getLevelDatItemByName((char *)(arg0->unk34->unkE4 + (s32)arg0->unk34));
    items[1] = getLevelDatItemByName((char *)(arg0->unk34->unkE8 + (s32)arg0->unk34));
    items[2] = getLevelDatItemByName((char *)(arg0->unk34->unkEC + (s32)arg0->unk34));
    items[3] = getLevelDatItemByName((char *)(arg0->unk34->unkF0 + (s32)arg0->unk34));
    items[4] = getLevelDatItemByName((char *)(arg0->unk34->unkF4 + (s32)arg0->unk34));
    av.unk38 = arg0->unk38->unk198;
    for (i = 0; i < 5; i++) {
        if (items[i] == NULL) {
            return;
        }
    }
    arg0->unk1B4 = 0;
    for (ok = readFirstNameTreeEntry(arg0->unk30, name); ok != 0; ok = readFirstNameTreeEntryFromNode(name)) {
        pav = &av; // needed to match: long-lived &av is what makes loop.c hoist it into s2
        lookupHmtTextureByName(arg0->unk30, (char *)name, 0, av.unk04, 0, 0);
        tag = *(u32 *)name & ~0xFF;
        if (tag == 0x73707400) {
            av.unk3A = 3;
            av.unk00 = items[4];
        } else if (tag == 0x62746D00) {
            av.unk3A = 4;
            av.unk00 = items[3];
        } else if (tag == 0x73646800) {
            av.unk3A = 2;
            av.unk00 = items[1];
        } else if (tag == 0x74707400) {
            av.unk3A = 0;
            av.unk00 = items[0];
        } else if (tag == 0x62746700) {
            av.unk3A = 1;
            av.unk00 = items[2];
        } else {
            continue;
        }
        slot = spawnNpcOfType(attachedAudioVisualEmitterNpcHandler, pav, 2,
                              getNpcContextByIndex(arg0->unk38->unk198)->unk19 + 1);
        if (slot != 0xFFFF) {
            slotDispatcherIter(slot, 3, &rate);
            arg0->unk1B6[(s16)arg0->unk1B4++] = slot;
        }
    }
    zmemcpy((u8 *)sh.unk34, (u8 *)arg0->unk34->unkBC, 0x10);
    sh.unk30 = arg0->unk34->unk28;
    sh.unk44 = arg0->unk38->unk198;
    lookupHmtTextureByName(arg0->unk30, "shld", 0, sh.unk00, 0, 0);
    arg0->unk1F6 = spawnNpcOfType(npcShieldGeneratorUpdate, &sh, 2, getNpcContextByIndex(arg0->unk38->unk198)->unk19 + 1);
    slotDispatcherIter(arg0->unk1F6, 3, &rate);
}
#endif

struct HmtTex_7CEA0 {
    f32 pos[3];
    f32 unk0C[3];
    f32 rot[3];
    f32 unk24[3];
};

struct VortexSpawn_7CEA0 {
    struct HmtTex_7CEA0 tex;
    f32 scale[3];
    u16 parent;
    s16 idx;
    void *src;
    u8 pad34[4];
};

struct HeavyEmitterSpawn_7CEA0 {
    struct HmtTex_7CEA0 tex;
    f32 scale[3];
    u16 parent;
    char *name;
    u8 pad44[4];
};

struct NamedEmitterTmpl_7CEA0 {
    u8 pad00[0x28];
    f32 unk28;
    f32 unk2C;
    f32 unk30;
};

struct NamedEmitterCtx_7CEA0 {
    f32 unk00[3];
    u8 pad0C[0x30 - 0xC];
    void *unk30;
    struct NamedEmitterTmpl_7CEA0 *unk34;
    struct WalkerObj_7CEA0 *unk38;
    u8 pad3C[0xA8 - 0x3C];
    f32 unkA8[4][3];
    u8 padD8[0xFC - 0xD8];
    u16 unkFC[4];
    u16 unk104[4];
    u16 unk10C[4];
    u16 unk114[4];
    u16 unk11C[4];
};

extern u8 D_main_bss_80130B39;
void mat34CrossRowsAndCopyPos(void *, void *, f32);
void mat3x3InverseInto(void *, void *);
void transformVec3ByMat34(void *, f32 *, f32 *);
u16 spawnInheritedNpcVariantB(u16, void *);
int sprintf(char *, const char *, ...);
struct VortexSelf_7CEA0;
s32 npcVortexUpdate(struct VortexSelf_7CEA0 *, u16, void *);
s32 heavyAttachedAudioEmitterNpcHandler();

/* v.src is set only in cinematic mode (D_main_bss_80130B39 != 0), as in the original. npcVortexUpdate copies it
 * to s->unk9C on message 1 but reads unk9C only under the same flag (message 3). The flag is set for the whole
 * of cinematicLoopBody and cleared after its resources are freed, so it cannot change while a vortex lives. */
void spawnNamedTexturedEmitterNpc(struct NamedEmitterCtx_7CEA0 *arg0, void *arg1) {
    char name[8];
    f32 rel[3];
    f32 m[4][3];
    f32 inv[4][3];
    struct VortexSpawn_7CEA0 v;
    struct HeavyEmitterSpawn_7CEA0 h;
    f32 rate;
    s32 i;
    void *src;

    rate = 0.033333335f;
    if (D_main_bss_80130B39 == 0) {
        v.scale[0] = arg0->unk34->unk28 * 100.0f;
        v.scale[1] = arg0->unk34->unk28 * 100.0f;
        v.scale[2] = arg0->unk34->unk28 * 100.0f;
        v.parent = arg0->unk38->unk198;
    } else {
        v.parent = 0xFFFF;
        v.src = arg1;
        v.scale[0] = 5.0f;
        v.scale[1] = 5.0f;
        v.scale[2] = 5.0f;
    }
    for (i = 0; i < 4; i++) {
        src = arg1;
        name[0] = '0';
        name[1] = i + '1';
        name[2] = 0;
        if (D_main_bss_80130B39 == 0) {
            src = arg0->unk30;
        }
        lookupHmtTextureByName(src, name, 0, (u8 *)&v.tex, 0, 0);
        v.idx = i;
        v.tex.rot[0] = -v.tex.rot[0];
        v.tex.rot[1] = -v.tex.rot[1];
        v.tex.rot[2] = -v.tex.rot[2];
        if (D_main_bss_80130B39 == 0) {
            arg0->unkFC[i] = spawnNpcOfType((s32 (*)(struct D_80130BB8_type *, u16, void *))npcVortexUpdate, &v, 4, getNpcContextByIndex(arg0->unk38->unk198)->unk19 + 1);
            slotDispatcherIter(arg0->unkFC[i], 3, &rate);
            arg0->unk104[i] = 0xFFFF;
        } else {
            slotDispatcherIter(spawnNpcOfType((s32 (*)(struct D_80130BB8_type *, u16, void *))npcVortexUpdate, &v, 4, 0x56), 3, &rate);
        }
        if (D_main_bss_80130B39 == 0) {
            v.tex.pos[1] -= v.scale[1] * 0.25f;
            arg0->unk114[i] = spawnInheritedNpcVariantB(arg0->unk38->unk198, &v);
            mat34CrossRowsAndCopyPos(m, arg0, 1.0f);
            m[3][0] = m[3][1] = m[3][2] = 0.0f;
            mat3x3InverseInto(inv, m);
            rel[0] = v.tex.pos[0] - arg0->unk00[0];
            rel[1] = v.tex.pos[1] - arg0->unk00[1];
            rel[2] = v.tex.pos[2] - arg0->unk00[2];
            transformVec3ByMat34(inv, rel, arg0->unkA8[i]);
            h.scale[0] = arg0->unk34->unk28 * 100.0f;
            h.scale[1] = arg0->unk34->unk2C * 100.0f;
            h.scale[2] = arg0->unk34->unk30 * 100.0f;
            h.parent = arg0->unk38->unk198;
            h.name = name;
            sprintf(name, "wshld%d", i + 1);
            h.tex = v.tex;
            h.tex.pos[1] += h.scale[1] * 0.08f;
            arg0->unk10C[i] = spawnNpcOfType((s32 (*)(struct D_80130BB8_type *, u16, void *))heavyAttachedAudioEmitterNpcHandler, &h, 4,
                                             getNpcContextByIndex(arg0->unk38->unk198)->unk19 + 1);
            slotDispatcherIter(arg0->unk10C[i], 3, &rate);
            arg0->unk11C[i] = 0xFFFF;
        }
    }
}

INCLUDE_RODATA("asm/nonmatchings/main/7CEA0", D_main_8003D708);

struct QuatPhaseCtx_7CEA0 {
    f32 unk00[3];
    f32 unk0C[3];
    f32 unk18[3];
    u8 pad24[0x5C - 0x24];
    f32 unk5C;
    f32 unk60;
    f32 unk64;
    f32 unk68;
    f32 unk6C;
    f32 unk70[4];
    f32 unk80[4];
    f32 unk90[3];
    u8 pad9C[0xA8 - 0x9C];
    f32 unkA8[3];
    f32 unkB4[3];
    f32 unkC0[3];
    f32 unkCC[3];
    u8 unkD8;
    u8 unkD9;
    u8 padDA[0xF9 - 0xDA];
    u8 unkF9;
    s16 unkFA;
};

f32 sinf(f32);
void slerpQuaternions(f32 *, f32 *, f32, f32 *);
void quatFromAxisAngleSafe(Vec4f, Vec3f, f32);
void orthonormalizeFrame(void *);

INCLUDE_ASM("asm/nonmatchings/main/7CEA0", npcQuatOrientedMultiPhaseUpdate);

#if 0
// NON_MATCHING: score 26 - regalloc only: p (quat ptr) and &tmp swap s0/s1 (local-alloc gives the join-block &tmp temp s0 first); split p per case, qp pointer, inline rotate helper, permuter 900s all ruled out
void npcQuatOrientedMultiPhaseUpdate(struct QuatPhaseCtx_7CEA0 *arg0, f32 arg1) {
    f32 *p;
    f32 m[4][3];
    f32 q[4];
    Vec3s_7CEA0 tmp;
    f32 a[3];
    f32 b[3];
    s32 flags;
    f32 ang;

    mat34CrossRowsAndCopyPos(m, arg0, 1.0f);
    switch (arg0->unkFA) {
        case 0:
            break;
        case 1:
            arg0->unkD8 = arg0->unkF9;
            if (arg0->unkF9 & 5) {
                if (arg0->unkF9 & 1) {
                    transformVec3ByMat34(m, arg0->unkB4, a);
                    transformVec3ByMat34(m, arg0->unkCC, b);
                } else {
                    transformVec3ByMat34(m, arg0->unkB4, b);
                    transformVec3ByMat34(m, arg0->unkCC, a);
                }
            } else if (arg0->unkF9 & 2) {
                transformVec3ByMat34(m, arg0->unkA8, b);
                transformVec3ByMat34(m, arg0->unkC0, a);
            } else {
                transformVec3ByMat34(m, arg0->unkA8, a);
                transformVec3ByMat34(m, arg0->unkC0, b);
            }
            arg0->unk90[0] = b[0] - a[0];
            arg0->unk90[1] = b[1] - a[1];
            arg0->unk90[2] = b[2] - a[2];
            arg0->unk60 += arg1 * arg0->unk64;
            if (arg0->unk60 > 0.5f) {
                arg0->unk60 = 0.5f;
            }
            arg0->unk5C = sinf(arg0->unk60 * 3.1415927f) * arg0->unk68;
            p = arg0->unk70;
            quatFromAxisAngleSafe(p, arg0->unk90, arg0->unk5C);
            rotateVec3ByQuat(p, arg0->unk0C, (f32 *)&tmp);
            *(Vec3s_7CEA0 *)arg0->unk0C = tmp;
            rotateVec3ByQuat(p, arg0->unk18, (f32 *)&tmp);
            *(Vec3s_7CEA0 *)arg0->unk18 = tmp;
            break;
        case 2:
            switch (arg0->unkF9) {
                case 3:
                    transformVec3ByMat34(m, arg0->unkA8, b);
                    transformVec3ByMat34(m, arg0->unkB4, a);
                    arg0->unkD9 = 1;
                    break;
                case 12:
                    transformVec3ByMat34(m, arg0->unkA8, a);
                    transformVec3ByMat34(m, arg0->unkB4, b);
                    arg0->unkD9 = 1;
                    break;
                case 6:
                    transformVec3ByMat34(m, arg0->unkB4, a);
                    transformVec3ByMat34(m, arg0->unkC0, b);
                    arg0->unkD9 = 1;
                    break;
                case 9:
                    transformVec3ByMat34(m, arg0->unkB4, b);
                    transformVec3ByMat34(m, arg0->unkC0, a);
                    arg0->unkD9 = 1;
                    break;
                case 5:
                    if (arg0->unkD8 & 1) {
                        transformVec3ByMat34(m, arg0->unkA8, a);
                        transformVec3ByMat34(m, arg0->unkC0, b);
                    } else {
                        transformVec3ByMat34(m, arg0->unkA8, b);
                        transformVec3ByMat34(m, arg0->unkC0, a);
                    }
                    break;
                case 10:
                    if (arg0->unkD8 & 2) {
                        transformVec3ByMat34(m, arg0->unkB4, b);
                        transformVec3ByMat34(m, arg0->unkCC, a);
                    } else {
                        transformVec3ByMat34(m, arg0->unkB4, a);
                        transformVec3ByMat34(m, arg0->unkCC, b);
                    }
                    break;
            }
            arg0->unk90[0] = b[0] - a[0];
            arg0->unk90[1] = b[1] - a[1];
            arg0->unk90[2] = b[2] - a[2];
            arg0->unk60 += arg1 * arg0->unk64;
            if (arg0->unk60 > 0.5f) {
                if (arg0->unkD9 == 0) {
                    arg0->unk60 = arg0->unk60 - 2.0f;
                } else {
                    arg0->unk60 = 0.5f;
                }
            }
            ang = sinf(arg0->unk60 * 3.1415927f) * arg0->unk68;
            arg0->unk5C = ang;
            arg0->unk6C += arg1 * arg0->unk64;
            if (arg0->unk6C < 1.0f) {
                quatFromAxisAngleSafe(arg0->unk80, arg0->unk90, ang);
                p = q;
                slerpQuaternions(arg0->unk70, arg0->unk80, arg0->unk6C, p);
            } else {
                p = arg0->unk70;
                quatFromAxisAngleSafe(p, arg0->unk90, arg0->unk5C);
            }
            rotateVec3ByQuat(p, arg0->unk0C, (f32 *)&tmp);
            *(Vec3s_7CEA0 *)arg0->unk0C = tmp;
            rotateVec3ByQuat(p, arg0->unk18, (f32 *)&tmp);
            *(Vec3s_7CEA0 *)arg0->unk18 = tmp;
            break;
        case 3:
        case 4:
            arg0->unkD9 = 1;
            arg0->unk60 += arg1 * arg0->unk64;
            if (arg0->unk60 > 0.5f) {
                arg0->unk60 = 0.5f;
            }
            ang = sinf(arg0->unk60 * 3.1415927f) * arg0->unk68;
            arg0->unk5C = ang;
            arg0->unk6C += arg1 * arg0->unk64;
            if (arg0->unk6C < 1.0f) {
                quatFromAxisAngleSafe(arg0->unk80, arg0->unk90, ang);
                p = q;
                slerpQuaternions(arg0->unk70, arg0->unk80, arg0->unk6C, p);
            } else {
                p = arg0->unk70;
                quatFromAxisAngleSafe(p, arg0->unk90, arg0->unk5C);
            }
            rotateVec3ByQuat(p, arg0->unk0C, (f32 *)&tmp);
            *(Vec3s_7CEA0 *)arg0->unk0C = tmp;
            rotateVec3ByQuat(p, arg0->unk18, (f32 *)&tmp);
            *(Vec3s_7CEA0 *)arg0->unk18 = tmp;
            orthonormalizeFrame(arg0);
            break;
    }
}
#endif

struct BurstTemplate_7CEA0 {
    f32 unk00;
    Vec3s_7CEA0 pos;
    f32 unk10;
    f32 unk14;
    f32 unk18;
    f32 unk1C;
    f32 unk20;
    f32 unk24;
    f32 unk28;
    f32 unk2C;
    f32 unk30;
    f32 unk34;
    f32 unk38;
    s16 unk3C;
    s16 unk3E;
    f32 unk40;
    f32 unk44;
    f32 unk48;
    f32 unk4C;
    f32 unk50;
    f32 unk54;
    f32 unk58;
    f32 unk5C;
    s32 unk60;
    s32 unk64;
    void *unk68;
    u8 unk6C;
    u8 unk6D;
    s16 unk6E;
    s16 unk70;
    s16 unk72;
    s16 unk74;
    s32 unk78;
    s16 unk7C;
};

extern s32 D_main_bss_80130C08;
extern u8 D_main_bss_80138058[];
extern u8 D_main_bss_801398C0[];
extern u8 D_main_bss_80139920[];
s32 isTerrainCellBlockedAtWorldXz(f32, f32, void *);
u16 spawnRandomBurstNpcVariantWrapper(struct BurstTemplate_7CEA0 *);

void emitPresetSparkBurst(f32 *arg0) {
    struct BurstTemplate_7CEA0 tmpl;
    f32 a;
    f32 b;
    u8 *pal;

    a = 10.0f;
    b = 15.0f;
    tmpl.unk00 = 5.0f;
    tmpl.pos = *(Vec3s_7CEA0 *)arg0;
    tmpl.unk10 = 0.0f;
    tmpl.unk14 = -3.0f;
    tmpl.unk18 = 0.0f;
    tmpl.unk1C = 0.0f;
    tmpl.unk20 = 0.0f;
    tmpl.unk24 = 0.0f;
    tmpl.unk28 = 1.0f;
    tmpl.unk2C = 1.0f;
    tmpl.unk30 = 0.0f;
    tmpl.unk34 = 0.0f;
    tmpl.unk38 = 0.1f;
    tmpl.unk3C = 0;
    tmpl.unk3E = 0;
    tmpl.unk40 = 2.0f;
    tmpl.unk44 = 0.0f;
    tmpl.unk48 = 0.0f;
    tmpl.unk4C = 3.0f;
    tmpl.unk50 = 0.0f;
    tmpl.unk54 = 0.8f;
    tmpl.unk58 = 1.0f;
    tmpl.unk5C = 0.0f;
    tmpl.unk64 = D_main_bss_80130C08 + 0x1C;
    tmpl.unk6C = 1;
    if (isTerrainCellBlockedAtWorldXz(arg0[0], arg0[2], D_main_bss_80138058) == 0) {
        pal = D_main_bss_80139920;
    } else {
        pal = D_main_bss_801398C0;
    }
    tmpl.unk68 = pal;
    tmpl.unk6D = 0x10;
    tmpl.unk70 = (u32)(a * 256.0f);
    tmpl.unk72 = (u32)(b * 256.0f);
    tmpl.unk74 = 4;
    tmpl.unk78 = 0x09000000;
    tmpl.unk7C = 1;
    spawnRandomBurstNpcVariantWrapper(&tmpl);
}

struct WalkerCtx_7CEA0 {
    f32 unk00[3];
    u8 pad0C[0x24 - 0xC];
    f32 unk24[3];
    u8 pad30[0x38 - 0x30];
    struct WalkerObj_7CEA0 *unk38;
    u8 pad3C[0x40 - 0x3C];
    f32 unk40;
    f32 unk44;
    f32 unk48;
    u8 pad4C[0x114 - 0x4C];
    u16 unk114[4];
    u8 pad11C[0x1B2 - 0x11C];
    s16 unk1B2;
    s16 unk1B4;
    u16 unk1B6[1];
    u8 pad1B8[0x1F8 - 0x1B8];
    u8 unk1F8[0x30];
};

void computeWalkerLimbStrideTargets(u16, f32 *, f32 *, f32 *, f32);
f32 wrapAngleToCyclicRange(f32, f32, void *, s32);

void updateWalkerLegStrideAndDust(struct WalkerCtx_7CEA0 *arg0) {
    f32 base[3];
    f32 a[3];
    f32 b[3];
    f32 p[3];
    s32 i;
    f32 fi;

    computeWalkerLimbStrideTargets(arg0->unk38->unk198, base, a, b, 1.05f);
    for (i = 0; i < 3; i++) {
        fi = i;
        p[0] = base[0] + a[0] / 3.0f * fi;
        p[2] = base[2] + a[2] / 3.0f * fi;
        p[1] = wrapAngleToCyclicRange(p[0], p[2], D_main_bss_80138058, 0);
        emitPresetSparkBurst(p);
        p[0] = base[0] + b[0] + a[0] / 3.0f * fi;
        p[2] = base[2] + b[2] + a[2] / 3.0f * fi;
        p[1] = wrapAngleToCyclicRange(p[0], p[2], D_main_bss_80138058, 0);
        emitPresetSparkBurst(p);
    }
    for (i = 1; i < 4; i++) {
        fi = i;
        p[0] = base[0] + b[0] / 5.0f * fi;
        p[2] = base[2] + b[2] / 5.0f * fi;
        p[1] = wrapAngleToCyclicRange(p[0], p[2], D_main_bss_80138058, 0);
        emitPresetSparkBurst(p);
        p[0] = base[0] + a[0] + b[0] / 5.0f * fi;
        p[2] = base[2] + a[2] + b[2] / 5.0f * fi;
        p[1] = wrapAngleToCyclicRange(p[0], p[2], D_main_bss_80138058, 0);
        emitPresetSparkBurst(p);
    }
}

struct WalkerEvent_7CEA0 {
    u16 unk0;
    u16 unk2;
    u16 unk4;
    u16 unk6;
    s32 unk8;
};

void zmemcpy(u8 *, u8 *, u32);
void destroyNpcSlotByIndex(u16);
s32 slotDispatcherIter(u16, s32, void *);

static inline void walkerStepSound(struct WalkerCtx_7CEA0 *a, s32 id) {
    play3DSoundEvent(0, (struct Unk3DVecCopy *)a, (struct Unk3DVecCopy *)a->unk24, 25.0f, 0.8f, 0, id, 0x7F, 0x64);
}

void npcWalkerUpdate(struct WalkerCtx_7CEA0 *arg0, f32 arg1) {
    struct WalkerEvent_7CEA0 ev;
    s32 i;
    f32 g;

    zmemcpy((u8 *)arg0, (u8 *)arg0->unk1F8, 0x30);
    arg0->unk24[1] += arg1 * 0.7f;
    arg0->unk00[0] += arg0->unk24[0] * arg1;
    arg0->unk00[1] += arg0->unk24[1] * arg1;
    arg0->unk00[2] += arg0->unk24[2] * arg1;
    g = wrapAngleToCyclicRange(arg0->unk00[0], arg0->unk00[2], D_main_bss_80138058, 0);
    if (g <= arg0->unk00[1]) {
        arg0->unk00[1] = g;
        arg0->unk1B2 = 3;
        arg0->unk44 = arg0->unk40;
        arg0->unk48 = arg0->unk40 * 0.9f;
        for (i = 0; i < 4; i++) {
            if (arg0->unk114[i] != 0xFFFF) {
                destroyNpcSlotByIndex(arg0->unk114[i]);
                arg0->unk114[i] = 0xFFFF;
            }
        }
        ev.unk0 = 0xFFFF;
        ev.unk2 = 0xFFFF;
        ev.unk4 = 7;
        ev.unk6 = 0xFFFF;
        ev.unk8 = 0;
        for (i = 0; i < arg0->unk1B4; i++) {
            if (arg0->unk1B6[i] != 0xFFFF) {
                slotDispatcherIter(arg0->unk1B6[i], 5, &ev);
                arg0->unk1B6[i] = 0xFFFF;
            }
        }
        updateWalkerLegStrideAndDust(arg0);
        walkerStepSound(arg0, 0x75);
        walkerStepSound(arg0, 0x77);
    }
    zmemcpy((u8 *)arg0->unk1F8, (u8 *)arg0, 0x30);
}

struct OrientedEffectFrame {
    Vec3f unk00;
    Vec3f unk0C;
    Vec3f unk18;
    u8 pad24[0x40 - 0x24];
    f32 unk40;
    f32 unk44;
    f32 unk48;
    u8 pad4C[0x70 - 0x4C];
    Vec4f unk70;
    u8 pad80[0x90 - 0x80];
    Vec3f unk90;
};

f32 vec3Dot(Vec3f, Vec3f);
void vec3Cross(Vec3f, Vec3f, Vec3f);
f32 vec3Length(Vec3f);
f32 constMinusSinfApprox(f32);
void quatFromAxisAngleSafe(Vec4f, Vec3f, f32);
void rotateVec3ByQuat(Vec4f, Vec3f, Vec3f);
void orthonormalizeFrame(void *);

void submitOrientedEffectMesh(struct OrientedEffectFrame *arg0, f32 arg1) {
    Vec3f tmp;
    Vec3f up = { 0.0f, 1.0f, 0.0f };
    f32 d;
    f32 lim;
    f32 v;

    d = vec3Dot(up, arg0->unk18);
    if (d < 0.9996f) {
        vec3Cross(arg0->unk90, arg0->unk18, up);
        if (vec3Length(arg0->unk90) > 0.00001f) {
            d = constMinusSinfApprox(d) * 57.29578f;
            lim = arg1 * 3.0f;
            if (lim < d) {
                d = lim;
            }
            quatFromAxisAngleSafe(arg0->unk70, arg0->unk90, d);
            rotateVec3ByQuat(arg0->unk70, arg0->unk0C, tmp);
            *(Vec3s_7CEA0 *)arg0->unk0C = *(Vec3s_7CEA0 *)tmp;
            rotateVec3ByQuat(arg0->unk70, arg0->unk18, tmp);
            *(Vec3s_7CEA0 *)arg0->unk18 = *(Vec3s_7CEA0 *)tmp;
            orthonormalizeFrame(arg0);
            v = arg0->unk44 - (arg0->unk40 - arg0->unk48) * arg1 * 0.33f;
            arg0->unk44 = v;
            if (v < arg0->unk48) {
                arg0->unk44 = arg0->unk48;
            }
        }
    }
}

struct TwoPtEnd_7CEA0 {
    u8 pad00[4];
    f32 unk04[3];
    u8 pad10[0x1C - 0x10];
    f32 unk1C;
    u8 pad20[0x70 - 0x20];
    u16 unk70;
    u16 unk72;
};

struct TwoPtArg_7CEA0 {
    struct TwoPtEnd_7CEA0 *unk00;
    struct TwoPtEnd_7CEA0 *unk04;
    f32 unk08;
    s32 *unk0C;
};

struct TwoPtMesh_7CEA0 {
    u8 pad00[0x28];
    f32 unk28[4][3];
};

struct TwoPtCtx_7CEA0 {
    f32 unk00[4][3];
    struct TwoPtMesh_7CEA0 *unk30;
    f32 unk34;
    f32 unk38;
    f32 unk3C[3];
    f32 unk48;
};

struct TwoPtOwner_7CEA0 {
    u8 pad0[4];
    struct TwoPtCtx_7CEA0 *unk4;
};

void *walkMeshdef0List(char *);
void releaseMeshAsset(void *);
void quatFromAxisAngle(f32 *, f32 *, f32);
void mat34CrossRowsAndCopyPos(void *, void *, f32);
void addNpcToVisibilityBucket(s32, void *, void *, f32);
u16 rand(void);

s32 twoPointPositionedNpcHandler(struct TwoPtOwner_7CEA0 *arg0, u16 arg1, struct TwoPtArg_7CEA0 *arg2) {
    struct TwoPtCtx_7CEA0 *ctx = arg0->unk4;
    f32 q[4];
    f32 t;
    f32 v;
    f32 b;

    switch (arg1) {
        case 1:
            ctx->unk30 = walkMeshdef0List("debris1");
            ctx->unk00[0][0] = arg2->unk00->unk04[0] + arg2->unk04->unk04[0];
            ctx->unk00[0][1] = arg2->unk00->unk04[1] + arg2->unk04->unk04[1];
            ctx->unk00[0][2] = arg2->unk00->unk04[2] + arg2->unk04->unk04[2];
            ctx->unk00[1][0] = 0.0f;
            ctx->unk00[1][1] = 0.0f;
            ctx->unk00[1][2] = 1.0f;
            ctx->unk00[2][0] = 0.0f;
            ctx->unk00[2][1] = 1.0f;
            ctx->unk00[2][2] = 0.0f;
            b = arg2->unk00->unk70 * 0.00390625f * 0.2f;
            ctx->unk34 = b;
            v = arg2->unk00->unk72 * 0.00390625f * 0.2f - b;
            if (arg2->unk04->unk1C != 0.0f) {
                ctx->unk38 = v / arg2->unk04->unk1C;
            } else {
                ctx->unk38 = 0.0f;
            }
            do {
                ctx->unk3C[0] = ((f32)(rand() & 0x7F) - 64.0f) * 0.015625f;
                ctx->unk3C[1] = ((f32)(rand() & 0x7F) - 64.0f) * 0.015625f;
                ctx->unk3C[2] = ((f32)(rand() & 0x7F) - 64.0f) * 0.015625f;
            } while (vec3Length(ctx->unk3C) == 0.0f);
            normalize_vector(ctx->unk3C);
            ctx->unk48 = ((f32)(rand() & 0x7F) - 64.0f) / 0.35555556f;
            break;
        case 2:
            releaseMeshAsset(ctx->unk30);
            break;
        case 4:
            t = arg2->unk08;
            ctx->unk00[0][0] = arg2->unk00->unk04[0] + arg2->unk04->unk04[0];
            ctx->unk00[0][1] = arg2->unk00->unk04[1] + arg2->unk04->unk04[1];
            ctx->unk00[0][2] = arg2->unk00->unk04[2] + arg2->unk04->unk04[2];
            quatFromAxisAngle(q, ctx->unk3C, ctx->unk48 * t);
            rotateVec3ByQuat(q, ctx->unk00[1], ctx->unk00[1]);
            rotateVec3ByQuat(q, ctx->unk00[2], ctx->unk00[2]);
            v = ctx->unk34 + ctx->unk38 * t;
            if (v != 0.0f) {
                mat34CrossRowsAndCopyPos(ctx->unk30->unk28, ctx, v);
                addNpcToVisibilityBucket(*arg2->unk0C, ctx->unk30, ctx, 1.0f);
            }
            break;
    }
    return 1;
}

struct VacuumSeg_7CEA0 {
    Vec3s_7CEA0 pos;
    f32 vel[3];
    f32 unk18;
    f32 unk1C;
    u8 unk20;
};

struct VacuumCtx_7CEA0 {
    u8 pad00[0x30];
    void *unk30;
    u8 pad34[0x228 - 0x34];
    struct VacuumSeg_7CEA0 seg[4];
    f32 unk2B8;
};

extern void *D_main_bss_80130C04;
f32 fabsf(f32);
static inline f32 fabsfAsm(f32 x) { f32 r; __asm__ volatile("abs.s %0,%1" : "=f"(r) : "f"(x)); return r; }
void attachChildNpcByIndex(u16, void *);

INCLUDE_ASM("asm/nonmatchings/main/7CEA0", spawnWorldDevastatorVacuumDebris);

#if 0
// NON_MATCHING: score 107 - with fabsfAsm (was 137) nothing differs before +0x2DC; from there the second burst loads D_main_bss_80130C04/C08 and the handler %hi/%lo in a different order, and its 0.3f literal lands after the u32-to-f32 0x4F000000 in .rodata
void spawnWorldDevastatorVacuumDebris(struct VacuumCtx_7CEA0 *arg0) {
    struct HmtTex_7CEA0 tex;
    f32 pos[3];
    char name[8];
    struct BurstTemplate_7CEA0 tmpl;
    f32 a;
    f32 b;
    u16 slot;

    arg0->unk2B8 -= 0.033333335f;
    if (arg0->unk2B8 <= 0.0f) {
        arg0->unk2B8 = 0.4f;
        name[0] = 'v';
        name[1] = 'a';
        name[2] = 'c';
        name[3] = 'u';
        name[4] = (s16)rand() % 7 + '0';
        if (name[4] == '3' || name[4] == '6') {
            name[4] = '0';
        }
        name[5] = 0;
        lookupHmtTextureByName(arg0->unk30, name, 0, (u8 *)&tex, 0, 0);
        pos[0] = tex.pos[0] + tex.unk0C[0] * 6.0f;
        pos[2] = tex.pos[2] + tex.unk0C[2] * 6.0f;
        pos[1] = wrapAngleToCyclicRange(pos[0], pos[2], D_main_bss_80138058, 0);

        arg0->seg[0].pos = *(Vec3s_7CEA0 *)tex.pos;
        arg0->seg[0].vel[0] = 0.0f;
        arg0->seg[0].vel[1] = 0.0f;
        arg0->seg[0].vel[2] = 0.0f;
        arg0->seg[0].unk20 = 1;
        arg0->seg[0].unk18 = 144.0f;
        arg0->seg[0].unk1C = 60.0f;
        arg0->seg[1].pos.x = tex.pos[0] + tex.unk0C[0] * 3.0f;
        arg0->seg[1].pos.y = tex.pos[1] + tex.unk0C[1] * 3.0f;
        arg0->seg[1].pos.z = tex.pos[2] + tex.unk0C[2] * 3.0f;
        arg0->seg[1].vel[0] = 0.0f;
        arg0->seg[1].vel[1] = 0.0f;
        arg0->seg[1].vel[2] = 0.0f;
        arg0->seg[1].unk18 = 60.0f;
        arg0->seg[1].unk1C = -24.0f;
        arg0->seg[1].unk20 = 1;
        arg0->seg[2].pos = *(Vec3s_7CEA0 *)tex.pos;
        arg0->seg[2].vel[0] = 0.0f;
        arg0->seg[2].vel[1] = 0.0f;
        arg0->seg[2].vel[2] = 0.0f;
        arg0->seg[2].unk18 = 160.0f;
        arg0->seg[2].unk1C = 80.0f;
        arg0->seg[2].unk20 = 1;
        arg0->seg[3].pos.x = tex.pos[0] + tex.unk0C[0] * 3.0f;
        arg0->seg[3].pos.y = tex.pos[1] + tex.unk0C[1] * 3.0f;
        arg0->seg[3].pos.z = tex.pos[2] + tex.unk0C[2] * 3.0f;
        arg0->seg[3].vel[0] = 0.0f;
        arg0->seg[3].vel[1] = 0.0f;
        arg0->seg[3].vel[2] = 0.0f;
        arg0->seg[3].unk18 = 60.0f;
        arg0->seg[3].unk1C = -35.0f;
        arg0->seg[3].unk20 = 1;

        a = (fabsfAsm(((f32)(rand() & 0x7F) - 64.0f) / 42.666668f) + 0.5f) * 0.7f;
        b = fabsfAsm(((f32)(rand() & 0x7F) - 64.0f) / 42.666668f) + 0.5f;
        b *= 0.3f;
        tmpl.unk00 = 5.0f;
        tmpl.pos = *(Vec3s_7CEA0 *)pos;
        tmpl.unk10 = 0.0f;
        tmpl.unk14 = -2.0f;
        tmpl.unk18 = 0.0f;
        tmpl.unk1C = 0.0f;
        tmpl.unk20 = 0.0f;
        tmpl.unk24 = 0.0f;
        tmpl.unk28 = 1.0f;
        tmpl.unk2C = 1.0f;
        tmpl.unk30 = 0.0f;
        tmpl.unk34 = 0.0f;
        tmpl.unk38 = 2.0f;
        tmpl.unk3C = 0;
        tmpl.unk3E = 0;
        tmpl.unk40 = 10.0f;
        tmpl.unk44 = 0.0f;
        tmpl.unk48 = 0.0f;
        tmpl.unk4C = 1.8f;
        tmpl.unk50 = 0.0f;
        tmpl.unk54 = 0.8f;
        tmpl.unk58 = 1.0f;
        tmpl.unk5C = 0.0f;
        tmpl.unk60 = (s32)twoPointPositionedNpcHandler;
        tmpl.unk64 = D_main_bss_80130C08 + 0x1C;
        tmpl.unk68 = D_main_bss_80130C04;
        tmpl.unk6C = 1;
        tmpl.unk6D = 0x10;
        tmpl.unk70 = (u32)(a * 256.0f);
        tmpl.unk72 = (u32)(b * 256.0f);
        tmpl.unk74 = (u32)tmpl.unk40;
        tmpl.unk78 = 0x09000000;
        tmpl.unk7C = 0x41;
        slot = spawnRandomBurstNpcVariantWrapper(&tmpl);
        attachChildNpcByIndex(slot, &arg0->seg[0]);
        attachChildNpcByIndex(slot, &arg0->seg[1]);

        a = (fabsfAsm(((f32)(rand() & 0x7F) - 64.0f) * 0.015625f) + 0.6f) * 0.7f;
        b = 0.1f;
        tmpl.unk00 = 5.0f;
        tmpl.pos = *(Vec3s_7CEA0 *)pos;
        tmpl.unk10 = 0.0f;
        tmpl.unk14 = -1.8f;
        tmpl.unk18 = 0.0f;
        tmpl.unk1C = 0.0f;
        tmpl.unk20 = 0.0f;
        tmpl.unk24 = 0.0f;
        tmpl.unk28 = 1.0f;
        tmpl.unk2C = 1.0f;
        tmpl.unk30 = 0.0f;
        tmpl.unk34 = 0.0f;
        tmpl.unk38 = 0.8f;
        tmpl.unk3C = 0;
        tmpl.unk3E = 0;
        tmpl.unk40 = 40.0f;
        tmpl.unk44 = 0.0f;
        tmpl.unk48 = 0.0f;
        tmpl.unk4C = 1.0f;
        tmpl.unk50 = 0.0f;
        tmpl.unk54 = 0.8f;
        tmpl.unk58 = 1.0f;
        tmpl.unk5C = 0.0f;
        tmpl.unk64 = D_main_bss_80130C08 + 0x1C;
        tmpl.unk68 = D_main_bss_80130C04;
        tmpl.unk6C = 1;
        tmpl.unk6D = 0x10;
        tmpl.unk70 = (u32)(a * 256.0f);
        tmpl.unk72 = (u32)(b * 256.0f);
        tmpl.unk74 = (u32)tmpl.unk40;
        tmpl.unk78 = 0x09000000;
        tmpl.unk7C = 1;
        slot = spawnRandomBurstNpcVariantWrapper(&tmpl);
        attachChildNpcByIndex(slot, &arg0->seg[2]);
        attachChildNpcByIndex(slot, &arg0->seg[3]);
    }
}
#endif

INCLUDE_ASM("asm/nonmatchings/main/7CEA0", npcWordDevastatorUpdate);

INCLUDE_RODATA("asm/nonmatchings/main/7CEA0", D_main_8003D8C0);

INCLUDE_RODATA("asm/nonmatchings/main/7CEA0", jtbl_main_8003D8C8);

INCLUDE_RODATA("asm/nonmatchings/main/7CEA0", D_main_8003D904);

INCLUDE_RODATA("asm/nonmatchings/main/7CEA0", D_main_8003D908);

INCLUDE_RODATA("asm/nonmatchings/main/7CEA0", D_main_8003D90C);

INCLUDE_RODATA("asm/nonmatchings/main/7CEA0", D_main_8003D910);

INCLUDE_RODATA("asm/nonmatchings/main/7CEA0", jtbl_main_8003D918);

INCLUDE_RODATA("asm/nonmatchings/main/7CEA0", D_main_8003D92C);

INCLUDE_RODATA("asm/nonmatchings/main/7CEA0", D_main_8003D930);

INCLUDE_RODATA("asm/nonmatchings/main/7CEA0", D_main_8003D934);

INCLUDE_RODATA("asm/nonmatchings/main/7CEA0", D_main_8003D938);

INCLUDE_RODATA("asm/nonmatchings/main/7CEA0", D_main_8003D93C);

INCLUDE_RODATA("asm/nonmatchings/main/7CEA0", D_main_8003D940);

INCLUDE_RODATA("asm/nonmatchings/main/7CEA0", D_main_8003D944);

INCLUDE_RODATA("asm/nonmatchings/main/7CEA0", D_main_8003D948);

INCLUDE_RODATA("asm/nonmatchings/main/7CEA0", D_main_8003D94C);

INCLUDE_RODATA("asm/nonmatchings/main/7CEA0", D_main_8003D950);

INCLUDE_RODATA("asm/nonmatchings/main/7CEA0", D_main_8003D954);

INCLUDE_RODATA("asm/nonmatchings/main/7CEA0", D_main_8003D958);

INCLUDE_RODATA("asm/nonmatchings/main/7CEA0", D_main_8003D95C);

INCLUDE_RODATA("asm/nonmatchings/main/7CEA0", D_main_8003D960);

INCLUDE_RODATA("asm/nonmatchings/main/7CEA0", D_main_8003D964);

INCLUDE_RODATA("asm/nonmatchings/main/7CEA0", D_main_8003D968);

INCLUDE_RODATA("asm/nonmatchings/main/7CEA0", D_main_8003D96C);

INCLUDE_RODATA("asm/nonmatchings/main/7CEA0", D_main_8003D970);

INCLUDE_RODATA("asm/nonmatchings/main/7CEA0", D_main_8003D974);

INCLUDE_RODATA("asm/nonmatchings/main/7CEA0", D_main_8003D978);

INCLUDE_RODATA("asm/nonmatchings/main/7CEA0", D_main_8003D97C);

INCLUDE_RODATA("asm/nonmatchings/main/7CEA0", D_main_8003D980);

INCLUDE_RODATA("asm/nonmatchings/main/7CEA0", D_main_8003D984);

INCLUDE_RODATA("asm/nonmatchings/main/7CEA0", D_main_8003D988);

INCLUDE_RODATA("asm/nonmatchings/main/7CEA0", D_main_8003D98C);

INCLUDE_RODATA("asm/nonmatchings/main/7CEA0", D_main_8003D990);

INCLUDE_RODATA("asm/nonmatchings/main/7CEA0", D_main_8003D994);

INCLUDE_RODATA("asm/nonmatchings/main/7CEA0", D_main_8003D998);

INCLUDE_RODATA("asm/nonmatchings/main/7CEA0", D_main_8003D99C);

/* position, forward, up and velocity vectors at the start of an emitter object */
struct AvFrame_7CEA0 {
    Vec3s_7CEA0 pos;
    Vec3s_7CEA0 fwd;
    Vec3s_7CEA0 up;
    Vec3s_7CEA0 vel;
};

struct AvObj_7CEA0 {
    Vec3s_7CEA0 pos;
    Vec3s_7CEA0 fwd;
    Vec3s_7CEA0 up;
    Vec3s_7CEA0 vel;
    u8 *mesh;
    u8 *rec;
    void *obj;
    u8 *nodes[3];
    u8 *meshNodes[3];
    f32 mat[4][3];
    f32 scale;
    f32 radius;
    f32 unk8C;
    f32 unk90;
    f32 unk94;
    f32 unk98;
    f32 unk9C;
    f32 unkA0;
    s16 type;
    u16 link;
    u16 slotA8;
    u16 slotAA;
    s16 state;
    s16 padAE;
    f32 timer;
    s16 count;
};

struct AvMsg_7CEA0 {
    u16 id;
    s16 zero;
    u8 pad4[0x14];
    u8 type;
};

extern u16 D_main_bss_80139560[];
extern u16 D_main_bss_80139574;
u16 popNpcSlotFromTail(u16, void *);
u8 *lookupHmtMaterialByName(void *, char *, void *);
void createAndInitObject(void *, s32, void *, void *, void *);
struct VortexFieldCtx_7CEA0 *getNpcContextField8(u16);
s32 clearPendingAndDestroyChildNpc(void *);
void func_mission_overlay_800EFDE0(s32, s32, s32, f32);
u8 validateActorTargetLOS(s32);
void applyToObjectSubstructByFlag(u8 *, f32, f32, s32);
void destroyObjectOwnedNpcSlot(void *);
void spawnNpcType0xAFromTemplate(f32 *, f32);
void spawnRandomScaleEffectDefault(void *);
s32 getNpcCurrentHealth(void *);
void extrapolateNpcPositionForCurrentMode(void *);
void unregisterAndFreeNpcSlot(u16, void *);
struct UnkNpcHealth;
s32 dealDamageToNpc(struct UnkNpcHealth *, s32);
void datItemSetObjectiveBooleanCount(s32, s32, s32, s32, s32, s32);
void setObjectFlagBit4(void *);
s32 dispatchSlotAction5IfActive(void *, void *);
void mat3x4Multiply(void *, void *, void *);
void extractOrthonormalFrameFromStruct(void *, void *);
void composeRotationMatrixSlot0(f32 (*)[3], f32);
void clearVec4QuadStruct(void *);
void addVec3At0x24(void *, f32, f32, f32);
void applyScaleToMat3x4(f32 (*)[3], f32, f32, f32);
void composeQuatToMat3x4(void *, void *);

#define AV_JOINT_HEAD_7CEA0(k) \
    m = obj->meshNodes[k]; \
    n = obj->nodes[k] + 0x1C; \
    clearVec4QuadStruct(n); \
    if (*(s32 *)(m + 0x4C) & 1) { \
        addVec3At0x24(n, -*(f32 *)(m + 0x50), -*(f32 *)(m + 0x54), -*(f32 *)(m + 0x58)); \
    } \
    if (*(s32 *)(m + 0x4C) & 2) { \
        applyScaleToMat3x4((f32 (*)[3])n, *(f32 *)(m + 0x5C), *(f32 *)(m + 0x60), *(f32 *)(m + 0x64)); \
    } \
    if (*(s32 *)(m + 0x4C) & 4) { \
        composeQuatToMat3x4(n, m + 0x68); \
    }
#define AV_JOINT_TAIL_7CEA0() \
    { s32 fl = *(s32 *)(m + 0x4C); \
    if ((fl & 9) == 9) { \
        addVec3At0x24(n, *(f32 *)(m + 0x78) + *(f32 *)(m + 0x50), *(f32 *)(m + 0x7C) + *(f32 *)(m + 0x54), *(f32 *)(m + 0x80) + *(f32 *)(m + 0x58)); \
    } else if ((fl & 9) == 8) { \
        addVec3At0x24(n, *(f32 *)(m + 0x78), *(f32 *)(m + 0x7C), *(f32 *)(m + 0x80)); \
    } else if (fl & 1) { \
        addVec3At0x24(n, *(f32 *)(m + 0x50), *(f32 *)(m + 0x54), *(f32 *)(m + 0x58)); \
    } }

/* aim the object's forward and up vectors by its two joint angles, starting from the saved frame */
static inline void avRotateSaved(struct AvObj_7CEA0 *obj, struct AvFrame_7CEA0 *saved) {
    f32 rm[4][3];
    buildRotationMatrixSlot0(rm, obj->unk90);
    composeRotationMatrixSlot1(rm, obj->unk8C);
    transformVec3ByMat34(rm, (f32 *)&saved->fwd, (f32 *)&obj->fwd);
    transformVec3ByMat34(rm, (f32 *)&saved->up, (f32 *)&obj->up);
}

s32 attachedAudioVisualEmitterNpcHandler(u8 *arg0, u16 action, u8 *arg2) {
    struct AvObj_7CEA0 *obj = *(struct AvObj_7CEA0 **)(arg0 + 4);
    f32 parentMat[4][3];
    f32 invMat[4][3];
    f32 rel[3];
    f32 localMat[4][3];
    f32 frameMat[4][3];
    f32 worldMat[4][3];
    /* one stack slot, used for a different purpose in each case */
    union {
        f32 pos[3];
        struct AvFrame_7CEA0 saved;
        struct AvMsg_7CEA0 msg;
    } tmp;
    f32 dt;

    switch (action) {
    case 1:
        {
            /* separate copy of the message pointer; the target keeps it in its own register */
            u8 *spawn = arg2;
            char *name = NULL;
            obj->rec = *(u8 **)arg2;
            switch (*(s16 *)(arg2 + 0x3A)) {
            case 0:
                name = "tpt";
                break;
            case 1:
                name = "btg";
                break;
            case 2:
                name = "sdh";
                break;
            case 3:
                name = "spt";
                break;
            case 4:
                name = "btm";
                break;
            }
            obj->mesh = walkMeshdef0List(name);
            obj->type = *(s16 *)(spawn + 0x3A);
            *(struct AvFrame_7CEA0 *)obj = *(struct AvFrame_7CEA0 *)(spawn + 4);
            obj->vel.x = obj->vel.y = obj->vel.z = 0.0f;
            {
                f32 sc = (1.0f / *(f32 *)(*(u8 **)obj->mesh + 0x34)) * *(f32 *)(spawn + 0x34);
                obj->scale = sc;
                mat34CrossRowsAndCopyPos(obj->mesh + 0x28, obj, sc);
            }
            *(struct AvObj_7CEA0 **)(arg0 + 8) = obj;
            *(u8 **)(arg0 + 0xC) = obj->mesh;
            obj->slotA8 = popNpcSlotFromTail(D_main_bss_80139560[14], arg0);
            obj->slotAA = popNpcSlotFromTail(D_main_bss_80139560[6], arg0);
            obj->nodes[0] = lookupHmtMaterialByName(obj->mesh, D_main_800A0D9C[obj->type].unk00[0], &obj->meshNodes[0]);
            obj->nodes[1] = lookupHmtMaterialByName(obj->mesh, D_main_800A0D9C[obj->type].unk00[1], &obj->meshNodes[1]);
            obj->nodes[2] = lookupHmtMaterialByName(obj->mesh, D_main_800A0D9C[obj->type].unk00[2], &obj->meshNodes[2]);
            obj->unk8C = 0.0f;
            obj->unk90 = 0.0f;
            obj->radius = *(f32 *)(*(u8 **)obj->mesh + 0x44) * obj->scale;
            createAndInitObject(&obj->obj, 0, arg0, initNpcTexturedEffectFromTemplate, 0);
            obj->link = *(u16 *)(spawn + 0x38);
            {
                u8 *p = (u8 *)getNpcContextField8(*(u16 *)(spawn + 0x38));
                mat34CrossRowsAndCopyPos(parentMat, p, 1.0f);
                parentMat[3][0] = parentMat[3][1] = parentMat[3][2] = 0.0f;
                mat3x3InverseInto(invMat, parentMat);
                rel[0] = obj->pos.x - ((f32 *)p)[0];
                rel[1] = obj->pos.y - ((f32 *)p)[1];
                rel[2] = obj->pos.z - ((f32 *)p)[2];
                transformVec3ByMat34(invMat, rel, localMat[0]);
                transformVec3ByMat34(invMat, (f32 *)&obj->fwd, localMat[1]);
                transformVec3ByMat34(invMat, (f32 *)&obj->up, localMat[2]);
                mat34CrossRowsAndCopyPos(obj->mat, localMat, 1.0f);
            }
            return 1;
        }
    case 2:
        clearPendingAndDestroyChildNpc(&obj->obj);
        releaseMeshAsset(obj->mesh);
        return 1;
    case 3:
        {
            u8 *p;
            dt = *(f32 *)arg2;
            p = (u8 *)getNpcContextField8(obj->link);
            mat34CrossRowsAndCopyPos(frameMat, p, 1.0f);
            mat3x4Multiply(frameMat, obj->mat, worldMat);
            extractOrthonormalFrameFromStruct(obj, worldMat);
            obj->vel = *(Vec3s_7CEA0 *)(p + 0x24);
            switch (obj->state) {
            case 0:
                {
                f32 inc = dt * 4.0f;
                if (obj->unk98 < 1.0f) {
                    obj->unk98 += inc;
                    if (1.0f < obj->unk98) {
                        obj->unk98 = 1.0f;
                        obj->unk9C = 0.0f;
                    } else if (obj->unk98 < 0.2f) {
                        obj->unk9C = obj->unk98 * 5.0f;
                    } else {
                        obj->unk9C = 1.0f - (obj->unk98 - 0.2f) * 1.25f;
                    }
                }
                {
                    s32 hit = 0;
                    func_mission_overlay_800EFDE0((s32)obj->obj, *(s32 *)(obj->rec + 0x7C), *(s32 *)(obj->rec + 0x80), dt);
                    aimOrientNpcTowardTarget((struct AimCtx_7CEA0 *)obj, dt);
                    if (isPendingChildNpcActive(obj->obj) == 1) {
                        tmp.saved = *(struct AvFrame_7CEA0 *)obj;
                        avRotateSaved(obj, &tmp.saved);
                        if (validateActorTargetLOS((s32)obj->obj) == 1) {
                            hit = 1;
                        }
                        *(struct AvFrame_7CEA0 *)obj = tmp.saved;
                    }
                    if (hit == 1) {
                        applyToObjectSubstructByFlag((u8 *)obj->obj, dt, 0.0f, 0);
                    }
                }
                }
                break;
            case 1:
                {
                f32 inc = dt * 4.0f;
                if (obj->unk98 < 1.0f) {
                    obj->unk98 += inc;
                    if (1.0f < obj->unk98) {
                        obj->unk98 = 1.0f;
                        obj->unk9C = 0.0f;
                    } else if (obj->unk98 < 0.2f) {
                        obj->unk9C = obj->unk98 * 5.0f;
                    } else {
                        obj->unk9C = 1.0f - (obj->unk98 - 0.2f) * 1.25f;
                    }
                }
                obj->timer -= dt;
                if (obj->timer <= 0.0f) {
                    if (--obj->count <= 0) {
                        spawnNpcType0xAFromTemplate((f32 *)obj, obj->radius * 5.0f);
                        play3DSoundEvent(0, (struct Unk3DVecCopy *)obj, (struct Unk3DVecCopy *)&obj->vel, 24.0f, 0.6f, 0, 0x22, 0x7D, 0x50);
                        destroyNpcSlotByIndex(*(u16 *)(arg0 + 0x16));
                        return 1;
                    }
                    obj->timer = (s16)((s16)rand() % 3) * 0.033333335f;
                    play3DSoundEvent(0, (struct Unk3DVecCopy *)obj, (struct Unk3DVecCopy *)&obj->vel, 24.0f, 0.4f, 0, 0x2A, 0x7E, 0x3C);
                    tmp.pos[0] = obj->pos.x + ((f32)(rand() & 0x7F) - 64.0f) / (64.0f / (obj->radius * 0.5f));
                    tmp.pos[1] = obj->pos.y - fabsfAsm(((f32)(rand() & 0x7F) - 64.0f) / (64.0f / (obj->radius * 0.5f)));
                    tmp.pos[2] = obj->pos.z + ((f32)(rand() & 0x7F) - 64.0f) / (64.0f / (obj->radius * 0.5f));
                    spawnRandomScaleEffectDefault(tmp.pos);
                }
                }
                break;
            }
            destroyObjectOwnedNpcSlot(obj->obj);
            return 1;
        }
    case 4:
        {
            u8 *a4 = arg2;
            u8 *m;
            u8 *n;
            mat34CrossRowsAndCopyPos(obj->mesh + 0x28, obj, obj->scale);
            switch (obj->type) {
            default:
                AV_JOINT_HEAD_7CEA0(0)
                composeRotationMatrixSlot1((f32 (*)[3])n, obj->unk8C);
                AV_JOINT_TAIL_7CEA0()
                AV_JOINT_HEAD_7CEA0(1)
                composeRotationMatrixSlot0((f32 (*)[3])n, obj->unk90);
                AV_JOINT_TAIL_7CEA0()
                AV_JOINT_HEAD_7CEA0(2)
                addVec3At0x24(n, 0.0f, 0.0f, obj->unk9C * D_main_800A0D9C[obj->type].unk38);
                AV_JOINT_TAIL_7CEA0()
                break;
            case 4:
                AV_JOINT_HEAD_7CEA0(0)
                composeRotationMatrixSlot1((f32 (*)[3])n, obj->unk8C);
                AV_JOINT_TAIL_7CEA0()
                AV_JOINT_HEAD_7CEA0(1)
                composeRotationMatrixSlot0((f32 (*)[3])n, obj->unk90);
                AV_JOINT_TAIL_7CEA0()
                AV_JOINT_HEAD_7CEA0(2)
                composeRotationMatrixSlot0((f32 (*)[3])n, obj->unk90);
                AV_JOINT_TAIL_7CEA0()
                break;
            case 2:
                AV_JOINT_HEAD_7CEA0(1)
                composeRotationMatrixSlot0((f32 (*)[3])n, obj->unk90);
                composeRotationMatrixSlot1((f32 (*)[3])n, obj->unk8C);
                AV_JOINT_TAIL_7CEA0()
                AV_JOINT_HEAD_7CEA0(2)
                addVec3At0x24(n, 0.0f, 0.0f, obj->unk9C * D_main_800A0D9C[obj->type].unk38);
                AV_JOINT_TAIL_7CEA0()
                break;
            }
            addNpcToVisibilityBucket(*(s32 *)a4, obj->mesh, obj, obj->radius);
            return 1;
        }
    case 5:
        {
            /* separate copy of the message pointer; the target keeps it in its own register */
            u8 *hit = arg2;
            if (getNpcCurrentHealth(obj->obj) > 0) {
                extrapolateNpcPositionForCurrentMode(arg2);
                play3DSoundEvent(0, (struct Unk3DVecCopy *)obj, (struct Unk3DVecCopy *)&obj->vel, 24.0f, 0.4f, 0, 0x2A, 0x7E, 0x3C);
                if (dealDamageToNpc(obj->obj, *(u16 *)(arg2 + 6)) <= 0) {
                    obj->state = 1;
                    obj->count = 3;
                    obj->timer = 0.0f;
                    unregisterAndFreeNpcSlot(obj->slotA8, arg0);
                    unregisterAndFreeNpcSlot(obj->slotAA, arg0);
                    popNpcSlotFromTail(D_main_bss_80139574, arg0);
                    {
                        u8 *r = obj->rec;
                        datItemSetObjectiveBooleanCount(*(s32 *)(r + 0x6C), *(s32 *)(r + 0x70), *(s32 *)(r + 0x64), *(s32 *)(r + 0x68), *(s32 *)(r + 0x74), *(s32 *)(obj->rec + 0x78));
                    }
                    clearPendingChildNpc(obj->obj);
                    setObjectFlagBit4(arg0);
                    tmp.msg.type = 0xF;
                    tmp.msg.id = *(u16 *)(arg0 + 0x16);
                    tmp.msg.zero = 0;
                    slotDispatcherIter(obj->link, 9, &tmp.msg);
                }
            }
            if (*(u16 *)hit != 0xFFFF) {
                destroyNpcSlotByIndex(*(u16 *)hit);
            }
            break;
        }
    case 7:
        dispatchSlotAction5IfActive(arg0, arg2);
        break;
    }
    return 1;
}

struct VortexNode_7CEA0 {
    struct VortexNode_7CEA0 *next;
    struct VortexNode_7CEA0 *prev;
};

struct VortexMeshDef_7CEA0 {
    u8 pad00[0x34];
    f32 unk34;
    u8 pad38[0x44 - 0x38];
    f32 unk44;
};

struct VortexMesh_7CEA0 {
    struct VortexMeshDef_7CEA0 *unk00;
    u8 pad04[0xC - 0x4];
    struct VortexNode_7CEA0 node;
    u8 pad14[0x28 - 0x14];
    f32 unk28[4][3];
};

struct VortexState_7CEA0 {
    struct HmtTex_7CEA0 tex;
    struct VortexMesh_7CEA0 *mesh;
    f32 unk34;
    f32 unk38[3];
    f32 unk44;
    f32 unk48;
    u16 unk4C;
    u16 unk4E;
    u16 unk50;
    u16 unk52;
    u8 unk54[0x98 - 0x54];
    u8 unk98;
    u8 unk99;
    u16 unk9A;
    void *unk9C;
};

struct VortexSelf_7CEA0 {
    void *unk00;
    struct VortexState_7CEA0 *unk04;
    void *unk08;
    void *unk0C;
    u8 pad10[4];
    u16 unk14;
    u16 unk16;
};

struct VortexEvent_7CEA0 {
    u16 unk00;
    u16 unk02;
    u8 pad04[0x18 - 0x4];
    u8 unk18;
    u8 pad19[3];
};

struct VortexKill_7CEA0 {
    u16 unk00;
    u8 pad02[6];
    s32 unk08;
};

struct VortexFieldCtx_7CEA0 {
    u8 pad00[0x24];
    Vec3s_7CEA0 unk24;
};

extern u16 D_main_bss_80139560[];
extern f32 D_main_bss_80130BA4;
void *rs_malloc(u32, u16);
void applyFlagsToMeshTreeOrList(void *, void *, u32, u32);
void mat34CrossRowsAndCopyPosPtr(void *, void *, void *);
u16 popNpcSlotFromTail(u16, void *);
s32 play3DSoundEventVariant(void *, void *, f32 *, f32, f32, s32, s32, s32, s32, s32);
u16 spawnWaterSprayNpc(u16, f32 *);
s32 factor5RemoveListNode(void *);
struct VortexFieldCtx_7CEA0 *getNpcContextField8(u16);
f32 floatModulo(f32, f32);
s32 updateActive3DAudioSource(void *, void *, f32 *, u8);
void spawnRandomScaleColoredEffectAltVariant(s32, f32);

struct ShieldState_7CEA0 {
    struct HmtTex_7CEA0 tex;
    struct VortexMesh_7CEA0 *mesh;
    void *unk34;
    f32 unk38;
    f32 unk3C;
    f32 unk40[4][3];
    u16 unk70;
    u8 pad72[0x78 - 0x72];
    u16 unk78;
    u16 unk7A;
    s16 unk7C;
    u8 pad7E[2];
    u8 unk80[0xC4 - 0x80];
    u8 unkC4;
};

struct ShieldDamageMsg_7CEA0 {
    u16 unk00;
    u8 pad02[2];
    u16 unk04;
    u16 unk06;
};

extern u16 D_main_bss_80139574;
void npcSpawnInitMarkActive();
void createAndInitObject(void *, s32, void *, void *, void *);
s32 clearPendingAndDestroyChildNpc(void *);
void mat3x4Multiply(void *, void *, void *);
void extractOrthonormalFrameFromStruct(void *, void *);
void composeRandomRotationMatrix(f32 *, f32 *, f32, s32, s32, s32);
void scaleVec3ByRandomRange(f32 *, f32, f32);
void spawnDebris1Npc(f32 *, f32 *, f32, f32, f32);
u16 distanceAndDopplerNpcHelper(f32 *, f32, f32);
void spawnOrientedNpc(s32, f32 *, s32, u8 *, f32, f32, f32, f32);
void spawnNpcType0xAFromTemplate(f32 *, f32);
void destroyObjectOwnedNpcSlot(void *);
s32 getNpcCurrentHealth(void *);
void extrapolateNpcPositionForCurrentMode(void *);
void unregisterAndFreeNpcSlot(u16, void *);
void setObjectFlagBit4(void *);
s32 dispatchSlotAction5IfActive(void *, void *);

s32 npcShieldGeneratorUpdate(struct VortexSelf_7CEA0 *arg0, u16 arg1, void *arg2) {
    f32 m[4][3];
    f32 inv[4][3];
    f32 rel[3];
    f32 out[4][3];
    f32 m2[4][3];
    f32 m3[4][3];
    f32 pos[3];
    f32 vel[3];
    struct VortexEvent_7CEA0 ev;
    s32 i;
    s32 n;
    struct ShieldState_7CEA0 *s;
    struct ShieldSpawn_7CEA0 *sp;
    struct VortexFieldCtx_7CEA0 *p;
    struct VortexFieldCtx_7CEA0 *q;
    struct ShieldDamageMsg_7CEA0 *msg;
    f32 a;
    f32 b;
    f32 c;
    f32 t;

    s = (struct ShieldState_7CEA0 *)arg0->unk04;
    switch (arg1) {
        case 1:
            sp = arg2;
            s->mesh = walkMeshdef0List("shldgen");
            s->tex = *(struct HmtTex_7CEA0 *)sp->unk00;
            s->tex.unk24[0] = s->tex.unk24[1] = s->tex.unk24[2] = 0.0f;
            s->unk3C = 1.0f / s->mesh->unk00->unk34 * sp->unk30;
            mat34CrossRowsAndCopyPos(s->mesh->unk28, s, s->unk3C);
            arg0->unk08 = s;
            arg0->unk0C = s->mesh;
            s->unk78 = popNpcSlotFromTail(D_main_bss_80139560[14], arg0);
            s->unk7A = popNpcSlotFromTail(D_main_bss_80139560[6], arg0);
            s->unk38 = s->mesh->unk00->unk44 * s->unk3C;
            createAndInitObject(&s->unk34, 0, arg0, npcSpawnInitMarkActive, sp);
            s->unk70 = sp->unk44;
            q = getNpcContextField8(sp->unk44);
            mat34CrossRowsAndCopyPos(m, q, 1.0f);
            m[3][0] = m[3][1] = m[3][2] = 0.0f;
            mat3x3InverseInto(inv, m);
            rel[0] = s->tex.pos[0] - ((f32 *)q)[0];
            rel[1] = s->tex.pos[1] - ((f32 *)q)[1];
            rel[2] = s->tex.pos[2] - ((f32 *)q)[2];
            transformVec3ByMat34(inv, rel, out[0]);
            transformVec3ByMat34(inv, s->tex.unk0C, out[1]);
            transformVec3ByMat34(inv, s->tex.rot, out[2]);
            mat34CrossRowsAndCopyPos(s->unk40, out, 1.0f);
            s->unkC4 = 1;
            play3DSoundEventVariant(s->unk80, s, s->tex.unk24, 18.0f, 0.6f, 7, 0x66, 1, 0x7D, 0x50);
            return 1;
        case 2:
            if (s->unkC4 == 1) {
                factor5RemoveListNode(s->unk80);
            }
            clearPendingAndDestroyChildNpc(&s->unk34);
            releaseMeshAsset(s->mesh);
            return 1;
        case 3:
            p = getNpcContextField8(s->unk70);
            mat34CrossRowsAndCopyPos(m2, p, 1.0f);
            mat3x4Multiply(m2, s->unk40, m3);
            extractOrthonormalFrameFromStruct(s, m3);
            *(Vec3s_7CEA0 *)s->tex.unk24 = p->unk24;
            switch (s->unk7C) {
            case 0:
                break;
            case 1:
                n = (s16)((s16)rand() % 3) + 7;
                for (i = 0; i < n;) {
                    composeRandomRotationMatrix(pos, vel, s->unk38 / 3.0f, 0x3C, 0, 0);
                    pos[0] += s->tex.pos[0];
                    pos[1] += s->tex.pos[1];
                    pos[2] += s->tex.pos[2];
                    scaleVec3ByRandomRange(vel, 1.5f, 3.0f);
                    t = ((rand() & 0x7F) - 64.0f) / 12.8f;
                    do {
                        a = fabsfAsm(t) + 12.0f;
                        t = ((rand() & 0x7F) - 64.0f) * 0.015625f;
                        b = fabsfAsm(t) + 1.5f;
                        t = ((rand() & 0x7F) - 64.0f) / 320.0f;
                        do {
                            c = fabsfAsm(t) + 0.2f;
                            spawnDebris1Npc(pos, vel, a, b, c);
                            i++;
                        } while (0);
                    } while (0);
                    distanceAndDopplerNpcHelper(pos, 0.1f, 2.0f);
                }
                spawnOrientedNpc(2, (f32 *)s, 0, 0, s->unk3C * 25.0f, s->unk3C * 30.0f, 1.0f, 1.0f);
                spawnOrientedNpc(3, (f32 *)s, 0, 0, s->unk3C * 22.0f, s->unk3C * 34.0f, 1.0f, 0.8f);
                spawnNpcType0xAFromTemplate((f32 *)s, s->unk38 * 4.0f);
                play3DSoundEvent(0, (struct Unk3DVecCopy *)s, (struct Unk3DVecCopy *)s->tex.unk24, 24.0f, 0.7f, 0, 0x22, 0x7F, 0x50);
                destroyNpcSlotByIndex(arg0->unk16);
                return 1;
            }
            destroyObjectOwnedNpcSlot(s->unk34);
            return 1;
        case 4:
            mat34CrossRowsAndCopyPos(s->mesh->unk28, s, s->unk3C);
            addNpcToVisibilityBucket(*(s32 *)arg2, s->mesh, s, s->unk38);
            if (s->unkC4 != 0) {
                updateActive3DAudioSource(s->unk80, s, s->tex.unk24, 0x7D);
            }
            break;
        case 5:
            msg = arg2;
            if (msg->unk04 != 7 || getNpcCurrentHealth(s->unk34) >= 0) {
                extrapolateNpcPositionForCurrentMode(msg);
                play3DSoundEvent(0, (struct Unk3DVecCopy *)s, (struct Unk3DVecCopy *)s->tex.unk24, 20.0f, 0.4f, 0, 0x2A, 0x78, 0x3C);
                if (dealDamageToNpc(s->unk34, msg->unk06) <= 0) {
                    s->unk7C = 1;
                    unregisterAndFreeNpcSlot(s->unk78, arg0);
                    unregisterAndFreeNpcSlot(s->unk7A, arg0);
                    popNpcSlotFromTail(D_main_bss_80139574, arg0);
                    setObjectFlagBit4(arg0);
                    ev.unk18 = 0xF;
                    ev.unk00 = arg0->unk16;
                    ev.unk02 = 1;
                    slotDispatcherIter(s->unk70, 9, &ev);
                    if (s->unkC4 == 1) {
                        factor5RemoveListNode(s->unk80);
                    }
                    s->unkC4 = 0;
                }
            }
            if (msg->unk00 != 0xFFFF) {
                destroyNpcSlotByIndex(msg->unk00);
            }
            break;
        case 7:
            dispatchSlotAction5IfActive(arg0, arg2);
            break;
    }
    return 1;
}

s32 npcVortexUpdate(struct VortexSelf_7CEA0 *arg0, u16 arg1, void *arg2) {
    f32 spray[3];
    char name[8];
    f32 q[4];
    struct VortexEvent_7CEA0 ev;
    struct VortexState_7CEA0 *s;
    struct VortexSpawn_7CEA0 *v;
    f32 f;
    f32 dt;
    void *src;
    struct VortexNode_7CEA0 *head;

    s = arg0->unk04;
    switch (arg1) {
        case 1:
            v = arg2;
            s = rs_malloc(0xA0, 0);
            arg0->unk04 = s;
            arg0->unk14 |= 0x100;
            s->mesh = walkMeshdef0List("vortex");
            applyFlagsToMeshTreeOrList(s->mesh, 0, 0x10000, 0);
            s->tex = v->tex;
            s->tex.unk24[0] = s->tex.unk24[1] = s->tex.unk24[2] = 0.0f;
            f = s->mesh->unk00->unk34;
            s->unk34 = f * v->scale[0];
            s->unk38[0] = f * v->scale[0];
            s->unk38[1] = f * v->scale[1];
            s->unk38[2] = f * v->scale[2];
            mat34CrossRowsAndCopyPosPtr(s->mesh->unk28, s, s->unk38);
            arg0->unk08 = s;
            arg0->unk0C = s->mesh;
            s->unk4E = popNpcSlotFromTail(D_main_bss_80139560[14], arg0);
            s->unk50 = popNpcSlotFromTail(D_main_bss_80139560[6], arg0);
            s->unk44 = s->mesh->unk00->unk44 * f * v->scale[1] * 100.0f;
            s->unk99 = 0;
            s->unk4C = v->parent;
            s->unk9C = v->src;
            s->unk52 = v->idx;
            s->unk98 = 1;
            s->unk48 = 0.0f;
            play3DSoundEventVariant(s->unk54, s, s->tex.unk24, 10.0f, 0.6f, 0xF, 0x66, 1, 0x78, 0x28);
            spray[0] = s->unk34 * 0.9f;
            spray[1] = s->unk34 * 0.6f;
            spray[2] = s->unk34 * 0.9f;
            s->unk9A = spawnWaterSprayNpc(arg0->unk16, spray);
            break;
        case 2:
            if (s->unk98 == 1) {
                factor5RemoveListNode(s->unk54);
            }
            releaseMeshAsset(s->mesh);
            break;
        case 3:
            dt = *(f32 *)arg2;
            name[0] = '0';
            name[1] = s->unk52 + '1';
            name[2] = 0;
            if (D_main_bss_80130B39 != 0) {
                src = s->unk9C;
            } else {
                src = getNpcContextByIndex(s->unk4C)->unk0C;
            }
            lookupHmtTextureByName(src, name, 0, (u8 *)s, 0, 0);
            s->tex.rot[0] = -s->tex.rot[0];
            s->tex.rot[1] = -s->tex.rot[1];
            s->tex.rot[2] = -s->tex.rot[2];
            if (D_main_bss_80130B39 == 0) {
                *(Vec3s_7CEA0 *)s->tex.unk24 = getNpcContextField8(s->unk4C)->unk24;
            } else {
                s->tex.unk24[0] = 0.0f;
                s->tex.unk24[1] = 0.0f;
                s->tex.unk24[2] = 0.0f;
            }
            s->unk48 = floatModulo(s->unk48 + 2.0f, 360.0f);
            quatFromAxisAngle(q, s->tex.rot, s->unk48);
            rotateVec3ByQuat(q, s->tex.unk0C, s->tex.unk0C);
            if (s->unk99 == 0) {
                s->unk38[1] = (wrapAngleToCyclicRange(s->tex.pos[0], s->tex.pos[2], D_main_bss_80138058, 0) -
                               s->tex.pos[1] + 0.7f) / s->unk34;
                if (D_main_bss_80130B39 != 0) {
                    s->unk38[1] *= sinf(D_main_bss_80130BA4 * 3.0f) * 0.3f + 2.5f;
                }
                if (s->unk38[1] <= 0.0f) {
                    s->unk38[1] = 0.001f;
                }
            } else {
                if (s->unk9A != 0xFFFF) {
                    destroyNpcSlotByIndex(s->unk9A);
                    s->unk9A = 0xFFFF;
                }
                s->unk38[1] -= dt * 3.0f;
                if (s->unk38[1] <= 0.0f) {
                    if (D_main_bss_80130B39 == 0) {
                        ev.unk18 = 0xF;
                        ev.unk00 = arg0->unk16;
                        ev.unk02 = 2;
                        slotDispatcherIter(s->unk4C, 9, &ev);
                    }
                    destroyNpcSlotByIndex(arg0->unk16);
                    return 1;
                }
            }
            s->unk44 = s->mesh->unk00->unk44 * s->unk38[1];
            break;
        case 4:
            mat34CrossRowsAndCopyPosPtr(s->mesh->unk28, s, s->unk38);
            if (D_main_bss_80130B39 != 0) {
                if ((s->mesh->node.next = **(struct VortexNode_7CEA0 ***)arg2) != NULL) {
                    s->mesh->node.next->prev = &s->mesh->node;
                }
                s->mesh->node.prev = NULL;
                **(struct VortexNode_7CEA0 ***)arg2 = &s->mesh->node;
            } else {
                addNpcToVisibilityBucket(*(s32 *)arg2, s->mesh, s, 100.0f);
            }
            if (s->unk98 != 0) {
                updateActive3DAudioSource(s->unk54, s, s->tex.unk24, 0x78);
            }
            break;
        case 5:
            if (((struct VortexKill_7CEA0 *)arg2)->unk08 != 0) {
                spawnRandomScaleColoredEffectAltVariant(((struct VortexKill_7CEA0 *)arg2)->unk08, 0.4f);
            }
            play3DSoundEvent(0, (struct Unk3DVecCopy *)s, (struct Unk3DVecCopy *)s->tex.unk24, 20.0f, 0.4f, 0, 0x2A, 0x78, 0x50);
            if (((struct VortexKill_7CEA0 *)arg2)->unk00 != 0xFFFF) {
                destroyNpcSlotByIndex(((struct VortexKill_7CEA0 *)arg2)->unk00);
            }
            break;
        case 9:
            if (((struct VortexEvent_7CEA0 *)arg2)->unk18 == 0x10) {
                s->unk99 = 1;
            }
            break;
    }
    return 1;
}

extern u8 D_main_bss_8013A980;

void clearObjectPoolStateFlag(void) {
    D_main_bss_8013A980 = 0;
}

struct UnkSpawnNpcObject;
struct TimedEffectData {
    u8 pad00[0x6C];
    u8 unk6C[0xA8 - 0x6C];
    f32 unkA8;
    f32 unkAC;
    f32 unkB0;
    s32 unkB4;
    u8 padB8[0xD8 - 0xB8];
    f32 unkD8[1];
    f32 unkDC[1];
    f32 unkE0[1];
};

struct TimedEffectCtx {
    u8 pad00[0x34];
    struct TimedEffectData *unk34;
    struct UnkSpawnNpcObject *unk38;
    u8 pad3C[0x54 - 0x3C];
    f32 unk54;
    f32 unk58;
    f32 unk5C;
    f32 unk60;
    f32 unk64;
    f32 unk68;
    s32 unk6C;
    u8 pad70[0xD8 - 0x70];
    u8 unkD8;
    u8 unkD9;
    u8 padDA[2];
    f32 unkDC;
    f32 unkE0;
    f32 unkE4;
    s32 unkE8;
    s32 unkEC;
    s32 unkF0;
    s32 unkF4;
    u8 unkF8;
    u8 unkF9;
    s16 unkFA;
    u8 padFC[0x1B2 - 0xFC];
    s16 unk1B2;
    u8 pad1B4[0x2B8 - 0x1B4];
    s32 unk2B8;
};

struct TimedEffectOwner {
    u8 pad0[4];
    struct TimedEffectCtx *unk4;
};

extern s32 D_main_bss_80137CE4;
s32 setNpcHealth(struct UnkSpawnNpcObject *, u8 *, void *);
void setObjectDetailLevel(struct UnkSpawnNpcObject *, s32);
u16 rand(void);
f32 cosf(f32);

INCLUDE_ASM("asm/nonmatchings/main/7CEA0", npcSpawnInitTimedEffect);

#if 0
// NON_MATCHING: score 3 - regalloc: target loads ctx->unk34 into a2 and copies to s1, mine loads s1 and copies to a2 (cse keeps the load canonical); copy before call, decl swaps, split do-while, permuter 900s ruled out
void npcSpawnInitTimedEffect(struct TimedEffectOwner *arg0) {
    struct TimedEffectCtx *ctx = arg0->unk4;
    struct TimedEffectData *p;
    struct TimedEffectData *data;
    s32 r;
    struct UnkSpawnNpcObject *obj;

    do {
        obj = ctx->unk38;
        p = ctx->unk34;
        ctx->unk1B2 = 0;
        r = setNpcHealth(obj, p->unk6C, p);
        data = p;
        ctx->unkE8 = ctx->unkEC = ctx->unkF0 = ctx->unkF4 = r;
        ctx->unkF9 = 0;
        ctx->unkFA = 0;
        ctx->unkF8 = 1;
        ctx->unk54 = ((f32)(rand() & 0x7F) - 64.0f) / 64.064064f;
        ctx->unk58 = data->unkA8;
        ctx->unk5C = 0.0f;
        ctx->unk60 = 0.0f;
        ctx->unk64 = 1.0f / data->unkB0;
        ctx->unk68 = data->unkAC;
        ctx->unkD8 = 0;
        ctx->unkD9 = 0;
        ctx->unk6C = 0;
        ctx->unk2B8 = 0;
        ctx->unkDC = cosf(0.017453292f * (D_main_bss_80137CE4 + (f32 *)data)[0xDC / 4]);
        ctx->unkE0 = (D_main_bss_80137CE4 + (f32 *)data)[0xD8 / 4];
        ctx->unkE4 = (D_main_bss_80137CE4 + (f32 *)data)[0xE0 / 4];
        setObjectDetailLevel(ctx->unk38, ctx->unk34->unkB4);
    } while (0);
}
#endif

struct UnkSpawnNpcObject {
    u8 pad000[0x1A7];
    u8 unk1A7;
};

struct UnkSpawnNpcCtx {
    u8 pad00[0x34];
    struct UnkSpawnNpcObject *unk34;
    u8 pad38[0x44];
    s16 unk7C;
};

struct UnkSpawnNpcOwner {
    u8 pad0[4];
    struct UnkSpawnNpcCtx *unk4;
};

s32 setNpcHealth(struct UnkSpawnNpcObject *, u8 *, void *);
void setObjectDetailLevel(struct UnkSpawnNpcObject *, s32);

void npcSpawnInitMarkActive(struct UnkSpawnNpcOwner *arg0, s32 arg1, u8 *arg2) {
    struct UnkSpawnNpcCtx *ctx = arg0->unk4;

    ctx->unk34->unk1A7 = 1;
    setNpcHealth(ctx->unk34, arg2 + 0x34, 0);
    setObjectDetailLevel(ctx->unk34, 1);
    ctx->unk7C = 0;
}

INCLUDE_ASM("asm/nonmatchings/main/7CEA0", fake_func_80082268);
