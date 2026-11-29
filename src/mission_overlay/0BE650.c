#include "common.h"
#include "PR/ultratypes.h"
#include "controller_settings.h"
#include "player.h"
#include "main/02420.h"
#include "main/3F160.h"
#include "main/6C310.h"
#include "main/bss_80139020.h"
#include "mission_overlay/0AEFF0.h"
#include "mission_overlay/0FCA20.h"
#include "main/1D000.h"
#include "main/192E0.h"
#include "main/56F50.h"
#include "main/5D220.h"
#include "main/98960.h"
#include "main/bss_80130B10.h"
#include "mission_overlay/0B64C0.h"
#include "mission_overlay/100A00.h"

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0BE650", D_mission_overlay_800A60D0);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0BE650", D_mission_overlay_800A60D8);

extern s32 D_main_bss_80130B58;
extern union ControllerSettings D_mission_overlay_8010BE18[4];
extern f32 D_mission_overlay_8010BEA8[4][0x10];
s32 countTrailingZeros16(u16);
void *lookupHmtMaterialByName(void *, char *, void *);

void playerNabooStarfighterInit(void *argv, s32 arg1, s32 arg2) {
    s32 *arg0 = argv;
    struct inner_player_struct *p = &gPlayers[arg1].inner;
    f32 hp;

    p->unk180.flags = arg2;
    arg0[0] = arg1;
    p->unk0B4 = 8;
    initPlayerCraftMovementMode(p);
    hp = 150.0f;
    if (D_main_bss_80130B58 & 0x40) {
        hp = 40.0f;
    }
    p->currentHealth = hp;
    p->maxHealth = hp;
    p->unk0CC[28] = 0.0f;
    p->unk0CC[32] = 0.0f;
    p->unk0CC[20] = 0.0f;
    p->unk0CC[3] = 0.0f;
    p->unk0CC[4] = 0.0f;
    p->unk0CC[5] = 0.0f;
    p->blaster_to_fire = 0;
    p->unk160[0] = 0.0f;
    p->unk0CC[7] = 3.0f;
    p->unk0CC[8] = 3.0f;
    p->unk0CC[9] = 0.1f;
    p->unk0CC[10] = 0.1f;
    p->unk0CC[12] = 3.0f;
    p->unk0CC[11] = 1.6f;
    p->unk0CC[14] = 15.0f;
    p->unk0CC[15] = 10.0f;
    p->unk0CC[17] = -40.0f;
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
    p->unk0CC[33] = 5.0f;
    p->unk0CC[34] = 40.0f;
    p->unk0CC[23] = 0.1f;
    p->unk160[2] = 0.32f;
    p->unk0CC[24] = 0.1f;
    p->unk160[1] = 0.08f;
    p->unk170[0] = 0.0f;
    p->unk170[1] = 0.08f;
    D_mission_overlay_8010BEA8[arg0[0]][countTrailingZeros16(D_mission_overlay_8010BE18[arg0[0]].asStruct.thrust)] = 0.0f;
    ((u8 *)arg0)[4] = 0;
    *(u16 *)((u8 *)arg0 + 6) = 0xFFFF;
    arg0[7] = (s32)lookupHmtMaterialByName(p->object, "f_trns_l", arg0 + 5);
    arg0[8] = (s32)lookupHmtMaterialByName(p->object, "f_trns_r", arg0 + 6);
}

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0BE650", buildNabooSubmodelTransform);

typedef struct {
    u8 pad0[4];
    struct {
        u8 pad0[4];
        u16 unk4;
    } *unk4;
    u8 pad8[0x13C];
} NabooCamSlot;

typedef struct {
    f32 x, y, z;
} NabooVec;

typedef struct {
    s32 playerIdx;       /* 0x00 */
    u8 toggle;           /* 0x04 */
    u8 pad5;
    u16 lockTarget;      /* 0x06 */
    NabooVec lockPos;    /* 0x08 */
} NabooState;

extern NabooCamSlot D_main_bss_80138D18[];
extern NabooVec D_mission_overlay_80109AB4[];
extern f32 D_mission_overlay_80109A60[3];

void accumulateVectorInObjectFrame(void *, void *, void *);
u8 tickHudInstanceTargetingAndSpawns(s32, f32, void *, s32, s32, void *, s32);
void dispatchHudInstanceWeaponEffect(s32, s32, void *, s32, s32, s32, s32);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0BE650", triggerNabooEngineEffect);

