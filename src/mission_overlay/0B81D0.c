#include "common.h"
#include "PR/ultratypes.h"
#include "controller_settings.h"
#include "player.h"
#include "hob.h"
#include "main/02420.h"
#include "main/1D000.h"
#include "main/192E0.h"
#include "main/3F160.h"
#include "main/56F50.h"
#include "main/5A750.h"
#include "main/5D220.h"
#include "main/6C310.h"
#include "main/98960.h"
#include "main/bss_80130B10.h"
#include "main/bss_80139020.h"
#include "mission_overlay/0AEFF0.h"
#include "mission_overlay/0B4EC0.h"
#include "mission_overlay/0B64C0.h"
#include "mission_overlay/0BF800.h"
#include "mission_overlay/0FCA20.h"
#include "mission_overlay/100A00.h"

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0B81D0", D_mission_overlay_800A5B20);

typedef struct {
    s32 playerIdx;           /* 0x00 */
    u16 lockTarget;          /* 0x04 */
    u16 pad06;               /* 0x06 */
    f32 targetAngle;         /* 0x08 */
    f32 angle;               /* 0x0C */
    struct meshdef0 *node;   /* 0x10 */
    u8 *obj;                 /* 0x14 */
} YwingState;

typedef struct {
    u8 pad0[4];
    struct {
        u8 pad0[4];
        u16 unk4;
    } *unk4;
    u8 pad8[0x13C];
} EffectCueMeta;

extern EffectCueMeta D_main_bss_80138D18[];

extern s32 D_main_bss_80130B58;
void *lookupHmtMaterialByName(void *, char *, void *);

void playerYwingInit(YwingState *arg0, s32 arg1, s32 arg2) {
    struct inner_player_struct *p = &gPlayers[arg1].inner;
    f32 hp;

    p->unk180.flags = arg2;
    arg0->playerIdx = arg1;
    p->unk0B4 = 1;
    initPlayerCraftMovementMode(p);
    hp = 350.0f;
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
    p->unk0CC[9] = 0.025f;
    p->unk0CC[7] = 2.25f;
    p->unk0CC[8] = 2.25f;
    p->unk0CC[10] = 0.1125000045f;
    p->unk0CC[11] = 1.3f;
    p->unk0CC[12] = 2.0f;
    p->unk0CC[14] = 15.0f;
    p->unk0CC[15] = 10.0f;
    p->unk0CC[17] = -40.0f;
    p->unk0CC[18] = -35.0f;
    p->unk0CC[19] = 60.0f;
    p->unk0CC[21] = 60.0f;
    p->unk0CC[22] = 180.0f;
    p->unk0CC[25] = 0.75f;
    p->unk0CC[26] = 2.0f;
    p->unk0CC[27] = 10.0f;
    p->unk0CC[29] = 5.0f;
    p->unk0CC[30] = 40.0f;
    p->unk0CC[31] = 5.0f;
    p->unk0CC[33] = 5.0f;
    p->unk0CC[34] = 40.0f;
    // matching trick: the two 0.25f stores are kept apart so the constant's longer live range gives it $f12
    p->unk160[1] = 0.25f;
    p->unk0CC[23] = 0.1f;
    p->unk0CC[24] = 0.15f;
    p->unk160[2] = 0.5f;
    p->unk170[0] = 0.0f;
    p->unk170[1] = 0.25f;
    arg0->lockTarget = 0xFFFF;
    arg0->targetAngle = 0.0f;
    arg0->angle = 0.0f;
    arg0->obj = lookupHmtMaterialByName(p->object, "tpgn_trn", &arg0->node);
}

extern struct {
    f32 v[0x2A0 / 4];
} D_main_bss_8013800C[];
void updatePlayerCraftPhysics(struct inner_player_struct *, f32);
void computeBootConfigScaledVec4(s32, f32, f32, void *, f32, f32);

