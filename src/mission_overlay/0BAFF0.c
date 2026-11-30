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
#include "main/5D220.h"
#include "main/6C310.h"
#include "mission_overlay/0B4EC0.h"
#include "mission_overlay/0BF800.h"

static inline f32 fabsfAsm(f32 x) { f32 r; __asm__ volatile("abs.s %0,%1" : "=f"(r) : "f"(x)); return r; }


typedef struct {
    s32 player;             /* 0x00 */
    f32 one;                /* 0x04 */
    struct meshdef0 *slot[4]; /* 0x08 */
    struct meshdef0 *mat[4]; /* 0x18 */
    u16 unk28[2];           /* 0x28 */
    Mat4x3 m[2];            /* 0x2C */
    Vec3f v[2];             /* 0x8C */
    f32 aimYaw[2];          /* 0xA4 */
    f32 yaw[2];             /* 0xAC */
    f32 aimPitch[2];        /* 0xB4 */
    f32 pitch[2];           /* 0xBC */
} FalconState;

typedef struct {
    Mat4x3 m;
} FalconMat;

typedef struct {
    Vec3f v;
} FalconVec;

u8 *lookupHmtMaterialByName(void *, char *, s32 *);
void clearVec4QuadStruct(Mat4x3);
void mat3x4Multiply(Mat4x3, Mat4x3, Mat4x3);
void bindFalconSubmodelMaterials(struct inner_player_struct *, FalconState *);

extern s32 D_main_bss_80130B58;

void playerFalconInit(FalconState *state, s32 player, s32 flags) {
    struct inner_player_struct *p = &gPlayers[player].inner;
    f32 hp;

    p->unk180.flags = flags;
    state->player = player;
    p->unk0B4 = 5;
    initPlayerCraftMovementMode(p);
    hp = 400.0f;
    if (D_main_bss_80130B58 & 0x40) {
        hp = 40.0f;
    }
    p->currentHealth = hp;
    p->maxHealth = hp;
    p->unk0CC[7] = 3.0f;
    p->unk0CC[8] = 3.0f;
    state->one = 1.0f;
    p->unk0CC[9] = 0.0625f;
    p->unk0CC[10] = 0.03125f;
    p->unk0CC[11] = 1.3f;
    p->unk0CC[12] = 2.0f;
    p->unk0CC[14] = 15.0f;
    p->unk0CC[15] = 10.0f;
    *(u32 *)&p->unk0CC[28] = 0;
    *(u32 *)&p->unk0CC[32] = 0;
    p->unk0CC[17] = -30.0f;
    p->unk0CC[18] = -45.0f;
    p->unk0CC[19] = 40.0f;
    p->unk0CC[21] = 60.0f;
    p->unk0CC[22] = 180.0f;
    p->unk0CC[25] = 0.75f;
    p->unk0CC[26] = 2.0f;
    p->unk0CC[29] = 10.0f;
    p->unk0CC[30] = 60.0f;
    p->unk0CC[31] = 10.0f;
    /* needed to match: the store order sets each constant's live length, which decides the float registers
       and which four (1.0, 20, 5, 0.5) lose theirs and get reloaded into $f8 next to their stores */
    p->unk0CC[27] = 20.0f;
    p->unk0CC[34] = 40.0f;
    *(u32 *)&p->unk0CC[20] = 0;
    p->unk0CC[23] = 0.1f;
    p->unk0CC[24] = 0.1f;
    *(u32 *)&p->unk0CC[3] = 0;
    *(u32 *)&p->unk0CC[4] = 0;
    *(u32 *)&p->unk0CC[5] = 0;
    p->blaster_to_fire = 0;
    p->unk0CC[33] = 5.0f;
    *(u32 *)&p->unk160[0] = 0;
    p->unk160[1] = 0.1f;
    *(u32 *)&p->unk170[0] = 0;
    p->unk170[1] = 0.1f;
    p->unk160[2] = 0.5f;
    D_mission_overlay_8010BEA8[state->player][countTrailingZeros16(D_mission_overlay_8010BE18[state->player].asStruct.thrust)] = 0;
    bindFalconSubmodelMaterials(p, state);
}

extern struct {
    u8 pad[0x2A0];
} D_main_bss_8013800C[];
void updatePlayerCraftPhysics(struct inner_player_struct *, f32);
void computeBootConfigScaledVec4(s32, f32, f32, void *, f32, f32);

void computeFalconFlightTransform(FalconState *, f32);

