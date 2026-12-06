#include "common.h"
#include "PR/ultratypes.h"
#include "mission_overlay/npc_actor_helpers.h"
#include "main/math_vec_trig.h"
#include "main/192E0.h"
#include "main/matrix_frame_math.h"
#include "main/streamed_voices_3d_audio.h"
#include "main/bss_80139020.h"
#include "hob.h"
#include "npc_common.h"
#include "main/npc_slots.h"
#include "main/dat_file_loading.h"
#include "main/mesh_objects.h"
#include "main/random_effect_npcs.h"
#include "main/dat_npc_setup.h"
#include "main/object_collision.h"
#include "main/craft_npc_spawning.h"
#include "main/debris_npcs.h"
#include "main/explosion_effects.h"
#include "common_variables.h"
#include "mission_overlay/object_context_pool.h"
#include "mission_overlay/song_slots_cues.h"
#include "mission_overlay/slot_action_dispatch.h"

typedef struct {
    f32 v[3];
} RadarVec3;

/* A vector in a 16-byte stack slot. */
typedef union {
    RadarVec3 s;
    Vec4f q;
} RadarVec4;

/* The level dat item a radar dish is placed from. */
struct RadarDishTmpl {
    u8 pad00[0x10];
    f32 pos[3];      /* 0x10 */
    f32 rot[3];      /* 0x1C */
    f32 scale[3];    /* 0x28 */
    u8 pad34[0x38];
    s32 unk6C;       /* 0x6C: health */
    s32 objective[6]; /* 0x70 */
    s32 unk88;
    s32 unk8C;       /* 0x8C: detail level */
    s32 unk90;       /* 0x90: wants the fourth slot */
    f32 unk94;       /* 0x94: turn speed */
    s32 unk98;       /* 0x98: spin only */
    s32 unk9C;
};

struct RadarDish {
    Mat4x3 frame;                           /* 0x00 */
    struct D_main_bss_801394E8_type *mesh;  /* 0x30 */
    struct RadarDishTmpl *tmpl;             /* 0x34 */
    void *obj;                              /* 0x38 */
    u8 *topMat;                             /* 0x3C */
    u8 *dishMat;                            /* 0x40 */
    struct meshdef0 *topNode;               /* 0x44 */
    struct meshdef0 *dishNode;              /* 0x48 */
    f32 radius;                             /* 0x4C */
    f32 scale;                              /* 0x50 */
    f32 yaw;                                /* 0x54 */
    f32 pitch;                              /* 0x58 */
    f32 eyeHeight;                          /* 0x5C */
    f32 turnSpeed;                          /* 0x60 */
    u16 slots[4];                           /* 0x64 */
    u8 audio[0x44];                         /* 0x6C */
    u8 audioOn;                             /* 0xB0 */
    u8 state;                               /* 0xB1: 1 alive, 2 destroyed */
    s16 outOfRange;                         /* 0xB2 */
    struct DatNode dat;                     /* 0xB4 */
};

extern RadarVec3 D_mission_overlay_8010A950;

