// The tank droid NPC ("tankdroid" model), placed from a level dat item. npcTankDroidUpdate is its message
// handler; its state is still read by byte offset (TankDroidState names the fields initTankDroidObject sets). It
// turns its top ("toptrns", yaw) and barrel ("barreltr", pitch) toward its target (npcTankDroidComputeAimMotion)
// and fires two weapons, from attach points "a" and "b" (fireTankDroidWeaponA/B); the main gun recoils the barrel.
#include "common.h"
#include "main/npc_cues_emitters.h"
#include "main/matrix_frame_math.h"
#include "main/192E0.h"

#include "PR/ultratypes.h"
#include "mission_overlay/npc_actor_helpers.h"
#include "main/craft_npc_spawning.h"
#include "mission_overlay/scripted_actor_effects.h"
#include "main/bss_80139020.h"
#include "main/random_numbers.h"
#include "main/npc_slots.h"
#include "main/mesh_objects.h"
#include "main/math_vec_trig.h"
#include "main/dat_file_loading.h"
#include "main/streamed_voices_3d_audio.h"
#include "mission_overlay/object_context_pool.h"
#include "main/explosion_effects.h"
#include "main/debris_npcs.h"
#include "main/dat_npc_setup.h"
#include "mission_overlay/npc_tank_droid.h"
#include "main/random_effect_npcs.h"
#include "mission_overlay/song_slots_cues.h"
#include "mission_overlay/slot_action_dispatch.h"
#include "mission_overlay/dat_event_triggers.h"

void fireTankDroidWeaponA(s32, s32);
void fireTankDroidWeaponB(s32, s32);
extern s32 gMissionDifficulty;

typedef struct { u8 pad0[0x30]; void *mesh; u8 *tmpl; void *obj; u8 pad3C[0xB7]; u8 state; f32 turnSpeed; f32 recoilTimer; s32 recoilOffset; } TankDroidState;
typedef struct { u8 pad0[4]; TankDroidState *droid; } TankDroidOwner;

void initTankDroidObject(struct D_80130BB8_type *self, void *unused1, struct UnkObjectSpawnData *unused2) {
    void *selfPtr = self;
    TankDroidState *droid = ((TankDroidOwner *)selfPtr)->droid;
    u8 *tmpl;
    u8 *tmplByDifficulty;

    droid->state = 0;
    droid->recoilTimer = 1.0f;
    tmpl = droid->tmpl;
    droid->recoilOffset = 0;
    droid->turnSpeed = *(f32 *)(gMissionDifficulty * 4 + (s32)droid->tmpl + 0xB8);
    setNpcHealth(droid->obj, droid->tmpl + 0x6C, droid->tmpl);
    tmplByDifficulty = (u8 *)(gMissionDifficulty * 4 + (s32)droid->tmpl);
    initActorTargeting((struct UnkActorMotion *)droid->obj, *(f32 *)(tmplByDifficulty + 0xB0), *(f32 *)(tmplByDifficulty + 0xB4), *(f32 *)(tmplByDifficulty + 0xBC), *(f32 *)(tmplByDifficulty + 0xC0));
    initActorGun((u8 *)droid->obj, *(f32 *)(tmpl + 0xC4), *(f32 *)(tmpl + 0xC8), *(f32 *)(tmpl + 0xCC), *(f32 *)(tmpl + 0xD0), fireTankDroidWeaponA, 0, 10.0f, 15.0f, 0);
    initActorGun((u8 *)droid->obj, *(f32 *)(tmpl + 0xC4), *(f32 *)(tmpl + 0xC8), *(f32 *)(tmpl + 0xCC), *(f32 *)(tmpl + 0xD0), fireTankDroidWeaponB, 1, 10.0f, 15.0f, 0);
    setObjectDetailLevel(droid->obj, *(s32 *)(droid->tmpl + 0xA0));
}

typedef struct { f32 m[12]; } TickMtx;
struct Unk3DAudioNode;
struct Unk3DVecCopy;
extern u8 gTankDroidShotScaleA[];
extern u8 gTankDroidShotScaleB[];

