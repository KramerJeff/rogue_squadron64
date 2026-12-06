#include "common.h"

#include "mission_overlay/player_awing.h"
#include "PR/ultratypes.h"
#include "player.h"
#include "main/npc_cues_emitters.h"
#include "main/math_vec_trig.h"
#include "main/mesh_objects.h"
#include "main/npc_slots.h"
#include "main/bss_80139020.h"
#include "main/main_heap.h"
#include "main/bss_80130B10.h"
#include "mission_overlay/player_craft_physics.h"
#include "mission_overlay/hud_targeting.h"
#include "mission_overlay/craft_animation_slots.h"
#include "main/craft_npc_spawning.h"
#include "main/streamed_voices_3d_audio.h"
#include "main/192E0.h"
#include "main/matrix_frame_math.h"
#include "mission_overlay/player_xwing.h"
#include "mission_overlay/player_hud_tracking.h"
#include "controller_settings.h"
#include "hob.h"
#include "main/object_collision.h"

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/player_awing", D_mission_overlay_800A5990);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/player_awing", D_mission_overlay_800A5998);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/player_awing", D_mission_overlay_800A59A0);

extern s32 D_main_bss_80130B58;

void playerAwingInit(s32 *arg0, s32 arg1, s32 arg2) {
    struct inner_player_struct *p = &gPlayers[arg1].inner;
    f32 hp;
    f32 a, b, c, d, e, f, g, h, i, j, k, l, m, n, o;

    p->unk180.flags = arg2;
    arg0[0] = arg1;
    p->unk0B4 = 2;
    initPlayerCraftMovementMode(p);
    hp = 75.0f;
    if (D_main_bss_80130B58 & 0x40) {
        hp = 40.0f;
    }
    a = 0.046875f;
    b = 3.0f;
    c = 0.03125f;
    d = 1.6f;
    e = 1.8f;
    f = 15.0f;
    g = 10.0f;
    h = -40.0f;
    i = -38.23f;
    j = 40.0f;
    k = 65.0f;
    l = 180.0f;
    m = 0.75f;
    n = 2.0f;
    o = 0.1f;
    p->currentHealth = hp;
    p->maxHealth = hp;
    p->unk0CC[28] = 0.0f;
    p->unk0CC[32] = 0.0f;
    p->unk0CC[20] = 0.0f;
    p->unk0CC[3] = 0.0f;
    p->unk0CC[4] = 0.0f;
    p->unk0CC[5] = 0.0f;
    p->blaster_to_fire = 0;
    p->unk0CC[7] = b;
    p->unk0CC[8] = b;
    p->unk0CC[9] = a;
    p->unk0CC[10] = c;
    p->unk0CC[11] = d;
    p->unk0CC[12] = e;
    p->unk0CC[14] = f;
    p->unk0CC[15] = g;
    p->unk0CC[17] = h;
    p->unk0CC[18] = i;
    p->unk0CC[19] = j;
    p->unk0CC[21] = k;
    p->unk0CC[22] = l;
    p->unk0CC[25] = m;
    p->unk0CC[26] = n;
    p->unk0CC[27] = 20.0f;
    p->unk0CC[29] = g;
    p->unk0CC[30] = 60.0f;
    p->unk0CC[31] = g;
    p->unk0CC[33] = 5.0f;
    p->unk0CC[34] = 50.0f;
    p->unk0CC[23] = o;
    p->unk0CC[24] = o;
    ((u8 *)arg0)[0x48] = 0;
    p->unk160[0] = 0.0f;
    p->unk160[1] = o;
    p->unk160[2] = 0.4f;
    p->unk170[0] = 0.0f;
    p->unk170[1] = o;
    arg0[3] = (s32)lookupHmtMaterialByName((struct UnkHmtOwner *)p->object, "f_trns_l", arg0 + 1);
    arg0[4] = (s32)lookupHmtMaterialByName((struct UnkHmtOwner *)p->object, "f_trns_r", arg0 + 2);
    arg0[7] = (s32)lookupHmtMaterialByName((struct UnkHmtOwner *)p->object, "rot_b", arg0 + 5);
    arg0[8] = (s32)lookupHmtMaterialByName((struct UnkHmtOwner *)p->object, "rot_a", arg0 + 6);
    arg0[11] = (s32)lookupHmtMaterialByName((struct UnkHmtOwner *)p->object, "l_gn_trn", arg0 + 9);
    arg0[12] = (s32)lookupHmtMaterialByName((struct UnkHmtOwner *)p->object, "r_gn_trn", arg0 + 10);
    *(u16 *)(arg0 + 13) = 0xFFFF;
    arg0[14] = 0;
    arg0[15] = 0;
}