void npcRadarDishComputeAimMotion(struct RadarDish *npc, f32 dt) {
    Mat4x3 m1;
    Mat4x3 m2;
    RadarVec4 tgt;
    RadarVec4 dir;
    f32 *pos;
    f32 ang;
    f32 ang2;
    f32 lim;
    u8 r;
    s32 los;

    r = isPendingChildNpcActive(npc->obj);
    if (r == 1 && (los = computeActorAnchorDeltaAfterLOS(npc->obj)) == r) {
        pos = getObjectMeshTransformOrLocal(npc->obj, NULL);
        mat34CrossRowsAndCopyPos(m1, npc->frame, 1.0f);
        mat3x3InverseInto(m2, m1);
        transformVec3ByMat34(m2, pos, dir.s.v);
        dir.s.v[1] -= npc->eyeHeight;
        vec3NormalizeInto(tgt.s.v, dir.s.v);
        buildRotationMatrixSlot0(m1, npc->pitch);
        composeRotationMatrixSlot1(m1, npc->yaw);
        transformVec3ByMat34(m1, D_mission_overlay_8010A950.v, dir.s.v);
        ang = constMinusSinfApprox(vec3Dot(dir.s.v, tgt.s.v)) * 57.29578f;
        if (ang > 0.001f) {
            RadarVec4 axis;
            Vec4f q;
            RadarVec4 c;
            RadarVec4 a;
            RadarVec4 b;

            if (ang > 10.0f && npc->audioOn == 0) {
                npc->audioOn = los;
                play3DSoundEventVariant((void *)npc->audio, (void *)npc, (void *)npc->frame[3], 8.0f, 0.1f, 7, 0x4B,
                                        los, 0x64, 0x28);
            }
            if (npc->turnSpeed * (dt * 30.0f) < ang) {
                ang = npc->turnSpeed * (dt * 30.0f);
            }
            vec3Cross(axis.s.v, dir.s.v, tgt.s.v);
            normalize_vector(axis.s.v);
            quatFromAxisAngle(q, axis.s.v, ang);
            rotateVec3ByQuat(q, dir.s.v, tgt.s.v);
            axis.s.v[0] = tgt.s.v[0];
            axis.s.v[1] = 0.0f;
            axis.s.v[2] = tgt.s.v[2];
            ang = constMinusSinfApprox(vec3Dot(D_mission_overlay_8010A950.v, axis.s.v) /
                                       (vec3Length(D_mission_overlay_8010A950.v) * vec3Length(axis.s.v))) *
                  57.29578f;
            a.s = D_mission_overlay_8010A950;
            a.s.v[1] = 0.0f;
            b.s = axis.s;
            b.s.v[1] = 0.0f;
            vec3Cross(c.s.v, a.s.v, b.s.v);
            if (!(c.s.v[1] >= 0.0f)) {
                ang = -ang;
            }
            buildRotationMatrixSlot1(m1, -ang);
            transformVec3ByMat34(m1, tgt.s.v, axis.s.v);
            axis.s.v[0] = 0.0f;
            npc->yaw = ang;
            ang2 = constMinusSinfApprox(vec3Dot(D_mission_overlay_8010A950.v, axis.s.v) /
                                        (vec3Length(D_mission_overlay_8010A950.v) * vec3Length(axis.s.v))) *
                   57.29578f;
            if (!(axis.s.v[1] <= 0.0f)) {
                ang2 = -ang2;
            }
            lim = -ang2;
            npc->pitch = lim;
            if (lim > 24.0f) {
                npc->pitch = 24.0f;
            } else if (lim < -50.0f) {
                npc->pitch = -50.0f;
            }
        } else if (npc->audioOn == los) {
            npc->audioOn = 0;
            factor5RemoveListNode((void *)npc->audio);
        }
    } else {
        npc->yaw = floatModulo(npc->yaw + npc->turnSpeed * (dt * 30.0f), 360.0f);
    }
}

static inline f32 fabsfAsm(f32 x) { f32 r; __asm__ volatile("abs.s %0,%1" : "=f"(r) : "f"(x)); return r; }

extern u8 D_main_bss_801399FB;
struct D_main_bss_801394E8_type *walkMeshdef0List(char *);
u8 *lookupHmtMaterialByName(void *, char *, s32 *);
void spawnByteAnimDebrisDefault(void *);
s32 rand(void);
struct UnkMinimalNpcOwner;
void npcInitMinimalNoAnim(struct UnkMinimalNpcOwner *);

/* Poses the top (yaw) part of the dish. */
static inline void radarDishPoseTop(struct RadarDish *npc, u8 *mat, struct meshdef0 *node) {
    f32 (*m)[3] = (f32 (*)[3])(mat + 0x1C);

    clearVec4QuadStruct(m);
    if (node->flags & 1) {
        addVec3At0x24(m, -node->somevector0[0], -node->somevector0[1], -node->somevector0[2]);
    }
    if (node->flags & 2) {
        applyScaleToMat3x4(m, node->somevector1[0], node->somevector1[1], node->somevector1[2]);
    }
    if (node->flags & 4) {
        composeQuatToMat3x4(m, node->somequat0);
    }
    composeRotationMatrixSlot1(m, npc->yaw);
    if ((node->flags & 9) == 9) {
        addVec3At0x24(m, node->somevector2[0] + node->somevector0[0], node->somevector2[1] + node->somevector0[1],
                      node->somevector2[2] + node->somevector0[2]);
    } else if ((node->flags & 9) == 8) {
        addVec3At0x24(m, node->somevector2[0], node->somevector2[1], node->somevector2[2]);
    } else if (node->flags & 1) {
        addVec3At0x24(m, node->somevector0[0], node->somevector0[1], node->somevector0[2]);
    }
}