s32 fireTankDroidWeapon(s32 self, s32 unused, s32 weapon) {
    TickMtx muzzle;
    struct { s16 h58; u8 pad5A[0x16]; f32 f70; s8 b74; } cueMsg;
    f32 progress;
    f32 value;
    u8 fired;
    u8 *npc = *(u8 **)(self + 4);

    if (weapon == 0) {
        computeAttachPointTransform(*(void **)(npc + 0x30), "a", 0, &muzzle, 0, 0);
        fired = checkGunLineOfFire(*(void **)(npc + 0x38), &muzzle, 0, &progress);
        if (fired == 1) {
            value = ((f32 *)(*(u8 **)(npc + 0x34) + 0xC0))[gMissionDifficulty];
            value = (value + 10.0f) * 0.25f;
            cueMsg.b74 = 0;
            cueMsg.f70 = value;
            if (value > 50.0f) {
                cueMsg.f70 = 50.0f;
            }
            cueMsg.h58 = 2;
            *(s32 *)(npc + 0xF8) = 0;
            slotDispatcherIter(triggerCueWithSlotEffect(*(void **)(npc + 0x38), 2, &muzzle, gTankDroidShotScaleA, fired, 10.0f, progress), 0xA, (s16 *)&cueMsg);
            play3DSoundEvent(0, (struct Unk3DVecCopy *)npc, (struct Unk3DVecCopy *)(npc + 0x24), 10.0f, 0.3f, 0, 0xD, 0x7D, 0x28);
        }
    } else {
        computeAttachPointTransform(*(void **)(npc + 0x30), "b", 0, &muzzle, 0, 0);
        value = ((f32 *)(*(u8 **)(npc + 0x34) + 0xD4))[gMissionDifficulty];
        if (value != 0.0f) {
            resolveNpcAttachmentPos(*(void **)(npc + 0x38), &muzzle, 10.0f, value);
        }
        fired = checkGunLineOfFire(*(void **)(npc + 0x38), &muzzle, 1, &progress);
        if (fired == 1) {
            triggerCueWithSlotEffect(*(void **)(npc + 0x38), 2, &muzzle, gTankDroidShotScaleB, fired, 10.0f, progress);
            play3DSoundEvent(0, (struct Unk3DVecCopy *)npc, (struct Unk3DVecCopy *)(npc + 0x24), 10.0f, 0.1f, 0, 0x1D, 0x78, 0x28);
        }
    }
    return 0;
}

typedef struct { f32 x, y, z; } AimV3;
typedef union { AimV3 v; f32 w[4]; } AimV4;
extern AimV3 gTankDroidForwardAxis;

