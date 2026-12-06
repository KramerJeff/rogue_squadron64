#include "common.h"
#include "PR/ultratypes.h"
#include "main/npc_slots.h"
#include "main/craft_npc_spawning.h"
#include "player.h"
#include "mission_overlay/player_craft_physics.h"
#include "mission_overlay/cinematic_camera.h"
#include "main/math_vec_trig.h"
#include "main/192E0.h"
#include "main/mesh_objects.h"
#include "main/npc_cues_emitters.h"
#include "main/streamed_voices_3d_audio.h"
#include "game_settings.h"
#include "controller_settings.h"
#include "main/bss_80130B10.h"
#include "mission_overlay/player_hud_tracking.h"
#include "mission_overlay/player_awing.h"
#include "mission_overlay/player_xwing.h"
#include "mission_overlay/mission_flow.h"
#include "mission_overlay/craft_animation_slots.h"
#include "main/effect_objects.h"
#include "main/musyx_synth.h"
#include "main/random_numbers.h"
#include "main/main_heap.h"
#include "main/bss_80139020.h"
#include "mission_overlay/hud_targeting.h"

struct SnowSpeederState {
    s32 playerIndex;   /* 0x00 */
    f32 unk04;         /* 0x04: left flap (brakes2) timer, 0 to 0.5 */
    f32 unk08;         /* 0x08: right flap (brakes3) timer, 0 to 0.5 */
    u8 *unk0C;         /* 0x0C: "botrns_l" material; its 4x3 transform is at +0x1C */
    u8 *unk10;         /* 0x10: "botrns_r" */
    u8 *unk14;         /* 0x14: "uptrns_l" */
    u8 *unk18;         /* 0x18: "uptrns_r" */
    struct meshdef0 *unk1C; /* 0x1C: the node lookupHmtMaterialByName returns with each material */
    struct meshdef0 *unk20; /* 0x20 */
    struct meshdef0 *unk24; /* 0x24 */
    struct meshdef0 *unk28; /* 0x28 */
    u8 unk2C;          /* 0x2C */
    u8 unk2D;          /* 0x2D */
    u8 unk2E;          /* 0x2E */
    u8 unk2F;          /* 0x2F */
    f32 unk30[4][3];   /* 0x30 */
    u8 pad60[0x90];    /* 0x60 */
    u16 unkF0;         /* 0xF0 */
    u8 padF2[2];       /* 0xF2 */
    s32 unkF4;         /* 0xF4 */
    f32 unkF8;         /* 0xF8 */
    f32 unkFC[3];      /* 0xFC */
    u8 unk108[2];      /* 0x108 */
    u8 unk10A;         /* 0x10A */
    u8 pad10B;
    u16 unk10C;        /* 0x10C */
    u8 pad10E[2];      /* 0x10E */
    f32 unk110[3];     /* 0x110 */
    u8 unk11C;         /* 0x11C */
};


extern u8 D_main_8009EBBC;
void *lookupHmtMaterialByName(void *, char *, s32 *);

