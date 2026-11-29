#include "common.h"

#include "PR/ultratypes.h"
#include "PR/os.h"

#include "controller_settings.h"
#include "game_settings.h"
#include "player.h"
#include "main/02420.h"
#include "main/1D000.h"
#include "main/192E0.h"
#include "main/5D220.h"
#include "main/84830.h"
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
#include "mission_overlay/0AA780.h"
#include "mission_overlay/0BF800.h"
#include "main/6C310.h"

extern s32 D_main_bss_80130B58;
u8 *lookupHmtMaterialByName(void *, u8 *, s32 *);
u32 D_mission_overlay_8010BC80[4];
f32 D_mission_overlay_8010BC90[4];

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0B4EC0", D_mission_overlay_800A5820);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0B4EC0", D_mission_overlay_800A5828);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0B4EC0", D_mission_overlay_800A5830);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0B4EC0", D_mission_overlay_800A5838);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0B4EC0", D_mission_overlay_800A5840);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0B4EC0", D_mission_overlay_800A5848);

// Per-craft state of the X-wing player NPC (self->unk04).
typedef struct {
    s32 idx;
    f32 f4;
    s32 w8;
    u8 *wingA;
    u8 *wingB;
    f32 f14;
    u8 b18;
    u8 b19;
    u16 h1A;
    u8 b1C[0x10];
} XwState;

void playerXwingInit(XwState *e, s32 slot, s32 flags) {
    struct inner_player_struct *p;
    f32 health;

    p = &gPlayers[slot].inner;
    p->unk180.flags = flags;
    e->idx = slot;
    p->unk0B4 = 0;
    initPlayerCraftMovementMode(p);
    health = 150.0f;
    if (D_main_bss_80130B58 & 0x40) {
        health = 40.0f;
    }
    p->currentHealth = health;
    p->maxHealth = health;
    p->unk0CC[0x1C] = 0.0f;
    p->unk0CC[0x20] = 0.0f;
    p->unk0CC[0x14] = 0.0f;
    p->unk0CC[3] = 0.0f;
    p->unk0CC[4] = 0.0f;
    p->unk0CC[5] = 0.0f;
    p->blaster_to_fire = 0;
    p->unk160[0] = 0.0f;
    p->unk0CC[7] = 2.625f;
    p->unk0CC[8] = 2.625f;
    p->unk0CC[9] = 0.0625f;
    p->unk0CC[0xA] = 0.0625f;
    p->unk0CC[0xB] = 1.6f;
    p->unk0CC[0xC] = 1.75f;
    p->unk0CC[0xE] = 15.0f;
    p->unk0CC[0xF] = 10.0f;
    p->unk0CC[0x11] = -30.0f;
    p->unk0CC[0x12] = -30.0f;
    p->unk0CC[0x13] = 40.0f;
    p->unk0CC[0x15] = 60.0f;
    p->unk0CC[0x16] = 180.0f;
    p->unk0CC[0x19] = 0.75f;
    p->unk0CC[0x1A] = 2.0f;
    p->unk0CC[0x1B] = 20.0f;
    p->unk0CC[0x1D] = 10.0f;
    p->unk0CC[0x1E] = 60.0f;
    p->unk0CC[0x1F] = 10.0f;
    p->unk0CC[0x21] = 5.0f;
    p->unk0CC[0x22] = 40.0f;
    p->unk0CC[0x17] = 0.1f;
    p->unk160[2] = 0.5f;
    p->unk0CC[0x18] = 0.1f;
    p->unk160[1] = 0.1f;
    p->unk170[0] = 0.0f;
    p->unk170[1] = 0.1f;
    D_mission_overlay_8010BEA8[e->idx][countTrailingZeros16(D_mission_overlay_8010BE18[e->idx].asStruct.thrust)] = 0;
    e->f4 = 0.0f;
    e->w8 = 0;
    D_mission_overlay_8010BC80[e->idx] = 0;
    D_mission_overlay_8010BC90[e->idx] = e->f4;
    e->f14 = 1.0f;
    e->wingA = lookupHmtMaterialByName((void *)p->object, (u8 *)"wngrot_a", 0);
    e->wingB = lookupHmtMaterialByName((void *)p->object, (u8 *)"wngrot_b", 0);
    buildRotationMatrixFromEulerAngles((void *)(e->wingA + 0x1C), 0.0f, 0.0f, -10.0f);
    buildRotationMatrixFromEulerAngles((void *)(e->wingB + 0x1C), 0.0f, 0.0f, 10.0f);
    e->b19 = 0;
    e->h1A = 0xFFFF;
    e->b18 = 0;
}

