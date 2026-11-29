#include "common.h"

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

extern u8 D_main_bss_80137DBC[][0x2A0];
extern s32 D_main_bss_80130B58;
extern union ControllerSettings D_mission_overlay_8010BE18[4];
extern s32 D_mission_overlay_8010BEA8[4][0x10];

s32 countTrailingZeros16(u16);

void playerT16Init(void *argv, s32 arg1, s32 arg2) {
    s32 *arg0 = argv;
    u8 *p = D_main_bss_80137DBC[arg1];
    f32 hp;

    *(s16 *)(p + 0x180) = arg2;
    arg0[0] = arg1;
    *(u16 *)(p + 0xB4) = 7;
    initPlayerCraftMovementMode((struct inner_player_struct *)p);
    hp = 80.0f;
    if (D_main_bss_80130B58 & 0x40) {
        hp = 40.0f;
    }
    *(f32 *)(p + 0xC0) = hp;
    *(f32 *)(p + 0xE8) = 3.0f;
    *(f32 *)(p + 0xC4) = hp;
    *(f32 *)(p + 0xEC) = 3.0f;
    ((f32 *)arg0)[1] = 1.0f;
    *(f32 *)(p + 0xF0) = 0.2f;
    *(f32 *)(p + 0xF4) = 0.1f;
    *(f32 *)(p + 0xF8) = 1.8f;
    *(f32 *)(p + 0xFC) = 2.0f;
    *(f32 *)(p + 0x104) = 15.0f;
    *(f32 *)(p + 0x108) = 10.0f;
    *(s32 *)(p + 0x13C) = 0;
    *(s32 *)(p + 0x14C) = 0;
    *(f32 *)(p + 0x110) = -30.0f;
    *(f32 *)(p + 0x114) = -35.0f;
    *(f32 *)(p + 0x118) = 30.0f;
    *(f32 *)(p + 0x120) = 60.0f;
    *(f32 *)(p + 0x124) = 180.0f;
    *(f32 *)(p + 0x130) = 0.75f;
    *(f32 *)(p + 0x134) = 2.0f;
    *(f32 *)(p + 0x138) = 20.0f;
    *(f32 *)(p + 0x140) = 10.0f;
    *(f32 *)(p + 0x144) = 60.0f;
    *(f32 *)(p + 0x148) = 10.0f;
    *(f32 *)(p + 0x150) = 5.0f;
    *(s32 *)(p + 0x11C) = 0;
    *(f32 *)(p + 0x128) = 0.1f;
    *(f32 *)(p + 0x12C) = 0.1f;
    *(s32 *)(p + 0xD8) = 0;
    *(s32 *)(p + 0xDC) = 0;
    *(s32 *)(p + 0xE0) = 0;
    *(u16 *)(p + 0x158) = 0;
    *(f32 *)(p + 0x154) = 40.0f;
    *(s32 *)(p + 0x160) = 0;
    *(f32 *)(p + 0x164) = 0.3f;
    *(s32 *)(p + 0x170) = 0;
    *(f32 *)(p + 0x168) = 0.5f;
    *(f32 *)(p + 0x174) = 0.3f;
    D_mission_overlay_8010BEA8[arg0[0]][countTrailingZeros16(D_mission_overlay_8010BE18[arg0[0]].asStruct.thrust)] = 0;
}

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0BD840", computeT16Transform);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0BD840", D_mission_overlay_800A6074);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0BD840", playerT16MainUpdate);

typedef struct {
    u8 *mesh;
    u8 pad04[0xB4 - 4];
    u16 u0B4;
    u16 u0B6;
    s32 u0B8;
    void *u0BC;
    u8 pad0C0[0x178 - 0xC0];
    s32 u178;
    u8 pad17C[0x180 - 0x17C];
    u16 u180;
    u8 pad182[2];
    f32 u184;
    u8 pad188[0x2A0 - 0x188];
} T16Player;

typedef struct {
    u8 pad0[4];
    u8 *u4;
    u8 pad8[0x144 - 8];
} T16Cell;

extern u8 D_mission_overlay_80109A40[];
extern T16Cell D_main_bss_80138D18[];
extern u32 D_mission_overlay_8010CA1C;

void *walkMeshdef0List(char *);
void loadPlayerStartPosition(void *, void *);
void computeT16Transform(void *, s32);
void playerT16MainUpdate(void *, s32);
void allocateCraftAnimationStateForSlot(void *, s32, void *);
void *allocateAndInitCraftNpcContext(f32, f32, s32);
void tryPlaySpatialSoundWithGates(void *, void *);
void enqueueMeshTypeForCleanup(void *);
void addNpcToVisibilityBucket(s32, void *, void *, f32);
void advanceNpcOnCurvedPath(s32, s32, void *, void *);
void updatePlayerHudFrame(s32, void *, void *);
s32 attached3DSoundEmitterNpcHandler();
s32 attachedMeshOverlayNpcHandler();

