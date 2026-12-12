// The T-16 Skyhopper player craft. playerT16Update is its NPC handler (msg 1 spawn, 2 teardown, 3 per-frame,
// 4 render, 5 hit, 12 respawn); msg 3 runs playerT16UpdateFlight (throttle with the analog thrust, physics, camera)
// and playerT16UpdateWeapons (blasters from the "a_b" attach points, secondary weapon, fire mode).
// T16State is the 8-byte per-player state; playerT16FireBlaster has no caller (its body is inlined in the update).
#include "common.h"
#include "game_settings.h"
#include "mission_overlay/attached_sound_emitter.h"
#include "main/resource_tracking.h"
#include "main/scene_slots.h"
#include "mission_overlay/mission_flow.h"
#include "main/streamed_voices_3d_audio.h"

#include "PR/ultratypes.h"

#include "controller_settings.h"
#include "player.h"
#include "main/main_heap.h"
#include "main/npc_slots.h"
#include "main/mesh_objects.h"
#include "PR/os.h"
#include "main/main_game_loop.h"
#include "main/npc_spawn_groups.h"
#include "common_types.h"
#include "hob.h"
#include "main/npc_cues_emitters.h"
#include "main/random_effect_npcs.h"
#include "mission_overlay/player_craft_physics.h"
#include "mission_overlay/hud_targeting.h"
#include "mission_overlay/craft_animation_slots.h"
#include "mission_overlay/input_and_demo_playback.h"
#include "mission_overlay/player_xwing.h"
#include "main/npc_cues_emitters.h"
#include "main/craft_npc_spawning.h"

struct CraftAnimEntry gT16CraftAnimEntries[4] = {
    { "trl", 0, 3, { 0, 0 }, 0.8f, 0.5f },
    { "trl", 1, 3, { 0, 0 }, 0.8f, 0.5f },
    { "trl", 2, 3, { 0, 0 }, 0.8f, 0.5f },
    { "glwa", 0, 0x11, { 0, 0 }, 4.0f, 0.4f },
};

struct CraftAnimList gT16CraftAnimList = { 4, { 0, 0, 0 }, gT16CraftAnimEntries };

f32 gT16ShotScale[3] = { 1.0f, 1.0f, 1.5f };
u32 D_mission_overlay_80109A54[3] = { 0x46020032, 0x00000000, 0x4501002A };

s32 countTrailingZeros16(u16);

void playerT16Init(void *stateBuf, s32 player, s32 flags) {
    s32 *state = stateBuf;
    struct inner_player_struct *p = &gPlayers[player].inner;
    f32 hp;

    p->stateFlags.flags = flags;
    state[0] = player;
    p->craftType = 7;
    initPlayerCraftMovementMode(p);
    hp = 80.0f;
    if (gGameSettings.cheatCodeFlags[0] & 0x40) {
        hp = 40.0f;
    }
    p->currentHealth = hp;
    p->flightParams[7] = 3.0f;
    p->maxHealth = hp;
    p->flightParams[8] = 3.0f;
    ((f32 *)state)[1] = 1.0f;
    p->flightParams[9] = 0.2f;
    p->flightParams[10] = 0.1f;
    p->flightParams[11] = 1.8f;
    p->flightParams[12] = 2.0f;
    p->flightParams[14] = 15.0f;
    p->flightParams[15] = 10.0f;
    p->flightParams[28] = 0.0f;
    p->flightParams[32] = 0.0f;
    p->flightParams[17] = -30.0f;
    p->flightParams[18] = -35.0f;
    p->flightParams[19] = 30.0f;
    p->flightParams[21] = 60.0f;
    p->flightParams[22] = 180.0f;
    p->flightParams[25] = 0.75f;
    p->flightParams[26] = 2.0f;
    p->flightParams[27] = 20.0f;
    p->flightParams[29] = 10.0f;
    p->flightParams[30] = 60.0f;
    p->flightParams[31] = 10.0f;
    p->flightParams[33] = 5.0f;
    p->flightParams[20] = 0.0f;
    p->flightParams[23] = 0.1f;
    p->flightParams[24] = 0.1f;
    p->flightParams[3] = 0.0f;
    p->flightParams[4] = 0.0f;
    p->flightParams[5] = 0.0f;
    p->blaster_to_fire = 0;
    p->flightParams[34] = 40.0f;
    p->blasterTimers[0] = 0.0f;
    p->blasterTimers[1] = 0.3f;
    p->unk170[0] = 0.0f;
    p->blasterTimers[2] = 0.5f;
    p->unk170[1] = 0.3f;
    gButtonHoldTime[state[0]][countTrailingZeros16(gControllerBindings[state[0]].asStruct.thrust)] = 0.0f;
}


