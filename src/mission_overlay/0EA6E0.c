#include "common.h"
#include "main/98960.h"
#include "PR/ultratypes.h"

#include "mission_overlay/0EA6E0.h"
#include "main/1D000.h"
#include "main/3F160.h"
#include "main/192E0.h"
#include "main/5A750.h"
#include "mission_overlay/0F09E0.h"
#include "main/56F50.h"

/* Object record handled by this file. */
typedef struct {
    /* 0x00 */ f32 pos[3];
    /* 0x0C */ f32 fwd[3];
    /* 0x18 */ f32 up[3];
    /* 0x24 */ f32 vel[3];
    /* 0x30 */ void *mesh;
    /* 0x34 */ u8 *rec;
    /* 0x38 */ s32 obj;
    /* 0x3C */ u8 *mat3C;
    /* 0x40 */ u8 *mat40;
    /* 0x44 */ u8 *part44;
    /* 0x48 */ u8 *part48;
    /* 0x4C */ u8 *ctx4C;
    /* 0x50 */ f32 unk50;
    /* 0x54 */ f32 scale;
    /* 0x58 */ f32 unk58;
    /* 0x5C */ s32 unk5C;
    /* 0x60 */ f32 unk60;
    /* 0x64 */ f32 unk64;
    /* 0x68 */ f32 unk68;
    /* 0x6C */ s16 state;
    /* 0x6E */ s16 pad6E;
    /* 0x70 */ f32 unk70;
    /* 0x74 */ f32 unk74;
    /* 0x78 */ u16 unk78;
    /* 0x7A */ u16 slot7A;
    /* 0x7C */ u16 slot7C;
    /* 0x7E */ u16 pad7E;
    /* 0x80 */ u16 slot80;
    /* 0x82 */ u16 slot82;
    /* 0x84 */ s16 animIdx;
    /* 0x86 */ s16 pad86;
    /* 0x88 */ s32 anim[3];
    /* 0x94 */ s32 animSlot;
    /* 0x98 */ s32 chan;
    /* 0x9C */ f32 phase;
    /* 0xA0 */ f32 dur;
    /* 0xA4 */ f32 rate;
    /* 0xA8 */ f32 unkA8;
    /* 0xAC */ s32 unkAC;
    /* 0xB0 */ u8 unkB0;
    /* 0xB1 */ u8 unkB1;
    /* 0xB2 */ u8 unkB2;
    /* 0xB3 */ u8 pendingState;
    /* 0xB4 */ s32 unkB4;
} AtPt;

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0EA6E0", initObjectAnimAndDetail);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0EA6E0", func_mission_overlay_800E9B10);

#if 0
// NON_MATCHING: score 58 - one function split by the symbol file at 0x800E9B10 (the second INCLUDE_ASM is its tail); gcc loads the global/obj->rec/10.0f in a different order and keeps rec in v0 copied to s0 at the jal
void initObjectAnimAndDetail(u8 *arg0) {
    AtPt *obj;
    u8 *rec;

    obj = *(AtPt **)(arg0 + 4);
    if (setNpcHealth((struct UnkNpcHealth *)obj->obj, (s32 *)(obj->rec + 0x6C), (struct UnkNpcHealthStats *)obj->rec) > 0) {
        *(s16 *)((u8 *)obj + 0x6C) = 0;
        *(s32 *)((u8 *)obj + 0x60) = 0;
        *(s16 *)((u8 *)obj + 0x6E) = 0;
        *(f32 *)&obj->unk5C = 1.0f;
        obj->unk58 = *(f32 *)(obj->rec + D_main_bss_80137CE4 * 4 + 0xBC) * 10.0f;
        rec = obj->rec;
        initActorMotionParams((struct UnkActorMotion *)obj->obj, *(f32 *)(rec + D_main_bss_80137CE4 * 4 + 0xB4), *(f32 *)(rec + D_main_bss_80137CE4 * 4 + 0xB8), *(f32 *)(rec + D_main_bss_80137CE4 * 4 + 0xC0), *(f32 *)(rec + D_main_bss_80137CE4 * 4 + 0xC4));
        initObjectAnimSubstruct((u8 *)obj->obj, *(f32 *)(rec + 0xC8), *(f32 *)(rec + 0xCC), *(f32 *)(rec + 0xD0), *(f32 *)(rec + 0xD4), spawnObjectImpactEffectWithSound, 0, 10.0f, 15.0f, 0);
        setObjectDetailLevel((struct UnkNpcDetail *)obj->obj, *(s32 *)(obj->rec + 0xA0));
    } else {
        *(s16 *)((u8 *)obj + 0x6C) = 3;
    }
}
#endif