void playerSnowSpeederInit(void *argv, s32 arg1, s16 arg2) {
    struct SnowSpeederState *st = argv;
    struct inner_player_struct *p = &gPlayers[arg1].inner;
    f32 v;
    f32 v2;
    u32 *gs;

    p->unk180.flags = arg2;
    st->playerIndex = arg1;
    p->unk0B4 = 4;
    initPlayerCraftMovementMode(p);
    v = 150.0f;
    if (gGameSettings.cheatCodeFlags[0] & 0x40) {
        v = 40.0f;
    }
    p->currentHealth = v;
    p->maxHealth = v;
    v = 1.3125f;
    if (st->unk2D == 0) {
        v = 2.625f;
    }
    p->unk0CC[7] = v;
    v = 1.3125f;
    if (st->unk2D == 0) {
        v = 2.625f;
    }
    p->unk0CC[8] = v;
    v = 0.059375f;
    if (st->unk2D == 0) {
        v = 0.11875f;
    }
    p->unk0CC[9] = v;
    v2 = 0.059375f;
    if (st->unk2D == 0) {
        v2 = 0.11875f;
    }
    p->unk0CC[11] = 1.4f;
    p->unk0CC[10] = v2;
    p->unk0CC[28] = 0.0f;
    p->unk0CC[32] = 0.0f;
    p->unk0CC[20] = 0.0f;
    p->unk0CC[3] = 0.0f;
    p->unk0CC[4] = 0.0f;
    p->unk0CC[5] = 0.0f;
    p->blaster_to_fire = 0;
    p->unk160[0] = 0.0f;
    p->unk170[0] = 0.0f;
    p->unk160[2] = 0.0f;
    p->unk170[1] = 0.0f;
    p->unk0CC[12] = 1.8f;
    p->unk0CC[14] = 15.0f;
    p->unk0CC[15] = 10.0f;
    p->unk0CC[16] = 1.0f;
    p->unk0CC[17] = -40.0f;
    p->unk0CC[18] = -40.0f;
    p->unk0CC[19] = 35.0f;
    p->unk0CC[21] = 35.0f;
    p->unk0CC[22] = 35.0f;
    p->unk0CC[25] = 0.75f;
    p->unk0CC[26] = 3.0f;
    p->unk0CC[27] = 20.0f;
    p->unk0CC[29] = 10.0f;
    p->unk0CC[30] = 60.0f;
    p->unk0CC[31] = 10.0f;
    p->unk0CC[33] = 5.0f;
    p->unk0CC[34] = 40.0f;
    p->unk0CC[23] = 0.2f;
    p->unk0CC[24] = 0.15f;
    p->unk160[1] = 0.137f;
    gs = arg1 + (u32 *)&gGameSettings;
    gs[3] &= 0xFEFFFFFF;
    st->unk04 = 0.0f;
    st->unk08 = 0.0f;
    /* the third argument receives the node pointer (the callee declares it s32 *) */
    st->unk0C = lookupHmtMaterialByName(p->object, "botrns_l", (s32 *)&st->unk1C);
    st->unk10 = lookupHmtMaterialByName(p->object, "botrns_r", (s32 *)&st->unk20);
    st->unk14 = lookupHmtMaterialByName(p->object, "uptrns_l", (s32 *)&st->unk24);
    st->unk18 = lookupHmtMaterialByName(p->object, "uptrns_r", (s32 *)&st->unk28);
    p->unk194 = 4;
    resetEffectSequenceState();
    st->unk2F = 0xFF;
    st->unk2C = 0;
    st->unk2D = 0;
    st->unk11C = 0;
    D_main_8009EBBC = 0;
    st->unk10C = 0xFFFF;
}

/* gPlayers[i].inner.unk250 (the craft's orientation matrix); the target names it as its own symbol */
extern struct {
    f32 m[0x2A0 / 4];
} D_main_bss_8013800C[];
void updatePlayerCraftPhysics(struct inner_player_struct *, f32);
void computeBootConfigScaledVec4(s32, f32, f32, void *, f32, f32);
f32 cosf(f32);

/* Speed limits; the tow cable (unk2D) halves them. */
#define SPEEDER_MAX(st) ((st)->unk2D == 0 ? 2.625f : 1.3125f)
#define SPEEDER_MIN(st) ((st)->unk2D == 0 ? 1.875f : 0.9375f)
#define SPEEDER_BOOST(st) ((st)->unk2D == 0 ? 3.5625f : 1.78125f)
#define SPEEDER_BTN(st, f) \
    (D_main_bss_80130B88[(st)->playerIndex].button & D_mission_overlay_8010BE18[(st)->playerIndex].asStruct.f)

/* Rebuilds one flap's transform (the material's matrix at +0x1C) from its node and a rotation angle. */
static inline void poseSpeederFlap(u8 *obj, struct meshdef0 *node, f32 angle) {
    f32 (*mtx)[3] = (f32 (*)[3])(obj + 0x1C);

    clearVec4QuadStruct(mtx);
    if (node->flags & 1) {
        addVec3At0x24(mtx, -node->somevector0[0], -node->somevector0[1], -node->somevector0[2]);
    }
    if (node->flags & 2) {
        applyScaleToMat3x4(mtx, node->somevector1[0], node->somevector1[1], node->somevector1[2]);
    }
    composeRotationMatrixSlot0(mtx, angle);
    if (node->flags & 4) {
        composeQuatToMat3x4(mtx, node->somequat0);
    }
    if ((node->flags & 9) == 9) {
        addVec3At0x24(mtx, node->somevector2[0] + node->somevector0[0], node->somevector2[1] + node->somevector0[1],
                      node->somevector2[2] + node->somevector0[2]);
    } else if ((node->flags & 9) == 8) {
        addVec3At0x24(mtx, node->somevector2[0], node->somevector2[1], node->somevector2[2]);
    } else if (node->flags & 1) {
        addVec3At0x24(mtx, node->somevector0[0], node->somevector0[1], node->somevector0[2]);
    }
}

