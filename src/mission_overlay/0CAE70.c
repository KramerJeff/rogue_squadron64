#include "common.h"
#include "PR/ultratypes.h"
#include "mission_overlay/0F09E0.h"
#include "main/47220.h"

extern s32 rand(void);
extern void setNpcHealth(s32, void *, void *);
extern void setObjectDetailLevel(s32, s32);
extern s32 D_main_bss_80137CE4;

typedef struct {
    f32 x, y, z;
} ProbeVec3;

/* Probe droid actor state, allocated with rs_malloc(0x11C) in npcProbeDriod. */
typedef struct {
    ProbeVec3 pos;      /* 0x00 */
    f32 fwd[3];         /* 0x0C */
    f32 up[3];          /* 0x18 */
    ProbeVec3 vel;      /* 0x24 */
    u8 *mesh;           /* 0x30 */
    u8 *rec;            /* 0x34, level dat item */
    s32 obj;            /* 0x38 */
    void *ctx;          /* 0x3C */
    f32 scale;          /* 0x40 */
    f32 radius;         /* 0x44 */
    f32 hopHeight;      /* 0x48 */
    f32 hopStep;        /* 0x4C */
    f32 hopRate;        /* 0x50 */
    f32 timer;          /* 0x54 */
    f32 delay;          /* 0x58 */
    ProbeVec3 home;     /* 0x5C */
    f32 range;          /* 0x68 */
    f32 target[3];      /* 0x6C */
    f32 speedScale;     /* 0x78 */
    f32 axis[3];        /* 0x7C */
    f32 spin;           /* 0x88 */
    u16 slot8C;         /* 0x8C */
    u16 slot8E;         /* 0x8E */
    u16 slot90;         /* 0x90 */
    u16 slot92;         /* 0x92 */
    s32 outCount;       /* 0x94 */
    u8 audio[0x44];     /* 0x98 */
    f32 soundTimer;     /* 0xDC */
    u8 audioOn;         /* 0xE0 */
    u8 deathKind;       /* 0xE1 */
    s16 state;          /* 0xE2 */
    u8 tree[0x38];      /* 0xE4 */
} Probe;

typedef struct {
    ProbeVec3 pos;
    ProbeVec3 fwd;
    ProbeVec3 up;
    ProbeVec3 unused;
} ProbeFrame;

static inline f32 fabsfAsm(f32 x) { f32 r; __asm__ volatile("abs.s %0,%1" : "=f"(r) : "f"(x)); return r; }

s32 spawnProbeDroidGroundImpactEffect(void *arg0);

void initNpcActorVariant(void *arg0) {
    Probe *probe = *(Probe **)((u8 *)arg0 + 4);
    u8 *rec;

    probe->state = 0;
    probe->timer = 0.0f;
    probe->delay = fabsfAsm(((f32)(rand() & 0x7F) - 64.0f) * 0.03125f) + 1.0f;
    rec = probe->rec;
    setNpcHealth(probe->obj, rec + 0x6C, rec);
    initActorMotionParams((struct UnkActorMotion *)probe->obj, *(f32 *)(rec + D_main_bss_80137CE4 * 4 + 0xA0), *(f32 *)(rec + D_main_bss_80137CE4 * 4 + 0xA4), *(f32 *)(rec + D_main_bss_80137CE4 * 4 + 0xA8), *(f32 *)(rec + D_main_bss_80137CE4 * 4 + 0xAC));
    setObjectDetailLevel(probe->obj, *(s32 *)(rec + 0x90));
    initObjectAnimSubstruct((u8 *)probe->obj, *(f32 *)(rec + 0xB0), *(f32 *)(rec + 0xB4), *(f32 *)(rec + 0xB8), *(f32 *)(rec + 0xBC), spawnProbeDroidGroundImpactEffect, 0, 10.0f, 15.0f, *(f32 *)(rec + D_main_bss_80137CE4 * 4 + 0xC0));
    setEffectIntensity((struct UnkEffectIntensity *)probe->obj, *(f32 *)(rec + 0xC4));
}

extern f32 *getObjectMeshTransformOrLocal(s32, u8 *);
extern void vec3Cross(f32 *, f32 *, f32 *);
f32 normalize_vector(f32 *);
extern void generatePerpEmitDirectionWithJitter(s32, void *, s32);
extern u8 tickProgressChannel(s32, void *, s32, f32 *);
extern void triggerCueWithSlotEffect(s32, s32, void *, void *, s32, f32, f32);
struct Unk3DAudioNode;
struct Unk3DVecCopy;
s32 play3DSoundEvent(struct Unk3DAudioNode *, struct Unk3DVecCopy *, struct Unk3DVecCopy *, f32, f32, s32, u16, u8, u8);

