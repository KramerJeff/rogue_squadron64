#include "common.h"
#include "main/98960.h"

#include "PR/ultratypes.h"
#include "mission_overlay/0F09E0.h"
#include "main/04030.h"
#include "main/1D000.h"
#include "main/56F50.h"
#include "main/738F0.h"
#include "main/700B0.h"
#include "main/61290.h"
#include "common_variables.h"
#include "game_settings.h"
#include "levels.h"
#include "main/02420.h"
#include "main/3F160.h"
#include "main/47220.h"
#include "main/65540.h"
#include "main/6C310.h"
#include "main/bss_80139020.h"
#include "mission_overlay/0AB2D0.h"
#include "mission_overlay/0ECD10.h"
#include "mission_overlay/0EDD50.h"
#include "mission_overlay/0F0980.h"
#include "mission_overlay/0F3E90.h"

/* Same layout as in mission_overlay/0F09E0.c. */
struct UnkObjectiveArgs {
    s32 v[6];
};

/* The level dat item a water craft is placed from (type 0x3E assault boat, 0x40 waveskimmer). */
struct CraftTmpl {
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
    s32 unkAC;                          /* 0xAC */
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

struct CraftRow {
    f32 x, y, z;
};

typedef struct {
    f32 m[4][3];
} CraftMat;

/* Rows: position, forward, up, velocity. */
union CraftFrame {
    Mat4x3 m;
    CraftMat cm;
    struct BankingBasis basis;
    struct CraftRow row[4];
};

struct CraftBone {
    u8 pad0[0x4C];
    s32 flags;
    f32 pivot[3];
    f32 scale[3];
    u8 quat[0x10];
    f32 offset[3];
};

struct CraftActor {
    union CraftFrame frame;                /* 0x00 */
    struct D_main_bss_801394E8_type *unk30; /* 0x30: mesh */
    struct CraftTmpl *unk34;
    void *unk38;
    void *unk3C[2];
    void *unk44[2];
    void *unk4C[2];
    struct CraftBone *unk54[2];
    struct CraftBone *unk5C[2];
    struct CraftBone *unk64[2];
    f32 unk6C;
    f32 unk70;
    f32 unk74[2];
    f32 unk7C[2];
    f32 unk84;                  /* 0x84: bobbing phase */
    f32 unk88;                  /* 0x88: bobbing speed */
    struct CraftNpcCtx *unk8C;  /* 0x8C: wake path */
    u16 unk90;                  /* 0x90 */
    u16 unk92;                  /* 0x92 */
    u16 unk94;                  /* 0x94 */
    u16 unk96;                  /* 0x96 */
    s8 unk98;                   /* 0x98: out-of-range counter */
    u8 unk99;                   /* 0x99: 0 assault boat, 1 waveskimmer */
    u8 unk9A;                   /* 0x9A: 0 start, 1 alive, 2 destroyed */
    u8 unk9B;
    f32 unk9C;
    f32 unkA0;
    f32 unkA4[2];
    f32 unkAC[2];
    u8 audio[0x44];             /* 0xB4 */
    u8 unkF8;                   /* 0xF8: audio active */
    u8 unkF9;                   /* 0xF9 */
    f32 unkFC;                  /* 0xFC: wake timer */
    struct DatNode dat;         /* 0x100 */
}; // size = 0x138

struct CraftOwner {
    u8 pad0[4];
    struct CraftActor *unk4;
};

struct CraftCueDef {
    f32 pos[2][3];
    f32 val[2];
};

struct CraftCueDefB {
    f32 pos[4];
    f32 val;
    f32 pad[3];
};

extern s32 D_main_bss_80137CE4;
extern char D_mission_overlay_800A82D4[];
extern struct CraftCueDef D_mission_overlay_8010AFB0[];
extern struct CraftCueDefB D_mission_overlay_8010AFBC[];

struct UnkActorMotion;
s32 playDualTextureAttachmentCueB(struct CraftOwner *arg0);
s32 playAttachmentMaterialSoundSimpleB(struct CraftOwner *arg0);
s32 playDualTextureAttachmentCueC(struct CraftOwner *arg0);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0E5080", D_mission_overlay_800A8290);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0E5080", D_mission_overlay_800A8298);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0E5080", D_mission_overlay_800A82A0);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0E5080", D_mission_overlay_800A82AC);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0E5080", D_mission_overlay_800A82B8);

void resetCraftInstanceMotionState(struct CraftOwner *arg0) {
    struct CraftActor *actor = arg0->unk4;
    struct CraftTmpl *tmpl = actor->unk34;
    s32 i;
    s32 j;

    actor->unk9A = 0;
    for (j = 0; j < 2; j++) {
        actor->unk74[j] = 0;
        actor->unk7C[j] = 0;
        actor->unkA4[j] = 1.0f;
        actor->unkAC[j] = 0;
    }
    actor->unk9B = 0;
    actor->unkA0 = actor->unk34->unk90;
    setNpcHealth(actor->unk38, &actor->unk34->unk6C, actor->unk34);
    setObjectDetailLevel(actor->unk38, actor->unk34->unkA8);
    i = D_main_bss_80137CE4;
    actor->unk9C = ((f32 *)(i + (s32 *)actor->unk34))[0xC0 / 4];
    initActorMotionParams(actor->unk38, (i + (f32 *)actor->unk34)[0xB8 / 4], (i + (f32 *)actor->unk34)[0xBC / 4],
                          (i + (f32 *)actor->unk34)[0xC4 / 4], ((f32 *)(i + (s32 *)actor->unk34))[0xC8 / 4]);
    switch (actor->unk99) {
    case 0:
        initObjectAnimSubstruct(actor->unk38, tmpl->unkCC, tmpl->unkD0, tmpl->unkD4, tmpl->unkD8,
                                playDualTextureAttachmentCueB, 0, D_mission_overlay_8010AFB0[actor->unk99].val[0],
                                15.0f, 0);
        initObjectAnimSubstruct(actor->unk38, tmpl->unkCC, tmpl->unkD0, tmpl->unkD4, tmpl->unkD8,
                                playAttachmentMaterialSoundSimpleB, 1, D_mission_overlay_8010AFB0[actor->unk99].val[1],
                                15.0f, 0);
        break;
    case 1:
        initObjectAnimSubstruct(actor->unk38, tmpl->unkCC, tmpl->unkD0, tmpl->unkD4, tmpl->unkD8,
                                playDualTextureAttachmentCueC, 0, D_mission_overlay_8010AFB0[actor->unk99].val[0],
                                15.0f, 0);
        break;
    }
}