/* Poses the dish (pitch) part. */
static inline void radarDishPoseDish(struct RadarDish *npc, u8 *mat, struct meshdef0 *node) {
    f32 (*m)[3] = (f32 (*)[3])(mat + 0x1C);

    clearVec4QuadStruct(m);
    if (node->flags & 1) {
        addVec3At0x24(m, -node->somevector0[0], -node->somevector0[1], -node->somevector0[2]);
    }
    if (node->flags & 2) {
        applyScaleToMat3x4(m, node->somevector1[0], node->somevector1[1], node->somevector1[2]);
    }
    if (node->flags & 4) {
        composeQuatToMat3x4(m, node->somequat0);
    }
    composeRotationMatrixSlot0(m, npc->pitch);
    if ((node->flags & 9) == 9) {
        addVec3At0x24(m, node->somevector2[0] + node->somevector0[0], node->somevector2[1] + node->somevector0[1],
                      node->somevector2[2] + node->somevector0[2]);
    } else if ((node->flags & 9) == 8) {
        addVec3At0x24(m, node->somevector2[0], node->somevector2[1], node->somevector2[2]);
    } else if (node->flags & 1) {
        addVec3At0x24(m, node->somevector0[0], node->somevector0[1], node->somevector0[2]);
    }
}

/* The hit message (5). */
struct RadarDishHit {
    u16 unk00; /* 0x00: projectile slot */
    u16 unk02;
    u16 unk04;
    u16 unk06; /* 0x06: damage */
};

