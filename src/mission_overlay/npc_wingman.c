// Two scripted craft NPC handlers. npcWingmanUpdate: the allied wingmen (X-wing, Y-wing, A-wing, V-wing,
// snowspeeder, Falcon, TIE and T-16 models, WmObj context); a fire callback per craft type (npcWingmanState0..6,
// installed by initWingmanFireCallback), X-wing S-foils, pilot speech, and the fall/skid crash. npcTieVariantUpdate:
// TIE fighter, interceptor, bomber and TIE-D placed as level NPCs (TvObj context), with their guns
// (npcTieVariantTickEffects), the bomber drop run and destruction.
#include "common.h"
#include "main/npc_cues_emitters.h"
#include "main/matrix_frame_math.h"
#include "main/192E0.h"
#include "level_objectives.h"
#include "mission_overlay/mission_flow.h"
#include "PR/os.h"
#include "PR/ultratypes.h"
#include "main/main_game_loop.h"
#include "main/npc_spawn_groups.h"
#include "PR/ultratypes.h"
#include "main/main_heap.h"
#include "mission_overlay/npc_actor_helpers.h"
#include "mission_overlay/scripted_actor_effects.h"
#include "common_types.h"
#include "hob.h"
#include "main/scene_slots.h"
#include "main/mesh_objects.h"
#include "main/random_effect_npcs.h"
#include "main/random_numbers.h"
#include "main/streamed_voices_3d_audio.h"
#include "main/craft_npc_spawning.h"
#include "main/npc_spawn_groups.h"
#include "main/mesh_objects.h"
#include "main/math_vec_trig.h"
#include "main/explosion_effects.h"
#include "main/dat_file_loading.h"
#include "main/npc_slots.h"
#include "mission_overlay/object_context_pool.h"
#include "main/debris_npcs.h"
#include "main/musyx_synth.h"
#include "main/speech_playback.h"
#include "main/dat_npc_setup.h"
#include "mission_overlay/npc_wingman.h"
#include "mission_overlay/attached_sound_emitter.h"
#include "main/string_utils.h"
#include "main/random_effect_npcs.h"
#include "mission_overlay/song_slots_cues.h"
#include "main/terrain_sampling.h"
#include "mission_overlay/slot_action_dispatch.h"
#include "mission_overlay/dat_event_triggers.h"

extern s32 gMissionDifficulty;

f32 gWingmanShotScales[8][3] = {
    { 2.0f, 2.0f, 4.0f }, { 1.0f, 1.0f, 2.0f }, { 2.0f, 2.0f, 4.0f }, { 2.0f, 2.0f, 4.0f },
    { 2.0f, 2.0f, 4.0f }, { 2.0f, 2.0f, 4.0f }, { 2.0f, 2.0f, 4.0f }, { 2.0f, 2.0f, 4.0f },
};
f32 gWingmanShotSpeeds[8] = { 16.0f, 16.0f, 16.0f, 16.0f, 16.0f, 16.0f, 16.0f, 16.0f };
f32 gTieVariantLodDistances[2] = { 2.0f, 8.0f };
f32 gTieVariantShotScale[3] = { 1.0f, 1.0f, 1.0f };
u32 D_mission_overlay_8010A944[3] = { 0x8FC40088, 0x0C041B14, 0x00000000 };
s32 npcWingmanState0(void *);
s32 npcWingmanState1(void *, s32);
s32 npcWingmanStateNoop(void);

void npcWingmanResetState(struct NpcContext *self, void *unused1 UNUSED, struct UnkObjectSpawnData *unused2 UNUSED) {
    void *arg0 = self;
    u8 *npc = *(u8 **)((u8 *)arg0 + 4);
    u8 *def = *(u8 **)(npc + 0x34);

    rs_memset(npc + 0x68, 0, 0x30);
    if (setNpcHealth(*(struct ActorObject **)(npc + 0x38), (s32 *)(def + 0x6C), def) > 0) {
        initActorTargeting((struct ActorObject *)*(s32 *)(npc + 0x38), ((f32 *)(def + 0xC0))[gMissionDifficulty], ((f32 *)(def + 0xC4))[gMissionDifficulty], ((f32 *)(def + 0xC8))[gMissionDifficulty], ((f32 *)(def + 0xCC))[gMissionDifficulty]);
        setObjectDetailLevel(*(struct ActorObject **)(npc + 0x38), *(s32 *)(def + 0xAC));
        npc[0x5C] = 0;
    } else {
        npc[0x5C] = 4;
        npc[0x84] = 1;
    }
    npc[0x53] = 0;
    npc[0xF4] = 0;
    if (*(s32 *)(def + 0x8C) == 0) {
        if (*(s32 *)(def + 0xB4) == 0) {
            *(f32 *)(npc + 0xE4) = 0.0f;
            *(f32 *)(npc + 0xE8) = 0.0f;
        } else {
            *(f32 *)(npc + 0xE4) = 10.0f;
            *(f32 *)(npc + 0xE8) = 1.0f;
        }
        *(s32 *)(npc + 0xEC) = 0;
        *(void **)(npc + 0x98) = findMeshInstanceNodeByName((struct UnkHmtOwner *)*(s32 *)(npc + 0x30), "wngrot_a", NULL);
        *(void **)(npc + 0x9C) = findMeshInstanceNodeByName((struct UnkHmtOwner *)*(s32 *)(npc + 0x30), "wngrot_b", NULL);
        npc[0xF0] = 0;
    }
}


void initWingmanFireCallback(u8 *npc) {
    u8 *def = *(u8 **)(npc + 0x34);
    void *callback;

    npc[0x5E] = 0;
    npc[0x5F] = 0;
    switch (npc[0x5D]) {
        case 0:
            callback = npcWingmanState0;
            break;
        case 1:
            callback = npcWingmanState1;
            break;
        case 2:
            callback = npcWingmanState2;
            break;
        case 3:
            callback = npcWingmanState3;
            break;
        case 4:
            callback = npcWingmanState4;
            break;
        case 5:
            callback = npcWingmanState5;
            break;
        case 6:
            callback = npcWingmanStateNoop;
            break;
        case 7:
            callback = npcWingmanState6;
            break;
        default:
            return;
    }
    initActorGun(*(struct ActorObject **)(npc + 0x38), *(f32 *)(def + 0xD0), *(f32 *)(def + 0xD4), *(f32 *)(def + 0xD8), *(f32 *)(def + 0xDC), callback, 0, gWingmanShotSpeeds[npc[0x5D]], 15.0f, 0);
}


typedef struct {
    u16 id;
    u16 targetSlot;
    f32 steerPeriod;
    f32 lifetime, maxSpeed, turnRate;
    u8 avoidTerrain;
    u8 pad15[0xB];
} WsMsg;

u8 npcWingmanStateEffectShared(u8 *npc, Mat4x3 buf, f32 unused UNUSED, s32 effectMode) {
    WsMsg msg;
    f32 progress;
    u8 hit = 0;
    f32 maxAimAngle = ((f32 *)(*(u8 **)(npc + 0x34) + 0xE0))[gMissionDifficulty];

    if (maxAimAngle != 0.0f) {
        resolveNpcAttachmentPos(*(struct ActorObject **)(npc + 0x38), buf, gWingmanShotSpeeds[npc[0x5D]], maxAimAngle);
    }
    if (checkGunLineOfFire(*(struct ActorObject **)(npc + 0x38), buf[0], 0, &progress) == 1) {
        hit = 1;
        switch (effectMode) {
        case 0:
        case 1:
        default:
            triggerCueWithSlotEffect(*(struct ActorObject **)(npc + 0x38), effectMode == 1 ? 0xC : 0, buf[0], gWingmanShotScales[npc[0x5D]], 1, gWingmanShotSpeeds[npc[0x5D]], progress);
            return hit;
        case 2:
            triggerCueWithSlotEffect(*(struct ActorObject **)(npc + 0x38), 0xA, buf[0], NULL, 0, 6.0f, progress);
            break;
        case 3:
            msg.id = 0;
            msg.targetSlot = getActorTargetSlot(*(struct ActorObject **)(npc + 0x38));
            msg.steerPeriod = 0.0f;
            msg.avoidTerrain = 0;
            msg.lifetime = 10.0f;
            msg.maxSpeed = 6.0f;
            msg.turnRate = -1.0f;
            {
                u16 h = triggerCueWithSlotEffect(*(struct ActorObject **)(npc + 0x38), 0xA, buf[0], NULL, 1, 6.0f, 0.0f);
                if (h != 0xFFFF) {
                    slotDispatcherIter(h, 0xA, (void *)&msg);
                }
            }
            break;
        case 4:
            triggerCueWithSlotEffect(*(struct ActorObject **)(npc + 0x38), 8, buf[0], NULL, 0, 0.0f, 0.0f);
            sndAddEmitter(0, (struct SndFVector *)((union PlayerFrame *)npc)->v.pos, (struct SndFVector *)((union PlayerFrame *)npc)->v.vel, 18.0f, 0.2f, 0, 0x47, 0x78, 0);
            return hit;
        case 5:
            triggerCueWithSlotEffect(*(struct ActorObject **)(npc + 0x38), 0xD, buf[0], NULL, 1, 6.0f, progress);
            break;
        }
        sndAddEmitter(0, (struct SndFVector *)((union PlayerFrame *)npc)->v.pos, (struct SndFVector *)((union PlayerFrame *)npc)->v.vel, 18.0f, 0.2f, 0, 0x46, 0x78, 0);
    }
    return hit;
}

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/npc_wingman", strWingmanAttachA);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/npc_wingman", strWingmanAttachB);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/npc_wingman", strWingmanAttachScnd);

extern char strWingmanAttachA[];
extern char strWingmanAttachB[];
extern char strWingmanAttachScnd[];
u8 npcWingmanStateEffectShared(u8 *, Mat4x3, f32, s32);
struct SndEmitter;
struct SndFVector;

s32 npcWingmanState0(void *self) {
    Mat4x3 frame;
    u8 *npc = *(u8 **)((u8 *)self + 4);
    char *name = NULL;
    s32 idx = 0;
    s32 hit;
    s32 weaponMode = npc[0x53];

    if (weaponMode < 4) {
        if (weaponMode >= 2) goto effect;
    } else if (weaponMode == 5) {
        goto effect;
    }
    {
        switch (npc[0x5E]) {
            case 0:
                name = strWingmanAttachA;
                idx = 0;
                break;
            case 1:
                name = strWingmanAttachA;
                idx = 1;
                break;
            case 2:
                name = strWingmanAttachB;
                idx = 0;
                break;
            case 3:
                name = strWingmanAttachB;
                idx = 1;
                break;
        }
        npc[0x5E] = (npc[0x5E] + 1) & 3;
        computeAttachPointTransform(*(void **)(npc + 0x30), name, idx, frame[0], 0, 0);
        hit = npcWingmanStateEffectShared(npc, frame, 0.0f, npc[0x53]) & 0xFF;
        if (hit == 1) {
            if (npc[0x53] == hit) {
                sndAddEmitter(0, (struct SndFVector *)((union PlayerFrame *)npc)->v.pos, (struct SndFVector *)((union PlayerFrame *)npc)->v.vel, 20.0f, 0.2f, 0, 0x34, 0x78, 0x3C);
            } else {
                sndAddEmitter(0, (struct SndFVector *)((union PlayerFrame *)npc)->v.pos, (struct SndFVector *)((union PlayerFrame *)npc)->v.vel, 20.0f, 0.2f, 0, 2, 0x5A, 0x28);
            }
        }
    }
    goto done;
effect:
    {
        npc[0x5E] = (npc[0x5E] & 1) ^ 1;
        computeAttachPointTransform(*(void **)(npc + 0x30), strWingmanAttachScnd, npc[0x5E], frame[0], 0, 0);
        npcWingmanStateEffectShared(npc, frame, 0.0f, npc[0x53]);
    }
done:
    return 0;
}

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/npc_wingman", strWingmanAttachZb);

