#include "common.h"
#include "PR/ultratypes.h"

#include "mission_overlay/0DDED0.h"
#include "mission_overlay/0F09E0.h"
#include "main/1D000.h"
#include "main/98960.h"
#include "main/56F50.h"
#include "main/02420.h"
#include "main/04030.h"
#include "main/3F160.h"
#include "main/47220.h"
#include "main/61290.h"
#include "main/65540.h"
#include "main/67690.h"
#include "main/6C310.h"
#include "main/700B0.h"
#include "main/738F0.h"
#include "main/bss_80130B10.h"
#include "main/bss_80139020.h"
#include "common_variables.h"
#include "levels.h"
#include "mission_overlay/0AB2D0.h"
#include "mission_overlay/0ECD10.h"
#include "mission_overlay/0EDD50.h"
#include "mission_overlay/0F0980.h"
#include "mission_overlay/0F3E90.h"

/* Same layout as in mission_overlay/0F09E0.c. */
struct UnkObjectiveArgs {
    s32 v[6];
};

/* The level dat item a ground transport is placed from (type 0x2B rebel transport, 0x2D cargo, 0x2E combat). */
struct NpcTmpl {
    u16 type;                           /* 0x00 */
    u8 pad02[0xE];
    f32 pos[3];                         /* 0x10 */
    f32 rot[3];                         /* 0x1C */
    f32 scale[3];                       /* 0x28 */
    u16 unk34[0x1C];                    /* 0x34 */
    s32 unk6C;                          /* 0x6C: health */
    struct UnkObjectiveArgs objective;  /* 0x70 */
    s32 unk88;                          /* 0x88: destroy when out of range */
    s32 nameOffset;                     /* 0x8C */
    f32 unk90;                          /* 0x90 */
    f32 unk94;                          /* 0x94 */
    f32 unk98;                          /* 0x98 */
    f32 unk9C;                          /* 0x9C */
    f32 unkA0;                          /* 0xA0 */
    f32 unkA4;                          /* 0xA4: bobbing amplitude */
    s32 unkA8;                          /* 0xA8: detail level */
    s32 unkAC;                          /* 0xAC: wants the fourth slot */
    s32 unkB0;                          /* 0xB0 */
    s32 unkB4;                          /* 0xB4 */
    u8 padB8[0xCC - 0xB8];              /* 0xB8: per-difficulty arrays */
    f32 unkCC;
    f32 unkD0;
    f32 unkD4;
    f32 unkD8;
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
    struct UnkColor4b {
        u8 r, g, b, a;
    } unk34;
}; // size = 0x38

/* Same layout as in main/6C310.c (only the start is used here). */
struct CraftNpcCtx {
    f32 unk0;  /* 0x00 */
    f32 unk4;  /* 0x04 */
    f32 unk8;  /* 0x08 */
    f32 unkC;  /* 0x0C */
    f32 unk10; /* 0x10 */
    f32 unk14; /* 0x14 */
    f32 unk18; /* 0x18 */
};

/* Same layout as in main/6C310.c. */
struct BankingBasis {
    f32 pos[3]; /* 0x00 */
    f32 fwd[3]; /* 0x0C */
    f32 up[3];  /* 0x18 */
};

typedef struct {
    f32 m[4][3];
} NpcMat;

typedef struct {
    f32 x, y, z;
} NpcVec3;

/* Rows: position, forward, up, velocity. */
union NpcFrame {
    Mat4x3 m;
    NpcMat mat;
    struct BankingBasis basis;
    NpcVec3 row[4];
};

struct NpcNodeXform {
    u8 pad00[0x4C];
    u32 flags;
    f32 pivot[3];
    f32 scale[3];
    f32 rot[4];
    f32 pos[3];
};

struct NpcActor {
    union NpcFrame frame;                   /* 0x00 */
    struct D_main_bss_801394E8_type *unk30; /* 0x30: mesh */
    struct NpcTmpl *unk34;                  /* 0x34 */
    void *unk38;                            /* 0x38: object */
    u8 *unk3C[2];                           /* 0x3C: per-limb materials */
    u8 *unk44[2];                           /* 0x44 */
    struct NpcNodeXform *unk4C[2];          /* 0x4C */
    struct NpcNodeXform *unk54[2];          /* 0x54 */
    f32 unk5C;                              /* 0x5C: radius */
    f32 unk60;                              /* 0x60: scale */
    f32 unk64[2];                           /* 0x64: limb yaw */
    f32 unk6C[2];                           /* 0x6C: limb pitch */
    u16 unk74;                              /* 0x74: NPC slot ids */
    u16 unk76;
    u16 unk78;
    u16 unk7A;
    struct CraftNpcCtx *unk7C;              /* 0x7C: path */
    f32 unk80;                              /* 0x80: bobbing phase */
    f32 unk84;                              /* 0x84: bobbing speed */
    u8 audio[0x44];                         /* 0x88: engine audio node */
    u16 unkCC;                              /* 0xCC */
    u8 unkCE;                               /* 0xCE: audio active */
    u8 unkCF;                               /* 0xCF: 0 rebel transport, 1 cargo, 2 combat */
    s8 unkD0;                               /* 0xD0: out-of-range counter */
    u8 unkD1;                               /* 0xD1: 0 start, 1 alive, 2 destroyed */
    s16 unkD2;
    f32 unkD4;
    f32 unkD8;
    f32 unkDC[2];
    f32 unkE4[2];
};

struct NpcOwner {
    u8 pad0[4];
    struct NpcActor *unk4;
};

struct NpcCueDef {
    f32 pos[3];
    f32 val;
};

extern s32 D_main_bss_80137CE4;
extern char D_mission_overlay_800A7E28[];
extern struct NpcCueDef D_mission_overlay_8010A9C4[];
extern struct NpcCueDef D_mission_overlay_8010A9F4;

struct Unk3DAudioNode;
struct Unk3DVecCopy;

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0DDED0", D_mission_overlay_800A7DE0);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0DDED0", D_mission_overlay_800A7DEC);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0DDED0", D_mission_overlay_800A7DF8);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0DDED0", D_mission_overlay_800A7E00);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0DDED0", D_mission_overlay_800A7E0C);

extern f32 D_mission_overlay_8010AA00;
s32 npcTickEffectChannelC(struct NpcOwner *arg0, s32 arg1);
s32 npcTickEffectChannelD(struct NpcOwner *arg0, s32 arg1);
s32 npcTickEffectChannelE(struct NpcOwner *arg0, s32 arg1);
s32 playAttachmentMaterialFadeSound(struct NpcOwner *arg0, s32 arg1);

