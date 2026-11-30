#include "common.h"
#include "common_types.h"

#include "main/7CEA0.h"
#include "main/bss_80139020.h"
#include "mission_overlay/0F09E0.h"
#include "main/04030.h"
#include "main/56F50.h"
#include "main/738F0.h"
#include "main/40F10.h"
#include "main/1D000.h"
#include "main/47220.h"
#include "main/3F160.h"
#include "main/98960.h"
#include "mission_overlay/0ECD10.h"
#include "main/700B0.h"
#include "main/65540.h"
#include "main/61290.h"
#include "main/68990.h"
#include "mission_overlay/0F0980.h"
#include "mission_overlay/0F3E90.h"
#include "mission_overlay/0AB2D0.h"
#include "main/6C310.h"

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
struct Unk3DAudioNode;
struct Unk3DVecCopy;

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
struct UnkActorMotion;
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

void mat34CrossRowsAndCopyPos(void *, void *, f32);
void transformVec3ByMat34(void *, f32 *, f32 *);
void vec3Cross(Vec3f, Vec3f, Vec3f);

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
        computeAnchorRelativePositionByDistanceRatio((f32 *)arg0, (f32 (*)[3])getObjectMeshTransformOrLocal(arg0->unk38, buf),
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

struct D_80130BB8_type;
s32 attachedAudioVisualEmitterNpcHandler(u8 *, u16, u8 *);
struct VortexSelf_7CEA0;
s32 npcShieldGeneratorUpdate(struct VortexSelf_7CEA0 *, u16, void *);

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
        lookupHmtTextureByName(arg0->unk30, (char *)name, 0, av.unk04, 0, 0);
        tag = *(u32 *)name & ~0xFF;
        // Each tag has its own spawn call; cross-jumping merges them later. Five copies of the handler
        // address in the loop are what make loop.c hoist its %hi (and &av) out of the loop.
        if (tag == 0x73707400) { // "spt"
            av.unk3A = 3;
            av.unk00 = items[4];
            slot = spawnNpcOfType(attachedAudioVisualEmitterNpcHandler, &av, 2,
                                  getNpcContextByIndex(arg0->unk38->unk198)->unk19 + 1);
        } else if (tag == 0x62746D00) { // "btm"
            av.unk3A = 4;
            av.unk00 = items[3];
            slot = spawnNpcOfType(attachedAudioVisualEmitterNpcHandler, &av, 2,
                                  getNpcContextByIndex(arg0->unk38->unk198)->unk19 + 1);
        } else if (tag == 0x73646800) { // "sdh"
            av.unk3A = 2;
            av.unk00 = items[1];
            slot = spawnNpcOfType(attachedAudioVisualEmitterNpcHandler, &av, 2,
                                  getNpcContextByIndex(arg0->unk38->unk198)->unk19 + 1);
        } else if (tag == 0x74707400) { // "tpt"
            av.unk3A = 0;
            av.unk00 = items[0];
            slot = spawnNpcOfType(attachedAudioVisualEmitterNpcHandler, &av, 2,
                                  getNpcContextByIndex(arg0->unk38->unk198)->unk19 + 1);
        } else if (tag == 0x62746700) { // "btg"
            av.unk3A = 1;
            av.unk00 = items[2];
            slot = spawnNpcOfType(attachedAudioVisualEmitterNpcHandler, &av, 2,
                                  getNpcContextByIndex(arg0->unk38->unk198)->unk19 + 1);
        } else {
            continue;
        }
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

struct VacuumSeg_7CEA0 {
    Vec3s_7CEA0 pos;
    f32 vel[3];
    f32 unk18;
    f32 unk1C;
    u8 unk20;
};

/* Same layout as in mission_overlay/0F09E0.c. */
struct UnkObjectiveArgs {
    s32 v[6];
};

/* Same layout as in main/700B0.c. */
struct DatNode {
    u8 unk00;
    u8 unk01;
    s16 unk02;
    u8 unk04;
    u8 unk05;
    u8 unk06;
    u8 unk07;
    struct DatNode *unk08;
    void *unk0C;
    s16 unk10;
    s16 unk12;
    s16 unk14;
    u8 pad16[2];
    u16 unk18;
    u16 unk1A;
    u8 pad1C[8];
    f32 unk24;
    f32 unk28;
    f32 unk2C;
    s16 unk30;
    s16 unk32;
    struct {
        u8 r, g, b, a;
    } unk34;
}; // size = 0x38

/* The level dat item a World Devastator is placed from. */
struct WdTemplate_7CEA0 {
    u8 unk00[0x10];
    f32 pos[3];                         /* 0x10 */
    f32 rot[3];                         /* 0x1C */
    f32 scale[3];                       /* 0x28 */
    u16 unk34[0x1E];                    /* 0x34: to func_mission_overlay_800AA6D0 */
    struct UnkObjectiveArgs objective;  /* 0x70: on death */
    s32 unk88;                          /* 0x88: destroy when out of range */
    s32 nameOffset;                     /* 0x8C */
    f32 unk90;                          /* 0x90 */
    f32 unk94;                          /* 0x94 */
    f32 unk98;                          /* 0x98 */
    f32 unk9C;                          /* 0x9C */
    f32 unkA0;                          /* 0xA0: setType1ActorField40 */
    f32 swayAmp;                        /* 0xA4 */
    u8 padA8[0xB4 - 0xA8];
    s32 detail;                         /* 0xB4: detail level */
    s32 unkB8;                          /* 0xB8 */
    u8 padBC[4];
    struct UnkObjectiveArgs objective2; /* 0xC0: when the shield generator is destroyed */
};

/* Rows: position, forward, up, velocity. */
union WdFrame_7CEA0 {
    Mat4x3 m;
    Vec3s_7CEA0 row[4];
};

/* World Devastator context (rs_malloc 0x2F4 in message 1). The leading part is shared with
 * npcQuatOrientedMultiPhaseUpdate, npcWalkerUpdate, submitOrientedEffectMesh and the emitter spawners, which view it
 * through their own partial structs. */
struct WdCtx_7CEA0 {
    union WdFrame_7CEA0 frame;             /* 0x000 */
    struct D_main_bss_801394E8_type *mesh; /* 0x030 */
    struct WdTemplate_7CEA0 *tmpl;         /* 0x034 */
    void *obj;                             /* 0x038 */
    f32 radius;                            /* 0x03C */
    f32 scale;                             /* 0x040 */
    f32 unk44;                             /* 0x044 */
    u8 pad48[4];
    u16 unk4C;                             /* 0x04C: NPC slot ids */
    u16 unk4E;
    u16 unk50;
    u16 unk52;
    f32 sway;                              /* 0x054: -1..1 */
    f32 swaySpeed;                         /* 0x058 */
    u8 pad5C[0xD9 - 0x5C];
    u8 unkD9;                              /* 0x0D9: set by npcQuatOrientedMultiPhaseUpdate */
    u8 padDA[2];
    f32 vacuumDot;                         /* 0x0DC */
    f32 vacuumRange;                       /* 0x0E0 */
    f32 vacuumPull;                        /* 0x0E4 */
    s32 partHealth[4];                     /* 0x0E8 */
    u8 shieldUp;                           /* 0x0F8 */
    u8 partsDead;                          /* 0x0F9: bit per destroyed part */
    s16 partsDeadCount;                    /* 0x0FA */
    u16 vortex[4];                         /* 0x0FC */
    u16 deadVortex[4];                     /* 0x104 */
    u16 shieldPart[4];                     /* 0x10C */
    u16 unk114[4];                         /* 0x114 */
    u16 unk11C[4];                         /* 0x11C */
    s32 outOfRange;                        /* 0x124 */
    u8 audio1[0x44];                       /* 0x128 */
    u8 audio2[0x44];                       /* 0x16C */
    u8 audio1Active;                       /* 0x1B0 */
    u8 audio2Active;                       /* 0x1B1 */
    s16 state;                             /* 0x1B2 */
    s16 emitterCount;                      /* 0x1B4 */
    u16 emitter[0x20];                     /* 0x1B6 */
    u16 shieldGen;                         /* 0x1F6 */
    union WdFrame_7CEA0 savedFrame;        /* 0x1F8 */
    struct VacuumSeg_7CEA0 seg[4];         /* 0x228 */
    f32 vacuumTimer;                       /* 0x2B8 */
    struct DatNode dat;                    /* 0x2BC */
}; // size = 0x2F4

/* Looks up the World Devastator's "vacu0" node (the vacuum mouth: position row, then facing row). The target has
 * the "vacu0" string here, between the literals of spawnNamedTexturedEmitterNpc and
 * npcQuatOrientedMultiPhaseUpdate: an inline's strings are emitted where it is defined. Message 4 calls
 * lookupHmtTextureByName directly (through this inline its out pointer would be kept in a saved register). */
static inline void wdLookupVacuumNode(struct WdCtx_7CEA0 *ctx, f32 *out) {
    lookupHmtTextureByName(ctx->mesh, (u8 *)"vacu0", 0, out, NULL, 0);
}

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
void orthonormalizeFrame(void *);

// Every branch writes its quat rotate / copy tail out in full; cross-jumping merges the tails afterwards.
// Sharing one tail through a quat pointer variable swaps s0/s1 (the pointer becomes a global pseudo).
void npcQuatOrientedMultiPhaseUpdate(struct QuatPhaseCtx_7CEA0 *arg0, f32 arg1) {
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
            quatFromAxisAngleSafe(arg0->unk70, arg0->unk90, arg0->unk5C);
            rotateVec3ByQuat(arg0->unk70, arg0->unk0C, (f32 *)&tmp);
            *(Vec3s_7CEA0 *)arg0->unk0C = tmp;
            rotateVec3ByQuat(arg0->unk70, arg0->unk18, (f32 *)&tmp);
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
                slerpQuaternions(arg0->unk70, arg0->unk80, arg0->unk6C, q);
                rotateVec3ByQuat(q, arg0->unk0C, (f32 *)&tmp);
                *(Vec3s_7CEA0 *)arg0->unk0C = tmp;
                rotateVec3ByQuat(q, arg0->unk18, (f32 *)&tmp);
                *(Vec3s_7CEA0 *)arg0->unk18 = tmp;
            } else {
                quatFromAxisAngleSafe(arg0->unk70, arg0->unk90, arg0->unk5C);
                rotateVec3ByQuat(arg0->unk70, arg0->unk0C, (f32 *)&tmp);
                *(Vec3s_7CEA0 *)arg0->unk0C = tmp;
                rotateVec3ByQuat(arg0->unk70, arg0->unk18, (f32 *)&tmp);
                *(Vec3s_7CEA0 *)arg0->unk18 = tmp;
            }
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
                slerpQuaternions(arg0->unk70, arg0->unk80, arg0->unk6C, q);
                rotateVec3ByQuat(q, arg0->unk0C, (f32 *)&tmp);
                *(Vec3s_7CEA0 *)arg0->unk0C = tmp;
                rotateVec3ByQuat(q, arg0->unk18, (f32 *)&tmp);
                *(Vec3s_7CEA0 *)arg0->unk18 = tmp;
                orthonormalizeFrame(arg0);
            } else {
                quatFromAxisAngleSafe(arg0->unk70, arg0->unk90, arg0->unk5C);
                rotateVec3ByQuat(arg0->unk70, arg0->unk0C, (f32 *)&tmp);
                *(Vec3s_7CEA0 *)arg0->unk0C = tmp;
                rotateVec3ByQuat(arg0->unk70, arg0->unk18, (f32 *)&tmp);
                *(Vec3s_7CEA0 *)arg0->unk18 = tmp;
                orthonormalizeFrame(arg0);
            }
            break;
    }
}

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