extern char strWingmanAttachZb[];

s32 npcWingmanState1(void *self, s32 barrel) {
    Mat4x3 frame;
    u8 st;
    u8 *npc = *(u8 **)((u8 *)self + 4);
    char *name = NULL;
    s32 idx = 0;

    st = npc[0x53];

    switch (st) {
    case 0: /* matching trick: explicit case 0 gives the target's `st < 2` range test */
    default:
        switch (npc[0x5E]) {
        case 0:
            name = strWingmanAttachA;
            break;
        case 1:
            name = strWingmanAttachA;
            idx = 1;
            break;
        }
        npc[0x5E] ^= 1;
        computeAttachPointTransform(*(void **)(npc + 0x30), name, idx, frame[0], 0, 0);
        st = npcWingmanStateEffectShared(npc, frame, 0.0f, npc[0x53]);
        if (barrel == 0) {
            setActorGunBarrelDelay(*(struct ActorObject **)(npc + 0x38), 1.0f / 30.0f, 0);
        }
        if (st == 1) {
            sndAddEmitter(0, (struct SndFVector *)((union PlayerFrame *)npc)->v.pos, (struct SndFVector *)((union PlayerFrame *)npc)->v.vel, 20.0f, 0.2f, 0, 2, 0x5A, 0x28);
        }
        break;
    case 1:
        if (npc[0x5E] == 0) {
            name = strWingmanAttachScnd;
        }
        computeAttachPointTransform(*(void **)(npc + 0x30), name, 0, frame[0], 0, 0);
        if (npcWingmanStateEffectShared(npc, frame, 0.0f, npc[0x53]) == 1) {
            sndAddEmitter(0, (struct SndFVector *)((union PlayerFrame *)npc)->v.pos, (struct SndFVector *)((union PlayerFrame *)npc)->v.vel, 20.0f, 0.2f, 0, 0x34, 0x78, 0x3C);
        }
        break;
    case 4:
        computeAttachPointTransform(*(void **)(npc + 0x30), strWingmanAttachZb, 0, frame[0], 0, 0);
        frame[3][0] = *(f32 *)(npc + 0x24);
        frame[3][1] = *(f32 *)(npc + 0x28) + 4.0f;
        frame[3][2] = *(f32 *)(npc + 0x2C);
        npcWingmanStateEffectShared(npc, frame, 0.0f, npc[0x53]);
        break;
    }
    return 0;
}

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/npc_wingman", strWingmanAttachA_B);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/npc_wingman", strWingmanAttachAb);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/npc_wingman", strWingmanAttachC_D);

static inline f32 fabsfAsm(f32 x) { f32 r; __asm__ volatile("abs.s %0,%1" : "=f"(r) : "f"(x)); return r; }

extern f32 gMissionElapsedTime;

/* The wingman's speech timers (npc + 0x68). Mode 0: hit by a non-player shot; mode 2: flying; mode 4: downed. */
typedef struct {
    f32 hitLineTime;
    f32 hitLineDelay;
    u8 pad8[4];
    u8 saidHurtLine;
    u8 padD[3];
    f32 flyingLineTime;
    u8 saidFlyingLine;
    u8 pad15[3];
    f32 downedLineTime;
    u8 saidDownedLine;
} WingSpeech;

/* Mode 0 for one voice: line a on the first hit, line b once 30 s later, line c once below 50% health. */
#define WING_CASE(n, a, b, c)                                                     \
    case n:                                                                       \
        if (st->hitLineTime == 0.0f) {                                            \
            clip = a;                                                             \
            st->hitLineTime = gMissionElapsedTime;                                \
            st->hitLineDelay = 30.0f;                                             \
        } else if (st->hitLineDelay <= gMissionElapsedTime - st->hitLineTime) {   \
            clip = b;                                                             \
            st->hitLineTime = gMissionElapsedTime;                                \
            st->hitLineDelay = 1000000.0f;                                        \
        }                                                                         \
        if (st->saidHurtLine == 0 && getNpcHealthPercentage(*(struct ActorObject **)(npc + 0x38)) <= 50.0f) { \
            st->saidHurtLine = 1;                                                 \
            hurtClip = c;                                                         \
        }                                                                         \
        break;

void npcWingmanPlaySpeech(u8 *npc, f32 dt UNUSED, s32 mode) {
    WingSpeech *st;
    s32 clip;
    s32 hurtClip;
    u32 voice;
    f32 zero;

    if (gMissionMode != 0) {
        return;
    }
    voice = *(u32 *)(*(u8 **)(npc + 0x34) + 0x90);
    clip = -1;
    if (voice == 7) {
        return;
    }
    /* matching artifact: 0.0f is kept in a local so it stays in a register */
    zero = 0.0f;
    st = (WingSpeech *)(npc + 0x68);
    switch (mode) {
    case 0:
        hurtClip = -1;
        switch (voice) {
            WING_CASE(0, 0x1E4, 0x221, 0x1EE)
            WING_CASE(1, 0x26, 0x23, 0x29)
            WING_CASE(2, 0x257, 0x254, 0x25A)
            WING_CASE(3, 0x96, 0x93, 0x99)
            WING_CASE(4, 0xBC, 0xB5, 0xCB)
            WING_CASE(6, 0x3B, 0x3E, 0x41)
            WING_CASE(5, 0x1AF, 0x1AC, 0x1B2)
        }
        if (clip != -1) {
            playSpeechClip(clip, 0x73, zero, 0);
        }
        if (hurtClip != -1) {
            playSpeechClip(hurtClip, 0x73, zero, 0);
        }
        break;
    case 2:
        if (st->saidFlyingLine == 0) {
            if (st->flyingLineTime == zero) {
                st->flyingLineTime = gMissionElapsedTime + 5.0f + (f32)(s16)((s16)rand() % 8) * 3.5f;
            }
            if (gMissionElapsedTime >= st->flyingLineTime) {
                st->saidFlyingLine = 1;
                switch (*(u32 *)(*(u8 **)(npc + 0x34) + 0x90)) {
                case 0:
                    clip = 0x1EA;
                    break;
                case 4:
                    clip = 0xCC;
                    break;
                }
                if (clip != -1) {
                    playSpeechClip(clip, 0x73, zero, 9);
                }
            }
        }
        break;
    case 3:
        switch (voice) {
        case 0:
            clip = (s16)((s16)rand() % 6) + 0x1FD;
            break;
        case 1:
            clip = (s16)((s16)rand() % 5) + 0x1E;
            break;
        case 2:
            clip = (s16)((s16)rand() % 3) + 0x260;
            break;
        case 3:
            clip = 0x9F;
            break;
        case 4:
            clip = (s16)((s16)rand() % 4) + 0xD1;
            break;
        case 6:
            clip = 0x47;
            break;
        case 5:
            clip = (s16)((s16)rand() % 6) + 0x1B8;
            break;
        }
        if (clip != -1) {
            playSpeechClip(clip, 0x73, zero, 1);
        }
        break;
    case 4:
        if (st->saidDownedLine == 0) {
            if (st->downedLineTime == zero) {
                f32 jitter = fabsfAsm(((f32)((s16)rand() & 0x7F) - 64.0f) * 0.03125f);
                st->downedLineTime = gMissionElapsedTime + jitter + 3.0f;
            }
            if (gMissionElapsedTime >= st->downedLineTime) {
                st->saidDownedLine = 1;
                switch (*(u32 *)(*(u8 **)(npc + 0x34) + 0x90)) {
                case 0:
                    clip = 0x1E7;
                    break;
                case 1:
                    clip = 0x24;
                    break;
                case 2:
                    clip = 0x255;
                    break;
                case 3:
                    clip = 0x94;
                    break;
                case 4:
                    clip = 0xBB;
                    break;
                case 6:
                    clip = 0x3C;
                    break;
                case 5:
                    clip = 0x1AD;
                    break;
                }
                if (clip != -1) {
                    playSpeechClip(clip, 0x73, zero, 1);
                }
            }
        }
        break;
    }
}

typedef struct {
    f32 f0;
    s32 v4[3];
    f32 f10, f14, f18, f1C;
    s32 w20, w24;
    f32 f28, f2C;
    s32 w30, w34;
    f32 f38;
    s16 h3C, h3E;
    f32 f40, f44, f48, f4C, f50, f54, f58, f5C;
    s32 w60;
    s32 w64;
    s32 w68;
    u8 b6C, b6D;
    u8 pad6E[2];
    s16 h70, h72, h74, h76;
    s32 w78;
    u16 h7C;
} WbCtx;

void npcWingmanSpawnBurstEffects(void *argv) {
    u8 *npc = argv;
    WbCtx emitter;
    f32 offset[3];
    s32 id;
    f32 zero;
    f32 thrust;
    initEmitterTemplate((struct NpcCtxInit *)&emitter, npc, 0);
    emitter.b6C = 2;
    emitter.b6D = 0x10;
    emitter.w64 = (s32)gParticleSprites + 0x18;
    emitter.h3C = 5;
    emitter.f58 = 1.0f;
    emitter.w68 = (s32)gParticlePalette;
    emitter.h7C |= 2;
    emitter.h3E = 5;
    emitter.f18 = -1.0f;
    emitter.f10 = -1.0f;
    thrust = -0.4f;
    emitter.f14 = thrust;
    emitter.f54 = 0.8f;
    emitter.h74 = 0x50;
    emitter.h70 = 0x55;
    emitter.f38 = 0.1f;
    emitter.h72 = 0x100;
    emitter.w78 |= 0x09000000;
    emitter.f40 = 20.0f;
    emitter.f4C = 1.2f;
    id = spawnParticleEmitter(&emitter) & 0xFFFF;
    offset[2] = -0.2f;
    offset[0] = 0.0f;
    zero = offset[0];
    offset[1] = 0.05f;
    attachEmitterToNpc(id, *((u16 *) ((*((u8 **) (npc + 0x38))) + 0x198)), (struct UnkTargetVec3Words *)offset, zero);
    initEmitterTemplate((struct NpcCtxInit *)&emitter, npc, 0);
    emitter.b6C = 6;
    emitter.b6D = 0x10;
    emitter.f18 = -1.0f;
    emitter.h70 = 4;
    emitter.f10 = -1.0f;
    emitter.f58 = 1.0f;
    emitter.h72 = 4;
    emitter.f14 = thrust;
    emitter.h3C = 5;
    emitter.h3E = 5;
    emitter.f54 = 0.8f;
    emitter.w64 = (s32)gParticleSprites + 0xC;
    emitter.f40 = 20.0f;
    emitter.f4C = 1.2f;
    emitter.w68 = (s32)gParticlePalette;
    emitter.h74 = 0x50;
    emitter.h7C |= 2;
    emitter.h7C &= ~1;
    emitter.f38 = 0.1f;
    id = spawnParticleEmitter(&emitter) & 0xFFFF;
    offset[2] = -0.2f;
    offset[0] = zero;
    offset[1] = 0.05f;
    attachEmitterToNpc(id, *((u16 *) ((*((u8 **) (npc + 0x38))) + 0x198)), (struct UnkTargetVec3Words *)offset, zero);
    initEmitterTemplate((struct NpcCtxInit *)&emitter, npc, 0);
    emitter.f58 = 1.0f;
    emitter.b6C = 6;
    emitter.b6D = 0x10;
    emitter.w64 = (s32)gParticleSprites;
    emitter.f18 = zero;
    emitter.w68 = (s32)gParticlePalette;
    emitter.f10 = zero;
    emitter.h3C = 5;
    emitter.h3E = 5;
    emitter.f54 = zero;
    emitter.h7C |= 2;
    emitter.h7C &= ~1;
    emitter.f40 = 20.0f;
    emitter.h70 = 8;
    emitter.h72 = 0x15;
    emitter.f14 = 0.5f;
    emitter.f4C = 0.5f;
    emitter.f38 = 0.1f;
    emitter.h74 = 0x14;
    id = spawnParticleEmitter(&emitter) & 0xFFFF;
    offset[2] = -0.2f;
    offset[0] = zero;
    offset[1] = 0.05f;
    attachEmitterToNpc(id, *((u16 *) ((*((u8 **) (npc + 0x38))) + 0x198)), (struct UnkTargetVec3Words *)offset, zero);
}

