#include "common.h"

#include "PR/ultratypes.h"

#include "controller_settings.h"
#include "player.h"
#include "main/main_heap.h"
#include "main/npc_slots.h"
#include "main/mesh_objects.h"
#include "main/bss_80130B10.h"
#include "mission_overlay/player_xwing.h"
#include "mission_overlay/player_awing.h"
#include "main/bss_80139020.h"
#include "mission_overlay/player_craft_physics.h"
#include "mission_overlay/player_hud_tracking.h"
#include "mission_overlay/hud_targeting.h"
#include "mission_overlay/craft_animation_slots.h"
#include "mission_overlay/player_hud_tracking.h"
#include "main/craft_npc_spawning.h"
#include "main/math_vec_trig.h"
#include "main/192E0.h"
#include "main/npc_cues_emitters.h"
#include "main/streamed_voices_3d_audio.h"

extern s32 D_main_bss_80130B58;

s32 countTrailingZeros16(u16);

void playerTieInterceptorInit(void *argv, s32 arg1, s32 arg2) {
    s32 *arg0 = argv;
    struct inner_player_struct *p = &gPlayers[arg1].inner;
    f32 hp;

    p->unk180.flags = arg2;
    arg0[0] = arg1;
    p->unk0B4 = 6;
    initPlayerCraftMovementMode(p);
    hp = 50.0f;
    if (D_main_bss_80130B58 & 0x40) {
        hp = 40.0f;
    }
    p->currentHealth = hp;
    p->maxHealth = hp;
    p->unk0CC[7] = 3.375f;
    p->unk0CC[8] = 3.375f;
    ((f32 *)arg0)[1] = 1.0f;
    p->unk0CC[9] = 0.14999999f;
    p->unk0CC[10] = 0.074999995f;
    p->unk0CC[11] = 1.6f;
    p->unk0CC[12] = 2.0f;
    p->unk0CC[14] = 15.0f;
    p->unk0CC[15] = 10.0f;
    p->unk0CC[28] = 0.0f;
    p->unk0CC[32] = 0.0f;
    p->unk0CC[17] = -35.0f;
    p->unk0CC[18] = -45.0f;
    p->unk0CC[19] = 40.0f;
    p->unk0CC[21] = 60.0f;
    p->unk0CC[22] = 180.0f;
    p->unk0CC[25] = 0.75f;
    p->unk0CC[26] = 2.0f;
    p->unk0CC[27] = 20.0f;
    p->unk0CC[29] = 10.0f;
    p->unk0CC[30] = 60.0f;
    p->unk0CC[31] = 10.0f;
    p->unk0CC[34] = 40.0f;
    p->unk0CC[20] = 0.0f;
    p->unk0CC[23] = 0.1f;
    p->unk0CC[24] = 0.1f;
    p->unk0CC[3] = 0.0f;
    p->unk0CC[4] = 0.0f;
    p->unk0CC[5] = 0.0f;
    p->blaster_to_fire = 0;
    p->unk0CC[33] = 5.0f;
    p->unk160[0] = 0.0f;
    p->unk160[1] = 0.08f;
    p->unk160[2] = 0.32f;
    p->unk170[0] = 0.0f;
    p->unk170[1] = 0.08f;
    D_mission_overlay_8010BEA8[arg0[0]][countTrailingZeros16(D_mission_overlay_8010BE18[arg0[0]].asStruct.thrust)] = 0.0f;
    *(u16 *)(arg0 + 2) = 0xFFFF;
}

typedef struct {
    s32 idx;
    f32 f4;
} TieState;

extern struct {
    u8 pad[0x2A0];
} D_main_bss_8013800C[];
void updatePlayerCraftPhysics(struct inner_player_struct *, f32);
void computeBootConfigScaledVec4(s32, f32, f32, void *, f32, f32);

