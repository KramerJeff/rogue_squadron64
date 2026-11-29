#include "common.h"

#include "PR/ultratypes.h"

#include "common_types.h"
#include "main/192E0.h"
#include "main/1D000.h"
#include "main/5A750.h"

typedef struct {
    u8 pad0[0x38];
    s32 obj;           /* 0x38 */
    u8 pad3C[0xC];
    f32 f48;           /* 0x48 */
    f32 f4C;           /* 0x4C */
    u8 pad50[0xC];
    f32 f5C;           /* 0x5C */
} FsNpc;

typedef struct {
    s32 x, y, z;
} FsV3i;

typedef struct {
    f32 m[12];
} AttachMtx;

extern Vec3f D_mission_overlay_8010B0B0;
extern u8 D_mission_overlay_8010B0BC[];
extern s32 D_main_bss_80137CE4;

u8 isPendingChildNpcActive(s32);
u8 computeActorAnchorDeltaAfterLOS(s32);
void *getObjectMeshTransformOrLocal(s32, void *);
void resolveNpcAttachmentPos(s32, AttachMtx *, f32, f32);
u8 tickProgressChannel(s32, AttachMtx *, s32, f32 *);
void triggerCueWithSlotEffect(s32, s32, AttachMtx *, void *, s32, f32, f32);
void play3DSoundEvent(s32, void *, void *, f32, f32, s32, s32, s32, s32);
void setNpcHealth(s32, void *, void *);
void setObjectDetailLevel(s32, s32);
void initActorMotionParams(s32, f32, f32, f32, f32);
void initObjectAnimSubstruct(s32, f32, f32, f32, f32, void *, s32, f32, f32, f32);
s32 playAttachmentCueNoTexture(void *arg0);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0E7DD0", transformCraftAnchorsApplySubFx3);

void tickFighterSquadronWithSplinePaths(FsNpc *npc, f32 dt) {
    Mat4x3 mtx;
    Mat4x3 inv;
    f32 dir[4];
    f32 v80[4];
    f32 meshbuf[12];
    f32 ang;
    f32 lim;
    f32 b;

    if (isPendingChildNpcActive(npc->obj) == 1 && computeActorAnchorDeltaAfterLOS(npc->obj) == 1) {
        f32 axis[4];
        f32 q[4];
        f32 cr[4];
        f32 t1[4];
        f32 t2[4];
        void *mesh;

        mesh = getObjectMeshTransformOrLocal(npc->obj, meshbuf);
        mat34CrossRowsAndCopyPos(mtx, (f32 (*)[3])npc, 1.0f);
        mat3x3InverseInto(inv, mtx);
        transformVec3ByMat34(inv, mesh, v80);
        vec3NormalizeInto(dir, v80);
        buildRotationMatrixSlot0(mtx, npc->f4C);
        composeRotationMatrixSlot1(mtx, npc->f48);
        transformVec3ByMat34(mtx, D_mission_overlay_8010B0B0, v80);
        ang = constMinusSinfApprox(vec3Dot(v80, dir)) * 57.29578f;
        if (0.001f < ang) {
            lim = npc->f5C * (dt * 30.0f);
            if (lim < ang) {
                ang = lim;
            }
            vec3Cross(axis, v80, dir);
            normalize_vector(axis);
            quatFromAxisAngle(q, axis, ang);
            rotateVec3ByQuat(q, v80, dir);
            axis[1] = 0.0f;
            axis[0] = dir[0];
            axis[2] = dir[2];
            ang = constMinusSinfApprox(vec3Dot(D_mission_overlay_8010B0B0, axis) / (vec3Length(D_mission_overlay_8010B0B0) * vec3Length(axis))) * 57.29578f;
            *(FsV3i *)t1 = *(FsV3i *)D_mission_overlay_8010B0B0;
            t1[1] = 0.0f;
            *(FsV3i *)t2 = *(FsV3i *)axis;
            t2[1] = 0.0f;
            vec3Cross(cr, t1, t2);
            if (!(0.0f <= cr[1])) {
                ang = -ang;
            }
            buildRotationMatrixSlot1(mtx, -ang);
            transformVec3ByMat34(mtx, dir, axis);
            axis[0] = 0.0f;
            npc->f48 = ang;
            b = constMinusSinfApprox(vec3Dot(D_mission_overlay_8010B0B0, axis) / (vec3Length(D_mission_overlay_8010B0B0) * vec3Length(axis))) * 57.29578f;
            if (!(axis[1] <= 0.0f)) {
                b = -b;
            }
            npc->f4C = b;
        }
    } else {
        Mat4x3 m;
        f32 r[4];
        f32 v[4];
        f32 axis[4];
        f32 q[4];
        f32 cr[4];
        f32 t1[4];
        f32 t2[4];

        buildRotationMatrixSlot0(m, npc->f4C);
        composeRotationMatrixSlot1(m, npc->f48);
        transformVec3ByMat34(m, D_mission_overlay_8010B0B0, v);
        ang = constMinusSinfApprox(vec3Dot(D_mission_overlay_8010B0B0, v)) * 57.29578f;
        if (0.001f < ang) {
            lim = npc->f5C * (dt * 30.0f);
            if (lim < ang) {
                ang = lim;
            }
            vec3Cross(axis, v, D_mission_overlay_8010B0B0);
            normalize_vector(axis);
            quatFromAxisAngle(q, axis, ang);
            rotateVec3ByQuat(q, v, r);
            axis[1] = 0.0f;
            axis[0] = r[0];
            axis[2] = r[2];
            ang = constMinusSinfApprox(vec3Dot(D_mission_overlay_8010B0B0, axis) / (vec3Length(D_mission_overlay_8010B0B0) * vec3Length(axis))) * 57.29578f;
            *(FsV3i *)t1 = *(FsV3i *)D_mission_overlay_8010B0B0;
            t1[1] = 0.0f;
            *(FsV3i *)t2 = *(FsV3i *)axis;
            t2[1] = 0.0f;
            vec3Cross(cr, t1, t2);
            if (!(0.0f <= cr[1])) {
                ang = -ang;
            }
            buildRotationMatrixSlot1(m, -ang);
            transformVec3ByMat34(m, r, axis);
            axis[0] = 0.0f;
            npc->f48 = ang;
            b = constMinusSinfApprox(vec3Dot(D_mission_overlay_8010B0B0, axis) / (vec3Length(D_mission_overlay_8010B0B0) * vec3Length(axis))) * 57.29578f;
            if (!(axis[1] <= 0.0f)) {
                b = -b;
            }
            npc->f4C = b;
        }
    }
}

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0E7DD0", npcGroundTroopUpdate);

