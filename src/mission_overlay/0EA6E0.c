#include "common.h"
#include "main/98960.h"
#include "PR/ultratypes.h"

#include "mission_overlay/0EA6E0.h"
#include "main/1D000.h"
#include "main/3F160.h"
#include "main/192E0.h"
#include "main/5A750.h"
#include "mission_overlay/0F09E0.h"

/* Object record handled by this file. */
typedef struct {
    /* 0x00 */ f32 pos[3];
    /* 0x0C */ f32 fwd[3];
    /* 0x18 */ f32 up[3];
    /* 0x24 */ f32 vel[3];
    /* 0x30 */ void *mesh;
    /* 0x34 */ u8 *rec;
    /* 0x38 */ s32 obj;
    /* 0x3C */ u8 pad3C[0x54 - 0x3C];
    /* 0x54 */ f32 scale;
    /* 0x58 */ f32 unk58;
    /* 0x5C */ s32 unk5C;
    /* 0x60 */ u8 pad60[4];
    /* 0x64 */ f32 unk64;
    /* 0x68 */ f32 unk68;
    /* 0x6C */ u8 pad6C[4];
    /* 0x70 */ f32 unk70;
    /* 0x74 */ f32 unk74;
    /* 0x78 */ u16 unk78;
    /* 0x7A */ u8 pad7A[0x84 - 0x7A];
    /* 0x84 */ s16 animIdx;
    /* 0x86 */ s16 pad86;
    /* 0x88 */ s32 anim[3];
    /* 0x94 */ s32 animSlot;
    /* 0x98 */ s32 chan;
    /* 0x9C */ f32 phase;
    /* 0xA0 */ f32 dur;
    /* 0xA4 */ f32 rate;
    /* 0xA8 */ u8 padA8[0xB3 - 0xA8];
    /* 0xB3 */ u8 pendingState;
} AtPt;

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0EA6E0", initObjectAnimAndDetail);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0EA6E0", func_mission_overlay_800E9B10);

extern f32 D_mission_overlay_8010B184[];
extern u8 D_mission_overlay_8010B198[];
extern f32 D_mission_overlay_8010B19C[];
extern u8 D_mission_overlay_8010B1AC[];
extern f32 D_mission_overlay_8010B1B0[];
extern u8 D_mission_overlay_8010B1B8[];

void playStateGatedDestroySound(AtPt *o, f32 dt, u8 arg2) {
    f32 *tbl;
    u8 *flags;
    f32 t;

    switch (o->animIdx) {
    case 0:
        tbl = D_mission_overlay_8010B184;
        flags = D_mission_overlay_8010B198;
        break;
    case 1:
        tbl = D_mission_overlay_8010B19C;
        flags = D_mission_overlay_8010B1AC;
        break;
    case 2:
        tbl = D_mission_overlay_8010B1B0;
        flags = D_mission_overlay_8010B1B8;
        break;
    default:
        return;
    }
    t = o->unk70 + dt / o->dur;
    o->unk70 = t;
    if (t > 1.0f) {
        o->unk78 = 0;
        o->unk70 = o->phase;
        o->unk74 = tbl[0];
        return;
    }
    if (arg2 == 0 && o->unk74 <= t) {
        if (flags[(s16)o->unk78++] == 0) {
            play3DSoundEvent(0, (struct Unk3DVecCopy *)o, (struct Unk3DVecCopy *)o->vel, 12.0f, 0.3f, 0, 0x62, 0x78, 0x28);
        } else {
            play3DSoundEvent(0, (struct Unk3DVecCopy *)o, (struct Unk3DVecCopy *)o->vel, 12.0f, 0.3f, 0, 0x63, 0x78, 0x28);
        }
        o->unk74 = tbl[(s16)o->unk78];
    }
}