void computeFalconFlightTransform(FalconState *state, f32 dt) {
    struct inner_player_struct *p;
    f32 speed;
    f32 tmp;
    f32 k;
    f32 thr;

    p = &gPlayers[state->player].inner;
    if (gPlayers[p->unk0B8].inner.unk180.flags & 1) {
        speed = p->unk0CC[8];
        k = 0.65625f;
        if ((D_main_bss_80130B88[state->player].button & D_mission_overlay_8010BE18[state->player].asStruct.brakes1) && !(D_main_bss_80130B88[state->player].button & D_mission_overlay_8010BE18[state->player].asStruct.thrust)) {
            k = 0.0f;
            speed -= 0.09375f;
        }
        tmp = state->one * 2.25f;
        if (speed < tmp) {
            speed = tmp;
        }
        speed = speed + D_mission_overlay_8010BEA8[state->player][countTrailingZeros16(D_mission_overlay_8010BE18[state->player].asStruct.thrust)] * 0.1875f;
        thr = D_mission_overlay_8010BEA8[state->player][countTrailingZeros16(D_mission_overlay_8010BE18[state->player].asStruct.thrust)];
        if (k < thr) {
            k = thr;
        }
        if (D_main_bss_80130B88[state->player].button & D_mission_overlay_8010BE18[state->player].asStruct.thrust) {
            if (getCraftAnimationSlotFlag(0) == 0) {
                setCraftAnimationSlotParams(0, 1, 0.0f);
            }
        } else if (getCraftAnimationSlotFlag(0) == 1) {
            if (getCraftAnimationSlotValue(0) == 0.0f) {
                setCraftAnimationSlotParams(0, 1, 0.5f);
            }
        }
        if (!(D_main_bss_80130B88[state->player].button & D_mission_overlay_8010BE18[state->player].asStruct.brakes1) && !(D_main_bss_80130B88[state->player].button & D_mission_overlay_8010BE18[state->player].asStruct.thrust) && p->unk0CC[7] < 3.0f) {
            tmp = state->one * 3.0f;
            speed += 0.09375f;
            if (tmp < speed) {
                speed = tmp;
            }
        }
        /* needed to match: both temporaries are set more than once, so sched1 keeps the loads in source
           order (one, then 5.625), and the product shares the constant's register */
        thr = state->one;
        tmp = 5.625f;
        tmp *= thr;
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
        state->one = 1.0f;
    }
    updatePlayerCraftPhysics(p, dt);
    k = 0.65625f;
    computeBootConfigScaledVec4(state->player, k, k, &D_main_bss_8013800C[state->player], (p->unk0CC[7] - state->one * 2.25f) / (state->one * 3.375f) + 1.0f, dt);
}

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0BAFF0", D_mission_overlay_800A5E00);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0BAFF0", D_mission_overlay_800A5E04);

extern s32 D_mission_overlay_80109998[];
extern f32 D_mission_overlay_801099A0[3];


void triggerFalconEngineEffect(s32 *arg0, s32 arg1) {
    u8 pos[0x30];
    u8 dir[0x30];
    s32 *table = D_mission_overlay_80109998; /* separate local: sets the address load order */
    s32 *name = table + (u8)arg1;
    struct inner_player_struct *p = &gPlayers[*arg0].inner;
    s32 clip;

    lookupHmtTextureByName((s32)p->object, *name, 0, pos, dir, 0);
    dispatchCueByCategory(0, p->unk0B6, (f32 *)pos, D_mission_overlay_801099A0, 1, 12.5f, p->blasterDamageMultiplier);
    lookupHmtTextureByName((s32)p->object, *name, 1, pos, dir, 1);
    dispatchCueByCategory(0, p->unk0B6, (f32 *)pos, D_mission_overlay_801099A0, 1, 12.5f, p->blasterDamageMultiplier);
    play3DSoundEvent(0, (struct Unk3DVecCopy *)pos, (struct Unk3DVecCopy *)&p->unk028, 20.0f, 0.2f, 0, 0x2F, 0x6E, 0x3C);
    clip = 0x28C;
    if (gGameSettings.currentLevel != 0xF) {
        clip = 0x133;
    }
    playSpeechClipOncePerLevel(clip, 9);
}


static inline void foldMaterialChain(struct inner_player_struct *p, struct meshdef0 *mat, f32 (*m)[3]) {
    struct meshdef0 *end = (struct meshdef0 *)((u8 *)p->object + 0xC);
    struct meshdef0 *n = mat;
    FalconMat tmp;

    clearVec4QuadStruct(m);
    for (n = n->inner.unknown_meshdef0_pointer0; n != NULL && n != end; n = n->inner.unknown_meshdef0_pointer0) {
        tmp = *(FalconMat *)m;
        mat3x4Multiply(n->inner.mtx, tmp.m, m);
    }
}

