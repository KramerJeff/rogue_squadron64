#include "common.h"
#include "main/npc_cues_emitters.h"
#include "main/matrix_frame_math.h"
#include "main/192E0.h"
#include "PR/ultratypes.h"
#include "mission_overlay/npc_actor_helpers.h"
#include "main/dat_file_loading.h"
#include "main/bss_80139020.h"
#include "main/random_numbers.h"
#include "mission_overlay/scripted_actor_effects.h"
#include "main/npc_slots.h"
#include "main/explosion_effects.h"
#include "main/math_vec_trig.h"
#include "main/streamed_voices_3d_audio.h"
#include "main/mesh_objects.h"
#include "mission_overlay/object_context_pool.h"
#include "main/debris_npcs.h"
#include "main/craft_npc_spawning.h"
#include "main/dat_npc_setup.h"
#include "mission_overlay/npc_probe_droid.h"
#include "main/random_effect_npcs.h"
#include "main/terrain_sampling.h"
#include "mission_overlay/dat_event_triggers.h"

extern s32 D_main_bss_80137CE4;

typedef struct {
    f32 v[3];
} ProbeVec3;

/* Probe droid actor state, allocated with rs_malloc(0x11C) in npcProbeDriod. */
typedef struct {
    ProbeVec3 pos;      /* 0x00 */
    f32 fwd[3];         /* 0x0C */
    f32 up[3];          /* 0x18 */
    ProbeVec3 vel;      /* 0x24 */
    u8 *mesh;           /* 0x30 */
    u8 *rec;            /* 0x34, level dat item */
    void *obj;          /* 0x38 */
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

void initNpcActorVariant(struct D_80130BB8_type *self, void *unused1, struct UnkObjectSpawnData *unused2) {
    void *arg0 = self;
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

struct Unk3DAudioNode;
struct Unk3DVecCopy;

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
    dir[0] = m[0] - probe->pos.v[0];
    dir[1] = m[1] - probe->pos.v[1];
    dir[2] = m[2] - probe->pos.v[2];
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
        arg0->target[0] = arg0->home.v[0] + sp10[0];
        arg0->target[1] = arg0->home.v[1] + sp10[1];
        arg0->target[2] = arg0->home.v[2] + sp10[2];
    } else {
        arg0->target[0] = arg0->pos.v[0];
        arg0->target[1] = arg0->pos.v[1];
        arg0->target[2] = arg0->pos.v[2];
    }
    r = fabsfAsm(((f32)(rand() & 0x7F) - 64.0f) * 0.0078125f) + 0.25f;
    arg0->state = 1;
    arg0->speedScale = r;
}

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
        sp10[0] = o->target[0] - o->pos.v[0];
        sp10[1] = o->target[1] - o->pos.v[1];
        sp10[2] = o->target[2] - o->pos.v[2];
        vec3NormalizeInto(o->vel.v, sp10);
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
            o->vel.v[0] = o->vel.v[0] * o->speedScale;
            o->vel.v[1] = o->vel.v[1] * o->speedScale;
            o->vel.v[2] = o->vel.v[2] * o->speedScale;
            o->pos.v[0] = o->pos.v[0] + o->vel.v[0] * dt;
            o->pos.v[1] = o->pos.v[1] + o->vel.v[1] * dt;
            o->pos.v[2] = o->pos.v[2] + o->vel.v[2] * dt;
        } else {
            o->state = 0;
            o->timer = 0.0f;
            o->delay = fabsfAsm(((f32)(rand() & 0x7F) - 64.0f) * 0.03125f) + 1.0f;
            o->vel.v[0] = 0.0f;
            o->vel.v[1] = 0.0f;
            o->vel.v[2] = 0.0f;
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
            o->vel.v[1] = o->vel.v[1] + dt * 1.2f;
            o->delay = o->delay - dt;
            if (o->delay <= 0.0f) {
                o->deathKind = 1;
                goto stop;
            }
        } else {
            o->vel.v[1] = o->vel.v[1] + dt * 2.2f;
        }
        o->pos.v[1] = o->pos.v[1] + o->vel.v[1] * dt;
        o->pos.v[0] = o->pos.v[0] + o->vel.v[0] * dt;
        o->pos.v[2] = o->pos.v[2] + o->vel.v[2] * dt;
        if (spawnNpcAnchoredEffectSlot((struct UnkType1Actor *)o->obj, dt, 10) == 1) {
        stop: /* the timeout above shares this block */
            o->state = 4;
            FREE_CTX(o);
            break;
        }
        ang = wrapAngleToCyclicRange(o->pos.v[0], o->pos.v[2], D_main_bss_80138058, 0);
        if (ang < o->pos.v[1]) {
            o->deathKind = 2;
            o->pos.v[1] = ang;
            o->state = !isTerrainCellBlockedAtWorldXz(o->pos.v[0], o->pos.v[2], D_main_bss_80138058) ? 4 : 5;
            FREE_CTX(o);
        }
        break;
    }
}

extern void *rs_malloc(u32, u16);