s32 npcRadarDishUpdate(struct D_80130BB8_type *self, u16 msg, void *arg2) {
    struct RadarDish *npc;
    f32 dt;

    npc = (struct RadarDish *)self->unk04;
    switch (msg) {
    case 1:
        {
            struct RadarDishTmpl *tmpl = arg2;
            f32 inv;

            npc->tmpl = arg2;
            npc->mesh = walkMeshdef0List("b_lrsp");
            npc->frame[0][0] = tmpl->pos[0];
            npc->frame[0][1] = tmpl->pos[1];
            npc->frame[0][2] = tmpl->pos[2];
            composeEulerRotationXYZ(npc->frame, tmpl->rot[0], tmpl->rot[1] + 180.0f, tmpl->rot[2]);
            npc->frame[3][0] = npc->frame[3][1] = npc->frame[3][2] = 0.0f;
            inv = 1.0f / npc->mesh->object_entry->afloat;
            npc->scale = inv * tmpl->scale[0];
            initVec4TripletFromArgs(npc->mesh->meshdef0[0].mtx, inv * tmpl->scale[0], inv * tmpl->scale[1],
                                    inv * tmpl->scale[2]);
            composeRotationMatrixSlot0(npc->mesh->meshdef0[0].mtx, tmpl->rot[0]);
            composeRotationMatrixSlot1(npc->mesh->meshdef0[0].mtx, tmpl->rot[1] + 180.0f);
            composeRotationMatrixSlot2(npc->mesh->meshdef0[0].mtx, tmpl->rot[2]);
            addVec3At0x24(npc->mesh->meshdef0[0].mtx, npc->frame[0][0], npc->frame[0][1], npc->frame[0][2]);
            self->unk08 = (void *)npc;
            self->unk0C = (u32)npc->mesh;
            npc->slots[0] = popNpcSlotFromTail(D_main_bss_80139560[14], self);
            npc->slots[1] = popNpcSlotFromTail(
                D_main_bss_80139560[tmpl->unk8C == 1 ? 0x13 : tmpl->unk8C == 0 ? 0x14 : 0x15], self);
            npc->eyeHeight = (npc->scale / 0.05f) * -4.0f;
            npc->topMat = lookupHmtMaterialByName(npc->mesh, "top_tran", (s32 *)&npc->topNode);
            npc->dishMat = lookupHmtMaterialByName(npc->mesh, "dish", (s32 *)&npc->dishNode);
            npc->slots[2] = popNpcSlotFromTail(D_main_bss_80139560[tmpl->unk8C == 1 ? 7 : 9], self);
            if (tmpl->unk90 != 0) {
                npc->slots[3] = popNpcSlotFromTail(D_main_bss_80139560[tmpl->unk8C == 1 ? 0xD : 0xC], self);
            } else {
                npc->slots[3] = 0xFFFF;
            }
            npc->radius = npc->mesh->object_entry->afloat_list[2] * npc->scale;
            npc->yaw = 0.0f;
            npc->pitch = 0.0f;
            npc->outOfRange = 0;
            npc->audioOn = 0;
            createAndInitObject((struct UnkPooledObject **)&npc->obj, 0, self, (void *)npcInitMinimalNoAnim, NULL);
            dispatchDatSubtypeByRandomIndex(&npc->dat, (void *)npc->mesh);
        }
        return 1;
    case 2:
        if (npc->audioOn == 1) {
            npc->audioOn = 0;
            factor5RemoveListNode((void *)npc->audio);
        }
        initActorRenderDescriptorIfUninit(npc->obj, getNpcCurrentHealth(npc->obj) < 1, (void *)npc->tmpl, 0,
                                          (void *)npc->tmpl->objective);
        clearPendingAndDestroyChildNpc(&npc->obj);
        walkDatTreeAndCollectSubtypes(&npc->dat, npc->mesh);
        releaseMeshAsset(npc->mesh);
        return 1;
    case 3:
        dt = *(f32 *)arg2;
        switch (npc->state) {
        case 0: /* gives the target's case tree */
            break;
        case 1:
            if (D_main_bss_801399FB == 1) {
                if (npc->tmpl->unk98 != 0) {
                    npc->yaw = floatModulo(npc->yaw + npc->turnSpeed * (dt * 30.0f), 360.0f);
                } else {
                    func_mission_overlay_800EFDE0((s32)npc->obj, npc->tmpl->unk9C, 6, dt);
                    npcRadarDishComputeAimMotion(npc, dt);
                }
            }
            break;
        case 2:
            {
                f32 pos[3];
                f32 p[3];
                f32 v[3];
                f32 sc;
                f32 a;
                f32 b;
                f32 sc2;
                s32 i;
                s32 n;

                transformMeshPartIntoWorld(npc->mesh, pos);
                sc = npc->scale * 20.0f;
                spawnNpcType0xAFromTemplate((s32)pos, npc->radius * 3.0f);
                spawnByteAnimDebrisDefault(npc);
                spawnOrientedNpc(0x8002, (void *)pos, NULL, 0, sc * 0.75f, sc * 1.2f, 1.0f, 0.4f);
                spawnDestructionEffectBurst(pos, 0xFFFF, 1.6f, sc * 2.5f, 1.5f, 1.0f);
                i = 0;
                n = (s16)((s16)rand() % 3) + 7;
                for (; i < n; i++) {
                    composeRandomRotationMatrix(p, v, npc->radius / 3.0f, 0x3C, 0, 0);
                    p[0] += pos[0];
                    p[1] += pos[1];
                    p[2] += pos[2];
                    scaleVec3ByRandomRange(v, 1.5f, 3.0f);
                    a = fabsfAsm(((f32)(rand() & 0x7F) - 64.0f) / 12.8f) + 12.0f;
                    b = fabsfAsm(((f32)(rand() & 0x7F) - 64.0f) / 42.666668f) + 2.5f;
                    spawnDebris1Npc((s32)p, (s32)v, a, b, fabsfAsm(((f32)(rand() & 0x7F) - 64.0f) / 320.0f) + 0.2f);
                }
                sc2 = npc->scale * 35.0f;
                spawnSplineWalkerCraft(npc, sc2, sc2, 0xC);
                play3DSoundEvent(NULL, (void *)npc, (void *)npc->frame[3], 24.0f, 0.5f, 0, 0x26, 0x7F, 0x50);
            }
            destroyNpcSlotByIndex(self->unk16);
            return 1;
        }
        if (isNpcWithinActiveReferenceRange(npc->frame[0]) != 0) {
            npc->outOfRange = 0;
        } else if (++npc->outOfRange >= 0x15) {
            destroyNpcSlotByIndex(self->unk16);
            return 1;
        }
        destroyObjectOwnedNpcSlot(npc->obj);
        if (npc->dat.unk00 != 0xFF) {
            walkDatTreeAndScaleLeafByFloat(&npc->dat, (s32)npc->mesh, *(f32 *)arg2);
        }
        return 1;
    case 4:
        radarDishPoseTop(npc, npc->topMat, npc->topNode);
        radarDishPoseDish(npc, npc->dishMat, npc->dishNode);
        mat34CrossRowsAndCopyPos(npc->mesh->meshdef0[0].mtx, npc->frame, npc->scale);
        if (addNpcToVisibilityBucket(*(struct UnkRenderCtx **)arg2, npc->mesh, npc->frame[0], npc->radius) != 0 &&
            npc->dat.unk00 != 0xFF) {
            walkDatTreeAndVisitChildren(&npc->dat, (void *)npc->mesh, arg2);
        }
        if (npc->audioOn != 0) {
            updateActive3DAudioSource((void *)npc->audio, (void *)npc, (void *)npc->frame[3], 0x64);
        }
        return 1;
    case 5:
        {
            struct RadarDishHit *hit = arg2;

            if (getNpcCurrentHealth(npc->obj) > 0) {
                extrapolateNpcPositionForCurrentMode(arg2);
                play3DSoundEvent(NULL, (void *)npc, (void *)npc->frame[3], 20.0f, 0.5f, 0, 0x2A, 0x7F, 0x50);
                if (getObjectDetailLevel(npc->obj) == 1 && D_main_bss_80130B39 == 0) {
                    func_mission_overlay_800EFD6C(500);
                }
                if (dealDamageToNpc(npc->obj, hit->unk06) <= 0) {
                    npc->state = 2;
                    unregisterAndFreeNpcSlot(npc->slots[0], self);
                    unregisterAndFreeNpcSlot(npc->slots[1], self);
                    unregisterAndFreeNpcSlot(npc->slots[2], self);
                    if (npc->slots[3] != 0xFFFF) {
                        unregisterAndFreeNpcSlot(npc->slots[3], self);
                    }
                    popNpcSlotFromTail(D_main_bss_80139560[10], self);
                    datItemSetObjectiveBooleanCount(npc->tmpl->objective[2], npc->tmpl->objective[3],
                                                    npc->tmpl->objective[0], npc->tmpl->objective[1],
                                                    npc->tmpl->objective[4], npc->tmpl->objective[5]);
                    tallyMidDetailObject(self);
                    clearPendingChildNpc(npc->obj);
                    setObjectFlagBit4((void *)self);
                    if (npc->audioOn == 1) {
                        npc->audioOn = 0;
                        factor5RemoveListNode((void *)npc->audio);
                    }
                }
            }
            if (hit->unk00 != 0xFFFF) {
                destroyNpcSlotByIndex(hit->unk00);
            }
        }
        return 1;
    case 7:
        dispatchSlotAction5IfActive((s32)self, arg2);
        return 1;
    }
    return 1;
}

