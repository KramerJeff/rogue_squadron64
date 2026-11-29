#include "common.h"
#include "main/98960.h"

#include "PR/ultratypes.h"

struct CraftTmpl {
    u8 pad0[0x6C];
    s32 unk6C;
    u8 pad70[0x90 - 0x70];
    f32 unk90;
    u8 pad94[0xA8 - 0x94];
    s32 unkA8;
    u8 padAC[0xCC - 0xAC];
    f32 unkCC;
    f32 unkD0;
    f32 unkD4;
    f32 unkD8;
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
    u8 pad0[0x24];
    f32 unk24[3];
    void *unk30;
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
    u8 pad84[0x99 - 0x84];
    u8 unk99;
    u8 unk9A;
    u8 unk9B;
    f32 unk9C;
    f32 unkA0;
    f32 unkA4[2];
    f32 unkAC[2];
};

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

void lookupHmtTextureByName(void *, char *, s32, u8 *, s32, s32);
void resolveNpcAttachmentPos(void *, u8 *, f32, f32);
u8 tickProgressChannel(void *, u8 *, s32, f32 *);
u16 triggerCueWithSlotEffect(void *, s32, u8 *, f32 *, s32, f32, f32);
s32 setNpcHealth(void *, s32 *, struct CraftTmpl *);
void setObjectDetailLevel(void *, s32);
struct UnkActorMotion;
void initActorMotionParams(struct UnkActorMotion *, f32, f32, f32, f32);
void initObjectAnimSubstruct(u8 *, f32, f32, f32, f32, void *, s32, f32, f32, f32);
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
            play3DSoundEvent(0, (struct Unk3DVecCopy *)actor, (struct Unk3DVecCopy *)actor->unk24, 14.0f, 0.1f, 0, 0x1D, 0x78, 0x28);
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
        play3DSoundEvent(0, (struct Unk3DVecCopy *)actor, (struct Unk3DVecCopy *)actor->unk24, 14.0f, 0.1f, 0, 0x1D, 0x78, 0x28);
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
            play3DSoundEvent(0, (struct Unk3DVecCopy *)actor, (struct Unk3DVecCopy *)actor->unk24, 14.0f, 0.1f, 0, 0x1D, 0x6E, 0x28);
        }
    }
    return 0;
}

typedef struct {
    f32 m[4][3];
} CraftMat;

struct CraftAnchorDef {
    u8 pad0[0x18];
    f32 unk18[2][3];
    f32 unk30[2];
    f32 unk38[2];
    f32 unk40[2];
    f32 unk48[2];
    f32 unk50[2];
    f32 unk58[2];
};

extern struct CraftAnchorDef D_mission_overlay_8010AFF0[];

u8 isPendingChildNpcActive(void *);
void buildRotationMatrixSlot0(CraftMat *, f32);
void composeRotationMatrixSlot1(f32 (*)[3], f32);
void transformVec3ByMat34(CraftMat *, f32 *, f32 *);
u8 validateActorTargetLOS(void *);
void applyToObjectSubstructByFlag(u8 *, f32, f32, s32);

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
void mat3x3InverseInto(CraftMat *, CraftMat *);
u8 computeActorAnchorDeltaAfterLOS(void *);
f32 *getObjectMeshTransformOrLocal(void *, u8 *);
void computeAnchorRelativePositionByDistanceRatio(void *, f32 *, f32, f32 *);
void vec3NormalizeInto(f32 *, f32 *);
f32 normalize_vector(f32 *);
void buildRotationMatrixSlot1(CraftMat *, f32);
f32 vec3Dot(f32 *, f32 *);
f32 vec3Length(f32 *);
void vec3Cross(f32 *, f32 *, f32 *);
f32 constMinusSinfApprox(f32);
void quatFromAxisAngle(f32 *, f32 *, f32);
void rotateVec3ByQuat(f32 *, f32 *, f32 *);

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

            computeAnchorRelativePositionByDistanceRatio(actor, getObjectMeshTransformOrLocal(actor->unk38, meshBuf),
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

s32 getNpcCurrentHealth(void *);
void clearVec4QuadStruct(CraftMat *);
void addVec3At0x24(CraftMat *, f32, f32, f32);
void applyScaleToMat3x4(f32 (*)[3], f32, f32, f32);
void composeQuatToMat3x4(CraftMat *, void *);
void composeRotationMatrixSlot0(f32 (*)[3], f32);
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

void tickStructureWithDestructionAndChildren(struct CraftActor *actor) {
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
u16 rand(void);
void transformMeshPartIntoWorld(void *, CraftVec3 *);
void spawnNpcType0xAFromTemplate(CraftVec3 *, f32);
void spawnByteAnimDebrisDefault(struct CraftActor *);
void spawnOrientedNpc(s32, CraftVec3 *, CraftVec3 *, CraftColor *, f32, f32, f32, f32);
void composeRandomRotationMatrix(CraftVec3 *, CraftVec3 *, f32, s32, s32, s32);
void scaleVec3ByRandomRange(CraftVec3 *, f32, f32);
void spawnDebris1Npc(CraftVec3 *, CraftVec3 *, f32, f32, f32);
void spawnWaterSprayDebrisAndBurst(struct CraftActor *, f32, f32, f32, f32, f32);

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
            play3DSoundEvent(0, (struct Unk3DVecCopy *)actor, (struct Unk3DVecCopy *)actor->unk24, 24.0f, 0.5f, 0, 0x21, 0x7D, 0x50);
            break;
        case 1:
            play3DSoundEvent(0, (struct Unk3DVecCopy *)actor, (struct Unk3DVecCopy *)actor->unk24, 24.0f, 0.7f, 0, 0x21, 0x7D, 0x50);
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
            play3DSoundEvent(0, (struct Unk3DVecCopy *)actor, (struct Unk3DVecCopy *)actor->unk24, 24.0f, 0.5f, 0, 0x21, 0x7D, 0x50);
            break;
        case 1:
            play3DSoundEvent(0, (struct Unk3DVecCopy *)actor, (struct Unk3DVecCopy *)actor->unk24, 24.0f, 0.7f, 0, 0x21, 0x7D, 0x50);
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

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0E5080", npcWaterCraftUpdate);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0E5080", fake_func_800E71C8);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0E5080", D_mission_overlay_800A84B8);