/* gPlayers[i].inner and gPlayers[i].inner.unk250, addressed as the target does: player 0's field plus i player
 * strides in integer arithmetic (indexing gPlayers directly folds the offsets the other way round) */
#define SPEEDER_PLAYER_ADDR(i) ((s32)&gPlayers[0].inner + (i) * sizeof(struct player_struct))
#define SPEEDER_PLAYER_MTX(i) \
    ((struct PlayerMtx *)((s32)&gPlayers[0].inner.unk250 + (i) * sizeof(struct player_struct)))

/* Called with a literal k: the constant is substituted into the call and loaded with lui into a1. */
static inline void speederBootVec(struct SnowSpeederState *st, s32 idx, f32 k, f32 scale, f32 dt) {
    computeBootConfigScaledVec4(st->playerIndex, k, k, &D_main_bss_8013800C[idx], scale, dt);
}

void composeEffectObjectTransformMatrix(void *argv, f32 dt) {
    struct SnowSpeederState *st = argv;
    struct inner_player_struct *p = &gPlayers[st->playerIndex].inner;
    u8 down = 0;
    Vec3f v;
    Vec3f up;
    f32 spd;
    f32 rot;
    /* float temps shared by the speed step and the final clamp (one pseudo each, which sets their registers) */
    f32 t0;
    f32 t1;
    f32 t2;
    s32 i;
    f32 scale;

    if (*(u16 *)(SPEEDER_PLAYER_ADDR(p->unk0B8) + 0x180) & 1) { /* gPlayers[p->unk0B8].inner.unk180.flags */
        spd = p->unk0CC[8];
        v[0] = SPEEDER_PLAYER_MTX(p->unk0B8)->m[0][0];
        v[1] = SPEEDER_PLAYER_MTX(p->unk0B8)->m[1][0];
        v[2] = SPEEDER_PLAYER_MTX(p->unk0B8)->m[2][0];
        up[0] = 0.0f;
        up[1] = -1.0f;
        up[2] = 0.0f;
        if (vec3Dot(v, up) > 0.0f) {
            down = 1;
        }
        p->unk0CC[19] = 35.0f;
        if (SPEEDER_BTN(st, brakes2)) {
            spd = SPEEDER_MIN(st) + (SPEEDER_MAX(st) - SPEEDER_MIN(st)) / 3.0f;
            st->unk04 += dt;
            if (st->unk04 > 0.5f) {
                st->unk04 = 0.5f;
            }
            if (down && !SPEEDER_BTN(st, brakes3)) {
                p->unk0CC[19] = 60.0f;
            }
        } else {
            st->unk04 -= dt;
            if (st->unk04 < 0.0f) {
                st->unk04 = 0.0f;
            }
            p->unk0CC[19] = 35.0f;
        }
        if (SPEEDER_BTN(st, brakes3)) {
            spd = SPEEDER_MIN(st) + (SPEEDER_MAX(st) - SPEEDER_MIN(st)) / 3.0f;
            st->unk08 += dt;
            if (st->unk08 > 0.5f) {
                st->unk08 = 0.5f;
            }
            if (!down && !SPEEDER_BTN(st, brakes2)) {
                p->unk0CC[19] = 60.0f;
            }
        } else {
            st->unk08 -= dt;
            if (st->unk08 < 0.0f) {
                st->unk08 = 0.0f;
            }
        }
        if (SPEEDER_BTN(st, brakes2) && SPEEDER_BTN(st, brakes3)) {
            spd = SPEEDER_MIN(st);
        }
        poseSpeederFlap(st->unk0C, st->unk1C, st->unk04 * 2.0f * -90.0f);
        poseSpeederFlap(st->unk10, st->unk20, st->unk08 * 2.0f * -90.0f);
        if (!SPEEDER_BTN(st, look_around)) {
            rot = D_mission_overlay_8010BDD8[st->playerIndex][0];
            if (rot < 0.0f) {
                rot = 1.0f - cosf(-rot * 1.5707964f);
                poseSpeederFlap(st->unk14, st->unk24, rot * 45.0f);
                poseSpeederFlap(st->unk18, st->unk28, 0.0f);
            } else {
                rot = 1.0f - cosf(rot * 1.5707964f);
                poseSpeederFlap(st->unk14, st->unk24, 0.0f);
                poseSpeederFlap(st->unk18, st->unk28, rot * 45.0f);
            }
        } else {
            poseSpeederFlap(st->unk14, st->unk24, 0.0f);
            poseSpeederFlap(st->unk18, st->unk28, 0.0f);
        }
        if (SPEEDER_BTN(st, thrust)) {
            spd = SPEEDER_BOOST(st);
        }
        if (!SPEEDER_BTN(st, brakes3) && !SPEEDER_BTN(st, brakes2) && !SPEEDER_BTN(st, thrust)) {
            if (p->unk0CC[7] < SPEEDER_MAX(st)) {
                spd = SPEEDER_MAX(st);
            }
        }
        if (spd < SPEEDER_MIN(st)) {
            spd = SPEEDER_MIN(st);
        }
        if (SPEEDER_BOOST(st) < spd) {
            spd = SPEEDER_BOOST(st);
        }
        p->unk0CC[8] = spd;
        t1 = p->unk0CC[7];
        t0 = p->unk0CC[9];
        if (t0 < spd - t1) {
            p->unk0CC[7] = t1 + t0;
        } else {
            p->unk0CC[7] = spd;
        }
        t2 = p->unk0CC[7];
        t1 = p->unk0CC[10];
        if (spd - t2 < -t1) {
            p->unk0CC[7] = t2 - t1;
        } else {
            p->unk0CC[7] = spd;
        }
    } else {
        poseSpeederFlap(st->unk0C, st->unk1C, 0.0f);
        poseSpeederFlap(st->unk10, st->unk20, 0.0f);
        poseSpeederFlap(st->unk14, st->unk24, 0.0f);
        poseSpeederFlap(st->unk18, st->unk28, 0.0f);
    }
    updatePlayerCraftPhysics(p, dt);
    t0 = SPEEDER_BOOST(st);
    t1 = SPEEDER_MIN(st);
    t2 = p->unk0CC[7];
    /* a clamp whose result is never used: flow deletes the moves and jump2 the compares after register
       allocation, which leaves only the three loads, as in the target */
    if (t0 < t2) {
        t2 = t0;
    } else if (t2 < t1) {
        t2 = t1;
    }
    /* one int variable for the tow flag and then the player index: with two sets, sched1 does not treat the
       index load as a register birth, so it stays ahead of the lui a1 of k as in the target */
    i = st->unk2D;
    scale = i ? 0.75f : 1.0f;
    i = st->playerIndex;
    speederBootVec(st, i, 0.046875f, scale, dt);
}