s32 playAttachmentCueNoTexture(void *arg0) {
    AttachMtx mtx;
    f32 progress;
    u8 *npc = *(u8 **)((u8 *)arg0 + 4);
    u8 r;

    mtx = *(AttachMtx *)npc;
    mtx.m[1] -= *(f32 *)(npc + 0x44) * 2.4f;
    resolveNpcAttachmentPos(*(s32 *)(npc + 0x38), &mtx, 10.0f, 45.0f);
    r = tickProgressChannel(*(s32 *)(npc + 0x38), &mtx, 0, &progress);
    if (r == 1) {
        triggerCueWithSlotEffect(*(s32 *)(npc + 0x38), 6, &mtx, D_mission_overlay_8010B0BC, r, 10.0f, progress);
        play3DSoundEvent(0, npc, npc + 0x24, 12.0f, 0.8f, 0, 0x1D, 0x6E, 0x28);
    }
    return 0;
}

void applyCraftAnimDetailParamsB(void *arg0) {
    u8 *npc = *(u8 **)((u8 *)arg0 + 4);

    *(s16 *)(npc + 0x64) = 0;
    *(f32 *)(npc + 0x58) = *(f32 *)(*(u8 **)(npc + 0x34) + 0x90);
    *(f32 *)(npc + 0x5C) = 10.0f;
    setNpcHealth(*(s32 *)(npc + 0x38), *(u8 **)(npc + 0x34) + 0x6C, *(u8 **)(npc + 0x34));
    setObjectDetailLevel(*(s32 *)(npc + 0x38), *(s32 *)(*(u8 **)(npc + 0x34) + 0xA0));
    if (*(s16 *)(npc + 0x60) == 0) {
        initActorMotionParams(*(s32 *)(npc + 0x38), ((f32 *)(*(u8 **)(npc + 0x34) + 0xAC))[D_main_bss_80137CE4], ((f32 *)(*(u8 **)(npc + 0x34) + 0xB0))[D_main_bss_80137CE4], ((f32 *)(*(u8 **)(npc + 0x34) + 0xB4))[D_main_bss_80137CE4], ((f32 *)(*(u8 **)(npc + 0x34) + 0xB8))[D_main_bss_80137CE4]);
        initObjectAnimSubstruct(*(s32 *)(npc + 0x38), 1.0f, 0.0f, 1.0f, 0.0f, playAttachmentCueNoTexture, 0, 10.0f, 15.0f, 0.0f);
    }
}

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0E7DD0", fake_func_800E8A34);