void vec3Cross(Vec3f, Vec3f, Vec3f);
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
void mat34CrossRowsAndCopyPos(void *, void *, f32);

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
            releaseMeshAsset((struct D_main_bss_801394E8_type *)ctx->unk30);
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

INCLUDE_ASM("asm/nonmatchings/main/7CEA0", spawnWorldDevastatorVacuumDebris);

#if 0
// NON_MATCHING: score 4 - burst 2 only: target loads the constant 1 for unk6C into v1 above the abs.s and stores it before unk68; mine loads it into v0 after the unk68 store; every unk6C and unk68 position swept, do{}while(0) barrier at every statement, a C04 local set in both bursts (54), permuter x3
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
        b = (fabsfAsm(((f32)(rand() & 0x7F) - 64.0f) / 42.666668f) + 0.5f) * 0.3f;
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
        tmpl.unk64 = D_main_bss_80130C08 + 0x1C;
        tmpl.unk6C = 1;
        tmpl.unk68 = D_main_bss_80130C04;
        tmpl.unk6D = 0x10;
        tmpl.unk70 = (u32)(a * 256.0f);
        tmpl.unk72 = (u32)(b * 256.0f);
        tmpl.unk74 = (u32)tmpl.unk40;
        tmpl.unk78 = 0x09000000;
        tmpl.unk7C = 0x41;
        tmpl.unk60 = (s32)twoPointPositionedNpcHandler;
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
        tmpl.unk64 = D_main_bss_80130C08 + 0x1C;
        tmpl.unk5C = 0.0f;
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