typedef struct {
    f32 v[3];
} EffectV3;

typedef struct {
    EffectV3 r0, r1, r2, r3;
} EffectM43;

struct EffectSceneSlot {
    u8 pad0[4];
    struct {
        u8 pad0[4];
        u16 unk4;
    } *unk4;
    u8 pad8[0x13C];
};


extern struct EffectSceneSlot D_main_bss_80138D18[];
extern f32 D_mission_overlay_80109640[];
extern f32 D_mission_overlay_80109654[];
void accumulateVectorInObjectFrame(void *, void *, void *);

/* Turns the effect's forward and up vectors toward the tracked target; inlined twice in the target. */
static inline void turnEffectTowardTarget(struct SnowSpeederState *st, f32 *pos) {
    EffectV3 dir;
    EffectV3 axis;
    f32 quat[4];
    f32 ang;

    dir.v[0] = st->unk110[0] - pos[0];
    dir.v[1] = st->unk110[1] - pos[1];
    dir.v[2] = st->unk110[2] - pos[2];
    normalize_vector(dir.v);
    ang = constMinusSinfApprox(vec3Dot(pos + 3, dir.v)) * 57.295776f;
    vec3Cross(axis.v, pos + 3, dir.v);
    quatFromAxisAngleSafe(quat, axis.v, ang * 0.6f);
    dir = *(EffectV3 *)(pos + 3);
    rotateVec3ByQuat(quat, dir.v, pos + 3);
    dir = *(EffectV3 *)(pos + 6);
    rotateVec3ByQuat(quat, dir.v, pos + 6);
}