struct UnkMinimalNpcStats {
    u8 pad00[0x6C];
    u8 unk6C[0x20];
    s32 unk8C;
    u8 pad90[4];
    f32 unk94;
    u8 pad98[8];
    f32 unkA0;
    f32 unkA4;
};

struct UnkMinimalNpcCtx {
    u8 pad00[0x34];
    struct UnkMinimalNpcStats *unk34;
    void *unk38;
    u8 pad3C[0x24];
    f32 unk60;
    u8 pad64[0x4D];
    u8 unkB1;
};

struct UnkMinimalNpcOwner {
    u8 pad0[4];
    struct UnkMinimalNpcCtx *unk4;
};


void npcInitMinimalNoAnim(struct UnkMinimalNpcOwner *arg0) {
    struct UnkMinimalNpcCtx *ctx = arg0->unk4;

    ctx->unkB1 = 1;
    ctx->unk60 = ctx->unk34->unk94;
    setNpcHealth(ctx->unk38, ctx->unk34->unk6C, ctx->unk34);
    initActorMotionParams(ctx->unk38, ctx->unk34->unkA0, ctx->unk34->unkA4, 0.0f, 0.0f);
    setObjectDetailLevel(ctx->unk38, ctx->unk34->unk8C);
}

INCLUDE_ASM("asm/nonmatchings/mission_overlay/npc_radar_dish", fake_func_800DD2C4);

/* Garbage words in the rodata alignment padding after the last literal. */
__asm__(".section .rodata\n"
        ".word 0x3C018005, 0xC422FE50, 0x46020003\n"
        ".section .text\n");