typedef struct {
    s32 player;
    f32 speedScale;
} T16State;

void updatePlayerCraftPhysics(struct inner_player_struct *, f32);
void setCameraFollowDistances(s32, f32, f32, void *, f32, f32);

void playerT16UpdateFlight(T16State *state, f32 dt) {
    struct inner_player_struct *p;
    f32 speed;
    f32 tmp;
    f32 k;
    f32 thr;
    f32 one;

    p = &gPlayers[state->player].inner;
    if (gPlayers[p->playerIndex].inner.stateFlags.flags & 1) {
        speed = p->flightParams[8];
        k = 0.375f;
        if ((gPolledControllerPads[state->player].button & gControllerBindings[state->player].asStruct.brakes1) && !(gPolledControllerPads[state->player].button & gControllerBindings[state->player].asStruct.thrust)) {
            k = 0.0f;
            speed -= 0.3f;
        }
        tmp = state->speedScale * 1.875f;
        if (speed < tmp) {
            speed = tmp;
        }
        speed = speed + gButtonHoldTime[state->player][countTrailingZeros16(gControllerBindings[state->player].asStruct.thrust)] * 0.6f;
        /* a max that flow/jump2 later delete (k is reassigned before use); it leaves the second
           countTrailingZeros16 call and the dead k loads, and sets the saved-register numbering */
        thr = gButtonHoldTime[state->player][countTrailingZeros16(gControllerBindings[state->player].asStruct.thrust)];
        if (k < thr) {
            k = thr;
        }
        if (gPolledControllerPads[state->player].button & gControllerBindings[state->player].asStruct.thrust) {
            if (getCraftAnimationSlotFlag(0) == 0) {
                setCraftAnimationSlotParams(0, 1, 0.0f);
            }
        } else if (getCraftAnimationSlotFlag(0) == 1) {
            if (getCraftAnimationSlotValue(0) == 0.0f) {
                setCraftAnimationSlotParams(0, 1, 0.5f);
            }
        }
        if (!(gPolledControllerPads[state->player].button & gControllerBindings[state->player].asStruct.brakes1) && !(gPolledControllerPads[state->player].button & gControllerBindings[state->player].asStruct.thrust) && p->flightParams[7] < 3.0f) {
            one = state->speedScale;
            tmp = one * 3.0f;
            speed += 0.3f;
            if (tmp < speed) {
                speed = tmp;
            }
        }
        /* needed to match: one is set in two blocks and tmp holds the 6.0 itself, so sched1 keeps the state->speedScale
           load first while 6.0 lives longer (6.0 gets $f2, state->speedScale $f0) */
        one = state->speedScale;
        tmp = 6.0f;
        tmp *= one;
        if (tmp < speed) {
            speed = tmp;
        }
        p->flightParams[8] = speed;
        if (p->flightParams[9] < speed - p->flightParams[7]) {
            p->flightParams[7] = p->flightParams[7] + p->flightParams[9];
        } else {
            p->flightParams[7] = speed;
        }
        if (speed - p->flightParams[7] < -p->flightParams[10]) {
            p->flightParams[7] = p->flightParams[7] - p->flightParams[10];
        } else {
            p->flightParams[7] = speed;
        }
        state->speedScale = 1.0f;
    }
    updatePlayerCraftPhysics(p, dt);
    k = 0.375f;
    setCameraFollowDistances(state->player, k, k, &gPlayerCraftMatrices[state->player], (p->flightParams[7] - state->speedScale * 1.875f) / (state->speedScale * 4.125f) + 1.0f, dt);
}

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/player_t16", strT16BlasterAttach);