void npcInitFullModel(struct NpcOwner *arg0) {
    struct NpcActor *actor = arg0->unk4;
    struct NpcTmpl *tmpl = actor->unk34;
    s32 j;
    s32 i;

    actor->unkD1 = 0;
    for (j = 0; j < 2; j++) {
        actor->unk64[j] = 0;
        actor->unk6C[j] = 0;
        actor->unkDC[j] = 1.0f;
        actor->unkE4[j] = 0;
    }
    actor->unkD2 = 0;
    actor->unkD8 = actor->unk34->unk90;
    setNpcHealth(actor->unk38, &actor->unk34->unk6C, actor->unk34);
    setObjectDetailLevel(actor->unk38, actor->unk34->unkA8);
    i = D_main_bss_80137CE4;
    actor->unkD4 = ((f32 *)(i + (s32 *)actor->unk34))[0xC0 / 4];
    initActorMotionParams(actor->unk38, (i + (f32 *)actor->unk34)[0xB8 / 4], (i + (f32 *)actor->unk34)[0xBC / 4],
                          (i + (f32 *)actor->unk34)[0xC4 / 4], ((f32 *)(i + (s32 *)actor->unk34))[0xC8 / 4]);
    switch (actor->unkCF) {
    case 0:
        initObjectAnimSubstruct(actor->unk38, tmpl->unkCC, tmpl->unkD0, tmpl->unkD4, tmpl->unkD8,
                                npcTickEffectChannelC, 0, D_mission_overlay_8010A9C4[actor->unkCF].val, 15.0f, 0);
        break;
    case 1:
        initObjectAnimSubstruct(actor->unk38, tmpl->unkCC, tmpl->unkD0, tmpl->unkD4, tmpl->unkD8,
                                npcTickEffectChannelD, 0, D_mission_overlay_8010A9C4[actor->unkCF].val, 15.0f, 0);
        break;
    case 2:
        initObjectAnimSubstruct(actor->unk38, tmpl->unkCC, tmpl->unkD0, tmpl->unkD4, tmpl->unkD8,
                                playAttachmentMaterialFadeSound, 0, D_mission_overlay_8010A9C4[actor->unkCF].val,
                                15.0f, 0);
        initObjectAnimSubstruct(actor->unk38, tmpl->unkCC, tmpl->unkD0, tmpl->unkD4, tmpl->unkD8,
                                npcTickEffectChannelE, 1, D_mission_overlay_8010AA00, 15.0f, 0);
        break;
    }
}

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0DDED0", D_mission_overlay_800A7E28);

s32 npcTickEffectChannelC(struct NpcOwner *arg0, s32 arg1) {
    struct NpcActor *actor = arg0->unk4;
    u8 buf[0x30];
    f32 progress;
    f32 weight;
    u8 hit;

    lookupHmtTextureByName(actor->unk30, D_mission_overlay_800A7E28, 0, buf, 0, 0);
    weight = (D_main_bss_80137CE4 + (f32 *)actor->unk34)[0xDC / 4];
    if (weight != 0.0f) {
        resolveNpcAttachmentPos(actor->unk38, buf, D_mission_overlay_8010A9C4[actor->unkCF].val, weight);
    }
    hit = tickProgressChannel(actor->unk38, buf, 0, &progress);
    if (hit == 1) {
        actor->unkDC[0] = 0.0f;
        triggerCueWithSlotEffect(actor->unk38, 0, buf, D_mission_overlay_8010A9C4[actor->unkCF].pos, hit,
                                 D_mission_overlay_8010A9C4[actor->unkCF].val, progress);
        play3DSoundEvent(0, (struct Unk3DVecCopy *)actor, (struct Unk3DVecCopy *)actor->frame.m[3], 18.0f, 0.5f, 0, 0x48, 0x6E, 0x28);
    }
    return 0;
}

s32 npcTickEffectChannelD(struct NpcOwner *arg0, s32 arg1) {
    struct NpcActor *actor = arg0->unk4;
    u8 buf[0x30];
    f32 progress;
    f32 weight;
    u8 hit;

    lookupHmtTextureByName(actor->unk30, D_mission_overlay_800A7E28, 0, buf, 0, 0);
    weight = (D_main_bss_80137CE4 + (f32 *)actor->unk34)[0xDC / 4];
    if (weight != 0.0f) {
        resolveNpcAttachmentPos(actor->unk38, buf, D_mission_overlay_8010A9C4[actor->unkCF].val, weight);
    }
    hit = tickProgressChannel(actor->unk38, buf, 0, &progress);
    if (hit == 1) {
        actor->unkDC[0] = 0.0f;
        triggerCueWithSlotEffect(actor->unk38, 2, buf, D_mission_overlay_8010A9C4[actor->unkCF].pos, hit,
                                 D_mission_overlay_8010A9C4[actor->unkCF].val, progress);
        play3DSoundEvent(0, (struct Unk3DVecCopy *)actor, (struct Unk3DVecCopy *)actor->frame.m[3], 18.0f, 0.4f, 0, 0x48, 0x6E, 0x28);
    }
    return 0;
}

s32 npcTickEffectChannelE(struct NpcOwner *arg0, s32 arg1) {
    struct NpcActor *actor = arg0->unk4;
    u8 buf0[0x30];
    u8 buf1[0x30];
    u8 mtx[0x30];
    f32 progress;
    f32 weight;
    u8 hit;

    lookupHmtTextureByName(actor->unk30, "a_b", 0, buf0, mtx, 0);
    lookupHmtTextureByName(actor->unk30, "a_b", 1, buf1, mtx, 1);
    weight = (D_main_bss_80137CE4 + (f32 *)actor->unk34)[0xDC / 4];
    if (weight != 0.0f) {
        resolveNpcAttachmentPos(actor->unk38, buf0, D_mission_overlay_8010A9F4.val, weight);
        resolveNpcAttachmentPos(actor->unk38, buf1, D_mission_overlay_8010A9F4.val, weight);
    }
    hit = tickProgressChannel(actor->unk38, buf0, 1, &progress);
    if (hit == 1) {
        actor->unkDC[1] = 0.0f;
        triggerCueWithSlotEffect(actor->unk38, 0, buf0, D_mission_overlay_8010A9F4.pos, hit,
                                 D_mission_overlay_8010A9F4.val, progress);
        triggerCueWithSlotEffect(actor->unk38, 0, buf1, D_mission_overlay_8010A9F4.pos, 0,
                                 D_mission_overlay_8010A9F4.val, progress);
        play3DSoundEvent(0, (struct Unk3DVecCopy *)actor, (struct Unk3DVecCopy *)actor->frame.m[3], 18.0f, 0.3f, 0, 0x1D, 0x78, 0x28);
    }
    return 0;
}