typedef struct {
    s32 playerIndex;          /* 0x00 */
    struct meshdef0 *trailNode0; /* 0x04 */
    struct meshdef0 *trailNode1; /* 0x08 */
    u8 *trailObj0;              /* 0x0C */
    u8 *trailObj1;              /* 0x10 */
    struct meshdef0 *trailNode2; /* 0x14 */
    struct meshdef0 *trailNode3; /* 0x18 */
    u8 *trailObj2;              /* 0x1C */
    u8 *trailObj3;              /* 0x20 */
    struct meshdef0 *nodeL;   /* 0x24 */
    struct meshdef0 *nodeR;   /* 0x28 */
    u8 *objL;                 /* 0x2C */
    u8 *objR;                 /* 0x30 */
    u16 lockTarget;           /* 0x34 */
    u8 pad36[2];              /* 0x36 */
    f32 angle;                /* 0x38 */
    f32 targetAngle;          /* 0x3C */
    f32 aimL;                 /* 0x40 */
    f32 aimR;                 /* 0x44 */
    u8 missileSide;           /* 0x48 */
} AwingState;

typedef struct {
    f32 m[4][3];
} AwingMtx;

extern f32 D_mission_overlay_80109888;
extern f32 D_mission_overlay_80109898[];
extern f32 D_mission_overlay_801098A4[];

static inline void poseAwingNode(u8 *obj, struct meshdef0 *node, f32 angle) {
    f32 (*mtx)[3] = (f32 (*)[3])(obj + 0x1C);

    clearVec4QuadStruct(mtx);
    if (node->flags & 1) {
        addVec3At0x24(mtx, -node->somevector0[0], -node->somevector0[1], -node->somevector0[2]);
    }
    if (node->flags & 2) {
        applyScaleToMat3x4(mtx, node->somevector1[0], node->somevector1[1], node->somevector1[2]);
    }
    if (node->flags & 4) {
        composeQuatToMat3x4(mtx, node->somequat0);
    }
    composeRotationMatrixSlot0(mtx, angle);
    if ((node->flags & 9) == 9) {
        addVec3At0x24(mtx, node->somevector2[0] + node->somevector0[0], node->somevector2[1] + node->somevector0[1],
                      node->somevector2[2] + node->somevector0[2]);
    } else if ((node->flags & 9) == 8) {
        addVec3At0x24(mtx, node->somevector2[0], node->somevector2[1], node->somevector2[2]);
    } else if (node->flags & 1) {
        addVec3At0x24(mtx, node->somevector0[0], node->somevector0[1], node->somevector0[2]);
    }
}

static inline void poseAwingTrailNode(u8 *obj, struct meshdef0 *node, f32 angle) {
    f32 (*mtx)[3] = (f32 (*)[3])(obj + 0x1C);

    clearVec4QuadStruct(mtx);
    if (node->flags & 1) {
        addVec3At0x24(mtx, -node->somevector0[0], -node->somevector0[1], -node->somevector0[2]);
    }
    if (node->flags & 2) {
        applyScaleToMat3x4(mtx, node->somevector1[0], node->somevector1[1], node->somevector1[2]);
    }
    if (node->flags & 4) {
        composeQuatToMat3x4(mtx, node->somequat0);
    }
    composeRotationMatrixSlot1(mtx, angle);
    if ((node->flags & 9) == 9) {
        addVec3At0x24(mtx, node->somevector2[0] + node->somevector0[0], node->somevector2[1] + node->somevector0[1],
                      node->somevector2[2] + node->somevector0[2]);
    } else if ((node->flags & 9) == 8) {
        addVec3At0x24(mtx, node->somevector2[0], node->somevector2[1], node->somevector2[2]);
    } else if (node->flags & 1) {
        addVec3At0x24(mtx, node->somevector0[0], node->somevector0[1], node->somevector0[2]);
    }
}

