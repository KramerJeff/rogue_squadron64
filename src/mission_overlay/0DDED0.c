#include "common.h"
#include "PR/ultratypes.h"

#include "mission_overlay/0DDED0.h"
#include "mission_overlay/0F09E0.h"

struct NpcTmpl {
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

struct NpcNodeXform {
    u8 pad00[0x4C];
    u32 flags;
    f32 pivot[3];
    f32 scale[3];
    f32 rot[4];
    f32 pos[3];
};

struct NpcActor {
    u8 pad0[0x24];
    f32 unk24[3];
    void *unk30;
    struct NpcTmpl *unk34;
    void *unk38;
    u8 *unk3C[2];
    u8 *unk44[2];
    struct NpcNodeXform *unk4C[2];
    struct NpcNodeXform *unk54[2];
    u8 pad5C[4];
    f32 unk60;
    f32 unk64[2];
    f32 unk6C[2];
    u8 pad74[0xCF - 0x74];
    u8 unkCF;
    u8 padD0;
    u8 unkD1;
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

void lookupHmtTextureByName(void *, char *, s32, u8 *, void *, s32);
void resolveNpcAttachmentPos(void *, u8 *, f32, f32);
u8 tickProgressChannel(void *, u8 *, s32, f32 *);
u16 triggerCueWithSlotEffect(void *, s32, u8 *, f32 *, s32, f32, f32);
struct Unk3DAudioNode;
struct Unk3DVecCopy;
s32 play3DSoundEvent(struct Unk3DAudioNode *, struct Unk3DVecCopy *, struct Unk3DVecCopy *, f32, f32, s32, u16, u8, u8);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0DDED0", D_mission_overlay_800A7DE0);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0DDED0", D_mission_overlay_800A7DEC);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0DDED0", D_mission_overlay_800A7DF8);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0DDED0", D_mission_overlay_800A7E00);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0DDED0", D_mission_overlay_800A7E0C);

extern f32 D_mission_overlay_8010AA00;
s32 setNpcHealth(void *, s32 *, struct NpcTmpl *);
void setObjectDetailLevel(void *, s32);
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
        play3DSoundEvent(0, (struct Unk3DVecCopy *)actor, (struct Unk3DVecCopy *)actor->unk24, 18.0f, 0.5f, 0, 0x48, 0x6E, 0x28);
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
        play3DSoundEvent(0, (struct Unk3DVecCopy *)actor, (struct Unk3DVecCopy *)actor->unk24, 18.0f, 0.4f, 0, 0x48, 0x6E, 0x28);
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
        play3DSoundEvent(0, (struct Unk3DVecCopy *)actor, (struct Unk3DVecCopy *)actor->unk24, 18.0f, 0.3f, 0, 0x1D, 0x78, 0x28);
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
        play3DSoundEvent(0, (struct Unk3DVecCopy *)actor, (struct Unk3DVecCopy *)actor->unk24, 19.0f, 0.5f, 0, 0x48, 0x78, 0x28);
    }
    return 0;
}

typedef struct {
    f32 m[4][3];
} NpcMat;

u8 isPendingChildNpcActive(void *);
void buildRotationMatrixSlot0(NpcMat *, f32);
void composeRotationMatrixSlot1(f32 (*)[3], f32);
void transformVec3ByMat34(NpcMat *, f32 *, f32 *);
u8 validateActorTargetLOS(void *);

void transformCraftDualAnchorsAndApplyMotion(struct NpcActor *actor, f32 dt) {
    s32 i;
    NpcMat saved;
    NpcMat mtx;

    for (i = 0; i < 2; i++) {
        if (isPendingChildNpcActive(actor->unk38) != 1) {
            continue;
        }
        saved = *(NpcMat *)actor;
        buildRotationMatrixSlot0(&mtx, actor->unk6C[i]);
        composeRotationMatrixSlot1((f32 (*)[3])&mtx, actor->unk64[i]);
        transformVec3ByMat34(&mtx, saved.m[1], ((NpcMat *)actor)->m[1]);
        transformVec3ByMat34(&mtx, saved.m[2], ((NpcMat *)actor)->m[2]);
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
        *(NpcMat *)actor = saved;
    }
}

