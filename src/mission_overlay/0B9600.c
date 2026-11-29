#include "common.h"
#include "main/98960.h"

#include "PR/ultratypes.h"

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
#include "main/5D220.h"
#include "main/6C310.h"

extern s32 D_main_bss_80130B58;
void *lookupHmtMaterialByName(void *, char *, void *);
void playerVwingInit(s32 *, s32, s32);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0B9600", D_mission_overlay_800A5C20);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0B9600", D_mission_overlay_800A5C28);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0B9600", playerVwingInit);

#if 0
// NON_MATCHING: score 12 - float literal regalloc: target keeps 0.2f in $f10 (lower priority than the multi-use 20/50), we put it in $f6
void playerVwingInit(s32 *arg0, s32 arg1, s32 arg2) {
    struct inner_player_struct *p = &gPlayers[arg1].inner;
    f32 hp;

    p->unk180.flags = arg2;
    arg0[0] = arg1;
    p->unk0B4 = 3;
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
    p->unk0CC[9] = 0.14999999f;
    p->unk0CC[7] = 3.0f;
    p->unk0CC[8] = 3.0f;
    p->unk0CC[10] = 0.33333334f;
    p->unk0CC[11] = 1.6f;
    p->unk0CC[12] = 1.5f;
    p->unk0CC[14] = 15.0f;
    p->unk0CC[15] = 20.0f;
    p->unk0CC[17] = -40.0f;
    p->unk0CC[18] = -45.0f;
    p->unk0CC[19] = 50.0f;
    p->unk0CC[21] = 45.0f;
    p->unk0CC[22] = 75.0f;
    p->unk0CC[27] = 20.0f;
    p->unk0CC[29] = 10.0f;
    p->unk0CC[31] = 10.0f;
    p->unk0CC[34] = 50.0f;
    p->unk0CC[23] = 0.25f;
    p->unk0CC[24] = 0.25f;
    p->unk170[1] = p->unk160[1] = 0.2f;
    p->unk0CC[25] = 0.75f;
    p->unk0CC[26] = 1.75f;
    p->unk0CC[30] = 60.0f;
    p->unk0CC[33] = 5.0f;
    p->unk160[2] = 0.05f;
    arg0[6] = 0;
    ((u8 *)arg0)[0x1C] = 0;
    ((u8 *)arg0)[0x1D] = 0;
    p->unk170[0] = 0.0f;
    p->unk190 = 0;
    arg0[3] = (s32)lookupHmtMaterialByName(p->object, "f_trns_l", arg0 + 1);
    arg0[4] = (s32)lookupHmtMaterialByName(p->object, "f_trns_r", arg0 + 2);
    *(u16 *)(arg0 + 8) = 0xFFFF;
}
#endif

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0B9600", updateVwingEngineEffect);

typedef struct {
    f32 x, y, z;
} VwingVec;

struct VwingState {
    s32 slot;
    u8 pad04[0x1C];
    u16 unk20;
    u16 pad22;
    VwingVec target;
};

typedef struct {
    u8 pad0[4];
    struct {
        u8 pad0[4];
        u16 unk4;
    } *unk4;
    u8 pad8[0x13C];
} VwingNodeMeta;

extern VwingNodeMeta D_main_bss_80138D18[];
extern VwingVec D_mission_overlay_80109974[];
extern f32 D_mission_overlay_80109920[3];
void accumulateVectorInObjectFrame(void *, void *, void *);
void quatFromAxisAngle(void *, void *, f32);
void quatFromAxisAngleSafe(void *, void *, f32);
void rotateVec3ByQuat(void *, void *, void *);
void vec3Cross(void *, void *, void *);
f32 vec3Dot(void *, void *);
f32 normalize_vector(void *);
f32 constMinusSinfApprox(f32);
s32 dispatchCueByCategory(s32, u16, f32 *, f32 *, s32, f32, f32);


INCLUDE_ASM("asm/nonmatchings/mission_overlay/0B9600", orientVwingSubmodelByQuat);