void computeTieInterceptorTransform(TieState *e, f32 dt) {
    struct inner_player_struct *p;
    f32 speed;
    f32 tmp;
    f32 k;
    f32 thr;
    f32 one;

    p = &gPlayers[e->idx].inner;
    if (gPlayers[p->unk0B8].inner.unk180.flags & 1) {
        speed = p->unk0CC[8];
        k = 0.375f;
        if ((D_main_bss_80130B88[e->idx].button & D_mission_overlay_8010BE18[e->idx].asStruct.brakes1) && !(D_main_bss_80130B88[e->idx].button & D_mission_overlay_8010BE18[e->idx].asStruct.thrust)) {
            k = 0.0f;
            speed -= 0.225f;
        }
        tmp = e->f4 * 2.25f;
        if (speed < tmp) {
            speed = tmp;
        }
        speed = speed + D_mission_overlay_8010BEA8[e->idx][countTrailingZeros16(D_mission_overlay_8010BE18[e->idx].asStruct.thrust)] * 0.45f;
        /* a max that flow/jump2 later delete (k is reassigned before use); it leaves the second
           countTrailingZeros16 call and the dead k loads, and sets the saved-register numbering */
        thr = D_mission_overlay_8010BEA8[e->idx][countTrailingZeros16(D_mission_overlay_8010BE18[e->idx].asStruct.thrust)];
        if (k < thr) {
            k = thr;
        }
        if (!(D_main_bss_80130B88[e->idx].button & D_mission_overlay_8010BE18[e->idx].asStruct.brakes1) && !(D_main_bss_80130B88[e->idx].button & D_mission_overlay_8010BE18[e->idx].asStruct.thrust) && p->unk0CC[7] < 3.375f) {
            one = e->f4;
            tmp = one * 3.375f;
            speed += 0.225f;
            if (tmp < speed) {
                speed = tmp;
            }
        }
        /* needed to match: one is set in two blocks and tmp holds the 4.5 itself, so sched1 keeps the e->f4
           load first while 4.5 lives longer */
        one = e->f4;
        tmp = 4.5f;
        tmp *= one;
        if (tmp < speed) {
            speed = tmp;
        }
        p->unk0CC[8] = speed;
        if (p->unk0CC[9] < speed - p->unk0CC[7]) {
            p->unk0CC[7] = p->unk0CC[7] + p->unk0CC[9];
        } else {
            p->unk0CC[7] = speed;
        }
        if (speed - p->unk0CC[7] < -p->unk0CC[10]) {
            p->unk0CC[7] = p->unk0CC[7] - p->unk0CC[10];
        } else {
            p->unk0CC[7] = speed;
        }
        e->f4 = 1.0f;
    }
    updatePlayerCraftPhysics(p, dt);
    k = 0.375f;
    computeBootConfigScaledVec4(e->idx, k, k, &D_main_bss_8013800C[e->idx], (p->unk0CC[7] - e->f4 * 2.25f) / (e->f4 * 2.25f) + 1.0f, dt);
}

typedef struct {
    s32 idx;
    u8 pad4[4];
    u16 h8;
    u8 padA[2];
    f32 target[3];
} TieFire;

typedef struct {
    f32 x, y, z;
} TieVec3;

typedef struct {
    u8 pad0[4];
    u8 *u4;
    u8 pad8[0x144 - 8];
} TieCell;

extern TieCell D_main_bss_80138D18[];
extern f32 D_mission_overlay_801099C4[];
extern f32 D_mission_overlay_801099B0[];

void accumulateVectorInObjectFrame(void *, void *, void *);
void triggerTieInterceptorEffect(TieFire *, u32);