void tickCraftAbilityCooldown(YwingState *arg0, f32 dt) {
    struct inner_player_struct *p;
    f32 v;

    p = &gPlayers[arg0->playerIdx].inner;
    if (gPlayers[p->unk0B8].inner.unk180.flags & 1) {
        v = p->unk0CC[8];
        if ((D_main_bss_80130B88[arg0->playerIdx].button & D_mission_overlay_8010BE18[arg0->playerIdx].asStruct.brakes1) &&
            !(D_main_bss_80130B88[arg0->playerIdx].button & D_mission_overlay_8010BE18[arg0->playerIdx].asStruct.thrust)) {
            v -= 0.1125000045f;
        }
        if (v < 1.6875f) {
            v = 1.6875f;
        }
        if (D_main_bss_80130B88[arg0->playerIdx].button & D_mission_overlay_8010BE18[arg0->playerIdx].asStruct.thrust) {
            v += 0.075f;
            if (!getCraftAnimationSlotFlag(0)) {
                setCraftAnimationSlotParams(0, 1, 0.0f);
            }
        } else if (getCraftAnimationSlotFlag(0) == 1) {
            if (getCraftAnimationSlotValue(0) == 0.0f) {
                setCraftAnimationSlotParams(0, 1, 0.5f);
            }
        }
        if (3.375f < v) {
            v = 3.375f;
        }
        p->unk0CC[8] = v;
        if (p->unk0CC[9] < v - p->unk0CC[7]) {
            p->unk0CC[7] = p->unk0CC[7] + p->unk0CC[9];
        } else {
            p->unk0CC[7] = v;
        }
        if (v - p->unk0CC[7] < -p->unk0CC[10]) {
            p->unk0CC[7] = p->unk0CC[7] - p->unk0CC[10];
        } else {
            p->unk0CC[7] = v;
        }
    }
    updatePlayerCraftPhysics(p, dt);
    {
        // matching trick: the named local makes the 1.0f literal load come before the playerIdx load
        f32 one = 1.0f;
        computeBootConfigScaledVec4(arg0->playerIdx, 0.28125f, 0.28125f, &D_main_bss_8013800C[arg0->playerIdx], one, dt);
    }
}

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0B81D0", D_mission_overlay_800A5B9C);

typedef struct {
    f32 x, y, z;
} YwingVec;

extern f32 D_mission_overlay_80109908[3];
extern f32 D_mission_overlay_801098FC[3];
void accumulateVectorInObjectFrame(void *, void *, void *);

static inline void poseYwingNode(u8 *obj, struct meshdef0 *node, f32 angle0, f32 angle1) {
    f32 (*mtx)[3] = (f32 (*)[3])(obj + 0x1C);

    clearVec4QuadStruct(mtx);
    if (node->flags & 1) {
        addVec3At0x24(mtx, -node->somevector0[0], -node->somevector0[1], -node->somevector0[2]);
    }
    if (node->flags & 2) {
        applyScaleToMat3x4(mtx, node->somevector1[0], node->somevector1[1], node->somevector1[2]);
    }
    if (node->flags & 4) {
        composeQuatToMat3x4(mtx, node->somequat0);
    }
    composeRotationMatrixSlot0(mtx, angle0);
    composeRotationMatrixSlot1(mtx, angle1);
    if ((node->flags & 9) == 9) {
        addVec3At0x24(mtx, node->somevector2[0] + node->somevector0[0], node->somevector2[1] + node->somevector0[1],
                      node->somevector2[2] + node->somevector0[2]);
    } else if ((node->flags & 9) == 8) {
        addVec3At0x24(mtx, node->somevector2[0], node->somevector2[1], node->somevector2[2]);
    } else if (node->flags & 1) {
        addVec3At0x24(mtx, node->somevector0[0], node->somevector0[1], node->somevector0[2]);
    }
}

