#include "common.h"
#include "main/98960.h"

#include "PR/ultratypes.h"

#include "controller_settings.h"
#include "player.h"
#include "main/02420.h"
#include "main/3F160.h"
#include "main/56F50.h"
#include "main/bss_80139020.h"
#include "mission_overlay/0AEFF0.h"
#include "mission_overlay/0FCA20.h"
#include "mission_overlay/100A00.h"

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0BD840", D_mission_overlay_800A5FE0);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0BD840", D_mission_overlay_800A5FE8);

extern s32 D_main_bss_80130B58;
extern union ControllerSettings D_mission_overlay_8010BE18[4];
extern s32 D_mission_overlay_8010BEA8[4][0x10];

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
    D_mission_overlay_8010BEA8[arg0[0]][countTrailingZeros16(D_mission_overlay_8010BE18[arg0[0]].asStruct.thrust)] = 0;
}

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0BD840", computeT16Transform);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0BD840", D_mission_overlay_800A6074);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0BD840", playerT16MainUpdate);

typedef struct {
    u8 pad0[4];
    u8 *u4;
    u8 pad8[0x144 - 8];
} T16Cell;

extern u8 D_mission_overlay_80109A40[];
extern T16Cell D_main_bss_80138D18[];
extern u32 D_mission_overlay_8010CA1C;

void *walkMeshdef0List(char *);
void computeT16Transform(void *, s32);
void playerT16MainUpdate(void *, s32);
void allocateCraftAnimationStateForSlot(void *, s32, void *);
void *allocateAndInitCraftNpcContext(f32, f32, s32);
void tryPlaySpatialSoundWithGates(struct inner_player_struct *, void *);
void enqueueMeshTypeForCleanup(void *);
void addNpcToVisibilityBucket(s32, void *, void *, f32);
void advanceNpcOnCurvedPath(s32, s32, void *, void *);
void updatePlayerHudFrame(s32, void *, void *);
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
        self->unk08 = &p->posX;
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
        loadPlayerStartPosition(p, &p->posX);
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
        computeT16Transform(state, *(s32 *)arg2);
        playerT16MainUpdate(state, *(s32 *)arg2);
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

typedef struct {
    s16 unk0;
    u8 pad2[0x16];
    f32 unk18;
    u8 pad1C[4];
} T16SlotArgs;

extern char D_mission_overlay_800A6074[];
extern u8 D_mission_overlay_80109A48[];

void lookupHmtTextureByName(void *, char *, s32, void *, s32, s32);
u16 dispatchCueByCategory(s32, u16, void *, void *, s32, f32, f32);

void triggerT16Effect(s32 *arg0, s32 arg1) {
    u8 tex[0x30];
    T16SlotArgs args;
    struct inner_player_struct *p = &gPlayers[*arg0].inner;
    u16 cue;

    lookupHmtTextureByName(p->object, D_mission_overlay_800A6074, arg1 & 1, tex, 0, 0);
    cue = dispatchCueByCategory(0, p->unk0B6, tex, D_mission_overlay_80109A48, 1, 12.5f, p->blasterDamageMultiplier);
    args.unk0 = 1;
    args.unk18 = 0.7f;
    slotDispatcherIter(cue, 10, &args);
    play3DSoundEvent(0, (struct Unk3DVecCopy *)tex, (struct Unk3DVecCopy *)&p->unk028, 20.0f, 0.2f, 0, 0x31, 0x64, 0x32);
}

const u32 rodata_pad_0BD840 = 0x8FBE0030;