typedef struct {
    s16 unk0;
    u8 pad2[0x16];
    f32 unk18;
    u8 pad1C[4];
} T16SlotArgs;

extern char strT16BlasterAttach[];

void playerT16UpdateWeapons(s32 *state, f32 dt) {
    f32 muzzleMtx[12];
    T16SlotArgs slotArgs;
    u16 hudTarget[2];
    struct inner_player_struct *p;
    struct inner_player_struct *craft;
    u16 cue;

    p = &gPlayers[*state].inner;
    if (gPlayers[p->playerIndex].inner.stateFlags.flags & 1) {
        if (0.0f < p->blasterTimers[0]) {
            p->blasterTimers[0] = p->blasterTimers[0] - dt;
        } else if (gPolledControllerPads[*state].button & gControllerBindings[*state].asStruct.fire_blasters) {
            p->blasterTimers[0] = p->blasterTimers[0] + p->blasterTimers[1];
            craft = &gPlayers[*state].inner;
            computeAttachPointTransform(craft->object, strT16BlasterAttach, p->blaster_to_fire & 1, muzzleMtx, 0, 0);
            cue = dispatchCueByCategory(0, craft->npcSlot, muzzleMtx, gT16ShotScale, 1, 12.5f, craft->blasterDamageMultiplier);
            slotArgs.unk0 = 1;
            slotArgs.unk18 = 0.7f;
            slotDispatcherIter(cue, 10, &slotArgs);
            sndAddEmitter(0, (struct SndFVector *)muzzleMtx, (struct SndFVector *)craft->frame.v.vel, 20.0f, 0.2f, 0, 0x31, 0x64, 0x32);
            p->blaster_to_fire ^= 1;
        }
        if (updateSecondaryWeaponFireState(0, dt, p->frame.f, (void *)p->object, (gPolledControllerPads[*state].button & 0xFF) & (u8)gControllerBindings[*state].asStruct.fire_secondary, hudTarget, p->npcSlot)) {
            fireSecondaryWeapon(0, p->npcSlot, p->frame.f, (void *)p->object, p->secondaryWeaponHud, p->blaster_to_fire, hudTarget[0]);
        }
        if (gPolledControllerPads[*state].button & gControllerBindings[*state].asStruct.fire_mode) {
            p->blaster_to_fire = 0;
            p->fire_mode = (p->fire_mode + 1) & 3;
        }
    }
    tickCraftAnimationSlot(0, dt);
}



void playerT16UpdateFlight(T16State *, f32);