s32 playAttachmentMaterialFadeSound(struct NpcOwner *arg0, s32 arg1) {
    struct NpcActor *actor = arg0->unk4;
    u8 buf[0x30];
    f32 progress;
    f32 weight;
    u8 hit;

    lookupHmtTextureByName(actor->unk30, D_mission_overlay_800A7E28, 0, buf, 0, 0);
    weight = (D_main_bss_80137CE4 + (f32 *)actor->unk34)[0xDC / 4];
    if (weight != 0.0f) {
        resolveNpcAttachmentPos(actor->unk38, buf, D_mission_overlay_8010A9C4[actor->unkCF].val, weight);
    }
    hit = tickProgressChannel(actor->unk38, buf, 0, &progress);
    if (hit == 1) {
        actor->unkDC[0] = 0.0f;
        triggerCueWithSlotEffect(actor->unk38, 0, buf, D_mission_overlay_8010A9C4[actor->unkCF].pos, hit,
                                 D_mission_overlay_8010A9C4[actor->unkCF].val, progress);
        play3DSoundEvent(0, (struct Unk3DVecCopy *)actor, (struct Unk3DVecCopy *)actor->frame.m[3], 19.0f, 0.5f, 0, 0x48, 0x78, 0x28);
    }
    return 0;
}

void transformVec3ByMat34(NpcMat *, f32 *, f32 *);

void transformCraftDualAnchorsAndApplyMotion(struct NpcActor *actor, f32 dt) {
    s32 i;
    NpcMat saved;
    NpcMat mtx;

    for (i = 0; i < 2; i++) {
        if (isPendingChildNpcActive(actor->unk38) != 1) {
            continue;
        }
        saved = actor->frame.mat;
        buildRotationMatrixSlot0(&mtx, actor->unk6C[i]);
        composeRotationMatrixSlot1((f32 (*)[3])&mtx, actor->unk64[i]);
        transformVec3ByMat34(&mtx, saved.m[1], actor->frame.m[1]);
        transformVec3ByMat34(&mtx, saved.m[2], actor->frame.m[2]);
        if (validateActorTargetLOS(actor->unk38) == 1) {
            switch (i) {
            case 0:
                applyToObjectSubstructByFlag(actor->unk38, dt, 0, 0);
                break;
            case 1:
                applyToObjectSubstructByFlag(actor->unk38, dt, 0, 1);
                break;
            }
        }
        actor->frame.mat = saved;
    }
}

/* Per-kind limb table (D_mission_overlay_8010AA04, stride 0x50). */
struct NpcBobDef {
    char *unk00[2];   /* 0x00: material names, limb part 1 */
    char *unk08[2];   /* 0x08: material names, limb part 2 */
    NpcVec3 unk10[2];
    f32 unk28[2];
    f32 unk30[2];
    f32 unk38[2];
    f32 unk40[2];
    f32 unk48[2];
};

struct NpcObjState {
    u8 node[0x44];       /* 0x00: audio node */
    u16 unk44;           /* 0x44 */
    u8 unk46;            /* 0x46: audio active */
    struct DatNode dat;  /* 0x48 */
};

struct NpcObj {
    u8 pad0[0x1A8];
    struct NpcObjState *unk1A8;
};

extern struct NpcBobDef D_mission_overlay_8010AA04[];
extern NpcVec3 D_mission_overlay_8010A964;
void mat34CrossRowsAndCopyPos(void *, void *, f32);
void vec3Cross(f32 *, f32 *, f32 *);

/* The yaw/pitch helpers of tickCraftSplineOrientation (0E0790) and its 0E5080 variant. The yaw inline's locals are
   one stack chunk, so the second branch's locals reuse the first branch's slots. */
static inline f32 npcSignedYaw(NpcVec3 *v) {
    NpcVec3 cross;
    NpcVec3 ref;
    NpcVec3 cur;
    f32 angle;

    angle = constMinusSinfApprox(vec3Dot(&D_mission_overlay_8010A964.x, &v->x) /
                                 (vec3Length(&D_mission_overlay_8010A964.x) * vec3Length(&v->x))) *
            57.29578f;
    ref = D_mission_overlay_8010A964;
    ref.y = 0.0f;
    cur = *v;
    cur.y = 0.0f;
    vec3Cross(&cross.x, &ref.x, &cur.x);
    if (0.0f <= cross.y) {
        return angle;
    }
    return -angle;
}

static inline f32 npcSignedPitch(NpcVec3 *v) {
    f32 angle;

    angle = constMinusSinfApprox(vec3Dot(&D_mission_overlay_8010A964.x, &v->x) /
                                 (vec3Length(&D_mission_overlay_8010A964.x) * vec3Length(&v->x))) *
            57.29578f;
    if (v->y <= 0.0f) {
        return angle;
    }
    return -angle;
}

#define BOB_DEF (D_mission_overlay_8010AA04[actor->unkCF])