extern u8 D_main_bss_80138058[];

#define WF(o) (*(f32 *)(npc + (o)))

s32 npcWingmanUpdateCrash(u8 *npc, f32 dt) {
    f32 up[3] = { 0.0f, 1.0f, 0.0f };
    f32 terrain[10];
    f32 q[4];
    f32 axis[4];
    f32 q2[4];
    f32 q3[4];
    f32 ang;
    f32 *pos = ((union PlayerFrame *)npc)->v.pos;

    if (npc[0x5C] == 2) {
        WF(0x28) += dt * 1.2f;
        ang = acosfApprox(vec3Dot(up, ((union PlayerFrame *)npc)->v.fwd)) * 57.29578f;
        if (ang > 67.5f) {
            vec3Cross(axis, ((union PlayerFrame *)npc)->v.fwd, up);
            if (vec3Length(axis) > 0.0001f) {
                quatFromCardinalAxis(q2, 2, 2.0f);
                quatFromAxisAngleSafe(q3, axis, ang > 0.6f ? 0.6f : ang);
                quatMultiply(q3, q2, q);
                rotateVec3ByQuat(q, ((union PlayerFrame *)npc)->v.fwd, ((union PlayerFrame *)npc)->v.fwd);
                rotateVec3ByQuat(q, ((union PlayerFrame *)npc)->v.up, ((union PlayerFrame *)npc)->v.up);
            }
        }
        pos[0] += pos[9] * dt;
        pos[1] += pos[10] * dt;
        pos[2] += pos[11] * dt;
        spawnNpcAnchoredEffectSlot(*(struct UnkType1Actor **)(npc + 0x38), dt, 10);
        orthonormalizeFrame((void *)npc);
        ang = sampleTerrainHeightAtWorldXz(pos[0], pos[2], D_main_bss_80138058, terrain);
        if (ang <= pos[1] - WF(0x58)) {
            WF(0x64) = ang;
            pos[1] = ang - WF(0x58);
            npc[0x5C] = 3;
            WF(0x54) = 0.0f;
            sndAddEmitter(0, (struct SndFVector *)((union PlayerFrame *)npc)->v.pos, (struct SndFVector *)((union PlayerFrame *)npc)->v.vel, 14.0f, 0.2f, 0, 0xC, 0x73, 0x28);
            WF(0x60) = 0.5f;
            if (*(u16 *)(npc + 0x50) != 0xFFFF) {
                destroyNpcSlotByIndex(*(u16 *)(npc + 0x50));
                *(u16 *)(npc + 0x50) = 0xFFFF;
            }
            if (*(void **)(npc + 0x3C) != NULL) {
                rs_free(*(void **)(npc + 0x3C));
                *(void **)(npc + 0x3C) = NULL;
            }
        }
    } else {
        WF(0x54) += dt;
        if (WF(0x54) < 3.0f) {
            WF(0x0) += WF(0x24) * dt;
            WF(0x8) += WF(0x2C) * dt;
            WF(0x4) = sampleTerrainHeightAtWorldXz(WF(0x0), WF(0x8), D_main_bss_80138058, terrain) - WF(0x58);
            if (WF(0x4) < WF(0x64)) {
                if (WF(0x54) < 2.0f) {
                    quatFromAxisAngle(q, ((union PlayerFrame *)npc)->v.up, 2.0f);
                    rotateVec3ByQuat(q, ((union PlayerFrame *)npc)->v.fwd, ((union PlayerFrame *)npc)->v.fwd);
                    rotateVec3ByQuat(q, ((union PlayerFrame *)npc)->v.up, ((union PlayerFrame *)npc)->v.up);
                    orthonormalizeFrame((void *)npc);
                }
                WF(0x64) = WF(0x4);
                WF(0x24) *= 0.9f;
                WF(0x2C) *= 0.9f;
            } else {
                WF(0x24) *= 0.96f;
                WF(0x2C) *= 0.96f;
            }
            ang = acosfApprox(vec3Dot(&terrain[3], ((union PlayerFrame *)npc)->v.up)) * 57.29578f;
            if (ang > 2.0f) {
                vec3Cross(q2, ((union PlayerFrame *)npc)->v.up, &terrain[3]);
                if (vec3Length(q2) > 0.0001f) {
                    quatFromAxisAngleSafe(q, q2, ang > 5.0f ? 5.0f : ang);
                    rotateVec3ByQuat(q, ((union PlayerFrame *)npc)->v.fwd, ((union PlayerFrame *)npc)->v.fwd);
                    rotateVec3ByQuat(q, ((union PlayerFrame *)npc)->v.up, ((union PlayerFrame *)npc)->v.up);
                    orthonormalizeFrame((void *)npc);
                }
            }
            WF(0x60) -= dt;
            if (WF(0x60) <= 0.0f) {
                WF(0x60) = 0.5f;
                sndAddEmitter(0, (struct SndFVector *)((union PlayerFrame *)npc)->v.pos, (struct SndFVector *)((union PlayerFrame *)npc)->v.vel, 14.0f, 0.2f, 0, 0xC, 0x73, 0x28);
            }
            if (spawnNpcAnchoredEffectSlot(*(struct UnkType1Actor **)(npc + 0x38), dt, 10) == 1) {
                WF(0x54) = 0.0f;
            }
        } else {
            initActorRenderDescriptorWithNpcVelocity(*(struct ActorObject **)(npc + 0x38), *(struct UnkRenderDescriptor **)(npc + 0x34));
            npc[0x5C] = 4;
            sndAddEmitter(0, (struct SndFVector *)((union PlayerFrame *)npc)->v.pos, (struct SndFVector *)((union PlayerFrame *)npc)->v.vel, 24.0f, 0.5f, 0, 0x22, 0x7E, 0x32);
        }
    }
    buildMat34FromFrame((f32 (*)[3])(*(u8 **)(npc + 0x30) + 0x28), ((union PlayerFrame *)npc)->m, WF(0x44));
    return 0;
}

f32 cosf(f32);

void npcWingmanUpdateWingsAndAudio(u8 *npc, f32 dt) {
    f32 openingPos;
    f32 closingPos;
    f32 wingRate;
    u8 voiceActive;
    u8 *audio;

    wingRate = *(f32 *)(npc + 0xEC);
    if (wingRate > 0.0f) {
        openingPos = *(f32 *)(npc + 0xE8) + (wingRate * dt);
        *(f32 *)(npc + 0xE8) = openingPos;
        if (openingPos > 1.0f) {
            *(f32 *)(npc + 0xE8) = 1.0f;
            *(f32 *)(npc + 0xEC) = 0.0f;
        }
        *(f32 *)(npc + 0xE4) = (1.0f - ((cosf(*(f32 *)(npc + 0xE8) * 3.1415927f) + 1.0f) * 0.5f)) * 10.0f;
    } else if (wingRate < 0.0f) {
        closingPos = *(f32 *)(npc + 0xE8) + (wingRate * dt);
        *(f32 *)(npc + 0xE8) = closingPos;
        if (closingPos < 0.0f) {
            *(f32 *)(npc + 0xE8) = 0.0f;
            *(f32 *)(npc + 0xEC) = 0.0f;
        }
        *(f32 *)(npc + 0xE4) = (1.0f - ((cosf(*(f32 *)(npc + 0xE8) * 3.1415927f) + 1.0f) * 0.5f)) * 10.0f;
    }
    buildRotationMatrixZ((f32 (*)[3])(*(u8 **)(npc + 0x98) + 0x1C), *(f32 *)(npc + 0xE4));
    buildRotationMatrixZ((f32 (*)[3])(*(u8 **)(npc + 0x9C) + 0x1C), -*(f32 *)(npc + 0xE4));
    audio = npc + 0xA0;
    if (npc[0xF0] != 0) {
        voiceActive = sndCheckEmitter((struct SndEmitter *)audio);
        npc[0xF0] = voiceActive;
        if (voiceActive & 0xFF) {
            sndUpdateEmitter((struct SndEmitter *)audio, (struct SndFVector *)((union PlayerFrame *)npc)->v.pos, (struct SndFVector *)((union PlayerFrame *)npc)->v.vel, npc[0xF1]);
        }
    }
}

extern char strWingmanAttachZb[];
s32 npcWingmanUpdateCrash(u8 *, f32);

typedef struct {
    union PlayerFrame frame;              /* 0x00: pos, fwd, up, vel */
    struct MeshInstance *mesh;
    u8 *rec;
    void *obj;
    struct CraftShadow *ctx;
    f32 radius;
    f32 scale;
    u16 slot48;
    u16 slot4A;
    u16 slot4C;
    u16 slot4E;
    u16 slot50;
    s8 outCount;
    u8 weaponMode;                        /* 0x53: effect mode of npcWingmanStateEffectShared (message 9 sub-kind 4) */
    u8 pad54[4];
    f32 groundOffset;                     /* 0x58: height of the "zb" point relative to the origin, kept while crashing */
    u8 mode;                              /* 0x5C: 0 idle, 1 flying, 2 falling, 3 skidding, 4 downed */
    u8 type;                              /* 0x5D: craft type, picks the fire callback and shot tables */
    u8 pad5E[0x42];
    struct SndEmitter audio;
    u8 padAudio[8];
    f32 wingRate;                         /* 0xEC: S-foil open (+) / close (-) rate; angle at 0xE4, position at 0xE8 */
    u8 audioOn;
    u8 padF1[3];
    u8 skipHitSound;                      /* 0xF4: set by message 6, so the next hit plays no sound */
} WmObj;

typedef struct {
    u16 slot;
    s16 kind;
} WmSpawn;

void setFrameFromEulerAngles(f32 (*)[3], f32, f32, f32);
struct NpcContext;