s16 getObjectNpcTypeId(s32);
void lookupHmtTextureByName(void *, char *, s32, void *, s32, s32);
void setObjectSubstructF10IfReady(s32, f32, s32);
u8 tickProgressChannel(s32, void *, s32, f32 *);
u16 triggerCueWithSlotEffect(s32, s32, void *, void *, u8, f32, f32);
extern s32 D_main_bss_80137CE4;
extern u8 D_mission_overlay_8010B178[];

s32 spawnObjectImpactEffectWithSound(u8 *arg0, s32 arg1) {
    u8 sp28[0x30];
    /* slot message; the trailing words are unused here but set the stack frame size */
    struct {
        s16 a;
        s16 b;
        s32 pad4[2];
        f32 c;
        f32 d;
        s32 pad[2];
    } sp58;
    s32 result;
    AtPt *obj;

    obj = *(AtPt **)(arg0 + 4);
    lookupHmtTextureByName(obj->mesh, "a_b", arg1, sp28, 0, 0);
    if (arg1 == 0) {
        setObjectSubstructF10IfReady(obj->obj, 0.06666667f, 0);
        obj->unk5C = 0;
    }
    result = tickProgressChannel(obj->obj, sp28, 0, 0);
    if (result == 1) {
        sp58.a = 0;
        sp58.b = getObjectNpcTypeId(obj->obj);
        sp58.c = 5.0f;
        sp58.d = *(f32 *)(obj->rec + D_main_bss_80137CE4 * 4 + 0xD8);
        slotDispatcherIter(triggerCueWithSlotEffect(obj->obj, 4, sp28, D_mission_overlay_8010B178, result, 10.0f, -1.0f), 0xA, (void *)&sp58);
        play3DSoundEvent(0, (struct Unk3DVecCopy *)obj, (struct Unk3DVecCopy *)obj->vel, 20.0f, 0.4f, 0, 0xD, 0x78, 0x28);
    }
    return 0;
}

extern f32 D_mission_overlay_8010B16C[];
u8 isPendingChildNpcActive(void *);
u8 computeActorAnchorDeltaAfterLOS(void *);
f32 *getObjectMeshTransformOrLocal(void *, f32 *);

typedef struct { f32 x, y, z; } AimVec3;