void tickEffectObjectMotionAndOrientation(void *argv, struct inner_player_struct *arg1, f32 unused) {
    struct SnowSpeederState *arg0 = argv;
    EffectM43 sp28;
    EffectM43 sp58;
    EffectV3 sp88;
    f32 *pv;

    if (D_main_bss_80138D18[arg1->unk0B8].unk4->unk4 == 3) {
        lookupHmtTextureByName((void *)arg1->object, "ab", 0, sp28.r0.v, (void *)&sp58, 0);
        accumulateVectorInObjectFrame(&sp28, D_mission_overlay_80109654, arg1);
        pv = sp28.r0.v;
        if (arg0->unk10C != 0xFFFF) {
            turnEffectTowardTarget(arg0, pv);
        }
        dispatchCueByCategory(0, arg1->unk0B6, pv, D_mission_overlay_80109640, 1, 12.5f, arg1->blasterDamageMultiplier);
        sp88 = sp28.r0;
        lookupHmtTextureByName((void *)arg1->object, "ab", 1, pv, (void *)&sp58, 1);
        accumulateVectorInObjectFrame(pv, D_mission_overlay_80109654 + 3, arg1);
        if (arg0->unk10C != 0xFFFF) {
            turnEffectTowardTarget(arg0, pv);
        }
        dispatchCueByCategory(0, arg1->unk0B6, pv, D_mission_overlay_80109640, 1, 12.5f, arg1->blasterDamageMultiplier);
    } else {
        lookupHmtTextureByName((void *)arg1->object, "ab", 0, sp28.r0.v, (void *)&sp58, 0);
        dispatchCueByCategory(0, arg1->unk0B6, sp28.r0.v, D_mission_overlay_80109640, 1, 12.5f, arg1->blasterDamageMultiplier);
        sp88 = sp28.r0;
        lookupHmtTextureByName((void *)arg1->object, "ab", 1, sp28.r0.v, (void *)&sp58, 1);
        dispatchCueByCategory(0, arg1->unk0B6, sp28.r0.v, D_mission_overlay_80109640, 1, 12.5f, arg1->blasterDamageMultiplier);
    }
    sp88.v[0] = (sp28.r0.v[0] + sp88.v[0]) * 0.5f;
    sp88.v[1] = (sp28.r0.v[1] + sp88.v[1]) * 0.5f;
    sp88.v[2] = (sp28.r0.v[2] + sp88.v[2]) * 0.5f;
    play3DSoundEvent(0, (void *)&sp88, (void *)arg1->frame.v.vel, 20.0f, 0.2f, 0, 2, 0x5A, 0x28);
}

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/player_snow_speeder", D_mission_overlay_800A536C);

struct EffectSlotEvent {
    u16 unk00;
    u8 pad02[2];
    s32 unk04;
    u8 pad08[0x10];
    u8 unk18;
    u8 pad19[7];
};

extern f32 D_mission_overlay_801096B0;
extern char D_mission_overlay_800A536C[];
u16 findNearestNpcWithinRange(f32, f32 *, void *, s32 *);
void playSpeechClipOncePerChange(u32, u16);
void beginCameraViewTransition(void *, void *, u8 *);
void scheduleSceneFormatMessageTimed(struct inner_player_struct *, s32);
void updateCinematicCameraStateMachine(void *, void *, f32);
s32 emitEffectParticlesAlongPath(f32 *, u8 *, f32 *, f32, u8 *);
s32 getEffectModelPoolHandle(void);

static inline f32 fabsfAsm(f32 x) { f32 r; __asm__ volatile("abs.s %0,%1" : "=f"(r) : "f"(x)); return r; }

