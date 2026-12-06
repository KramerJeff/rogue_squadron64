#include "common.h"
#include "main/streamed_voices_3d_audio.h"

#include "PR/ultratypes.h"

#include "controller_settings.h"
#include "player.h"
#include "main/main_heap.h"
#include "main/npc_slots.h"
#include "main/mesh_objects.h"
#include "main/bss_80130B10.h"
#include "main/bss_80139020.h"
#include "mission_overlay/player_craft_physics.h"
#include "mission_overlay/hud_targeting.h"
#include "mission_overlay/craft_animation_slots.h"
#include "mission_overlay/player_hud_tracking.h"
#include "mission_overlay/player_xwing.h"
#include "main/npc_cues_emitters.h"
#include "main/craft_npc_spawning.h"

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/player_t16", D_mission_overlay_800A5FE0);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/player_t16", D_mission_overlay_800A5FE8);

extern s32 D_main_bss_80130B58;

s32 countTrailingZeros16(u16);

void playerT16Init(void *argv, s32 arg1, s32 arg2) {
    s32 *arg0 = argv;
    struct inner_player_struct *p = &gPlayers[arg1].inner;
    f32 hp;

    p->unk180.flags = arg2;
    arg0[0] = arg1;
    p->unk0B4 = 7;
    initPlayerCraftMovementMode(p);
    hp = 80.0f;
    if (D_main_bss_80130B58 & 0x40) {
        hp = 40.0f;
    }
    p->currentHealth = hp;
    p->unk0CC[7] = 3.0f;
    p->maxHealth = hp;
    p->unk0CC[8] = 3.0f;
    ((f32 *)arg0)[1] = 1.0f;
    p->unk0CC[9] = 0.2f;
    p->unk0CC[10] = 0.1f;
    p->unk0CC[11] = 1.8f;
    p->unk0CC[12] = 2.0f;
    p->unk0CC[14] = 15.0f;
    p->unk0CC[15] = 10.0f;
    p->unk0CC[28] = 0.0f;
    p->unk0CC[32] = 0.0f;
    p->unk0CC[17] = -30.0f;
    p->unk0CC[18] = -35.0f;
    p->unk0CC[19] = 30.0f;
    p->unk0CC[21] = 60.0f;
    p->unk0CC[22] = 180.0f;
    p->unk0CC[25] = 0.75f;
    p->unk0CC[26] = 2.0f;
    p->unk0CC[27] = 20.0f;
    p->unk0CC[29] = 10.0f;
    p->unk0CC[30] = 60.0f;
    p->unk0CC[31] = 10.0f;
    p->unk0CC[33] = 5.0f;
    p->unk0CC[20] = 0.0f;
    p->unk0CC[23] = 0.1f;
    p->unk0CC[24] = 0.1f;
    p->unk0CC[3] = 0.0f;
    p->unk0CC[4] = 0.0f;
    p->unk0CC[5] = 0.0f;
    p->blaster_to_fire = 0;
    p->unk0CC[34] = 40.0f;
    p->unk160[0] = 0.0f;
    p->unk160[1] = 0.3f;
    p->unk170[0] = 0.0f;
    p->unk160[2] = 0.5f;
    p->unk170[1] = 0.3f;
    D_mission_overlay_8010BEA8[arg0[0]][countTrailingZeros16(D_mission_overlay_8010BE18[arg0[0]].asStruct.thrust)] = 0.0f;
}


typedef struct {
    s32 idx;
    f32 f4;
} T16State;

extern struct {
    u8 pad[0x2A0];
} D_main_bss_8013800C[];
void updatePlayerCraftPhysics(struct inner_player_struct *, f32);
void computeBootConfigScaledVec4(s32, f32, f32, void *, f32, f32);