void triggerTieInterceptorEffect(TieFire *e, u32 side) {
    u32 sd = side; /* matching trick: a copy of the argument swaps the saved registers of e and side */
    struct inner_player_struct *p;
    Mat4x3 m; /* position, forward, up, filled by lookupHmtTextureByName */
    f32 dir[3];
    f32 axis[3];
    f32 quat[4];
    f32 angle;

    p = &gPlayers[e->idx].inner;
    /* matching trick: the call is written out in both arms so the string address goes straight into a1 */
    if (sd & 2) {
        lookupHmtTextureByName((void *)p->object, (u8 *)"c_d", sd & 1, m[0], NULL, 0);
    } else {
        lookupHmtTextureByName((void *)p->object, (u8 *)"a_b", sd & 1, m[0], NULL, 0);
    }
    if (*(u16 *)(D_main_bss_80138D18[e->idx].u4 + 4) == 3) {
        accumulateVectorInObjectFrame(m[0], &D_mission_overlay_801099C4[(sd & 3) * 3], p);
        if (e->h8 != 0xFFFF) {
            dir[0] = e->target[0] - m[0][0];
            dir[1] = e->target[1] - m[0][1];
            dir[2] = e->target[2] - m[0][2];
            normalize_vector(dir);
            angle = constMinusSinfApprox(vec3Dot(m[1], dir)) * 57.295776f;
            vec3Cross(axis, m[1], dir);
            quatFromAxisAngleSafe(quat, axis, angle * 0.8f);
            *(TieVec3 *)dir = *(TieVec3 *)m[1];
            rotateVec3ByQuat(quat, dir, m[1]);
            *(TieVec3 *)dir = *(TieVec3 *)m[2];
            rotateVec3ByQuat(quat, dir, m[2]);
        }
    }
    dispatchCueByCategory(2, p->unk0B6, m[0], D_mission_overlay_801099B0, 1, 12.5f, p->blasterDamageMultiplier);
    play3DSoundEvent(0, (struct Unk3DVecCopy *)m[0], (struct Unk3DVecCopy *)p->frame.v.vel, 15.0f, 0.2f, 0, 0xB, 0x6E, 0x3C);
}

extern union ControllerSettings D_mission_overlay_8010BE18[4];

void computeTieInterceptorOrientation(TieFire *e, f32 dt) {
    struct inner_player_struct *p;
    struct player_struct *players;
    f32 f;
    u16 out[2];
    s32 mode;
    u16 found;
    s32 target;

    p = &gPlayers[e->idx].inner;
    players = gPlayers;
    if (players[p->unk0B8].inner.unk180.flags & 1) {
        f = p->unk160[0];
        if (0.0f < f) {
            p->unk160[0] = f - dt;
        } else if (D_main_bss_80130B88[e->idx].button & D_mission_overlay_8010BE18[e->idx].asStruct.fire_blasters) {
            mode = players[e->idx].inner.fire_mode;
            if (mode == 1) {
                p->unk160[0] = f + p->unk160[2];
                triggerTieInterceptorEffect(e, p->blaster_to_fire);
                triggerTieInterceptorEffect(e, p->blaster_to_fire + 1);
                p->blaster_to_fire ^= 2;
            } else if (mode == 2) {
                p->unk160[0] = (f32)((f64)f + (f64)p->unk160[2] * 1.5);
                triggerTieInterceptorEffect(e, 0);
                triggerTieInterceptorEffect(e, 1);
                triggerTieInterceptorEffect(e, 2);
                triggerTieInterceptorEffect(e, 3);
            } else {
                p->unk160[0] = f + p->unk160[1];
                triggerTieInterceptorEffect(e, p->blaster_to_fire);
                p->blaster_to_fire = (p->blaster_to_fire + 1) & 3;
            }
        }
        if (tickHudInstanceTargetingAndSpawns(0, dt, p->frame.f, p->object, D_main_bss_80130B88[e->idx].button & D_mission_overlay_8010BE18[e->idx].asArray[14], out, p->unk0B6)) {
            dispatchHudInstanceWeaponEffect(0, p->unk0B6, p->frame.f, p->object, p->unk178, p->blaster_to_fire, out[0]);
        }
        if (D_main_bss_80130B88[e->idx].button & D_mission_overlay_8010BE18[e->idx].asStruct.fire_mode) {
            p->fire_mode++;
            if ((s32)p->fire_mode >= 3) {
                p->fire_mode = 0;
            }
            p->blaster_to_fire = 0;
        }
    }
    found = findLockOnTarget(&p->frame, &e->target, e->h8, 8.0f, 0.992f, 12.5f);
    target = found;
    out[0] = found;
    /* Redundant branch: both arms store the same halfword, and the target keeps it. */
    if (target != 0xFFFF) {
        e->h8 = found;
    } else {
        e->h8 = target;
    }
    tickCraftAnimationSlot(0, dt);
}