typedef struct {
    f32 x, y, z;
} NpcVec3;

struct NpcBobDef {
    u8 pad0[0x10];
    NpcVec3 unk10[2];
    f32 unk28[2];
    f32 unk30[2];
    f32 unk38[2];
    f32 unk40[2];
    f32 unk48[2];
};

struct NpcObjState {
    u8 pad0[0x44];
    u16 unk44;
    u8 unk46;
};

struct NpcObj {
    u8 pad0[0x1A8];
    struct NpcObjState *unk1A8;
};

extern struct NpcBobDef D_mission_overlay_8010AA04[];
extern NpcVec3 D_mission_overlay_8010A964;
void clearVec4QuadStruct(f32 (*)[3]);
void addVec3At0x24(f32 (*)[3], f32, f32, f32);
void applyScaleToMat3x4(f32 (*)[3], f32, f32, f32);
void composeQuatToMat3x4(f32 (*)[3], f32 *);
void composeRotationMatrixSlot0(f32 (*)[3], f32);
void mat34CrossRowsAndCopyPos(void *, void *, f32);
void mat3x3InverseInto(NpcMat *, NpcMat *);
u8 computeActorAnchorDeltaAfterLOS(void *);
f32 *getObjectMeshTransformOrLocal(void *, u8 *);
void vec3NormalizeInto(f32 *, f32 *);
f32 normalize_vector(f32 *);
void buildRotationMatrixSlot1(NpcMat *, f32);
void play3DSoundEventVariant(void *, void *, f32 *, f32, f32, s32, s32, s32, s32, s32);
void factor5RemoveListNode(void *);
f32 vec3Dot(f32 *, f32 *);
f32 vec3Length(f32 *);
void vec3Cross(f32 *, f32 *, f32 *);
f32 constMinusSinfApprox(f32);
void quatFromAxisAngle(f32 *, f32 *, f32);
void rotateVec3ByQuat(f32 *, f32 *, f32 *);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0DDED0", tickEnemyCraftWithDestruction);