s32 npcWingmanUpdate(struct NpcContext *self, s32 action, void *payload) {
    WmObj *wm = self->ctx;
    s32 act = action;
    WmSpawn spawn;
    f32 v[4];
    f32 tex[12];
    char *name;
    f32 dt;

    switch ((u16)action) {
    case 1:
        {
        u8 *rec = ((u8 *)payload);
        switch (*(u32 *)(((u8 *)payload) + 0x8C)) {
        case 0:
        default:
            name = "wmxwng";
            break;
        case 1:
            name = "wmywng";
            break;
        case 2:
            name = "wmawng";
            break;
        case 3:
            name = "wmvwng";
            break;
        case 4:
            name = "wmspdr";
            break;
        case 5:
            name = "wmfalc";
            break;
        case 6:
            name = "tie";
            break;
        case 7:
            name = "t16";
            break;
        }
        wm->mesh = instantiateHobObjectByName(name);
        wm->rec = ((u8 *)payload);
        wm->frame.v.pos[0] = *(f32 *)(((u8 *)payload) + 0x10);
        wm->frame.v.pos[1] = *(f32 *)(((u8 *)payload) + 0x14);
        wm->frame.v.pos[2] = *(f32 *)(((u8 *)payload) + 0x18);
        setFrameFromEulerAngles(wm->frame.m, *(f32 *)(((u8 *)payload) + 0x1C), *(f32 *)(((u8 *)payload) + 0x20), *(f32 *)(((u8 *)payload) + 0x24));
        wm->frame.v.vel[0] = wm->frame.v.vel[1] = wm->frame.v.vel[2] = 0.0f;
        {
            f32 inv = 1.0f / *(f32 *)(*(u8 **)wm->mesh + 0x34);
            wm->scale = inv * *(f32 *)(((u8 *)payload) + 0x28);
            buildScaleMat34((f32 (*)[3])((u8 *)wm->mesh + 0x28), inv * *(f32 *)(((u8 *)payload) + 0x28), inv * *(f32 *)(((u8 *)payload) + 0x2C), inv * *(f32 *)(((u8 *)payload) + 0x30));
        }
        rotateMat34X((f32 (*)[3])((u8 *)wm->mesh + 0x28), *(f32 *)(((u8 *)payload) + 0x1C));
        rotateMat34Y((f32 (*)[3])((u8 *)wm->mesh + 0x28), *(f32 *)(((u8 *)payload) + 0x20));
        rotateMat34Z((f32 (*)[3])((u8 *)wm->mesh + 0x28), *(f32 *)(((u8 *)payload) + 0x24));
        translateMat34((f32 (*)[3])((u8 *)wm->mesh + 0x28), wm->frame.v.pos[0], wm->frame.v.pos[1], wm->frame.v.pos[2]);
        *(WmObj **)(((u8 *)self) + 8) = wm;
        *(struct MeshInstance **)(((u8 *)self) + 0xC) = wm->mesh;
        wm->radius = *(f32 *)(*(u8 **)wm->mesh + 0x44) * *(f32 *)(wm->rec + 0x28);
        /* matching artifact: act is always 1 here, so the last argument is always 0 */
        createAndInitObject((struct ActorObject **)&wm->obj, 0, self, npcWingmanResetState, (u16)act != 1 ? (struct UnkObjectSpawnData *)rec : 0);
        wm->type = ((u8 *)payload)[0x8F];
        initWingmanFireCallback((u8 *)wm);
        if (wm->mode != 4) {
            name = (char *)(*(s32 *)(((u8 *)payload) + 0x94) + (s32)((u8 *)payload));
            if (*name != '-') {
                struct UnkType1Src *item = getLevelDatItemByName(name);
                u8 *r = wm->rec;
                initActorAsType1((struct UnkType1Actor *)wm->obj, item, *(f32 *)(r + 0x98), *(f32 *)(r + 0xA8), *(f32 *)(r + 0xA0), *(f32 *)(wm->rec + 0xA4), 1.5f);
                setType1ActorWobble((struct UnkType1Actor *)wm->obj, *(f32 *)(wm->rec + 0x9C), 2.0f, 10.0f);
                wm->mode = 1;
            }
            {
                u8 *heads = (u8 *)gNpcCategoryHeads;
                s32 headOffset;
                *(u16 *)((u8 *)wm + 0x48) = linkNpcIntoChain(*(u16 *)(heads + 0x1C), self);
                *(u16 *)((u8 *)wm + 0x4A) = linkNpcIntoChain(*(u16 *)(heads + 0x24), self);
                headOffset = 0;
                if (*(s32 *)(((u8 *)payload) + 0xAC) == 1) {
                    headOffset = 0xA;
                }
                *(u16 *)((u8 *)wm + 0x4C) = linkNpcIntoChain(*(u16 *)(headOffset + heads), self);
                linkNpcIntoChain(*(u16 *)(heads + 0x1E), self);
                if (*(s32 *)(((u8 *)payload) + 0xB0) != 0) {
                    s32 headOffset2 = 0x18;
                    if (*(s32 *)(((u8 *)payload) + 0xAC) == 1) {
                        headOffset2 = 0x1A;
                    }
                    wm->slot4E = linkNpcIntoChain(*(u16 *)(headOffset2 + heads), self);
                } else {
                    wm->slot4E = 0xFFFF;
                }
            }
            spawn.slot = *(u16 *)(((u8 *)self) + 0x16);
            spawn.kind = wm->type + 9;
            wm->slot50 = spawnNpcOfType(attached3DSoundEmitterNpcHandler, &spawn, 1, 100);
        } else {
            linkNpcIntoChain(gNpcCategoryHeads[0x12], self);
            wm->slot50 = 0xFFFF;
        }
        switch (wm->type) {
        case 0:
            wm->ctx = allocateCraftShadow(0.25f, 0.25f, 2);
            break;
        case 1:
            wm->ctx = allocateCraftShadow(0.15f, 0.3f, 3);
            break;
        case 2:
            wm->ctx = allocateCraftShadow(0.125f, 0.125f, 0);
            break;
        case 3:
            wm->ctx = allocateCraftShadow(0.2f, 0.15f, 1);
            break;
        case 4:
            wm->ctx = allocateCraftShadow(0.125f, 0.125f, 4);
            break;
        case 5:
        case 6:
            wm->ctx = 0;
            break;
        case 7:
            wm->ctx = allocateCraftShadow(0.25f, 0.25f, 6);
            break;
        }
        wm->outCount = 0;
        }
        break;
    case 2:
        if (wm->type == 0) {
            if (wm->audioOn != 0 && sndCheckEmitter(&wm->audio)) {
                wm->audioOn = 0;
                sndRemoveEmitter(&wm->audio);
            }
        }
        if (wm->ctx != 0) {
            rs_free((void *)wm->ctx);
        }
        initActorRenderDescriptorIfUninit(wm->obj, 0, (struct UnkActorRenderDesc *)wm->rec, 0, (struct ObjectiveCallArgs *)(wm->rec + 0x70));
        clearPendingAndDestroyChildNpc(&wm->obj);
        releaseMeshInstance(wm->mesh);
        return 1;
    case 3:
        {
        u8 *rec = wm->rec;
        dt = *(f32 *)((u8 *)payload);
        if ((*(s32 *)(rec + 0x60) != 0 && gObjectiveBooleans[*(s32 *)(rec + 0x60) - 1] == 0) || (*(s32 *)(rec + 0x64) != 0 && gObjectiveCounts[*(s32 *)(rec + 0x64) - 1] < *(s32 *)(rec + 0x68))) {
        destroy:
            destroyNpcSlotByIndex(*(u16 *)(((u8 *)self) + 0x16));
            return 1;
        }
        }
        checkDatTriggerZoneCrossings((struct MovingPoint *)&wm->frame, dt, (u16 *)(wm->rec + 0x34));
        switch (wm->mode) {
        case 0:
            break;
        case 1:
            dispatchEffectByActorType(wm->obj, dt);
            if (wm->type == 0) {
                npcWingmanUpdateWingsAndAudio((u8 *)wm, dt);
            }
            buildMat34FromFrame((f32 (*)[3])((u8 *)wm->mesh + 0x28), wm->frame.m, wm->scale);
            updateActorTargetSelection(wm->obj, *(s32 *)(wm->rec + 0xB8), *(s32 *)(wm->rec + 0xBC), dt);
            if (validateActorTargetLOS(wm->obj) == 1) {
                tickActorGun(wm->obj, dt, 0.0f, 0);
            }
            npcWingmanPlaySpeech((u8 *)wm, dt, 2);
            break;
        case 2:
        case 3:
            npcWingmanUpdateCrash((u8 *)wm, dt);
            break;
        case 4:
            npcWingmanPlaySpeech((u8 *)wm, dt, 4);
            break;
        }
        if (*(s32 *)(wm->rec + 0x88) != 0) {
            if (wm->mode == 1 || wm->mode == 4) {
                if (isNpcWithinActiveReferenceRange(wm->frame.v.pos) == 0) {
                    if (++wm->outCount >= 0x15) {
                        goto destroy;
                    }
                } else {
                    wm->outCount = 0;
                }
                destroyObjectOwnedNpcSlot(wm->obj);
            }
            return 1;
        }
        wm->outCount = 0;
        destroyObjectOwnedNpcSlot(wm->obj);
        return 1;
    case 4:
        submitMeshInstanceIfVisible(((struct NpcRenderMsg *)payload)->ctx, wm->mesh, wm->frame.v.pos, wm->radius);
        if (wm->ctx != 0) {
            updateCraftShadow(((struct NpcRenderMsg *)payload)->path, ((struct NpcRenderMsg *)payload)->ctx, (struct BankingBasis *)&wm->frame, wm->ctx);
        }
        return 1;
    case 6:
        if (*(u16 *)((u8 *)payload) != 0xFFFF) {
            u8 *p = getNpcFrame(*(u16 *)((u8 *)payload));
            f32 len;
            v[0] = wm->frame.v.pos[0] - *(f32 *)(p + 0);
            v[1] = wm->frame.v.pos[1] - *(f32 *)(p + 4);
            v[2] = wm->frame.v.pos[2] - *(f32 *)(p + 8);
            len = vec3Length(v);
            if (len > 0.0f) {
                v[0] = v[0] / len * 0.5f;
                v[1] = v[1] / len * 0.5f;
                v[2] = v[2] / len * 0.5f;
                syncType1ActorFrameToAnchorIfZeroGate(wm->obj, v);
            }
        }
        wm->skipHitSound = 1;
        sndAddEmitter(0, (struct SndFVector *)wm->frame.v.pos, (struct SndFVector *)wm->frame.v.vel, 14.0f, 0.4f, 0, 0x3E, 0x7E, 0x5A);
        return 1;
    case 5:
        {
        u8 *hitMsg = ((u8 *)payload);
        if (getNpcCurrentHealth(wm->obj) > 0) {
            spawnNpcHitImpactEffects(payload);
            if (wm->skipHitSound == 0) {
                sndAddEmitter(0, (struct SndFVector *)wm->frame.v.pos, (struct SndFVector *)wm->frame.v.vel, 14.0f, 0.4f, 0, 0x1B, 0x7E, 0x5A);
            }
            wm->skipHitSound = 0;
            if (*(u16 *)((u8 *)payload) != 0xFFFF && *(u16 *)(((u8 *)payload) + 2) != (u16)getPlayerNpcSlot(0)) {
                npcWingmanPlaySpeech((u8 *)wm, 0.0f, 0);
            }
            if (dealDamageToNpc(wm->obj, *(u16 *)(hitMsg + 6)) <= 0) {
                computeAttachPointTransform(wm->mesh, strWingmanAttachZb, 0, tex, 0, 0);
                wm->groundOffset = tex[1] - wm->frame.v.pos[1];
                wm->mode = 2;
                npcWingmanPlaySpeech((u8 *)wm, 0.0f, 3);
                npcWingmanSpawnBurstEffects(wm);
                unregisterAndFreeNpcSlot(wm->slot48, self);
                unregisterAndFreeNpcSlot(wm->slot4A, self);
                unregisterAndFreeNpcSlot(wm->slot4C, self);
                if (wm->slot4E != 0xFFFF) {
                    unregisterAndFreeNpcSlot(wm->slot4E, self);
                }
                linkNpcIntoChain(gNpcCategoryHeads[10], self);
                {
                    u8 *r = wm->rec;
                    datItemSetObjectiveBooleanCount(*(s32 *)(r + 0x78), *(s32 *)(r + 0x7C), *(s32 *)(r + 0x70), *(s32 *)(r + 0x74), *(s32 *)(r + 0x80), *(s32 *)(wm->rec + 0x84));
                }
                tallyMidDetailObject(self);
                setObjectFlagBit4((struct NpcContext *)self);
            }
        }
        if (*(u16 *)hitMsg != 0xFFFF) {
            destroyNpcSlotByIndex(*(u16 *)hitMsg);
        }
        return 1;
        }
    case 9:
        switch (((u8 *)payload)[0x18]) {
        case 11:
            npcWingmanPlaySpeech((u8 *)wm, 0.0f, 5);
            return 1;
        case 1:
            setType1ActorParams((struct UnkType1Actor *)wm->obj, *(f32 *)((u8 *)payload), ((u8 *)payload)[9], ((u8 *)payload)[0xA], ((u8 *)payload)[8], *(s32 *)(((u8 *)payload) + 4));
            return 1;
        case 4:
            wm->weaponMode = ((u8 *)payload)[3];
            break;
        case 0:
            if (*(s32 *)((u8 *)payload) == 2 && wm->type == 0) {
                if ((s32)*(f32 *)(((u8 *)payload) + 4) == 0) {
                    wm->wingRate = -1.0f;
                    sndAddEmitter(0, (struct SndFVector *)wm->frame.v.pos, (struct SndFVector *)wm->frame.v.vel, 20.0f, 0.0f, 0, 0x20, 0x5A, 0);
                } else {
                    wm->wingRate = 1.0f;
                    sndAddEmitter(0, (struct SndFVector *)wm->frame.v.pos, (struct SndFVector *)wm->frame.v.vel, 20.0f, 0.0f, 0, 0x1F, 0x5A, 0);
                }
            }
            return 1;
        case 8:
            if (getNpcCurrentHealth(wm->obj) > 0) {
                u8 *heads;
                s32 headOffset;
                unregisterAndFreeNpcSlot(wm->slot4A, self);
                heads = (u8 *)gNpcCategoryHeads;
                headOffset = 0x2C;
                if (*(s32 *)((u8 *)payload) == 1) {
                    headOffset = 0x2E;
                }
                wm->slot4A = linkNpcIntoChain(*(u16 *)(headOffset + heads), self);
                unregisterAndFreeNpcSlot(wm->slot4C, self);
                headOffset = 0x12;
                if (*(s32 *)((u8 *)payload) == 1) {
                    headOffset = 0xE;
                }
                wm->slot4C = linkNpcIntoChain(*(u16 *)(headOffset + heads), self);
                if (wm->slot4E != 0xFFFF) {
                    unregisterAndFreeNpcSlot(wm->slot4E, self);
                    if (*(s32 *)(wm->rec + 0xB0) != 0) {
                        headOffset = 0x18;
                        if (*(s32 *)((u8 *)payload) == 1) {
                            headOffset = 0x1A;
                        }
                        wm->slot4E = linkNpcIntoChain(*(u16 *)(headOffset + heads), self);
                    }
                }
                setObjectDetailLevel(wm->obj, *(s32 *)((u8 *)payload));
            }
            return 1;
        }
        break;
    case 7:
        dispatchSlotAction5IfActive(self, (struct UnkSlotAction5Source *)payload);
        return 1;
    case 11:
        *(u16 *)(((u8 *)payload) + 2) = 0x27;
        break;
    }
    return 1;
}