void computeT16Transform(T16State *e, f32 dt) {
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
            speed -= 0.3f;
        }
        tmp = e->f4 * 1.875f;
        if (speed < tmp) {
            speed = tmp;
        }
        speed = speed + D_mission_overlay_8010BEA8[e->idx][countTrailingZeros16(D_mission_overlay_8010BE18[e->idx].asStruct.thrust)] * 0.6f;
        /* a max that flow/jump2 later delete (k is reassigned before use); it leaves the second
           countTrailingZeros16 call and the dead k loads, and sets the saved-register numbering */
        thr = D_mission_overlay_8010BEA8[e->idx][countTrailingZeros16(D_mission_overlay_8010BE18[e->idx].asStruct.thrust)];
        if (k < thr) {
            k = thr;
        }
        if (D_main_bss_80130B88[e->idx].button & D_mission_overlay_8010BE18[e->idx].asStruct.thrust) {
            if (getCraftAnimationSlotFlag(0) == 0) {
                setCraftAnimationSlotParams(0, 1, 0.0f);
            }
        } else if (getCraftAnimationSlotFlag(0) == 1) {
            if (getCraftAnimationSlotValue(0) == 0.0f) {
                setCraftAnimationSlotParams(0, 1, 0.5f);
            }
        }
        if (!(D_main_bss_80130B88[e->idx].button & D_mission_overlay_8010BE18[e->idx].asStruct.brakes1) && !(D_main_bss_80130B88[e->idx].button & D_mission_overlay_8010BE18[e->idx].asStruct.thrust) && p->unk0CC[7] < 3.0f) {
            one = e->f4;
            tmp = one * 3.0f;
            speed += 0.3f;
            if (tmp < speed) {
                speed = tmp;
            }
        }
        /* needed to match: one is set in two blocks and tmp holds the 6.0 itself, so sched1 keeps the e->f4
           load first while 6.0 lives longer (6.0 gets $f2, e->f4 $f0) */
        one = e->f4;
        tmp = 6.0f;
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
    computeBootConfigScaledVec4(e->idx, k, k, &D_main_bss_8013800C[e->idx], (p->unk0CC[7] - e->f4 * 1.875f) / (e->f4 * 4.125f) + 1.0f, dt);
}

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/player_t16", D_mission_overlay_800A6074);

typedef struct {
    s16 unk0;
    u8 pad2[0x16];
    f32 unk18;
    u8 pad1C[4];
} T16SlotArgs;

extern char D_mission_overlay_800A6074[];
extern f32 D_mission_overlay_80109A48[3];

void playerT16MainUpdate(s32 *arg0, f32 dt) {
    u8 tex[0x30];
    T16SlotArgs args;
    u16 out[2];
    struct inner_player_struct *p;
    struct inner_player_struct *q;
    u16 cue;

    p = &gPlayers[*arg0].inner;
    if (gPlayers[p->unk0B8].inner.unk180.flags & 1) {
        if (0.0f < p->unk160[0]) {
            p->unk160[0] = p->unk160[0] - dt;
        } else if (D_main_bss_80130B88[*arg0].button & D_mission_overlay_8010BE18[*arg0].asStruct.fire_blasters) {
            p->unk160[0] = p->unk160[0] + p->unk160[1];
            q = &gPlayers[*arg0].inner;
            lookupHmtTextureByName(q->object, D_mission_overlay_800A6074, p->blaster_to_fire & 1, tex, 0, 0);
            cue = dispatchCueByCategory(0, q->unk0B6, (f32 *)tex, D_mission_overlay_80109A48, 1, 12.5f, q->blasterDamageMultiplier);
            args.unk0 = 1;
            args.unk18 = 0.7f;
            slotDispatcherIter(cue, 10, &args);
            play3DSoundEvent(0, (struct Unk3DVecCopy *)tex, (struct Unk3DVecCopy *)q->frame.v.vel, 20.0f, 0.2f, 0, 0x31, 0x64, 0x32);
            p->blaster_to_fire ^= 1;
        }
        if (tickHudInstanceTargetingAndSpawns(0, dt, p->frame.f, (void *)p->object, (D_main_bss_80130B88[*arg0].button & 0xFF) & (u8)D_mission_overlay_8010BE18[*arg0].asStruct.fire_secondary, out, p->unk0B6)) {
            dispatchHudInstanceWeaponEffect(0, p->unk0B6, p->frame.f, (void *)p->object, p->unk178, p->blaster_to_fire, out[0]);
        }
        if (D_main_bss_80130B88[*arg0].button & D_mission_overlay_8010BE18[*arg0].asStruct.fire_mode) {
            p->blaster_to_fire = 0;
            p->fire_mode = (p->fire_mode + 1) & 3;
        }
    }
    tickCraftAnimationSlot(0, dt);
}