void npcTankDroidComputeAimMotion(u8 *npc, f32 dt) {
    f32 frameMtx[12];
    f32 invMtx[12];
    AimV3 toTarget;
    AimV3 dir;
    f32 meshBuf[12];
    f32 *targetPos;
    f32 angle;
    f32 pitch;
    f32 maxStep;
    u8 hasTarget;
    s32 los;

    hasTarget = isPendingChildNpcActive(*(struct UnkPendingChildHolder **)(npc + 0x38));
    if (hasTarget == 1 && (los = computeActorAnchorDeltaAfterLOS(*(struct UnkLosActor **)(npc + 0x38))) == hasTarget) {
        targetPos = getObjectMeshTransformOrLocal(*(void **)(npc + 0x38), meshBuf);
        buildMat34FromFrame(frameMtx, npc, 1.0f);
        mat3x3InverseInto(invMtx, frameMtx);
        transformVec3ByMat34(invMtx, targetPos, &dir);
        dir.y -= *(f32 *)(npc + 0x5C);
        vec3NormalizeInto(&toTarget, &dir);
        buildRotationMatrixX(frameMtx, *(f32 *)(npc + 0x58));
        rotateMat34Y((f32 (*)[3])frameMtx, *(f32 *)(npc + 0x54));
        transformVec3ByMat34(frameMtx, &gTankDroidForwardAxis, &dir);
        angle = acosfApprox(vec3Dot(&dir, &toTarget)) * 57.29578f;
        if (angle > 0.001f) {
            AimV3 axis;
            f32 q[4];
            /* Matching artifact: c is padded to four words (stack layout); only x, y, z are used. */
            AimV4 c;
            AimV4 a;
            AimV4 b;
            if (angle > 10.0f && npc[0xF0] == 0) {
                npc[0xF0] = los; /* los == 1 here; reusing it is a matching artifact */
                play3DSoundEventVariant(npc + 0x68, npc, npc + 0x24, 8.0f, 0.1f, 7, 0x4A, los, 0x6E, 0x28);
            }
            maxStep = *(f32 *)(npc + 0xF4) * (dt * 30.0f);
            if (maxStep < angle) {
                angle = maxStep;
            }
            vec3Cross(&axis, &dir, &toTarget);
            normalize_vector((f32 *)&axis);
            quatFromAxisAngle(q, &axis, angle);
            rotateVec3ByQuat(q, &dir, &toTarget);
            axis.x = toTarget.x;
            axis.y = 0.0f;
            axis.z = toTarget.z;
            angle = acosfApprox(vec3Dot(&gTankDroidForwardAxis, &axis) / (vec3Length(&gTankDroidForwardAxis) * vec3Length(&axis))) * 57.29578f;
            a.v = gTankDroidForwardAxis;
            a.v.y = 0.0f;
            b.v = axis;
            b.v.y = 0.0f;
            vec3Cross(&c, &a, &b);
            if (!(c.v.y >= 0.0f)) {
                angle = -angle;
            }
            buildRotationMatrixY(frameMtx, -angle);
            transformVec3ByMat34(frameMtx, &toTarget, &axis);
            axis.x = 0.0f;
            *(f32 *)(npc + 0x54) = angle;
            pitch = acosfApprox(vec3Dot(&gTankDroidForwardAxis, &axis) / (vec3Length(&gTankDroidForwardAxis) * vec3Length(&axis))) * 57.29578f;
            if (!(axis.y <= 0.0f)) {
                pitch = -pitch;
            }
            *(f32 *)(npc + 0x58) = pitch;
            if (pitch > 35.0f) {
                *(f32 *)(npc + 0x58) = 35.0f;
            } else if (pitch < -10.0f) {
                *(f32 *)(npc + 0x58) = -10.0f;
            }
        } else if (npc[0xF0] == los) {
            npc[0xF0] = 0;
            factor5RemoveListNode(npc + 0x68);
        }
    } else {
        f32 mtx[12];
        AimV3 turned;
        AimV3 curDir;

        buildRotationMatrixX(mtx, *(f32 *)(npc + 0x58));
        rotateMat34Y((f32 (*)[3])mtx, *(f32 *)(npc + 0x54));
        transformVec3ByMat34(mtx, &gTankDroidForwardAxis, &curDir);
        angle = acosfApprox(vec3Dot(&gTankDroidForwardAxis, &curDir)) * 57.29578f;
        if (angle > 0.001f) {
            AimV3 axis;
            f32 q[4];
            AimV3 c;
            AimV3 a;
            AimV3 b;
            if (angle > 10.0f && npc[0xF0] == 0) {
                npc[0xF0] = 1;
                play3DSoundEventVariant(npc + 0x68, npc, npc + 0x24, 8.0f, 0.1f, 7, 0x4A, 1, 0x6E, 0x28);
            }
            maxStep = *(f32 *)(npc + 0xF4) * (dt * 30.0f);
            if (maxStep < angle) {
                angle = maxStep;
            }
            vec3Cross(&axis, &curDir, &gTankDroidForwardAxis);
            normalize_vector((f32 *)&axis);
            quatFromAxisAngle(q, &axis, angle);
            rotateVec3ByQuat(q, &curDir, &turned);
            axis.x = turned.x;
            axis.y = 0.0f;
            axis.z = turned.z;
            angle = acosfApprox(vec3Dot(&gTankDroidForwardAxis, &axis) / (vec3Length(&gTankDroidForwardAxis) * vec3Length(&axis))) * 57.29578f;
            a = gTankDroidForwardAxis;
            a.y = 0.0f;
            b = axis;
            b.y = 0.0f;
            vec3Cross(&c, &a, &b);
            if (!(c.y >= 0.0f)) {
                angle = -angle;
            }
            buildRotationMatrixY(mtx, -angle);
            transformVec3ByMat34(mtx, &turned, &axis);
            axis.x = 0.0f;
            *(f32 *)(npc + 0x54) = angle;
            pitch = acosfApprox(vec3Dot(&gTankDroidForwardAxis, &axis) / (vec3Length(&gTankDroidForwardAxis) * vec3Length(&axis))) * 57.29578f;
            if (!(axis.y <= 0.0f)) {
                pitch = -pitch;
            }
            *(f32 *)(npc + 0x58) = pitch;
            return;
        }
        if (npc[0xF0] == 1) {
            npc[0xF0] = 0;
            factor5RemoveListNode(npc + 0x68);
        }
    }
}

