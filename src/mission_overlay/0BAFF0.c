#include "common.h"
#include "main/98960.h"

#include "mission_overlay/0BAFF0.h"

#include "controller_settings.h"
#include "game_settings.h"
#include "player.h"
#include "main/02420.h"
#include "main/3F160.h"
#include "main/56F50.h"
#include "main/bss_80130B10.h"
#include "main/bss_80139020.h"
#include "mission_overlay/0AEFF0.h"
#include "mission_overlay/0FCA20.h"
#include "mission_overlay/100A00.h"

extern union ControllerSettings D_mission_overlay_8010BE18[4];

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0BAFF0", playerFalconInit);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0BAFF0", computeFalconFlightTransform);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0BAFF0", D_mission_overlay_800A5E00);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0BAFF0", D_mission_overlay_800A5E04);

extern s32 D_mission_overlay_80109998[];
extern u8 D_mission_overlay_801099A0[];

void lookupHmtTextureByName(s32, s32, s32, void *, void *, s32);
u16 dispatchCueByCategory(s32, u16, void *, void *, s32, f32, f32);

void triggerFalconEngineEffect(s32 *arg0, s32 arg1) {
    u8 pos[0x30];
    u8 dir[0x30];
    s32 *table = D_mission_overlay_80109998; /* separate local: sets the address load order */
    s32 *name = table + (u8)arg1;
    struct inner_player_struct *p = &gPlayers[*arg0].inner;
    s32 clip;

    lookupHmtTextureByName((s32)p->object, *name, 0, pos, dir, 0);
    dispatchCueByCategory(0, p->unk0B6, pos, D_mission_overlay_801099A0, 1, 12.5f, p->blasterDamageMultiplier);
    lookupHmtTextureByName((s32)p->object, *name, 1, pos, dir, 1);
    dispatchCueByCategory(0, p->unk0B6, pos, D_mission_overlay_801099A0, 1, 12.5f, p->blasterDamageMultiplier);
    play3DSoundEvent(0, (struct Unk3DVecCopy *)pos, (struct Unk3DVecCopy *)&p->unk028, 20.0f, 0.2f, 0, 0x2F, 0x6E, 0x3C);
    clip = 0x28C;
    if (gGameSettings.currentLevel != 0xF) {
        clip = 0x133;
    }
    playSpeechClipOncePerLevel(clip, 9);
}

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0BAFF0", bindFalconSubmodelMaterials);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0BAFF0", playerFalconMainUpdate);

void playerFalconMainUpdate(void *, s32 *, f32);
u8 tickHudInstanceTargetingAndSpawns(s32, f32, void *, s32, s32, void *, s32);
void dispatchHudInstanceWeaponEffect(s32, s32, void *, s32, s32, s32, s32);

void spawnFalconEngineParticles(s32 *arg0, f32 dt) {
    u16 out[2];
    struct inner_player_struct *p;

    p = &gPlayers[*arg0].inner;
    if (gPlayers[p->unk0B8].inner.unk180.flags & 1) {
        if (0.0f < p->unk160[0]) {
            p->unk160[0] = p->unk160[0] - dt;
        } else if (D_main_bss_80130B88[*arg0].button & D_mission_overlay_8010BE18[*arg0].asStruct.fire_blasters) {
            p->unk160[0] = p->unk160[0] + p->unk160[1];
            triggerFalconEngineEffect(arg0, (u8)p->blaster_to_fire);
            p->blaster_to_fire ^= 1;
        }
        if (tickHudInstanceTargetingAndSpawns(0, dt, &p->posX, (s32)p->object, (D_main_bss_80130B88[*arg0].button & 0xFF) & (u8)D_mission_overlay_8010BE18[*arg0].asStruct.fire_secondary, out, p->unk0B6)) {
            dispatchHudInstanceWeaponEffect(0, p->unk0B6, &p->posX, (s32)p->object, p->unk178, p->blaster_to_fire, out[0]);
        }
        if (D_main_bss_80130B88[*arg0].button & D_mission_overlay_8010BE18[*arg0].asStruct.fire_mode) {
            p->blaster_to_fire = 0;
            p->fire_mode = (p->fire_mode + 1) & 3;
        }
    }
    playerFalconMainUpdate(p, arg0, dt);
    tickCraftAnimationSlot(0, dt);
}

typedef struct {
    u8 pad0[4];
    u8 *p4;
    u8 pad8[0x144 - 8];
} FalconUpdCam;

extern FalconUpdCam D_main_bss_80138D18[];
extern u32 D_mission_overlay_8010CA1C;
extern u8 D_mission_overlay_80109990[];