s32 playDualTextureAttachmentCueB(struct CraftOwner *arg0) {
    struct CraftActor *actor = arg0->unk4;
    u8 buf0[0x30];
    u8 buf1[0x30];
    u8 extra[0x30];
    f32 progress0;
    f32 progress1;
    f32 weight;

    lookupHmtTextureByName(actor->unk30, "b_c", 0, buf0, (s32)extra, 0);
    lookupHmtTextureByName(actor->unk30, "b_c", 1, buf1, (s32)extra, 1);
    weight = (D_main_bss_80137CE4 + (f32 *)actor->unk34)[0xDC / 4];
    if (weight != 0.0f) {
        resolveNpcAttachmentPos(actor->unk38, buf0, D_mission_overlay_8010AFB0[actor->unk99].val[0], weight);
        resolveNpcAttachmentPos(actor->unk38, buf1, D_mission_overlay_8010AFB0[actor->unk99].val[0], weight);
    }
    if (tickProgressChannel(actor->unk38, buf0, 0, &progress0) == 1) {
        if (tickProgressChannel(actor->unk38, buf1, 0, &progress1) == 1) {
            actor->unkA4[0] = 0.0f;
            triggerCueWithSlotEffect(actor->unk38, 2, buf0, D_mission_overlay_8010AFB0[actor->unk99].pos[0], 1,
                                     D_mission_overlay_8010AFB0[actor->unk99].val[0], progress0);
            triggerCueWithSlotEffect(actor->unk38, 2, buf1, D_mission_overlay_8010AFB0[actor->unk99].pos[0], 0,
                                     D_mission_overlay_8010AFB0[actor->unk99].val[0], progress1);
            play3DSoundEvent(0, (struct Unk3DVecCopy *)actor, (struct Unk3DVecCopy *)actor->frame.m[3], 14.0f, 0.1f, 0, 0x1D, 0x78, 0x28);
        }
    }
    return 0;
}

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0E5080", D_mission_overlay_800A82D4);

s32 playAttachmentMaterialSoundSimpleB(struct CraftOwner *arg0) {
    struct CraftActor *actor = arg0->unk4;
    u8 buf[0x30];
    f32 progress;
    f32 weight;

    lookupHmtTextureByName(actor->unk30, D_mission_overlay_800A82D4, 0, buf, 0, 0);
    weight = (D_main_bss_80137CE4 + (f32 *)actor->unk34)[0xDC / 4];
    if (weight != 0.0f) {
        resolveNpcAttachmentPos(actor->unk38, buf, D_mission_overlay_8010AFB0[actor->unk99].val[1], weight);
    }
    if (tickProgressChannel(actor->unk38, buf, 1, &progress) == 1) {
        actor->unkA4[1] = 0.0f;
        triggerCueWithSlotEffect(actor->unk38, 2, buf, D_mission_overlay_8010AFBC[actor->unk99].pos, 1,
                                 ((f32 *)D_mission_overlay_8010AFBC)[actor->unk99 * 8 + 4], progress);
        play3DSoundEvent(0, (struct Unk3DVecCopy *)actor, (struct Unk3DVecCopy *)actor->frame.m[3], 14.0f, 0.1f, 0, 0x1D, 0x78, 0x28);
    }
    return 0;
}

s32 playDualTextureAttachmentCueC(struct CraftOwner *arg0) {
    struct CraftActor *actor = arg0->unk4;
    u8 buf0[0x30];
    u8 buf1[0x30];
    f32 progress0;
    f32 progress1;
    f32 weight;

    lookupHmtTextureByName(actor->unk30, D_mission_overlay_800A82D4, 0, buf0, 0, 0);
    lookupHmtTextureByName(actor->unk30, "b", 0, buf1, 0, 0);
    weight = (D_main_bss_80137CE4 + (f32 *)actor->unk34)[0xDC / 4];
    if (weight != 0.0f) {
        resolveNpcAttachmentPos(actor->unk38, buf0, D_mission_overlay_8010AFB0[actor->unk99].val[0], weight);
        resolveNpcAttachmentPos(actor->unk38, buf1, D_mission_overlay_8010AFB0[actor->unk99].val[1], weight);
    }
    if (tickProgressChannel(actor->unk38, buf0, 0, &progress0) == 1) {
        if (tickProgressChannel(actor->unk38, buf1, 0, &progress1) == 1) {
            actor->unkA4[0] = 0.0f;
            actor->unkA4[1] = 0.0f;
            triggerCueWithSlotEffect(actor->unk38, 2, buf0, D_mission_overlay_8010AFB0[actor->unk99].pos[0], 1,
                                     D_mission_overlay_8010AFB0[actor->unk99].val[0], progress0);
            triggerCueWithSlotEffect(actor->unk38, 2, buf1, D_mission_overlay_8010AFB0[actor->unk99].pos[1], 0,
                                     D_mission_overlay_8010AFB0[actor->unk99].val[1], progress1);
            play3DSoundEvent(0, (struct Unk3DVecCopy *)actor, (struct Unk3DVecCopy *)actor->frame.m[3], 14.0f, 0.1f, 0, 0x1D, 0x6E, 0x28);
        }
    }
    return 0;
}

struct CraftAnchorDef {
    char *unk0[2];  /* 0x00: material names, looked up into unk3C/unk54 */
    char *unk8[2];  /* 0x08: unk44/unk5C */
    char *unk10[2]; /* 0x10: unk4C/unk64 */
    f32 unk18[2][3];
    f32 unk30[2];
    f32 unk38[2];
    f32 unk40[2];
    f32 unk48[2];
    f32 unk50[2];
    f32 unk58[2];
};

extern struct CraftAnchorDef D_mission_overlay_8010AFF0[];

void transformVec3ByMat34(CraftMat *, f32 *, f32 *);