s32 spawnProbeDroidGroundImpactEffect(void *arg0) {
    f32 up[3] = { 0.0f, 1.0f, 0.0f };
    f32 dir[3];
    f32 side[3];
    u8 mtx[0x30];
    ProbeFrame frame;
    f32 spB8;
    f32 *m;
    Probe *probe;
    s32 r;

    probe = *(Probe **)((u8 *)arg0 + 4);
    m = getObjectMeshTransformOrLocal(probe->obj, mtx);
    dir[0] = m[0] - probe->pos.x;
    dir[1] = m[1] - probe->pos.y;
    dir[2] = m[2] - probe->pos.z;
    vec3Cross(side, up, dir);
    vec3Cross(up, dir, side);
    normalize_vector(up);
    normalize_vector(side);
    normalize_vector(dir);
    frame.fwd = *(ProbeVec3 *)dir;
    frame.up = *(ProbeVec3 *)up;
    frame.pos = probe->pos;
    generatePerpEmitDirectionWithJitter(probe->obj, &frame, 0);
    r = tickProgressChannel(probe->obj, &frame, 0, &spB8);
    if (r == 1) {
        triggerCueWithSlotEffect(probe->obj, 3, &frame, 0, r, 10.0f, spB8);
        play3DSoundEvent(0, (struct Unk3DVecCopy *)probe, (struct Unk3DVecCopy *)&probe->vel, 20.0f, 0.5f, 0, 0x1D, 0x73, 0);
    }
    return 0;
}

extern f32 vec3Length(f32 *);

void initProbeDroidScatterLaunch(Probe *arg0) {
    f32 sp10[3];
    f32 len;
    f32 r;

    if (arg0->range > 0.0f) {
        sp10[0] = ((f32)(rand() & 0x7F) - 64.0f) / (64.0f / arg0->range);
        sp10[1] = ((f32)(rand() & 0x7F) - 64.0f) / (64.0f / arg0->range);
        sp10[2] = ((f32)(rand() & 0x7F) - 64.0f) / (64.0f / arg0->range);
        len = vec3Length(sp10);
        if ((arg0->range - arg0->radius) < len) {
            normalize_vector(sp10);
            sp10[0] *= arg0->range - arg0->radius;
            sp10[1] *= arg0->range - arg0->radius;
            sp10[2] *= arg0->range - arg0->radius;
        }
        arg0->target[0] = arg0->home.x + sp10[0];
        arg0->target[1] = arg0->home.y + sp10[1];
        arg0->target[2] = arg0->home.z + sp10[2];
    } else {
        arg0->target[0] = arg0->pos.x;
        arg0->target[1] = arg0->pos.y;
        arg0->target[2] = arg0->pos.z;
    }
    r = fabsfAsm(((f32)(rand() & 0x7F) - 64.0f) * 0.0078125f) + 0.25f;
    arg0->state = 1;
    arg0->speedScale = r;
}

extern f32 vec3Dot(f32 *, f32 *);
extern void vec3NormalizeInto(f32 *, f32 *);
extern f32 sinfApprox(f32);
extern void quatFromAxisAngle(f32 *, f32 *, f32);
extern void rotateVec3ByQuat(f32 *, f32 *, f32 *);
extern void orthonormalizeFrame(void *);
extern u8 spawnNpcAnchoredEffectSlot(s32, f32, s32);
extern f32 wrapAngleToCyclicRange(f32, f32, void *, s32);
extern s32 isTerrainCellBlockedAtWorldXz(f32, f32, void *);
extern void rs_free(void *);
extern u8 D_main_bss_80138058[];

#define FREE_CTX(o)        \
    if ((o)->ctx != NULL) { \
        rs_free((o)->ctx);  \
        (o)->ctx = NULL;    \
    }