void orientEffectToVelocity(struct inner_player_struct *p, YwingState *st, f32 dt) {
    f32 sp18[4][3];
    f32 sp48[4][3];
    YwingVec sp78;
    YwingVec sp88;
    YwingVec sp98;
    f32 spA8[4][3];
    u16 lock;
    f32 y;
    f32 len;
    f32 roll;

    lock = findLockOnTarget(&p->posX, &sp88, st->lockTarget, 11.0f, 0.965f, 10.0f);
    if (lock != 0xFFFF) {
        st->lockTarget = lock;
        mat34CrossRowsAndCopyPos(sp18, (f32 (*)[3])&p->posX, 1.0f);
        mat3x3InverseInto(sp48, sp18);
        lookupHmtTextureByName((struct D_main_bss_801394E8_type *)p->object, (u8 *)"scnd", 0, spA8[0], 0, 0);
        if (D_main_bss_80138D18[st->playerIdx].unk4->unk4 == 3) {
            accumulateVectorInObjectFrame(spA8, D_mission_overlay_80109908, p);
        }
        transformVec3ByMat34(sp48, &sp88.x, &sp78.x);
        transformVec3ByMat34(sp48, spA8[0], &sp98.x);
        sp78.x -= sp98.x;
        sp78.y -= sp98.y;
        sp78.z -= sp98.z;
        normalize_vector(&sp78.x);
        y = sp78.y;
        sp78.y = 0.0f;
        len = normalize_vector(&sp78.x);
        st->targetAngle = sinfApprox(vec3Dot(&sp78.x, D_mission_overlay_801098FC)) * 57.29577637f;
        if (y < 0.0f) {
            roll = constMinusSinfApprox(len) * 57.29577637f;
            if (22.5f < roll) {
                roll = 22.5f;
            }
        } else {
            roll = 0.0f;
        }
    } else {
        st->targetAngle = 0.0f;
        roll = 0.0f;
    }
    if (st->angle < st->targetAngle) {
        st->angle = st->angle + dt * 15.0f;
        if (st->targetAngle < st->angle) {
            st->angle = st->targetAngle;
        }
    } else {
        st->angle = st->angle - dt * 15.0f;
        if (st->angle < st->targetAngle) {
            st->angle = st->targetAngle;
        }
    }
    poseYwingNode(st->obj, st->node, roll, st->angle);
}

typedef struct {
    f32 x, y, z;
} EffectCueVec;

extern char D_mission_overlay_800A5B9C[];
extern f32 D_mission_overlay_801098B0[3];
extern EffectCueVec D_mission_overlay_801098E4[];
void dispatchHudInstanceWeaponEffect(s32, s32, void *, void *, s32, s32, s32);

/* Texture-space scratch for lookupHmtTextureByName; only the first vector is used here. */
typedef struct {
    EffectCueVec v;
    u8 pad[0x20];
} EffectCueScratch;

/* Body of emitTexturedEffectCue, inlined three times into spawnTexturedExplosionBurst. The scratch struct
   belongs to the caller (in the target it sits between the caller's other locals). The `name` temporary
   (load order) is needed to match. */
static inline void emitTexturedEffectCueBody(s32 *arg0, s32 arg1, EffectCueVec *arg2, EffectCueScratch *sp20) {
    s32 s2;
    struct inner_player_struct *s1;
    char *name = D_mission_overlay_800A5B9C;

    s2 = arg1 & 1;
    s1 = &gPlayers[*arg0].inner;
    lookupHmtTextureByName((struct D_main_bss_801394E8_type *)s1->object, (u8 *)name, s2, &sp20->v.x, 0, 0);
    if (D_main_bss_80138D18[*arg0].unk4->unk4 == 3) {
        accumulateVectorInObjectFrame(&sp20->v, &D_mission_overlay_801098E4[s2], s1);
    }
    dispatchCueByCategory(0, s1->unk0B6, (f32 *)&sp20->v, D_mission_overlay_801098B0, 1, 12.5f, s1->blasterDamageMultiplier);
    *arg2 = sp20->v;
}

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0B81D0", spawnTexturedExplosionBurst);

