#include "common.h"

#include "PR/ultratypes.h"
#include "PR/os.h"

#include "controller_settings.h"
#include "game_settings.h"
#include "player.h"
#include "main/02420.h"
#include "main/3F160.h"
#include "main/56F50.h"
#include "main/98960.h"
#include "main/bss_80130B10.h"
#include "main/bss_80139020.h"
#include "mission_overlay/0AEFF0.h"
#include "mission_overlay/0B4EC0.h"
#include "mission_overlay/0FCA20.h"
#include "mission_overlay/100A00.h"
#include "mission_overlay/0B64C0.h"

u32 D_mission_overlay_8010BC80[4];
f32 D_mission_overlay_8010BC90[4];

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0B4EC0", D_mission_overlay_800A5820);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0B4EC0", D_mission_overlay_800A5828);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0B4EC0", D_mission_overlay_800A5830);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0B4EC0", D_mission_overlay_800A5838);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0B4EC0", D_mission_overlay_800A5840);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0B4EC0", D_mission_overlay_800A5848);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0B4EC0", playerXwingInit);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0B4EC0", playWeaponFireSound);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0B4EC0", playerXwingFireBlaster);

// Per-craft state of the X-wing player NPC (self->unk04).
typedef struct {
    s32 idx;
    f32 f4;
    s32 w8;
    u8 padC[0xC];
    u8 b18;
    u8 b19;
    u16 h1A;
    u8 b1C[0x10];
} XwState;

typedef struct {
    u8 pad0[4];
    u8 *u4;
    u8 pad8[0x144 - 8];
} XwCell;

extern union ControllerSettings D_mission_overlay_8010BE18[4];
extern XwCell D_main_bss_80138D18[];

void playerXwingFireBlaster(void *, u32, void *);
u8 tickHudInstanceTargetingAndSpawns(s32, f32, void *, void *, u8, void *, s32);
void dispatchHudInstanceWeaponEffect(s32, s32, void *, void *, s32, s32, s32);

void playXwingEngineSound(XwState *e, f32 dt) {
    struct inner_player_struct *p;
    struct player_struct *players;
    f32 f;
    struct { u8 b[0x10]; } sp28;
    u16 out[2];
    s32 mode;
    u32 w;

    p = &gPlayers[e->idx].inner;
    /* Assigned after p: the target derives the gPlayers address from &gPlayers[0].inner.
     */
    players = gPlayers;
    if (players[p->unk0B8].inner.unk180.flags & 1) {
        D_mission_overlay_8010BC80[e->idx] = e->w8;
        D_mission_overlay_8010BC90[e->idx] = e->f4;
        f = p->unk160[0];
        if (0.0f < f) {
            p->unk160[0] = f - dt;
        } else if (D_main_bss_80130B88[e->idx].button & D_mission_overlay_8010BE18[e->idx].asStruct.fire_blasters) {
            w = e->w8;
            if (w != 1) {
                mode = players[e->idx].inner.fire_mode;
                if (mode == 1) {
                    p->unk160[0] = f + p->unk160[2];
                    playerXwingFireBlaster(e, p->blaster_to_fire, 0);
                    playerXwingFireBlaster(e, p->blaster_to_fire + 1, 0);
                    p->blaster_to_fire ^= 2;
                    play3DSoundEvent(0, (struct Unk3DVecCopy *)&p->posX, (struct Unk3DVecCopy *)&p->unk028, 20.0f, 0.2f, 0, 3, 0x5A, 0x28);
                } else if (mode == 2) {
                    p->unk160[0] = (f32)((f64)f + (f64)p->unk160[2] * 1.5);
                    playerXwingFireBlaster(e, 0, 0);
                    playerXwingFireBlaster(e, 1, 0);
                    playerXwingFireBlaster(e, 2, 0);
                    playerXwingFireBlaster(e, 3, 0);
                    play3DSoundEvent(0, (struct Unk3DVecCopy *)&p->posX, (struct Unk3DVecCopy *)&p->unk028, 20.0f, 0.2f, 0, 4, 0x5A, 0x28);
                } else {
                    p->unk160[0] = f + p->unk160[1];
                    playerXwingFireBlaster(e, p->blaster_to_fire, &sp28);
                    p->blaster_to_fire = (p->blaster_to_fire + 1) & 3;
                    play3DSoundEvent(0, (struct Unk3DVecCopy *)&sp28, (struct Unk3DVecCopy *)&p->unk028, 20.0f, 0.2f, 0, 2, 0x5A, 0x28);
                }
            } else if (e->b18 == 0) {
                e->b18 = w;
                if (e->f4 > 0.95f) {
                    playSpeechClipOncePerLevel(gGameSettings.currentLevel != 0xF ? 0x134 : 0x28C, 9);
                }
            }
        } else {
            e->b18 = 0;
        }
        if (tickHudInstanceTargetingAndSpawns(0, dt, &p->posX, p->object, D_main_bss_80130B88[e->idx].button & D_mission_overlay_8010BE18[e->idx].asArray[14], out, p->unk0B6)) {
            dispatchHudInstanceWeaponEffect(0, p->unk0B6, &p->posX, p->object, p->unk178, e->b19, out[0]);
            e->b19 ^= 1;
        }
        if (D_main_bss_80130B88[e->idx].button & D_mission_overlay_8010BE18[e->idx].asStruct.fire_mode) {
            p->fire_mode++;
            if ((s32)p->fire_mode >= 3) {
                p->fire_mode = 0;
            }
            p->blaster_to_fire = 0;
        }
    }
    {
        void *pos = &p->posX;
        f32 range = 9.0f;
        u8 *lockState = e->b1C;
        s32 prevTarget = e->h1A;
        u16 found;
        s32 target;
        if (*(u16 *)(D_main_bss_80138D18[e->idx].u4 + 4) == 3) {
            range = 16.0f;
        }
        found = findLockOnTarget(pos, lockState, prevTarget, range, 0.992f, 12.5f);
        target = found;
        out[0] = found;
        /* Redundant branch: both arms store the same halfword, and the target keeps it. */
        if (target != 0xFFFF) {
            e->h1A = found;
        } else {
            e->h1A = target;
        }
    }
    tickCraftAnimationSlot(0, dt);
}