void computeNpcOrientationFromAimVectors(AtPt *npc, f32 dt) {
    f32 mtx[12];
    f32 inv[12];
    f32 dir[3];
    f32 v80[3];
    f32 v90[3];
    f32 meshbuf[12];
    f32 ang;
    f32 lim;
    f32 b;

    if (isPendingChildNpcActive((void *)npc->obj) == 1 && computeActorAnchorDeltaAfterLOS((void *)npc->obj) == 1) {
        f32 axis[4];
        f32 q[4];
        f32 cr[4];
        f32 t1[4];
        f32 t2[4];

        computeAnchorRelativePositionByDistanceRatio(npc->pos, (void *)getObjectMeshTransformOrLocal((void *)npc->obj, meshbuf), 10.0f, v90);
        mat34CrossRowsAndCopyPos((void *)mtx, (void *)npc, 1.0f);
        mat3x3InverseInto((void *)inv, (void *)mtx);
        transformVec3ByMat34((void *)inv, v90, v80);
        v80[0] += npc->scale * -0.033912f;
        v80[1] += npc->scale * 13.6147f;
        v80[2] += npc->scale * -6.70809f;
        vec3NormalizeInto(dir, v80);
        buildRotationMatrixSlot0((void *)mtx, npc->unk68);
        composeRotationMatrixSlot1((void *)mtx, npc->unk64);
        transformVec3ByMat34((void *)mtx, D_mission_overlay_8010B16C, v80);
        ang = constMinusSinfApprox(vec3Dot(v80, dir)) * 57.29578f;
        if (0.001f < ang) {
            lim = npc->unk58 * dt;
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
            ang = constMinusSinfApprox(vec3Dot(D_mission_overlay_8010B16C, axis) / (vec3Length(D_mission_overlay_8010B16C) * vec3Length(axis))) * 57.29578f;
            *(AimVec3 *)t1 = *(AimVec3 *)D_mission_overlay_8010B16C;
            t1[1] = 0.0f;
            *(AimVec3 *)t2 = *(AimVec3 *)axis;
            t2[1] = 0.0f;
            vec3Cross(cr, t1, t2);
            if (!(0.0f <= cr[1])) {
                ang = -ang;
            }
            buildRotationMatrixSlot1((void *)mtx, -ang);
            transformVec3ByMat34((void *)mtx, dir, axis);
            axis[0] = 0.0f;
            npc->unk64 = ang;
            b = constMinusSinfApprox(vec3Dot(D_mission_overlay_8010B16C, axis) / (vec3Length(D_mission_overlay_8010B16C) * vec3Length(axis))) * 57.29578f;
            if (!(axis[1] <= 0.0f)) {
                b = -b;
            }
            npc->unk68 = b;
            if (25.0f < npc->unk64) {
                npc->unk64 = 25.0f;
            } else if (npc->unk64 < -25.0f) {
                npc->unk64 = -25.0f;
            }
            if (25.0f < npc->unk68) {
                npc->unk68 = 25.0f;
            } else if (npc->unk68 < -25.0f) {
                npc->unk68 = -25.0f;
            }
        }
    } else {
        f32 m[12];
        f32 r[4];
        f32 v[4];
        f32 axis[4];
        f32 q[4];
        f32 cr[4];
        f32 t1[4];
        f32 t2[4];

        buildRotationMatrixSlot0((void *)m, npc->unk68);
        composeRotationMatrixSlot1((void *)m, npc->unk64);
        transformVec3ByMat34((void *)m, D_mission_overlay_8010B16C, v);
        ang = constMinusSinfApprox(vec3Dot(D_mission_overlay_8010B16C, v)) * 57.29578f;
        if (0.001f < ang) {
            if (npc->unk58 * (dt * 30.0f) < ang) {
                ang = npc->unk58 * (dt * 30.0f);
            }
            vec3Cross(axis, v, D_mission_overlay_8010B16C);
            normalize_vector(axis);
            quatFromAxisAngle(q, axis, ang);
            rotateVec3ByQuat(q, v, r);
            axis[1] = 0.0f;
            axis[0] = r[0];
            axis[2] = r[2];
            ang = constMinusSinfApprox(vec3Dot(D_mission_overlay_8010B16C, axis) / (vec3Length(D_mission_overlay_8010B16C) * vec3Length(axis))) * 57.29578f;
            *(AimVec3 *)t1 = *(AimVec3 *)D_mission_overlay_8010B16C;
            t1[1] = 0.0f;
            *(AimVec3 *)t2 = *(AimVec3 *)axis;
            t2[1] = 0.0f;
            vec3Cross(cr, t1, t2);
            if (!(0.0f <= cr[1])) {
                ang = -ang;
            }
            buildRotationMatrixSlot1((void *)m, -ang);
            transformVec3ByMat34((void *)m, r, axis);
            axis[0] = 0.0f;
            npc->unk64 = ang;
            b = constMinusSinfApprox(vec3Dot(D_mission_overlay_8010B16C, axis) / (vec3Length(D_mission_overlay_8010B16C) * vec3Length(axis))) * 57.29578f;
            if (!(axis[1] <= 0.0f)) {
                b = -b;
            }
            npc->unk68 = b;
        }
    }
}

extern void clearModelAnimChannelEntry(s32);
extern void releaseModelAnimSlot(s32);
extern s32 flattenAnimTreeAndAllocateSlot(s32, s32);
extern s32 markModelAnimChannelEntryActive(s32, s32);
extern void setModelAnimSlotCycleDuration(s32, f32);