#if 0
// NON_MATCHING: score 1 - instructions identical; only the dead `lui v0,0x8014` at rom 0xB8B98 lacks its %hi(D_main_bss_80138D18) reloc in the target .s (needs a reloc_addrs.txt line)
void spawnTexturedExplosionBurst(YwingState *st, f32 dt) {
    EffectCueVec pos;
    EffectCueScratch scratch; // matching trick: caller-owned scratch puts out at sp+0x68, after it
    union {
        u32 word; // matching trick: the u32 member makes the slot SImode (no 8-byte rounding), so the spill lands at sp+0x6C
        u16 half[2];
    } out;
    f32 *ctx;
    struct inner_player_struct *p;

    p = &gPlayers[st->playerIdx].inner;
    ctx = (f32 *)getNpcContextByIndex(gPlayers[p->unk0B8].inner.unk28A)->unk04;
    if (gPlayers[p->unk0B8].inner.unk180.flags & 1) {
        if (0.0f < p->unk160[0]) {
            p->unk160[0] = p->unk160[0] - dt;
        } else if (D_main_bss_80130B88[st->playerIdx].button & D_mission_overlay_8010BE18[st->playerIdx].asStruct.fire_blasters) {
            if (gPlayers[st->playerIdx].inner.fire_mode == 1) {
                p->unk160[0] = p->unk160[0] + p->unk160[2];
                emitTexturedEffectCueBody(&st->playerIdx, p->blaster_to_fire, &pos, &scratch);
                emitTexturedEffectCueBody(&st->playerIdx, p->blaster_to_fire + 1, &pos, &scratch);
                p->blaster_to_fire ^= 2;
            } else {
                p->unk160[0] = p->unk160[0] + p->unk160[1];
                emitTexturedEffectCueBody(&st->playerIdx, p->blaster_to_fire, &pos, &scratch);
                p->blaster_to_fire = (p->blaster_to_fire + 1) & 1;
            }
            play3DSoundEvent(0, (struct Unk3DVecCopy *)&pos, (struct Unk3DVecCopy *)&p->unk028, 20.0f, 0.2f, 0, 2, 0x5A, 0x28);
        }
        if (tickHudInstanceTargetingAndSpawns(0, dt, &p->posX, (void *)p->object, (D_main_bss_80130B88[st->playerIdx].button & 0xFF) & (u8)D_mission_overlay_8010BE18[st->playerIdx].asStruct.fire_secondary, &out, p->unk0B6)) {
            dispatchHudInstanceWeaponEffect(0, p->unk0B6, &p->posX, (void *)p->object, p->unk178, p->blaster_to_fire, out.half[0]);
            if (D_main_bss_80138D18[p->unk0B8].unk4->unk4 == 3) {
                ctx[5] = 2.0f;
            }
        }
        if (tickHudInstanceTargetingAndSpawns(1, dt, &p->posX, (void *)p->object, (D_main_bss_80130B88[st->playerIdx].button & 0xFF) & (u8)D_mission_overlay_8010BE18[st->playerIdx].asStruct.special, &out, p->unk0B6)) {
            dispatchHudInstanceWeaponEffect(1, p->unk0B6, &p->posX, (void *)p->object, 1, p->blaster_to_fire, out.half[0]);
        }
        if (D_main_bss_80130B88[st->playerIdx].button & D_mission_overlay_8010BE18[st->playerIdx].asStruct.fire_mode) {
            p->blaster_to_fire = 0;
            p->fire_mode ^= 1;
        }
    }
    orientEffectToVelocity(p, st, dt);
    tickCraftAnimationSlot(0, dt);
}
#endif

extern u32 D_mission_overlay_8010CA1C;
extern u8 D_mission_overlay_801098DC[];

void *walkMeshdef0List(char *);
void spawnTexturedExplosionBurst(YwingState *, f32);
void tryPlaySpatialSoundWithGates(struct inner_player_struct *, void *);
void updatePlayerHudFrame(s32, void *, void *);
s32 attached3DSoundEmitterNpcHandler();
s32 attachedMeshOverlayNpcHandler();