s32 playerT16Update(struct NpcContext *self, u16 msg, f32 *msgData) {
    s32 *state = (s32 *)self->ctx;
    struct inner_player_struct *p;
    s32 hasSlot;
    u16 emitterArgs[2];
    f32 *spawnArgs;

    if (msg != 2 && (gMissionFlags & 4)) {
        return 1;
    }
    switch (msg) {
    case 1:
        spawnArgs = msgData; /* the target keeps a second copy of msgData for the playerT16Init call */
        state = rs_malloc(8, 0);
        self->ctx = state;
        p = &gPlayers[(s32)msgData[0]].inner;
        p->object = instantiateHobObjectByName("t16");
        p->npcSlot = self->slot;
        self->mesh = (u32)p->object;
        self->frame = p->frame.f;
        if (msgData[0] >= 0.0f) {
            gPlayers[(s32)msgData[0]].npcSlot = self->slot;
            p->playerIndex = (s32)msgData[0];
            hasSlot = 1;
        } else {
            hasSlot = 0;
        }
        loadPlayerStartPosition(p, NULL);
        playerT16Init(state, (s32)spawnArgs[0], hasSlot);
        p->secondaryWeaponHud = refreshPlayerSecondaryWeaponHud(0);
        allocateCraftAnimationStateForSlot(p, 0, &gT16CraftAnimList);
        linkNpcIntoChain(gNpcCategoryHeads[1], self);
        linkNpcIntoChain(gNpcCategoryHeads[14], self);
        p->craftShadow = allocateCraftShadow(0.25f, 0.25f, 6);
        emitterArgs[0] = self->slot;
        emitterArgs[1] = p->craftType;
        spawnNpcOfType(attached3DSoundEmitterNpcHandler, emitterArgs, 1, 0x64);
        spawnNpcOfType(attachedMeshOverlayNpcHandler, &self->slot, 1, 0x64);
        return 1;
    case 12:
        p = &gPlayers[state[0]].inner;
        p->stateTimer = 2.0f;
        p->stateFlags.flags = (p->stateFlags.flags & 0xFFDF) | 0x40;
        loadPlayerStartPosition(p, p->frame.v.pos);
        playerT16Init(state, p->playerIndex, 0x40);
        resetTargetingHudStates();
        resetCraftAnimationStateForSlot(0);
        return 1;
    case 2:
        p = &gPlayers[state[0]].inner;
        stopPlayerRumblePattern(p);
        destroySceneNpcsAndUnlink(p);
        rs_free(p->craftShadow);
        releaseMeshInstance((struct MeshInstance *)p->object);
        teardownHudInstancesAndUnbindNpcs();
        freeCraftAnimationSlot(0);
        return 1;
    case 3:
        playerT16UpdateFlight((T16State *)state, *(f32 *)msgData);
        playerT16UpdateWeapons(state, *(f32 *)msgData);
        return 1;
    case 5:
        handlePlayerCraftHit(&gPlayers[state[0]].inner, msgData);
        if (*(u16 *)msgData != 0xFFFF) {
            destroyNpcSlotByIndex(*(u16 *)msgData);
        }
        return 1;
    case 4:
        p = &gPlayers[state[0]].inner;
        releaseMeshInstanceId(p->object);
        if (!(p->stateFlags.flags & 0x100)) {
            if (gSceneViewSlots[p->playerIndex].camera->viewMode != 3) {
                submitMeshInstanceIfVisible(((struct NpcRenderMsg *)msgData)->ctx, p->object, p->frame.v.pos, 1.0f);
                if (!(p->stateFlags.flags & 0x80)) {
                    updateCraftShadow(((struct NpcRenderMsg *)msgData)->path, ((struct NpcRenderMsg *)msgData)->ctx, (struct BankingBasis *)&p->frame, p->craftShadow);
                }
            }
            updatePlayerHudFrame(0, (struct HudCam **)msgData, p->frame.f);
        }
        return 1;
    }
    return 1;
}

void playerT16FireBlaster(s32 *state, s32 side) {
    f32 muzzleMtx[12];
    T16SlotArgs slotArgs;
    struct inner_player_struct *p = &gPlayers[*state].inner;
    u16 cue;

    computeAttachPointTransform(p->object, strT16BlasterAttach, side & 1, muzzleMtx, 0, 0);
    cue = dispatchCueByCategory(0, p->npcSlot, muzzleMtx, gT16ShotScale, 1, 12.5f, p->blasterDamageMultiplier);
    slotArgs.unk0 = 1;
    slotArgs.unk18 = 0.7f;
    slotDispatcherIter(cue, 10, &slotArgs);
    sndAddEmitter(0, (struct SndFVector *)muzzleMtx, (struct SndFVector *)p->frame.v.vel, 20.0f, 0.2f, 0, 0x31, 0x64, 0x32);
}

const u32 rodata_pad_0BD840 = 0x8FBE0030;