void transformCraftAnchorsApplySubFx2(struct CraftActor *actor, f32 dt) {
    s32 i;
    CraftMat saved;
    CraftMat mtx;
    u8 hit;

    for (i = 0; i < 2; i++) {
        if (isPendingChildNpcActive(actor->unk38) != 1) {
            continue;
        }
        saved = *(CraftMat *)actor;
        buildRotationMatrixSlot0(&mtx, actor->unk7C[i] + D_mission_overlay_8010AFF0[actor->unk99].unk30[i]);
        composeRotationMatrixSlot1((f32 (*)[3])&mtx, actor->unk74[i]);
        transformVec3ByMat34(&mtx, saved.m[1], ((CraftMat *)actor)->m[1]);
        transformVec3ByMat34(&mtx, saved.m[2], ((CraftMat *)actor)->m[2]);
        switch (actor->unk99) {
        case 0:
        case 1:
            hit = validateActorTargetLOS(actor->unk38);
            break;
        default:
            *(CraftMat *)actor = saved;
            continue;
        }
        if (hit == 1) {
            switch (i) {
            case 0:
                applyToObjectSubstructByFlag(actor->unk38, dt, 0, 0);
                break;
            case 1:
                applyToObjectSubstructByFlag(actor->unk38, dt, 0, 1);
                break;
            }
        }
        *(CraftMat *)actor = saved;
    }
}

typedef struct {
    f32 x, y, z;
} SplVec3;

extern SplVec3 D_mission_overlay_8010AF6C;
void mat34CrossRowsAndCopyPos(void *, void *, f32);
void vec3Cross(f32 *, f32 *, f32 *);

#define SPL_POS(a) (*(SplVec3 *)((u8 *)(a) + 0xC))
#define SPL_DEF (D_mission_overlay_8010AFF0[actor->unk99])

static inline f32 craftSignedYaw(SplVec3 *v) {
    SplVec3 cross;
    SplVec3 ref;
    SplVec3 cur;
    f32 angle;

    angle = constMinusSinfApprox(vec3Dot(&D_mission_overlay_8010AF6C.x, &v->x) /
                                 (vec3Length(&D_mission_overlay_8010AF6C.x) * vec3Length(&v->x))) *
            57.29578f;
    ref = D_mission_overlay_8010AF6C;
    ref.y = 0.0f;
    cur = *v;
    cur.y = 0.0f;
    vec3Cross(&cross.x, &ref.x, &cur.x);
    if (0.0f <= cross.y) {
        return angle;
    }
    return -angle;
}

static inline f32 craftSignedPitch(SplVec3 *v) {
    f32 angle;

    angle = constMinusSinfApprox(vec3Dot(&D_mission_overlay_8010AF6C.x, &v->x) /
                                 (vec3Length(&D_mission_overlay_8010AF6C.x) * vec3Length(&v->x))) *
            57.29578f;
    if (v->y <= 0.0f) {
        return angle;
    }
    return -angle;
}

void tickCraftSplineOrientationVariant(struct CraftActor *actor, f32 dt) {
    CraftMat m;
    CraftMat inv;
    SplVec3 dir;
    SplVec3 local;
    SplVec3 rel;
    u8 meshBuf[0x30];
    s32 i;
    u8 ok;
    f32 angle;
    f32 limit;
    f32 result;

    for (i = 0; i < 2; i++) {
        mat34CrossRowsAndCopyPos(&m, actor, 1.0f);
        mat3x3InverseInto(&inv, &m);
        if (actor->unk99 != 0) {
            ok = 0;
            if (isPendingChildNpcActive(actor->unk38) == 1) {
                ok = computeActorAnchorDeltaAfterLOS(actor->unk38) == 1;
            }
        } else {
            switch (i) {
            case 0:
                ok = 0;
                if (isPendingChildNpcActive(actor->unk38) == 1) {
                    ok = computeActorAnchorDeltaAfterLOS(actor->unk38) == 1;
                }
                break;
            case 1:
                ok = 0;
                dir = SPL_POS(actor);
                SPL_POS(actor).x = -SPL_POS(actor).x;
                SPL_POS(actor).y = -SPL_POS(actor).y;
                SPL_POS(actor).z = -SPL_POS(actor).z;
                if (isPendingChildNpcActive(actor->unk38) == i) {
                    ok = computeActorAnchorDeltaAfterLOS(actor->unk38) == 1;
                }
                SPL_POS(actor) = dir;
                break;
            default:
                continue;
            }
        }
        if (ok == 1) {
            SplVec3 axis;
            f32 quat[4];

            computeAnchorRelativePositionByDistanceRatio((f32 *)actor, (f32 (*)[3])getObjectMeshTransformOrLocal(actor->unk38, meshBuf),
                                                         D_mission_overlay_8010AFB0[actor->unk99].val[i], &rel.x);
            transformVec3ByMat34(&inv, &rel.x, &local.x);
            local.x += SPL_DEF.unk18[i][0] * actor->unk70;
            local.y += SPL_DEF.unk18[i][1] * actor->unk70;
            local.z += SPL_DEF.unk18[i][2] * actor->unk70;
            vec3NormalizeInto(&dir.x, &local.x);
            buildRotationMatrixSlot0(&m, actor->unk7C[i] + SPL_DEF.unk30[i]);
            composeRotationMatrixSlot1((f32 (*)[3])&m, actor->unk74[i]);
            transformVec3ByMat34(&m, &D_mission_overlay_8010AF6C.x, &local.x);
            angle = constMinusSinfApprox(vec3Dot(&local.x, &dir.x)) * 57.29578f;
            if (angle > 0.001f) {
                limit = actor->unk9C * (dt * 30.0f);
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
                angle = craftSignedYaw(&axis);
                buildRotationMatrixSlot1(&m, -angle + SPL_DEF.unk30[i]);
                transformVec3ByMat34(&m, &dir.x, &axis.x);
                axis.x = 0.0f;
                actor->unk74[i] = angle + SPL_DEF.unk30[i];
                result = craftSignedPitch(&axis);
                actor->unk7C[i] = result + SPL_DEF.unk30[i];
                if (SPL_DEF.unk30[i] == 0.0f) {
                    if (actor->unk74[i] > SPL_DEF.unk38[i]) {
                        actor->unk74[i] = SPL_DEF.unk38[i];
                    } else if (actor->unk74[i] < SPL_DEF.unk40[i]) {
                        actor->unk74[i] = SPL_DEF.unk40[i];
                    }
                    if (SPL_DEF.unk48[i] < actor->unk7C[i]) {
                        actor->unk7C[i] = SPL_DEF.unk48[i];
                    } else if (actor->unk7C[i] < SPL_DEF.unk50[i]) {
                        actor->unk7C[i] = SPL_DEF.unk50[i];
                    }
                } else {
                    if (actor->unk74[i] > 180.0f) {
                        if (SPL_DEF.unk38[i] < 360.0f - actor->unk74[i]) {
                            actor->unk74[i] = 360.0f - SPL_DEF.unk38[i];
                        }
                    } else if (SPL_DEF.unk38[i] < actor->unk74[i]) {
                        actor->unk74[i] = SPL_DEF.unk38[i];
                    }
                    if (actor->unk7C[i] > 180.0f) {
                        if (SPL_DEF.unk48[i] < 360.0f - actor->unk7C[i]) {
                            actor->unk7C[i] = 360.0f - SPL_DEF.unk48[i];
                        }
                    } else if (-actor->unk7C[i] < SPL_DEF.unk50[i]) {
                        actor->unk7C[i] = -SPL_DEF.unk50[i];
                    }
                }
            }
        } else {
            CraftMat m2;
            SplVec3 rotated;
            SplVec3 tvec;
            SplVec3 flat;
            f32 quat2[4];

            buildRotationMatrixSlot0(&m2, actor->unk7C[i]);
            composeRotationMatrixSlot1((f32 (*)[3])&m2, actor->unk74[i]);
            transformVec3ByMat34(&m2, &D_mission_overlay_8010AF6C.x, &tvec.x);
            angle = constMinusSinfApprox(vec3Dot(&D_mission_overlay_8010AF6C.x, &tvec.x)) * 57.29578f;
            if (angle > 0.001f) {
                limit = actor->unk9C * (dt * 30.0f);
                if (limit < angle) {
                    angle = limit;
                }
                vec3Cross(&flat.x, &tvec.x, &D_mission_overlay_8010AF6C.x);
                normalize_vector(&flat.x);
                quatFromAxisAngle(quat2, &flat.x, angle);
                rotateVec3ByQuat(quat2, &tvec.x, &rotated.x);
                flat.y = 0.0f;
                flat.x = rotated.x;
                flat.z = rotated.z;
                angle = craftSignedYaw(&flat);
                buildRotationMatrixSlot1(&m2, -angle);
                transformVec3ByMat34(&m2, &rotated.x, &flat.x);
                flat.x = 0.0f;
                actor->unk74[i] = angle;
                actor->unk7C[i] = craftSignedPitch(&flat);
            }
        }
    }
}