extern u8 D_mission_overlay_801097BC[];
extern u32 D_mission_overlay_8010CA1C;

void *walkMeshdef0List(char *);
void playerXwingInit(void *, s32, s32);
void playWeaponFireSound(void *, s32);
void allocateCraftAnimationStateForSlot(void *, s32, void *);
void *allocateAndInitCraftNpcContext(f32, f32, s32);
void tryPlaySpatialSoundWithGates(struct inner_player_struct *, void *);
void enqueueMeshTypeForCleanup(void *);
void addNpcToVisibilityBucket(s32, void *, void *, f32);
void advanceNpcOnCurvedPath(s32, s32, void *, void *);
void updatePlayerHudFrame(s32, void *, void *);
s32 attached3DSoundEmitterNpcHandler();
s32 attachedMeshOverlayNpcHandler();

s32 playerXwingUpdate(struct D_80130BB8_type *self, u16 arg1, f32 *arg2) {
    XwState *state = (XwState *)self->unk04;
    struct inner_player_struct *p;
    s32 hasSlot;
    u16 args[2];
    f32 *spawnArgs;

    if (arg1 != 2 && (D_mission_overlay_8010CA1C & 4)) {
        return 1;
    }
    switch (arg1) {
    case 1:
        spawnArgs = arg2; /* the target keeps a second copy of arg2 for the playerXwingInit call */
        state = rs_malloc(0x28, 0);
        self->unk04 = (void *)state;
        p = &gPlayers[(s32)arg2[0]].inner;
        p->object = (struct object_entry *)walkMeshdef0List("xwing");
        p->unk0B6 = self->unk16;
        self->unk0C = (u32)p->object;
        self->unk08 = (void *)(&p->posX);
        if (arg2[0] >= 0.0f) {
            gPlayers[(s32)arg2[0]].unk002 = self->unk16;
            p->unk0B8 = (s32)arg2[0];
            hasSlot = 1;
        } else {
            hasSlot = 0;
        }
        loadPlayerStartPosition(p, NULL);
        playerXwingInit(state, (s32)spawnArgs[0], hasSlot);
        p->unk178 = refreshPlayerSecondaryWeaponHud(0);
        allocateCraftAnimationStateForSlot(p, 0, D_mission_overlay_801097BC);
        popNpcSlotFromTail(D_main_bss_80139560[1], self);
        popNpcSlotFromTail(D_main_bss_80139560[14], self);
        p->unk0BC = allocateAndInitCraftNpcContext(0.25f, 0.25f, 2);
        args[0] = self->unk16;
        args[1] = p->unk0B4;
        spawnNpcOfType((npc_update)attached3DSoundEmitterNpcHandler, args, 1, 0x64);
        spawnNpcOfType((npc_update)attachedMeshOverlayNpcHandler, &self->unk16, 1, 0x64);
        return 1;
    case 12:
        p = &gPlayers[state->idx].inner;
        p->unk184 = 2.0f;
        p->unk180.flags = (p->unk180.flags & 0xFFDF) | 0x40;
        loadPlayerStartPosition(p, &p->posX);
        playerXwingInit(state, p->unk0B8, 0x40);
        resetTransientPlayerStateFlags();
        resetCraftAnimationStateForSlot(0);
        return 1;
    case 2:
        p = &gPlayers[state->idx].inner;
        cancelSceneQueueHandle(p);
        destroySceneNpcsAndUnlink(p);
        teardownHudInstancesAndUnbindNpcs();
        freePlayerAuxBuffersIfActive(0);
        rs_free(p->unk0BC);
        releaseMeshAsset((struct D_main_bss_801394E8_type *)p->object);
        return 1;
    case 3:
        playWeaponFireSound(state, *(s32 *)arg2);
        playXwingEngineSound(state, *arg2);
        return 1;
    case 5:
        tryPlaySpatialSoundWithGates(&gPlayers[state->idx].inner, arg2);
        if (*(u16 *)arg2 != 0xFFFF) {
            destroyNpcSlotByIndex(*(u16 *)arg2);
        }
        return 1;
    case 4:
        p = &gPlayers[state->idx].inner;
        enqueueMeshTypeForCleanup(p->object);
        if (!(p->unk180.flags & 0x100)) {
            if (*(u16 *)(D_main_bss_80138D18[p->unk0B8].u4 + 4) != 3) {
                addNpcToVisibilityBucket(*(s32 *)arg2, p->object, &p->posX, 1.0f);
                if (!(p->unk180.flags & 0x80)) {
                    advanceNpcOnCurvedPath(((s32 *)arg2)[2], *(s32 *)arg2, &p->posX, p->unk0BC);
                }
            }
            updatePlayerHudFrame(0, arg2, &p->posX);
        }
        return 1;
    }
    return 1;
}

u8 isWeaponSlotReady(u8 arg0) {
    u8 ret;
    ret = 0;
    if ((D_mission_overlay_8010BC80[arg0] != 1) || !(0.95f < D_mission_overlay_8010BC90[arg0])) {
        ret = 1;
    }
    return ret;
}

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0B4EC0", fake_func_800B58B4);

// DO NOT DELTE ME I AM REQUIRED FOR MATCHING
const u32 rodat_pad_0B4EC0 = 0x24640001;