void bindFalconSubmodelMaterials(struct inner_player_struct *p, FalconState *s) {
    f32 zero;

    s->mat[0] = (struct meshdef0 *)lookupHmtMaterialByName(p->object, "top_trns", (s32 *)&s->slot[0]);
    s->mat[1] = (struct meshdef0 *)lookupHmtMaterialByName(p->object, "rohr_t_1", (s32 *)&s->slot[1]);
    s->mat[2] = (struct meshdef0 *)lookupHmtMaterialByName(p->object, "top_tr_2", (s32 *)&s->slot[2]);
    s->mat[3] = (struct meshdef0 *)lookupHmtMaterialByName(p->object, "rohr_t_2", (s32 *)&s->slot[3]);

    foldMaterialChain(p, s->mat[0], s->m[0]);
    foldMaterialChain(p, s->mat[2], s->m[1]);

    if (s->slot[0]->flags & 1) {
        *(FalconVec *)s->v[0] = *(FalconVec *)s->slot[0]->somevector0;
    } else {
        zero = 0.0f;
        s->v[0][2] = zero;
        s->v[0][1] = zero;
        s->v[0][0] = zero;
    }
    if (s->slot[2]->flags & 1) {
        *(FalconVec *)s->v[1] = *(FalconVec *)s->slot[2]->somevector0;
    } else {
        zero = 0.0f;
        s->v[1][2] = zero;
        s->v[1][1] = zero;
        s->v[1][0] = zero;
    }
    zero = 0.0f;
    s->unk28[1] = 0xFFFF;
    s->unk28[0] = 0xFFFF;
    s->yaw[1] = zero;
    s->yaw[0] = zero;
    s->aimYaw[1] = zero;
    s->aimYaw[0] = zero;
    s->pitch[1] = zero;
    s->pitch[0] = zero;
    s->aimPitch[1] = zero;
    s->aimPitch[0] = zero;
}

u16 acquireLockOnTarget(void *, f32 *, u16, f32, f32, f32, u8);
void mat3x3InverseInto(Mat4x3, Mat4x3);
void transformVec3ByMat34(Mat4x3, Vec3f, Vec3f);
f32 normalize_vector(Vec3f);
f32 constMinusSinfApprox(f32);
void addVec3At0x24(Mat4x3, f32, f32, f32);
void applyScaleToMat3x4(Mat4x3, f32, f32, f32);
void composeRotationMatrixSlot0(Mat4x3, f32);
void composeRotationMatrixSlot1(Mat4x3, f32);
void composeQuatToMat3x4(Mat4x3, Vec4f);

/* inlined copy of integrateFalconFlightPhysics (defined at the end of the file) */
static inline f32 stepFalconAngle(f32 arg0, f32 arg1, f32 arg2) {
    f32 d = arg1 - arg0;

    if (fabsfAsm(d) > 0.35f) {
        if (arg0 < arg1) {
            if (d > 180.0f) {
                arg0 += arg2 * -70.0f;
            } else {
                arg0 += arg2 * 70.0f;
            }
        } else {
            if (arg0 - arg1 > 180.0f) {
                arg0 += arg2 * 70.0f;
            } else {
                arg0 += arg2 * -70.0f;
            }
        }
    } else {
        /* the else block sits between the arms and the wrap, so the last arm ends in a jump and jump2
           cross-jumps the +70 and -70 arms in pairs, as in the target */
        arg0 = arg1;
        goto end;
    }
    if (arg0 < 0.0f) {
        arg0 += 360.0f;
    } else if (360.0f < arg0) {
        arg0 -= 360.0f;
    }
end:
    return arg0;
}

static inline void buildFalconSubmodelMatrix(struct meshdef0 *mat, struct meshdef0 *node, f32 angle, s32 axis) {
    f32 (*mtx)[3] = mat->inner.mtx;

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
    if (axis) {
        composeRotationMatrixSlot1(mtx, angle);
    } else {
        composeRotationMatrixSlot0(mtx, angle);
    }
    if ((node->flags & 9) == 9) {
        addVec3At0x24(mtx, node->somevector2[0] + node->somevector0[0], node->somevector2[1] + node->somevector0[1], node->somevector2[2] + node->somevector0[2]);
    } else if ((node->flags & 9) == 8) {
        addVec3At0x24(mtx, node->somevector2[0], node->somevector2[1], node->somevector2[2]);
    } else if (node->flags & 1) {
        addVec3At0x24(mtx, node->somevector0[0], node->somevector0[1], node->somevector0[2]);
    }
}