#if 0
// NON_MATCHING: score 83 - frame/regalloc: the target spills the u8 arg3 copy to the stack (sb a3,0x90(sp)) and caches &sp80 in s2; we keep arg3 in s8
void orientVwingSubmodelByQuat(struct VwingState *arg0, s32 arg1, f32 arg2, u8 arg3, VwingVec *arg4) {
    struct { VwingVec v[4]; } sp20m;
    VwingVec sp50;
    f32 sp60[4];
    struct { VwingVec v; f32 w; } sp70;
    struct { VwingVec v; f32 w; } sp80;
    u8 sp90;
    f32 ang;
    f32 scale;
    s32 s0;
    struct inner_player_struct *s4;

    s0 = arg1 & 1;
    sp90 = arg3;
    s4 = &gPlayers[arg0->slot].inner;
    lookupHmtTextureByName((struct D_main_bss_801394E8_type *)s4->object, (u8 *)"a_b", s0, &sp20m.v[0].x, 0, 0);
    if (D_main_bss_80138D18[arg0->slot].unk4->unk4 == 3) {
        accumulateVectorInObjectFrame(&sp20m.v[0], &D_mission_overlay_80109974[s0], s4);
    }
    if (gPlayers[arg0->slot].inner.fire_mode == 1) {
        quatFromAxisAngle(sp60, &sp20m.v[1], arg2);
        rotateVec3ByQuat(sp60, &sp20m.v[2], &sp50);
        sp20m.v[0].x += sp50.x * 0.015f;
        sp20m.v[0].y += sp50.y * 0.015f;
        sp20m.v[0].z += sp50.z * 0.015f;
        if (D_main_bss_80138D18[arg0->slot].unk4->unk4 != 3) {
            goto done;
        }
    }
    if (arg0->unk20 != 0xFFFF) {
        sp70.v.x = arg0->target.x - sp20m.v[0].x;
        sp70.v.y = arg0->target.y - sp20m.v[0].y;
        sp70.v.z = arg0->target.z - sp20m.v[0].z;
        normalize_vector(&sp70.v);
        ang = constMinusSinfApprox(vec3Dot(&sp20m.v[1], &sp70.v)) * 57.295776f;
        vec3Cross(&sp80.v, &sp20m.v[1], &sp70.v);
        if (D_main_bss_80138D18[arg0->slot].unk4->unk4 != 3) {
            scale = 0.4f;
        } else {
            scale = 0.6f;
            if (gPlayers[arg0->slot].inner.fire_mode != 1) {
                scale = 0.8f;
            }
        }
        ang *= scale;
        quatFromAxisAngleSafe(sp60, &sp80.v, ang);
        sp70.v = sp20m.v[1];
        rotateVec3ByQuat(sp60, &sp70.v, &sp20m.v[1]);
        sp70.v = sp20m.v[2];
        rotateVec3ByQuat(sp60, &sp70.v, &sp20m.v[2]);
    }
done:
    dispatchCueByCategory(0, s4->unk0B6, &sp20m.v[0].x, D_mission_overlay_80109920, sp90, 12.5f, s4->blasterDamageMultiplier);
    *arg4 = sp20m.v[0];
}
#endif

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0B9600", tickVwingEngineAudio);

extern u32 D_mission_overlay_8010CA1C;
extern s32 D_main_bss_80130B58;
extern u8 D_mission_overlay_8010996C[];

void *walkMeshdef0List(char *);
void *lookupHmtMaterialByName(void *, char *, void *);
void playerVwingInit(s32 *, s32, s32);
void initVec4TripletFromArgs(void *, f32, f32, f32);
void mat3x4Multiply(void *, void *, void *);
void updateVwingEngineEffect(s32 *, f32);
void tickVwingEngineAudio(s32 *, f32);
void tryPlaySpatialSoundWithGates(struct inner_player_struct *, void *);
void updatePlayerHudFrame(s32, void *, void *);
s32 attached3DSoundEmitterNpcHandler();
s32 attachedMeshOverlayNpcHandler();

s32 playerVwingUpdate(struct D_80130BB8_type *self, u16 arg1, u32 *arg2) {
    s32 *state = (s32 *)self->unk04;
    struct inner_player_struct *p;
    s32 hasSlot;
    u16 args[2];
    f32 *spawnArgs;
    struct CraftNpcCtx *ctx;

    if (arg1 != 2 && (D_mission_overlay_8010CA1C & 4)) {
        return 1;
    }
    switch (arg1) {
    case 1:
        spawnArgs = (f32 *)arg2;
        state = rs_malloc(0x30, 0);
        self->unk04 = state;
        p = &gPlayers[(s32)*(f32 *)arg2].inner;
        p->object = (struct object_entry *)walkMeshdef0List("vwing");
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
        playerVwingInit(state, (s32)*spawnArgs, hasSlot);
        p->unk178 = refreshPlayerSecondaryWeaponHud(0);
        allocateCraftAnimationStateForSlot((u8 *)p, 0, (struct CraftAnimList *)D_mission_overlay_8010996C);
        popNpcSlotFromTail(D_main_bss_80139560[1], self);
        popNpcSlotFromTail(D_main_bss_80139560[14], self);
        if (D_main_bss_80130B58 & 2) {
            ctx = allocateAndInitCraftNpcContext(0.13f, 0.26f, 0xB);
        } else {
            ctx = allocateAndInitCraftNpcContext(0.2f, 0.15f, 1);
        }
        p->unk0BC = ctx;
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
        playerVwingInit(state, p->unk0B8, 0x40);
        resetTransientPlayerStateFlags();
        resetCraftAnimationStateForSlot(0);
        return 1;
    case 2:
        p = &gPlayers[*state].inner;
        cancelSceneQueueHandle(p);
        destroySceneNpcsAndUnlink(p);
        rs_free(p->unk0BC);
        releaseMeshAsset((struct D_main_bss_801394E8_type *)p->object);
        teardownHudInstancesAndUnbindNpcs();
        freePlayerAuxBuffersIfActive(0);
        return 1;
    case 3:
        updateVwingEngineEffect(state, *(f32 *)arg2);
        tickVwingEngineAudio(state, *(f32 *)arg2);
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
                if (D_main_bss_80130B58 & 2) {
                    f32 sp18[0x30 / 4];
                    initVec4TripletFromArgs((void *)sp18, 1.4f, 1.4f, 1.4f);
                    mat3x4Multiply((void *)((u8 *)p->object + 0x28), (void *)sp18, (void *)((u8 *)p->object + 0x28));
                }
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