#undef SPL_POS
#undef SPL_DEF

void mat34CrossRowsAndCopyPos(void *, void *, f32);

static inline void craftBoneBegin(CraftMat *m, struct CraftBone *bone) {
    clearVec4QuadStruct(m);
    if (bone->flags & 1) {
        addVec3At0x24(m, -bone->pivot[0], -bone->pivot[1], -bone->pivot[2]);
    }
    if (bone->flags & 2) {
        applyScaleToMat3x4((f32 (*)[3])m, bone->scale[0], bone->scale[1], bone->scale[2]);
    }
    if (bone->flags & 4) {
        composeQuatToMat3x4(m, bone->quat);
    }
}

static inline void craftBoneEnd(CraftMat *m, struct CraftBone *bone) {
    if ((bone->flags & 9) == 9) {
        addVec3At0x24(m, bone->offset[0] + bone->pivot[0], bone->offset[1] + bone->pivot[1],
                      bone->offset[2] + bone->pivot[2]);
    } else if ((bone->flags & 9) == 8) {
        addVec3At0x24(m, bone->offset[0], bone->offset[1], bone->offset[2]);
    } else if (bone->flags & 1) {
        addVec3At0x24(m, bone->pivot[0], bone->pivot[1], bone->pivot[2]);
    }
}

/* dt is unused, but npcWaterCraftUpdate passes it (mfc1 a1). */
void tickStructureWithDestructionAndChildren(struct CraftActor *actor, f32 dt) {
    CraftMat *m;
    struct CraftBone *bone;
    s32 i;

    mat34CrossRowsAndCopyPos((u8 *)actor->unk30 + 0x28, actor, actor->unk70);
    if (getNpcCurrentHealth(actor->unk38) > 0) {
        for (i = 0; i < 2; i++) {
            if (actor->unk3C[i] != NULL) {
                m = (CraftMat *)((u8 *)actor->unk3C[i] + 0x1C);
                bone = actor->unk54[i];
                craftBoneBegin(m, bone);
                composeRotationMatrixSlot1((f32 (*)[3])m, actor->unk74[i]);
                craftBoneEnd(m, bone);
            }
            if (actor->unk44[i] != NULL) {
                m = (CraftMat *)((u8 *)actor->unk44[i] + 0x1C);
                bone = actor->unk5C[i];
                craftBoneBegin(m, bone);
                if (actor->unk4C[i] == NULL) {
                    addVec3At0x24(m, 0.0f, 0.0f, -actor->unkAC[i] * D_mission_overlay_8010AFF0[actor->unk99].unk58[i]);
                }
                composeRotationMatrixSlot0((f32 (*)[3])m, actor->unk7C[i]);
                craftBoneEnd(m, bone);
            }
            if (actor->unk4C[i] != NULL) {
                m = (CraftMat *)((u8 *)actor->unk4C[i] + 0x1C);
                bone = actor->unk64[i];
                craftBoneBegin(m, bone);
                addVec3At0x24(m, 0.0f, 0.0f, -actor->unkAC[i] * D_mission_overlay_8010AFF0[actor->unk99].unk58[i]);
                craftBoneEnd(m, bone);
            }
        }
    }
}

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0E5080", D_mission_overlay_800A8304);

typedef struct {
    f32 x, y, z;
} CraftVec3;

typedef struct {
    u8 c[4];
} CraftColor;

extern CraftColor D_mission_overlay_800A8304;
void transformMeshPartIntoWorld(void *, CraftVec3 *);
void spawnByteAnimDebrisDefault(struct CraftActor *);