struct UnkWingmanCtx {
    u8 pad00[0x24];
    f32 vel[3];
    void *mesh;
    u8 pad34[0x1F];
    u8 weaponMode;                        /* 0x53: effect mode of npcWingmanStateEffectShared (message 9 sub-kind 4) */
    u8 pad54[0xA];
    u8 gunIndex;
};

struct UnkWingmanOwner {
    u8 pad0[4];
    struct UnkWingmanCtx *ctx;
};

s32 npcWingmanState2(struct UnkWingmanOwner *self) {
    struct UnkWingmanCtx *ctx = self->ctx;
    char *name = NULL;
    Mat4x3 buf;

    switch (ctx->gunIndex) {
        case 0:
            name = strWingmanAttachA;
            break;
        case 1:
            name = strWingmanAttachB;
            break;
    }
    ctx->gunIndex ^= 1;
    computeAttachPointTransform(ctx->mesh, name, 0, buf[0], 0, 0);
    if (npcWingmanStateEffectShared((u8 *)ctx, buf, 0.0f, ctx->weaponMode) == 1) {
        sndAddEmitter(0, (struct SndFVector *)ctx, (struct SndFVector *)ctx->vel, 20.0f, 0.2f, 0, 2, 0x5A, 0x28);
    }
    return 0;
}

extern char strWingmanAttachA_B[];

s32 npcWingmanState3(struct UnkWingmanOwner *self) {
    struct UnkWingmanCtx *ctx = self->ctx;
    char *name = NULL;
    s32 idx = 0;
    Mat4x3 buf;

    switch (ctx->gunIndex) {
        case 0:
            name = strWingmanAttachA_B;
            break;
        case 1:
            name = strWingmanAttachA_B;
            idx = 1;
            break;
    }
    ctx->gunIndex ^= 1;
    computeAttachPointTransform(ctx->mesh, name, idx, buf[0], 0, 0);
    if (npcWingmanStateEffectShared((u8 *)ctx, buf, 0.0f, ctx->weaponMode) == 1) {
        sndAddEmitter(0, (struct SndFVector *)ctx, (struct SndFVector *)ctx->vel, 20.0f, 0.2f, 0, 2, 0x5A, 0x28);
    }
    return 0;
}

extern char strWingmanAttachAb[];

s32 npcWingmanState4(struct UnkWingmanOwner *self) {
    struct UnkWingmanCtx *ctx = self->ctx;
    Mat4x3 buf;
    u8 hit;

    computeAttachPointTransform(ctx->mesh, strWingmanAttachAb, 0, buf[0], 0, 0);
    hit = npcWingmanStateEffectShared((u8 *)ctx, buf, 0.0f, ctx->weaponMode);
    computeAttachPointTransform(ctx->mesh, strWingmanAttachAb, 1, buf[0], 0, 0);
    hit |= npcWingmanStateEffectShared((u8 *)ctx, buf, 0.0f, ctx->weaponMode);
    if (hit == 1) {
        sndAddEmitter(0, (struct SndFVector *)ctx, (struct SndFVector *)ctx->vel, 20.0f, 0.2f, 0, 2, 0x5A, 0x28);
    }
    return 0;
}

extern char strWingmanAttachC_D[];

s32 npcWingmanState5(struct UnkWingmanOwner *self) {
    struct UnkWingmanCtx *ctx = self->ctx;
    char *name = NULL;
    Mat4x3 buf;
    u8 hit;

    switch (ctx->gunIndex) {
        case 0:
            name = strWingmanAttachA_B;
            break;
        case 1:
            name = strWingmanAttachC_D;
            break;
    }
    ctx->gunIndex ^= 1;
    computeAttachPointTransform(ctx->mesh, name, 0, buf[0], 0, 0);
    hit = npcWingmanStateEffectShared((u8 *)ctx, buf, 0.0f, ctx->weaponMode);
    computeAttachPointTransform(ctx->mesh, name, 1, buf[0], 0, 0);
    hit |= npcWingmanStateEffectShared((u8 *)ctx, buf, 0.0f, ctx->weaponMode);
    if (hit == 1) {
        sndAddEmitter(0, (struct SndFVector *)ctx, (struct SndFVector *)ctx->vel, 20.0f, 0.2f, 0, 0x2F, 0x6E, 0x3C);
    }
    return 0;
}

s32 npcWingmanStateNoop(void) {
    return 1;
}

s32 npcWingmanState6(struct UnkWingmanOwner *self) {
    struct UnkWingmanCtx *ctx = self->ctx;
    char *name = NULL;
    s32 idx = 0;
    Mat4x3 buf;

    switch (ctx->gunIndex) {
        case 0:
            name = strWingmanAttachA_B;
            break;
        case 1:
            name = strWingmanAttachA_B;
            idx = 1;
            break;
    }
    ctx->gunIndex ^= 1;
    computeAttachPointTransform(ctx->mesh, name, idx, buf[0], 0, 0);
    if (npcWingmanStateEffectShared((u8 *)ctx, buf, 0.0f, ctx->weaponMode) == 1) {
        sndAddEmitter(0, (struct SndFVector *)ctx, (struct SndFVector *)ctx->vel, 20.0f, 0.2f, 0, 0x31, 0x64, 0x32);
    }
    return 0;
}

const u32 D_mission_overlay_800A7B04[] = { 0x10600001, 0x00000000, 0x8FC2001C };

extern f32 gHomingShotMaxSpeed;

s32 npcTieVariantTickEffects(void *self, s32 barrel) {
    u8 *npc = *(u8 **)((u8 *)self + 4);
    u8 texA[0x30];
    u8 texB[0x30];
    Mat4x3 mtx;
    WsMsg msg;
    u8 hit;
    u16 cue;

    // original game bug, kept to match: steerPeriod, lifetime and avoidTerrain are never set, and guidedEffectNpcHandler reads all three
    msg.id = 0;
    msg.targetSlot = getActorTargetSlot(*(struct ActorObject **)(npc + 0x38));
    msg.maxSpeed = gHomingShotMaxSpeed;
    switch (*(s16 *)(npc + 0x8A)) {
    case 0:
    case 2:
    case 3: {
        if (barrel == 0) {
            setActorGunBarrelDelay(*(struct ActorObject **)(npc + 0x38), 1.0f / 30.0f, 0);
            computeAttachPointTransform(*(void **)(npc + 0x30), "a_b", 0, (f32 *)texA, NULL, 0);
        } else {
            computeAttachPointTransform(*(void **)(npc + 0x30), "a_b", 1, (f32 *)texA, NULL, 0);
        }
        msg.turnRate = ((f32 *)(*(u8 **)(npc + 0x34) + 0xE0))[gMissionDifficulty];
        if (checkGunLineOfFire(*(struct ActorObject **)(npc + 0x38), (f32 *)texA, 0, NULL) == 1) {
            cue = triggerCueWithSlotEffect(*(struct ActorObject **)(npc + 0x38), 4, (f32 *)texA, gTieVariantShotScale, 1, 10.0f, -1.0f);
            slotDispatcherIter(cue, 0xA, (void *)&msg);
            sndAddEmitter(0, (struct SndFVector *)((union PlayerFrame *)npc)->v.pos, (struct SndFVector *)((union PlayerFrame *)npc)->v.vel, 10.0f, 0.4f, 0, 0xB, 0x6E, 0x3C);
        }
        break;
    }
    case 1: {
        /* matching trick: the lookups are written in both arms (the compiler cross-jumps the tails) */
        if (barrel == 0) {
            setActorGunBarrelDelay(*(struct ActorObject **)(npc + 0x38), 1.0f / 6.0f, 0);
            computeAttachPointTransform(*(void **)(npc + 0x30), "a_b", 0, (f32 *)texA, mtx, 0);
            computeAttachPointTransform(*(void **)(npc + 0x30), "a_b", 1, (f32 *)texB, mtx, 1);
        } else {
            computeAttachPointTransform(*(void **)(npc + 0x30), "c_d", 0, (f32 *)texA, mtx, 0);
            computeAttachPointTransform(*(void **)(npc + 0x30), "c_d", 1, (f32 *)texB, mtx, 1);
        }
        msg.turnRate = ((f32 *)(*(u8 **)(npc + 0x34) + 0xE0))[gMissionDifficulty];
        hit = checkGunLineOfFire(*(struct ActorObject **)(npc + 0x38), (f32 *)texA, 0, NULL);
        if (hit == 1) {
            cue = triggerCueWithSlotEffect(*(struct ActorObject **)(npc + 0x38), 4, (f32 *)texA, gTieVariantShotScale, hit, 10.0f, -1.0f);
            slotDispatcherIter(cue, 0xA, (void *)&msg);
            cue = triggerCueWithSlotEffect(*(struct ActorObject **)(npc + 0x38), 4, (f32 *)texB, gTieVariantShotScale, hit, 10.0f, -1.0f);
            slotDispatcherIter(cue, 0xA, (void *)&msg);
            sndAddEmitter(0, (struct SndFVector *)((union PlayerFrame *)npc)->v.pos, (struct SndFVector *)((union PlayerFrame *)npc)->v.vel, 10.0f, 0.4f, 0, 0xB, 0x6E, 0x3C);
        }
        break;
    }
    case 4: {
        if (barrel == 0) {
            setActorGunBarrelDelay(*(struct ActorObject **)(npc + 0x38), 1.0f / 15.0f, 0);
            computeAttachPointTransform(*(void **)(npc + 0x30), "a_b", 0, (f32 *)texA, NULL, 0);
        } else {
            computeAttachPointTransform(*(void **)(npc + 0x30), "a_b", 1, (f32 *)texA, NULL, 0);
        }
        if (checkGunLineOfFire(*(struct ActorObject **)(npc + 0x38), (f32 *)texA, 0, NULL) == 1) {
            triggerCueWithSlotEffect(*(struct ActorObject **)(npc + 0x38), 0, (f32 *)texA, gTieVariantShotScale, 1, 10.0f, -1.0f);
            sndAddEmitter(0, (struct SndFVector *)((union PlayerFrame *)npc)->v.pos, (struct SndFVector *)((union PlayerFrame *)npc)->v.vel, 15.0f, 0.2f, 0, 0x31, 0x6E, 0x3C);
        }
        break;
    }
    }
    return 0;
}