void updateProbeDroidHopState(Probe *o, f32 dt) {
    f32 sp10[3];
    f32 sp20[3];
    f32 sp30[4];
    f32 sp40[4];
    f32 ang;
    f32 lim;
    f32 a;

    switch (o->state) {
    case 1:
        sp10[0] = o->target[0] - o->pos.x;
        sp10[1] = o->target[1] - o->pos.y;
        sp10[2] = o->target[2] - o->pos.z;
        vec3NormalizeInto(&o->vel.x, sp10);
        if (vec3Length(sp10) > 0.5f) {
            sp10[1] = 0.0f;
            normalize_vector(sp10);
            sp20[0] = o->fwd[0];
            sp20[1] = 0.0f;
            sp20[2] = o->fwd[2];
            normalize_vector(sp20);
            ang = -sinfApprox(vec3Dot(sp20, sp10)) * 57.29578f;
            lim = fabsfAsm(ang);
            if (dt * 15.0f < lim) {
                ang = ang < 0.0f ? dt * -15.0f : dt * 15.0f;
            }
            if (0.0001f < fabsfAsm(ang)) {
                quatFromAxisAngle(sp30, o->up, ang);
                rotateVec3ByQuat(sp30, o->fwd, o->fwd);
                orthonormalizeFrame(o);
            }
            o->vel.x = o->vel.x * o->speedScale;
            o->vel.y = o->vel.y * o->speedScale;
            o->vel.z = o->vel.z * o->speedScale;
            o->pos.x = o->pos.x + o->vel.x * dt;
            o->pos.y = o->pos.y + o->vel.y * dt;
            o->pos.z = o->pos.z + o->vel.z * dt;
        } else {
            o->state = 0;
            o->timer = 0.0f;
            o->delay = fabsfAsm(((f32)(rand() & 0x7F) - 64.0f) * 0.03125f) + 1.0f;
            o->vel.x = 0.0f;
            o->vel.y = 0.0f;
            o->vel.z = 0.0f;
        }
        /* fall through */
    case 0:
        if (o->hopStep > 0.0f) {
            if (o->hopHeight > 0.5f) {
                o->hopRate = o->hopRate * 0.98f;
                if (o->hopRate < 1.0f) {
                    o->hopRate = 1.0f;
                }
            }
            a = o->hopStep * o->hopRate;
            o->hopStep = a;
            o->hopHeight = a;
            if (o->hopRate == 1.0f || 1.0f <= a) {
                o->hopStep = 0.0f;
            }
        } else {
            o->hopHeight = o->hopHeight * 0.9f;
            if (o->hopHeight < 0.05f) {
                o->hopStep = 0.05f;
                o->hopRate = 1.1f;
            }
        }
        break;
    case 2:
    case 3:
        quatFromAxisAngle(sp40, o->axis, o->spin * dt * 5.0f);
        rotateVec3ByQuat(sp40, o->fwd, o->fwd);
        rotateVec3ByQuat(sp40, o->up, o->up);
        if (o->state == 3) {
            o->vel.y = o->vel.y + dt * 1.2f;
            o->delay = o->delay - dt;
            if (o->delay <= 0.0f) {
                o->deathKind = 1;
                goto stop;
            }
        } else {
            o->vel.y = o->vel.y + dt * 2.2f;
        }
        o->pos.y = o->pos.y + o->vel.y * dt;
        o->pos.x = o->pos.x + o->vel.x * dt;
        o->pos.z = o->pos.z + o->vel.z * dt;
        if (spawnNpcAnchoredEffectSlot(o->obj, dt, 10) == 1) {
        stop: /* the timeout above shares this block */
            o->state = 4;
            FREE_CTX(o);
            break;
        }
        ang = wrapAngleToCyclicRange(o->pos.x, o->pos.z, D_main_bss_80138058, 0);
        if (ang < o->pos.y) {
            o->deathKind = 2;
            o->pos.y = ang;
            o->state = !isTerrainCellBlockedAtWorldXz(o->pos.x, o->pos.z, D_main_bss_80138058) ? 4 : 5;
            FREE_CTX(o);
        }
        break;
    }
}

extern void *rs_malloc(u32, u16);