#if 0
// NON_MATCHING: score 47 - regalloc: target keeps 8 saved regs (tmp/dirA/axis pointers in s0/s1/s2, quat pointer reuses s1, dirA re-addressed as sp+0x2C in the rotate calls); this draft needs a 9th (s8) and a differently numbered set
void triggerNabooEngineEffect(NabooState *arg0, s32 arg1, NabooVec *arg2) {
    struct {
        NabooVec pos;     /* 0x20 */
        NabooVec dirA;    /* 0x2C */
        NabooVec dirB;    /* 0x38 */
        u8 pad[0xC];
        NabooVec tmp;     /* 0x50 */
        u8 pad1[4];
        NabooVec axis;    /* 0x60 */
        u8 pad2[4];
        f32 quat[4];      /* 0x70 */
    } s;
    s32 idx = arg1 & 1;
    struct inner_player_struct *p = &gPlayers[arg0->playerIdx].inner;
    f32 ang;
    f32 scale;

    lookupHmtTextureByName((struct D_main_bss_801394E8_type *)p->object, (u8 *)"a_b", idx, &s.pos.x, 0, 0);
    if (D_main_bss_80138D18[arg0->playerIdx].unk4->unk4 == 3) {
        accumulateVectorInObjectFrame(&s.pos, &D_mission_overlay_80109AB4[idx], p);
    }
    if (arg0->lockTarget != 0xFFFF) {
        s.tmp.x = arg0->lockPos.x - s.pos.x;
        s.tmp.y = arg0->lockPos.y - s.pos.y;
        s.tmp.z = arg0->lockPos.z - s.pos.z;
        normalize_vector(&s.tmp.x);
        ang = constMinusSinfApprox(vec3Dot(&s.dirA.x, &s.tmp.x)) * 57.29577637f;
        vec3Cross(&s.axis.x, &s.dirA.x, &s.tmp.x);
        scale = 0.8f;
        if (D_main_bss_80138D18[arg0->playerIdx].unk4->unk4 != 3) {
            scale = 0.4f;
        }
        ang *= scale;
        quatFromAxisAngleSafe(s.quat, &s.axis.x, ang);
        s.tmp = s.dirA;
        rotateVec3ByQuat(s.quat, &s.tmp.x, &s.dirA.x);
        s.tmp = s.dirB;
        rotateVec3ByQuat(s.quat, &s.tmp.x, &s.dirB.x);
    }
    dispatchCueByCategory(2, p->unk0B6, &s.pos.x, D_mission_overlay_80109A60, 1, 15.0f, p->blasterDamageMultiplier);
    if (arg2 != NULL) {
        *arg2 = s.pos;
    }
}
#endif

void tickPlayerCraftBlinkIndicator(NabooState *arg0, f32 dt) {
    f32 sp28[3];
    u16 out[2];
    struct inner_player_struct *p;

    p = &gPlayers[arg0->playerIdx].inner;
    if (gPlayers[p->unk0B8].inner.unk180.flags & 1) {
        if (0.0f < p->unk160[0]) {
            p->unk160[0] = p->unk160[0] - dt;
        } else if (D_main_bss_80130B88[arg0->playerIdx].button & D_mission_overlay_8010BE18[arg0->playerIdx].asStruct.fire_blasters) {
            if (gPlayers[arg0->playerIdx].inner.fire_mode == 1) {
                p->unk160[0] = p->unk160[0] + p->unk160[2];
                triggerNabooEngineEffect(arg0, p->blaster_to_fire, NULL);
                triggerNabooEngineEffect(arg0, p->blaster_to_fire + 1, NULL);
                play3DSoundEvent(0, (struct Unk3DVecCopy *)&p->posX, (struct Unk3DVecCopy *)&p->unk028, 20.0f, 0.2f, 0, 0x71, 0x5A, 0x28);
            } else {
                p->unk160[0] = p->unk160[0] + p->unk160[1];
                triggerNabooEngineEffect(arg0, p->blaster_to_fire, (NabooVec *)sp28);
                p->blaster_to_fire ^= 1;
                play3DSoundEvent(0, (struct Unk3DVecCopy *)sp28, (struct Unk3DVecCopy *)&p->unk028, 20.0f, 0.2f, 0, 0x71, 0x5A, 0x28);
            }
        }
        if (tickHudInstanceTargetingAndSpawns(0, dt, &p->posX, (s32)p->object, (D_main_bss_80130B88[arg0->playerIdx].button & 0xFF) & (u8)D_mission_overlay_8010BE18[arg0->playerIdx].asStruct.fire_secondary, out, p->unk0B6)) {
            dispatchHudInstanceWeaponEffect(0, p->unk0B6, &p->posX, (s32)p->object, p->unk178, arg0->toggle, out[0]);
            arg0->toggle ^= 1;
        }
        if (D_main_bss_80130B88[arg0->playerIdx].button & D_mission_overlay_8010BE18[arg0->playerIdx].asStruct.fire_mode) {
            p->blaster_to_fire = 0;
            p->fire_mode ^= 1;
        }
    }
    {
        u16 t = findLockOnTarget(&p->posX, &arg0->lockPos, arg0->lockTarget, 8.0f, 0.992f, 15.0f);
        out[0] = t;
        if (t != 0xFFFF) {
            arg0->lockTarget = t;
        } else {
            arg0->lockTarget = 0xFFFF;
        }
    }
    tickCraftAnimationSlot(0, dt);
}