void composeEulerRotationXYZ(f32 (*)[3], f32, f32, f32);
struct UnkRenderCtx;
struct D_main_bss_801394E8_type;
extern u16 D_main_bss_80139562;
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
        probe->mesh = (u8 *)walkMeshdef0List("probe_droid");
        *(u8 **)(probe->mesh + 4) = D_mission_overlay_8010A600;
        composeEulerRotationXYZ((f32 (*)[3])probe, *(f32 *)(arg2 + 0x1C), *(f32 *)(arg2 + 0x20), *(f32 *)(arg2 + 0x24));
        probe->pos = *(ProbeVec3 *)(arg2 + 0x10);
        probe->vel.v[0] = probe->vel.v[1] = probe->vel.v[2] = 0.0001f;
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
                    sp28.v.v[0] = p[0] - probe->pos.v[0];
                    sp28.v.v[1] = p[1] - probe->pos.v[1];
                    sp28.v.v[2] = p[2] - probe->pos.v[2];
                    if (vec3Length(sp28.v.v) <= 10.0f) {
                        play3DSoundEvent(0, (struct Unk3DVecCopy *)probe, (struct Unk3DVecCopy *)&probe->vel, 10.0f, 0.2f, 0, 0x1C, 0x78, 0x50);
                    }
                }
            }
        common:
            func_mission_overlay_800EFDE0((struct UnkLosActor *)probe->obj, *(s32 *)(probe->rec + 0x98), *(s32 *)(probe->rec + 0x9C), dt);
            if (validateActorTargetLOS((struct UnkLosActor *)probe->obj)) {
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
                    sp28.v.v[0] += probe->pos.v[0];
                    sp28.v.v[1] += probe->pos.v[1];
                    sp28.v.v[2] += probe->pos.v[2];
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
                sp48[0] += probe->pos.v[0];
                sp48[1] += probe->pos.v[1];
                sp48[2] += probe->pos.v[2];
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
        probe->pos.v[1] += (probe->hopHeight - 0.5f) * -0.08f;
        if (selectMeshLodAndSubmitForRender((struct UnkRenderCtx *)*(s32 *)arg2, (struct D_main_bss_801394E8_type *)probe->mesh, (f32 (*)[3])probe, *(f32 *)(probe->rec + 0x28), 0.02f) != 0 && probe->tree[0] != 0xFF) {
            walkDatTreeAndVisitChildren(probe->tree, probe->mesh, arg2);
        }
        probe->pos = sp28.v;
        if (probe->ctx != NULL) {
            advanceNpcOnCurvedPath(((struct NpcRenderMsg *)m4)->path, ((struct NpcRenderMsg *)m4)->ctx, probe, probe->ctx);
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
                probe->vel.v[0] = probe->pos.v[0] - p[0];
                probe->vel.v[1] = probe->pos.v[1] - p[1];
                probe->vel.v[2] = probe->pos.v[2] - p[2];
                normalize_vector(probe->vel.v);
                probe->state = 2;
                probe->vel.v[0] *= 1.5f;
                probe->vel.v[1] *= 1.5f;
                probe->vel.v[2] *= 1.5f;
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
                        popNpcSlotFromTail(D_main_bss_80139560[10], arg0);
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
        // original game bug, kept to match: several message 6 senders pass only a 2-byte slot id, so this byte
        // lands past their object (stack padding in every sender checked; audit P8-D1-1).
        m6[2] = 1;
        break;
    case 5:
        m = arg2;
        if (getNpcCurrentHealth(probe->obj) > 0) {
            extrapolateNpcPositionForCurrentMode(m);
            play3DSoundEvent(0, (struct Unk3DVecCopy *)probe, (struct Unk3DVecCopy *)&probe->vel, 24.0f, 0.6f, 0, 0x2A, 0x7D, 0x50);
            if (dealDamageToNpc((struct UnkNpcHealth *)probe->obj, *(u16 *)(m + 6)) <= 0) {
                if (*(u8 **)(m + 8) != NULL) {
                    probe->vel.v[0] = *(f32 *)(*(u8 **)(m + 8) + 0xC) * 1.5f;
                    probe->vel.v[1] = *(f32 *)(*(u8 **)(m + 8) + 0x10) * 1.5f;
                    probe->vel.v[2] = *(f32 *)(*(u8 **)(m + 8) + 0x14) * 1.5f;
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
                        probe->vel.v[0] *= 1.5f;
                        probe->vel.v[1] *= 1.5f;
                        probe->vel.v[2] *= 1.5f;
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
                popNpcSlotFromTail(D_main_bss_80139560[10], arg0);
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

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/npc_probe_droid", D_mission_overlay_800A6D10);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/npc_probe_droid", D_mission_overlay_800A6D18);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/npc_probe_droid", D_mission_overlay_800A6D20);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/npc_probe_droid", D_mission_overlay_800A6D28);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/npc_probe_droid", D_mission_overlay_800A6D30);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/npc_probe_droid", D_mission_overlay_800A6D38);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/npc_probe_droid", D_mission_overlay_800A6D40);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/npc_probe_droid", D_mission_overlay_800A6D48);