extern s32 D_main_bss_80137CE4;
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

extern u8 D_mission_overlay_8010B178[];

s32 spawnObjectImpactEffectWithSound(u8 *arg0, s32 arg1) {
    u8 sp28[0x30];
    /* slot message; the trailing words are unused here but set the stack frame size */
    struct {
        s16 a;
        s16 b;
        s32 sp58[2];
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
        sp58.b = getObjectNpcTypeId((struct UnkObjectNpcOwner *)obj->obj);
        sp58.c = 5.0f;
        sp58.d = *(f32 *)(obj->rec + D_main_bss_80137CE4 * 4 + 0xD8);
        slotDispatcherIter(triggerCueWithSlotEffect(obj->obj, 4, sp28, D_mission_overlay_8010B178, result, 10.0f, -1.0f), 0xA, (void *)&sp58);
        play3DSoundEvent(0, (struct Unk3DVecCopy *)obj, (struct Unk3DVecCopy *)obj->vel, 20.0f, 0.4f, 0, 0xD, 0x78, 0x28);
    }
    return 0;
}

extern f32 D_mission_overlay_8010B16C[];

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

#if 0
// NON_MATCHING: score 457 - full-function draft (all cases); frame size matches (200) but register allocation and instruction order differ throughout, 1252 vs 1257 insns
extern s32 D_mission_overlay_8010C0C0;
extern void initObjectAnimAndDetail(u8 *);
extern void *walkMeshdef0List(char *);
extern s32 lookupHmtMaterialByName(void *, char *, void *);
extern void *allocateAndInitCraftNpcContext(f32, f32, s32);
extern s32 createAndInitObject(void *, s32, void *, void *, void *);
extern s32 initActorAsType1(s32, void *, f32, f32, f32, f32, f32);
extern void *getLevelDatItemByName(char *);
extern void updateObjectFlags110(s32, s32, s32);
extern void *load_model_animation(char *);
extern void seekAllModelAnimChannelsInSlotToTime(s32, f32);
extern void rs_free(void *);
extern s32 func_mission_overlay_800AA6D0(void *, f32, void *);
extern void dispatchEffectByActorType(s32, f32);
extern void setType1ActorParams(s32, f32, u8, u8, u8, s32);
extern u8 func_mission_overlay_800EFDE0(s32, s32, s32, f32);
extern s32 isNpcWithinActiveReferenceRange(void *);
extern void destroyObjectOwnedNpcSlot(s32);
extern void destroyNpcSlotByIndex(u16);
extern void transformMeshPartIntoWorld(void *, f32 *);
extern void spawnNpcType0xAFromTemplate(f32 *, f32);
extern void spawnByteAnimDebrisDefault(void *);
extern void spawnOrientedNpc(s32, f32 *, f32 *, u8 *, f32, f32, f32, f32);
extern u16 spawnDestructionEffectBurst(void *, u16, f32, f32, f32, f32);
extern void composeRandomRotationMatrix(f32 *, f32 *, f32, s32, s32, s32);
extern void scaleVec3ByRandomRange(f32 *, f32, f32);
extern void spawnDebris1Npc(f32 *, f32 *, f32, f32, f32);
extern void spawnSplineWalkerCraft(void *, f32, f32, s16);
extern s32 sampleTerrainAtNpcPosition(f32 *, f32 *, void *, s32);
extern void parseModelAnimType2Entry(s32);
extern void advanceNpcOnCurvedPath(void *, void *, void *, void *);
extern void extrapolateNpcPositionForCurrentMode(void *);
extern void datItemSetObjectiveBooleanCount(s32, s32, s32, s32, s32, s32);
extern u16 getPlayerField2(s32);
extern void playSpeechClip(s32, u8, f32, u16);
extern s32 dispatchSlotAction5IfActive(void *, void *);
extern s32 clearPendingAndDestroyChildNpc(void *);
extern u16 rand(void);
extern f32 fabsf(f32);
extern u16 D_main_bss_80139560[];
extern u8 D_main_bss_80130B63;
extern f32 D_main_bss_80130BA4;
extern u8 *D_main_bss_80138D1C;
extern u8 D_main_bss_80138058[];
extern s32 gCurrentLevel;
extern u8 D_mission_overlay_8010B160[];
extern u8 D_mission_overlay_800A8748;