extern void *walkMeshdef0List(char *);
void composeEulerRotationXYZ(f32 (*)[3], f32, f32, f32);
extern void mat34CrossRowsAndCopyPos(void *, void *, f32);
extern u16 popNpcSlotFromTail(u16, void *);
extern void createAndInitObject(void *, s32, void *, void *, s32);
extern void *getLevelDatItemByName(char *);
extern void *allocateAndInitCraftNpcContext(f32, f32, s32);
extern void play3DSoundEventVariant(void *, void *, void *, f32, f32, s32, s32, s32, s32, s32);
extern void dispatchDatSubtypeByRandomIndex(void *, void *);
extern void factor5RemoveListNode(void *);
extern void initActorRenderDescriptorIfUninit(s32, s32, void *, s32, void *);
extern void walkDatTreeAndCollectSubtypes(void *, void *);
extern void clearPendingAndDestroyChildNpc(void *);
extern void releaseMeshAsset(void *);
extern void func_mission_overlay_800AA6D0(void *, f32, void *);
extern void func_mission_overlay_800EFDE0(s32, s32, s32, f32);
extern u8 validateActorTargetLOS(s32);
extern s32 findActiveNpcInSlotChain(u16, s32);
extern void *getNpcContextField8(u16);
extern void composeRandomRotationMatrix(void *, void *, f32, s32, s32, s32);
extern void scaleVec3ByRandomRange(void *, f32, f32);
extern void spawnDebris1Npc(void *, void *, f32, f32, f32);
extern void spawnOrientedEffectIfBudgetOk(void *, s32, s32, f32, f32);
extern void spawnNpcType0xAFromTemplate(void *, f32);
extern void spawnByteAnimDebrisDefault(void *);
extern void distanceAndDopplerNpcHelper(void *, f32, f32);
extern void spawnWaterSprayDebrisAndBurst(void *, f32, f32, f32, f32, f32);
extern void destroyNpcSlotByIndex(u16);
extern void destroyObjectOwnedNpcSlot(s32);
extern void walkDatTreeAndScaleLeafByFloat(void *, void *, f32);
struct UnkRenderCtx;
struct D_main_bss_801394E8_type;
s32 selectMeshLodAndSubmitForRender(struct UnkRenderCtx *, struct D_main_bss_801394E8_type *, f32 (*)[3], f32, f32);
extern void walkDatTreeAndVisitChildren(void *, void *, void *);
extern void advanceNpcOnCurvedPath(s32, s32, void *, void *);
extern s32 updateActive3DAudioSource(void *, void *, void *, u8);
extern void unregisterAndFreeNpcSlot(u16, void *);
extern void datItemSetObjectiveBooleanCount(s32, s32, s32, s32, s32, s32);
extern void tallyMidDetailObject(void *);
extern void setObjectFlagBit4(void *);
extern void slotDispatcherIter(u16, s32, void *);
extern s32 getNpcCurrentHealth(s32);
extern void extrapolateNpcPositionForCurrentMode(void *);
extern void buildRandomCameraFacingOrientation(s32, void *, f32, s32, s32, s32);
extern void spawnOrientedNpc(s32, void *, void *, s32, f32, f32, f32, f32);
extern void spawnRandomScaleEffectDefault(void *);
extern void spawnDestructionEffectBurst(void *, u16, f32, f32, f32, f32);
extern void spawnDirectionalDebrisBurst(void *, u16, f32, f32, f32, f32);
extern u16 D_main_bss_80139560[];
extern u16 D_main_bss_80139562;
extern u16 D_main_bss_80139574;
extern u8 D_mission_overlay_8010A600[];

typedef struct {
    u16 a, b;
    u16 c, d;
    f32 e;
} SlotMsg;

