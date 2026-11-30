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
    p->unk0CC[25] = 0.75f;
    p->unk0CC[26] = 1.75f;
    // matching trick: the two 0.2f stores are placed apart (here and after unk170[0]) so the constant's live
    // range gives it $f10 and the last store is not hoisted
    p->unk160[1] = 0.2f;
    p->unk0CC[30] = 60.0f;
    p->unk0CC[33] = 5.0f;
    p->unk160[2] = 0.05f;
    arg0[6] = 0;
    ((u8 *)arg0)[0x1C] = 0;
    ((u8 *)arg0)[0x1D] = 0;
    p->unk170[0] = 0.0f;
    p->unk170[1] = 0.2f;
    p->unk190 = 0;
    arg0[3] = (s32)lookupHmtMaterialByName(p->object, "f_trns_l", arg0 + 1);
    arg0[4] = (s32)lookupHmtMaterialByName(p->object, "f_trns_r", arg0 + 2);
    *(u16 *)(arg0 + 8) = 0xFFFF;
}

typedef struct {
    f32 x, y, z;
} VwingVec;

struct VwingState {
    s32 slot;
    struct meshdef0 *node[2]; /* 0x04 */
    u8 *obj[2];               /* 0x0C */
    f32 angle; /* 0x14 */
    f32 heat;  /* 0x18 */
    u8 unk1C;
    u8 unk1D;
    u8 counter; /* 0x1E */
    u8 pad1F;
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

extern struct {
    f32 v[0x2A0 / 4];
} D_main_bss_8013800C[];
extern f32 D_mission_overlay_8010BDD8[4][2];
extern union ControllerSettings D_mission_overlay_8010BE18[4];
void clearVec4QuadStruct(void *);
void addVec3At0x24(void *, f32, f32, f32);
void applyScaleToMat3x4(void *, f32, f32, f32);
void composeQuatToMat3x4(void *, void *);
void composeRotationMatrixSlot0(void *, f32);
void transformVec3ByMat34(void *, void *, void *);
void scheduleSceneFormatMessageTimed(struct inner_player_struct *, s32);
void updatePlayerCraftPhysics(struct inner_player_struct *, f32);
void computeBootConfigScaledVec4(s32, f32, f32, void *, f32, f32);

static inline void poseVwingNode(u8 *obj, struct meshdef0 *node, f32 angle) {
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
    composeRotationMatrixSlot0(mtx, angle);
    if ((node->flags & 9) == 9) {
        addVec3At0x24(mtx, node->somevector2[0] + node->somevector0[0], node->somevector2[1] + node->somevector0[1],
                      node->somevector2[2] + node->somevector0[2]);
    } else if ((node->flags & 9) == 8) {
        addVec3At0x24(mtx, node->somevector2[0], node->somevector2[1], node->somevector2[2]);
    } else if (node->flags & 1) {
        addVec3At0x24(mtx, node->somevector0[0], node->somevector0[1], node->somevector0[2]);
    }
}

#define VW_BUTTON(st) (D_main_bss_80130B88[(st)->slot].button)
#define VW_CTRL(st) (D_mission_overlay_8010BE18[(st)->slot].asStruct)
#define VW_BOOST(p) (*(f32 *)&(p)->unk190)

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0B9600", updateVwingEngineEffect);

#if 0
// NON_MATCHING: score 5 - only the 3 unk250 reads differ; MATCHES once player.h has unk250 as struct PlayerMtx {f32 m[4][3];} (+ f32 unk280[3]) and they read (&gPlayers[p->unk0B8].inner.unk250)->m[k][0], with the flags test as gPlayers[p->unk0B8].inner.unk180.flags (no q) - see report
void updateVwingEngineEffect(struct VwingState *st, f32 dt) {
    VwingVec sp28;
    VwingVec sp38;
    VwingVec sp48;
    VwingVec sp58;
    struct inner_player_struct *p;
    f32 v;
    f32 *m;
    struct inner_player_struct *q;
    f32 one;

    p = &gPlayers[st->slot].inner;
    q = &gPlayers[p->unk0B8].inner;
    if (q->unk180.flags & 1) {
        v = p->unk0CC[8]; // before the reads: the target loads it between the first read and its store
        sp48.x = gPlayers[p->unk0B8].inner.unk250[0];
        sp48.y = gPlayers[p->unk0B8].inner.unk250[3];
        sp48.z = gPlayers[p->unk0B8].inner.unk250[6];
        sp58.x = 0.0f;
        sp58.y = -1.0f;
        sp58.z = 0.0f;
        vec3Dot(&sp48, &sp58);
        if ((VW_BUTTON(st) & VW_CTRL(st).brakes1) && !(VW_BUTTON(st) & VW_CTRL(st).thrust) && VW_BOOST(p) == 0.0f) {
            v -= 1.0f;
            p->unk0CC[19] = 90.0f;
        } else {
            p->unk0CC[19] = 50.0f;
        }
        if (0.0f < VW_BOOST(p)) {
            p->unk0CC[19] = 30.0f;
        }
        if (v < 2.25f) {
            v = 2.25f;
        }
        if (VW_BUTTON(st) & VW_CTRL(st).thrust) {
            if (!(VW_BUTTON(st) & VW_CTRL(st).brakes1) && VW_BOOST(p) == 0.0f) {
                v += 0.45f;
            }
        }
        if ((VW_BUTTON(st) & VW_CTRL(st).thrust) && VW_BOOST(p) == 0.0f) {
            if (!getCraftAnimationSlotFlag(0)) {
                setCraftAnimationSlotParams(0, 1, 0.0f);
            }
        } else if (getCraftAnimationSlotFlag(0) == 1) {
            if (getCraftAnimationSlotValue(0) == 0.0f) {
                setCraftAnimationSlotParams(0, 1, 0.5f);
            }
        }
        if (!(VW_BUTTON(st) & VW_CTRL(st).brakes1) && !(VW_BUTTON(st) & VW_CTRL(st).thrust) && p->unk0CC[7] < 3.0f &&
            VW_BOOST(p) == 0.0f) {
            v += 1.0f;
            if (3.0f < v) {
                v = 3.0f;
            }
        }
        if (4.5f < v) {
            v = 4.5f;
        }
        if (0.0f < VW_BOOST(p)) {
            if (6.0f < VW_BOOST(p)) {
                v = 6.0f;
            } else if (3.0f < v) {
                v = 3.0f;
            }
            VW_BOOST(p) = VW_BOOST(p) - dt;
            if (VW_BOOST(p) < 0.0f) {
                VW_BOOST(p) = 0.0f;
            }
            if (VW_BUTTON(st) & VW_CTRL(st).special) {
                playSpeechClipOncePerLevel(gGameSettings.currentLevel != 0xF ? 0x130 : 0x214, 9);
            }
        } else if (VW_BUTTON(st) & VW_CTRL(st).special) {
            VW_BOOST(p) = 12.0f;
            m = D_main_bss_8013800C[st->slot].v; // loaded before the sp38 stores (load order)
            sp38.x = 0.0f;
            sp38.y = 0.0f;
            sp38.z = -1.0f;
            transformVec3ByMat34(m, &sp38, &sp28);
            sp38.x = m[2];
            sp38.y = m[5];
            sp38.z = m[8];
            play3DSoundEvent(0, (struct Unk3DVecCopy *)&sp28, (struct Unk3DVecCopy *)&sp38, 20.0f, 0.0f, 0, 0x25, 0x78, 0);
            m = D_main_bss_8013800C[st->slot].v;
            sp38.x = 0.0f;
            sp38.y = 0.0f;
            sp38.z = -1.0f;
            transformVec3ByMat34(m, &sp38, &sp28);
            sp38.x = m[2];
            sp38.y = m[5];
            sp38.z = m[8];
            play3DSoundEvent(0, (struct Unk3DVecCopy *)&sp28, (struct Unk3DVecCopy *)&sp38, 20.0f, 0.0f, 0, 0x25, 0x78, 0);
            playSpeechClipOncePerLevel(gGameSettings.currentLevel != 0xF ? 0x12B : 0x20F, 9);
            scheduleSceneFormatMessageTimed(p, 8);
            setCraftAnimationSlotParams(0, 2, 10.799999f);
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
    // set before the call: reload rematerialises the 1.0 after sched1, so it is loaded before st->slot as in the target
    one = 1.0f;
    updatePlayerCraftPhysics(p, dt);
    {
        union { f32 f; u32 i; } s; // matching trick: the union makes gcc build 0.375f with lui in a GPR, not a rodata load
        s.f = 0.375f;
        computeBootConfigScaledVec4(st->slot, s.f, s.f, &D_main_bss_8013800C[st->slot], one, dt);
    }
    poseVwingNode(st->obj[0], st->node[0], D_mission_overlay_8010BDD8[p->unk0B8][0] * 45.0f);
    poseVwingNode(st->obj[1], st->node[1], D_mission_overlay_8010BDD8[p->unk0B8][0] * -45.0f);
}
#endif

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
    char *name = "a_b"; // matching trick: the named temporary sets the string address load order

    s0 = arg1 & 1;
    sp90 = arg3;
    s4 = &gPlayers[arg0->slot].inner;
    lookupHmtTextureByName((struct D_main_bss_801394E8_type *)s4->object, (u8 *)name, s0, &sp20m.v[0].x, 0, 0);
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
        VwingVec *axis; // matching trick: keeps &sp80 in a saved register across the scale branches
        sp70.v.x = arg0->target.x - sp20m.v[0].x;
        sp70.v.y = arg0->target.y - sp20m.v[0].y;
        sp70.v.z = arg0->target.z - sp20m.v[0].z;
        normalize_vector(&sp70.v);
        ang = constMinusSinfApprox(vec3Dot(&sp20m.v[1], &sp70.v)) * 57.295776f;
        axis = &sp80.v;
        vec3Cross(axis, &sp20m.v[1], &sp70.v);
        if (D_main_bss_80138D18[arg0->slot].unk4->unk4 != 3) {
            ang *= 0.4f;
        } else {
            scale = 0.6f;
            if (gPlayers[arg0->slot].inner.fire_mode != 1) {
                scale = 0.8f;
            }
            ang *= scale;
        }
        // matching trick: duplicated branch code; the join label stops CSE from reusing &sp60 for the rotations below
        if (arg0) {
            quatFromAxisAngleSafe(sp60, axis, ang);
        } else {
            quatFromAxisAngleSafe(sp60, axis, ang);
        }
        sp70.v = sp20m.v[1];
        rotateVec3ByQuat(sp60, &sp70.v, &sp20m.v[1]);
        sp70.v = sp20m.v[2];
        rotateVec3ByQuat(sp60, &sp70.v, &sp20m.v[2]);
    }
done:
    dispatchCueByCategory(0, s4->unk0B6, &sp20m.v[0].x, D_mission_overlay_80109920, sp90, 12.5f, s4->blasterDamageMultiplier);
    *arg4 = sp20m.v[0];
}

extern union ControllerSettings D_mission_overlay_8010BE18[4];
void dispatchHudInstanceWeaponEffect(s32, s32, void *, void *, s32, s32, s32);
s32 playSpeechClipOncePerChange(u32, u16);
u8 tickHudInstanceTargetingAndSpawns(s32, f32, void *, void *, u8, void *, s32);
u16 findLockOnTarget(void *, void *, u16, f32, f32, f32);

void tickVwingEngineAudio(struct VwingState *st, f32 dt) {
    VwingVec pos;
    u16 out[2];
    struct inner_player_struct *p;
    s32 mode;
    u16 found;
    s32 target;

    p = &gPlayers[st->slot].inner;
    if (gPlayers[p->unk0B8].inner.unk180.flags & 1) {
        if (0.0f < p->unk160[0]) {
            p->unk160[0] = p->unk160[0] - dt;
            goto lock;
        }
        if (D_main_bss_80130B88[st->slot].button & D_mission_overlay_8010BE18[st->slot].asStruct.fire_blasters) {
            mode = gPlayers[st->slot].inner.fire_mode;
            if (mode == 1) {
                if (st->heat < 30.0f || st->unk1C == 0) {
                    st->unk1C = 0;
                    if (st->unk1D == 0) {
                        p->unk160[0] = p->unk160[0] + p->unk160[2];
                        orientVwingSubmodelByQuat(st, 0, st->angle, (u8)(st->counter % 6) == 0, &pos);
                        st->counter++;
                        orientVwingSubmodelByQuat(st, 1, -st->angle, (u8)(st->counter % 6) == 0, &pos);
                        st->counter++;
                        st->angle += dt * 800.0f;
                        if (360.0f < st->angle) {
                            st->angle = st->angle - 360.0f;
                        }
                        st->heat = st->heat + dt * 100.0f;
                        if (100.0f < st->heat) {
                            st->unk1C = mode;
                            playSpeechClipOncePerLevel(gGameSettings.currentLevel != 0xF ? 0x12E : 0x212, 1);
                            playSpeechClipOncePerLevel(gGameSettings.currentLevel != 0xF ? 0x12F : 0x213, 1);
                        }
                        play3DSoundEvent(0, (struct Unk3DVecCopy *)&pos, (struct Unk3DVecCopy *)&p->unk028, 20.0f, 0.2f, 0, 2, 0x5A, 0x28);
                    }
                } else {
                    if (0.0f < st->heat) {
                        st->heat = st->heat - dt * 20.0f;
                        if (st->heat < 0.0f) {
                            st->heat = 0.0f;
                        }
                    }
                    st->unk1D = 1;
                    playSpeechClipOncePerLevel(gGameSettings.currentLevel != 0xF ? 0x12D : 0x211, 1);
                }
            } else {
                if (st->heat < 30.0f || st->unk1C == 0) {
                    st->unk1C = 0;
                    if (st->unk1D == 0) {
                        p->unk160[0] = p->unk160[0] + p->unk160[1];
                        orientVwingSubmodelByQuat(st, p->blaster_to_fire, 0.0f, 1, &pos);
                        p->blaster_to_fire ^= 1;
                        play3DSoundEvent(0, (struct Unk3DVecCopy *)&pos, (struct Unk3DVecCopy *)&p->unk028, 20.0f, 0.2f, 0, 2, 0x5A, 0x28);
                    }
                } else {
                    if (0.0f < st->heat) {
                        st->heat = st->heat - dt * 20.0f;
                        if (st->heat < 0.0f) {
                            st->heat = 0.0f;
                        }
                    }
                    st->unk1D = 1;
                }
            }
        } else {
            if (0.0f < st->heat) {
                st->heat = st->heat - dt * 20.0f;
                if (st->heat < 0.0f) {
                    st->heat = 0.0f;
                }
            }
            st->unk1D = 0;
        }
        if (tickHudInstanceTargetingAndSpawns(0, dt, &p->posX, (void *)p->object, (D_main_bss_80130B88[st->slot].button & 0xFF) & (u8)D_mission_overlay_8010BE18[st->slot].asStruct.fire_secondary, out, p->unk0B6)) {
            dispatchHudInstanceWeaponEffect(0, p->unk0B6, &p->posX, (void *)p->object, p->unk178, p->blaster_to_fire, out[0]);
        }
        if (D_main_bss_80130B88[st->slot].button & D_mission_overlay_8010BE18[st->slot].asStruct.fire_mode) {
            p->blaster_to_fire = 0;
            p->fire_mode ^= 1;
            st->angle = 0.0f;
            st->counter = 0;
            if (gPlayers[st->slot].inner.fire_mode == 1) {
                playSpeechClipOncePerChange(gGameSettings.currentLevel != 0xF ? 0x12C : 0x210, 9);
            }
        }
    }
lock:
    found = findLockOnTarget(&p->posX, &st->target, st->unk20, 10.0f, 0.987f, 12.5f);
    target = found;
    out[0] = found;
    if (target != 0xFFFF) {
        st->unk20 = found;
    } else {
        st->unk20 = target;
    }
    tickCraftAnimationSlot(0, dt);
}

extern u32 D_mission_overlay_8010CA1C;
extern s32 D_main_bss_80130B58;
extern u8 D_mission_overlay_8010996C[];

void *walkMeshdef0List(char *);
void *lookupHmtMaterialByName(void *, char *, void *);
void playerVwingInit(s32 *, s32, s32);
void initVec4TripletFromArgs(void *, f32, f32, f32);
void mat3x4Multiply(void *, void *, void *);
void updateVwingEngineEffect(struct VwingState *, f32);
void tickVwingEngineAudio(struct VwingState *, f32);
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
        updateVwingEngineEffect((struct VwingState *)state, *(f32 *)arg2);
        tickVwingEngineAudio((struct VwingState *)state, *(f32 *)arg2);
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