extern u8 D_mission_overlay_801099BC[];
extern u32 D_mission_overlay_8010CA1C;
void computeTieInterceptorTransform(TieState *, f32);

void *walkMeshdef0List(char *);


void tryPlaySpatialSoundWithGates(struct inner_player_struct *, void *);
s32 attached3DSoundEmitterNpcHandler();
s32 attachedMeshOverlayNpcHandler();

s32 playerTieInterceptorUpdate(struct D_80130BB8_type *self, u16 arg1, f32 *arg2) {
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
        spawnArgs = arg2; /* the target keeps a second copy of arg2 for the playerTieInterceptorInit call */
        state = rs_malloc(0x18, 0);
        self->unk04 = state;
        p = &gPlayers[(s32)arg2[0]].inner;
        p->object = (struct object_entry *)walkMeshdef0List("tie_inter");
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
        playerTieInterceptorInit(state, (s32)spawnArgs[0], hasSlot);
        p->unk178 = refreshPlayerSecondaryWeaponHud(0);
        allocateCraftAnimationStateForSlot(p, 0, D_mission_overlay_801099BC);
        popNpcSlotFromTail(D_main_bss_80139560[1], self);
        popNpcSlotFromTail(D_main_bss_80139560[14], self);
        p->unk0BC = allocateAndInitCraftNpcContext(0.125f, 0.125f, 7);
        args[0] = self->unk16;
        args[1] = p->unk0B4;
        spawnNpcOfType((npc_update)attached3DSoundEmitterNpcHandler, args, 1, 0x64);
        spawnNpcOfType((npc_update)attachedMeshOverlayNpcHandler, &self->unk16, 1, 0x64);
        return 1;
    case 12:
        p = &gPlayers[state[0]].inner;
        p->unk184 = 2.0f;
        p->unk180.flags = (p->unk180.flags & 0xFFDF) | 0x40;
        loadPlayerStartPosition(p, p->frame.v.pos);
        playerTieInterceptorInit(state, p->unk0B8, 0x40);
        resetTransientPlayerStateFlags();
        resetCraftAnimationStateForSlot(0);
        return 1;
    case 2:
        p = &gPlayers[state[0]].inner;
        destroySceneNpcsAndUnlink(p);
        cancelSceneQueueHandle(p);
        rs_free(p->unk0BC);
        releaseMeshAsset((struct D_main_bss_801394E8_type *)p->object);
        teardownHudInstancesAndUnbindNpcs();
        freePlayerAuxBuffersIfActive(0);
        return 1;
    case 3:
        computeTieInterceptorTransform((TieState *)state, *(f32 *)arg2);
        computeTieInterceptorOrientation(state, *arg2);
        return 1;
    case 5:
        tryPlaySpatialSoundWithGates(&gPlayers[state[0]].inner, arg2);
        if (*(u16 *)arg2 != 0xFFFF) {
            destroyNpcSlotByIndex(*(u16 *)arg2);
        }
        return 1;
    case 4:
        p = &gPlayers[state[0]].inner;
        enqueueMeshTypeForCleanup(p->object);
        if (!(p->unk180.flags & 0x100)) {
            if (*(u16 *)(D_main_bss_80138D18[p->unk0B8].u4 + 4) != 3) {
                addNpcToVisibilityBucket(*(s32 *)arg2, p->object, p->frame.v.pos, 1.0f);
                if (!(p->unk180.flags & 0x80)) {
                    advanceNpcOnCurvedPath(((s32 *)arg2)[2], *(s32 *)arg2, (struct BankingBasis *)&p->frame, p->unk0BC);
                }
            }
            updatePlayerHudFrame(0, arg2, p->frame.f);
        }
        return 1;
    }
    return 1;
}

INCLUDE_ASM("asm/nonmatchings/mission_overlay/player_tie_interceptor", fake_func_800BCC38);

const u32 rodata_pad_0BC930[2] = { 0x27BDFFC8, 0xAFBF0034 };