s32 npcProbeDriod(u8 *arg0, u16 action, u8 *arg2) {
    Probe *probe = *(Probe **)(arg0 + 4);
    /* one stack slot, used as a vector or as the slot message in case 6 */
    union {
        ProbeVec3 v;
        SlotMsg msg;
    } sp28;
    f32 sp38[4];
    f32 sp48[4];
    f32 sp58[4];
    f32 dt;
    s32 n;
    s32 i;
    u8 *rec;
    u8 *m;
    u8 *m6;
    u8 *m4;
    s32 n4; /* a separate loop count for case 4 is needed for register allocation */

    switch (action) {
    case 1:
        rec = arg2;
        probe = rs_malloc(0x11C, 0);
        *(Probe **)(arg0 + 4) = probe;
        probe->rec = arg2;
        probe->mesh = walkMeshdef0List("probe_droid");
        *(u8 **)(probe->mesh + 4) = D_mission_overlay_8010A600;
        composeEulerRotationXYZ((f32 (*)[3])probe, *(f32 *)(arg2 + 0x1C), *(f32 *)(arg2 + 0x20), *(f32 *)(arg2 + 0x24));
        probe->pos = *(ProbeVec3 *)(arg2 + 0x10);
        probe->vel.x = probe->vel.y = probe->vel.z = 0.0001f;
        probe->scale = *(f32 *)(arg2 + 0x28);
        if (probe->scale < *(f32 *)(arg2 + 0x2C)) {
            probe->scale = *(f32 *)(arg2 + 0x2C);
        }
        if (*(f32 *)(arg2 + 0x30) > probe->scale) {
            probe->scale = *(f32 *)(arg2 + 0x30);
        }
        mat34CrossRowsAndCopyPos(probe->mesh + 0x28, probe, probe->scale);
        *(Probe **)(arg0 + 8) = probe;
        *(u8 **)(arg0 + 0xC) = probe->mesh;
        {
            u8 *b = (u8 *)D_main_bss_80139560;
            s32 o;

            /* o is a byte offset into the slot table; the do/while(0) is needed to match */
            do {
                o = 0;
                if (*(s32 *)(arg2 + 0x90) == 1) {
                    o = 0xA;
                }
            } while (0);
            probe->slot8E = popNpcSlotFromTail(*(u16 *)(o + b), arg0);
            if (*(s32 *)(arg2 + 0x94) != 0) {
                o = 0x18;
                if (*(s32 *)(arg2 + 0x90) == 1) {
                    o = 0x1A;
                }
                probe->slot90 = popNpcSlotFromTail(*(u16 *)(o + b), arg0);
            } else {
                probe->slot90 = 0xFFFF;
            }
        }
        {
            u8 *b = (u8 *)D_main_bss_80139560;
            s32 o;
            probe->slot8C = popNpcSlotFromTail(*(u16 *)(b + 0x1C), arg0);
            o = 0x30;
            if (*(s32 *)(rec + 0x90) == 1) {
                o = 0x32;
            }
            probe->slot92 = popNpcSlotFromTail(*(u16 *)(o + b), arg0);
        }
        probe->hopStep = 0.0f;
        probe->outCount = 0;
        probe->hopHeight = 1.0f;
        probe->radius = *(f32 *)(*(u8 **)probe->mesh + 0x44) * probe->scale;
        createAndInitObject(&probe->obj, 0, arg0, initNpcActorVariant, 0);
        {
            char *name = (char *)(*(s32 *)(rec + 0x8C) + (s32)rec);
            u8 *item;
            if (*name != '-' && (item = getLevelDatItemByName(name)) != NULL) {
                probe->home = *(ProbeVec3 *)(item + 0x10);
                probe->range = *(f32 *)(item + 0x1C) - probe->radius;
                if (probe->range < 0.0f) {
                    probe->range = 0.0f;
                }
            } else {
                probe->home = probe->pos;
                probe->range = 1.0f;
            }
        }
        probe->ctx = allocateAndInitCraftNpcContext(0.2f, 0.2f, 0xA);
        *(f32 *)((u8 *)probe->ctx + 0x14) = 7.0f;
        *(f32 *)((u8 *)probe->ctx + 0x10) = 0.2f;
        play3DSoundEventVariant(probe->audio, probe, &probe->vel, 15.0f, 0.8f, 0xF, 0x1E, 1, 0x6E, 0);
        probe->audioOn = 1;
        probe->soundTimer = 0.0f;
        dispatchDatSubtypeByRandomIndex(probe->tree, probe->mesh);
        return 1;
    case 2:
        if (probe->audioOn == 1) {
            factor5RemoveListNode(probe->audio);
        }
        if (probe->ctx != NULL) {
            rs_free(probe->ctx);
        }
        initActorRenderDescriptorIfUninit(probe->obj, probe->state >= 2, probe->rec, 0, probe->rec + 0x70);
        walkDatTreeAndCollectSubtypes(probe->tree, probe->mesh);
        clearPendingAndDestroyChildNpc(&probe->obj);
        releaseMeshAsset(probe->mesh);
        return 1;
    case 3:
        dt = *(f32 *)arg2;
        func_mission_overlay_800AA6D0(probe, dt, probe->rec + 0x34);
        switch (probe->state) {
        case 0:
            probe->timer += dt;
            if (probe->delay <= probe->timer) {
                initProbeDroidScatterLaunch(probe);
            }
            updateProbeDroidHopState(probe, dt);
            goto common;
        case 1:
            updateProbeDroidHopState(probe, dt);
            probe->soundTimer -= dt;
            if (probe->soundTimer <= 0.0f) {
                u16 id;
                *(f32 *)((u8 *)probe + 0xDC) = 5.0f; /* soundTimer; a plain field store schedules differently */
                id = findActiveNpcInSlotChain(D_main_bss_80139562, 0);
                if (id != 0xFFFF) {
                    f32 *p = getNpcContextField8(id);
                    sp28.v.x = p[0] - probe->pos.x;
                    sp28.v.y = p[1] - probe->pos.y;
                    sp28.v.z = p[2] - probe->pos.z;
                    if (vec3Length(&sp28.v.x) <= 10.0f) {
                        play3DSoundEvent(0, (struct Unk3DVecCopy *)probe, (struct Unk3DVecCopy *)&probe->vel, 10.0f, 0.2f, 0, 0x1C, 0x78, 0x50);
                    }
                }
            }
        common:
            func_mission_overlay_800EFDE0(probe->obj, *(s32 *)(probe->rec + 0x98), *(s32 *)(probe->rec + 0x9C), dt);
            if (validateActorTargetLOS(probe->obj)) {
                applyToObjectSubstructByFlag((u8 *)probe->obj, dt, 0.0f, 0);
            }
            break;
        case 2:
        case 3:
            updateProbeDroidHopState(probe, dt);
            break;
        case 4:
            if (probe->deathKind != 0) {
                n4 = (s16)((s16)rand() % 3) + 2;
                for (i = 0; i < n4; i++) {
                    if (probe->deathKind == 2) {
                        composeRandomRotationMatrix(&sp28, sp38, probe->radius * 0.5f, 30, 0, 0);
                    } else {
                        composeRandomRotationMatrix(&sp28, sp38, probe->radius * 0.5f, 90, 0, 0);
                    }
                    sp28.v.x += probe->pos.x;
                    sp28.v.y += probe->pos.y;
                    sp28.v.z += probe->pos.z;
                    scaleVec3ByRandomRange(sp38, 3.0f, 4.0f);
                    spawnDebris1Npc(&sp28, sp38, 60.0f, 0.8f, 0.3f);
                }
                if (probe->deathKind == 2) {
                    spawnOrientedEffectIfBudgetOk(probe, 0, 0, 0.5f, 1.0f);
                }
            }
            spawnNpcType0xAFromTemplate(probe, probe->radius * 4.0f);
            spawnByteAnimDebrisDefault(probe);
            play3DSoundEvent(0, (struct Unk3DVecCopy *)probe, (struct Unk3DVecCopy *)&probe->vel, 24.0f, 0.4f, 0, 0x24, 0x7D, 0x28);
            destroyNpcSlotByIndex(*(u16 *)(arg0 + 0x16));
            return 1;
        case 5:
            n = (s16)((s16)rand() % 3) + 3;
            for (i = 0; i < n; i++) {
                f32 a, b;
                composeRandomRotationMatrix(sp48, sp58, probe->radius * 0.5f, 80, 0, 0);
                sp48[0] += probe->pos.x;
                sp48[1] += probe->pos.y;
                sp48[2] += probe->pos.z;
                scaleVec3ByRandomRange(sp58, 1.0f, 2.5f);
                a = fabsfAsm(((f32)(rand() & 0x7F) - 64.0f) / 12.8f) + 20.0f;
                b = fabsfAsm(((f32)(rand() & 0x7F) - 64.0f) / 80.0f) + 0.5f;
                spawnDebris1Npc(sp48, sp58, a, b, fabsfAsm(((f32)(rand() & 0x7F) - 64.0f) / 320.0f) + 0.2f);
                distanceAndDopplerNpcHelper(sp48, 0.05f, 0.2f);
            }
            spawnWaterSprayDebrisAndBurst(probe, 0.05f, 0.8f, 0.8f, 1.0f, 1.0f);
            spawnByteAnimDebrisDefault(probe);
            play3DSoundEvent(0, (struct Unk3DVecCopy *)probe, (struct Unk3DVecCopy *)&probe->vel, 20.0f, 0.4f, 0, 0x73, 0x7D, 0x28);
            destroyNpcSlotByIndex(*(u16 *)(arg0 + 0x16));
            return 1;
        }
        if (isNpcWithinActiveReferenceRange((f32 *)probe) != 0) {
            probe->outCount = 0;
        } else {
            probe->outCount++;
            if (probe->outCount >= 0x15) {
                destroyNpcSlotByIndex(*(u16 *)(arg0 + 0x16));
                return 1;
            }
        }
        destroyObjectOwnedNpcSlot(probe->obj);
        if (probe->tree[0] != 0xFF) {
            walkDatTreeAndScaleLeafByFloat(probe->tree, probe->mesh, *(f32 *)arg2);
        }
        return 1;
    case 4:
        m4 = arg2; /* the separate copies of arg2 in cases 4 and 6 are needed to match */
        sp28.v = probe->pos;
        probe->pos.y += (probe->hopHeight - 0.5f) * -0.08f;
        if (selectMeshLodAndSubmitForRender((struct UnkRenderCtx *)*(s32 *)arg2, (struct D_main_bss_801394E8_type *)probe->mesh, (f32 (*)[3])probe, *(f32 *)(probe->rec + 0x28), 0.02f) != 0 && probe->tree[0] != 0xFF) {
            walkDatTreeAndVisitChildren(probe->tree, probe->mesh, arg2);
        }
        probe->pos = sp28.v;
        if (probe->ctx != NULL) {
            advanceNpcOnCurvedPath(*(s32 *)(m4 + 8), *(s32 *)m4, probe, probe->ctx);
        }
        if (probe->audioOn == 1) {
            updateActive3DAudioSource(probe->audio, probe, &probe->vel, 0x6E);
        }
        return 1;
    case 6:
        m6 = arg2;
        if (probe->state != 2) {
            if (*(u16 *)arg2 != 0xFFFF) {
                f32 *p = getNpcContextField8(*(u16 *)arg2);
                probe->vel.x = probe->pos.x - p[0];
                probe->vel.y = probe->pos.y - p[1];
                probe->vel.z = probe->pos.z - p[2];
                normalize_vector(&probe->vel.x);
                probe->state = 2;
                probe->vel.x *= 1.5f;
                probe->vel.y *= 1.5f;
                probe->vel.z *= 1.5f;
                do {
                    probe->axis[0] = ((f32)(rand() & 0x7F) - 64.0f) * 0.015625f;
                    probe->axis[1] = ((f32)(rand() & 0x7F) - 64.0f) * 0.015625f;
                    probe->axis[2] = ((f32)(rand() & 0x7F) - 64.0f) * 0.015625f;
                } while (vec3Length(probe->axis) == 0.0f);
                normalize_vector(probe->axis);
                probe->spin = ((f32)(rand() & 0x7F) - 64.0f) / 0.35555556f;
                spawnNpcType0xAFromTemplate(probe, 0.5f);
                play3DSoundEvent(0, (struct Unk3DVecCopy *)probe, (struct Unk3DVecCopy *)&probe->vel, 24.0f, 0.6f, 0, 0x4F, 0x7D, 0x50);
                {
                    s32 *h = (s32 *)(D_main_bss_80137CE4 * 4 + (s32)probe->rec);
                    if (h[0x6C / 4] > 0) {
                        u8 *r;
                        h[0x6C / 4] = 0;
                        unregisterAndFreeNpcSlot(probe->slot8C, arg0);
                        unregisterAndFreeNpcSlot(probe->slot92, arg0);
                        unregisterAndFreeNpcSlot(probe->slot8E, arg0);
                        if (probe->slot90 != 0xFFFF) {
                            unregisterAndFreeNpcSlot(probe->slot90, arg0);
                        }
                        popNpcSlotFromTail(D_main_bss_80139574, arg0);
                        r = probe->rec;
                        datItemSetObjectiveBooleanCount(*(s32 *)(r + 0x78), *(s32 *)(r + 0x7C), *(s32 *)(r + 0x70), *(s32 *)(r + 0x74), *(s32 *)(r + 0x80), *(s32 *)(probe->rec + 0x84));
                        tallyMidDetailObject(arg0);
                        setObjectFlagBit4(arg0);
                    }
                }
                sp28.msg.a = 0xFFFF;
                sp28.msg.b = 0xFFFF;
                sp28.msg.d = 0x32;
                sp28.msg.e = 0.0f;
                sp28.msg.c = 7;
                slotDispatcherIter(*(u16 *)m6, 5, &sp28);
            }
        }
        m6[2] = 1;
        break;
    case 5:
        m = arg2;
        if (getNpcCurrentHealth(probe->obj) > 0) {
            extrapolateNpcPositionForCurrentMode(m);
            play3DSoundEvent(0, (struct Unk3DVecCopy *)probe, (struct Unk3DVecCopy *)&probe->vel, 24.0f, 0.6f, 0, 0x2A, 0x7D, 0x50);
            if (dealDamageToNpc((struct UnkNpcHealth *)probe->obj, *(u16 *)(m + 6)) <= 0) {
                if (*(u8 **)(m + 8) != NULL) {
                    probe->vel.x = *(f32 *)(*(u8 **)(m + 8) + 0xC) * 1.5f;
                    probe->vel.y = *(f32 *)(*(u8 **)(m + 8) + 0x10) * 1.5f;
                    probe->vel.z = *(f32 *)(*(u8 **)(m + 8) + 0x14) * 1.5f;
                }
                do {
                    probe->axis[0] = ((f32)(rand() & 0x7F) - 64.0f) * 0.015625f;
                    probe->axis[1] = ((f32)(rand() & 0x7F) - 64.0f) * 0.015625f;
                    probe->axis[2] = ((f32)(rand() & 0x7F) - 64.0f) * 0.015625f;
                } while (vec3Length(probe->axis) == 0.0f);
                normalize_vector(probe->axis);
                probe->spin = ((f32)(rand() & 0x7F) - 64.0f) / 0.35555556f;
                if (probe->audioOn == 1) {
                    probe->audioOn = 0;
                    factor5RemoveListNode(probe->audio);
                }
                if (*(u16 *)(m + 4) != 0xC) {
                    switch (rand() & 3) {
                    case 0:
                        probe->state = 4;
                        probe->deathKind = rand() & 1;
                        buildRandomCameraFacingOrientation(0, sp38, 0.0f, 0, 5, 1);
                        spawnOrientedNpc(1, probe, sp38, 0, 0.1f, 0.5f, 0.1f, 1.0f);
                        break;
                    case 1:
                        probe->state = 3;
                        probe->delay = 0.5f;
                        probe->vel.x *= 1.5f;
                        probe->vel.y *= 1.5f;
                        probe->vel.z *= 1.5f;
                        spawnRandomScaleEffectDefault(probe);
                        play3DSoundEvent(0, (struct Unk3DVecCopy *)probe, (struct Unk3DVecCopy *)&probe->vel, 24.0f, 0.4f, 0, 0x24, 0x7D, 0x28);
                        break;
                    case 2:
                        probe->state = 2;
                        spawnRandomScaleEffectDefault(probe);
                        play3DSoundEvent(0, (struct Unk3DVecCopy *)probe, (struct Unk3DVecCopy *)&probe->vel, 24.0f, 0.4f, 0, 0x24, 0x7D, 0x28);
                        spawnDestructionEffectBurst(probe, *(u16 *)(arg0 + 0x16), 1.5f, 0.7f, 1.2f, 1.0f);
                        break;
                    case 3:
                        probe->state = 2;
                        spawnRandomScaleEffectDefault(probe);
                        play3DSoundEvent(0, (struct Unk3DVecCopy *)probe, (struct Unk3DVecCopy *)&probe->vel, 24.0f, 0.4f, 0, 0x24, 0x7D, 0x28);
                        spawnDirectionalDebrisBurst(probe, *(u16 *)(arg0 + 0x16), 1.5f, 0.4f, 1.2f, 1.0f);
                        break;
                    }
                } else {
                    probe->state = 2;
                    play3DSoundEvent(0, (struct Unk3DVecCopy *)probe, (struct Unk3DVecCopy *)&probe->vel, 24.0f, 0.4f, 0, 0x24, 0x7D, 0x28);
                }
                unregisterAndFreeNpcSlot(probe->slot8C, arg0);
                unregisterAndFreeNpcSlot(probe->slot92, arg0);
                unregisterAndFreeNpcSlot(probe->slot8E, arg0);
                if (probe->slot90 != 0xFFFF) {
                    unregisterAndFreeNpcSlot(probe->slot90, arg0);
                }
                popNpcSlotFromTail(D_main_bss_80139574, arg0);
                {
                    u8 *r = probe->rec;
                    datItemSetObjectiveBooleanCount(*(s32 *)(r + 0x78), *(s32 *)(r + 0x7C), *(s32 *)(r + 0x70), *(s32 *)(r + 0x74), *(s32 *)(r + 0x80), *(s32 *)(probe->rec + 0x84));
                }
                tallyMidDetailObject(arg0);
                setObjectFlagBit4(arg0);
            }
        }
        if (*(u16 *)m != 0xFFFF) {
            destroyNpcSlotByIndex(*(u16 *)m);
        }
        break;
    }
    return 1;
}

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0CAE70", D_mission_overlay_800A6D10);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0CAE70", D_mission_overlay_800A6D18);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0CAE70", D_mission_overlay_800A6D20);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0CAE70", D_mission_overlay_800A6D28);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0CAE70", D_mission_overlay_800A6D30);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0CAE70", D_mission_overlay_800A6D38);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0CAE70", D_mission_overlay_800A6D40);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0CAE70", D_mission_overlay_800A6D48);