extern struct {
    f32 v[0x2A0 / 4];
} D_main_bss_8013800C[];
void updatePlayerCraftPhysics(struct inner_player_struct *, f32);
void computeBootConfigScaledVec4(s32, f32, f32, void *, f32, f32);

void resetEngineTrailQuads(AwingState *arg0, f32 dt) {
    struct inner_player_struct *p;
    f32 v;

    p = &gPlayers[arg0->playerIndex].inner;
    if (gPlayers[p->unk0B8].inner.unk180.flags & 1) {
        v = p->unk0CC[8];
        if (D_main_bss_80130B88[arg0->playerIndex].button & D_mission_overlay_8010BE18[arg0->playerIndex].asStruct.brakes1) {
            v -= 0.09375f;
        }
        if (v < 2.25f) {
            v = 2.25f;
        }
        if (D_main_bss_80130B88[arg0->playerIndex].button & D_mission_overlay_8010BE18[arg0->playerIndex].asStruct.thrust) {
            v += 0.09375f;
            if (!getCraftAnimationSlotFlag(0)) {
                setCraftAnimationSlotParams(0, 1, 0.0f);
            }
        } else if (getCraftAnimationSlotFlag(0) == 1) {
            if (getCraftAnimationSlotValue(0) == 0.0f) {
                setCraftAnimationSlotParams(0, 1, 0.5f);
            }
        }
        if (!(D_main_bss_80130B88[arg0->playerIndex].button & D_mission_overlay_8010BE18[arg0->playerIndex].asStruct.brakes1) &&
            !(D_main_bss_80130B88[arg0->playerIndex].button & D_mission_overlay_8010BE18[arg0->playerIndex].asStruct.thrust)) {
            if (p->unk0CC[7] < 3.0f) {
                v += 0.09375f;
                if (3.0f < v) {
                    v = 3.0f;
                }
            }
        }
        if (5.625f < v) {
            v = 5.625f;
        }
        p->unk0CC[8] = v;
        if (p->unk0CC[9] < v - p->unk0CC[7]) {
            p->unk0CC[7] = p->unk0CC[7] + p->unk0CC[9];
        } else {
            p->unk0CC[7] = v;
        }
        if (v - p->unk0CC[7] < -p->unk0CC[10]) {
            p->unk0CC[7] = p->unk0CC[7] - p->unk0CC[10];
        } else {
            p->unk0CC[7] = v;
        }
    }
    updatePlayerCraftPhysics(p, dt);
    computeBootConfigScaledVec4(arg0->playerIndex, 0.28125f, 0.28125f, &D_main_bss_8013800C[arg0->playerIndex],
                                (p->unk0CC[7] - 2.25f) / 3.375f + 1.5f, dt);
    if (!(D_main_bss_80130B88[arg0->playerIndex].button & D_mission_overlay_8010BE18[arg0->playerIndex].asStruct.look_around) &&
        !(D_main_bss_80130B88[arg0->playerIndex].button & D_mission_overlay_8010BE18[arg0->playerIndex].asStruct.roll)) {
        poseAwingTrailNode(arg0->trailObj0, arg0->trailNode0, D_mission_overlay_8010BDD8[p->unk0B8][0] * -20.25f * 0.5f);
        poseAwingTrailNode(arg0->trailObj2, arg0->trailNode2, D_mission_overlay_8010BDD8[p->unk0B8][0] * -31.5f * 0.5f);
        poseAwingTrailNode(arg0->trailObj1, arg0->trailNode1, D_mission_overlay_8010BDD8[p->unk0B8][0] * -20.25f * 0.5f);
        poseAwingTrailNode(arg0->trailObj3, arg0->trailNode3, D_mission_overlay_8010BDD8[p->unk0B8][0] * -31.5f * 0.5f);
    }
}

typedef struct {
    f32 x, y, z;
} LockV3;
typedef struct {
    LockV3 pos; /* 0x00 */
    LockV3 dir; /* 0x0C */
    LockV3 up;  /* 0x18 */
} LockFrame;
extern u16 D_mission_overlay_80109874[];