static inline f32 fabsfAsm(f32 x) { f32 r; __asm__ volatile("abs.s %0,%1" : "=f"(r) : "f"(x)); return r; }

void npcWaterCraftHandleDestruction(struct CraftActor *actor) {
    CraftVec3 at;
    CraftVec3 dir;
    CraftVec3 pos;
    CraftColor color = D_mission_overlay_800A8304;
    f32 s;
    f32 a;
    f32 b;
    f32 c;
    f32 t;
    s32 n;
    s32 i;

    switch (actor->unk99) {
    case 0:
        transformMeshPartIntoWorld(actor->unk30, &pos);
        s = actor->unk70 * 13.333f;
        spawnNpcType0xAFromTemplate(&pos, actor->unk6C * 2.5f);
        spawnByteAnimDebrisDefault(actor);
        switch (actor->unk99) {
        case 0:
            play3DSoundEvent(0, (struct Unk3DVecCopy *)actor, (struct Unk3DVecCopy *)actor->frame.m[3], 24.0f, 0.5f, 0, 0x21, 0x7D, 0x50);
            break;
        case 1:
            play3DSoundEvent(0, (struct Unk3DVecCopy *)actor, (struct Unk3DVecCopy *)actor->frame.m[3], 24.0f, 0.7f, 0, 0x21, 0x7D, 0x50);
            break;
        }
        n = (s16)((s16)rand() % 3) + 4;
        for (i = 0; i < n; i++) {
            composeRandomRotationMatrix(&at, &dir, actor->unk6C * 0.5f, 0x3C, 0, 0);
            at.x += pos.x;
            at.y += pos.y;
            at.z += pos.z;
            scaleVec3ByRandomRange(&dir, 2.0f, 3.0f);
            t = ((rand() & 0x7F) - 64.0f) / 12.8f;
            a = fabsfAsm(t);
            a += 12.0f;
            t = ((rand() & 0x7F) - 64.0f) * 0.015625f;
            b = fabsfAsm(t);
            b += 1.0f;
            t = ((rand() & 0x7F) - 64.0f) / 320.0f;
            c = fabsfAsm(t);
            c += 0.2f;
            spawnDebris1Npc(&at, &dir, a, b, c);
        }
        spawnWaterSprayDebrisAndBurst(actor, s * 1.5f, s * 2.5f, s * 3.0f, s * 6.0f, 1.0f);
        break;
    case 1:
        transformMeshPartIntoWorld(actor->unk30, &pos);
        s = actor->unk70 * 40.0f;
        spawnNpcType0xAFromTemplate(&pos, actor->unk6C * 2.5f);
        spawnByteAnimDebrisDefault(actor);
        switch (actor->unk99) {
        case 0:
            play3DSoundEvent(0, (struct Unk3DVecCopy *)actor, (struct Unk3DVecCopy *)actor->frame.m[3], 24.0f, 0.5f, 0, 0x21, 0x7D, 0x50);
            break;
        case 1:
            play3DSoundEvent(0, (struct Unk3DVecCopy *)actor, (struct Unk3DVecCopy *)actor->frame.m[3], 24.0f, 0.7f, 0, 0x21, 0x7D, 0x50);
            break;
        }
        spawnOrientedNpc(0x8002, &pos, NULL, NULL, s * 0.75f, s * 1.2f, 1.0f, 0.6f);
        spawnOrientedNpc(0x8001, &pos, NULL, &color, s * 0.5f, s * 0.7f, 1.0f, 0.4f);
        n = (s16)((s16)rand() % 5) + 10;
        for (i = 0; i < n; i++) {
            composeRandomRotationMatrix(&at, &dir, actor->unk6C * 0.5f, 0x3C, 0, 0);
            at.x += pos.x;
            at.y += pos.y;
            at.z += pos.z;
            scaleVec3ByRandomRange(&dir, 2.0f, 3.0f);
            t = ((rand() & 0x7F) - 64.0f) / 12.8f;
            a = fabsfAsm(t);
            a += 12.0f;
            t = ((rand() & 0x7F) - 64.0f) * 0.03125f;
            b = fabsfAsm(t);
            b += 2.5f;
            t = ((rand() & 0x7F) - 64.0f) / 320.0f;
            c = fabsfAsm(t);
            c += 0.2f;
            spawnDebris1Npc(&at, &dir, a, b, c);
        }
        spawnWaterSprayDebrisAndBurst(actor, s * 4.0f, s * 6.0f, s * 5.0f, s * 10.0f, 2.0f);
        break;
    }
}

/* Wake path parameters per craft kind (D_mission_overlay_8010AF78, stride 0x1C). */
struct CraftPathDef {
    f32 unk00; /* 0x00: path unk14; 0 = no path */
    f32 unk04; /* 0x04: path unk10 */
    f32 unk08; /* 0x08 */
    f32 unk0C; /* 0x0C */
    f32 unk10; /* 0x10: path unk4, scaled */
    f32 unk14; /* 0x14: path unk18 */
    u16 unk18;
    u16 unk1A; /* 0x1A */
};

/* Message 4 (draw). */
struct CraftDrawMsg {
    struct UnkRenderCtx *render;  /* 0x00 */
    s32 unk04;
    struct CraftNode **nodes;     /* 0x08 */
};

/* Message 5 (hit). */
struct CraftHitMsg {
    u16 unk00;                    /* 0x00 */
    u16 unk02;
    u16 unk04;
    u16 unk06;                    /* 0x06: damage */
};

/* Message 9: the layout after the first word depends on the sub-kind at 0x18. */
struct CraftSetMsg {
    union {
        s32 asInt;
        f32 asFloat;
    } unk00;                      /* 0x00 */
    union {
        s32 asInt;
        f32 asFloat;
    } unk04;                      /* 0x04 */
    union {
        struct {
            u8 unk08;
            u8 unk09;
            u8 unk0A;
        } b;
        f32 asFloat;
    } unk08;                      /* 0x08 */
    f32 unk0C;                    /* 0x0C */
    u8 unk10;                     /* 0x10 */
    u8 pad11[7];
    u8 unk18;                     /* 0x18 */
};