#define RF(p, o) (*(f32 *)((u8 *)(p) + (o)))
#define RS(p, o) (*(s32 *)((u8 *)(p) + (o)))
#define RP(p, o) (*(u8 **)((u8 *)(p) + (o)))
#define RH(p, o) (*(u16 *)((u8 *)(p) + (o)))

typedef struct {
    u8 b[4];
} S4;
extern S4 D_mission_overlay_800A87B0;

typedef struct {
    f32 m[12];
} Mtx12;

s32 npcAtPtUpdate(u8 *arg0, s32 arg1, u8 *arg2) {
    AtPt *s;
    u8 *rec;
    u8 *name;
    f32 dt;
    f32 t;
    f32 sc;
    Mtx12 sp28;
    u8 sp58[0x30];
    s32 i;
    s32 n;
    s32 hit;
    u8 *a;
    u8 *b;
    s32 fl;

    s = *(AtPt **)(arg0 + 4);
    switch (arg1 & 0xFFFF) {
    case 1:
    case 8:
        rec = arg2;
        if (!(RH(arg0, 0x14) & 0x20)) {
            s->rec = arg2;
            s->pos[0] = RF(arg2, 0x10);
            s->pos[1] = RF(arg2, 0x14);
            s->pos[2] = RF(arg2, 0x18);
            name = arg2 + RS(arg2, 0x8C);
        } else {
            rec = RP(arg2, 0xC);
            s->rec = rec;
            if (*(RP(arg2, 4) + 2) == 3) {
                *(AimVec3 *)s->pos = *(AimVec3 *)RP(arg2, 8);
                name = RP(arg2, 0);
            } else {
                name = &D_mission_overlay_800A8748;
                s->pos[0] = 0.0f;
                s->pos[1] = 0.0f;
                s->pos[2] = 0.0f;
            }
        }
        s->mesh = walkMeshdef0List("atpt_imp");
        if (D_main_bss_80130B63 != 0) {
            a = D_mission_overlay_8010B160;
        } else {
            a = D_mission_overlay_8010B160 + 8;
        }
        RP(s->mesh, 4) = a;
        composeEulerRotationXYZ(s, RF(rec, 0x1C), RF(rec, 0x20), RF(rec, 0x24));
        s->vel[0] = s->vel[1] = s->vel[2] = 0.0f;
        {
        f32 inv = 1.0f / RF(RP(s->mesh, 0), 0x34);
        s->scale = inv * RF(rec, 0x28);
        initVec4TripletFromArgs((u8 *)s->mesh + 0x28, inv * RF(rec, 0x28), inv * RF(rec, 0x2C), inv * RF(rec, 0x30));
        }
        composeRotationMatrixSlot0((u8 *)s->mesh + 0x28, RF(rec, 0x1C));
        composeRotationMatrixSlot1((u8 *)s->mesh + 0x28, RF(rec, 0x20));
        composeRotationMatrixSlot2((u8 *)s->mesh + 0x28, RF(rec, 0x24));
        addVec3At0x24((u8 *)s->mesh + 0x28, s->pos[0], s->pos[1], s->pos[2]);
        RP(arg0, 8) = (u8 *)s;
        RP(arg0, 0xC) = s->mesh;
        s->slot7A = popNpcSlotFromTail(D_main_bss_80139560[14], arg0);
        s->slot7C = popNpcSlotFromTail(D_main_bss_80139560[RS(rec, 0xA0) == 1 ? 23 : 22], arg0);
        s->mat3C = (u8 *)lookupHmtMaterialByName(s->mesh, "rohr_tra", (u8 *)s + 0x44);
        s->mat40 = (u8 *)lookupHmtMaterialByName(s->mesh, "barrel_t", (u8 *)s + 0x48);
        s->slot80 = popNpcSlotFromTail(D_main_bss_80139560[RS(rec, 0xA0) == 1 ? 7 : 9], arg0);
        if (RS(rec, 0xA8) != 0) {
            s->slot82 = popNpcSlotFromTail(D_main_bss_80139560[RS(rec, 0xA0) == 1 ? 13 : 12], arg0);
        } else {
            s->slot82 = 0xFFFF;
        }
        s->unk64 = 0;
        s->unk68 = 0;
        s->unkB4 = 0;
        s->unk50 = RF(RP(s->mesh, 0), 0x44) * s->scale;
        s->ctx4C = allocateAndInitCraftNpcContext(s->scale * 6.0f, s->scale * 10.0f, 10);
        RF(s->ctx4C, 0x14) = 1.0f;
        RF(s->ctx4C, 4) = s->scale * 0.0f;
        RF(s->ctx4C, 0x10) = 0.0f;
        RF(s->ctx4C, 0x18) = 0.6f;
        createAndInitObject(&s->obj, 0, arg0, initObjectAnimAndDetail, (arg1 & 0xFFFF) == 1 ? 0 : arg2);
        if (*name != 0x2D) {
            initActorAsType1(s->obj, getLevelDatItemByName((char *)name), RF(s->rec, 0x90), RF(s->rec, 0x9C), RF(s->rec, 0x94), RF(s->rec, 0x98), 0);
            updateObjectFlags110(s->obj, 0x17, 0);
        }
        s->animIdx = 0;
        s->unk70 = 0;
        s->rate = 0.06f / s->scale;
        s->unk78 = 0;
        s->pendingState = 0;
        s->unk74 = D_mission_overlay_8010B184[0];
        s->anim[0] = (s32)load_model_animation("reb_stuff/atpt_walk");
        s->anim[1] = (s32)load_model_animation("reb_stuff/atpt_start");
        s->anim[2] = (s32)load_model_animation("reb_stuff/atpt_stop");
        s->animSlot = flattenAnimTreeAndAllocateSlot(((s32 *)s->mesh)[6], s->anim[s->animIdx]);
        s->chan = markModelAnimChannelEntryActive(s->animSlot, 0);
        s->phase = fabsf(((f32)(rand() & 0x7F) - 64.0f) * 0.015625f);
        s->dur = 1.0f / (RF(s->rec, 0x90) * s->rate);
        setModelAnimSlotCycleDuration(s->animSlot, s->dur);
        seekAllModelAnimChannelsInSlotToTime(s->animSlot, 0.0f);
        return 1;
    case 2:
        if (s->anim[0] != 0) {
            s->anim[0] = 0;
            clearModelAnimChannelEntry(s->chan);
            releaseModelAnimSlot(s->animSlot);
        }
        rs_free(s->ctx4C);
        initActorRenderDescriptorIfUninit(s->obj, getNpcCurrentHealth(s->obj) < 1, s->rec, 0, s->rec + 0x70);
        clearPendingAndDestroyChildNpc(&s->obj);
        releaseMeshAsset(s->mesh);
        return 1;
    case 3:
        dt = RF(arg2, 0);
        t = *(f32 *)&s->unk5C;
        if (t < 1.0f) {
            t = t + dt * 4.0f;
            *(f32 *)&s->unk5C = t;
            if (t > 1.0f) {
                *(f32 *)&s->unk5C = 1.0f;
                s->unk60 = 0.0f;
            } else if (!(t < 0.2f)) {
                s->unk60 = 1.0f - (t - 0.2f) * 1.25f;
            } else {
                s->unk60 = t * 5.0f;
            }
        }
        switch (s->state) {
        case 0:
            s->state = 1;
            /* fallthrough */
        case 1:
            switch (s->animIdx) {
            case 0:
                func_mission_overlay_800AA6D0(s, dt, s->rec + 0x34);
                dispatchEffectByActorType(s->obj, dt);
                t = s->phase + dt / s->dur;
                s->phase = t;
                if (t >= 1.0f) {
                    s->phase = t - 1.0f;
                    if (s->pendingState != 0) {
                        func_mission_overlay_800EA470(s);
                    }
                }
                playStateGatedDestroySound(s, dt, 0);
                break;
            case 1:
                func_mission_overlay_800AA6D0(s, dt, s->rec + 0x34);
                dispatchEffectByActorType(s->obj, dt);
                t = s->phase + dt / s->dur;
                s->phase = t;
                if (t >= 1.0f) {
                    s->pendingState = 3;
                    s->phase = t - 1.0f;
                    func_mission_overlay_800EA470(s);
                }
                playStateGatedDestroySound(s, dt, 0);
                break;
            case 2:
                t = s->phase;
                if (t < 1.0f) {
                    t = t + dt / s->dur;
                    s->phase = t;
                    if (t >= 1.0f) {
                        s->phase = 1.0f;
                        setType1ActorParams(s->obj, s->unkA8, s->unkB1, s->unkB2, s->unkB0, s->unkAC);
                    } else {
                        func_mission_overlay_800AA6D0(s, dt, s->rec + 0x34);
                        dispatchEffectByActorType(s->obj, dt);
                        playStateGatedDestroySound(s, dt, 0);
                    }
                } else {
                    dispatchEffectByActorType(s->obj, dt);
                    if (s->pendingState != 0) {
                        func_mission_overlay_800EA470(s);
                    }
                }
                break;
            }
            seekAllModelAnimChannelsInSlotToTime(s->animSlot, s->phase * s->dur);
            if (func_mission_overlay_800EFDE0(s->obj, RS(s->rec, 0xAC), RS(s->rec, 0xB0), dt) & 0xFF) {
                s->state = 1;
            }
            computeNpcOrientationFromAimVectors(s, dt);
            hit = 0;
            if (isPendingChildNpcActive(s->obj) == 1) {
                sp28 = *(Mtx12 *)s;
                buildRotationMatrixSlot0(sp58, s->unk68);
                composeRotationMatrixSlot1(sp58, s->unk64);
                transformVec3ByMat34(sp58, &sp28.m[3], s->fwd);
                transformVec3ByMat34(sp58, &sp28.m[6], s->up);
                if (validateActorTargetLOS(s->obj) == 1) {
                    hit = 1;
                }
                *(Mtx12 *)s = sp28;
            }
            if (hit == 1) {
                applyToObjectSubstructByFlag(s->obj, dt, 0, 0);
            }
            /* fallthrough */
        default:
            if (RS(s->rec, 0x88) == 0) {
                s->unkB4 = 0;
            } else if (isNpcWithinActiveReferenceRange(s) != 0) {
                s->unkB4 = 0;
            } else {
                s->unkB4 = s->unkB4 + 1;
                if (s->unkB4 >= 0x15) {
                    destroyNpcSlotByIndex(RH(arg0, 0x16));
                    return 1;
                }
            }
            destroyObjectOwnedNpcSlot(s->obj);
            return 1;
        case 2: {
            *(S4 *)sp58 = D_mission_overlay_800A87B0;
            sc = s->scale * 13.333f;
            transformMeshPartIntoWorld(s->mesh, (sp28.m + 8));
            spawnNpcType0xAFromTemplate((sp28.m + 8), s->unk50 * 3.0f);
            spawnByteAnimDebrisDefault(s);
            play3DSoundEvent(0, s, (u8 *)s + 0x24, 24.0f, 0.7f, 0, 0x21, 0x7D, 0x50);
            if (D_main_bss_80130B63 != 0
                || (gCurrentLevel != 6 && (gCurrentLevel < 7 ? gCurrentLevel != 3 : (gCurrentLevel != 9 && gCurrentLevel != 0xD)))) {
                spawnOrientedNpc(0x8002, (sp28.m + 8), 0, 0, sc * 0.75f, sc * 1.2f, 1.0f, 0.6f);
                spawnOrientedNpc(0x8003, (sp28.m + 8), 0, sp58, sc * 0.6f, sc, 1.0f, 0.6f);
            }
            spawnDestructionEffectBurst(s, 0xFFFF, 1.6f, sc * 1.6f, 1.4f, 1.0f);
            n = (s16)(rand() % 3) + 4;
            for (i = 0; i < n; i++) {
                composeRandomRotationMatrix(sp28.m, (sp28.m + 4), s->unk50 * 0.5f, 0x3C, 0, 0);
                sp28.m[0] += (sp28.m + 8)[0];
                sp28.m[1] += (sp28.m + 8)[1];
                sp28.m[2] += (sp28.m + 8)[2];
                scaleVec3ByRandomRange((sp28.m + 4), 3.0f, 4.0f);
                spawnDebris1Npc(sp28.m, (sp28.m + 4), fabsf(((f32)(rand() & 0x7F) - 64.0f) / 12.8f) + 12.0f,
                                fabsf(((f32)(rand() & 0x7F) - 64.0f) * 0.0078125f) + 1.4f,
                                fabsf(((f32)(rand() & 0x7F) - 64.0f) / 320.0f) + 0.2f);
            }
            spawnSplineWalkerCraft(s, s->scale * 14.400001f, s->scale * 20.0f, 0xC);
            s->state = 3;
            destroyNpcSlotByIndex(RH(arg0, 0x16));
            return 1;
        }
        }
        break;
    case 4:
        if (checkAndReturnByteFlagAsU8(RP(arg2, 0), (s32)s->mesh, s, s->unk50) != 0) {
            if (s->state != 3) {
                sp28.m[0] = s->pos[0] - s->fwd[0] * s->scale * 0.3f;
                sp28.m[1] = s->pos[1] - s->scale * 20.0f;
                sp28.m[2] = s->pos[2] - s->fwd[2] * s->scale * 0.3f;
                a = D_main_bss_80138D1C + 0x28;
                (sp28.m + 4)[0] = RF(a, 0x24);
                (sp28.m + 4)[1] = RF(a, 0x28);
                (sp28.m + 4)[2] = RF(a, 0x2C);
                (sp28.m + 8)[0] = sp28.m[0] - (sp28.m + 4)[0];
                (sp28.m + 8)[1] = sp28.m[1] - (sp28.m + 4)[1];
                (sp28.m + 8)[2] = sp28.m[2] - (sp28.m + 4)[2];
                if (sampleTerrainAtNpcPosition((sp28.m + 4), (sp28.m + 8), D_main_bss_80138058, 0) == 0) {
                    parseModelAnimType2Entry(s->animSlot);
                }
                a = s->part44;
                b = s->mat3C + 0x1C;
                addVec3At0x24(b, -RF(a, 0x50), -RF(a, 0x54), -RF(a, 0x58));
                composeRotationMatrixSlot0(b, s->unk68);
                composeRotationMatrixSlot1(b, s->unk64);
                addVec3At0x24(b, RF(a, 0x50), RF(a, 0x54), RF(a, 0x58));
                a = s->part48;
                b = s->mat40 + 0x1C;
                clearVec4QuadStruct(b);
                if (RS(a, 0x4C) & 1) {
                    addVec3At0x24(b, -RF(a, 0x50), -RF(a, 0x54), -RF(a, 0x58));
                }
                if (RS(a, 0x4C) & 2) {
                    applyScaleToMat3x4(b, RF(a, 0x5C), RF(a, 0x60), RF(a, 0x64));
                }
                if (RS(a, 0x4C) & 4) {
                    composeQuatToMat3x4(b, a + 0x68);
                }
                addVec3At0x24(b, 0.0f, 0.0f, s->unk60 * -2.0f);
                fl = RS(a, 0x4C);
                if ((fl & 9) == 9) {
                    addVec3At0x24(b, RF(a, 0x78) + RF(a, 0x50), RF(a, 0x7C) + RF(a, 0x54), RF(a, 0x80) + RF(a, 0x58));
                } else if ((fl & 9) == 8) {
                    addVec3At0x24(b, RF(a, 0x78), RF(a, 0x7C), RF(a, 0x80));
                } else if (fl & 1) {
                    addVec3At0x24(b, RF(a, 0x50), RF(a, 0x54), RF(a, 0x58));
                }
            }
            mat34CrossRowsAndCopyPos((u8 *)s->mesh + 0x28, s, s->scale);
            addNpcToVisibilityBucket((void *)RP(arg2, 0), s->mesh, (void *)s, s->unk50);
        } else {
            enqueueMeshTypeForCleanup(s->mesh);
            mat34CrossRowsAndCopyPos((u8 *)s->mesh + 0x28, s, s->scale);
        }
        if (s->ctx4C != 0) {
            advanceNpcOnCurvedPath((void *)RP(arg2, 8), (void *)RP(arg2, 0), (void *)s, (void *)s->ctx4C);
        }
        return 1;
    case 5:
        if (getNpcCurrentHealth(s->obj) > 0) {
            extrapolateNpcPositionForCurrentMode(arg2);
            play3DSoundEvent(0, s, (u8 *)s + 0x24, 24.0f, 0.5f, 0, 0x2A, 0x7D, 0x50);
            if (dealDamageToNpc(s->obj, RH(arg2, 6)) <= 0) {
                s->state = 2;
                unregisterAndFreeNpcSlot(s->slot7A, arg0);
                unregisterAndFreeNpcSlot(s->slot7C, arg0);
                unregisterAndFreeNpcSlot(s->slot80, arg0);
                if (s->slot82 != 0xFFFF) {
                    unregisterAndFreeNpcSlot(s->slot82, arg0);
                }
                popNpcSlotFromTail(D_main_bss_80139560[10], arg0);
                datItemSetObjectiveBooleanCount(RS(s->rec, 0x78), RS(s->rec, 0x7C), RS(s->rec, 0x70), RS(s->rec, 0x74), RS(s->rec, 0x80), RS(s->rec, 0x84));
                tallyMidDetailObject(arg0);
                clearPendingChildNpc(s->obj);
                setObjectFlagBit4(arg0);
            } else if (RH(arg2, 2) != 0xFFFF && getObjectDetailLevel(s->obj) == 0 && RH(arg2, 2) == getPlayerField2(0) && D_mission_overlay_8010C0C0 < D_main_bss_80130BA4) {
                D_mission_overlay_8010C0C0 = D_main_bss_80130BA4 + 20.0f;
                i = 0x217;
                if (gCurrentLevel == 0xB && (rand() & 1)) {
                    i = 0x1F0;
                }
                playSpeechClip(i, 0x73, 0, 0);
            }
        }
        if (RH(arg2, 0) != 0xFFFF) {
            destroyNpcSlotByIndex(RH(arg2, 0));
        }
        return 1;
    case 7:
        dispatchSlotAction5IfActive(arg0, arg2);
        return 1;
    case 9:
        switch (*(u8 *)(arg2 + 0x18)) {
        case 1:
            s->unkB1 = arg2[9];
            s->unkB2 = arg2[0xA];
            s->unkB0 = arg2[8];
            s->unkAC = RS(arg2, 4);
            s->pendingState = 1;
            s->unkA8 = RF(arg2, 0);
            return 1;
        case 2:
            s->dur = 1.0f / (RF(arg2, 0) * s->rate);
            setModelAnimSlotCycleDuration(s->animSlot, s->dur);
            return 1;
        case 3:
            s->pendingState = 2;
            return 1;
        case 8:
            if (getNpcCurrentHealth(s->obj) > 0) {
                unregisterAndFreeNpcSlot(s->slot7C, arg0);
                s->slot7C = popNpcSlotFromTail(D_main_bss_80139560[RS(arg2, 0) == 1 ? 23 : 22], arg0);
                unregisterAndFreeNpcSlot(s->slot80, arg0);
                i = s->slot82;
                s->slot80 = popNpcSlotFromTail(D_main_bss_80139560[RS(arg2, 0) == 1 ? 7 : 9], arg0);
                if (i != 0xFFFF) {
                    unregisterAndFreeNpcSlot(i, arg0);
                    if (RS(s->rec, 0xA8) != 0) {
                        s->slot82 = popNpcSlotFromTail(D_main_bss_80139560[RS(arg2, 0) == 1 ? 13 : 12], arg0);
                    }
                }
                setObjectDetailLevel(s->obj, RS(arg2, 0));
            }
            return 1;
        }
        return 1;
    }
    return 1;
}
#endif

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