void tickEnemyCraftWithDestruction(struct NpcActor *actor, f32 dt) {
    NpcMat m;
    NpcMat inv;
    NpcVec3 dir;
    NpcVec3 local;
    u8 meshBuf[0x30];
    struct NpcObjState *st;
    f32 *mesh;
    s32 i;
    u8 big;
    f32 angle;
    f32 limit;

    for (i = 0; i < 2; i++) {
        if (isPendingChildNpcActive(actor->unk38) == 1 && computeActorAnchorDeltaAfterLOS(actor->unk38) == 1) {
            NpcVec3 axis;
            f32 quat[4];

            mesh = getObjectMeshTransformOrLocal(actor->unk38, meshBuf);
            mat34CrossRowsAndCopyPos(&m, actor, 1.0f);
            mat3x3InverseInto(inv.m, m.m);
            transformVec3ByMat34(&inv, mesh, &local.x);
            local.x += BOB_DEF.unk10[i].x * actor->unk60;
            local.y += BOB_DEF.unk10[i].y * actor->unk60;
            local.z += BOB_DEF.unk10[i].z * actor->unk60;
            vec3NormalizeInto(&dir.x, &local.x);
            buildRotationMatrixSlot0(m.m, actor->unk6C[i]);
            composeRotationMatrixSlot1(m.m, actor->unk64[i]);
            transformVec3ByMat34(&m, &D_mission_overlay_8010A964.x, &local.x);
            angle = constMinusSinfApprox(vec3Dot(&local.x, &dir.x)) * 57.29578f;
            /* if/else with the stop-sound code in each branch (cross-jumping merges them): a goto to a shared
               label keeps this block's locals from being freed, and the frame grows by 0x20. */
            if (angle > 0.001f) {
                big = 0;
                if (angle > 10.0f) {
                    big = 1;
                }
                limit = actor->unkD4 * (dt * 30.0f);
                if (limit < angle) {
                    angle = limit;
                }
                vec3Cross(&axis.x, &local.x, &dir.x);
                normalize_vector(&axis.x);
                quatFromAxisAngle(quat, &axis.x, angle);
                rotateVec3ByQuat(quat, &local.x, &dir.x);
                axis.y = 0.0f;
                axis.x = dir.x;
                axis.z = dir.z;
                angle = npcSignedYaw(&axis);
                buildRotationMatrixSlot1(m.m, -angle);
                transformVec3ByMat34(&m, &dir.x, &axis.x);
                axis.x = 0.0f;
                actor->unk64[i] = angle;
                actor->unk6C[i] = npcSignedPitch(&axis);
                if (BOB_DEF.unk28[i] < actor->unk64[i]) {
                    actor->unk64[i] = BOB_DEF.unk28[i];
                    big = 0;
                } else if (actor->unk64[i] < BOB_DEF.unk30[i]) {
                    actor->unk64[i] = BOB_DEF.unk30[i];
                    big = 0;
                }
                if (BOB_DEF.unk38[i] < actor->unk6C[i]) {
                    actor->unk6C[i] = BOB_DEF.unk38[i];
                    big = 0;
                } else if (actor->unk6C[i] < BOB_DEF.unk40[i]) {
                    actor->unk6C[i] = BOB_DEF.unk40[i];
                    big = 0;
                }
                if (big) {
                    st = ((struct NpcObj *)actor->unk38)->unk1A8;
                    if (st->unk46 == 0) {
                        st->unk46 = 1;
                        st->unk44 = 0x2000;
                        switch (actor->unkCF) {
                        case 0:
                            play3DSoundEventVariant((struct Unk3DAudioNode *)st, (struct Unk3DVecCopy *)actor,
                                                    (struct Unk3DVecCopy *)actor->frame.m[3], 8.0f, 0.1f, 7, 0x4B, 1, 0x7F, 0x28);
                            break;
                        case 1:
                            play3DSoundEventVariant((struct Unk3DAudioNode *)st, (struct Unk3DVecCopy *)actor,
                                                    (struct Unk3DVecCopy *)actor->frame.m[3], 8.0f, 0.1f, 7, 0x4B, 1, 0x7F, 0x28);
                            break;
                        case 2:
                            play3DSoundEventVariant((struct Unk3DAudioNode *)st, (struct Unk3DVecCopy *)actor,
                                                    (struct Unk3DVecCopy *)actor->frame.m[3], 8.0f, 0.1f, 7, 0x4B, 1, 0x7F, 0x28);
                            break;
                        }
                    }
                }
            } else {
                st = ((struct NpcObj *)actor->unk38)->unk1A8;
                if (st->unk46 == 1) {
                    st->unk46 = 0;
                    factor5RemoveListNode((void *)st);
                }
            }
        } else {
            NpcMat m2;
            NpcVec3 rotated;
            NpcVec3 tvec;
            NpcVec3 flat;
            f32 quat2[4];

            buildRotationMatrixSlot0(m2.m, actor->unk6C[i]);
            composeRotationMatrixSlot1(m2.m, actor->unk64[i]);
            transformVec3ByMat34(&m2, &D_mission_overlay_8010A964.x, &tvec.x);
            angle = constMinusSinfApprox(vec3Dot(&D_mission_overlay_8010A964.x, &tvec.x)) * 57.29578f;
            if (angle > 0.001f) {
                if (angle > 10.0f) {
                    st = ((struct NpcObj *)actor->unk38)->unk1A8;
                    if (st->unk46 == 0) {
                        st->unk46 = 1;
                        st->unk44 = 0x2000;
                        switch (actor->unkCF) {
                        case 0:
                            play3DSoundEventVariant((struct Unk3DAudioNode *)st, (struct Unk3DVecCopy *)actor,
                                                    (struct Unk3DVecCopy *)actor->frame.m[3], 8.0f, 0.1f, 7, 0x4B, 1, 0x7F, 0x28);
                            break;
                        case 1:
                            play3DSoundEventVariant((struct Unk3DAudioNode *)st, (struct Unk3DVecCopy *)actor,
                                                    (struct Unk3DVecCopy *)actor->frame.m[3], 8.0f, 0.1f, 7, 0x4B, 1, 0x7F, 0x28);
                            break;
                        case 2:
                            play3DSoundEventVariant((struct Unk3DAudioNode *)st, (struct Unk3DVecCopy *)actor,
                                                    (struct Unk3DVecCopy *)actor->frame.m[3], 8.0f, 0.1f, 7, 0x4B, 1, 0x7F, 0x28);
                            break;
                        }
                    }
                }
                limit = actor->unkD4 * (dt * 30.0f);
                if (limit < angle) {
                    angle = limit;
                }
                vec3Cross(&flat.x, &tvec.x, &D_mission_overlay_8010A964.x);
                normalize_vector(&flat.x);
                quatFromAxisAngle(quat2, &flat.x, angle);
                rotateVec3ByQuat(quat2, &tvec.x, &rotated.x);
                flat.y = 0.0f;
                flat.x = rotated.x;
                flat.z = rotated.z;
                angle = npcSignedYaw(&flat);
                buildRotationMatrixSlot1(m2.m, -angle);
                transformVec3ByMat34(&m2, &rotated.x, &flat.x);
                flat.x = 0.0f;
                actor->unk64[i] = angle;
                actor->unk6C[i] = npcSignedPitch(&flat);
            } else {
                st = ((struct NpcObj *)actor->unk38)->unk1A8;
                if (st->unk46 == 1) {
                    st->unk46 = 0;
                    factor5RemoveListNode((void *)st);
                }
            }
        }
    }
}

#undef BOB_DEF