typedef struct {
    u8 pad0[0x4C];
    u32 flags;
    f32 pivotX, pivotY, pivotZ;
    f32 scaleX, scaleY, scaleZ;
    u8 quat[0x10];
    f32 offsetX, offsetY, offsetZ;
} TankDroidBone;

extern u8 gCinematicActive;
extern u8 gTankDroidLodDistances[];
void setFrameFromEulerAngles(f32 (*)[3], f32, f32, f32);

static inline f32 fabsfAsm(f32 x) { f32 r; __asm__ volatile("abs.s %0,%1" : "=f"(r) : "f"(x)); return r; }

/* Matching artifact: these pass-through inlines make each call rebuild the matrix address instead of
   keeping it in a saved register. */
static __inline__ void tankDroidRotateX(f32 *m, f32 a) {
    buildRotationMatrixX(m, a);
}

static __inline__ void tankDroidRotateY(f32 *m, f32 a) {
    rotateMat34Y((f32 (*)[3])m, a);
}

static __inline__ void tankDroidTransform(f32 *m, void *a, void *b) {
    transformVec3ByMat34(m, a, b);
}

s32 npcTankDroidUpdate(u8 *self, u16 action, u8 *data) {
    u8 *droid = *(u8 **)(self + 4);
    /* Matching artifact: the union gives the two cases the same stack slots. */
    union {
        struct {
            TickMtx save;
            f32 m[12];
        } a;
        struct {
            f32 p[4];
            f32 v[4];
        } b;
    } scratch;
    f32 dt;

    switch (action) {
    case 1:
        {
        u8 *rec = data;
        f32 invSize;
        *(u8 **)(droid + 0x34) = data;
        *(void **)(droid + 0x30) = instantiateHobObjectByName("tankdroid");
        *(u8 **)(*(u8 **)(droid + 0x30) + 4) = gTankDroidLodDistances;
        *(f32 *)(droid + 0) = *(f32 *)(data + 0x10);
        *(f32 *)(droid + 4) = *(f32 *)(data + 0x14);
        *(f32 *)(droid + 8) = *(f32 *)(data + 0x18);
        setFrameFromEulerAngles((f32 (*)[3])droid, *(f32 *)(data + 0x1C), *(f32 *)(data + 0x20), *(f32 *)(data + 0x24));
        *(f32 *)(droid + 0x24) = *(f32 *)(droid + 0x28) = *(f32 *)(droid + 0x2C) = 0.0f;
        invSize = 1.0f / *(f32 *)(**(u8 ***)(droid + 0x30) + 0x34);
        *(f32 *)(droid + 0x50) = invSize * *(f32 *)(data + 0x28);
        buildScaleMat34(*(u8 **)(droid + 0x30) + 0x28, invSize * *(f32 *)(data + 0x28), invSize * *(f32 *)(data + 0x2C), invSize * *(f32 *)(data + 0x30));
        rotateMat34X((f32 (*)[3])(*(u8 **)(droid + 0x30) + 0x28), *(f32 *)(data + 0x1C));
        rotateMat34Y((f32 (*)[3])(*(u8 **)(droid + 0x30) + 0x28), *(f32 *)(data + 0x20));
        rotateMat34Z((f32 (*)[3])(*(u8 **)(droid + 0x30) + 0x28), *(f32 *)(data + 0x24));
        translateMat34(*(u8 **)(droid + 0x30) + 0x28, *(f32 *)(droid + 0), *(f32 *)(droid + 4), *(f32 *)(droid + 8));
        *(u8 **)(self + 8) = droid;
        *(void **)(self + 0xC) = *(void **)(droid + 0x30);
        {
            u8 *heads = (u8 *)gNpcCategoryHeads;
            s32 headOffset;
            *(u16 *)(droid + 0x60) = linkNpcIntoChain(*(u16 *)(heads + 0x1C), self);
            headOffset = 0x2C;
            if (*(s32 *)(data + 0xA0) == 1) {
                headOffset = 0x2E;
            }
            *(u16 *)(droid + 0x62) = linkNpcIntoChain(*(u16 *)(headOffset + heads), self);
            *(f32 *)(droid + 0x5C) = (*(f32 *)(droid + 0x50) / 0.075f) * -0.54f;
            *(void **)(droid + 0x3C) = findMeshInstanceNodeByName(*(void **)(droid + 0x30), "toptrns", (s32 *)(droid + 0x44));
            *(void **)(droid + 0x40) = findMeshInstanceNodeByName(*(void **)(droid + 0x30), "barreltr", (s32 *)(droid + 0x48));
            headOffset = 0x12;
            if (*(s32 *)(data + 0xA0) == 1) {
                headOffset = 0xE;
            }
            *(u16 *)(droid + 0x64) = linkNpcIntoChain(*(u16 *)(headOffset + heads), self);
            if (*(s32 *)(data + 0xA4) != 0) {
                headOffset = 0x18;
                if (*(s32 *)(data + 0xA0) == 1) {
                    headOffset = 0x1A;
                }
                *(u16 *)(droid + 0x66) = linkNpcIntoChain(*(u16 *)(headOffset + heads), self);
            } else {
                *(u16 *)(droid + 0x66) = 0xFFFF;
            }
        }
        *(f32 *)(droid + 0x4C) = *(f32 *)(**(u8 ***)(droid + 0x30) + 0x44) * *(f32 *)(droid + 0x50);
        *(f32 *)(droid + 0x54) = 0.0f;
        *(f32 *)(droid + 0x58) = 0.0f;
        droid[0xF2] = 0;
        droid[0xF0] = 0;
        droid[0xF1] = 0;
        createAndInitObject(droid + 0x38, 0, self, initTankDroidObject, 0);
        {
            char *name = (char *)(*(s32 *)(rec + 0x8C) + (s32)rec);
            if (*name != '-') {
                void *item = getLevelDatItemByName(name);
                initActorAsType1((struct UnkType1Actor *)*(void **)(droid + 0x38), (struct UnkType1Src *)item, ((f32 *)(*(u8 **)(droid + 0x34) + 0x90))[gMissionDifficulty], 0.0f, 0.0f, 0.0f, 0.0f);
                updateActorFlags(*(void **)(droid + 0x38), 7, 0);
                droid[0xF1] = 1;
                play3DSoundEventVariant(droid + 0xAC, droid, droid + 0x24, 12.0f, 0.5f, 0xF, 0x3B, 1, 0x78, 0);
            }
        }
        }
        return 1;
    case 2:
        if (droid[0xF0] == 1) {
            droid[0xF0] = 0;
            factor5RemoveListNode(droid + 0x68);
        }
        if (droid[0xF1] == 1) {
            droid[0xF1] = 0;
            factor5RemoveListNode(droid + 0xAC);
        }
        initActorRenderDescriptorIfUninit(*(void **)(droid + 0x38), getNpcCurrentHealth(*(void **)(droid + 0x38)) < 1, *(void **)(droid + 0x34), 0, *(u8 **)(droid + 0x34) + 0x70);
        clearPendingAndDestroyChildNpc(droid + 0x38);
        releaseMeshInstance(*(void **)(droid + 0x30));
        return 1;
    case 3:
        dt = *(f32 *)data;
        {
        f32 recoilStep = dt * 4.0f;
        if (*(f32 *)(droid + 0xF8) < 1.0f) {
            *(f32 *)(droid + 0xF8) += recoilStep;
            if (*(f32 *)(droid + 0xF8) > 1.0f) {
                *(f32 *)(droid + 0xF8) = 1.0f;
                *(f32 *)(droid + 0xFC) = 0.0f;
            } else if (*(f32 *)(droid + 0xF8) < 0.2f) {
                *(f32 *)(droid + 0xFC) = *(f32 *)(droid + 0xF8) * 5.0f;
            } else {
                *(f32 *)(droid + 0xFC) = 1.0f - (*(f32 *)(droid + 0xF8) - 0.2f) * 1.25f;
            }
        }
        }
        switch (droid[0xF3]) {
        case 0:
            droid[0xF3] = 1;
        case 1:
            checkDatTriggerZoneCrossings(droid, dt, *(u8 **)(droid + 0x34) + 0x34);
            dispatchEffectByActorType(*(void **)(droid + 0x38), dt);
            if (updateActorTargetSelection((struct UnkLosActor *)*(void **)(droid + 0x38), *(s32 *)(*(u8 **)(droid + 0x34) + 0xA8), *(s32 *)(*(u8 **)(droid + 0x34) + 0xAC), dt) != 0) {
                droid[0xF3] = 1;
            }
            npcTankDroidComputeAimMotion(droid, dt);
            if (isPendingChildNpcActive(*(struct UnkPendingChildHolder **)(droid + 0x38)) == 1) {
                scratch.a.save = *(TickMtx *)droid;
                tankDroidRotateX(scratch.a.m, *(f32 *)(droid + 0x58));
                tankDroidRotateY(scratch.a.m, *(f32 *)(droid + 0x54));
                tankDroidTransform(scratch.a.m, &scratch.a.save.m[3], droid + 0xC);
                tankDroidTransform(scratch.a.m, &scratch.a.save.m[6], droid + 0x18);
                if (validateActorTargetLOS(*(struct UnkLosActor **)(droid + 0x38)) == 1) {
                    tickActorGun((u8 *)*(void **)(droid + 0x38), dt, 0.0f, 0);
                }
                if (evaluateTargetTrackingVisibility(*(struct UnkLosActor **)(droid + 0x38), 80.0f, ((f32 *)(*(u8 **)(droid + 0x34) + 0xD4))[gMissionDifficulty]) == 1) {
                    tickActorGun((u8 *)*(void **)(droid + 0x38), dt, 0.0f, 1);
                }
                *(TickMtx *)droid = scratch.a.save;
            }
            break;
        case 2:
            {
            s32 i;
            s32 debrisCount;
            debrisCount = (s16)((s16)rand() % 2) + 3;
            for (i = 0; i < debrisCount; i++) {
                f32 a, b;
                randomDirectionInCone(scratch.b.p, scratch.b.v, *(f32 *)(droid + 0x4C) * 0.5f, 0x5A, 0, 0);
                scratch.b.p[0] += *(f32 *)(droid + 0);
                scratch.b.p[1] += *(f32 *)(droid + 4);
                scratch.b.p[2] += *(f32 *)(droid + 8);
                scaleVec3ByRandomRange(scratch.b.v, 3.0f, 4.0f);
                a = fabsfAsm(((f32)((s16)rand() & 0x7F) - 64.0f) / 12.8f) + 27.0f;
                b = fabsfAsm(((f32)((s16)rand() & 0x7F) - 64.0f) / 91.42857f) + 0.6f;
                spawnDebris1Npc(scratch.b.p, scratch.b.v, a, b, fabsfAsm(((f32)((s16)rand() & 0x7F) - 64.0f) / 320.0f) + 0.2f);
            }
            spawnDestructionEffectBurst(droid, 0xFFFF, 1.0f, 0.7f, 1.2f, 0.5f);
            spawnStaticShadowNpc(droid, *(f32 *)(droid + 0x50) * 8.0f, *(f32 *)(droid + 0x50) * 10.0f, 0xC);
            spawnExplosionSprite(droid, *(f32 *)(droid + 0x4C) * 5.0f);
            spawnTerrainPointLight(droid);
            play3DSoundEvent(0, (struct Unk3DVecCopy *)droid, (struct Unk3DVecCopy *)(droid + 0x24), 24.0f, 0.7f, 0, 0x21, 0x7D, 0x50);
            }
            destroyNpcSlotByIndex(*(u16 *)(self + 0x16));
            return 1;
        }
        if (isNpcWithinActiveReferenceRange((f32 *)droid) == 0) {
            if (++*(s8 *)(droid + 0xF2) >= 0x15) {
                destroyNpcSlotByIndex(*(u16 *)(self + 0x16));
                return 1;
            }
        } else {
            droid[0xF2] = 0;
        }
        destroyObjectOwnedNpcSlot(*(void **)(droid + 0x38));
        return 1;
    case 4:
        {
        u8 *bone;
        u8 *nodeMtx;
        bone = *(u8 **)(droid + 0x44);
        nodeMtx = *(u8 **)(droid + 0x3C) + 0x1C;
        setMat34Identity(nodeMtx);
        if (((TankDroidBone *)bone)->flags & 1) {
            translateMat34(nodeMtx, -((TankDroidBone *)bone)->pivotX, -((TankDroidBone *)bone)->pivotY, -((TankDroidBone *)bone)->pivotZ);
        }
        if (((TankDroidBone *)bone)->flags & 2) {
            applyScaleToMat3x4((f32 (*)[3])nodeMtx, ((TankDroidBone *)bone)->scaleX, ((TankDroidBone *)bone)->scaleY, ((TankDroidBone *)bone)->scaleZ);
        }
        if (((TankDroidBone *)bone)->flags & 4) {
            rotateMat34ByQuat(nodeMtx, ((TankDroidBone *)bone)->quat);
        }
        rotateMat34Y((f32 (*)[3])nodeMtx, *(f32 *)(droid + 0x54));
        {
        u32 boneFlags = ((TankDroidBone *)bone)->flags;
        if ((boneFlags & 9) == 9) {
            translateMat34(nodeMtx, ((TankDroidBone *)bone)->offsetX + ((TankDroidBone *)bone)->pivotX, ((TankDroidBone *)bone)->offsetY + ((TankDroidBone *)bone)->pivotY, ((TankDroidBone *)bone)->offsetZ + ((TankDroidBone *)bone)->pivotZ);
        } else if ((boneFlags & 9) == 8) {
            translateMat34(nodeMtx, ((TankDroidBone *)bone)->offsetX, ((TankDroidBone *)bone)->offsetY, ((TankDroidBone *)bone)->offsetZ);
        } else if (boneFlags & 1) {
            translateMat34(nodeMtx, ((TankDroidBone *)bone)->pivotX, ((TankDroidBone *)bone)->pivotY, ((TankDroidBone *)bone)->pivotZ);
        }
        }
        bone = *(u8 **)(droid + 0x48);
        nodeMtx = *(u8 **)(droid + 0x40) + 0x1C;
        setMat34Identity(nodeMtx);
        if (((TankDroidBone *)bone)->flags & 1) {
            translateMat34(nodeMtx, -((TankDroidBone *)bone)->pivotX, -((TankDroidBone *)bone)->pivotY, -((TankDroidBone *)bone)->pivotZ);
        }
        if (((TankDroidBone *)bone)->flags & 2) {
            applyScaleToMat3x4((f32 (*)[3])nodeMtx, ((TankDroidBone *)bone)->scaleX, ((TankDroidBone *)bone)->scaleY, ((TankDroidBone *)bone)->scaleZ);
        }
        if (((TankDroidBone *)bone)->flags & 4) {
            rotateMat34ByQuat(nodeMtx, ((TankDroidBone *)bone)->quat);
        }
        translateMat34(nodeMtx, 0.0f, 0.0f, -*(f32 *)(droid + 0xFC) * 1.2f);
        rotateMat34X((f32 (*)[3])nodeMtx, *(f32 *)(droid + 0x58));
        {
        u32 boneFlags = ((TankDroidBone *)bone)->flags;
        if ((boneFlags & 9) == 9) {
            translateMat34(nodeMtx, ((TankDroidBone *)bone)->offsetX + ((TankDroidBone *)bone)->pivotX, ((TankDroidBone *)bone)->offsetY + ((TankDroidBone *)bone)->pivotY, ((TankDroidBone *)bone)->offsetZ + ((TankDroidBone *)bone)->pivotZ);
        } else if ((boneFlags & 9) == 8) {
            translateMat34(nodeMtx, ((TankDroidBone *)bone)->offsetX, ((TankDroidBone *)bone)->offsetY, ((TankDroidBone *)bone)->offsetZ);
        } else if (boneFlags & 1) {
            translateMat34(nodeMtx, ((TankDroidBone *)bone)->pivotX, ((TankDroidBone *)bone)->pivotY, ((TankDroidBone *)bone)->pivotZ);
        }
        }
        if (droid[0xF0] != 0) {
            updateActive3DAudioSource(droid + 0x68, droid, droid + 0x24, 0x64);
        }
        buildMat34FromFrame(*(u8 **)(droid + 0x30) + 0x28, droid, *(f32 *)(droid + 0x50));
        submitMeshInstanceIfVisible(((struct NpcRenderMsg *)data)->ctx, *(void **)(droid + 0x30), droid, *(f32 *)(droid + 0x4C));
        }
        return 1;
    case 5:
        {
        u8 *hitMsg = data;
        if (getNpcCurrentHealth(*(void **)(droid + 0x38)) > 0) {
            extrapolateNpcPositionForCurrentMode(data);
            play3DSoundEvent(0, (struct Unk3DVecCopy *)droid, (struct Unk3DVecCopy *)(droid + 0x24), 24.0f, 0.5f, 0, 0x2A, 0x7D, 0x50);
            if (getObjectDetailLevel(*(void **)(droid + 0x38)) == 1 && gCinematicActive == 0) {
                func_mission_overlay_800EFD6C(0x1F4);
            }
            if (dealDamageToNpc((struct UnkNpcHealth *)*(void **)(droid + 0x38), *(u16 *)(hitMsg + 6)) <= 0) {
                droid[0xF3] = 2;
                unregisterAndFreeNpcSlot(*(u16 *)(droid + 0x60), self);
                unregisterAndFreeNpcSlot(*(u16 *)(droid + 0x62), self);
                unregisterAndFreeNpcSlot(*(u16 *)(droid + 0x64), self);
                if (*(u16 *)(droid + 0x66) != 0xFFFF) {
                    unregisterAndFreeNpcSlot(*(u16 *)(droid + 0x66), self);
                }
                linkNpcIntoChain(gNpcCategoryHeads[10], self);
                {
                    u8 *r = *(u8 **)(droid + 0x34);
                    datItemSetObjectiveBooleanCount(*(s32 *)(r + 0x78), *(s32 *)(r + 0x7C), *(s32 *)(r + 0x70), *(s32 *)(r + 0x74), *(s32 *)(r + 0x80), *(s32 *)(*(u8 **)(droid + 0x34) + 0x84));
                }
                tallyMidDetailObject(self);
                clearPendingChildNpc(*(void **)(droid + 0x38));
                setObjectFlagBit4(self);
                if (droid[0xF0] == 1) {
                    droid[0xF0] = 0;
                    factor5RemoveListNode(droid + 0x68);
                }
                if (droid[0xF1] == 1) {
                    droid[0xF1] = 0;
                    factor5RemoveListNode(droid + 0xAC);
                }
            }
        }
        if (*(u16 *)hitMsg != 0xFFFF) {
            destroyNpcSlotByIndex(*(u16 *)hitMsg);
        }
        return 1;
        }
    case 9:
        {
        u8 *setMsg = data;
        switch (data[0x18]) {
        case 1:
            setType1ActorParams((struct UnkType1Actor *)*(void **)(droid + 0x38), *(f32 *)data, data[9], data[0xA], data[8], *(s32 *)(data + 4));
            return 1;
        case 2:
        case 3:
            break;
        case 8:
            if (getNpcCurrentHealth(*(void **)(droid + 0x38)) > 0) {
                u8 *heads;
                s32 headOffset;
                unregisterAndFreeNpcSlot(*(u16 *)(droid + 0x62), self);
                heads = (u8 *)gNpcCategoryHeads;
                headOffset = 0x2C;
                if (*(s32 *)data == 1) {
                    headOffset = 0x2E;
                }
                *(u16 *)(droid + 0x62) = linkNpcIntoChain(*(u16 *)(headOffset + heads), self);
                unregisterAndFreeNpcSlot(*(u16 *)(droid + 0x64), self);
                headOffset = 0x12;
                if (*(s32 *)data == 1) {
                    headOffset = 0xE;
                }
                *(u16 *)(droid + 0x64) = linkNpcIntoChain(*(u16 *)(headOffset + heads), self);
                if (*(u16 *)(droid + 0x66) != 0xFFFF) {
                    unregisterAndFreeNpcSlot(*(u16 *)(droid + 0x66), self);
                    if (*(s32 *)(*(u8 **)(droid + 0x34) + 0xA4) != 0) {
                        headOffset = 0x18;
                        if (*(s32 *)data == 1) {
                            headOffset = 0x1A;
                        }
                        *(u16 *)(droid + 0x66) = linkNpcIntoChain(*(u16 *)(headOffset + heads), self);
                    }
                }
                setObjectDetailLevel(*(void **)(droid + 0x38), *(s32 *)setMsg);
            }
            return 1;
        }
        }
        break;
    case 7:
        dispatchSlotAction5IfActive(self, data);
        break;
    }
    return 1;
}

void fireTankDroidWeaponA(s32 self, s32 unused) {
    fireTankDroidWeapon(self, unused, 0);
}

void fireTankDroidWeaponB(s32 self, s32 unused) {
    fireTankDroidWeapon(self, unused, 1);
}