typedef struct {
    f32 x;
    f32 y;
    f32 z;
} TieVec3;


void npcTieVariantUpdateCrash(u8 *tie, f32 dt) {
    f32 q[4];
    TieVec3 v;
    f32 ground;
    u8 nextState;

    if (tie[0x87] != 2) {
        return;
    }
    *(f32 *)(tie + 0) += *(f32 *)(tie + 0x24) * dt;
    *(f32 *)(tie + 4) += *(f32 *)(tie + 0x28) * dt;
    *(f32 *)(tie + 8) += *(f32 *)(tie + 0x2C) * dt;
    if (spawnNpcAnchoredEffectSlot(*(struct UnkType1Actor **)(tie + 0x38), dt, 100) == 1) {
        tie[0x87] = 3;
    }
    *(f32 *)(tie + 0x28) += dt * 2.2f;
    ground = sampleTerrainHeightAtWorldXz(*(f32 *)(tie + 0), *(f32 *)(tie + 8), D_main_bss_80138058, 0);
    if (ground < *(f32 *)(tie + 4)) {
        *(f32 *)(tie + 4) = ground;
        if (isTerrainCellBlockedAtWorldXz(*(f32 *)(tie + 0), *(f32 *)(tie + 8), D_main_bss_80138058) == 0) {
            nextState = 3;
        } else {
            nextState = 4;
        }
        tie[0x87] = nextState;
    }
    quatFromAxisAngle(q, (f32 *)(tie + 0x98), -*(f32 *)(tie + 0xA4));
    rotateVec3ByQuat(q, ((union PlayerFrame *)tie)->v.fwd, (f32 *)&v);
    *(TieVec3 *)(tie + 0xC) = v;
    rotateVec3ByQuat(q, ((union PlayerFrame *)tie)->v.up, (f32 *)&v);
    *(TieVec3 *)(tie + 0x18) = v;
    *(u16 *)(tie + 0x84) += (u32)(dt * 2497.561f);
    if (*(u16 *)(tie + 0x84) >= 0x4000) {
        *(u16 *)(tie + 0x84) = 0x3FFF;
    }
}


typedef struct {
    u16 kind;
    u8 pad[0x16];
    f32 val;
} TieSlotMsg;

void npcTieVariantTickAttachmentEffect(u8 *tie, f32 dt) {
    Mat4x3 tex;
    TieSlotMsg msg;
    f32 zero;
    f32 savedIntensity;
    s32 cue;
    s32 *dropCount;
    s32 *dropCounts;

    if (validateActorTargetLOS(*(struct ActorObject **)(tie + 0x38)) == 1) {
        tickActorGun(*(struct ActorObject **)(tie + 0x38), dt, 0.0f, 0);
    }
    if (tie[0xBA] != 0) {
        f32 timer = *(f32 *)(tie + 0xA8) - dt;
        zero = 0.0f; /* matching artifact: zero kept in a local */
        *(f32 *)(tie + 0xA8) = timer;
        if (timer <= zero) {
            /* separate dropCounts pointer and index-first addition are needed for the match */
            dropCounts = (s32 *)(*(u8 **)(tie + 0x34) + 0xE4);
            dropCount = (s32 *)(gMissionDifficulty * 4 + (s32)dropCounts);
            if (*dropCount > 0) {
                (*dropCount)--;
                *(f32 *)(tie + 0xA8) = *(f32 *)(tie + 0xAC);
                computeAttachPointTransform(*(void **)(tie + 0x30), "c", 0, tex[0], 0, 0);
                if (tie[0xBB] == 1) {
                    tex[3][0] = zero;
                    tex[3][1] = 4.0f;
                    tex[3][2] = zero;
                } else {
                    tex[3][0] = *(f32 *)(tie + 0x24);
                    tex[3][1] = *(f32 *)(tie + 0x28) + 4.0f;
                    tex[3][2] = *(f32 *)(tie + 0x2C);
                }
                savedIntensity = getEffectIntensity(*(struct ActorObject **)(tie + 0x38));
                setEffectIntensity((struct ActorObject *)*(s32 *)(tie + 0x38), *(f32 *)(tie + 0xB0));
                cue = triggerCueWithSlotEffect(*(struct ActorObject **)(tie + 0x38), 9, tex[0], 0, 0, 0, -1.0f);
                setEffectIntensity((struct ActorObject *)*(s32 *)(tie + 0x38), savedIntensity);
                msg.kind = 6;
                msg.val = *(f32 *)(tie + 0xB4);
                slotDispatcherIter(cue, 0xA, &msg);
                sndAddEmitter(0, (struct SndFVector *)((union PlayerFrame *)tie)->v.pos, (struct SndFVector *)((union PlayerFrame *)tie)->v.vel, 14.0f, 0.8f, 0, 0x30, 0x6E, 0x3C);
                if (--*(s16 *)(tie + 0xB8) > 0) {
                    return;
                }
            }
            tie[0xBA] = 0;
        }
    }
}


#define TF(o) (*(f32 *)(tie + (o)))

void npcTieVariantHandleDestruction(u8 *tie, u16 projectileSlot, u16 shooterSlot, s32 damageType) {
    f32 dir[4];
    f32 pos[4];
    s32 mode = 1;
    s32 n;

    if (damageType == 0 && (u16)shooterSlot == (u16)getPlayerNpcSlot(0)) {
        f32 *rec = getPlayerPosition(0);
        dir[0] = rec[0] - TF(0);
        dir[1] = rec[1] - TF(4);
        dir[2] = rec[2] - TF(8);
        if (vec3Length(dir) < 3.0f) {
            u8 *p = getNpcFrame((u16)projectileSlot);
            if (vec3Dot((f32 *)(p + 0xC), ((union PlayerFrame *)tie)->v.fwd) < -0.9396926f) {
                mode = 0;
            }
        }
    }
    if (damageType == 12) {
        mode = 2;
    }
    switch (mode) {
    case 0:
        spawnExplosionSprite(((union PlayerFrame *)tie)->v.pos, TF(0x8C) * 4.0f);
        buildRandomCameraFacingOrientation(NULL, dir, 0.0f, 0, 5, 1);
        spawnOrientedNpc(1, ((union PlayerFrame *)tie)->v.pos, dir, 0, 0.1f, 0.7f, 0.15f, 1.0f);
        tie[0x87] = 5;
        if (rand() & 1) {
            n = (s16)((s16)rand() % 2) + 3;
            /* matching trick: mode (known 0 here) doubles as the loop counter */
            for (mode = 0; mode < n; mode++) {
                f32 speed, size;
                randomDirectionInCone(pos, dir, TF(0x8C) * 0.5f, 0x87, 0, 0);
                pos[0] += TF(0);
                pos[1] += TF(4);
                pos[2] += TF(8);
                scaleVec3ByRandomRange(dir, 3.0f, 4.0f);
                speed = fabsfAsm(((f32)(rand() & 0x7F) - 64.0f) / 12.8f) + 16.0f;
                size = fabsfAsm(((f32)(rand() & 0x7F) - 64.0f) / 106.666664f) + 0.9f;
                spawnDebris1Npc(pos, dir, speed, size, fabsfAsm(((f32)(rand() & 0x7F) - 64.0f) / 213.33333f) + 0.3f);
            }
        }
        break;
    case 1:
        tie[0x87] = 2;
        tie[0xBC] = mode;
        switch ((s16)((s16)rand() % 3)) {
        case 0:
            spawnDestructionEffectBurst(((union PlayerFrame *)tie)->v.pos, *(u16 *)(*(u8 **)(tie + 0x38) + 0x198), 2.0f, 0.7f, 1.2f, 1.5f);
            break;
        case 1:
            spawnDebrisSmokeEmitter(*(u16 *)(*(u8 **)(tie + 0x38) + 0x198), ((union PlayerFrame *)tie)->v.pos, 0.6f, 20.0f, 3.0f);
            break;
        case 2:
            spawnDirectionalDebrisBurst(((union PlayerFrame *)tie)->v.pos, *(u16 *)(*(u8 **)(tie + 0x38) + 0x198), 1.0f, 0.5f, 0.0f, 5.0f);
            break;
        }
        break;
    case 2: /* matching trick: explicit case 2 next to default shapes the dispatch */
    default:
        tie[0x87] = 2;
        tie[0xBC] = 1;
        break;
    }
    do {
        TF(0x98) = ((f32)(rand() & 0x7F) - 64.0f) * 0.015625f;
        TF(0x9C) = ((f32)(rand() & 0x7F) - 64.0f) * 0.015625f;
        TF(0xA0) = ((f32)(rand() & 0x7F) - 64.0f) * 0.015625f;
    } while (vec3Length((f32 *)(tie + 0x98)) == 0.0f);
    normalize_vector((f32 *)(tie + 0x98));
    TF(0xA4) = fabsfAsm(((f32)(rand() & 0x7F) - 64.0f) / 6.4f) + 8.0f;
    if (*(s16 *)(tie + 0x8A) != 4 && tie[0x86] != 0) {
        sndAddEmitter(0, (struct SndFVector *)((union PlayerFrame *)tie)->v.pos, (struct SndFVector *)((union PlayerFrame *)tie)->v.vel, 24.0f, 0.8f, 0, 1, 0x7F, 0x50);
        sndFXVolume(sndEmitterVoiceID((struct SndEmitterVoiceView *)(tie + 0x40)), 0x7F);
    }
}

typedef struct {
    f32 v[3];
} TvVec;