void tickCinematicEffectObject(void *argv, f32 dt) {
    struct SnowSpeederState *st = argv;
    struct inner_player_struct *p = &gPlayers[st->playerIndex].inner;
    f32 sp28[12];
    struct EffectSlotEvent ev;
    f32 sp78;
    u16 sp7C;
    u32 lo;
    u16 lock;

    if (!(gPlayers[p->unk0B8].inner.unk180.flags & 1)) {
        goto L_CFC;
    }
    if (p->unk160[0] > 0.0f) {
        p->unk160[0] = p->unk160[0] - dt;
    } else if (D_main_bss_80130B88[st->playerIndex].button & D_mission_overlay_8010BE18[st->playerIndex].asStruct.fire_blasters) {
        p->unk160[0] = p->unk160[0] + p->unk160[1];
        tickEffectObjectMotionAndOrientation(st, p, p->unk160[1]);
    }
    lookupHmtTextureByName((void *)p->object, D_mission_overlay_800A536C, 0, sp28, 0, 0);
    if (st->unk2C == 0) {
        if (D_mission_overlay_801096B0 <= 0.0f) {
            if ((st->unkF0 = findNearestNpcWithinRange(2.5f, &sp78, &st->unk30, &st->unkF4)) != 0xFFFF) {
                playSpeechClipOncePerLevel(gGameSettings.currentLevel != 0xF ? 0x125 : 0x209, 9);
            } else {
                resetSpeechOncePerLevelFlag(gGameSettings.currentLevel != 0xF ? 0x125 : 0x209);
            }
        }
    }
    if (D_main_bss_80130B88[st->playerIndex].button & D_mission_overlay_8010BE18[st->playerIndex].asStruct.fire_secondary) {
        if (st->unk11C == 0) {
            st->unk11C = 1;
            if (st->unk2C != 0) {
                goto L_B10;
            }
            if (!isCameraTransitionIdle()) {
                goto L_B04;
            }
            if (st->unk2F != 0) {
                if ((st->unkF0 = findNearestNpcWithinRange(2.5f, &sp78, &st->unk30, &st->unkF4)) == 0xFFFF) {
                    st->unk2D = 0;
                } else if (fabsfAsm(st->unk30[0][1] - p->frame.v.pos[1]) <= 1.5f) {
                    beginCameraViewTransition(sp28, 0, st->unk108);
                    st->unk2C = 1;
                    st->unk2D = 1;
                    st->unk2E = 0;
                    st->unkF8 = 0.0f;
                    st->unk10A = 0;
                    *(EffectV3 *)st->unkFC = *(EffectV3 *)p->frame.v.pos;
                    play3DSoundEvent(0, (void *)st->unk30, (void *)st->unk30[3], 20.0f, 0.2f, 0, 0x6A, 0x78, 0x3C);
                    scheduleSceneFormatMessageTimed(p, 9);
                    initEffectObjectDefaults(p->unk0B8, st->unkF0);
                    ev.unk18 = 0xC;
                    slotDispatcherIter(st->unkF0, 9, (void *)&ev);
                    if (st->unk2F != 0xFF) {
                        st->unk2F = st->unk2F - 1;
                    }
                } else {
                    st->unk2D = 0;
                }
            }
            bsearchFactor5TableByU16Key(0x67, 0x5A, 0xFF);
            goto L_B70;
L_B04:
            if (st->unk2C == 0) {
                goto L_B90;
            }
L_B10:
            if (st->unk2D != 0) {
                ev.unk18 = 0xD;
                slotDispatcherIter(st->unkF0, 9, (void *)&ev);
                scheduleSceneFormatMessageTimed(p, 0xA);
            }
            requestCameraSnapToTrackedAnchor();
            st->unk2C = 0;
            st->unk2D = 0;
            releaseEffectObjectNpcSlots(p->unk0B8, p->unk1C8, 1);
            D_mission_overlay_8010CA1C &= ~0x100;
        }
    } else {
        st->unk11C = 0;
    }
L_B70:
    if (st->unk2C != 0) {
        submitActiveEffectObjectRender(p->unk0B8, dt);
    }
L_B90:
    updateCinematicCameraStateMachine(sp28, st->unk30, dt);
    if (st->unk2D == 0) {
        goto L_CF8;
    }
    if (!(emitEffectParticlesAlongPath(p->frame.v.pos, st->unk108, (f32 *)st->unk30, 3.2f, &st->unk10A) & 0xFF)) {
        goto L_B10;
    }
    if (fabsfAsm(st->unkFC[1] - p->frame.v.pos[1]) > 2.6f) {
        goto L_B10;
    }
    if (st->unk10A >= 3) {
        st->unkF8 = st->unkF8 + dt;
    }
    if (st->unk10A == 2 && st->unk2E == 0) {
        st->unk2E = 1;
        playSpeechClipOncePerChange(gGameSettings.currentLevel != 0xF ? 0x12A : 0x20E, 9);
    }
    if (st->unkF8 > 0.5f) {
        ev.unk18 = 0xE;
        ev.unk00 = p->unk0B6;
        ev.unk04 = getEffectModelPoolHandle();
        slotDispatcherIter(st->unkF0, 9, (void *)&ev);
        beginCameraTrackedTransition();
        st->unk2C = 0;
        st->unk2D = 0;
        rand();
        playSpeechClipOncePerChange(gGameSettings.currentLevel != 0xF ? 0x128 : 0x20C, 9);
        scheduleSceneFormatMessageTimed(p, 0xA);
        requestCinematicNodeEvent(p->unk0B8);
        D_mission_overlay_8010CA1C &= ~0x100;
    }
L_CF8:
L_CFC:
    tickHudInstanceTargetingAndSpawns(0, dt, p->frame.f, p->object, 0, &sp7C, p->unk0B6);
    lock = findLockOnTarget(&p->frame, st->unk110, st->unk10C, 10.0f, 0.987f, 12.5f);
    lo = lock;
    sp7C = lock;
    if (lo != 0xFFFF) {
        st->unk10C = lock;
    } else {
        st->unk10C = lo;
    }
    tickCraftAnimationSlot(0, dt);
}