/* The actor object (ctx->obj); only the "do not re-orient" flag at 0x112 is read here. */
struct WdObj_7CEA0 {
    u8 pad000[0x112];
    u8 unk112;
};

/* Message 3. */
struct WdTickMsg_7CEA0 {
    f32 dt;
};

/* Message 9 sent to slots (same layout as VortexEvent_7CEA0). */
struct WdEvent_7CEA0 {
    u16 unk00;
    u16 unk02;
    u8 pad04[0x18 - 0x4];
    u8 unk18;
    u8 pad19[3];
};

/* Message 4. */
struct WdDrawMsg_7CEA0 {
    struct UnkRenderCtx *renderCtx;
};

/* What hit us (message 5): position first, the name of the part hit at 0x24. */
struct WdHitSrc_7CEA0 {
    f32 pos[3];
    u8 pad0C[0x24 - 0xC];
    char *part;
};

/* Message 5. */
struct WdHitMsg_7CEA0 {
    u16 unk00;
    u16 unk02;
    u16 unk04;
    u16 damage;
    struct WdHitSrc_7CEA0 *src;
};

/* Message 9. */
struct WdSetMsg_7CEA0 {
    union {
        f32 asFloat;
        struct {
            u16 sender;
            s16 kind;
        } ev;
    } unk00;
    s32 unk04;
    u8 unk08;
    u8 unk09;
    u8 unk0A;
    u8 pad0B[0x18 - 0xB];
    u8 unk18;
};