typedef struct {
    u8 pad0[4];
    u8 *u4;
    u8 pad8[0x144 - 8];
} XwCell;

extern XwCell D_main_bss_80138D18[];

extern struct {
    u8 pad[0x2A0];
} D_main_bss_8013800C[];
void scheduleSceneFormatMessageTimed(struct inner_player_struct *, s32);
void updatePlayerCraftPhysics(struct inner_player_struct *, f32);
void computeBootConfigScaledVec4(s32, f32, f32, void *, f32, f32);


INCLUDE_ASM("asm/nonmatchings/mission_overlay/0B4EC0", playWeaponFireSound);

#if 0
// NON_MATCHING: score 52 - same control flow; the dead-fs1 and early-BEA8-base tricks fix the frame (88 bytes). Still differs: saved-register numbering (target e=s2 p=s1 BE18=s3 BEA8=s0, draft BEA8 base in s3), dt moved to $f24 later with idx in a2, the ready flag is tested without the target extra move v0,a1, one zero constant register ($f4 vs $f6) and the tail fs1 computation order
void playWeaponFireSound(XwState *e, f32 dt) {
    struct inner_player_struct *p;
    f32 speed;
    f32 fs1;
    f32 tmp;
    f32 *cur;
    s32 ready;
    u16 btn;
    f32 (*bea)[0x10];

    p = &gPlayers[e->idx].inner;
    if (gPlayers[p->unk0B8].inner.unk180.flags & 1) {
        speed = p->unk0CC[8];
        bea = D_mission_overlay_8010BEA8; /* matching trick: takes the BEA8 base early so it lands in a saved register */
        fs1 = 0.28125f; /* matching trick: dead initial value, the target keeps these loads */
        if ((D_main_bss_80130B88[e->idx].button & D_mission_overlay_8010BE18[e->idx].asStruct.brakes1) && !(D_main_bss_80130B88[e->idx].button & D_mission_overlay_8010BE18[e->idx].asStruct.thrust)) {
            speed -= 0.1875f;
            fs1 = -0.09375f;
        }
        p->unk0CC[0x15] = 60.0f;
        tmp = e->f14 * 2.25f;
        if (speed < tmp) {
            speed = tmp;
        }
        speed = speed + bea[e->idx][countTrailingZeros16(D_mission_overlay_8010BE18[e->idx].asStruct.thrust)] * 0.1875f;
        countTrailingZeros16(D_mission_overlay_8010BE18[e->idx].asStruct.thrust);
        if (D_main_bss_80130B88[e->idx].button & D_mission_overlay_8010BE18[e->idx].asStruct.thrust) {
            u8 i = ((u8 *)&e->idx)[3];
            ready = !(D_mission_overlay_8010BC80[i] == 1 && D_mission_overlay_8010BC90[i] > 0.95f);
            if (ready) {
                if (getCraftAnimationSlotFlag(0) == 0) {
                    setCraftAnimationSlotParams(0, 1, 0.0f);
                }
            } else if (getCraftAnimationSlotFlag(0) == 1) {
                if (getCraftAnimationSlotValue(0) == 0.0f) {
                    setCraftAnimationSlotParams(0, 1, 0.5f);
                }
            }
        } else if (getCraftAnimationSlotFlag(0) == 1) {
            if (getCraftAnimationSlotValue(0) == 0.0f) {
                setCraftAnimationSlotParams(0, 1, 0.5f);
            }
        }
        if (!(D_main_bss_80130B88[e->idx].button & D_mission_overlay_8010BE18[e->idx].asStruct.brakes1) && !(D_main_bss_80130B88[e->idx].button & D_mission_overlay_8010BE18[e->idx].asStruct.thrust) && p->unk0CC[7] < 2.625f) {
            tmp = e->f14 * 2.625f;
            speed += 0.1875f;
            if (tmp < speed) {
                speed = tmp;
            }
        }
        if (e->f4 != 0.0f) {
            speed = e->f14 * 3.75f;
        }
        tmp = e->f14 * 3.75f;
        if (tmp < speed) {
            speed = tmp;
        }
        p->unk0CC[8] = speed;
        if (p->unk0CC[9] < speed - p->unk0CC[7]) {
            p->unk0CC[7] = p->unk0CC[7] + p->unk0CC[9];
        } else {
            /* matching trick: the never-false test keeps fs1 live so gcc does not delete the dead initial loads */
            if (p->unk0CC || fs1) {
                p->unk0CC[7] = speed;
            } else {
                p->unk0CC[7] = speed;
            }
        }
        if ((speed - p->unk0CC[7]) < -p->unk0CC[0xA]) {
            p->unk0CC[7] = p->unk0CC[7] - p->unk0CC[0xA];
        } else {
            p->unk0CC[7] = speed;
        }
        if (e->w8 == 0) {
            if (e->f4 == 0.0f) {
                if (D_main_bss_80130B88[e->idx].button & D_mission_overlay_8010BE18[e->idx].asStruct.special) {
                    if (*(u16 *)(D_main_bss_80138D18[e->idx].u4 + 4) == 3) {
                        bsearchFactor5TableByU16Key(0x4D, 0x78, 0x40);
                    } else {
                        play3DSoundEvent(NULL, (struct Unk3DVecCopy *)&p->posX, (struct Unk3DVecCopy *)&p->unk028, 20.0f, 0.0f, 0, 0x20, 0x5A, 0);
                    }
                    e->f4 = e->f4 + dt;
                    play3DSoundEvent(NULL, (struct Unk3DVecCopy *)&p->posX, (struct Unk3DVecCopy *)&p->unk028, 20.0f, 0.4f, 0, 0x25, 0x7A, 0);
                    scheduleSceneFormatMessageTimed(p, 8);
                    setCraftAnimationSlotParams(0, 2, 1.5f);
                }
            } else {
                e->f4 = e->f4 + dt;
                if (e->f4 > 1.0f) {
                    e->f4 = 1.0f;
                    e->w8 = 1;
                    p->unk0CC[0xB] = 1.2800001f;
                }
            }
        } else {
            if (e->f4 == 1.0f) {
                if ((D_main_bss_80130B88[e->idx].button & D_mission_overlay_8010BE18[e->idx].asStruct.special) || (D_main_bss_80130B88[e->idx].button & D_mission_overlay_8010BE18[e->idx].asStruct.brakes1)) {
                    if (*(u16 *)(D_main_bss_80138D18[e->idx].u4 + 4) == 3) {
                        bsearchFactor5TableByU16Key(0x37, 0x78, 0x40);
                    } else {
                        play3DSoundEvent(NULL, (struct Unk3DVecCopy *)&p->posX, (struct Unk3DVecCopy *)&p->unk028, 20.0f, 0.0f, 0, 0x1F, 0x5A, 0);
                    }
                    e->f4 = e->f4 - dt;
                }
            } else {
                e->f4 = e->f4 - dt;
                if (e->f4 < 0.0f) {
                    e->f4 = 0.0f;
                    e->w8 = 0;
                    p->unk0CC[0xB] = 1.6f;
                }
            }
        }
        fs1 = (1.0f - e->f4) * 10.0f;
        e->f14 = e->f4 * 0.5f + 1.0f;
        buildRotationMatrixFromEulerAngles((void *)(e->wingA + 0x1C), 0.0f, 0.0f, -fs1);
        buildRotationMatrixFromEulerAngles((void *)(e->wingB + 0x1C), 0.0f, 0.0f, fs1);
    }
    fs1 = 0.28125f;
    updatePlayerCraftPhysics(p, dt);
    computeBootConfigScaledVec4(e->idx, fs1, fs1, &D_main_bss_8013800C[e->idx], e->f14, dt);
}
#endif