u16 acquireLockOnTarget(LockFrame *arg0, LockV3 *arg1, u16 arg2, f32 arg3, f32 arg4, f32 arg5, u8 arg6) {
    LockV3 d;
    LockV3 aim;
    LockV3 pos;
    LockV3 origin;
    struct findActiveNpcInSlotChain_arg1 iter;
    struct D_80130BB8_type *ctx;
    s32 i;
    u16 idx;
    u16 best;
    f32 bestScore;
    f32 minDist;
    f32 dist;
    f32 dot;
    f32 t;

    minDist = arg3 * 0.1f;
    origin.x = arg0->pos.x - arg0->dir.x * minDist;
    origin.y = arg0->pos.y - arg0->dir.y * minDist;
    origin.z = arg0->pos.z - arg0->dir.z * minDist;
    best = 0xFFFF;
    arg3 *= 1.1f;
    for (i = 0; D_mission_overlay_80109874[i] != 0xFFFF; i++) {
        idx = findActiveNpcInSlotChain(D_main_bss_80139560[D_mission_overlay_80109874[i]], &iter);
        while (idx != 0xFFFF) {
            ctx = getNpcContextByIndex(idx);
            if (!(ctx->unk14 & 0x100)) {
                if (ctx->unk0C != 0) {
                    transformMeshPartIntoWorld((struct D_main_bss_801394E8_type *)ctx->unk0C, (f32 *)&pos);
                } else {
                    pos = *(LockV3 *)ctx->unk08;
                }
                d.x = pos.x - origin.x;
                d.y = pos.y - origin.y;
                d.z = pos.z - origin.z;
                dist = vec3Length((f32 *)&d);
                if (dist < arg3 && minDist < dist) {
                    d.x /= dist;
                    d.y /= dist;
                    d.z /= dist;
                    if (arg5 != 0.0f) {
                        t = dist / arg5;
                        aim.x = pos.x + ((f32 *)ctx->unk08)[9] * t;
                        aim.y = pos.y + ((f32 *)ctx->unk08)[10] * t;
                        aim.z = pos.z + ((f32 *)ctx->unk08)[11] * t;
                        d.x = aim.x - origin.x;
                        d.y = aim.y - origin.y;
                        d.z = aim.z - origin.z;
                        normalize_vector((f32 *)&d);
                    } else {
                        aim = pos;
                    }
                    dot = vec3Dot((f32 *)&d, (f32 *)&arg0->dir);
                    if (arg4 < dot) {
                        switch (arg6) {
                        case 1:
                            if (vec3Dot((f32 *)&arg0->up, (f32 *)&d) > 0.0f) {
                                goto next;
                            }
                            break;
                        case 2:
                            if (vec3Dot((f32 *)&arg0->up, (f32 *)&d) < 0.0f) {
                                goto next;
                            }
                            break;
                        }
                        if (idx == arg2) {
                            *arg1 = aim;
                            return idx;
                        }
                        dist *= (1.0f - dot) * 180.0f + 1.0f;
                        if (best == 0xFFFF || !(bestScore < dist)) {
                            best = idx;
                            bestScore = dist;
                            *arg1 = aim;
                        }
                    }
                }
            }
        next:
            idx = revalidateNpcSlotIterator(&iter);
        }
    }
    return best;
}


typedef struct {
    u8 pad0[4];
    struct { u8 pad[4]; u16 unk4; } *unk4;
} ImpactAux;
typedef struct {
    f32 x;
    f32 y;
    f32 z;
} ImpV3;
extern u8 D_main_bss_80138D18[];
extern f32 D_mission_overlay_80109880[][3];
extern f32 D_mission_overlay_80109800[3];
void accumulateVectorInObjectFrame(f32 *, f32 *, void *);