/* Message 15: a part's heavy-mech effect has finished at pos. */
struct WdPartDoneMsg_7CEA0 {
    u16 slot;
    u8 pad02[2];
    Vec3s_7CEA0 pos;
};

/* Same layout as AtStHeavyMechTmpl in mission_overlay/0CFB20.c. */
struct WdHeavyTmpl_7CEA0 {
    u16 parent;
    u8 pad02[2];
    char *name;
    f32 unk08[3];
    f32 unk14;
    f32 unk18;
    f32 unk1C;
    f32 unk20;
    f32 unk24;
    f32 unk28;
    f32 unk2C;
};

extern u8 D_main_bss_8013A980;
void composeEulerRotationXYZ(Mat4x3, f32, f32, f32);
struct TimedEffectOwner;
void npcSpawnInitTimedEffect(struct TimedEffectOwner *);
void spawnWorldDevastatorVacuumDebris(struct VacuumCtx_7CEA0 *);
s32 registerTextureAnimSlot(char *, u8, u8, f32, u16);
void setPlayerSlotPositionVec3(u8, void *);
void transformMeshPartIntoWorld(void *, f32 *);
void spawnNpcWithRandomRotation(f32 *);
void concatChildTransformAlongChain(void *, f32 *);
u16 spawnHeavyMechSubEffect(struct WdHeavyTmpl_7CEA0 *, struct D_80130BB8_type *, char *);
void spawnByteAnimDebrisDefault(f32 *);
u8 *lookupHmtMaterialByName(void *, char *, void *);

/* Message 3, state 3. An inline: its scale vector is a stack temporary that is freed again, so message 4's locals
 * start at the bottom of the frame as in the target. */
static inline void wdFallUpdate(struct WdCtx_7CEA0 *ctx, f32 dt) {
    f32 scale[3];

    submitOrientedEffectMesh((void *)ctx, dt);
    scale[0] = scale[2] = ctx->scale;
    scale[1] = ctx->unk44;
    mat34CrossRowsAndCopyPosPtr(ctx->mesh->meshdef0[0].mtx, ctx, scale);
}

/* Message 3, states 0 and 1, after the movement update: the sway, the vacuum pull, and the switch to state 2 once
 * npcQuatOrientedMultiPhaseUpdate reports all four parts destroyed. An inline: its locals are one stack temporary
 * at the bottom of the frame that is freed afterwards (messages 4 and 5 reuse it), and inside an inline the
 * addresses of v and w are recomputed for every call. Written in the handler, cse keeps &v in a saved register. */
static inline void wdSwayAndVacuum(struct WdCtx_7CEA0 *ctx, struct D_80130BB8_type *self) {
    union {
        Mat4x3 m;
        struct WdEvent_7CEA0 ev;
    } u;
    f32 v[3];
    Vec3s_7CEA0 w;
    s32 i;

    mat34CrossRowsAndCopyPos(u.m, ctx, 1.0f);
    u.m[3][2] = 0.0f;
    u.m[3][1] = 0.0f;
    u.m[3][0] = 0.0f;
    v[2] = 0.0f;
    v[0] = 0.0f;
    v[1] = sinf(ctx->sway * 3.1415927f) * ctx->tmpl->swayAmp * 0.25f;
    transformVec3ByMat34(u.m, &v[0], &w.x);
    ctx->frame.m[0][0] += w.x;
    ctx->frame.m[0][1] += w.y;
    ctx->frame.m[0][2] += w.z;
    mat34CrossRowsAndCopyPos(ctx->mesh->meshdef0[0].mtx, ctx, ctx->scale);
    spawnWorldDevastatorVacuumDebris((void *)ctx);
    wdLookupVacuumNode(ctx, u.m[0]);
    {
        f32 *p = getCraftRecordByIdx(0);
        f32 dist;

        v[0] = p[0] - u.m[0][0];
        v[1] = p[1] - u.m[0][1];
        v[2] = p[2] - u.m[0][2];
        dist = normalize_vector(&v[0]);
        if (vec3Dot(u.m[1], &v[0]) > ctx->vacuumDot && dist < ctx->vacuumRange) {
            dist = ctx->vacuumRange - dist;
            dist *= ctx->vacuumPull;
            dist = dist * -dist;
            v[0] *= dist;
            v[1] *= dist;
            v[2] *= dist;
            setPlayerSlotPositionVec3(0, &v[0]);
        }
    }
    if (ctx->unkD9 != 0) {
        u.ev.unk18 = 0x10;
        u.ev.unk00 = self->unk16;
        u.ev.unk02 = 0;
        for (i = 0; i < 4; i++) {
            if (ctx->vortex[i] != 0xFFFF) {
                slotDispatcherIter(ctx->vortex[i], 9, &u.ev);
                ctx->vortex[i] = 0xFFFF;
            }
        }
        ctx->state = 2;
        if (ctx->audio2Active == 1) {
            ctx->audio2Active = 0;
            factor5RemoveListNode((void *)ctx->audio2);
        }
        {
            struct WdTemplate_7CEA0 *t = ctx->tmpl;

            datItemSetObjectiveBooleanCount(t->objective.v[2], t->objective.v[3], t->objective.v[0],
                                            t->objective.v[1], t->objective.v[4], ctx->tmpl->objective.v[5]);
        }
        unregisterAndFreeNpcSlot(ctx->unk4E, self);
        ctx->unk4E = 0xFFFF;
        setObjectFlagBit4((void *)self);
        tallyMidDetailObject(self);
    }
}