typedef struct {
    u16 projectileSlot, shooterSlot;
    u16 damageType, damage;
    f32 unk08;
} TvMsg;

typedef struct {
    union PlayerFrame frame;              /* 0x00: pos, fwd, up, vel */
    struct MeshInstance *mesh;
    u8 *def;
    void *obj;
    struct CraftShadow *ctx;
    struct SndEmitter audio;
    u16 pitchBend;
    u8 audioOn;
    u8 state;
    u16 pad88;
    s16 kind;
    f32 radius;
    u16 slot90;
    u16 slot92;
    u16 slot94;
    u16 slot96;
    u8 pad98[0x10];                       /* 0x98: crash spin axis and speed (raw offsets) */
    /* Message 9 sub-kind 0 (tie_bomber only) starts a run of cue-type-9 drops from attach point "c",
       counted down in npcTieVariantTickAttachmentEffect. */
    s32 dropTimer;
    f32 dropInterval;
    f32 dropIntensity;
    f32 dropCueValue;
    s16 dropsLeft;
    u8 dropActive;
    u8 dropFixedVelocity;
    u8 crashDebris;
    s8 outCount;
} TvObj;

extern u8 gCinematicActive;
void npcTieVariantResetState(struct NpcContext *, void *, struct UnkObjectSpawnData *);

s32 npcTieVariantUpdate(struct NpcContext *self, s32 action, void *payload) {
    s32 act = action;
    TvObj *tie = self->ctx;
    union {
        TvVec v;
        TvMsg m;
    } scratch;
    f32 debrisVel[4];
    f32 sparkPos[4];
    f32 sparkVel[4];
    f32 dt;
    s32 i;
    s32 n;

    switch ((u16)act) {
    case 1:
    case 8:
        {
        u8 *rec = ((u8 *)payload);
        u8 *src = ((u8 *)payload);
        char *name;
        s16 kind;
        if (*(u16 *)(((u8 *)self) + 0x14) & 0x20) {
            rec = *(u8 **)(((u8 *)payload) + 0xC);
            tie->def = rec;
        } else {
            tie->def = ((u8 *)payload);
        }
        switch (*(u16 *)rec) {
        case 0x13:
            kind = 2;
            tie->mesh = instantiateHobObjectByName("tie_bomber");
            break;
        case 0x12:
            kind = 1;
            tie->mesh = instantiateHobObjectByName("tie_inter");
            break;
        case 0x29:
            kind = 3;
            tie->mesh = instantiateHobObjectByName("tie_d");
            break;
        case 0x43:
            kind = 4;
            tie->mesh = instantiateHobObjectByName("v_tcc_hi");
            break;
        case 0xC:
        default:
            kind = 0;
            tie->mesh = instantiateHobObjectByName("tie_fighter");
            break;
        }
        *(u8 **)((u8 *)tie->mesh + 4) = (u8 *)gTieVariantLodDistances;
        if ((u16)act == 1) {
            tie->frame.v.pos[0] = *(f32 *)(rec + 0x10);
            tie->frame.v.pos[1] = *(f32 *)(rec + 0x14);
            tie->frame.v.pos[2] = *(f32 *)(rec + 0x18);
            name = (char *)(*(s32 *)(rec + 0x8C) + (s32)rec);
        } else if (*(u8 *)(*(u8 **)(src + 4) + 2) == 3) {
            *(TvVec *)tie = **(TvVec **)(src + 8);
            name = *(char **)src;
        } else {
            name = (char *)(*(s32 *)(rec + 0x8C) + (s32)rec);
            if (name != NULL && *name == '+') {
                *(TvVec *)tie = **(TvVec **)(src + 8);
            } else {
                name = "-";
                tie->frame.v.pos[0] = 0.0f;
                tie->frame.v.pos[1] = 0.0f;
                tie->frame.v.pos[2] = 0.0f;
            }
        }
        setFrameFromEulerAngles((f32 (*)[3])tie, *(f32 *)(rec + 0x1C), *(f32 *)(rec + 0x20), *(f32 *)(rec + 0x24));
        tie->frame.v.vel[0] = tie->frame.v.vel[1] = tie->frame.v.vel[2] = 0.0001f;
        buildMat34FromFrameScaled3((f32 (*)[3])((u8 *)tie->mesh + 0x28), tie->frame.m, (f32 *)(rec + 0x28));
        *(TvObj **)(((u8 *)self) + 8) = tie;
        *(struct MeshInstance **)(((u8 *)self) + 0xC) = tie->mesh;
        {
            u8 *heads = (u8 *)gNpcCategoryHeads;
            s32 headOffset;
            tie->slot90 = linkNpcIntoChain(*(u16 *)(heads + 0x1C), self);
            headOffset = 0x2C;
            if (*(s32 *)(rec + 0xB4) == 1) {
                headOffset = 0x2E;
            }
            tie->slot92 = linkNpcIntoChain(*(u16 *)(headOffset + heads), self);
            headOffset = 0;
            if (*(s32 *)(rec + 0xB4) == 1) {
                headOffset = 0xA;
            }
            tie->slot94 = linkNpcIntoChain(*(u16 *)(headOffset + heads), self);
            if (*(s32 *)(rec + 0xB8) != 0) {
                headOffset = 0x18;
                if (*(s32 *)(rec + 0xB4) == 1) {
                    headOffset = 0x1A;
                }
                tie->slot96 = linkNpcIntoChain(*(u16 *)(headOffset + heads), self);
            } else {
                tie->slot96 = 0xFFFF;
            }
        }
        createAndInitObject((struct ActorObject **)&tie->obj, 0, self, npcTieVariantResetState, (u16)act != 1 ? (struct UnkObjectSpawnData *)src : 0);
        tie->kind = kind;
        tie->audioOn = 0;
        if (*name == '+') {
            u8 *d = tie->def;
            initActorAsType4((struct UnkType1Actor *)tie->obj, name + 1, ((f32 *)(d + 0x90))[gMissionDifficulty], *(f32 *)(d + 0xB0), *(s32 *)(d + 0xAC));
            {
                u8 *d2 = tie->def;
                u16 flags = (*(s32 *)(d2 + 0xA4) != 0) << 6;
                if (*(s32 *)(d2 + 0xA8) != 0) {
                    flags |= 0x80;
                }
                updateActorFlags(tie->obj, flags, flags ^ 0xFFFF);
            }
            if (kind == 4) {
                goto snd4;
            }
            tie->audioOn = 1;
            tie->pitchBend = 0x2000;
            sndAddEmitterEx(&tie->audio, (struct SndFVector *)tie->frame.v.pos, (struct SndFVector *)tie->frame.v.vel, 21.0f, 0.6f, 0xF, 7, 1, 0x7F, 0x28);
        } else if (*name != '-') {
            struct UnkType1Src *item = getLevelDatItemByName(name);
            u8 *d = tie->def;
            initActorAsType1((struct UnkType1Actor *)tie->obj, item, ((f32 *)(d + 0x90))[gMissionDifficulty], *(f32 *)(d + 0xA0), *(f32 *)(d + 0x98), *(f32 *)(tie->def + 0x9C), 2.0f);
            setType1ActorWobble((struct UnkType1Actor *)tie->obj, *(f32 *)(tie->def + 0x94), 2.0f, 10.0f);
            if (kind != 4) {
                tie->audioOn = 1;
                tie->pitchBend = 0x2000;
                sndAddEmitterEx(&tie->audio, (struct SndFVector *)tie->frame.v.pos, (struct SndFVector *)tie->frame.v.vel, 21.0f, 0.6f, 0xF, 7, 1, 0x7F, 0x28);
            } else {
            snd4:
                tie->audioOn = 1;
                tie->pitchBend = 0x2000;
                sndAddEmitterEx(&tie->audio, (struct SndFVector *)tie->frame.v.pos, (struct SndFVector *)tie->frame.v.vel, 12.0f, 0.6f, 0xF, 0x51, 1, 0x7F, 0x3C);
            }
        }
        switch (tie->kind) {
        case 1:
            tie->ctx = allocateCraftShadow(0.22f, 0.35f, 9);
            break;
        case 2:
            tie->ctx = allocateCraftShadow(0.35f, 0.23f, 0xD);
            break;
        case 3:
            tie->ctx = allocateCraftShadow(0.22f, 0.35f, 9);
            break;
        case 4:
            tie->ctx = 0;
            break;
        case 0:
        default:
            tie->ctx = allocateCraftShadow(0.24f, 0.24f, 9);
            break;
        }
        if (tie->ctx != 0) {
            *(f32 *)((u8 *)tie->ctx + 0x14) = 7.0f;
            *(f32 *)((u8 *)tie->ctx + 0x10) = 1.0f;
        }
        tie->outCount = 0;
        tie->radius = *(f32 *)(*(u8 **)tie->mesh + 0x44) * *(f32 *)(tie->def + 0x28);
        }
        break;
    case 2:
        initActorRenderDescriptorIfUninit(tie->obj, getNpcCurrentHealth(tie->obj) < 1, (struct UnkActorRenderDesc *)tie->def, 0, (struct ObjectiveCallArgs *)(tie->def + 0x70));
        if (tie->audioOn != 0) {
            sndRemoveEmitter(&tie->audio);
        }
        if (tie->ctx != 0) {
            rs_free((void *)tie->ctx);
        }
        clearPendingAndDestroyChildNpc(&tie->obj);
        releaseMeshInstance(tie->mesh);
        return 1;
    case 3:
        dt = *(f32 *)((u8 *)payload);
        checkDatTriggerZoneCrossings((struct MovingPoint *)&tie->frame, dt, (u16 *)(tie->def + 0x34));
        switch (tie->state) {
        case 0:
            tie->state = 1;
        case 1:
            dispatchEffectByActorType(tie->obj, dt);
            updateActorTargetSelection(tie->obj, *(s32 *)(tie->def + 0xBC), 6, dt);
            npcTieVariantTickAttachmentEffect((u8 *)tie, dt);
            break;
        case 2:
            npcTieVariantUpdateCrash((u8 *)tie, dt);
            break;
        case 3:
            if (tie->crashDebris != 0) {
                s32 debrisCount = (s16)((s16)rand() % 2) + 3;
                for (i = 0; i < debrisCount; i++) {
                    f32 speed, size;
                    randomDirectionInCone(scratch.v.v, debrisVel, tie->radius * 0.5f, 0x5A, 0, 0);
                    scratch.v.v[0] += tie->frame.v.pos[0];
                    scratch.v.v[1] += tie->frame.v.pos[1];
                    scratch.v.v[2] += tie->frame.v.pos[2];
                    scaleVec3ByRandomRange(debrisVel, 3.0f, 4.0f);
                    speed = fabsfAsm(((f32)((s16)rand() & 0x7F) - 64.0f) / 12.8f) + 27.0f;
                    size = fabsfAsm(((f32)((s16)rand() & 0x7F) - 64.0f) / 160.0f) + 0.5f;
                    spawnDebris1Npc(&scratch, debrisVel, speed, size, fabsfAsm(((f32)((s16)rand() & 0x7F) - 64.0f) / 213.33333f) + 0.2f);
                }
            }
            spawnOrientedEffectIfBudgetOk((struct UnkVec3 *)tie->frame.v.pos, 0, 0, 1.0f, 1.0f);
            spawnExplosionSprite(tie->frame.v.pos, tie->radius * 4.0f);
            spawnTerrainPointLight(tie->frame.v.pos);
            sndAddEmitter(0, (struct SndFVector *)tie->frame.v.pos, (struct SndFVector *)tie->frame.v.vel, 24.0f, 0.8f, 0, 0x21, 0x7F, 0x50);
        case 5:
        destroy:
            destroyNpcSlotByIndex(*(u16 *)(((u8 *)self) + 0x16));
            return 1;
        case 4:
            n = (s16)((s16)rand() % 3) + 5;
            for (i = 0; i < n; i++) {
                f32 speed, size;
                randomDirectionInCone(sparkPos, sparkVel, tie->radius * 0.5f, 0x50, 0, 0);
                sparkPos[0] += tie->frame.v.pos[0];
                sparkPos[1] += tie->frame.v.pos[1];
                sparkPos[2] += tie->frame.v.pos[2];
                scaleVec3ByRandomRange(sparkVel, 1.5f, 3.5f);
                speed = fabsfAsm(((f32)((s16)rand() & 0x7F) - 64.0f) / 12.8f) + 12.0f;
                size = fabsfAsm(((f32)((s16)rand() & 0x7F) - 64.0f) * 0.015625f) + 1.0f;
                spawnDebris1Npc(sparkPos, sparkVel, speed, size, fabsfAsm(((f32)((s16)rand() & 0x7F) - 64.0f) / 213.33333f) + 0.3f);
                spawnCameraConeSparkBurst(sparkPos, 0.1f, 0.4f);
            }
            spawnWaterSprayDebrisAndBurst(tie->frame.v.pos, 0.2f, 2.0f, 2.0f, 4.0f, 1.0f);
            spawnTerrainPointLight(tie->frame.v.pos);
            sndAddEmitter(0, (struct SndFVector *)tie->frame.v.pos, (struct SndFVector *)tie->frame.v.vel, 20.0f, 0.8f, 0, 0x73, 0x7F, 0x50);
            destroyNpcSlotByIndex(*(u16 *)(((u8 *)self) + 0x16));
            return 1;
        }
        if (*(s32 *)(tie->def + 0x88) == 0 || isNpcWithinActiveReferenceRange(tie->frame.v.pos) != 0) {
            tie->outCount = 0;
        } else if (++tie->outCount >= 0x15) {
            goto destroy;
        }
        destroyObjectOwnedNpcSlot(tie->obj);
        return 1;
    case 7:
        dispatchSlotAction5IfActive(self, (struct UnkSlotAction5Source *)payload);
        return 1;
    case 4:
        if (tie->state == 2) {
            buildMat34FromFrame((f32 (*)[3])((u8 *)tie->mesh + 0x28), tie->frame.m, *(f32 *)(tie->def + 0x28));
            if (tie->audioOn != 0) {
                struct SndEmitter *au = &tie->audio;

                sndUpdateEmitter(au, (struct SndFVector *)tie->frame.v.pos, (struct SndFVector *)tie->frame.v.vel, 0x7F);
                sndFXPitchBend(sndEmitterVoiceID((struct SndEmitterVoiceView *)au), tie->pitchBend);
            }
        } else if (tie->state != 3) {
            buildMat34FromFrame((f32 (*)[3])((u8 *)tie->mesh + 0x28), tie->frame.m, *(f32 *)(tie->def + 0x28));
            if (tie->audioOn != 0) {
                sndUpdateEmitter(&tie->audio, (struct SndFVector *)tie->frame.v.pos, (struct SndFVector *)tie->frame.v.vel, 0x7F);
            }
        }
        submitMeshInstanceIfVisible(((struct NpcRenderMsg *)payload)->ctx, tie->mesh, tie->frame.v.pos, tie->radius);
        if (tie->ctx != 0) {
            updateCraftShadow(((struct NpcRenderMsg *)payload)->path, ((struct NpcRenderMsg *)payload)->ctx, (struct BankingBasis *)&tie->frame, tie->ctx);
        }
        return 1;
    case 6:
        if (*(u16 *)((u8 *)payload) != 0xFFFF) {
            u8 *p = getNpcFrame(*(u16 *)((u8 *)payload));
            f32 len;
            scratch.v.v[0] = tie->frame.v.pos[0] - *(f32 *)(p + 0);
            scratch.v.v[1] = tie->frame.v.pos[1] - *(f32 *)(p + 4);
            scratch.v.v[2] = tie->frame.v.pos[2] - *(f32 *)(p + 8);
            len = vec3Length(scratch.v.v);
            if (len > 0.0f) {
                scratch.v.v[0] = scratch.v.v[0] / len * 0.5f;
                scratch.v.v[1] = scratch.v.v[1] / len * 0.5f;
                scratch.v.v[2] = scratch.v.v[2] / len * 0.5f;
                syncType1ActorFrameToAnchorIfZeroGate(tie->obj, scratch.v.v);
            }
        }
        return 1;
    case 5:
        {
        u8 *hitMsg = ((u8 *)payload);
        if (getNpcCurrentHealth(tie->obj) > 0) {
            spawnNpcHitImpactEffects(payload);
            if (tie->kind != 4) {
                sndAddEmitter(0, (struct SndFVector *)tie->frame.v.pos, (struct SndFVector *)tie->frame.v.vel, 24.0f, 0.5f, 0, 0x2A, 0x7D, 0x5A);
            } else {
                sndAddEmitter(0, (struct SndFVector *)tie->frame.v.pos, (struct SndFVector *)tie->frame.v.vel, 12.0f, 0.5f, 0, 0x2A, 0x6E, 0x50);
            }
            if (getObjectDetailLevel(tie->obj) == 1 && gCinematicActive == 0) {
                func_mission_overlay_800EFD6C(0x1F4);
            }
            if (dealDamageToNpc(tie->obj, *(u16 *)(hitMsg + 6)) <= 0) {
                unregisterAndFreeNpcSlot(tie->slot90, self);
                unregisterAndFreeNpcSlot(tie->slot92, self);
                unregisterAndFreeNpcSlot(tie->slot94, self);
                if (tie->slot96 != 0xFFFF) {
                    unregisterAndFreeNpcSlot(tie->slot96, self);
                }
                linkNpcIntoChain(gNpcCategoryHeads[10], self);
                npcTieVariantHandleDestruction((u8 *)tie, *(u16 *)hitMsg, *(u16 *)(hitMsg + 2), *(u16 *)(hitMsg + 4));
                {
                    u8 *r = tie->def;
                    datItemSetObjectiveBooleanCount(*(s32 *)(r + 0x78), *(s32 *)(r + 0x7C), *(s32 *)(r + 0x70), *(s32 *)(r + 0x74), *(s32 *)(r + 0x80), *(s32 *)(tie->def + 0x84));
                }
                tallyMidDetailObject(self);
                setObjectFlagBit4((struct NpcContext *)self);
            }
        }
        if (*(u16 *)hitMsg != 0xFFFF) {
            destroyNpcSlotByIndex(*(u16 *)hitMsg);
        }
        return 1;
        }
    case 9:
        {
        u8 *setMsg = ((u8 *)payload);
        switch (setMsg[0x18]) {
        case 0:
            if (*(s32 *)setMsg == 0 && tie->kind == 2) {
                tie->dropActive = 1;
                if (*(f32 *)(setMsg + 0xC) == 0.0f) {
                    tie->dropFixedVelocity = 1;
                } else {
                    tie->dropFixedVelocity = 0;
                }
                tie->dropTimer = 0;
                tie->dropInterval = *(f32 *)(setMsg + 8);
                tie->dropsLeft = *(f32 *)(setMsg + 4);
                tie->dropIntensity = *(f32 *)(setMsg + 0x10);
                tie->dropCueValue = *(f32 *)(setMsg + 0x14);
            }
            break;
        case 6:
            scratch.m.projectileSlot = *(u16 *)setMsg;
            scratch.m.shooterSlot = 0xFFFF;
            scratch.m.damageType = 7;
            scratch.m.damage = *(u16 *)(setMsg + 2);
            scratch.m.unk08 = 0.0f;
            slotDispatcherIter(*(u16 *)(((u8 *)self) + 0x16), 5, &scratch);
            return 1;
        case 7:
            setMsg = *(u8 **)setMsg;
            if (*setMsg == '+') {
                f32 value = getActorSpeed(tie->obj);
                u8 *d = tie->def;
                initActorAsType4((struct UnkType1Actor *)tie->obj, (char *)setMsg + 1, value, *(f32 *)(d + 0xB0), *(s32 *)(d + 0xAC));
                {
                    u8 *d2 = tie->def;
                    u16 flags = (*(s32 *)(d2 + 0xA4) != 0) << 6;
                    if (*(s32 *)(d2 + 0xA8) != 0) {
                        flags |= 0x80;
                    }
                    updateActorFlags(tie->obj, flags, flags ^ 0xFFFF);
                }
            }
            return 1;
        case 8:
            if (getNpcCurrentHealth(tie->obj) > 0) {
                u8 *heads;
                s32 headOffset;
                unregisterAndFreeNpcSlot(tie->slot92, self);
                heads = (u8 *)gNpcCategoryHeads;
                headOffset = 0x2C;
                if (*(s32 *)setMsg == 1) {
                    headOffset = 0x2E;
                }
                tie->slot92 = linkNpcIntoChain(*(u16 *)(headOffset + heads), self);
                unregisterAndFreeNpcSlot(tie->slot94, self);
                headOffset = 0x12;
                if (*(s32 *)setMsg == 1) {
                    headOffset = 0xE;
                }
                tie->slot94 = linkNpcIntoChain(*(u16 *)(headOffset + heads), self);
                if (tie->slot96 != 0xFFFF) {
                    unregisterAndFreeNpcSlot(tie->slot96, self);
                    if (*(s32 *)(tie->def + 0xB8) != 0) {
                        headOffset = 0x18;
                        if (*(s32 *)setMsg == 1) {
                            headOffset = 0x1A;
                        }
                        tie->slot96 = linkNpcIntoChain(*(u16 *)(headOffset + heads), self);
                    }
                }
                setObjectDetailLevel(tie->obj, *(s32 *)setMsg);
            }
            break;
        }
        }
        break;
    }
    return 1;
}