extern f32 D_mission_overlay_8010AF60[3];
extern struct CraftPathDef D_mission_overlay_8010AF78[];
struct D_main_bss_801394E8_type *walkMeshdef0List(char *);
void composeEulerRotationXYZ(Mat4x3, f32, f32, f32);
u8 *lookupHmtMaterialByName(void *, char *, s32 *);
f32 sinf(f32);
void spawnSpeedGatedTrailEffect(u16, void *, f32, f32, f32, f32, f32, s32, f32);

/* Bobs the craft up and down on the water. An inline: its locals form one stack chunk that the wake
   matrices reuse afterwards. */
static inline void waterCraftBob(struct CraftActor *ctx, f32 dt) {
    CraftMat m;
    f32 off[3];
    f32 out[3];

    ctx->unk84 += dt * ctx->unk88;
    if (ctx->unk84 > 1.0f) {
        ctx->unk84 -= 2.0f;
    }
    mat34CrossRowsAndCopyPos(&m, ctx, 1.0f);
    m.m[3][2] = 0.0f;
    m.m[3][1] = 0.0f;
    m.m[3][0] = 0.0f;
    off[2] = 0.0f;
    off[0] = 0.0f;
    off[1] = sinf(ctx->unk84 * 3.1415927f) * ctx->unk34->unkA4 * 0.25f;
    transformVec3ByMat34(&m, off, out);
    ctx->frame.m[0][0] += out[0];
    ctx->frame.m[0][1] += out[1];
    ctx->frame.m[0][2] += out[2];
}