void func_mission_overlay_800EA470(AtPt *arg0) {
    clearModelAnimChannelEntry(arg0->chan);
    releaseModelAnimSlot(arg0->animSlot);
    switch (arg0->pendingState) {
    case 1:
        arg0->animIdx = 2;
        arg0->dur = 1.0f / (arg0->dur * arg0->rate);
        arg0->rate = 0.14400001f / arg0->scale;
        break;
    case 2:
        arg0->phase = 0.0f;
        arg0->animIdx = 1;
        arg0->dur = 1.0f / (arg0->dur * arg0->rate);
        arg0->rate = 0.074999996f / arg0->scale;
        break;
    case 3:
        arg0->animIdx = 0;
        arg0->dur = 1.0f / (arg0->dur * arg0->rate);
        arg0->rate = 0.06f / arg0->scale;
        break;
    default:
        return;
    }
    arg0->dur = 1.0f / (arg0->dur * arg0->rate);
    arg0->animSlot = flattenAnimTreeAndAllocateSlot(((s32 *)arg0->mesh)[6], arg0->anim[arg0->animIdx]);
    arg0->chan = markModelAnimChannelEntryActive(arg0->animSlot, 0);
    setModelAnimSlotCycleDuration(arg0->animSlot, arg0->dur);
    playStateGatedDestroySound(arg0, 10.0f, 1);
    arg0->pendingState = 0;
}

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0EA6E0", D_mission_overlay_800A8748);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0EA6E0", npcAtPtUpdate);

extern s32 D_mission_overlay_8010C0C0;

void resetObjectPoolListHead(void) {
    D_mission_overlay_8010C0C0 = 0;
}

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0EA6E0", D_mission_overlay_800A87B0);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0EA6E0", jtbl_mission_overlay_800A87B8);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0EA6E0", D_mission_overlay_800A87DC);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0EA6E0", D_mission_overlay_800A87E0);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0EA6E0", D_mission_overlay_800A87E4);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0EA6E0", D_mission_overlay_800A87E8);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0EA6E0", D_mission_overlay_800A87EC);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0EA6E0", D_mission_overlay_800A87F0);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0EA6E0", D_mission_overlay_800A87F4);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0EA6E0", D_mission_overlay_800A87F8);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0EA6E0", D_mission_overlay_800A87FC);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0EA6E0", D_mission_overlay_800A8800);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0EA6E0", D_mission_overlay_800A8804);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0EA6E0", D_mission_overlay_800A8808);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0EA6E0", D_mission_overlay_800A880C);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0EA6E0", D_mission_overlay_800A8810);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0EA6E0", D_mission_overlay_800A8814);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0EA6E0", D_mission_overlay_800A8818);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0EA6E0", D_mission_overlay_800A881C);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0EA6E0", D_mission_overlay_800A8820);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0EA6E0", D_mission_overlay_800A8824);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0EA6E0", D_mission_overlay_800A8828);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0EA6E0", D_mission_overlay_800A882C);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0EA6E0", D_mission_overlay_800A8830);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0EA6E0", D_mission_overlay_800A8834);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0EA6E0", D_mission_overlay_800A8838);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0EA6E0", D_mission_overlay_800A883C);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0EA6E0", D_mission_overlay_800A8840);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0EA6E0", D_mission_overlay_800A8844);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0EA6E0", D_mission_overlay_800A8848);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0EA6E0", D_mission_overlay_800A884C);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0EA6E0", D_mission_overlay_800A8850);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0EA6E0", D_mission_overlay_800A8854);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0EA6E0", D_mission_overlay_800A8858);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0EA6E0", D_mission_overlay_800A885C);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0EA6E0", D_mission_overlay_800A8860);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0EA6E0", D_mission_overlay_800A8864);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0EA6E0", D_mission_overlay_800A8868);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0EA6E0", D_mission_overlay_800A886C);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0EA6E0", D_mission_overlay_800A8870);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0EA6E0", D_mission_overlay_800A8874);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0EA6E0", D_mission_overlay_800A8878);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0EA6E0", D_mission_overlay_800A887C);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0EA6E0", D_mission_overlay_800A8880);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0EA6E0", D_mission_overlay_800A8884);