s32 npcWordDevastatorUpdate(struct D_80130BB8_type *self, u16 msg, void *arg2) {
    struct WdCtx_7CEA0 *ctx;
    struct WdTemplate_7CEA0 *tmpl;
    f32 dt;
    s32 i;
    s32 j;

    ctx = self->unk04;
    switch (msg) {
    case 1:
        tmpl = arg2;
        ctx = rs_malloc(0x2F4, 0);
        self->unk04 = ctx;
        self->unk14 |= 0x100;
        ctx->tmpl = tmpl;
        ctx->mesh = walkMeshdef0List("wrld_dvstr");
        if (D_main_bss_8013A980 == 0) {
            D_main_bss_8013A980 = 1;
            registerTextureAnimSlot("vacuum", 0x80, 0x10, 10.0f, 1);
            registerTextureAnimSlot("vacuum", 0x90, 0x10, 25.0f, 1);
            registerTextureAnimSlot("vacuum", 0xA0, 0x10, 25.0f, 1);
            registerTextureAnimSlot("vacuum", 0xB0, 0x10, 25.0f, 1);
        }
        ctx->frame.m[0][0] = tmpl->pos[0];
        ctx->frame.m[0][1] = tmpl->pos[1];
        ctx->frame.m[0][2] = tmpl->pos[2];
        composeEulerRotationXYZ(ctx->frame.m, tmpl->rot[0], tmpl->rot[1], tmpl->rot[2]);
        ctx->frame.m[3][0] = ctx->frame.m[3][1] = ctx->frame.m[3][2] = 0.0f;
        {
            f32 inv = 1.0f / ctx->mesh->object_entry->afloat;

            ctx->scale = inv * tmpl->scale[0];
            initVec4TripletFromArgs(ctx->mesh->meshdef0[0].mtx, inv * tmpl->scale[0], inv * tmpl->scale[1],
                                    inv * tmpl->scale[2]);
        }
        composeRotationMatrixSlot0(ctx->mesh->meshdef0[0].mtx, tmpl->rot[0]);
        composeRotationMatrixSlot1(ctx->mesh->meshdef0[0].mtx, tmpl->rot[1]);
        composeRotationMatrixSlot2(ctx->mesh->meshdef0[0].mtx, tmpl->rot[2]);
        addVec3At0x24(ctx->mesh->meshdef0[0].mtx, ctx->frame.m[0][0], ctx->frame.m[0][1], ctx->frame.m[0][2]);
        self->unk08 = ctx;
        self->unk0C = (u32)ctx->mesh;
        ctx->unk4C = popNpcSlotFromTail(D_main_bss_80139560[14], self);
        ctx->unk4E = popNpcSlotFromTail(D_main_bss_80139560[tmpl->detail == 1 ? 0x19 : 0x18], self);
        ctx->unk50 = popNpcSlotFromTail(D_main_bss_80139560[5], self);
        if (tmpl->unkB8 != 0) {
            ctx->unk52 = popNpcSlotFromTail(D_main_bss_80139560[tmpl->detail == 1 ? 0xD : 0xC], self);
        } else {
            ctx->unk52 = 0xFFFF;
        }
        ctx->radius = ctx->mesh->object_entry->afloat_list[2] * ctx->scale;
        ctx->outOfRange = 0;
        createAndInitObject((struct UnkPooledObject **)&ctx->obj, 0, self, (void *)npcSpawnInitTimedEffect, NULL);
        spawnDatDrivenAudioVisualEmitters((void *)ctx);
        spawnNamedTexturedEmitterNpc((void *)ctx, NULL);
        {
            /* Integer add: a char * add puts the operands of the addu the other way round. */
            char *name = (char *)(tmpl->nameOffset + (s32)tmpl);

            if (*name != '-') {
                void *item = getLevelDatItemByName(name);

                initActorAsType1(ctx->obj, item, ctx->tmpl->unk90, ctx->tmpl->unk9C, ctx->tmpl->unk94, ctx->tmpl->unk98,
                                 0.0f);
                setType1ActorField40(ctx->obj, ctx->tmpl->unkA0);
                updateObjectFlags110(ctx->obj, 4, 0);
            }
        }
        ctx->audio1Active = 1;
        play3DSoundEventVariant((void *)ctx->audio1, (void *)ctx, (void *)ctx->frame.m[3], 34.0f, 0.8f, 7, 0x38, 1,
                                0x7F, 0x50);
        ctx->audio2Active = 1;
        play3DSoundEventVariant((void *)ctx->audio2, (void *)ctx, (void *)ctx->frame.m[3], 14.0f, 0.6f, 7, 0x14, 1,
                                0x78, 0x28);
        dispatchDatSubtypeByRandomIndex(&ctx->dat, (void *)ctx->mesh);
        return 1;
    case 2:
        for (i = 0; i < ctx->emitterCount; i++) {
            if (ctx->emitter[i] != 0xFFFF) {
                destroyNpcSlotByIndex(ctx->emitter[i]);
            }
        }
        for (i = 0; i < 4; i++) {
            if (ctx->shieldPart[i] != 0xFFFF) {
                destroyNpcSlotByIndex(ctx->shieldPart[i]);
            }
            if (ctx->vortex[i] != 0xFFFF) {
                destroyNpcSlotByIndex(ctx->vortex[i]);
            }
        }
        if (ctx->shieldGen != 0xFFFF) {
            destroyNpcSlotByIndex(ctx->shieldGen);
        }
        if (ctx->audio1Active == 1) {
            factor5RemoveListNode((void *)ctx->audio1);
        }
        if (ctx->audio2Active == 1) {
            factor5RemoveListNode((void *)ctx->audio2);
        }
        initActorRenderDescriptorIfUninit(ctx->obj, getNpcCurrentHealth(ctx->obj) < 1, (void *)ctx->tmpl, 0,
                                          &ctx->tmpl->objective);
        clearPendingAndDestroyChildNpc(&ctx->obj);
        walkDatTreeAndCollectSubtypes(&ctx->dat, ctx->mesh);
        releaseMeshAsset(ctx->mesh);
        return 1;
    case 3:
        dt = ((struct WdTickMsg_7CEA0 *)arg2)->dt;
        switch (ctx->state) {
        case 0:
            ctx->state = 1;
            /* fall through */
        case 1:
            func_mission_overlay_800AA6D0((void *)ctx, dt, ctx->tmpl->unk34);
            dispatchEffectByActorType(ctx->obj, dt);
            if (((struct WdObj_7CEA0 *)ctx->obj)->unk112 == 0) {
                composeEulerRotationXYZ(ctx->frame.m, ctx->tmpl->rot[0], ctx->tmpl->rot[1], ctx->tmpl->rot[2]);
            }
            ctx->savedFrame = ctx->frame;
            npcQuatOrientedMultiPhaseUpdate((void *)ctx, dt);
            ctx->sway += dt * ctx->swaySpeed;
            if (ctx->sway > 1.0f) {
                ctx->sway -= 2.0f;
            }
            wdSwayAndVacuum(ctx, self);
            break;
        case 2:
            func_mission_overlay_800AA6D0((void *)ctx, dt, ctx->tmpl->unk34);
            npcWalkerUpdate((void *)ctx, dt);
            npcQuatOrientedMultiPhaseUpdate((void *)ctx, dt);
            mat34CrossRowsAndCopyPos(ctx->mesh->meshdef0[0].mtx, ctx, ctx->scale);
            break;
        case 3:
            wdFallUpdate(ctx, dt);
            break;
        case 4:
            spawnNpcType0xAFromTemplate((s32)ctx, ctx->radius * 3.0f);
            play3DSoundEvent(NULL, (void *)ctx, (void *)ctx->frame.m[3], 25.0f, 0.8f, 0, 0x23, 0x7F, 0x64);
            destroyNpcSlotByIndex(self->unk16);
            return 1;
        }
        if (ctx->tmpl->unk88 == 0 || isNpcWithinActiveReferenceRange(ctx->frame.m[0]) != 0) {
            ctx->outOfRange = 0;
        } else if (++ctx->outOfRange >= 0x15) {
            destroyNpcSlotByIndex(self->unk16);
            return 1;
        }
        if (ctx->dat.unk00 != 0xFF) {
            walkDatTreeAndScaleLeafByFloat(&ctx->dat, (s32)ctx->mesh, ((struct WdTickMsg_7CEA0 *)arg2)->dt);
        }
        destroyObjectOwnedNpcSlot(ctx->obj);
        return 1;
    case 4:
        {
            struct WdDrawMsg_7CEA0 *draw = arg2;
            f32 node[4][3];
            f32 v[3];

            if (addNpcToVisibilityBucket(draw->renderCtx, ctx->mesh, ctx->frame.m, ctx->radius) != 0 &&
                ctx->dat.unk00 != 0xFF) {
                walkDatTreeAndVisitChildren(&ctx->dat, (void *)ctx->mesh, arg2);
            }
            if (ctx->audio1Active != 0) {
                transformMeshPartIntoWorld(ctx->mesh, v);
                updateActive3DAudioSource((void *)ctx->audio1, (void *)v, (void *)ctx->frame.m[3], 0x7F);
            }
            if (ctx->audio2Active != 0) {
                lookupHmtTextureByName(ctx->mesh, (u8 *)"vacu0", 0, node[0], NULL, 0);
                updateActive3DAudioSource((void *)ctx->audio2, (void *)node[0], (void *)ctx->frame.m[3], 0x78);
            }
            for (j = 0; j < 4; j++) {
                if (ctx->unk11C[j] != 0xFFFF) {
                    slotDispatcherIter(ctx->unk11C[j], 0xE, arg2);
                }
            }
        }
        return 1;
    case 5:
        {
            struct WdHitMsg_7CEA0 *hit = arg2;

            if (hit->src != NULL) {
                if (ctx->shieldUp == 0) {
                    extrapolateNpcPositionForCurrentMode((void *)hit);
                    play3DSoundEvent(NULL, (void *)ctx, (void *)ctx->frame.m[3], 24.0f, 0.7f, 0, 0x2A, 0x7F, 0x50);
                } else {
                    f32 at[3];

                    vec3ExtrapolateFirstOrder(hit->src->pos, 0, at, 0.2f);
                    spawnRandomScaleColoredEffectFromCaller(at, 0.2f, 0.8f, NULL);
                    play3DSoundEvent(NULL, (void *)ctx, (void *)ctx->frame.m[3], 24.0f, 0.3f, 0, 0x35, 0x7F, 0x46);
                }
                if (ctx->state < 3) {
                    char *name = hit->src->part;

                    if (name != NULL && name[0] == 'f' && name[1] == '_' && ctx->shieldUp == 0) {
                        s32 idx = name[3] - '1';

                        if (ctx->partHealth[idx] > 0 && (ctx->partHealth[idx] -= hit->damage) <= 0) {
                            if (ctx->vortex[idx] != 0xFFFF) {
                                struct WdEvent_7CEA0 ev;

                                ev.unk18 = 0x10;
                                ev.unk00 = self->unk16;
                                ev.unk02 = 0;
                                slotDispatcherIter(ctx->vortex[idx], 9, &ev);
                                ctx->deadVortex[idx] = ctx->vortex[idx];
                                ctx->vortex[idx] = 0xFFFF;
                            }
                            if (ctx->unk114[idx] != 0xFFFF) {
                                struct WdHeavyTmpl_7CEA0 ht;
                                f32 mtx[4][3];
                                f32 *p;

                                spawnNpcWithRandomRotation((void *)&ht);
                                p = getNpcContextField8(ctx->unk114[idx]);
                                concatChildTransformAlongChain(lookupHmtMaterialByName(ctx->mesh, name, NULL), mtx[0]);
                                ht.unk20 = p[0] - mtx[3][0];
                                ht.unk24 = p[1] - mtx[3][1];
                                ht.unk28 = p[2] - mtx[3][2];
                                ht.unk08[0] = 0.0f;
                                ht.unk08[1] = 0.3f;
                                ht.unk08[2] = 0.0f;
                                ht.unk14 = 1.2f;
                                ht.unk2C = 45.0f;
                                ht.unk18 = -1.0f;
                                ctx->unk11C[idx] = spawnHeavyMechSubEffect(&ht, self, name);
                                destroyNpcSlotByIndex(ctx->unk114[idx]);
                                ctx->unk114[idx] = 0xFFFF;
                                ctx->partsDead |= 1 << idx;
                                ctx->partsDeadCount++;
                            }
                        }
                    }
                }
            }
            if (hit->unk00 != 0xFFFF) {
                destroyNpcSlotByIndex(hit->unk00);
            }
        }
        return 1;
    case 15:
        {
            struct WdPartDoneMsg_7CEA0 *done = arg2;
            s32 k;

            for (k = 0; k < 4; k++) {
                if (ctx->unk11C[k] == done->slot) {
                    Vec3s_7CEA0 pos;
                    f32 p2[3];
                    f32 v2[3];
                    u8 col[4] = {0xFF, 0xFF, 0xFF, 0xFF};
                    f32 spread;
                    f32 a;
                    f32 b;
                    s32 n;

                    ctx->unk11C[k] = 0xFFFF;
                    if (ctx->deadVortex[k] != 0xFFFF) {
                        destroyNpcSlotByIndex(ctx->deadVortex[k]);
                        ctx->deadVortex[k] = 0xFFFF;
                    }
                    /* spread and n are variables in the target: 4.0 * 0.5 is computed at run time and the loop
                     * compares against a register. n is set just before the loop. */
                    spread = 4.0f;
                    pos = done->pos;
                    spawnNpcType0xAFromTemplate((s32)&pos, 15.0f);
                    spawnByteAnimDebrisDefault(&pos.x);
                    play3DSoundEvent(NULL, (void *)ctx, (void *)ctx->frame.m[3], 25.0f, 0.8f, 0, 0x23, 0x7F, 0x64);
                    /* 3.6000001f: the rodata word is 0x40666667, one ulp above 3.6f (probably a folded product in the original). */
                    spawnOrientedNpc(2, (void *)&pos, NULL, 0, 2.25f, 3.6000001f, 1.0f, 0.6f);
                    spawnOrientedNpc(1, (void *)&pos, NULL, (s32)col, 2.25f, 5.7f, 2.0f, 1.0f);
                    n = 40;
                    for (j = 0; j < n; j++) {
                        composeRandomRotationMatrix(p2, v2, spread * 0.5f, 0x3C, 0, 0);
                        p2[0] += pos.x;
                        p2[1] += pos.y;
                        p2[2] += pos.z;
                        scaleVec3ByRandomRange(v2, 1.5f, 2.8f);
                        a = fabsfAsm(((f32)(rand() & 0x7F) - 64.0f) / 12.8f) + 12.0f;
                        b = fabsfAsm(((f32)(rand() & 0x7F) - 64.0f) / 25.6f) + 2.8f;
                        spawnDebris1Npc((s32)p2, (s32)v2, a, b, fabsfAsm(((f32)(rand() & 0x7F) - 64.0f) / 320.0f) + 0.2f);
                    }
                    return 1;
                }
            }
        }
        return 1;
    case 9:
        {
            struct WdSetMsg_7CEA0 *set = arg2;
            s32 kind = set->unk18;

            switch (kind) {
            case 1:
                setType1ActorParams(ctx->obj, set->unk00.asFloat, set->unk09, set->unk0A, set->unk08, set->unk04);
                return 1;
            case 15:
                switch (set->unk00.ev.kind) {
                case 0:
                    for (i = 0; i < ctx->emitterCount; i++) {
                        if (ctx->emitter[i] == set->unk00.ev.sender) {
                            ctx->emitter[i] = 0xFFFF;
                        }
                    }
                    return 1;
                case 1:
                    ctx->shieldGen = 0xFFFF;
                    ctx->shieldUp = 0;
                    for (i = 0; i < 4; i++) {
                        if (ctx->shieldPart[i] != 0xFFFF) {
                            destroyNpcSlotByIndex(ctx->shieldPart[i]);
                            ctx->shieldPart[i] = 0xFFFF;
                        }
                    }
                    {
                        struct WdTemplate_7CEA0 *t = ctx->tmpl;

                        datItemSetObjectiveBooleanCount(t->objective2.v[2], t->objective2.v[3], t->objective2.v[0],
                                                        t->objective2.v[1], t->objective2.v[4],
                                                        ctx->tmpl->objective2.v[5]);
                    }
                    return 1;
                case 2:
                    for (i = 0; i < 4; i++) {
                        if (ctx->deadVortex[i] == set->unk00.ev.sender) {
                            ctx->deadVortex[i] = 0xFFFF;
                        }
                    }
                    return 1;
                }
            }
        }
        break;
    case 7:
        dispatchSlotAction5IfActive((s32)self, arg2);
        break;
    }
    return 1;
}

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