void func_mission_overlay_800DE4EC(struct NpcActor *actor, f32 dt) {
    f32 (*mtx)[3];
    struct NpcNodeXform *node;
    s32 i;

    for (i = 0; i < 2; i++) {
        if (actor->unk3C[i] != NULL) {
            mtx = (f32 (*)[3])(actor->unk3C[i] + 0x1C);
            node = actor->unk4C[i];
            clearVec4QuadStruct(mtx);
            if (node->flags & 1) {
                addVec3At0x24(mtx, -node->pivot[0], -node->pivot[1], -node->pivot[2]);
            }
            if (node->flags & 2) {
                applyScaleToMat3x4(mtx, node->scale[0], node->scale[1], node->scale[2]);
            }
            if (node->flags & 4) {
                composeQuatToMat3x4(mtx, node->rot);
            }
            composeRotationMatrixSlot1((f32 (*)[3])mtx, actor->unk64[i]);
            if ((node->flags & 9) == 9) {
                addVec3At0x24(mtx, node->pos[0] + node->pivot[0], node->pos[1] + node->pivot[1],
                              node->pos[2] + node->pivot[2]);
            } else if ((node->flags & 9) == 8) {
                addVec3At0x24(mtx, node->pos[0], node->pos[1], node->pos[2]);
            } else if (node->flags & 1) {
                addVec3At0x24(mtx, node->pivot[0], node->pivot[1], node->pivot[2]);
            }
        }
        if (actor->unk44[i] != NULL) {
            mtx = (f32 (*)[3])(actor->unk44[i] + 0x1C);
            node = actor->unk54[i];
            clearVec4QuadStruct(mtx);
            if (node->flags & 1) {
                addVec3At0x24(mtx, -node->pivot[0], -node->pivot[1], -node->pivot[2]);
            }
            if (node->flags & 2) {
                applyScaleToMat3x4(mtx, node->scale[0], node->scale[1], node->scale[2]);
            }
            if (node->flags & 4) {
                composeQuatToMat3x4(mtx, node->rot);
            }
            addVec3At0x24(mtx, 0.0f, 0.0f, -actor->unkE4[i] * D_mission_overlay_8010AA04[actor->unkCF].unk48[i]);
            composeRotationMatrixSlot0(mtx, actor->unk6C[i]);
            if ((node->flags & 9) == 9) {
                addVec3At0x24(mtx, node->pos[0] + node->pivot[0], node->pos[1] + node->pivot[1],
                              node->pos[2] + node->pivot[2]);
            } else if ((node->flags & 9) == 8) {
                addVec3At0x24(mtx, node->pos[0], node->pos[1], node->pos[2]);
            } else if (node->flags & 1) {
                addVec3At0x24(mtx, node->pivot[0], node->pivot[1], node->pivot[2]);
            }
        }
    }
    mat34CrossRowsAndCopyPos(actor->unk30->meshdef0[0].mtx, actor, actor->unk60);
}

/* Path parameters per ground transport kind (D_mission_overlay_8010A970, stride 0x1C). */
struct NpcPathDef {
    f32 unk00; /* 0x00: path unk14 */
    f32 unk04; /* 0x04: path unk10 */
    f32 unk08; /* 0x08 */
    f32 unk0C; /* 0x0C */
    f32 unk10; /* 0x10: path unk4, scaled */
    f32 unk14; /* 0x14: path unk18 */
    u16 unk18;
    u16 unk1A; /* 0x1A */
};

/* Message 4 (draw). */
struct NpcDrawMsg {
    struct UnkRenderCtx *render;  /* 0x00 */
    s32 unk04;
    struct CraftNode **nodes;     /* 0x08 */
};

/* Message 5 (hit). */
struct NpcHitMsg {
    u16 unk00;                    /* 0x00: projectile slot */
    u16 unk02;                    /* 0x02: shooter */
    u16 unk04;
    u16 unk06;                    /* 0x06: damage */
};

/* Message 9: the layout after the first word depends on the sub-kind at 0x18. */
struct NpcSetMsg {
    union {
        s32 asInt;
        f32 asFloat;
    } unk00;                      /* 0x00 */
    union {
        s32 asInt;
        f32 asFloat;
    } unk04;                      /* 0x04 */
    struct {
        u8 unk08;
        u8 unk09;
        u8 unk0A;
    } unk08;                      /* 0x08 */
    u8 pad0B[0x18 - 0xB];
    u8 unk18;                     /* 0x18 */
};

extern f32 D_mission_overlay_8010A960[];
extern struct NpcPathDef D_mission_overlay_8010A970[];
extern f32 D_mission_overlay_8010C0A0;
struct D_main_bss_801394E8_type *walkMeshdef0List(char *);
void composeEulerRotationXYZ(Mat4x3, f32, f32, f32);
u8 *lookupHmtMaterialByName(void *, char *, s32 *);
f32 sinf(f32);
void zmemcpy(u8 *, u8 *, u32);

/* Bobs the transport up and down. An inline: its locals form one stack chunk that the destruction
   vectors reuse afterwards. */
static inline void groundTransportBob(struct NpcActor *ctx, f32 dt) {
    NpcMat m;
    f32 off[3];
    f32 out[3];

    ctx->unk80 += dt * ctx->unk84;
    if (ctx->unk80 > 1.0f) {
        ctx->unk80 -= 2.0f;
    }
    mat34CrossRowsAndCopyPos(&m, ctx, 1.0f);
    m.m[3][2] = 0.0f;
    m.m[3][1] = 0.0f;
    m.m[3][0] = 0.0f;
    off[2] = 0.0f;
    off[0] = 0.0f;
    off[1] = sinf(ctx->unk80 * 3.1415927f) * ctx->unk34->unkA4 * 0.25f;
    transformVec3ByMat34(&m, off, out);
    ctx->frame.m[0][0] += out[0];
    ctx->frame.m[0][1] += out[1];
    ctx->frame.m[0][2] += out[2];
}