typedef struct {
    u8 pad0[4];
    u8 *u4;
    u8 pad8[0x144 - 8];
} T16Cell;

extern u8 D_mission_overlay_80109A40[];
extern T16Cell D_main_bss_80138D18[];
extern u32 D_mission_overlay_8010CA1C;

void *walkMeshdef0List(char *);

void computeT16Transform(T16State *, f32);
void tryPlaySpatialSoundWithGates(struct inner_player_struct *, void *);
s32 attached3DSoundEmitterNpcHandler();
s32 attachedMeshOverlayNpcHandler();

s32 playerT16Update(struct D_80130BB8_type *self, u16 arg1, f32 *arg2) {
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
        spawnArgs = arg2; /* the target keeps a second copy of arg2 for the playerT16Init call */
        state = rs_malloc(8, 0);
        self->unk04 = state;
        p = &gPlayers[(s32)arg2[0]].inner;
        p->object = (struct object_entry *)walkMeshdef0List("t16");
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
        playerT16Init(state, (s32)spawnArgs[0], hasSlot);
        p->unk178 = refreshPlayerSecondaryWeaponHud(0);
        allocateCraftAnimationStateForSlot(p, 0, D_mission_overlay_80109A40);
        popNpcSlotFromTail(D_main_bss_80139560[1], self);
        popNpcSlotFromTail(D_main_bss_80139560[14], self);
        p->unk0BC = allocateAndInitCraftNpcContext(0.25f, 0.25f, 6);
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
        playerT16Init(state, p->unk0B8, 0x40);
        resetTransientPlayerStateFlags();
        resetCraftAnimationStateForSlot(0);
        return 1;
    case 2:
        p = &gPlayers[state[0]].inner;
        cancelSceneQueueHandle(p);
        destroySceneNpcsAndUnlink(p);
        rs_free(p->unk0BC);
        releaseMeshAsset((struct D_main_bss_801394E8_type *)p->object);
        teardownHudInstancesAndUnbindNpcs();
        freePlayerAuxBuffersIfActive(0);
        return 1;
    case 3:
        computeT16Transform((T16State *)state, *(f32 *)arg2);
        playerT16MainUpdate(state, *(f32 *)arg2);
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

void triggerT16Effect(s32 *arg0, s32 arg1) {
    u8 tex[0x30];
    T16SlotArgs args;
    struct inner_player_struct *p = &gPlayers[*arg0].inner;
    u16 cue;

    lookupHmtTextureByName(p->object, D_mission_overlay_800A6074, arg1 & 1, tex, 0, 0);
    cue = dispatchCueByCategory(0, p->unk0B6, (f32 *)tex, D_mission_overlay_80109A48, 1, 12.5f, p->blasterDamageMultiplier);
    args.unk0 = 1;
    args.unk18 = 0.7f;
    slotDispatcherIter(cue, 10, &args);
    play3DSoundEvent(0, (struct Unk3DVecCopy *)tex, (struct Unk3DVecCopy *)p->frame.v.vel, 20.0f, 0.2f, 0, 0x31, 0x64, 0x32);
}

const u32 rodata_pad_0BD840 = 0x8FBE0030;