u8 *lookupHmtMaterialByName(void *, char *, void *);
struct UnkNpcHealth;
void mat3x4Multiply(void *, void *, void *);
void extractOrthonormalFrameFromStruct(void *, void *);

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
        releaseMeshAsset((struct D_main_bss_801394E8_type *)obj->mesh);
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
                        if (validateActorTargetLOS((struct UnkLosActor *)obj->obj) == 1) {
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
                    popNpcSlotFromTail(D_main_bss_80139560[10], arg0);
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

extern f32 D_main_bss_80130BA4;
void *rs_malloc(u32, u16);
void mat34CrossRowsAndCopyPosPtr(void *, void *, void *);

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

void npcSpawnInitMarkActive();
void mat3x4Multiply(void *, void *, void *);
void extractOrthonormalFrameFromStruct(void *, void *);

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
            releaseMeshAsset((struct D_main_bss_801394E8_type *)s->mesh);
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
                    popNpcSlotFromTail(D_main_bss_80139560[10], arg0);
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
            releaseMeshAsset((struct D_main_bss_801394E8_type *)s->mesh);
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
                *(Vec3s_7CEA0 *)s->tex.unk24 = ((struct VortexFieldCtx_7CEA0 *)getNpcContextField8(s->unk4C))->unk24;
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
f32 cosf(f32);

INCLUDE_ASM("asm/nonmatchings/main/7CEA0", npcSpawnInitTimedEffect);

#if 0
// NON_MATCHING: score 3 - regalloc: target loads ctx->unk34 into a2 and copies to s1, mine loads s1 and copies to a2 (cse keeps the load canonical); copy before call, decl swaps, split do-while, comma copy in the arg, cse block split, permuter 900s ruled out; a do{}while(0) end between copy and uses makes data canonical in cse1 but cse2 merges it back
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


void npcSpawnInitMarkActive(struct UnkSpawnNpcOwner *arg0, s32 arg1, u8 *arg2) {
    struct UnkSpawnNpcCtx *ctx = arg0->unk4;

    ctx->unk34->unk1A7 = 1;
    setNpcHealth(ctx->unk34, arg2 + 0x34, 0);
    setObjectDetailLevel(ctx->unk34, 1);
    ctx->unk7C = 0;
}

INCLUDE_ASM("asm/nonmatchings/main/7CEA0", fake_func_80082268);