void playerFalconMainUpdate(struct inner_player_struct *, FalconState *, f32);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0BAFF0", playerFalconMainUpdate);

#if 0
// NON_MATCHING: score 14 - arms now cross-jump as in the target; left: the pitch step ends bc1tl+fallthrough where the target has bc1tl; j end+4; swc1 (the yaw step matches). The else-after-wrap layout gets that end but not the arms; two permuter runs tried
void playerFalconMainUpdate(struct inner_player_struct *p, FalconState *s, f32 dt) {
    f32 target[3];
    f32 local[3];
    f32 d[3];
    Mat4x3 m;
    Mat4x3 inv;
    u32 i;
    u16 t;
    f32 y;
    f32 len;

    for (i = 0; i < 2; i++) {
        t = acquireLockOnTarget(&p->posX, target, s->unk28[i], 18.0f, 0.89f, 12.5f, i + 1);
        if (t != 0xFFFF) {
            s->unk28[i] = t;
            mat3x4Multiply((f32 (*)[3])((u8 *)p->object + 0x28), s->m[i], m);
            mat3x3InverseInto(inv, m);
            transformVec3ByMat34(inv, target, local);
            d[0] = local[0] - s->v[i][0];
            d[1] = local[1] - s->v[i][1];
            d[2] = local[2] - s->v[i][2];
            normalize_vector(d);
            y = d[1];
            d[1] = 0.0f;
            len = normalize_vector(d);
            s->aimYaw[i] = constMinusSinfApprox(d[2]) * 57.29577637f;
            if (d[0] < 0.0f) {
                s->aimYaw[i] = 360.0f - s->aimYaw[i];
            }
            if ((y < 0.0f && i == 0) || (0.0f < y && i == 1)) {
                s->aimPitch[i] = constMinusSinfApprox(len) * 57.29577637f;
            } else {
                s->aimPitch[i] = 0.0f;
            }
        } else {
            s->aimYaw[i] = 0.0f;
            s->aimPitch[i] = 0.0f;
        }
        s->yaw[i] = stepFalconAngle(s->yaw[i], s->aimYaw[i], dt);
        s->pitch[i] = stepFalconAngle(s->pitch[i], s->aimPitch[i], dt);
    }
    buildFalconSubmodelMatrix(s->mat[0], s->slot[0], s->yaw[0], 1);
    buildFalconSubmodelMatrix(s->mat[1], s->slot[1], s->pitch[0], 0);
    buildFalconSubmodelMatrix(s->mat[2], s->slot[2], s->yaw[1], 1);
    buildFalconSubmodelMatrix(s->mat[3], s->slot[3], -s->pitch[1], 0);
}
#endif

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
        if (tickHudInstanceTargetingAndSpawns(0, dt, &p->posX, (void *)p->object, (D_main_bss_80130B88[*arg0].button & 0xFF) & (u8)D_mission_overlay_8010BE18[*arg0].asStruct.fire_secondary, out, p->unk0B6)) {
            dispatchHudInstanceWeaponEffect(0, p->unk0B6, &p->posX, (s32)p->object, p->unk178, p->blaster_to_fire, out[0]);
        }
        if (D_main_bss_80130B88[*arg0].button & D_mission_overlay_8010BE18[*arg0].asStruct.fire_mode) {
            p->blaster_to_fire = 0;
            p->fire_mode = (p->fire_mode + 1) & 3;
        }
    }
    playerFalconMainUpdate(p, (FalconState *)arg0, dt);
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
void playerFalconInit(FalconState *, s32, s32);
void tryPlaySpatialSoundWithGates(struct inner_player_struct *, void *);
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
        playerFalconInit((FalconState *)state, (s32)*spawnArgs, hasSlot);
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
        playerFalconInit((FalconState *)state, p->unk0B8, 0x40);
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
        computeFalconFlightTransform((FalconState *)state, *(f32 *)arg2);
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

f32 integrateFalconFlightPhysics(f32 arg0, f32 arg1, f32 arg2) {
    f32 d = arg1 - arg0;

    if (fabsfAsm(d) > 0.35f) {
        arg0 += arg2 * (arg0 < arg1 ? (d > 180.0f ? -70.0f : 70.0f) : (arg0 - arg1 > 180.0f ? 70.0f : -70.0f));
        if (arg0 < 0.0f) {
            arg0 += 360.0f;
        } else if (360.0f < arg0) {
            arg0 -= 360.0f;
        }
    } else {
        arg0 = arg1;
    }
    return arg0;
}

// Garbage words in the rodata alignment padding after the last literal of this file.
const u32 rodata_pad_0BAFF0[2] = {
    0x03A0F021,
    0x24040014,
};