void *walkMeshdef0List(char *);
void playerFalconInit(s32 *, s32, s32);
void allocateCraftAnimationStateForSlot(void *, s32, void *);
void *allocateAndInitCraftNpcContext(f32, f32, s32);
void computeFalconFlightTransform(s32 *, s32);
void tryPlaySpatialSoundWithGates(struct inner_player_struct *, void *);
void enqueueMeshTypeForCleanup(s32);
void addNpcToVisibilityBucket(s32, s32, void *, f32);
void advanceNpcOnCurvedPath(s32, s32, void *, void *);
void updatePlayerHudFrame(s32, void *, void *);
s32 attached3DSoundEmitterNpcHandler();
s32 attachedMeshOverlayNpcHandler();

s32 playerFalconUpdate(struct D_80130BB8_type *self, u16 arg1, u32 *arg2) {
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
        spawnArgs = (f32 *)arg2; /* the target keeps a second copy of arg2 for the playerFalconInit call */
        state = rs_malloc(0xC4, 0);
        self->unk04 = state;
        p = &gPlayers[(s32)*(f32 *)arg2].inner;
        p->object = (struct object_entry *)walkMeshdef0List("falcon");
        p->unk0B6 = self->unk16;
        self->unk0C = (u32)p->object;
        self->unk08 = &p->posX;
        if (0.0f <= *(f32 *)arg2) {
            gPlayers[(s32)*(f32 *)arg2].unk002 = self->unk16;
            p->unk0B8 = (s32)*(f32 *)arg2;
            hasSlot = 1;
        } else {
            hasSlot = 0;
        }
        loadPlayerStartPosition(p, NULL);
        playerFalconInit(state, (s32)*spawnArgs, hasSlot);
        p->unk178 = refreshPlayerSecondaryWeaponHud(0);
        allocateCraftAnimationStateForSlot(p, 0, D_mission_overlay_80109990);
        popNpcSlotFromTail(D_main_bss_80139560[1], self);
        popNpcSlotFromTail(D_main_bss_80139560[14], self);
        p->unk0BC = allocateAndInitCraftNpcContext(0.6125f, 0.6125f, 5);
        args[0] = self->unk16;
        args[1] = p->unk0B4;
        spawnNpcOfType((npc_update)attached3DSoundEmitterNpcHandler, args, 1, 0x64);
        spawnNpcOfType((npc_update)attachedMeshOverlayNpcHandler, &self->unk16, 1, 0x64);
        return 1;
    case 12:
        p = &gPlayers[*state].inner;
        p->unk184 = 2.0f;
        p->unk180.flags = (p->unk180.flags & 0xFFDF) | 0x40;
        loadPlayerStartPosition(p, &p->posX);
        playerFalconInit(state, p->unk0B8, 0x40);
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
        computeFalconFlightTransform(state, *arg2);
        spawnFalconEngineParticles(state, *(f32 *)arg2);
        return 1;
    case 5:
        tryPlaySpatialSoundWithGates(&gPlayers[*state].inner, arg2);
        if (*(u16 *)arg2 != 0xFFFF) {
            destroyNpcSlotByIndex(*(u16 *)arg2);
        }
        return 1;
    case 4:
        p = &gPlayers[*state].inner;
        enqueueMeshTypeForCleanup((s32)p->object);
        if (!(p->unk180.flags & 0x100)) {
            if (*(u16 *)(D_main_bss_80138D18[p->unk0B8].p4 + 4) != 3) {
                addNpcToVisibilityBucket(arg2[0], (s32)p->object, &p->posX, 1.0f);
                if (!(p->unk180.flags & 0x80)) {
                    advanceNpcOnCurvedPath(arg2[2], arg2[0], &p->posX, p->unk0BC);
                }
            }
            updatePlayerHudFrame(0, arg2, &p->posX);
        }
        return 1;
    }
    return 1;
}

#if 0
// https://decomp.me/scratch/yyxM0
f32 integrateFalconFlightPhysics(f32 arg0, f32 arg1, f32 arg2) {
    f32 temp_fa0;
    f32 var_fv0;

    if (!(fabsf(arg1 - arg0) > 0.35f)) {
        return arg1;
    }
    if (!(arg0 < arg1)) {
        if (!((arg0 - arg1) > 180.0f)) {
            var_fv0 = -70.0f;
        } else {
            var_fv0 = 70.0f;
        }
    } else {
        if (!(arg1 - arg0 > 180.0f)) {
            var_fv0 = 70.0f;
        } else {
            var_fv0 = -70.0f;
        }
    }
    arg0 += (arg2 * var_fv0);
    if (arg0 < 0.0f) {
        arg0 += 360.0f;
    } else if (360.0f < arg0) {
        arg0 -= 360.0f;
    }
    return arg0;
}

// DO NOT DELETE ME I AM REQUIRED FOR MATCHING
const u32 rodata_pad_0BAFF0[2] = {
    0x03A0F021,
    0x24040014,
};
#else
INCLUDE_ASM("asm/nonmatchings/mission_overlay/0BAFF0", integrateFalconFlightPhysics);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0BAFF0", D_mission_overlay_800A5ED4);
#endif