s32 playerYwingUpdate(struct D_80130BB8_type *self, u16 arg1, u32 *arg2) {
    YwingState *state = (YwingState *)self->unk04;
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
        state = rs_malloc(0x18, 0);
        self->unk04 = (void *)state;
        p = &gPlayers[(s32)*(f32 *)arg2].inner;
        p->object = (struct object_entry *)walkMeshdef0List("ywing");
        p->unk0B6 = self->unk16;
        self->unk0C = (u32)p->object;
        self->unk08 = (void *)&p->posX;
        if (0.0f <= *(f32 *)arg2) {
            gPlayers[(s32)*(f32 *)arg2].unk002 = self->unk16;
            p->unk0B8 = (s32)*(f32 *)arg2;
            hasSlot = 1;
        } else {
            hasSlot = 0;
        }
        loadPlayerStartPosition(p, NULL);
        playerYwingInit(state, (s32)*spawnArgs, hasSlot);
        configurePlayerSecondaryWeaponHud(1, 1, 0xFF, 0);
        p->unk178 = refreshPlayerSecondaryWeaponHud(0);
        allocateCraftAnimationStateForSlot((u8 *)p, 0, (struct CraftAnimList *)D_mission_overlay_801098DC);
        popNpcSlotFromTail(D_main_bss_80139560[1], self);
        popNpcSlotFromTail(D_main_bss_80139560[14], self);
        p->unk0BC = allocateAndInitCraftNpcContext(0.15f, 0.3f, 3);
        args[0] = self->unk16;
        args[1] = p->unk0B4;
        spawnNpcOfType((npc_update)attached3DSoundEmitterNpcHandler, args, 1, 0x64);
        spawnNpcOfType((npc_update)attachedMeshOverlayNpcHandler, &self->unk16, 1, 0x64);
        return 1;
    case 12:
        p = &gPlayers[state->playerIdx].inner;
        p->unk184 = 2.0f;
        p->unk180.flags = (p->unk180.flags & 0xFFDF) | 0x40;
        loadPlayerStartPosition(p, &p->posX);
        playerYwingInit(state, p->unk0B8, 0x40);
        resetTransientPlayerStateFlags();
        resetCraftAnimationStateForSlot(0);
        return 1;
    case 2:
        p = &gPlayers[state->playerIdx].inner;
        cancelSceneQueueHandle(p);
        destroySceneNpcsAndUnlink(p);
        rs_free(p->unk0BC);
        releaseMeshAsset((struct D_main_bss_801394E8_type *)p->object);
        teardownHudInstancesAndUnbindNpcs();
        freePlayerAuxBuffersIfActive(0);
        return 1;
    case 3:
        tickCraftAbilityCooldown(state, *(f32 *)arg2);
        spawnTexturedExplosionBurst(state, *(f32 *)arg2);
        return 1;
    case 5:
        tryPlaySpatialSoundWithGates(&gPlayers[state->playerIdx].inner, arg2);
        if (*(u16 *)arg2 != 0xFFFF) {
            destroyNpcSlotByIndex(*(u16 *)arg2);
        }
        return 1;
    case 4:
        p = &gPlayers[state->playerIdx].inner;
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

/* Out-of-line twin of emitTexturedEffectCueBody (the target's copy keeps the scratch struct in its own frame).
   The unused pad (stack size) and the `name` temporary (load order) are needed to match. */
void emitTexturedEffectCue(s32 *arg0, s32 arg1, EffectCueVec *arg2) {
    EffectCueScratch sp20;
    s32 s2;
    struct inner_player_struct *s1;
    char *name = D_mission_overlay_800A5B9C;

    s2 = arg1 & 1;
    s1 = &gPlayers[*arg0].inner;
    lookupHmtTextureByName((struct D_main_bss_801394E8_type *)s1->object, (u8 *)name, s2, &sp20.v.x, 0, 0);
    if (D_main_bss_80138D18[*arg0].unk4->unk4 == 3) {
        accumulateVectorInObjectFrame(&sp20.v, &D_mission_overlay_801098E4[s2], s1);
    }
    dispatchCueByCategory(0, s1->unk0B6, (f32 *)&sp20.v, D_mission_overlay_801098B0, 1, 12.5f, s1->blasterDamageMultiplier);
    *arg2 = sp20.v;
}

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0B81D0", fake_func_800B89F4);

const u32 D_mission_overlay_800A5C18[] = { 0, 0x27BDFFC8 };