void emitTexturedImpactEffect(u8 *arg0, s32 arg1, ImpV3 *arg2) {
    f32 m[4][3];
    ImpV3 sp50;
    f32 sp60[4];
    struct inner_player_struct *o;
    s32 bit;
    f32 v;
    char *name;

    o = &gPlayers[*(s32 *)arg0].inner;
    if (arg1 & 1) {
        lookupHmtTextureByName((s32)o->object, "b", 0, m[0], 0, 0);
    } else {
        lookupHmtTextureByName((s32)o->object, "a", 0, m[0], 0, 0);
    }
    if (((ImpactAux *)(D_main_bss_80138D18 + *(s32 *)arg0 * 0x144))->unk4->unk4 == 3) {
        bit = arg1 & 1;
        accumulateVectorInObjectFrame(m[0], D_mission_overlay_80109880[bit], o);
        if (bit != 0) {
            v = *(f32 *)(arg0 + 0x44);
            if (v > 0.0f) {
                if (v < 18.0f) {
                    quatFromAxisAngle(sp60, m[2], -v * 0.8f);
                    sp50 = *(ImpV3 *)m[1];
                    rotateVec3ByQuat(sp60, (f32 *)&sp50, m[1]);
                }
            }
        } else {
            v = *(f32 *)(arg0 + 0x40);
            if (v < 0.0f) {
                if (v > -18.0f) {
                    quatFromAxisAngle(sp60, m[2], -v * 0.8f);
                    sp50 = *(ImpV3 *)m[1];
                    rotateVec3ByQuat(sp60, (f32 *)&sp50, m[1]);
                }
            }
        }
    }
    dispatchCueByCategory(0, o->unk0B6, m[0], D_mission_overlay_80109800, 1, 15.0f, o->blasterDamageMultiplier);
    *arg2 = *(ImpV3 *)m[0];
}