extern f32 D_mission_overlay_801097C4[];
extern f32 D_mission_overlay_80109730[];

typedef struct {
    s32 idx;
    u8 pad4[0x16];
    u16 h1A;
    f32 target[3];
} XwFire;

void accumulateVectorInObjectFrame(void *, void *, void *);

typedef struct {
    f32 x, y, z;
} XwVec3;


INCLUDE_ASM("asm/nonmatchings/mission_overlay/0B4EC0", playerXwingFireBlaster);

#if 0
// NON_MATCHING: score 36 - same instructions but e/side/vector-pointer registers are rotated (target keeps e in s3, side in s0, does not carry the &dir/&fwd address across the k branch)
void playerXwingFireBlaster(void *ep, u32 side, f32 *out) {
    XwFire *e = ep;
    struct inner_player_struct *p;
    Mat4x3 m; /* position, forward, up, filled by lookupHmtTextureByName */
    f32 dir[3];
    f32 axis[3];
    f32 quat[4];
    f32 angle;
    f32 k;

    p = &gPlayers[e->idx].inner;
    lookupHmtTextureByName((void *)p->object, (side & 2) ? (u8 *)"b" : (u8 *)"a", side & 1, m[0], NULL, 0);
    if (*(u16 *)(D_main_bss_80138D18[e->idx].u4 + 4) == 3) {
        accumulateVectorInObjectFrame(m[0], &D_mission_overlay_801097C4[side * 3], p);
    }
    if (e->h1A != 0xFFFF) {
        dir[0] = e->target[0] - m[0][0];
        dir[1] = e->target[1] - m[0][1];
        dir[2] = e->target[2] - m[0][2];
        normalize_vector(dir);
        angle = constMinusSinfApprox(vec3Dot(m[1], dir)) * 57.295776f;
        vec3Cross(axis, m[1], dir);
        k = 0.8f;
        if (*(u16 *)(D_main_bss_80138D18[e->idx].u4 + 4) != 3) {
            k = 0.4f;
        }
        quatFromAxisAngleSafe(quat, axis, angle * k);
        *(XwVec3 *)dir = *(XwVec3 *)m[1];
        rotateVec3ByQuat(quat, dir, m[1]);
        *(XwVec3 *)dir = *(XwVec3 *)m[2];
        rotateVec3ByQuat(quat, dir, m[2]);
    }
    dispatchCueByCategory(0, p->unk0B6, m[0], D_mission_overlay_80109730, 1, 12.5f, p->blasterDamageMultiplier);
    if (out != NULL) {
        *(XwVec3 *)out = *(XwVec3 *)m[0];
    }
}
#endif

extern union ControllerSettings D_mission_overlay_8010BE18[4];

void dispatchHudInstanceWeaponEffect(s32, s32, void *, void *, s32, s32, s32);

void playerXwingFireBlaster(void *, u32, void *);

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
        void *m = &p->posX;
        f32 range = 9.0f;
        u8 *lockState = e->b1C;
        s32 prevTarget = e->h1A;
        u16 found;
        s32 target;
        if (*(u16 *)(D_main_bss_80138D18[e->idx].u4 + 4) == 3) {
            range = 16.0f;
        }
        found = findLockOnTarget(m, lockState, prevTarget, range, 0.992f, 12.5f);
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
void playWeaponFireSound(void *, s32);
void tryPlaySpatialSoundWithGates(struct inner_player_struct *, void *);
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