extern u32 D_mission_overlay_8010CA1C;
extern u8 D_mission_overlay_80109AAC[];

void *walkMeshdef0List(char *);

void buildNabooSubmodelTransform(s32 *, f32);
void tryPlaySpatialSoundWithGates(struct inner_player_struct *, void *);
void updatePlayerHudFrame(s32, void *, void *);
s32 attached3DSoundEmitterNpcHandler();
s32 attachedMeshOverlayNpcHandler();

s32 playerNabooStarfighterUpdate(struct D_80130BB8_type *self, u16 arg1, u32 *arg2) {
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
        state = rs_malloc(0x24, 0);
        self->unk04 = state;
        p = &gPlayers[(s32)*(f32 *)arg2].inner;
        p->object = (struct object_entry *)walkMeshdef0List("koelsch");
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
        playerNabooStarfighterInit(state, (s32)*spawnArgs, hasSlot);
        p->unk178 = refreshPlayerSecondaryWeaponHud(0);
        allocateCraftAnimationStateForSlot((u8 *)p, 0, (struct CraftAnimList *)D_mission_overlay_80109AAC);
        popNpcSlotFromTail(D_main_bss_80139560[1], self);
        popNpcSlotFromTail(D_main_bss_80139560[14], self);
        p->unk0BC = allocateAndInitCraftNpcContext(0.15f, 0.25f, 8);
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
        playerNabooStarfighterInit(state, p->unk0B8, 0x40);
        resetTransientPlayerStateFlags();
        resetCraftAnimationStateForSlot(0);
        return 1;
    case 2:
        p = &gPlayers[*state].inner;
        destroySceneNpcsAndUnlink(p);
        cancelSceneQueueHandle(p);
        teardownHudInstancesAndUnbindNpcs();
        freePlayerAuxBuffersIfActive(0);
        rs_free(p->unk0BC);
        releaseMeshAsset((struct D_main_bss_801394E8_type *)p->object);
        return 1;
    case 3:
        buildNabooSubmodelTransform(state, *(f32 *)arg2);
        tickPlayerCraftBlinkIndicator((NabooState *)state, *(f32 *)arg2);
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
            if (D_main_bss_80138D18[p->unk0B8].unk4->unk4 != 3) {
                addNpcToVisibilityBucket((struct UnkRenderCtx *)arg2[0], (struct D_main_bss_801394E8_type *)p->object, (f32 (*)[3])&p->posX, 1.0f);
                if (!(p->unk180.flags & 0x80)) {
                    advanceNpcOnCurvedPath((struct CraftNode **)arg2[2], (void *)arg2[0], (struct BankingBasis *)&p->posX, (struct CraftNpcCtx *)p->unk0BC);
                }
            }
            updatePlayerHudFrame(0, arg2, &p->posX);
        }
        return 1;
    }
    return 1;
}

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0BE650", fake_func_800BEBFC);

/* Garbage word in the alignment padding after the last rodata literal. */
const u32 rodata_pad_0BE650[] = { 0x93C20012 };