void updateEngineThrustEffect(AwingState *arg0, f32 dt) {
    AwingMtx sp28;
    AwingMtx sp58;
    LockV3 sp88;
    LockV3 sp98;
    ImpV3 spA8;
    LockV3 spB8;
    LockV3 spC8;
    u16 spD8[2];
    struct inner_player_struct *p;
    u16 lock;

    p = &gPlayers[arg0->playerIndex].inner;
    if (gPlayers[p->unk0B8].inner.unk180.flags & 1) {
        if (p->unk160[0] > 0.0f) {
            p->unk160[0] = p->unk160[0] - dt;
        } else if (D_main_bss_80130B88[arg0->playerIndex].button & D_mission_overlay_8010BE18[arg0->playerIndex].asStruct.fire_blasters) {
            if (gPlayers[arg0->playerIndex].inner.fire_mode == 1) {
                p->unk160[0] = p->unk160[0] + p->unk160[2];
                emitTexturedImpactEffect((u8 *)arg0, p->blaster_to_fire, &spA8);
                play3DSoundEvent(0, (struct Unk3DVecCopy *)&spA8, (struct Unk3DVecCopy *)p->frame.v.vel, 20.0f, 0.2f, 0, 2, 0x5A, 0x28);
                emitTexturedImpactEffect((u8 *)arg0, p->blaster_to_fire + 1, &spA8);
                play3DSoundEvent(0, (struct Unk3DVecCopy *)&spA8, (struct Unk3DVecCopy *)p->frame.v.vel, 20.0f, 0.2f, 0, 2, 0x5A, 0x28);
                p->blaster_to_fire ^= 2;
            } else {
                p->unk160[0] = p->unk160[0] + p->unk160[1];
                emitTexturedImpactEffect((u8 *)arg0, p->blaster_to_fire, &spA8);
                p->blaster_to_fire = (p->blaster_to_fire + 1) & 1;
                play3DSoundEvent(0, (struct Unk3DVecCopy *)&spA8, (struct Unk3DVecCopy *)p->frame.v.vel, 20.0f, 0.2f, 0, 2, 0x5A, 0x28);
            }
        }
        if (tickHudInstanceTargetingAndSpawns(0, dt, p->frame.f, (void *)p->object, (D_main_bss_80130B88[arg0->playerIndex].button & 0xFF) & (u8)D_mission_overlay_8010BE18[arg0->playerIndex].asStruct.fire_secondary, spD8, p->unk0B6)) {
            dispatchHudInstanceWeaponEffect(0, p->unk0B6, p->frame.f, (void *)p->object, p->unk178, arg0->missileSide, spD8[0]);
            arg0->missileSide ^= 1;
        }
        if (D_main_bss_80130B88[arg0->playerIndex].button & D_mission_overlay_8010BE18[arg0->playerIndex].asStruct.fire_mode) {
            p->blaster_to_fire = 0;
            p->fire_mode ^= 1;
        }
    }
    lock = acquireLockOnTarget((LockFrame *)&p->frame, &sp98, arg0->lockTarget, 10.0f, 0.9659258f, 15.0f, 0);
    spD8[0] = lock;
    if (lock == 0xFFFF) {
        goto zero;
    }
    {
        arg0->lockTarget = lock;
        mat34CrossRowsAndCopyPos(sp28.m, p->frame.m, 1.0f);
        if (((ImpactAux *)(D_main_bss_80138D18 + arg0->playerIndex * 0x144))->unk4->unk4 == 3) {
            // needed to match: with one plain block, cse skips around it and then reuses &sp98 from the
            // acquireLockOnTarget call (a saved register up to transformVec3ByMat34). Two identical arms give the
            // block a label, which stops the skip; the jump pass merges the arms again, so no code is added.
            if (arg0 != NULL) {
                sp28.m[3][0] += p->frame.v.fwd[0] * D_mission_overlay_80109888;
                sp28.m[3][1] += p->frame.v.fwd[1] * D_mission_overlay_80109888;
                sp28.m[3][2] += p->frame.v.fwd[2] * D_mission_overlay_80109888;
            } else {
                sp28.m[3][0] += p->frame.v.fwd[0] * D_mission_overlay_80109888;
                sp28.m[3][1] += p->frame.v.fwd[1] * D_mission_overlay_80109888;
                sp28.m[3][2] += p->frame.v.fwd[2] * D_mission_overlay_80109888;
            }
        }
        mat3x3InverseInto(sp58.m, sp28.m);
        transformVec3ByMat34(sp58.m, (f32 *)&sp98, (f32 *)&sp88);
        if (!(vec3Length((f32 *)&sp88) <= 0.0f)) {
            spC8.x = sp88.x + -0.4f;
            spC8.y = 0.0f;
            spC8.z = sp88.z;
            normalize_vector((f32 *)&spC8);
            arg0->aimL = sinfApprox(vec3Dot((f32 *)&spC8, D_mission_overlay_801098A4)) * 57.295776f;
            spB8.x = sp88.x + 0.4f;
            spB8.y = 0.0f;
            spB8.z = sp88.z;
            normalize_vector((f32 *)&spB8);
            arg0->aimR = sinfApprox(vec3Dot((f32 *)&spB8, D_mission_overlay_801098A4)) * 57.295776f;
            sp88.x = 0.0f;
            normalize_vector((f32 *)&sp88);
            arg0->targetAngle = sinfApprox(vec3Dot((f32 *)&sp88, D_mission_overlay_80109898)) * 57.295776f;
            goto smooth;
        }
    }
zero:
    arg0->targetAngle = arg0->aimL = arg0->aimR = 0.0f;
smooth:
    if (arg0->angle < arg0->targetAngle) {
        arg0->angle = arg0->angle + dt * 21.0f;
        if (arg0->targetAngle < arg0->angle) {
            arg0->angle = arg0->targetAngle;
        }
    } else {
        arg0->angle = arg0->angle - dt * 21.0f;
        if (arg0->angle < arg0->targetAngle) {
            arg0->angle = arg0->targetAngle;
        }
    }
    poseAwingNode(arg0->objL, arg0->nodeL, arg0->angle);
    poseAwingNode(arg0->objR, arg0->nodeR, arg0->angle);
    tickCraftAnimationSlot(0, dt);
}

extern u32 D_mission_overlay_8010CA1C;
extern u8 D_mission_overlay_8010986C[];

void playerAwingInit(s32 *, s32, s32);
void tryPlaySpatialSoundWithGates(struct inner_player_struct *, void *);
s32 attached3DSoundEmitterNpcHandler();
s32 attachedMeshOverlayNpcHandler();