s32 npcGroundTransportUpdate(struct D_80130BB8_type *self, u16 msg, void *arg2) {
    struct NpcActor *ctx;
    struct NpcTmpl *tmpl;
    struct NpcObjState *st;
    struct NpcObjState *state; /* message 1 only (s2 there; st is s0 in messages 2-4, message 5 has its own) */
    char *meshName;
    char *name;
    f32 inv;
    f32 dt;
    f32 step;
    s32 i;
    s32 j;
    s32 n;
    s32 k;                     /* debris loops; the material loop counter i gets its own register */

    ctx = self->unk04;
    switch (msg) {
    case 1:
        tmpl = arg2;
        ctx->unk34 = arg2;
        meshName = NULL;
        switch (tmpl->type) {
        case 0x2B:
            ctx->unkCF = 0;
            meshName = "reb_transport";
            break;
        case 0x2D:
            ctx->unkCF = 1;
            meshName = "cargo_v01";
            break;
        case 0x2E:
            ctx->unkCF = 2;
            meshName = "r_combat";
            break;
        }
        ctx->unk30 = walkMeshdef0List(meshName);
        ctx->unk30->unk04 = D_mission_overlay_8010A960;
        ctx->frame.m[0][0] = tmpl->pos[0];
        ctx->frame.m[0][1] = tmpl->pos[1];
        ctx->frame.m[0][2] = tmpl->pos[2];
        composeEulerRotationXYZ(ctx->frame.m, tmpl->rot[0], tmpl->rot[1], tmpl->rot[2]);
        ctx->frame.m[3][0] = ctx->frame.m[3][1] = ctx->frame.m[3][2] = 0.0f;
        inv = 1.0f / ctx->unk30->object_entry->afloat;
        ctx->unk60 = inv * tmpl->scale[0];
        initVec4TripletFromArgs(ctx->unk30->meshdef0[0].mtx, inv * tmpl->scale[0], inv * tmpl->scale[1],
                                inv * tmpl->scale[2]);
        composeRotationMatrixSlot0(ctx->unk30->meshdef0[0].mtx, tmpl->rot[0]);
        composeRotationMatrixSlot1(ctx->unk30->meshdef0[0].mtx, tmpl->rot[1]);
        composeRotationMatrixSlot2(ctx->unk30->meshdef0[0].mtx, tmpl->rot[2]);
        addVec3At0x24(ctx->unk30->meshdef0[0].mtx, ctx->frame.m[0][0], ctx->frame.m[0][1], ctx->frame.m[0][2]);
        ctx->unk5C = ctx->unk30->object_entry->afloat_list[2] * ctx->unk60;
        self->unk08 = ctx;
        self->unk0C = (u32)ctx->unk30;
        ctx->unk74 = popNpcSlotFromTail(D_main_bss_80139560[14], self);
        ctx->unk76 = popNpcSlotFromTail(D_main_bss_80139560[tmpl->unkA8 == 1 ? 0x17 : 0x16], self);
        ctx->unkD0 = 0;
        ctx->unk80 = ((f32)(rand() & 0x7F) - 64.0f) / 64.064064f;
        ctx->unk84 = 1.0f;
        for (i = 0; i < 2; i++) {
            if (D_mission_overlay_8010AA04[ctx->unkCF].unk00[i] != NULL) {
                ctx->unk3C[i] = lookupHmtMaterialByName(ctx->unk30, D_mission_overlay_8010AA04[ctx->unkCF].unk00[i],
                                                        (s32 *)&ctx->unk4C[i]);
            } else {
                ctx->unk3C[i] = NULL;
            }
            if (D_mission_overlay_8010AA04[ctx->unkCF].unk08[i] != NULL) {
                ctx->unk44[i] = lookupHmtMaterialByName(ctx->unk30, D_mission_overlay_8010AA04[ctx->unkCF].unk08[i],
                                                        (s32 *)&ctx->unk54[i]);
            } else {
                ctx->unk44[i] = NULL;
            }
        }
        ctx->unk78 = popNpcSlotFromTail(D_main_bss_80139560[tmpl->unkA8 == 1 ? 7 : 9], self);
        if (tmpl->unkAC != 0) {
            ctx->unk7A = popNpcSlotFromTail(D_main_bss_80139560[tmpl->unkA8 == 1 ? 0xD : 0xC], self);
        } else {
            ctx->unk7A = 0xFFFF;
        }
        createAndInitObject((struct UnkPooledObject **)&ctx->unk38, 0x80, self, (void *)npcInitFullModel, NULL);
        state = ((struct NpcObj *)ctx->unk38)->unk1A8;
        state->unk46 = 0;
        ctx->unkCE = 0;
        /* Integer add: a char * add puts the operands of the addu the other way round. */
        name = (char *)(tmpl->nameOffset + (s32)tmpl);
        if (*name != '-') {
            initActorAsType1(ctx->unk38, getLevelDatItemByName(name), ctx->unkD8, ctx->unk34->unk9C, ctx->unk34->unk94,
                             ctx->unk34->unk98, 0.0f);
            setType1ActorField40(ctx->unk38, ctx->unk34->unkA0);
            updateObjectFlags110(ctx->unk38, 0x17, 0);
            ctx->unkCE = 1;
            ctx->unkCC = 0x2000;
            switch (ctx->unkCF) {
            case 0:
                play3DSoundEventVariant((void *)ctx->audio, (void *)ctx, (void *)ctx->frame.m[3], 5.0f, 0.4f, 0xF, 0x4C, 1,
                                        0x50, 0);
                break;
            case 1:
                play3DSoundEventVariant((void *)ctx->audio, (void *)ctx, (void *)ctx->frame.m[3], 5.0f, 0.1f, 0xF, 0x4C, 1,
                                        0x50, 0);
                break;
            case 2:
                play3DSoundEventVariant((void *)ctx->audio, (void *)ctx, (void *)ctx->frame.m[3], 8.0f, 0.6f, 0xF, 0x4C, 1,
                                        0x78, 0);
                break;
            }
        }
        ctx->unk7C = allocateAndInitCraftNpcContext(D_mission_overlay_8010A970[ctx->unkCF].unk0C * ctx->unk60,
                                                    D_mission_overlay_8010A970[ctx->unkCF].unk08 * ctx->unk60,
                                                    D_mission_overlay_8010A970[ctx->unkCF].unk1A);
        ctx->unk7C->unk14 = D_mission_overlay_8010A970[ctx->unkCF].unk00;
        ctx->unk7C->unk4 = D_mission_overlay_8010A970[ctx->unkCF].unk10 * ctx->unk60;
        ctx->unk7C->unk10 = D_mission_overlay_8010A970[ctx->unkCF].unk04;
        ctx->unk7C->unk18 = D_mission_overlay_8010A970[ctx->unkCF].unk14;
        dispatchDatSubtypeByRandomIndex(&state->dat, (void *)ctx->unk30);
        return 1;
    case 2:
        st = ((struct NpcObj *)ctx->unk38)->unk1A8;
        if (st->unk46 == 1) {
            st->unk46 = 0;
            factor5RemoveListNode((void *)st);
        }
        if (ctx->unkCE == 1) {
            ctx->unkCE = 0;
            factor5RemoveListNode((void *)ctx->audio);
        }
        walkDatTreeAndCollectSubtypes(&st->dat, ctx->unk30);
        if (ctx->unk7C != NULL) {
            rs_free(ctx->unk7C);
        }
        initActorRenderDescriptorIfUninit(ctx->unk38, getNpcCurrentHealth(ctx->unk38) < 1, (void *)ctx->unk34, 0,
                                          &ctx->unk34->objective);
        clearPendingAndDestroyChildNpc(&ctx->unk38);
        releaseMeshAsset(ctx->unk30);
        return 1;
    case 3:
        dt = *(f32 *)arg2;
        step = dt * 4.0f;
        st = ((struct NpcObj *)ctx->unk38)->unk1A8;
        for (j = 0; j < 2; j++) {
            if (ctx->unkDC[j] < 1.0f) {
                ctx->unkDC[j] += step;
                if (ctx->unkDC[j] > 1.0f) {
                    ctx->unkDC[j] = 1.0f;
                    ctx->unkE4[j] = 0.0f;
                } else if (ctx->unkDC[j] < 0.2f) {
                    ctx->unkE4[j] = ctx->unkDC[j] * 5.0f;
                } else {
                    ctx->unkE4[j] = 1.0f - (ctx->unkDC[j] - 0.2f) * 1.25f;
                }
            }
        }
        switch (ctx->unkD1) {
        case 0:
            ctx->unkD1 = 1;
        case 1:
            func_mission_overlay_800AA6D0((void *)ctx, dt, ctx->unk34->unk34);
            dispatchEffectByActorType(ctx->unk38, dt);
            groundTransportBob(ctx, dt);
            func_mission_overlay_800DE4EC(ctx, dt);
            func_mission_overlay_800EFDE0((s32)ctx->unk38, ctx->unk34->unkB0, ctx->unk34->unkB4, dt);
            tickEnemyCraftWithDestruction(ctx, dt);
            transformCraftDualAnchorsAndApplyMotion(ctx, dt);
            break;
        case 2:
            func_mission_overlay_800DE4EC(ctx, dt);
            {
                f32 pos[3];
                f32 vel[3];
                NpcMat mat;

                switch (ctx->unkCF) {
                case 0:
                case 1:
                    n = (rand() & 1) + 2;
                    for (k = 0; k < n; k++) {
                        composeRandomRotationMatrix(pos, vel, ctx->unk5C * 0.5f, 0x5A, 0, 0);
                        pos[0] += ctx->frame.m[0][0] + ctx->frame.m[1][0] * ctx->unk5C / 1.5f;
                        pos[1] += ctx->frame.m[0][1] + ctx->frame.m[1][1] * ctx->unk5C / 1.5f;
                        pos[2] += ctx->frame.m[0][2] + ctx->frame.m[1][2] * ctx->unk5C / 1.5f;
                        scaleVec3ByRandomRange(vel, 3.0f, 4.0f);
                        spawnDebris1Npc((s32)pos, (s32)vel, 30.0f, 0.8f, 0.3f);
                        composeRandomRotationMatrix(pos, vel, ctx->unk5C * 0.5f, 0x5A, 0, 0);
                        pos[0] += ctx->frame.m[0][0] - ctx->frame.m[1][0] * ctx->unk5C / 1.5f;
                        pos[1] += ctx->frame.m[0][1] - ctx->frame.m[1][1] * ctx->unk5C / 1.5f;
                        pos[2] += ctx->frame.m[0][2] - ctx->frame.m[1][2] * ctx->unk5C / 1.5f;
                        scaleVec3ByRandomRange(vel, 3.0f, 4.0f);
                        spawnDebris1Npc((s32)pos, (s32)vel, 30.0f, 0.8f, 0.3f);
                    }
                    spawnDestructionEffectBurst(ctx->frame.m[0], 0xFFFF, 1.0f, 0.7f, 1.2f, 0.5f);
                    zmemcpy((u8 *)&mat, (u8 *)ctx, 0x30);
                    mat.m[3][0] = ctx->unk5C * 0.4f;
                    mat.m[3][1] = ctx->unk5C * 0.4f;
                    mat.m[3][2] = ctx->unk5C * 0.9f;
                    gameStateByteGatedNpcHelper(2, (s32)&mat, 0, ctx->unk5C, ctx->unk5C * 1.5f, 0.35f);
                    spawnSplineWalkerCraft(ctx, D_mission_overlay_8010A970[ctx->unkCF].unk0C * ctx->unk60 * 4.0f,
                                           D_mission_overlay_8010A970[ctx->unkCF].unk08 * ctx->unk60 * 1.5f, 0xC);
                    break;
                default:
                    n = (s16)((s16)rand() % 3) + 3;
                    for (k = 0; k < n; k++) {
                        composeRandomRotationMatrix(pos, vel, ctx->unk5C * 0.5f, 0x5A, 0, 0);
                        pos[0] += ctx->frame.m[0][0];
                        pos[1] += ctx->frame.m[0][1];
                        pos[2] += ctx->frame.m[0][2];
                        scaleVec3ByRandomRange(vel, 3.0f, 4.0f);
                        spawnDebris1Npc((s32)pos, (s32)vel, 30.0f, 0.8f, 0.3f);
                    }
                    spawnDestructionEffectBurst(ctx->frame.m[0], 0xFFFF, 1.0f, 0.7f, 1.2f, 0.5f);
                    zmemcpy((u8 *)&mat, (u8 *)ctx, 0x30);
                    mat.m[3][0] = ctx->unk5C * 0.8f;
                    mat.m[3][1] = ctx->unk5C * 0.4f;
                    mat.m[3][2] = ctx->unk5C * 0.8f;
                    gameStateByteGatedNpcHelper(2, (s32)&mat, 0, ctx->unk5C, ctx->unk5C * 1.5f, 0.35f);
                    spawnSplineWalkerCraft(ctx, D_mission_overlay_8010A970[ctx->unkCF].unk0C * ctx->unk60 * 2.5f,
                                           D_mission_overlay_8010A970[ctx->unkCF].unk08 * ctx->unk60 * 1.5f, 0xC);
                    break;
                }
            }
            spawnNpcType0xAFromTemplate((s32)ctx, ctx->unk5C * 5.0f);
            switch (ctx->unkCF) {
            case 0:
                play3DSoundEvent(NULL, (void *)ctx, (void *)ctx->frame.m[3], 24.0f, 0.5f, 0, 0x21, 0x7D, 0x50);
                break;
            case 1:
                play3DSoundEvent(NULL, (void *)ctx, (void *)ctx->frame.m[3], 24.0f, 0.5f, 0, 0x21, 0x7D, 0x50);
                break;
            case 2:
                play3DSoundEvent(NULL, (void *)ctx, (void *)ctx->frame.m[3], 24.0f, 0.5f, 0, 0x22, 0x7D, 0x50);
                break;
            }
            destroyNpcSlotByIndex(self->unk16);
            return 1;
        }
        if (isNpcWithinActiveReferenceRange(ctx->frame.m[0]) != 0 || ctx->unk34->unk88 == 0) {
            ctx->unkD0 = 0;
        } else if (++ctx->unkD0 >= 0x15) {
            destroyNpcSlotByIndex(self->unk16);
            return 1;
        }
        destroyObjectOwnedNpcSlot(ctx->unk38);
        if (st->dat.unk00 != 0xFF) {
            walkDatTreeAndScaleLeafByFloat(&st->dat, (s32)ctx->unk30, *(f32 *)arg2);
        }
        return 1;
    case 4:
        {
            struct NpcDrawMsg *draw = arg2;

            st = ((struct NpcObj *)ctx->unk38)->unk1A8;
            if (st->unk46 != 0) {
                updateActive3DAudioSource((void *)st, (void *)ctx, (void *)ctx->frame.m[3], 0x7F);
            }
            if (ctx->unkCE != 0) {
                updateActive3DAudioSource((void *)ctx->audio, (void *)ctx, (void *)ctx->frame.m[3], 0x7F);
            }
            if (addNpcToVisibilityBucket(*(struct UnkRenderCtx **)arg2, ctx->unk30, ctx->frame.m, ctx->unk5C) != 0 &&
                st->dat.unk00 != 0xFF) {
                walkDatTreeAndVisitChildren(&st->dat, (void *)ctx->unk30, arg2);
            }
            if (ctx->unk7C != NULL) {
                advanceNpcOnCurvedPath(draw->nodes, draw->render, &ctx->frame.basis, ctx->unk7C);
            }
        }
        return 1;
    case 5:
        {
            struct NpcHitMsg *hit = arg2;

            if (getNpcCurrentHealth(ctx->unk38) > 0) {
                extrapolateNpcPositionForCurrentMode(arg2);
                switch (ctx->unkCF) {
                case 0:
                    play3DSoundEvent(NULL, (void *)ctx, (void *)ctx->frame.m[3], 20.0f, 0.5f, 0, 0x2A, 0x78, 0x50);
                    break;
                case 1:
                    play3DSoundEvent(NULL, (void *)ctx, (void *)ctx->frame.m[3], 20.0f, 0.5f, 0, 0x2A, 0x78, 0x50);
                    break;
                case 2:
                    play3DSoundEvent(NULL, (void *)ctx, (void *)ctx->frame.m[3], 20.0f, 0.5f, 0, 0x2A, 0x78, 0x50);
                    break;
                }
                if (getObjectDetailLevel(ctx->unk38) == 1 && D_main_bss_80130B39 == 0) {
                    func_mission_overlay_800EFD6C(500);
                }
                if (dealDamageToNpc(ctx->unk38, hit->unk06) <= 0) {
                    ctx->unkD1 = 2;
                    unregisterAndFreeNpcSlot(ctx->unk74, self);
                    unregisterAndFreeNpcSlot(ctx->unk76, self);
                    unregisterAndFreeNpcSlot(ctx->unk78, self);
                    if (ctx->unk7A != 0xFFFF) {
                        unregisterAndFreeNpcSlot(ctx->unk7A, self);
                    }
                    popNpcSlotFromTail(D_main_bss_80139560[10], self);
                    {
                        struct NpcTmpl *t = ctx->unk34;

                        datItemSetObjectiveBooleanCount(t->objective.v[2], t->objective.v[3], t->objective.v[0],
                                                        t->objective.v[1], t->objective.v[4], ctx->unk34->objective.v[5]);
                    }
                    tallyMidDetailObject(self);
                    clearPendingChildNpc(ctx->unk38);
                    setObjectFlagBit4((void *)self);
                    {
                        struct NpcObjState *s = ((struct NpcObj *)ctx->unk38)->unk1A8;

                        if (s->unk46 == 1) {
                            s->unk46 = 0;
                            factor5RemoveListNode((void *)s);
                        }
                    }
                    if (ctx->unkCE == 1) {
                        ctx->unkCE = 0;
                        factor5RemoveListNode((void *)ctx->audio);
                    }
                } else if (gCurrentLevel != 0x14 && hit->unk02 != 0xFFFF && getObjectDetailLevel(ctx->unk38) == 0 &&
                           hit->unk02 == getPlayerField2(0) && D_mission_overlay_8010C0A0 < D_main_bss_80130BA4) {
                    D_mission_overlay_8010C0A0 = D_main_bss_80130BA4 + 20.0f;
                    playSpeechClip(0x217, 0x73, 0, 0);
                }
            }
            if (hit->unk00 != 0xFFFF) {
                destroyNpcSlotByIndex(hit->unk00);
            }
        }
        return 1;
    case 9:
        {
            struct NpcSetMsg *set = arg2;
            /* Read before the case dispatch: the target loads it at the switch head for case 8 only. */
            void *obj = ctx->unk38;

            switch (set->unk18) {
            case 1:
                setType1ActorParams(ctx->unk38, set->unk00.asFloat, set->unk08.unk09, set->unk08.unk0A,
                                    set->unk08.unk08, set->unk04.asInt);
                return 1;
            case 2: /* no-op cases: they give the target's case tree */
            case 3:
                break;
            case 8:
                if (getNpcCurrentHealth(obj) > 0) {
                    unregisterAndFreeNpcSlot(ctx->unk76, self);
                    ctx->unk76 = popNpcSlotFromTail(D_main_bss_80139560[set->unk00.asInt == 1 ? 0x17 : 0x16], self);
                    unregisterAndFreeNpcSlot(ctx->unk78, self);
                    ctx->unk78 = popNpcSlotFromTail(D_main_bss_80139560[set->unk00.asInt == 1 ? 7 : 9], self);
                    if (ctx->unk7A != 0xFFFF) {
                        unregisterAndFreeNpcSlot(ctx->unk7A, self);
                        if (ctx->unk34->unkAC != 0) {
                            ctx->unk7A =
                                popNpcSlotFromTail(D_main_bss_80139560[set->unk00.asInt == 1 ? 0xD : 0xC], self);
                        }
                    }
                    setObjectDetailLevel(ctx->unk38, set->unk00.asInt);
                }
                return 1;
            }
        }
        break;
    case 7:
        dispatchSlotAction5IfActive((s32)self, arg2);
        break;
    }
    return 1;
}

void resetCraftSubsystemGlobal(void) {
    D_mission_overlay_8010C0A0 = 0.0f;
}

void func_mission_overlay_800DFB84(void) {
}

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0DDED0", fake_func_800DFB8C);