s32 npcTieVariantTickEffects(void *, s32);

void npcTieVariantResetState(struct NpcContext *self, void *unused1 UNUSED, struct UnkObjectSpawnData *unused2 UNUSED) {
    void *arg0 = self;
    u8 *npc = *(u8 **)((u8 *)arg0 + 4);
    u8 *def = *(u8 **)(npc + 0x34);

    npc[0x87] = 0;
    npc[0xBA] = 0;
    *(s16 *)(npc + 0x88) = 0;
    setNpcHealth(*(struct ActorObject **)(npc + 0x38), (s32 *)(*(u8 **)(npc + 0x34) + 0x6C), *(struct UnkNpcHealthStats **)(npc + 0x34));
    initActorTargeting((struct ActorObject *)*(s32 *)(npc + 0x38), ((f32 *)(def + 0xC0))[gMissionDifficulty], ((f32 *)(def + 0xC4))[gMissionDifficulty], ((f32 *)(def + 0xC8))[gMissionDifficulty], ((f32 *)(def + 0xCC))[gMissionDifficulty]);
    setObjectDetailLevel(*(struct ActorObject **)(npc + 0x38), *(s32 *)(*(u8 **)(npc + 0x34) + 0xB4));
    initActorGun(*(struct ActorObject **)(npc + 0x38), *(f32 *)(def + 0xD0), *(f32 *)(def + 0xD4), *(f32 *)(def + 0xD8), *(f32 *)(def + 0xDC), npcTieVariantTickEffects, 0, 10.0f, 15.0f, 0);
}

const u32 D_mission_overlay_800A7D04[] = { 0x8FC2001C, 0x3C018005, 0xC420FE44 };