s32 playerT16Update(struct D_80130BB8_type *self, u16 arg1, f32 *arg2) {
    s32 *state = (s32 *)self->unk04;
    T16Player *p;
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
        p = (T16Player *)D_main_bss_80137DBC[(s32)arg2[0]];
        p->mesh = walkMeshdef0List("t16");
        p->u0B6 = self->unk16;
        self->unk0C = (u32)p->mesh;
        self->unk08 = (u8 *)p + 4;
        if (arg2[0] >= 0.0f) {
            ((u16 *)D_main_bss_80137DBC[(s32)arg2[0]])[-1] = self->unk16;
            p->u0B8 = (s32)arg2[0];
            hasSlot = 1;
        } else {
            hasSlot = 0;
        }
        loadPlayerStartPosition(p, NULL);
        playerT16Init(state, (s32)spawnArgs[0], hasSlot);
        p->u178 = refreshPlayerSecondaryWeaponHud(0);
        allocateCraftAnimationStateForSlot(p, 0, D_mission_overlay_80109A40);
        popNpcSlotFromTail(D_main_bss_80139560[1], self);
        popNpcSlotFromTail(D_main_bss_80139560[14], self);
        p->u0BC = allocateAndInitCraftNpcContext(0.25f, 0.25f, 6);
        args[0] = self->unk16;
        args[1] = p->u0B4;
        spawnNpcOfType((npc_update)attached3DSoundEmitterNpcHandler, args, 1, 0x64);
        spawnNpcOfType((npc_update)attachedMeshOverlayNpcHandler, &self->unk16, 1, 0x64);
        return 1;
    case 12:
        p = (T16Player *)D_main_bss_80137DBC[state[0]];
        p->u184 = 2.0f;
        p->u180 = (p->u180 & 0xFFDF) | 0x40;
        loadPlayerStartPosition(p, (u8 *)p + 4);
        playerT16Init(state, p->u0B8, 0x40);
        resetTransientPlayerStateFlags();
        resetCraftAnimationStateForSlot(0);
        return 1;
    case 2:
        p = (T16Player *)D_main_bss_80137DBC[state[0]];
        cancelSceneQueueHandle((struct inner_player_struct *)p);
        destroySceneNpcsAndUnlink((struct inner_player_struct *)p);
        rs_free(p->u0BC);
        releaseMeshAsset((struct D_main_bss_801394E8_type *)p->mesh);
        teardownHudInstancesAndUnbindNpcs();
        freePlayerAuxBuffersIfActive(0);
        return 1;
    case 3:
        computeT16Transform(state, *(s32 *)arg2);
        playerT16MainUpdate(state, *(s32 *)arg2);
        return 1;
    case 5:
        tryPlaySpatialSoundWithGates(D_main_bss_80137DBC[state[0]], arg2);
        if (*(u16 *)arg2 != 0xFFFF) {
            destroyNpcSlotByIndex(*(u16 *)arg2);
        }
        return 1;
    case 4:
        p = (T16Player *)D_main_bss_80137DBC[state[0]];
        enqueueMeshTypeForCleanup(p->mesh);
        if (!(p->u180 & 0x100)) {
            if (*(u16 *)(D_main_bss_80138D18[p->u0B8].u4 + 4) != 3) {
                addNpcToVisibilityBucket(*(s32 *)arg2, p->mesh, (u8 *)p + 4, 1.0f);
                if (!(p->u180 & 0x80)) {
                    advanceNpcOnCurvedPath(((s32 *)arg2)[2], *(s32 *)arg2, (u8 *)p + 4, p->u0BC);
                }
            }
            updatePlayerHudFrame(0, arg2, (u8 *)p + 4);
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
void play3DSoundEvent(s32, void *, void *, f32, f32, s32, s32, s32, s32);

void triggerT16Effect(s32 *arg0, s32 arg1) {
    u8 tex[0x30];
    T16SlotArgs args;
    struct inner_player_struct *p = (struct inner_player_struct *)D_main_bss_80137DBC[*arg0];
    u16 cue;

    lookupHmtTextureByName(p->object, D_mission_overlay_800A6074, arg1 & 1, tex, 0, 0);
    cue = dispatchCueByCategory(0, p->unk0B6, tex, D_mission_overlay_80109A48, 1, 12.5f, p->blasterDamageMultiplier);
    args.unk0 = 1;
    args.unk18 = 0.7f;
    slotDispatcherIter(cue, 10, &args);
    play3DSoundEvent(0, tex, &p->unk028, 20.0f, 0.2f, 0, 0x31, 0x64, 0x32);
}

const u32 rodata_pad_0BD840 = 0x8FBE0030;