#if 0
// NON_MATCHING: score 65 - loop.c hoists the 0.0f (f24) and &u.b.axis2 (sp+0x108) out of the loop where target rematerializes per branch; union stands in for the shared D8 scratch area
void tickEnemyCraftWithDestruction(struct NpcActor *actor, f32 dt) {
    NpcMat m;
    NpcMat inv;
    NpcVec3 dir;
    NpcVec3 local;
    u8 meshBuf[0x30];
    union {
        struct {
            NpcVec3 axis;
            u8 pad_axis[4];
            f32 quat[4];
            NpcVec3 cross;
            u8 pad_cross[4];
            NpcVec3 refFlat;
            u8 pad_refFlat[4];
            NpcVec3 curFlat;
            u8 pad_curFlat[4];
        } a;
        struct {
            NpcMat m2;
            NpcVec3 axis2;
            u8 pad_axis2[4];
            NpcVec3 fwd;
            u8 pad_fwd[4];
            NpcVec3 flat;
            u8 pad_flat[4];
            f32 quat2[4];
            NpcVec3 cross2;
            u8 pad_cross2[4];
            NpcVec3 refFlat2;
            u8 pad_refFlat2[4];
            NpcVec3 curFlat2;
            u8 pad_curFlat2[4];
        } b;
    } u;
    struct NpcObjState *st;
    f32 *mesh;
    s32 i;
    u8 big;
    f32 angle;
    f32 result;
    f32 limit;
    f32 toDeg = 57.29578f;
    f32 vol = 0.1f;

    for (i = 0; i < 2; i++) {
        if (isPendingChildNpcActive(actor->unk38) == 1 && computeActorAnchorDeltaAfterLOS(actor->unk38) == 1) {

            mesh = getObjectMeshTransformOrLocal(actor->unk38, meshBuf);
            mat34CrossRowsAndCopyPos(&m, actor, 1.0f);
            mat3x3InverseInto(&inv, &m);
            transformVec3ByMat34(&inv, mesh, &local.x);
            local.x += D_mission_overlay_8010AA04[actor->unkCF].unk10[i].x * actor->unk60;
            local.y += D_mission_overlay_8010AA04[actor->unkCF].unk10[i].y * actor->unk60;
            local.z += D_mission_overlay_8010AA04[actor->unkCF].unk10[i].z * actor->unk60;
            vec3NormalizeInto(&dir.x, &local.x);
            buildRotationMatrixSlot0(&m, actor->unk6C[i]);
            composeRotationMatrixSlot1(&m, actor->unk64[i]);
            transformVec3ByMat34(&m, &D_mission_overlay_8010A964.x, &local.x);
            angle = constMinusSinfApprox(vec3Dot(&local.x, &dir.x)) * toDeg;
            if (!(angle > 0.001f)) {
                goto off;
            }
            big = 0;
            if (angle > 10.0f) {
                big = 1;
            }
            limit = actor->unkD4 * (dt * 30.0f);
            if (limit < angle) {
                angle = limit;
            }
            vec3Cross(&u.a.axis.x, &local.x, &dir.x);
            normalize_vector(&u.a.axis.x);
            quatFromAxisAngle(u.a.quat, &u.a.axis.x, angle);
            rotateVec3ByQuat(u.a.quat, &local.x, &dir.x);
            u.a.axis.y = 0.0f;
            u.a.axis.x = dir.x;
            u.a.axis.z = dir.z;
            angle = constMinusSinfApprox(vec3Dot(&D_mission_overlay_8010A964.x, &u.a.axis.x) /
                                         (vec3Length(&D_mission_overlay_8010A964.x) * vec3Length(&u.a.axis.x))) *
                    toDeg;
            u.a.refFlat = D_mission_overlay_8010A964;
            u.a.refFlat.y = 0.0f;
            u.a.curFlat = u.a.axis;
            u.a.curFlat.y = 0.0f;
            vec3Cross(&u.a.cross.x, &u.a.refFlat.x, &u.a.curFlat.x);
            if (!(0.0f <= u.a.cross.y)) {
                angle = -angle;
            }
            buildRotationMatrixSlot1(&m, -angle);
            transformVec3ByMat34(&m, &dir.x, &u.a.axis.x);
            u.a.axis.x = 0.0f;
            actor->unk64[i] = angle;
            result = constMinusSinfApprox(vec3Dot(&D_mission_overlay_8010A964.x, &u.a.axis.x) /
                                          (vec3Length(&D_mission_overlay_8010A964.x) * vec3Length(&u.a.axis.x))) *
                     toDeg;
            if (!(u.a.axis.y <= 0.0f)) {
                result = -result;
            }
            actor->unk6C[i] = result;
            if (D_mission_overlay_8010AA04[actor->unkCF].unk28[i] < actor->unk64[i]) {
                actor->unk64[i] = D_mission_overlay_8010AA04[actor->unkCF].unk28[i];
                big = 0;
            } else if (actor->unk64[i] < D_mission_overlay_8010AA04[actor->unkCF].unk30[i]) {
                actor->unk64[i] = D_mission_overlay_8010AA04[actor->unkCF].unk30[i];
                big = 0;
            }
            if (D_mission_overlay_8010AA04[actor->unkCF].unk38[i] < actor->unk6C[i]) {
                actor->unk6C[i] = D_mission_overlay_8010AA04[actor->unkCF].unk38[i];
                big = 0;
            } else if (actor->unk6C[i] < D_mission_overlay_8010AA04[actor->unkCF].unk40[i]) {
                actor->unk6C[i] = D_mission_overlay_8010AA04[actor->unkCF].unk40[i];
                big = 0;
            }
            if (big) {
                st = ((struct NpcObj *)actor->unk38)->unk1A8;
                if (st->unk46 == 0) {
                    st->unk46 = 1;
                    st->unk44 = 0x2000;
                    switch (actor->unkCF) {
                    case 0:
                        play3DSoundEventVariant(st, actor, actor->unk24, 8.0f, vol, 7, 0x4B, 1, 0x7F, 0x28);
                        break;
                    case 1:
                        play3DSoundEventVariant(st, actor, actor->unk24, 8.0f, vol, 7, 0x4B, 1, 0x7F, 0x28);
                        break;
                    case 2:
                        play3DSoundEventVariant(st, actor, actor->unk24, 8.0f, vol, 7, 0x4B, 1, 0x7F, 0x28);
                        break;
                    }
                }
            }
        } else {

            buildRotationMatrixSlot0(&u.b.m2, actor->unk6C[i]);
            composeRotationMatrixSlot1(&u.b.m2, actor->unk64[i]);
            transformVec3ByMat34(&u.b.m2, &D_mission_overlay_8010A964.x, &u.b.fwd.x);
            angle = constMinusSinfApprox(vec3Dot(&D_mission_overlay_8010A964.x, &u.b.fwd.x)) * toDeg;
            if (!(angle > 0.001f)) {
                goto off;
            }
            if (angle > 10.0f) {
                st = ((struct NpcObj *)actor->unk38)->unk1A8;
                if (st->unk46 == 0) {
                    st->unk46 = 1;
                    st->unk44 = 0x2000;
                    switch (actor->unkCF) {
                    case 0:
                        play3DSoundEventVariant(st, actor, actor->unk24, 8.0f, vol, 7, 0x4B, 1, 0x7F, 0x28);
                        break;
                    case 1:
                        play3DSoundEventVariant(st, actor, actor->unk24, 8.0f, vol, 7, 0x4B, 1, 0x7F, 0x28);
                        break;
                    case 2:
                        play3DSoundEventVariant(st, actor, actor->unk24, 8.0f, vol, 7, 0x4B, 1, 0x7F, 0x28);
                        break;
                    }
                }
            }
            limit = actor->unkD4 * (dt * 30.0f);
            if (limit < angle) {
                angle = limit;
            }
            vec3Cross(&u.b.flat.x, &u.b.fwd.x, &D_mission_overlay_8010A964.x);
            normalize_vector(&u.b.flat.x);
            quatFromAxisAngle(u.b.quat2, &u.b.flat.x, angle);
            rotateVec3ByQuat(u.b.quat2, &u.b.fwd.x, &u.b.axis2.x);
            u.b.flat.y = 0.0f;
            u.b.flat.x = u.b.axis2.x;
            u.b.flat.z = u.b.axis2.z;
            angle = constMinusSinfApprox(vec3Dot(&D_mission_overlay_8010A964.x, &u.b.flat.x) /
                                         (vec3Length(&D_mission_overlay_8010A964.x) * vec3Length(&u.b.flat.x))) *
                    toDeg;
            u.b.refFlat2 = D_mission_overlay_8010A964;
            u.b.refFlat2.y = 0.0f;
            u.b.curFlat2 = u.b.flat;
            u.b.curFlat2.y = 0.0f;
            vec3Cross(&u.b.cross2.x, &u.b.refFlat2.x, &u.b.curFlat2.x);
            if (!(0.0f <= u.b.cross2.y)) {
                angle = -angle;
            }
            buildRotationMatrixSlot1(&u.b.m2, -angle);
            transformVec3ByMat34(&u.b.m2, &u.b.axis2.x, &u.b.flat.x);
            u.b.flat.x = 0.0f;
            actor->unk64[i] = angle;
            result = constMinusSinfApprox(vec3Dot(&D_mission_overlay_8010A964.x, &u.b.flat.x) /
                                          (vec3Length(&D_mission_overlay_8010A964.x) * vec3Length(&u.b.flat.x))) *
                     toDeg;
            if (!(u.b.flat.y <= 0.0f)) {
                result = -result;
            }
            actor->unk6C[i] = result;
        }
        continue;
    off:
        st = ((struct NpcObj *)actor->unk38)->unk1A8;
        if (st->unk46 == 1) {
            st->unk46 = 0;
            factor5RemoveListNode(st);
        }
    }
}
#endif

void func_mission_overlay_800DE4EC(struct NpcActor *actor) {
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
    mat34CrossRowsAndCopyPos((u8 *)actor->unk30 + 0x28, actor, actor->unk60);
}

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0DDED0", npcGroundTransportUpdate);

extern s32 D_mission_overlay_8010C0A0;

void resetCraftSubsystemGlobal(void) {
    D_mission_overlay_8010C0A0 = 0;
}

void func_mission_overlay_800DFB84(void) {
}

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0DDED0", fake_func_800DFB8C);