s32 playerAwingUpdate(struct D_80130BB8_type *self, u16 arg1, u32 *arg2) {
    s32 *state = (s32 *)self->unk04;
    struct inner_player_struct *p;
    s32 hasSlot;
    u16 args[2];
    f32 *spawnArgs;

    if (arg1 != 2 && (D_mission_overlay_8010CA1C & 4)) {
        return 1;
    }
    switch (arg1) {
    case 1:
        spawnArgs = (f32 *)arg2;
        state = rs_malloc(0x4C, 0);
        self->unk04 = state;
        p = &gPlayers[(s32)*(f32 *)arg2].inner;
        p->object = walkMeshdef0List("awing");
        p->unk0B6 = self->unk16;
        self->unk0C = (u32)p->object;
        self->unk08 = p->frame.f;
        if (0.0f <= *(f32 *)arg2) {
            gPlayers[(s32)*(f32 *)arg2].unk002 = self->unk16;
            p->unk0B8 = (s32)*(f32 *)arg2;
            hasSlot = 1;
        } else {
            hasSlot = 0;
        }
        loadPlayerStartPosition(p, NULL);
        playerAwingInit(state, (s32)*spawnArgs, hasSlot);
        p->unk178 = refreshPlayerSecondaryWeaponHud(0);
        allocateCraftAnimationStateForSlot((u8 *)p, 0, (struct CraftAnimList *)D_mission_overlay_8010986C);
        popNpcSlotFromTail(D_main_bss_80139560[1], self);
        popNpcSlotFromTail(D_main_bss_80139560[14], self);
        p->unk0BC = allocateAndInitCraftNpcContext(0.125f, 0.125f, 0);
        args[0] = self->unk16;
        args[1] = p->unk0B4;
        spawnNpcOfType((npc_update)attached3DSoundEmitterNpcHandler, args, 1, 0x64);
        spawnNpcOfType((npc_update)attachedMeshOverlayNpcHandler, &self->unk16, 1, 0x64);
        return 1;
    case 12:
        p = &gPlayers[*state].inner;
        p->unk184 = 2.0f;
        p->unk180.flags = (p->unk180.flags & 0xFFDF) | 0x40;
        loadPlayerStartPosition(p, p->frame.v.pos);
        playerAwingInit(state, p->unk0B8, 0x40);
        resetTransientPlayerStateFlags();
        resetCraftAnimationStateForSlot(0);
        return 1;
    case 2:
        p = &gPlayers[*state].inner;
        destroySceneNpcsAndUnlink(p);
        cancelSceneQueueHandle(p);
        rs_free(p->unk0BC);
        releaseMeshAsset((struct D_main_bss_801394E8_type *)p->object);
        teardownHudInstancesAndUnbindNpcs();
        freePlayerAuxBuffersIfActive(0);
        return 1;
    case 3:
        resetEngineTrailQuads((AwingState *)state, *(f32 *)arg2);
        updateEngineThrustEffect((AwingState *)state, *(f32 *)arg2);
        return 1;
    case 5:
        tryPlaySpatialSoundWithGates(&gPlayers[*state].inner, arg2);
        if (*(u16 *)arg2 != 0xFFFF) {
            destroyNpcSlotByIndex(*(u16 *)arg2);
        }
        return 1;
    case 4:
        p = &gPlayers[*state].inner;
        enqueueMeshTypeForCleanup((struct UnkCleanupMesh *)p->object);
        if (!(p->unk180.flags & 0x100)) {
            if (((ImpactAux *)(D_main_bss_80138D18 + p->unk0B8 * 0x144))->unk4->unk4 != 3) {
                addNpcToVisibilityBucket((struct UnkRenderCtx *)arg2[0], (struct D_main_bss_801394E8_type *)p->object, p->frame.v.pos, 1.0f);
                if (!(p->unk180.flags & 0x80)) {
                    advanceNpcOnCurvedPath((struct CraftNode **)arg2[2], (void *)arg2[0], (struct BankingBasis *)&p->frame, (struct CraftNpcCtx *)p->unk0BC);
                }
            }
            updatePlayerHudFrame(0, arg2, p->frame.f);
        }
        return 1;
    }
    return 1;
}

u16 findLockOnTarget(void *arg0, void *arg1, u16 arg2, f32 arg3, f32 arg4, f32 arg5) {
    return acquireLockOnTarget(arg0, arg1, arg2, arg3, arg4, arg5, 0);
}

INCLUDE_ASM("asm/nonmatchings/mission_overlay/player_awing", fake_func_800B75C4);

// Alignment padding after the last literal (2.0f) of playerAwingUpdate.
const u32 rodata_pad_0B64C0[] = { 0x93C20000, 0x24430001 };