s32 npcWaterCraftUpdate(struct D_80130BB8_type *self, u16 msg, void *arg2) {
    struct CraftActor *ctx;
    struct CraftTmpl *tmpl;
    char *meshName;
    struct D_main_bss_801394E8_type *mesh;
    char *name;
    f32 inv;
    f32 dt;
    f32 step;
    s32 i;
    s32 j;
    f32 v[3];

    ctx = self->unk04;
    switch (msg) {
    case 1:
        tmpl = arg2;
        meshName = NULL;
        ctx = rs_malloc(0x138, 0);
        self->unk04 = ctx;
        ctx->unk34 = tmpl;
        switch (tmpl->type) {
        case 0x3E:
            ctx->unk99 = 0;
            meshName = "assault_boat";
            break;
        case 0x40:
            ctx->unk99 = 1;
            meshName = "waveskimmer";
            break;
        }
        ctx->unk30 = walkMeshdef0List(meshName);
        /* Read back through a variable that is also used in message 4: CSE then keeps it as the mesh register
           (v1) and the store goes straight from v0. */
        mesh = ctx->unk30;
        if (mesh->object_entry->offs.lod_scan[2] == NULL) {
            mesh->unk04 = &D_mission_overlay_8010AF60[0];
        } else {
            mesh->unk04 = &D_mission_overlay_8010AF60[1];
        }
        ctx->frame.m[0][0] = tmpl->pos[0];
        ctx->frame.m[0][1] = tmpl->pos[1];
        ctx->frame.m[0][2] = tmpl->pos[2];
        composeEulerRotationXYZ(ctx->frame.m, tmpl->rot[0], tmpl->rot[1], tmpl->rot[2]);
        ctx->frame.m[3][0] = ctx->frame.m[3][1] = ctx->frame.m[3][2] = 0.0f;
        inv = 1.0f / ctx->unk30->object_entry->afloat;
        ctx->unk70 = inv * tmpl->scale[0];
        initVec4TripletFromArgs(ctx->unk30->meshdef0[0].mtx, inv * tmpl->scale[0], inv * tmpl->scale[1], inv * tmpl->scale[2]);
        composeRotationMatrixSlot0(ctx->unk30->meshdef0[0].mtx, tmpl->rot[0]);
        composeRotationMatrixSlot1(ctx->unk30->meshdef0[0].mtx, tmpl->rot[1]);
        composeRotationMatrixSlot2(ctx->unk30->meshdef0[0].mtx, tmpl->rot[2]);
        addVec3At0x24(ctx->unk30->meshdef0[0].mtx, ctx->frame.m[0][0], ctx->frame.m[0][1], ctx->frame.m[0][2]);
        ctx->unk6C = ctx->unk30->object_entry->afloat_list[2] * ctx->unk70;
        self->unk08 = ctx;
        self->unk0C = (u32)ctx->unk30;
        ctx->unk98 = 0;
        ctx->unk84 = ((f32)(rand() & 0x7F) - 64.0f) / 64.064064f;
        ctx->unkFC = 0.0f;
        ctx->unk88 = 1.0f;
        for (i = 0; i < 2; i++) {
            if (D_mission_overlay_8010AFF0[ctx->unk99].unk0[i] != NULL) {
                ctx->unk3C[i] = lookupHmtMaterialByName(ctx->unk30, D_mission_overlay_8010AFF0[ctx->unk99].unk0[i],
                                                        (s32 *)&ctx->unk54[i]);
            } else {
                ctx->unk3C[i] = NULL;
            }
            if (D_mission_overlay_8010AFF0[ctx->unk99].unk8[i] != NULL) {
                ctx->unk44[i] = lookupHmtMaterialByName(ctx->unk30, D_mission_overlay_8010AFF0[ctx->unk99].unk8[i],
                                                        (s32 *)&ctx->unk5C[i]);
            } else {
                ctx->unk44[i] = NULL;
            }
            if (D_mission_overlay_8010AFF0[ctx->unk99].unk10[i] != NULL) {
                ctx->unk4C[i] = lookupHmtMaterialByName(ctx->unk30, D_mission_overlay_8010AFF0[ctx->unk99].unk10[i],
                                                        (s32 *)&ctx->unk64[i]);
            } else {
                ctx->unk4C[i] = NULL;
            }
        }
        ctx->unk90 = popNpcSlotFromTail(D_main_bss_80139560[14], self);
        ctx->unk92 = popNpcSlotFromTail(D_main_bss_80139560[tmpl->unkA8 == 1 ? 0x17 : 0x16], self);
        ctx->unk94 = popNpcSlotFromTail(D_main_bss_80139560[tmpl->unkA8 == 1 ? 7 : 9], self);
        if (tmpl->unkAC != 0) {
            ctx->unk96 = popNpcSlotFromTail(D_main_bss_80139560[tmpl->unkA8 == 1 ? 0xD : 0xC], self);
        } else {
            ctx->unk96 = 0xFFFF;
        }
        createAndInitObject((struct UnkPooledObject **)&ctx->unk38, 0, self, (void *)resetCraftInstanceMotionState, NULL);
        ctx->unkF8 = 0;
        /* Integer add: a char * add puts the operands of the addu the other way round. */
        name = (char *)(tmpl->nameOffset + (s32)tmpl);
        if (*name != '-') {
            initActorAsType1(ctx->unk38, getLevelDatItemByName(name), ctx->unkA0, ctx->unk34->unk9C, ctx->unk34->unk94,
                             ctx->unk34->unk98, 0.0f);
            updateObjectFlags110(ctx->unk38, 0x14, 0);
            setType1ActorField40(ctx->unk38, ctx->unk34->unkA0);
            switch (ctx->unk99) {
            case 0:
                ctx->unkF8 = 1;
                ctx->unkF9 = 0x78;
                play3DSoundEventVariant((void *)ctx->audio, (void *)ctx, (void *)ctx->frame.m[3], 8.0f, 0.6f, 0xF, 0x4C, 1, 0x78, 0);
                break;
            case 1:
                ctx->unkF8 = 1;
                ctx->unkF9 = 0x78;
                play3DSoundEventVariant((void *)ctx->audio, (void *)ctx, (void *)ctx->frame.m[3], 8.0f, 0.6f, 0xF, 0x4C, 1, 0x78, 0);
                break;
            }
        }
        if (D_mission_overlay_8010AF78[ctx->unk99].unk00 != 0.0f) {
            ctx->unk8C = allocateAndInitCraftNpcContext(D_mission_overlay_8010AF78[ctx->unk99].unk0C * ctx->unk70,
                                                        D_mission_overlay_8010AF78[ctx->unk99].unk08 * ctx->unk70,
                                                        D_mission_overlay_8010AF78[ctx->unk99].unk1A);
            ctx->unk8C->unk14 = D_mission_overlay_8010AF78[ctx->unk99].unk00;
            ctx->unk8C->unk4 = D_mission_overlay_8010AF78[ctx->unk99].unk10 * ctx->unk70;
            ctx->unk8C->unk10 = D_mission_overlay_8010AF78[ctx->unk99].unk04;
            ctx->unk8C->unk18 = D_mission_overlay_8010AF78[ctx->unk99].unk14;
        } else {
            ctx->unk8C = NULL;
        }
        dispatchDatSubtypeByRandomIndex(&ctx->dat, (void *)ctx->unk30);
        return 1;
    case 2:
        if (ctx->unkF8 == 1) {
            ctx->unkF8 = 0;
            factor5RemoveListNode((void *)ctx->audio);
        }
        if (ctx->unk8C != NULL) {
            rs_free(ctx->unk8C);
        }
        initActorRenderDescriptorIfUninit(ctx->unk38, getNpcCurrentHealth(ctx->unk38) < 1, (void *)ctx->unk34, 0,
                                          &ctx->unk34->objective);
        clearPendingAndDestroyChildNpc(&ctx->unk38);
        walkDatTreeAndCollectSubtypes(&ctx->dat, ctx->unk30);
        releaseMeshAsset(ctx->unk30);
        return 1;
    case 3:
        dt = *(f32 *)arg2;
        step = dt * 4.0f;
        for (j = 0; j < 2; j++) {
            if (ctx->unkA4[j] < 1.0f) {
                ctx->unkA4[j] += step;
                if (ctx->unkA4[j] > 1.0f) {
                    ctx->unkA4[j] = 1.0f;
                    ctx->unkAC[j] = 0.0f;
                } else if (ctx->unkA4[j] < 0.2f) {
                    ctx->unkAC[j] = ctx->unkA4[j] * 5.0f;
                } else {
                    ctx->unkAC[j] = 1.0f - (ctx->unkA4[j] - 0.2f) * 1.25f;
                }
            }
        }
        switch (ctx->unk9A) {
        case 0:
            ctx->unk9A = 1;
        case 1:
            func_mission_overlay_800AA6D0((void *)ctx, dt, ctx->unk34->unk34);
            dispatchEffectByActorType(ctx->unk38, dt);
            waterCraftBob(ctx, dt);
            tickStructureWithDestructionAndChildren(ctx, dt);
            switch (ctx->unk99) {
            case 0:
                func_mission_overlay_800EFDE0((s32)ctx->unk38, ctx->unk34->unkB0, ctx->unk34->unkB4, dt);
                tickCraftSplineOrientationVariant(ctx, dt);
                transformCraftAnchorsApplySubFx2(ctx, dt);
                ctx->unkFC -= dt;
                if (ctx->unkFC <= 0.0f) {
                    if (gCurrentLevel == 3 && gGameSettings.unk23 == 0) {
                        ctx->unkFC = 0.2f;
                    } else {
                        ctx->unkFC = 0.1f;
                    }
                    v[0] = 0.0f;
                    v[1] = 0.0f;
                    v[2] = ctx->unk70 / 0.05f * -0.7f;
                    spawnSpeedGatedTrailEffect(self->unk16, ctx, ctx->unk70 / 0.05f * 0.5f, 8.0f, 50.0f, 1.0f, 0.6f,
                                               (s32)v, ctx->unk70 / 0.05f * 0.8f);
                }
                break;
            case 1:
                func_mission_overlay_800EFDE0((s32)ctx->unk38, ctx->unk34->unkB0, ctx->unk34->unkB4, dt);
                tickCraftSplineOrientationVariant(ctx, dt);
                transformCraftAnchorsApplySubFx2(ctx, dt);
                ctx->unkFC -= dt;
                if (ctx->unkFC <= 0.0f) {
                    union CraftFrame m;
                    union CraftFrame m1;
                    Mat4x3 extra;

                    ctx->unkFC = 0.1f;
                    lookupHmtTextureByName(ctx->unk30, "wk1", 0, m.m[0], extra, 0);
                    lookupHmtTextureByName(ctx->unk30, "wk1", 1, m1.m[0], extra, 1);
                    m.row[3] = ctx->frame.row[3];
                    m1.row[3] = ctx->frame.row[3];
                    m.m[0][1] -= 0.1f;
                    m1.m[0][1] -= 0.1f;
                    v[0] = ctx->unk70 / 0.0375f * -1.52f;
                    v[1] = -0.1f;
                    v[2] = ctx->unk70 / 0.0375f * -0.8f;
                    spawnSpeedGatedTrailEffect(self->unk16, &m, ctx->unk70 / 0.0375f * 0.35f, 12.0f, 50.0f, 1.0f, 0.6f,
                                               (s32)v, ctx->unk70 / 0.0375f * 0.8f);
                    v[0] = ctx->unk70 / 0.0375f * 1.52f;
                    v[1] = -0.1f;
                    v[2] = ctx->unk70 / 0.0375f * -0.8f;
                    spawnSpeedGatedTrailEffect(self->unk16, &m1, ctx->unk70 / 0.0375f * 0.35f, 12.0f, 50.0f, 1.0f, 0.6f,
                                               (s32)v, ctx->unk70 / 0.0375f * 0.8f);
                }
                break;
            }
            break;
        case 2:
            npcWaterCraftHandleDestruction(ctx);
            destroyNpcSlotByIndex(self->unk16);
            return 1;
        }
        if (ctx->unk34->unk88 == 0 || isNpcWithinActiveReferenceRange(ctx->frame.m[0]) != 0) {
            ctx->unk98 = 0;
        } else if (++ctx->unk98 >= 0x15) {
            destroyNpcSlotByIndex(self->unk16);
            return 1;
        }
        destroyObjectOwnedNpcSlot(ctx->unk38);
        if (ctx->dat.unk00 != 0xFF) {
            walkDatTreeAndScaleLeafByFloat(&ctx->dat, (s32)ctx->unk30, *(f32 *)arg2);
        }
        return 1;
    case 4:
        {
            struct CraftDrawMsg *draw = arg2;

            if (ctx->unkF8 != 0) {
                updateActive3DAudioSource((void *)ctx->audio, (void *)ctx, (void *)ctx->frame.m[3], ctx->unkF9);
            }
            mesh = ctx->unk30; /* see message 1 */
            if (addNpcToVisibilityBucket(*(struct UnkRenderCtx **)arg2, mesh, ctx->frame.m, ctx->unk6C) != 0 &&
                ctx->dat.unk00 != 0xFF) {
                walkDatTreeAndVisitChildren(&ctx->dat, (void *)ctx->unk30, arg2);
            }
            if (ctx->unk8C != NULL) {
                advanceNpcOnCurvedPath(draw->nodes, draw->render, &ctx->frame.basis, ctx->unk8C);
            }
        }
        return 1;
    case 5:
        {
            struct CraftHitMsg *hit = arg2;

            if (getNpcCurrentHealth(ctx->unk38) > 0) {
                extrapolateNpcPositionForCurrentMode(arg2);
                switch (ctx->unk99) {
                case 0:
                    play3DSoundEvent(NULL, (void *)ctx, (void *)ctx->frame.m[3], 20.0f, 0.5f, 0, 0x2A, 0x7D, 0x50);
                    break;
                case 1:
                    play3DSoundEvent(NULL, (void *)ctx, (void *)ctx->frame.m[3], 24.0f, 0.4f, 0, 0x2A, 0x7D, 0x50);
                    break;
                }
                if (getObjectDetailLevel(ctx->unk38) == 1 && D_main_bss_80130B39 == 0) {
                    func_mission_overlay_800EFD6C(500);
                }
                if (dealDamageToNpc(ctx->unk38, hit->unk06) <= 0) {
                    ctx->unk9A = 2;
                    unregisterAndFreeNpcSlot(ctx->unk90, self);
                    if (ctx->unk96 != 0xFFFF) {
                        unregisterAndFreeNpcSlot(ctx->unk96, self);
                    }
                    {
                        struct CraftTmpl *t = ctx->unk34;
                        datItemSetObjectiveBooleanCount(t->objective.v[2], t->objective.v[3], t->objective.v[0],
                                                        t->objective.v[1], t->objective.v[4], ctx->unk34->objective.v[5]);
                    }
                    tallyMidDetailObject(self);
                    clearPendingChildNpc(ctx->unk38);
                    setObjectFlagBit4((void *)self);
                    if (ctx->unkF8 == 1) {
                        ctx->unkF8 = 0;
                        factor5RemoveListNode((void *)ctx->audio);
                    }
                }
            }
            if (hit->unk00 != 0xFFFF) {
                destroyNpcSlotByIndex(hit->unk00);
            }
        }
        return 1;
    case 9:
        {
            struct CraftSetMsg *set = arg2;

            switch (set->unk18) {
            case 1:
                setType1ActorParams(ctx->unk38, set->unk00.asFloat, set->unk08.b.unk09, set->unk08.b.unk0A,
                                    set->unk08.b.unk08, set->unk04.asInt);
                return 1;
            case 5:
                updateType1AnimRamp(ctx->unk38, set->unk04.asFloat, set->unk08.asFloat, set->unk0C, set->unk10);
                return 1;
            case 2: /* no-op cases: five labels make gcc emit the target's jump table */
            case 3:
                break;
            case 8:
                if (getNpcCurrentHealth(ctx->unk38) > 0) {
                    unregisterAndFreeNpcSlot(ctx->unk92, self);
                    ctx->unk92 = popNpcSlotFromTail(D_main_bss_80139560[set->unk00.asInt == 1 ? 0x17 : 0x16], self);
                    unregisterAndFreeNpcSlot(ctx->unk94, self);
                    ctx->unk94 = popNpcSlotFromTail(D_main_bss_80139560[set->unk00.asInt == 1 ? 7 : 9], self);
                    if (ctx->unk96 != 0xFFFF) {
                        unregisterAndFreeNpcSlot(ctx->unk96, self);
                        if (ctx->unk34->unkAC != 0) {
                            ctx->unk96 = popNpcSlotFromTail(D_main_bss_80139560[set->unk00.asInt == 1 ? 0xD : 0xC], self);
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

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0E5080", fake_func_800E71C8);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0E5080", D_mission_overlay_800A84B8);