struct UnkVehicleSlotState;
extern struct UnkVehicleSlotState *D_mission_overlay_8010B6D0;
extern u8 D_mission_overlay_8010964C[];
void *walkMeshdef0List(char *);
void tryPlaySpatialSoundWithGates(struct inner_player_struct *, void *);
s32 attached3DSoundEmitterNpcHandler();
s32 attachedMeshOverlayNpcHandler();
void advanceCameraTransitionOnCue(s32);
void composeEffectObjectTransformMatrix(void *, f32);


s32 playerSnowSpeederUpdate(struct D_80130BB8_type *self, u16 arg1, f32 *arg2) {
    struct SnowSpeederState *state = (struct SnowSpeederState *)self->unk04;
    struct inner_player_struct *p;
    s32 hasSlot;
    union {
        f32 xf[12];
        u16 args[2];
    } buf;
    f32 *spawnArgs;
    f32 *a4;

    if (D_main_8009EBBC != 0) {
        switch (arg1) {
        case 2:
            p = &gPlayers[state->playerIndex].inner;
            goto L_destroy;
        case 3:
            p = &gPlayers[state->playerIndex].inner;
            lookupHmtTextureByName((void *)p->object, D_mission_overlay_800A536C, 0, buf.xf, 0, 0);
            updateCinematicCameraStateMachine(buf.xf, state->unk30, arg2[0]);
            tickCraftAnimationSlot(0, arg2[0]);
            return 1;
        case 4:
            p = &gPlayers[state->playerIndex].inner;
            enqueueMeshTypeForCleanup((void *)p->object);
            submitCameraTrackedObjectToRender(arg2);
            return 1;
        case 9:
            if (((u8 *)arg2)[0x18] == 0xE) {
                advanceCameraTransitionOnCue(((s32 *)arg2)[1]);
            }
            return 1;
        default:
            return 1;
        }
    }
    if (arg1 != 2 && (D_mission_overlay_8010CA1C & 4)) {
        return 1;
    }
    switch (arg1) {
    case 1:
        spawnArgs = arg2;
        state = rs_malloc(0x120, 0);
        self->unk04 = (void *)state;
        p = &gPlayers[(s32)arg2[0]].inner;
        D_mission_overlay_8010B6D0 = (struct UnkVehicleSlotState *)state;
        p->object = (struct object_entry *)walkMeshdef0List("snowspeeder");
        p->unk0B6 = self->unk16;
        self->unk0C = (u32)p->object;
        self->unk08 = p->frame.f;
        if (arg2[0] >= 0.0f) {
            gPlayers[(s32)arg2[0]].unk002 = self->unk16;
            p->unk0B8 = (s32)arg2[0];
            hasSlot = 1;
        } else {
            hasSlot = 0;
        }
        loadPlayerStartPosition(p, NULL);
        playerSnowSpeederInit(state, (s32)spawnArgs[0], hasSlot);
        p->unk178 = refreshPlayerSecondaryWeaponHud(0);
        loadEffectModelInstancePool();
        allocateCraftAnimationStateForSlot((u8 *)p, 0, (void *)D_mission_overlay_8010964C);
        popNpcSlotFromTail(D_main_bss_80139560[1], self);
        popNpcSlotFromTail(D_main_bss_80139560[14], self);
        p->unk0BC = allocateAndInitCraftNpcContext(0.125f, 0.125f, 4);
        buf.args[0] = self->unk16;
        buf.args[1] = p->unk0B4;
        spawnNpcOfType((npc_update)attached3DSoundEmitterNpcHandler, buf.args, 1, 0x64);
        spawnNpcOfType((npc_update)attachedMeshOverlayNpcHandler, &self->unk16, 1, 0x64);
        return 1;
    case 12:
        p = &gPlayers[state->playerIndex].inner;
        p->unk184 = 2.0f;
        p->unk180.flags = (p->unk180.flags & 0xFFDF) | 0x40;
        loadPlayerStartPosition(p, p->frame.v.pos);
        playerSnowSpeederInit(state, p->unk0B8, 0x40);
        resetTransientPlayerStateFlags();
        resetCraftAnimationStateForSlot(0);
        return 1;
    case 2:
        p = &gPlayers[state->playerIndex].inner;
        cancelSceneQueueHandle(p);
    L_destroy:
        destroySceneNpcsAndUnlink(p);
        rs_free(p->unk0BC);
        releaseMeshAsset((struct D_main_bss_801394E8_type *)p->object);
        teardownHudInstancesAndUnbindNpcs();
        freePlayerAuxBuffersIfActive(0);
        freeEffectModelInstancePool();
        return 1;
    case 3:
        composeEffectObjectTransformMatrix(state, arg2[0]);
        tickCinematicEffectObject(state, arg2[0]);
        return 1;
    case 9:
        if (((u8 *)arg2)[0x18] == 0xE) {
            advanceCameraTransitionOnCue(((s32 *)arg2)[1]);
        }
        return 1;
    case 5:
        tryPlaySpatialSoundWithGates(&gPlayers[state->playerIndex].inner, arg2);
        if (*(u16 *)arg2 != 0xFFFF) {
            destroyNpcSlotByIndex(*(u16 *)arg2);
        }
        return 1;
    case 4:
        p = &gPlayers[state->playerIndex].inner;
        a4 = arg2;
        enqueueMeshTypeForCleanup((void *)p->object);
        if (!(p->unk180.flags & 0x100)) {
            if (D_main_bss_80138D18[p->unk0B8].unk4->unk4 != 3) {
                addNpcToVisibilityBucket(*(void **)a4, (void *)p->object, p->frame.v.pos, 1.0f);
                if (!(p->unk180.flags & 0x80)) {
                    advanceNpcOnCurvedPath(((void ***)a4)[2], *(void **)a4, (struct BankingBasis *)&p->frame, p->unk0BC);
                }
            }
            updatePlayerHudFrame(0, a4, p->frame.f);
            submitCameraTrackedObjectToRender(a4);
        }
        return 1;
    }
    return 1;
}

struct UnkVehicleSlotState {
    u8 pad00[0x2C];
    u8 unk2C;
    u8 unk2D;
    u8 pad2E[0xC2];
    u16 unkF0;
};

struct UnkVehicleSlotEvent {
    u8 pad00[0x18];
    u8 unk18;
    u8 pad19[7];
};

extern struct UnkVehicleSlotState *D_mission_overlay_8010B6D0;

void triggerPlayerVehicleSpecialSlotEffect(void) {
    struct UnkVehicleSlotEvent event;
    struct UnkVehicleSlotState *state;

    if (getPlayerVehicleId(0) == 4) {
        state = D_mission_overlay_8010B6D0;
        if (state->unk2C != 0 && state->unk2D != 0) {
            event.unk18 = 0xD;
            slotDispatcherIter(state->unkF0, 9, (UNIDENTIFIED_TYPE *)&event);
        }
    }
}

INCLUDE_ASM("asm/nonmatchings/mission_overlay/player_snow_speeder", fake_func_800AD378);

/* Alignment words that follow 2.0f (the last literal) in the original .rodata. */
const u32 rodata_pad_0AB6E0[] = { 0x03C0E821, 0x8FBF001C };
