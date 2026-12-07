#include "common.h"
#include "main/npc_cues_emitters.h"
#include "main/matrix_frame_math.h"
#include "main/192E0.h"
#include "level_objectives.h"
#include "mission_overlay/mission_flow.h"
#include "main/bss_80130B10.h"
#include "PR/ultratypes.h"
#include "main/main_heap.h"
#include "mission_overlay/npc_actor_helpers.h"
#include "mission_overlay/scripted_actor_effects.h"
#include "main/bss_80139020.h"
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
extern f32 D_mission_overlay_8010A910[];
s32 npcWingmanState0(void *);
s32 npcWingmanState1(void *, s32);
s32 npcWingmanStateNoop(void);

void npcWingmanResetState(struct D_80130BB8_type *self, void *unused1, struct UnkObjectSpawnData *unused2) {
    void *arg0 = self;
    u8 *npc = *(u8 **)((u8 *)arg0 + 4);
    u8 *def = *(u8 **)(npc + 0x34);

    rs_memset(npc + 0x68, 0, 0x30);
    if (setNpcHealth(*(struct UnkNpcHealth **)(npc + 0x38), def + 0x6C, def) > 0) {
        initActorMotionParams((struct UnkActorMotion *)*(s32 *)(npc + 0x38), ((f32 *)(def + 0xC0))[gMissionDifficulty], ((f32 *)(def + 0xC4))[gMissionDifficulty], ((f32 *)(def + 0xC8))[gMissionDifficulty], ((f32 *)(def + 0xCC))[gMissionDifficulty]);
        setObjectDetailLevel(*(struct UnkNpcDetail **)(npc + 0x38), *(s32 *)(def + 0xAC));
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


void func_mission_overlay_800D7974(u8 *arg0) {
    u8 *def = *(u8 **)(arg0 + 0x34);
    void *fn;

    arg0[0x5E] = 0;
    arg0[0x5F] = 0;
    switch (arg0[0x5D]) {
        case 0:
            fn = npcWingmanState0;
            break;
        case 1:
            fn = npcWingmanState1;
            break;
        case 2:
            fn = npcWingmanState2;
            break;
        case 3:
            fn = npcWingmanState3;
            break;
        case 4:
            fn = npcWingmanState4;
            break;
        case 5:
            fn = npcWingmanState5;
            break;
        case 6:
            fn = npcWingmanStateNoop;
            break;
        case 7:
            fn = npcWingmanState6;
            break;
        default:
            return;
    }
    initObjectAnimSubstruct((u8 *)*(s32 *)(arg0 + 0x38), *(f32 *)(def + 0xD0), *(f32 *)(def + 0xD4), *(f32 *)(def + 0xD8), *(f32 *)(def + 0xDC), fn, 0, D_mission_overlay_8010A910[arg0[0x5D]], 15.0f, 0);
}

extern f32 D_mission_overlay_8010A8B0[][3];

typedef struct {
    u16 a;
    u16 type;
    s32 w4;
    f32 f8, fC, f10;
    u8 b14;
    u8 pad15[0xB];
} WsMsg;

u8 npcWingmanStateEffectShared(u8 *npc, u8 *buf, f32 unused, s32 mode) {
    WsMsg msg;
    f32 t;
    u8 hit = 0;
    f32 v = ((f32 *)(*(u8 **)(npc + 0x34) + 0xE0))[gMissionDifficulty];

    if (v != 0.0f) {
        resolveNpcAttachmentPos(*(void **)(npc + 0x38), (void *)buf, D_mission_overlay_8010A910[npc[0x5D]], v);
    }
    if (tickProgressChannel(*(struct UnkProgressOwner **)(npc + 0x38), (f32 *)buf, 0, &t) == 1) {
        hit = 1;
        switch (mode) {
        case 0:
        case 1:
        default:
            triggerCueWithSlotEffect(*(struct UnkNpcRenderSource **)(npc + 0x38), mode == 1 ? 0xC : 0, (f32 *)buf, D_mission_overlay_8010A8B0[npc[0x5D]], 1, D_mission_overlay_8010A910[npc[0x5D]], t);
            return hit;
        case 2:
            triggerCueWithSlotEffect(*(struct UnkNpcRenderSource **)(npc + 0x38), 0xA, (f32 *)buf, NULL, 0, 6.0f, t);
            break;
        case 3:
            msg.a = 0;
            msg.type = getObjectNpcTypeId(*(struct UnkObjectNpcOwner **)(npc + 0x38));
            msg.w4 = 0;
            msg.b14 = 0;
            msg.f8 = 10.0f;
            msg.fC = 6.0f;
            msg.f10 = -1.0f;
            {
                u16 h = triggerCueWithSlotEffect(*(struct UnkNpcRenderSource **)(npc + 0x38), 0xA, (f32 *)buf, NULL, 1, 6.0f, 0.0f);
                if (h != 0xFFFF) {
                    slotDispatcherIter(h, 0xA, (void *)&msg);
                }
            }
            break;
        case 4:
            triggerCueWithSlotEffect(*(struct UnkNpcRenderSource **)(npc + 0x38), 8, (f32 *)buf, NULL, 0, 0.0f, 0.0f);
            play3DSoundEvent(0, (struct Unk3DVecCopy *)npc, (struct Unk3DVecCopy *)(npc + 0x24), 18.0f, 0.2f, 0, 0x47, 0x78, 0);
            return hit;
        case 5:
            triggerCueWithSlotEffect(*(struct UnkNpcRenderSource **)(npc + 0x38), 0xD, (f32 *)buf, NULL, 1, 6.0f, t);
            break;
        }
        play3DSoundEvent(0, (struct Unk3DVecCopy *)npc, (struct Unk3DVecCopy *)(npc + 0x24), 18.0f, 0.2f, 0, 0x46, 0x78, 0);
    }
    return hit;
}

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/npc_wingman", D_mission_overlay_800A781C);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/npc_wingman", D_mission_overlay_800A7820);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/npc_wingman", D_mission_overlay_800A7824);

extern char D_mission_overlay_800A781C[];
extern char D_mission_overlay_800A7820[];
extern char D_mission_overlay_800A7824[];
u8 npcWingmanStateEffectShared(u8 *, u8 *, f32, s32);
struct Unk3DAudioNode;
struct Unk3DVecCopy;

s32 npcWingmanState0(void *arg0) {
    u8 sp28[0x30];
    u8 *npc = *(u8 **)((u8 *)arg0 + 4);
    char *name = NULL;
    s32 idx = 0;
    s32 r;
    s32 st = npc[0x53];

    if (st < 4) {
        if (st >= 2) goto effect;
    } else if (st == 5) {
        goto effect;
    }
    {
        switch (npc[0x5E]) {
            case 0:
                name = D_mission_overlay_800A781C;
                idx = 0;
                break;
            case 1:
                name = D_mission_overlay_800A781C;
                idx = 1;
                break;
            case 2:
                name = D_mission_overlay_800A7820;
                idx = 0;
                break;
            case 3:
                name = D_mission_overlay_800A7820;
                idx = 1;
                break;
        }
        npc[0x5E] = (npc[0x5E] + 1) & 3;
        computeAttachPointTransform(*(void **)(npc + 0x30), name, idx, sp28, 0, 0);
        r = npcWingmanStateEffectShared(npc, sp28, 0.0f, npc[0x53]) & 0xFF;
        if (r == 1) {
            if (npc[0x53] == r) {
                play3DSoundEvent(0, (struct Unk3DVecCopy *)npc, (struct Unk3DVecCopy *)(npc + 0x24), 20.0f, 0.2f, 0, 0x34, 0x78, 0x3C);
            } else {
                play3DSoundEvent(0, (struct Unk3DVecCopy *)npc, (struct Unk3DVecCopy *)(npc + 0x24), 20.0f, 0.2f, 0, 2, 0x5A, 0x28);
            }
        }
    }
    goto done;
effect:
    {
        npc[0x5E] = (npc[0x5E] & 1) ^ 1;
        computeAttachPointTransform(*(void **)(npc + 0x30), D_mission_overlay_800A7824, npc[0x5E], sp28, 0, 0);
        npcWingmanStateEffectShared(npc, sp28, 0.0f, npc[0x53]);
    }
done:
    return 0;
}

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/npc_wingman", D_mission_overlay_800A7834);

extern char D_mission_overlay_800A7834[];

s32 npcWingmanState1(void *arg0, s32 arg1) {
    u8 sp28[0x30];
    u8 st;
    u8 *npc = *(u8 **)((u8 *)arg0 + 4);
    char *name = NULL;
    s32 idx = 0;

    st = npc[0x53];

    switch (st) {
    case 0: /* matching trick: explicit case 0 gives the target's `st < 2` range test */
    default:
        switch (npc[0x5E]) {
        case 0:
            name = D_mission_overlay_800A781C;
            break;
        case 1:
            name = D_mission_overlay_800A781C;
            idx = 1;
            break;
        }
        npc[0x5E] ^= 1;
        computeAttachPointTransform(*(void **)(npc + 0x30), name, idx, sp28, 0, 0);
        st = npcWingmanStateEffectShared(npc, sp28, 0.0f, npc[0x53]);
        if (arg1 == 0) {
            setObjectSubstructF10IfReady(*(u8 **)(npc + 0x38), 1.0f / 30.0f, 0);
        }
        if (st == 1) {
            play3DSoundEvent(0, (struct Unk3DVecCopy *)npc, (struct Unk3DVecCopy *)(npc + 0x24), 20.0f, 0.2f, 0, 2, 0x5A, 0x28);
        }
        break;
    case 1:
        if (npc[0x5E] == 0) {
            name = D_mission_overlay_800A7824;
        }
        computeAttachPointTransform(*(void **)(npc + 0x30), name, 0, sp28, 0, 0);
        if (npcWingmanStateEffectShared(npc, sp28, 0.0f, npc[0x53]) == 1) {
            play3DSoundEvent(0, (struct Unk3DVecCopy *)npc, (struct Unk3DVecCopy *)(npc + 0x24), 20.0f, 0.2f, 0, 0x34, 0x78, 0x3C);
        }
        break;
    case 4:
        computeAttachPointTransform(*(void **)(npc + 0x30), D_mission_overlay_800A7834, 0, sp28, 0, 0);
        *(f32 *)(sp28 + 0x24) = *(f32 *)(npc + 0x24);
        *(f32 *)(sp28 + 0x28) = *(f32 *)(npc + 0x28) + 4.0f;
        *(f32 *)(sp28 + 0x2C) = *(f32 *)(npc + 0x2C);
        npcWingmanStateEffectShared(npc, sp28, 0.0f, npc[0x53]);
        break;
    }
    return 0;
}

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/npc_wingman", D_mission_overlay_800A7844);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/npc_wingman", D_mission_overlay_800A7848);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/npc_wingman", D_mission_overlay_800A784C);

static inline f32 fabsfAsm(f32 x) { f32 r; __asm__ volatile("abs.s %0,%1" : "=f"(r) : "f"(x)); return r; }

extern f32 D_main_bss_80130BA4;

typedef struct {
    f32 t0;
    f32 iv;
    u8 pad8[4];
    u8 hurt;
    u8 padD[3];
    f32 t10;
    u8 done14;
    u8 pad15[3];
    f32 t18;
    u8 done1C;
} WingSpeech;

#define WING_CASE(n, a, b, c)                                         \
    case n:                                                           \
        if (st->t0 == 0.0f) {                                         \
            s1 = a;                                                   \
            st->t0 = D_main_bss_80130BA4;                             \
            st->iv = 30.0f;                                           \
        } else if (st->iv <= D_main_bss_80130BA4 - st->t0) {          \
            s1 = b;                                                   \
            st->t0 = D_main_bss_80130BA4;                             \
            st->iv = 1000000.0f;                                      \
        }                                                             \
        if (st->hurt == 0 && getNpcHealthPercentage(*(struct UnkNpcHealth **)(npc + 0x38)) <= 50.0f) { \
            st->hurt = 1;                                             \
            s2 = c;                                                   \
        }                                                             \
        break;

void npcWingmanBehaviorByMode(u8 *npc, f32 arg1, s32 mode) {
    WingSpeech *st;
    s32 s1;
    s32 s2;
    u32 kind;
    f32 zero;

    if (D_mission_overlay_8010CA20 != 0) {
        return;
    }
    kind = *(u32 *)(*(u8 **)(npc + 0x34) + 0x90);
    s1 = -1;
    if (kind == 7) {
        return;
    }
    /* matching artifact: 0.0f is kept in a local so it stays in a register */
    zero = 0.0f;
    st = (WingSpeech *)(npc + 0x68);
    switch (mode) {
    case 0:
        s2 = -1;
        switch (kind) {
            WING_CASE(0, 0x1E4, 0x221, 0x1EE)
            WING_CASE(1, 0x26, 0x23, 0x29)
            WING_CASE(2, 0x257, 0x254, 0x25A)
            WING_CASE(3, 0x96, 0x93, 0x99)
            WING_CASE(4, 0xBC, 0xB5, 0xCB)
            WING_CASE(6, 0x3B, 0x3E, 0x41)
            WING_CASE(5, 0x1AF, 0x1AC, 0x1B2)
        }
        if (s1 != -1) {
            playSpeechClip(s1, 0x73, zero, 0);
        }
        if (s2 != -1) {
            playSpeechClip(s2, 0x73, zero, 0);
        }
        break;
    case 2:
        if (st->done14 == 0) {
            if (st->t10 == zero) {
                st->t10 = D_main_bss_80130BA4 + 5.0f + (f32)(s16)((s16)rand() % 8) * 3.5f;
            }
            if (D_main_bss_80130BA4 >= st->t10) {
                st->done14 = 1;
                switch (*(u32 *)(*(u8 **)(npc + 0x34) + 0x90)) {
                case 0:
                    s1 = 0x1EA;
                    break;
                case 4:
                    s1 = 0xCC;
                    break;
                }
                if (s1 != -1) {
                    playSpeechClip(s1, 0x73, zero, 9);
                }
            }
        }
        break;
    case 3:
        switch (kind) {
        case 0:
            s1 = (s16)((s16)rand() % 6) + 0x1FD;
            break;
        case 1:
            s1 = (s16)((s16)rand() % 5) + 0x1E;
            break;
        case 2:
            s1 = (s16)((s16)rand() % 3) + 0x260;
            break;
        case 3:
            s1 = 0x9F;
            break;
        case 4:
            s1 = (s16)((s16)rand() % 4) + 0xD1;
            break;
        case 6:
            s1 = 0x47;
            break;
        case 5:
            s1 = (s16)((s16)rand() % 6) + 0x1B8;
            break;
        }
        if (s1 != -1) {
            playSpeechClip(s1, 0x73, zero, 1);
        }
        break;
    case 4:
        if (st->done1C == 0) {
            if (st->t18 == zero) {
                f32 ab = fabsfAsm(((f32)((s16)rand() & 0x7F) - 64.0f) * 0.03125f);
                st->t18 = D_main_bss_80130BA4 + ab + 3.0f;
            }
            if (D_main_bss_80130BA4 >= st->t18) {
                st->done1C = 1;
                switch (*(u32 *)(*(u8 **)(npc + 0x34) + 0x90)) {
                case 0:
                    s1 = 0x1E7;
                    break;
                case 1:
                    s1 = 0x24;
                    break;
                case 2:
                    s1 = 0x255;
                    break;
                case 3:
                    s1 = 0x94;
                    break;
                case 4:
                    s1 = 0xBB;
                    break;
                case 6:
                    s1 = 0x3C;
                    break;
                case 5:
                    s1 = 0x1AD;
                    break;
                }
                if (s1 != -1) {
                    playSpeechClip(s1, 0x73, zero, 1);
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
    u8 *arg0 = argv;
    WbCtx c;
    f32 v[3];
    s32 id;
    f32 zero;
    f32 thrust;
    initNpcContextFromTransform(&c, arg0, 0);
    c.b6C = 2;
    c.b6D = 0x10;
    c.w64 = (s32)D_main_bss_80130C08 + 0x18;
    c.h3C = 5;
    c.f58 = 1.0f;
    c.w68 = (s32)D_main_bss_80130C04;
    c.h7C |= 2;
    c.h3E = 5;
    c.f18 = -1.0f;
    c.f10 = -1.0f;
    thrust = -0.4f;
    c.f14 = thrust;
    c.f54 = 0.8f;
    c.h74 = 0x50;
    c.h70 = 0x55;
    c.f38 = 0.1f;
    c.h72 = 0x100;
    c.w78 |= 0x09000000;
    c.f40 = 20.0f;
    c.f4C = 1.2f;
    id = spawnRandomBurstNpcVariantWrapper(&c) & 0xFFFF;
    v[2] = -0.2f;
    v[0] = 0.0f;
    zero = v[0];
    v[1] = 0.05f;
    assignNpcTargetAndPosition(id, *((u16 *) ((*((u8 **) (arg0 + 0x38))) + 0x198)), v, zero);
    initNpcContextFromTransform(&c, arg0, 0);
    c.b6C = 6;
    c.b6D = 0x10;
    c.f18 = -1.0f;
    c.h70 = 4;
    c.f10 = -1.0f;
    c.f58 = 1.0f;
    c.h72 = 4;
    c.f14 = thrust;
    c.h3C = 5;
    c.h3E = 5;
    c.f54 = 0.8f;
    c.w64 = (s32)D_main_bss_80130C08 + 0xC;
    c.f40 = 20.0f;
    c.f4C = 1.2f;
    c.w68 = (s32)D_main_bss_80130C04;
    c.h74 = 0x50;
    c.h7C |= 2;
    c.h7C &= ~1;
    c.f38 = 0.1f;
    id = spawnRandomBurstNpcVariantWrapper(&c) & 0xFFFF;
    v[2] = -0.2f;
    v[0] = zero;
    v[1] = 0.05f;
    assignNpcTargetAndPosition(id, *((u16 *) ((*((u8 **) (arg0 + 0x38))) + 0x198)), v, zero);
    initNpcContextFromTransform(&c, arg0, 0);
    c.f58 = 1.0f;
    c.b6C = 6;
    c.b6D = 0x10;
    c.w64 = (s32)D_main_bss_80130C08;
    c.f18 = zero;
    c.w68 = (s32)D_main_bss_80130C04;
    c.f10 = zero;
    c.h3C = 5;
    c.h3E = 5;
    c.f54 = zero;
    c.h7C |= 2;
    c.h7C &= ~1;
    c.f40 = 20.0f;
    c.h70 = 8;
    c.h72 = 0x15;
    c.f14 = 0.5f;
    c.f4C = 0.5f;
    c.f38 = 0.1f;
    c.h74 = 0x14;
    id = spawnRandomBurstNpcVariantWrapper(&c) & 0xFFFF;
    v[2] = -0.2f;
    v[0] = zero;
    v[1] = 0.05f;
    assignNpcTargetAndPosition(id, *((u16 *) ((*((u8 **) (arg0 + 0x38))) + 0x198)), v, zero);
}

extern u8 D_main_bss_80138058[];

#define WF(o) (*(f32 *)(s + (o)))

s32 npcWingmanSteerToward(u8 *s, f32 dt) {
    f32 up[3] = { 0.0f, 1.0f, 0.0f };
    f32 terr[10];
    f32 q[4];
    f32 axis[4];
    f32 q2[4];
    f32 q3[4];
    f32 ang;
    f32 *p = (f32 *)s;

    if (s[0x5C] == 2) {
        WF(0x28) += dt * 1.2f;
        ang = acosfApprox(vec3Dot(up, (f32 *)(s + 0xC))) * 57.29578f;
        if (ang > 67.5f) {
            vec3Cross(axis, (f32 *)(s + 0xC), up);
            if (vec3Length(axis) > 0.0001f) {
                quatFromCardinalAxis(q2, 2, 2.0f);
                quatFromAxisAngleSafe(q3, axis, ang > 0.6f ? 0.6f : ang);
                quatMultiply(q3, q2, q);
                rotateVec3ByQuat(q, (f32 *)(s + 0xC), (f32 *)(s + 0xC));
                rotateVec3ByQuat(q, (f32 *)(s + 0x18), (f32 *)(s + 0x18));
            }
        }
        p[0] += p[9] * dt;
        p[1] += p[10] * dt;
        p[2] += p[11] * dt;
        spawnNpcAnchoredEffectSlot(*(struct UnkType1Actor **)(s + 0x38), dt, 10);
        orthonormalizeFrame((void *)s);
        ang = sampleTerrainHeightAtWorldXz(p[0], p[2], D_main_bss_80138058, terr);
        if (ang <= p[1] - WF(0x58)) {
            WF(0x64) = ang;
            p[1] = ang - WF(0x58);
            s[0x5C] = 3;
            WF(0x54) = 0.0f;
            play3DSoundEvent(0, (struct Unk3DVecCopy *)s, (struct Unk3DVecCopy *)(s + 0x24), 14.0f, 0.2f, 0, 0xC, 0x73, 0x28);
            WF(0x60) = 0.5f;
            if (*(u16 *)(s + 0x50) != 0xFFFF) {
                destroyNpcSlotByIndex(*(u16 *)(s + 0x50));
                *(u16 *)(s + 0x50) = 0xFFFF;
            }
            if (*(void **)(s + 0x3C) != NULL) {
                rs_free(*(void **)(s + 0x3C));
                *(void **)(s + 0x3C) = NULL;
            }
        }
    } else {
        WF(0x54) += dt;
        if (WF(0x54) < 3.0f) {
            WF(0x0) += WF(0x24) * dt;
            WF(0x8) += WF(0x2C) * dt;
            WF(0x4) = sampleTerrainHeightAtWorldXz(WF(0x0), WF(0x8), D_main_bss_80138058, terr) - WF(0x58);
            if (WF(0x4) < WF(0x64)) {
                if (WF(0x54) < 2.0f) {
                    quatFromAxisAngle(q, (f32 *)(s + 0x18), 2.0f);
                    rotateVec3ByQuat(q, (f32 *)(s + 0xC), (f32 *)(s + 0xC));
                    rotateVec3ByQuat(q, (f32 *)(s + 0x18), (f32 *)(s + 0x18));
                    orthonormalizeFrame((void *)s);
                }
                WF(0x64) = WF(0x4);
                WF(0x24) *= 0.9f;
                WF(0x2C) *= 0.9f;
            } else {
                WF(0x24) *= 0.96f;
                WF(0x2C) *= 0.96f;
            }
            ang = acosfApprox(vec3Dot(&terr[3], (f32 *)(s + 0x18))) * 57.29578f;
            if (ang > 2.0f) {
                vec3Cross(q2, (f32 *)(s + 0x18), &terr[3]);
                if (vec3Length(q2) > 0.0001f) {
                    quatFromAxisAngleSafe(q, q2, ang > 5.0f ? 5.0f : ang);
                    rotateVec3ByQuat(q, (f32 *)(s + 0xC), (f32 *)(s + 0xC));
                    rotateVec3ByQuat(q, (f32 *)(s + 0x18), (f32 *)(s + 0x18));
                    orthonormalizeFrame((void *)s);
                }
            }
            WF(0x60) -= dt;
            if (WF(0x60) <= 0.0f) {
                WF(0x60) = 0.5f;
                play3DSoundEvent(0, (struct Unk3DVecCopy *)s, (struct Unk3DVecCopy *)(s + 0x24), 14.0f, 0.2f, 0, 0xC, 0x73, 0x28);
            }
            if (spawnNpcAnchoredEffectSlot(*(struct UnkType1Actor **)(s + 0x38), dt, 10) == 1) {
                WF(0x54) = 0.0f;
            }
        } else {
            initActorRenderDescriptorWithNpcVelocity(*(struct UnkNpcRenderSource **)(s + 0x38), *(struct UnkRenderDescriptor **)(s + 0x34));
            s[0x5C] = 4;
            play3DSoundEvent(0, (struct Unk3DVecCopy *)s, (struct Unk3DVecCopy *)(s + 0x24), 24.0f, 0.5f, 0, 0x22, 0x7E, 0x32);
        }
    }
    buildMat34FromFrame(*(u8 **)(s + 0x30) + 0x28, s, WF(0x44));
    return 0;
}

f32 cosf(f32);

void npcWingmanUpdateEngineAudio(u8 *arg0, f32 arg1) {
    f32 temp_fv0;
    f32 temp_fv0_2;
    f32 temp_fv1;
    u8 temp_v0;
    u8 *temp_s1;

    temp_fv1 = *(f32 *)(arg0 + 0xEC);
    if (temp_fv1 > 0.0f) {
        temp_fv0 = *(f32 *)(arg0 + 0xE8) + (temp_fv1 * arg1);
        *(f32 *)(arg0 + 0xE8) = temp_fv0;
        if (temp_fv0 > 1.0f) {
            *(f32 *)(arg0 + 0xE8) = 1.0f;
            *(f32 *)(arg0 + 0xEC) = 0.0f;
        }
        *(f32 *)(arg0 + 0xE4) = (1.0f - ((cosf(*(f32 *)(arg0 + 0xE8) * 3.1415927f) + 1.0f) * 0.5f)) * 10.0f;
    } else if (temp_fv1 < 0.0f) {
        temp_fv0_2 = *(f32 *)(arg0 + 0xE8) + (temp_fv1 * arg1);
        *(f32 *)(arg0 + 0xE8) = temp_fv0_2;
        if (temp_fv0_2 < 0.0f) {
            *(f32 *)(arg0 + 0xE8) = 0.0f;
            *(f32 *)(arg0 + 0xEC) = 0.0f;
        }
        *(f32 *)(arg0 + 0xE4) = (1.0f - ((cosf(*(f32 *)(arg0 + 0xE8) * 3.1415927f) + 1.0f) * 0.5f)) * 10.0f;
    }
    buildRotationMatrixZ((f32 (*)[3])(*(u8 **)(arg0 + 0x98) + 0x1C), *(f32 *)(arg0 + 0xE4));
    buildRotationMatrixZ((f32 (*)[3])(*(u8 **)(arg0 + 0x9C) + 0x1C), -*(f32 *)(arg0 + 0xE4));
    temp_s1 = arg0 + 0xA0;
    if (arg0[0xF0] != 0) {
        temp_v0 = isAudioVoiceActive(temp_s1);
        arg0[0xF0] = temp_v0;
        if (temp_v0 & 0xFF) {
            updateActive3DAudioSource(temp_s1, arg0, arg0 + 0x24, arg0[0xF1]);
        }
    }
}

extern char D_mission_overlay_800A7834[];
s32 npcWingmanSteerToward(u8 *, f32);

typedef struct {
    f32 x, y, z;
    u8 padC[0x18];
    f32 vel[3];
    u8 **mesh;
    u8 *rec;
    void *obj;
    struct CraftNpcCtx *ctx;
    f32 radius;
    f32 scale;
    u16 slot48;
    u16 slot4A;
    u16 slot4C;
    u16 slot4E;
    u16 slot50;
    s8 outCount;
    u8 f53;
    u8 pad54[4];
    f32 f58;
    u8 mode;
    u8 type;
    u8 pad5E[0x42];
    u8 audio[0x4C];
    f32 fEC;
    u8 fF0;
    u8 padF1[3];
    u8 fF4;
} WmObj;

typedef struct {
    u16 slot;
    s16 kind;
} WmSpawn;

void setFrameFromEulerAngles(f32 (*)[3], f32, f32, f32);
struct D_80130BB8_type;
extern u16 D_main_bss_80139584;

s32 npcWingmanUpdate(struct D_80130BB8_type *arg0, s32 action, void *arg2) {
    WmObj *s0 = *(WmObj **)(((u8 *)arg0) + 4);
    s32 act = action;
    WmSpawn sp;
    f32 v[4];
    f32 tex[12];
    char *name;
    f32 dt;

    switch ((u16)action) {
    case 1:
        {
        u8 *rec = ((u8 *)arg2);
        switch (*(u32 *)(((u8 *)arg2) + 0x8C)) {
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
        s0->mesh = (u8 **)instantiateHobObjectByName(name);
        s0->rec = ((u8 *)arg2);
        s0->x = *(f32 *)(((u8 *)arg2) + 0x10);
        s0->y = *(f32 *)(((u8 *)arg2) + 0x14);
        s0->z = *(f32 *)(((u8 *)arg2) + 0x18);
        setFrameFromEulerAngles((f32 (*)[3])s0, *(f32 *)(((u8 *)arg2) + 0x1C), *(f32 *)(((u8 *)arg2) + 0x20), *(f32 *)(((u8 *)arg2) + 0x24));
        s0->vel[0] = s0->vel[1] = s0->vel[2] = 0.0f;
        {
            f32 inv = 1.0f / *(f32 *)(*s0->mesh + 0x34);
            s0->scale = inv * *(f32 *)(((u8 *)arg2) + 0x28);
            buildScaleMat34((u8 *)s0->mesh + 0x28, inv * *(f32 *)(((u8 *)arg2) + 0x28), inv * *(f32 *)(((u8 *)arg2) + 0x2C), inv * *(f32 *)(((u8 *)arg2) + 0x30));
        }
        rotateMat34X((f32 (*)[3])((u8 *)s0->mesh + 0x28), *(f32 *)(((u8 *)arg2) + 0x1C));
        rotateMat34Y((f32 (*)[3])((u8 *)s0->mesh + 0x28), *(f32 *)(((u8 *)arg2) + 0x20));
        rotateMat34Z((f32 (*)[3])((u8 *)s0->mesh + 0x28), *(f32 *)(((u8 *)arg2) + 0x24));
        translateMat34((u8 *)s0->mesh + 0x28, s0->x, s0->y, s0->z);
        *(WmObj **)(((u8 *)arg0) + 8) = s0;
        *(u8 ***)(((u8 *)arg0) + 0xC) = s0->mesh;
        s0->radius = *(f32 *)(*s0->mesh + 0x44) * *(f32 *)(s0->rec + 0x28);
        /* matching artifact: act is always 1 here, so the last argument is always 0 */
        createAndInitObject(&s0->obj, 0, ((u8 *)arg0), npcWingmanResetState, (u16)act != 1 ? (struct UnkObjectSpawnData *)rec : 0);
        s0->type = ((u8 *)arg2)[0x8F];
        func_mission_overlay_800D7974((u8 *)s0);
        if (s0->mode != 4) {
            name = (char *)(*(s32 *)(((u8 *)arg2) + 0x94) + (s32)((u8 *)arg2));
            if (*name != '-') {
                struct UnkType1Src *item = getLevelDatItemByName(name);
                u8 *r = s0->rec;
                initActorAsType1((struct UnkType1Actor *)s0->obj, item, *(f32 *)(r + 0x98), *(f32 *)(r + 0xA8), *(f32 *)(r + 0xA0), *(f32 *)(s0->rec + 0xA4), 1.5f);
                setType1ActorVelocity((struct UnkType1Actor *)s0->obj, *(f32 *)(s0->rec + 0x9C), 2.0f, 10.0f);
                s0->mode = 1;
            }
            {
                u8 *b = (u8 *)gNpcCategoryHeads;
                s32 o;
                *(u16 *)((u8 *)s0 + 0x48) = popNpcSlotFromTail(*(u16 *)(b + 0x1C), ((u8 *)arg0));
                *(u16 *)((u8 *)s0 + 0x4A) = popNpcSlotFromTail(*(u16 *)(b + 0x24), ((u8 *)arg0));
                o = 0;
                if (*(s32 *)(((u8 *)arg2) + 0xAC) == 1) {
                    o = 0xA;
                }
                *(u16 *)((u8 *)s0 + 0x4C) = popNpcSlotFromTail(*(u16 *)(o + b), ((u8 *)arg0));
                popNpcSlotFromTail(*(u16 *)(b + 0x1E), ((u8 *)arg0));
                if (*(s32 *)(((u8 *)arg2) + 0xB0) != 0) {
                    s32 o2 = 0x18;
                    if (*(s32 *)(((u8 *)arg2) + 0xAC) == 1) {
                        o2 = 0x1A;
                    }
                    s0->slot4E = popNpcSlotFromTail(*(u16 *)(o2 + b), ((u8 *)arg0));
                } else {
                    s0->slot4E = 0xFFFF;
                }
            }
            sp.slot = *(u16 *)(((u8 *)arg0) + 0x16);
            sp.kind = s0->type + 9;
            s0->slot50 = spawnNpcOfType(attached3DSoundEmitterNpcHandler, &sp, 1, 100);
        } else {
            popNpcSlotFromTail(D_main_bss_80139584, ((u8 *)arg0));
            s0->slot50 = 0xFFFF;
        }
        switch (s0->type) {
        case 0:
            s0->ctx = allocateAndInitCraftNpcContext(0.25f, 0.25f, 2);
            break;
        case 1:
            s0->ctx = allocateAndInitCraftNpcContext(0.15f, 0.3f, 3);
            break;
        case 2:
            s0->ctx = allocateAndInitCraftNpcContext(0.125f, 0.125f, 0);
            break;
        case 3:
            s0->ctx = allocateAndInitCraftNpcContext(0.2f, 0.15f, 1);
            break;
        case 4:
            s0->ctx = allocateAndInitCraftNpcContext(0.125f, 0.125f, 4);
            break;
        case 5:
        case 6:
            s0->ctx = 0;
            break;
        case 7:
            s0->ctx = allocateAndInitCraftNpcContext(0.25f, 0.25f, 6);
            break;
        }
        s0->outCount = 0;
        }
        break;
    case 2:
        if (s0->type == 0) {
            if (s0->fF0 != 0 && isAudioVoiceActive(s0->audio)) {
                s0->fF0 = 0;
                factor5RemoveListNode(s0->audio);
            }
        }
        if (s0->ctx != 0) {
            rs_free((void *)s0->ctx);
        }
        initActorRenderDescriptorIfUninit(s0->obj, 0, s0->rec, 0, s0->rec + 0x70);
        clearPendingAndDestroyChildNpc(&s0->obj);
        releaseMeshInstance(s0->mesh);
        return 1;
    case 3:
        {
        u8 *rec = s0->rec;
        dt = *(f32 *)((u8 *)arg2);
        if ((*(s32 *)(rec + 0x60) != 0 && gObjectiveBooleans[*(s32 *)(rec + 0x60) - 1] == 0) || (*(s32 *)(rec + 0x64) != 0 && gObjectiveCounts[*(s32 *)(rec + 0x64) - 1] < *(s32 *)(rec + 0x68))) {
        destroy:
            destroyNpcSlotByIndex(*(u16 *)(((u8 *)arg0) + 0x16));
            return 1;
        }
        }
        func_mission_overlay_800AA6D0(s0, dt, s0->rec + 0x34);
        switch (s0->mode) {
        case 0:
            break;
        case 1:
            dispatchEffectByActorType(s0->obj, dt);
            if (s0->type == 0) {
                npcWingmanUpdateEngineAudio((u8 *)s0, dt);
            }
            buildMat34FromFrame((u8 *)s0->mesh + 0x28, s0, s0->scale);
            func_mission_overlay_800EFDE0((struct UnkLosActor *)s0->obj, *(s32 *)(s0->rec + 0xB8), *(s32 *)(s0->rec + 0xBC), dt);
            if (validateActorTargetLOS((struct UnkLosActor *)s0->obj) == 1) {
                applyToObjectSubstructByFlag((u8 *)s0->obj, dt, 0.0f, 0);
            }
            npcWingmanBehaviorByMode((u8 *)s0, dt, 2);
            break;
        case 2:
        case 3:
            npcWingmanSteerToward((u8 *)s0, dt);
            break;
        case 4:
            npcWingmanBehaviorByMode((u8 *)s0, dt, 4);
            break;
        }
        if (*(s32 *)(s0->rec + 0x88) != 0) {
            if (s0->mode == 1 || s0->mode == 4) {
                if (isNpcWithinActiveReferenceRange((f32 *)s0) == 0) {
                    if (++s0->outCount >= 0x15) {
                        goto destroy;
                    }
                } else {
                    s0->outCount = 0;
                }
                destroyObjectOwnedNpcSlot(s0->obj);
            }
            return 1;
        }
        s0->outCount = 0;
        destroyObjectOwnedNpcSlot(s0->obj);
        return 1;
    case 4:
        submitMeshInstanceIfVisible(((struct NpcRenderMsg *)arg2)->ctx, s0->mesh, s0, s0->radius);
        if (s0->ctx != 0) {
            advanceNpcOnCurvedPath(((struct NpcRenderMsg *)arg2)->path, ((struct NpcRenderMsg *)arg2)->ctx, s0, s0->ctx);
        }
        return 1;
    case 6:
        if (*(u16 *)((u8 *)arg2) != 0xFFFF) {
            u8 *p = getNpcContextField8(*(u16 *)((u8 *)arg2));
            f32 len;
            v[0] = s0->x - *(f32 *)(p + 0);
            v[1] = s0->y - *(f32 *)(p + 4);
            v[2] = s0->z - *(f32 *)(p + 8);
            len = vec3Length(v);
            if (len > 0.0f) {
                v[0] = v[0] / len * 0.5f;
                v[1] = v[1] / len * 0.5f;
                v[2] = v[2] / len * 0.5f;
                syncType1ActorFrameToAnchorIfZeroGate(s0->obj, v);
            }
        }
        s0->fF4 = 1;
        play3DSoundEvent(0, (struct Unk3DVecCopy *)s0, (struct Unk3DVecCopy *)s0->vel, 14.0f, 0.4f, 0, 0x3E, 0x7E, 0x5A);
        return 1;
    case 5:
        {
        u8 *a5 = ((u8 *)arg2);
        if (getNpcCurrentHealth(s0->obj) > 0) {
            extrapolateNpcPositionForCurrentMode(((u8 *)arg2));
            if (s0->fF4 == 0) {
                play3DSoundEvent(0, (struct Unk3DVecCopy *)s0, (struct Unk3DVecCopy *)s0->vel, 14.0f, 0.4f, 0, 0x1B, 0x7E, 0x5A);
            }
            s0->fF4 = 0;
            if (*(u16 *)((u8 *)arg2) != 0xFFFF && *(u16 *)(((u8 *)arg2) + 2) != (u16)getPlayerField2(0)) {
                npcWingmanBehaviorByMode((u8 *)s0, 0.0f, 0);
            }
            if (dealDamageToNpc((struct UnkNpcHealth *)s0->obj, *(u16 *)(a5 + 6)) <= 0) {
                computeAttachPointTransform(s0->mesh, D_mission_overlay_800A7834, 0, (u8 *)tex, 0, 0);
                s0->f58 = tex[1] - s0->y;
                s0->mode = 2;
                npcWingmanBehaviorByMode((u8 *)s0, 0.0f, 3);
                npcWingmanSpawnBurstEffects(s0);
                unregisterAndFreeNpcSlot(s0->slot48, ((u8 *)arg0));
                unregisterAndFreeNpcSlot(s0->slot4A, ((u8 *)arg0));
                unregisterAndFreeNpcSlot(s0->slot4C, ((u8 *)arg0));
                if (s0->slot4E != 0xFFFF) {
                    unregisterAndFreeNpcSlot(s0->slot4E, ((u8 *)arg0));
                }
                popNpcSlotFromTail(gNpcCategoryHeads[10], ((u8 *)arg0));
                {
                    u8 *r = s0->rec;
                    datItemSetObjectiveBooleanCount(*(s32 *)(r + 0x78), *(s32 *)(r + 0x7C), *(s32 *)(r + 0x70), *(s32 *)(r + 0x74), *(s32 *)(r + 0x80), *(s32 *)(s0->rec + 0x84));
                }
                tallyMidDetailObject(((u8 *)arg0));
                setObjectFlagBit4(((u8 *)arg0));
            }
        }
        if (*(u16 *)a5 != 0xFFFF) {
            destroyNpcSlotByIndex(*(u16 *)a5);
        }
        return 1;
        }
    case 9:
        switch (((u8 *)arg2)[0x18]) {
        case 11:
            npcWingmanBehaviorByMode((u8 *)s0, 0.0f, 5);
            return 1;
        case 1:
            setType1ActorParams((struct UnkType1Actor *)s0->obj, *(f32 *)((u8 *)arg2), ((u8 *)arg2)[9], ((u8 *)arg2)[0xA], ((u8 *)arg2)[8], *(s32 *)(((u8 *)arg2) + 4));
            return 1;
        case 4:
            s0->f53 = ((u8 *)arg2)[3];
            break;
        case 0:
            if (*(s32 *)((u8 *)arg2) == 2 && s0->type == 0) {
                if ((s32)*(f32 *)(((u8 *)arg2) + 4) == 0) {
                    s0->fEC = -1.0f;
                    play3DSoundEvent(0, (struct Unk3DVecCopy *)s0, (struct Unk3DVecCopy *)s0->vel, 20.0f, 0.0f, 0, 0x20, 0x5A, 0);
                } else {
                    s0->fEC = 1.0f;
                    play3DSoundEvent(0, (struct Unk3DVecCopy *)s0, (struct Unk3DVecCopy *)s0->vel, 20.0f, 0.0f, 0, 0x1F, 0x5A, 0);
                }
            }
            return 1;
        case 8:
            if (getNpcCurrentHealth(s0->obj) > 0) {
                u8 *b;
                s32 o;
                u16 id;
                unregisterAndFreeNpcSlot(s0->slot4A, ((u8 *)arg0));
                b = (u8 *)gNpcCategoryHeads;
                o = 0x2C;
                if (*(s32 *)((u8 *)arg2) == 1) {
                    o = 0x2E;
                }
                s0->slot4A = popNpcSlotFromTail(*(u16 *)(o + b), ((u8 *)arg0));
                unregisterAndFreeNpcSlot(s0->slot4C, ((u8 *)arg0));
                o = 0x12;
                if (*(s32 *)((u8 *)arg2) == 1) {
                    o = 0xE;
                }
                s0->slot4C = popNpcSlotFromTail(*(u16 *)(o + b), ((u8 *)arg0));
                if (s0->slot4E != 0xFFFF) {
                    unregisterAndFreeNpcSlot(s0->slot4E, ((u8 *)arg0));
                    if (*(s32 *)(s0->rec + 0xB0) != 0) {
                        o = 0x18;
                        if (*(s32 *)((u8 *)arg2) == 1) {
                            o = 0x1A;
                        }
                        s0->slot4E = popNpcSlotFromTail(*(u16 *)(o + b), ((u8 *)arg0));
                    }
                }
                setObjectDetailLevel(s0->obj, *(s32 *)((u8 *)arg2));
            }
            return 1;
        }
        break;
    case 7:
        dispatchSlotAction5IfActive(((u8 *)arg0), ((u8 *)arg2));
        return 1;
    case 11:
        *(u16 *)(((u8 *)arg2) + 2) = 0x27;
        break;
    }
    return 1;
}

struct UnkWingmanCtx {
    u8 pad00[0x24];
    f32 unk24[3];
    void *unk30;
    u8 pad34[0x1F];
    u8 unk53;
    u8 pad54[0xA];
    u8 unk5E;
};

struct UnkWingmanOwner {
    u8 pad0[4];
    struct UnkWingmanCtx *unk4;
};

s32 npcWingmanState2(struct UnkWingmanOwner *arg0) {
    struct UnkWingmanCtx *ctx = arg0->unk4;
    char *name = NULL;
    u8 buf[0x30];

    switch (ctx->unk5E) {
        case 0:
            name = D_mission_overlay_800A781C;
            break;
        case 1:
            name = D_mission_overlay_800A7820;
            break;
    }
    ctx->unk5E ^= 1;
    computeAttachPointTransform(ctx->unk30, name, 0, buf, 0, 0);
    if (npcWingmanStateEffectShared((u8 *)ctx, buf, 0.0f, ctx->unk53) == 1) {
        play3DSoundEvent(0, (struct Unk3DVecCopy *)ctx, (struct Unk3DVecCopy *)ctx->unk24, 20.0f, 0.2f, 0, 2, 0x5A, 0x28);
    }
    return 0;
}

extern char D_mission_overlay_800A7844[];

s32 npcWingmanState3(struct UnkWingmanOwner *arg0) {
    struct UnkWingmanCtx *ctx = arg0->unk4;
    char *name = NULL;
    s32 idx = 0;
    u8 buf[0x30];

    switch (ctx->unk5E) {
        case 0:
            name = D_mission_overlay_800A7844;
            break;
        case 1:
            name = D_mission_overlay_800A7844;
            idx = 1;
            break;
    }
    ctx->unk5E ^= 1;
    computeAttachPointTransform(ctx->unk30, name, idx, buf, 0, 0);
    if (npcWingmanStateEffectShared((u8 *)ctx, buf, 0.0f, ctx->unk53) == 1) {
        play3DSoundEvent(0, (struct Unk3DVecCopy *)ctx, (struct Unk3DVecCopy *)ctx->unk24, 20.0f, 0.2f, 0, 2, 0x5A, 0x28);
    }
    return 0;
}

extern char D_mission_overlay_800A7848[];

s32 npcWingmanState4(struct UnkWingmanOwner *arg0) {
    struct UnkWingmanCtx *ctx = arg0->unk4;
    u8 buf[0x30];
    u8 hit;

    computeAttachPointTransform(ctx->unk30, D_mission_overlay_800A7848, 0, buf, 0, 0);
    hit = npcWingmanStateEffectShared((u8 *)ctx, buf, 0.0f, ctx->unk53);
    computeAttachPointTransform(ctx->unk30, D_mission_overlay_800A7848, 1, buf, 0, 0);
    hit |= npcWingmanStateEffectShared((u8 *)ctx, buf, 0.0f, ctx->unk53);
    if (hit == 1) {
        play3DSoundEvent(0, (struct Unk3DVecCopy *)ctx, (struct Unk3DVecCopy *)ctx->unk24, 20.0f, 0.2f, 0, 2, 0x5A, 0x28);
    }
    return 0;
}

extern char D_mission_overlay_800A784C[];

s32 npcWingmanState5(struct UnkWingmanOwner *arg0) {
    struct UnkWingmanCtx *ctx = arg0->unk4;
    char *name = NULL;
    u8 buf[0x30];
    u8 hit;

    switch (ctx->unk5E) {
        case 0:
            name = D_mission_overlay_800A7844;
            break;
        case 1:
            name = D_mission_overlay_800A784C;
            break;
    }
    ctx->unk5E ^= 1;
    computeAttachPointTransform(ctx->unk30, name, 0, buf, 0, 0);
    hit = npcWingmanStateEffectShared((u8 *)ctx, buf, 0.0f, ctx->unk53);
    computeAttachPointTransform(ctx->unk30, name, 1, buf, 0, 0);
    hit |= npcWingmanStateEffectShared((u8 *)ctx, buf, 0.0f, ctx->unk53);
    if (hit == 1) {
        play3DSoundEvent(0, (struct Unk3DVecCopy *)ctx, (struct Unk3DVecCopy *)ctx->unk24, 20.0f, 0.2f, 0, 0x2F, 0x6E, 0x3C);
    }
    return 0;
}

s32 npcWingmanStateNoop(void) {
    return 1;
}

s32 npcWingmanState6(struct UnkWingmanOwner *arg0) {
    struct UnkWingmanCtx *ctx = arg0->unk4;
    char *name = NULL;
    s32 idx = 0;
    u8 buf[0x30];

    switch (ctx->unk5E) {
        case 0:
            name = D_mission_overlay_800A7844;
            break;
        case 1:
            name = D_mission_overlay_800A7844;
            idx = 1;
            break;
    }
    ctx->unk5E ^= 1;
    computeAttachPointTransform(ctx->unk30, name, idx, buf, 0, 0);
    if (npcWingmanStateEffectShared((u8 *)ctx, buf, 0.0f, ctx->unk53) == 1) {
        play3DSoundEvent(0, (struct Unk3DVecCopy *)ctx, (struct Unk3DVecCopy *)ctx->unk24, 20.0f, 0.2f, 0, 0x31, 0x64, 0x32);
    }
    return 0;
}

const u32 D_mission_overlay_800A7B04[] = { 0x10600001, 0x00000000, 0x8FC2001C };

extern f32 D_main_bss_8013973C;
extern f32 D_mission_overlay_8010A938[];

s32 npcTieVariantTickEffects(void *arg0, s32 arg1) {
    u8 *npc = *(u8 **)((u8 *)arg0 + 4);
    u8 texA[0x30];
    u8 texB[0x30];
    f32 mtx[12];
    WsMsg msg;
    u8 r;
    u16 h;

    msg.a = 0;
    msg.type = getObjectNpcTypeId(*(struct UnkObjectNpcOwner **)(npc + 0x38));
    msg.fC = D_main_bss_8013973C;
    switch (*(s16 *)(npc + 0x8A)) {
    case 0:
    case 2:
    case 3: {
        if (arg1 == 0) {
            setObjectSubstructF10IfReady(*(u8 **)(npc + 0x38), 1.0f / 30.0f, 0);
            computeAttachPointTransform(*(void **)(npc + 0x30), "a_b", 0, (f32 *)texA, NULL, 0);
        } else {
            computeAttachPointTransform(*(void **)(npc + 0x30), "a_b", 1, (f32 *)texA, NULL, 0);
        }
        msg.f10 = ((f32 *)(*(u8 **)(npc + 0x34) + 0xE0))[gMissionDifficulty];
        if (tickProgressChannel(*(struct UnkProgressOwner **)(npc + 0x38), (f32 *)texA, 0, NULL) == 1) {
            h = triggerCueWithSlotEffect(*(struct UnkNpcRenderSource **)(npc + 0x38), 4, (f32 *)texA, D_mission_overlay_8010A938, 1, 10.0f, -1.0f);
            slotDispatcherIter(h, 0xA, (void *)&msg);
            play3DSoundEvent(0, (struct Unk3DVecCopy *)npc, (struct Unk3DVecCopy *)(npc + 0x24), 10.0f, 0.4f, 0, 0xB, 0x6E, 0x3C);
        }
        break;
    }
    case 1: {
        /* matching trick: the lookups are written in both arms (the compiler cross-jumps the tails) */
        if (arg1 == 0) {
            setObjectSubstructF10IfReady(*(u8 **)(npc + 0x38), 1.0f / 6.0f, 0);
            computeAttachPointTransform(*(void **)(npc + 0x30), "a_b", 0, (f32 *)texA, mtx, 0);
            computeAttachPointTransform(*(void **)(npc + 0x30), "a_b", 1, (f32 *)texB, mtx, 1);
        } else {
            computeAttachPointTransform(*(void **)(npc + 0x30), "c_d", 0, (f32 *)texA, mtx, 0);
            computeAttachPointTransform(*(void **)(npc + 0x30), "c_d", 1, (f32 *)texB, mtx, 1);
        }
        msg.f10 = ((f32 *)(*(u8 **)(npc + 0x34) + 0xE0))[gMissionDifficulty];
        r = tickProgressChannel(*(struct UnkProgressOwner **)(npc + 0x38), (f32 *)texA, 0, NULL);
        if (r == 1) {
            h = triggerCueWithSlotEffect(*(struct UnkNpcRenderSource **)(npc + 0x38), 4, (f32 *)texA, D_mission_overlay_8010A938, r, 10.0f, -1.0f);
            slotDispatcherIter(h, 0xA, (void *)&msg);
            h = triggerCueWithSlotEffect(*(struct UnkNpcRenderSource **)(npc + 0x38), 4, (f32 *)texB, D_mission_overlay_8010A938, r, 10.0f, -1.0f);
            slotDispatcherIter(h, 0xA, (void *)&msg);
            play3DSoundEvent(0, (struct Unk3DVecCopy *)npc, (struct Unk3DVecCopy *)(npc + 0x24), 10.0f, 0.4f, 0, 0xB, 0x6E, 0x3C);
        }
        break;
    }
    case 4: {
        if (arg1 == 0) {
            setObjectSubstructF10IfReady(*(u8 **)(npc + 0x38), 1.0f / 15.0f, 0);
            computeAttachPointTransform(*(void **)(npc + 0x30), "a_b", 0, (f32 *)texA, NULL, 0);
        } else {
            computeAttachPointTransform(*(void **)(npc + 0x30), "a_b", 1, (f32 *)texA, NULL, 0);
        }
        if (tickProgressChannel(*(struct UnkProgressOwner **)(npc + 0x38), (f32 *)texA, 0, NULL) == 1) {
            triggerCueWithSlotEffect(*(struct UnkNpcRenderSource **)(npc + 0x38), 0, (f32 *)texA, D_mission_overlay_8010A938, 1, 10.0f, -1.0f);
            play3DSoundEvent(0, (struct Unk3DVecCopy *)npc, (struct Unk3DVecCopy *)(npc + 0x24), 15.0f, 0.2f, 0, 0x31, 0x6E, 0x3C);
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


void npcTieVariantSteerToward(u8 *arg0, f32 dt) {
    f32 q[4];
    TieVec3 v;
    f32 h;
    u8 st;

    if (arg0[0x87] != 2) {
        return;
    }
    *(f32 *)(arg0 + 0) += *(f32 *)(arg0 + 0x24) * dt;
    *(f32 *)(arg0 + 4) += *(f32 *)(arg0 + 0x28) * dt;
    *(f32 *)(arg0 + 8) += *(f32 *)(arg0 + 0x2C) * dt;
    if (spawnNpcAnchoredEffectSlot(*(struct UnkType1Actor **)(arg0 + 0x38), dt, 100) == 1) {
        arg0[0x87] = 3;
    }
    *(f32 *)(arg0 + 0x28) += dt * 2.2f;
    h = sampleTerrainHeightAtWorldXz(*(f32 *)(arg0 + 0), *(f32 *)(arg0 + 8), D_main_bss_80138058, 0);
    if (h < *(f32 *)(arg0 + 4)) {
        *(f32 *)(arg0 + 4) = h;
        if (isTerrainCellBlockedAtWorldXz(*(f32 *)(arg0 + 0), *(f32 *)(arg0 + 8), D_main_bss_80138058) == 0) {
            st = 3;
        } else {
            st = 4;
        }
        arg0[0x87] = st;
    }
    quatFromAxisAngle(q, arg0 + 0x98, -*(f32 *)(arg0 + 0xA4));
    rotateVec3ByQuat(q, arg0 + 0xC, &v);
    *(TieVec3 *)(arg0 + 0xC) = v;
    rotateVec3ByQuat(q, arg0 + 0x18, &v);
    *(TieVec3 *)(arg0 + 0x18) = v;
    *(u16 *)(arg0 + 0x84) += (u32)(dt * 2497.561f);
    if (*(u16 *)(arg0 + 0x84) >= 0x4000) {
        *(u16 *)(arg0 + 0x84) = 0x3FFF;
    }
}


typedef struct {
    u16 kind;
    u8 pad[0x16];
    f32 val;
} TieSlotMsg;

void npcTieVariantTickAttachmentEffect(u8 *arg0, f32 dt) {
    u8 tex[0x30];
    TieSlotMsg msg;
    f32 zero;
    f32 inten;
    s32 h;
    s32 *cnt;
    s32 *base;

    if (validateActorTargetLOS(*(struct UnkLosActor **)(arg0 + 0x38)) == 1) {
        applyToObjectSubstructByFlag((u8 *)*(s32 *)(arg0 + 0x38), dt, 0.0f, 0);
    }
    if (arg0[0xBA] != 0) {
        f32 t = *(f32 *)(arg0 + 0xA8) - dt;
        zero = 0.0f; /* matching artifact: zero kept in a local */
        *(f32 *)(arg0 + 0xA8) = t;
        if (t <= zero) {
            /* separate base pointer and index-first addition are needed for the match */
            base = (s32 *)(*(u8 **)(arg0 + 0x34) + 0xE4);
            cnt = (s32 *)(gMissionDifficulty * 4 + (s32)base);
            if (*cnt > 0) {
                (*cnt)--;
                *(f32 *)(arg0 + 0xA8) = *(f32 *)(arg0 + 0xAC);
                computeAttachPointTransform(*(void **)(arg0 + 0x30), "c", 0, tex, 0, 0);
                if (arg0[0xBB] == 1) {
                    *(f32 *)(tex + 0x24) = zero;
                    *(f32 *)(tex + 0x28) = 4.0f;
                    *(f32 *)(tex + 0x2C) = zero;
                } else {
                    *(f32 *)(tex + 0x24) = *(f32 *)(arg0 + 0x24);
                    *(f32 *)(tex + 0x28) = *(f32 *)(arg0 + 0x28) + 4.0f;
                    *(f32 *)(tex + 0x2C) = *(f32 *)(arg0 + 0x2C);
                }
                inten = getEffectIntensity(*(struct UnkEffectIntensity **)(arg0 + 0x38));
                setEffectIntensity((struct UnkEffectIntensity *)*(s32 *)(arg0 + 0x38), *(f32 *)(arg0 + 0xB0));
                h = triggerCueWithSlotEffect(*(struct UnkNpcRenderSource **)(arg0 + 0x38), 9, tex, 0, 0, 0, -1.0f);
                setEffectIntensity((struct UnkEffectIntensity *)*(s32 *)(arg0 + 0x38), inten);
                msg.kind = 6;
                msg.val = *(f32 *)(arg0 + 0xB4);
                slotDispatcherIter(h, 0xA, &msg);
                play3DSoundEvent(0, (struct Unk3DVecCopy *)arg0, (struct Unk3DVecCopy *)(arg0 + 0x24), 14.0f, 0.8f, 0, 0x30, 0x6E, 0x3C);
                if (--*(s16 *)(arg0 + 0xB8) > 0) {
                    return;
                }
            }
            arg0[0xBA] = 0;
        }
    }
}


#define TF(o) (*(f32 *)(s + (o)))

void npcTieVariantHandleDestruction(u8 *s, u16 a, u16 b, s32 c) {
    f32 dir[4];
    f32 pos[4];
    s32 mode = 1;
    s32 n;

    if (c == 0 && (u16)b == (u16)getPlayerField2(0)) {
        f32 *rec = getCraftRecordByIdx(0);
        dir[0] = rec[0] - TF(0);
        dir[1] = rec[1] - TF(4);
        dir[2] = rec[2] - TF(8);
        if (vec3Length(dir) < 3.0f) {
            u8 *p = getNpcContextField8((u16)a);
            if (vec3Dot((f32 *)(p + 0xC), (f32 *)(s + 0xC)) < -0.9396926f) {
                mode = 0;
            }
        }
    }
    if (c == 12) {
        mode = 2;
    }
    switch (mode) {
    case 0:
        spawnNpcType0xAFromTemplate(s, TF(0x8C) * 4.0f);
        buildRandomCameraFacingOrientation(NULL, dir, 0.0f, 0, 5, 1);
        spawnOrientedNpc(1, (struct UnkVec3 *)s, (struct UnkVec3 *)dir, 0, 0.1f, 0.7f, 0.15f, 1.0f);
        s[0x87] = 5;
        if (rand() & 1) {
            n = (s16)((s16)rand() % 2) + 3;
            /* matching trick: mode (known 0 here) doubles as the loop counter */
            for (mode = 0; mode < n; mode++) {
                f32 da, db;
                composeRandomRotationMatrix(pos, dir, TF(0x8C) * 0.5f, 0x87, 0, 0);
                pos[0] += TF(0);
                pos[1] += TF(4);
                pos[2] += TF(8);
                scaleVec3ByRandomRange(dir, 3.0f, 4.0f);
                da = fabsfAsm(((f32)(rand() & 0x7F) - 64.0f) / 12.8f) + 16.0f;
                db = fabsfAsm(((f32)(rand() & 0x7F) - 64.0f) / 106.666664f) + 0.9f;
                spawnDebris1Npc(pos, dir, da, db, fabsfAsm(((f32)(rand() & 0x7F) - 64.0f) / 213.33333f) + 0.3f);
            }
        }
        break;
    case 1:
        s[0x87] = 2;
        s[0xBC] = mode;
        switch ((s16)((s16)rand() % 3)) {
        case 0:
            spawnDestructionEffectBurst((f32 *)s, *(u16 *)(*(u8 **)(s + 0x38) + 0x198), 2.0f, 0.7f, 1.2f, 1.5f);
            break;
        case 1:
            spawnDestructionDebris(*(u16 *)(*(u8 **)(s + 0x38) + 0x198), s, 0.6f, 20.0f, 3.0f);
            break;
        case 2:
            spawnDirectionalDebrisBurst((f32 *)s, *(u16 *)(*(u8 **)(s + 0x38) + 0x198), 1.0f, 0.5f, 0.0f, 5.0f);
            break;
        }
        break;
    case 2: /* matching trick: explicit case 2 next to default shapes the dispatch */
    default:
        s[0x87] = 2;
        s[0xBC] = 1;
        break;
    }
    do {
        TF(0x98) = ((f32)(rand() & 0x7F) - 64.0f) * 0.015625f;
        TF(0x9C) = ((f32)(rand() & 0x7F) - 64.0f) * 0.015625f;
        TF(0xA0) = ((f32)(rand() & 0x7F) - 64.0f) * 0.015625f;
    } while (vec3Length((f32 *)(s + 0x98)) == 0.0f);
    normalize_vector((f32 *)(s + 0x98));
    TF(0xA4) = fabsfAsm(((f32)(rand() & 0x7F) - 64.0f) / 6.4f) + 8.0f;
    if (*(s16 *)(s + 0x8A) != 4 && s[0x86] != 0) {
        play3DSoundEvent(0, (struct Unk3DVecCopy *)s, (struct Unk3DVecCopy *)(s + 0x24), 24.0f, 0.8f, 0, 1, 0x7F, 0x50);
        spreadVoiceByteParamLocked(mostlyMusyxFlagGatedHelper((struct UnkMusyxGatedObject *)(s + 0x40)), 0x7F);
    }
}

typedef struct {
    f32 v[3];
} TvVec;

typedef struct {
    u16 a, b;
    u16 c, d;
    f32 e;
} TvMsg;

typedef struct {
    f32 x, y, z;
    u8 pad0C[0x18];
    f32 vel[3];
    u8 *mesh;
    u8 *def;
    void *obj;
    struct CraftNpcCtx *ctx;
    u8 audio[0x44];
    u16 snd;
    u8 audioOn;
    u8 state;
    u16 pad88;
    s16 kind;
    f32 radius;
    u16 slot90;
    u16 slot92;
    u16 slot94;
    u16 slot96;
    u8 pad98[0x10];
    s32 iA8;
    f32 fAC;
    f32 fB0;
    f32 fB4;
    s16 sB8;
    u8 bBA;
    u8 bBB;
    u8 bBC;
    s8 outCount;
} TvObj;

extern u8 gCinematicActive;
extern u8 D_mission_overlay_8010A930[];
void npcRadarDishInit(struct D_80130BB8_type *, void *, struct UnkObjectSpawnData *);

s32 npcTieVariantUpdate(struct D_80130BB8_type *arg0, s32 action, void *arg2) {
    s32 act = action;
    TvObj *s1 = *(TvObj **)(((u8 *)arg0) + 4);
    union {
        TvVec v;
        TvMsg m;
    } sp28;
    f32 sp38[4];
    f32 sp48[4];
    f32 sp58[4];
    f32 dt;
    s32 i;
    s32 n;

    switch ((u16)act) {
    case 1:
    case 8:
        {
        u8 *rec = ((u8 *)arg2);
        u8 *src = ((u8 *)arg2);
        char *name;
        s16 kind;
        if (*(u16 *)(((u8 *)arg0) + 0x14) & 0x20) {
            rec = *(u8 **)(((u8 *)arg2) + 0xC);
            s1->def = rec;
        } else {
            s1->def = ((u8 *)arg2);
        }
        switch (*(u16 *)rec) {
        case 0x13:
            kind = 2;
            s1->mesh = (u8 *)instantiateHobObjectByName("tie_bomber");
            break;
        case 0x12:
            kind = 1;
            s1->mesh = (u8 *)instantiateHobObjectByName("tie_inter");
            break;
        case 0x29:
            kind = 3;
            s1->mesh = (u8 *)instantiateHobObjectByName("tie_d");
            break;
        case 0x43:
            kind = 4;
            s1->mesh = (u8 *)instantiateHobObjectByName("v_tcc_hi");
            break;
        case 0xC:
        default:
            kind = 0;
            s1->mesh = (u8 *)instantiateHobObjectByName("tie_fighter");
            break;
        }
        *(u8 **)(s1->mesh + 4) = D_mission_overlay_8010A930;
        if ((u16)act == 1) {
            s1->x = *(f32 *)(rec + 0x10);
            s1->y = *(f32 *)(rec + 0x14);
            s1->z = *(f32 *)(rec + 0x18);
            name = (char *)(*(s32 *)(rec + 0x8C) + (s32)rec);
        } else if (*(u8 *)(*(u8 **)(src + 4) + 2) == 3) {
            *(TvVec *)s1 = **(TvVec **)(src + 8);
            name = *(char **)src;
        } else {
            name = (char *)(*(s32 *)(rec + 0x8C) + (s32)rec);
            if (name != NULL && *name == '+') {
                *(TvVec *)s1 = **(TvVec **)(src + 8);
            } else {
                name = "-";
                s1->x = 0.0f;
                s1->y = 0.0f;
                s1->z = 0.0f;
            }
        }
        setFrameFromEulerAngles((f32 (*)[3])s1, *(f32 *)(rec + 0x1C), *(f32 *)(rec + 0x20), *(f32 *)(rec + 0x24));
        s1->vel[0] = s1->vel[1] = s1->vel[2] = 0.0001f;
        buildMat34FromFrameScaled3(s1->mesh + 0x28, s1, rec + 0x28);
        *(TvObj **)(((u8 *)arg0) + 8) = s1;
        *(u8 **)(((u8 *)arg0) + 0xC) = s1->mesh;
        {
            u8 *b = (u8 *)gNpcCategoryHeads;
            s32 o;
            s1->slot90 = popNpcSlotFromTail(*(u16 *)(b + 0x1C), ((u8 *)arg0));
            o = 0x2C;
            if (*(s32 *)(rec + 0xB4) == 1) {
                o = 0x2E;
            }
            s1->slot92 = popNpcSlotFromTail(*(u16 *)(o + b), ((u8 *)arg0));
            o = 0;
            if (*(s32 *)(rec + 0xB4) == 1) {
                o = 0xA;
            }
            s1->slot94 = popNpcSlotFromTail(*(u16 *)(o + b), ((u8 *)arg0));
            if (*(s32 *)(rec + 0xB8) != 0) {
                o = 0x18;
                if (*(s32 *)(rec + 0xB4) == 1) {
                    o = 0x1A;
                }
                s1->slot96 = popNpcSlotFromTail(*(u16 *)(o + b), ((u8 *)arg0));
            } else {
                s1->slot96 = 0xFFFF;
            }
        }
        createAndInitObject(&s1->obj, 0, ((u8 *)arg0), npcRadarDishInit, (u16)act != 1 ? (struct UnkObjectSpawnData *)src : 0);
        s1->kind = kind;
        s1->audioOn = 0;
        if (*name == '+') {
            u8 *d = s1->def;
            initActorAsType4((struct UnkType1Actor *)s1->obj, name + 1, ((f32 *)(d + 0x90))[gMissionDifficulty], *(f32 *)(d + 0xB0), *(s32 *)(d + 0xAC));
            {
                u8 *d2 = s1->def;
                u16 f = (*(s32 *)(d2 + 0xA4) != 0) << 6;
                if (*(s32 *)(d2 + 0xA8) != 0) {
                    f |= 0x80;
                }
                updateObjectFlags110(s1->obj, f, f ^ 0xFFFF);
            }
            if (kind == 4) {
                goto snd4;
            }
            s1->audioOn = 1;
            s1->snd = 0x2000;
            play3DSoundEventVariant(s1->audio, s1, s1->vel, 21.0f, 0.6f, 0xF, 7, 1, 0x7F, 0x28);
        } else if (*name != '-') {
            struct UnkType1Src *item = getLevelDatItemByName(name);
            u8 *d = s1->def;
            initActorAsType1((struct UnkType1Actor *)s1->obj, item, ((f32 *)(d + 0x90))[gMissionDifficulty], *(f32 *)(d + 0xA0), *(f32 *)(d + 0x98), *(f32 *)(s1->def + 0x9C), 2.0f);
            setType1ActorVelocity((struct UnkType1Actor *)s1->obj, *(f32 *)(s1->def + 0x94), 2.0f, 10.0f);
            if (kind != 4) {
                s1->audioOn = 1;
                s1->snd = 0x2000;
                play3DSoundEventVariant(s1->audio, s1, s1->vel, 21.0f, 0.6f, 0xF, 7, 1, 0x7F, 0x28);
            } else {
            snd4:
                s1->audioOn = 1;
                s1->snd = 0x2000;
                play3DSoundEventVariant(s1->audio, s1, s1->vel, 12.0f, 0.6f, 0xF, 0x51, 1, 0x7F, 0x3C);
            }
        }
        switch (s1->kind) {
        case 1:
            s1->ctx = allocateAndInitCraftNpcContext(0.22f, 0.35f, 9);
            break;
        case 2:
            s1->ctx = allocateAndInitCraftNpcContext(0.35f, 0.23f, 0xD);
            break;
        case 3:
            s1->ctx = allocateAndInitCraftNpcContext(0.22f, 0.35f, 9);
            break;
        case 4:
            s1->ctx = 0;
            break;
        case 0:
        default:
            s1->ctx = allocateAndInitCraftNpcContext(0.24f, 0.24f, 9);
            break;
        }
        if (s1->ctx != 0) {
            *(f32 *)((u8 *)s1->ctx + 0x14) = 7.0f;
            *(f32 *)((u8 *)s1->ctx + 0x10) = 1.0f;
        }
        s1->outCount = 0;
        s1->radius = *(f32 *)(*(u8 **)s1->mesh + 0x44) * *(f32 *)(s1->def + 0x28);
        }
        break;
    case 2:
        initActorRenderDescriptorIfUninit(s1->obj, getNpcCurrentHealth(s1->obj) < 1, s1->def, 0, s1->def + 0x70);
        if (s1->audioOn != 0) {
            factor5RemoveListNode(s1->audio);
        }
        if (s1->ctx != 0) {
            rs_free((void *)s1->ctx);
        }
        clearPendingAndDestroyChildNpc(&s1->obj);
        releaseMeshInstance(s1->mesh);
        return 1;
    case 3:
        dt = *(f32 *)((u8 *)arg2);
        func_mission_overlay_800AA6D0(s1, dt, s1->def + 0x34);
        switch (s1->state) {
        case 0:
            s1->state = 1;
        case 1:
            dispatchEffectByActorType(s1->obj, dt);
            func_mission_overlay_800EFDE0((struct UnkLosActor *)s1->obj, *(s32 *)(s1->def + 0xBC), 6, dt);
            npcTieVariantTickAttachmentEffect((u8 *)s1, dt);
            break;
        case 2:
            npcTieVariantSteerToward((u8 *)s1, dt);
            break;
        case 3:
            if (s1->bBC != 0) {
                s32 n3 = (s16)((s16)rand() % 2) + 3;
                for (i = 0; i < n3; i++) {
                    f32 a, b;
                    composeRandomRotationMatrix(&sp28, sp38, s1->radius * 0.5f, 0x5A, 0, 0);
                    sp28.v.v[0] += s1->x;
                    sp28.v.v[1] += s1->y;
                    sp28.v.v[2] += s1->z;
                    scaleVec3ByRandomRange(sp38, 3.0f, 4.0f);
                    a = fabsfAsm(((f32)((s16)rand() & 0x7F) - 64.0f) / 12.8f) + 27.0f;
                    b = fabsfAsm(((f32)((s16)rand() & 0x7F) - 64.0f) / 160.0f) + 0.5f;
                    spawnDebris1Npc(&sp28, sp38, a, b, fabsfAsm(((f32)((s16)rand() & 0x7F) - 64.0f) / 213.33333f) + 0.2f);
                }
            }
            spawnOrientedEffectIfBudgetOk(s1, 0, 0, 1.0f, 1.0f);
            spawnNpcType0xAFromTemplate(s1, s1->radius * 4.0f);
            spawnByteAnimDebrisDefault(s1);
            play3DSoundEvent(0, (struct Unk3DVecCopy *)s1, (struct Unk3DVecCopy *)s1->vel, 24.0f, 0.8f, 0, 0x21, 0x7F, 0x50);
        case 5:
        destroy:
            destroyNpcSlotByIndex(*(u16 *)(((u8 *)arg0) + 0x16));
            return 1;
        case 4:
            n = (s16)((s16)rand() % 3) + 5;
            for (i = 0; i < n; i++) {
                f32 a, b;
                composeRandomRotationMatrix(sp48, sp58, s1->radius * 0.5f, 0x50, 0, 0);
                sp48[0] += s1->x;
                sp48[1] += s1->y;
                sp48[2] += s1->z;
                scaleVec3ByRandomRange(sp58, 1.5f, 3.5f);
                a = fabsfAsm(((f32)((s16)rand() & 0x7F) - 64.0f) / 12.8f) + 12.0f;
                b = fabsfAsm(((f32)((s16)rand() & 0x7F) - 64.0f) * 0.015625f) + 1.0f;
                spawnDebris1Npc(sp48, sp58, a, b, fabsfAsm(((f32)((s16)rand() & 0x7F) - 64.0f) / 213.33333f) + 0.3f);
                distanceAndDopplerNpcHelper(sp48, 0.1f, 0.4f);
            }
            spawnWaterSprayDebrisAndBurst(s1, 0.2f, 2.0f, 2.0f, 4.0f, 1.0f);
            spawnByteAnimDebrisDefault(s1);
            play3DSoundEvent(0, (struct Unk3DVecCopy *)s1, (struct Unk3DVecCopy *)s1->vel, 20.0f, 0.8f, 0, 0x73, 0x7F, 0x50);
            destroyNpcSlotByIndex(*(u16 *)(((u8 *)arg0) + 0x16));
            return 1;
        }
        if (*(s32 *)(s1->def + 0x88) == 0 || isNpcWithinActiveReferenceRange((f32 *)s1) != 0) {
            s1->outCount = 0;
        } else if (++s1->outCount >= 0x15) {
            goto destroy;
        }
        destroyObjectOwnedNpcSlot(s1->obj);
        return 1;
    case 7:
        dispatchSlotAction5IfActive(((u8 *)arg0), ((u8 *)arg2));
        return 1;
    case 4:
        if (s1->state == 2) {
            buildMat34FromFrame(s1->mesh + 0x28, s1, *(f32 *)(s1->def + 0x28));
            if (s1->audioOn != 0) {
                u8 *au = s1->audio;

                updateActive3DAudioSource(au, s1, s1->vel, 0x7F);
                safeLookup3DSoundEntry(mostlyMusyxFlagGatedHelper((struct UnkMusyxGatedObject *)au), s1->snd);
            }
        } else if (s1->state != 3) {
            buildMat34FromFrame(s1->mesh + 0x28, s1, *(f32 *)(s1->def + 0x28));
            if (s1->audioOn != 0) {
                updateActive3DAudioSource(s1->audio, s1, s1->vel, 0x7F);
            }
        }
        submitMeshInstanceIfVisible(((struct NpcRenderMsg *)arg2)->ctx, s1->mesh, s1, s1->radius);
        if (s1->ctx != 0) {
            advanceNpcOnCurvedPath(((struct NpcRenderMsg *)arg2)->path, ((struct NpcRenderMsg *)arg2)->ctx, s1, s1->ctx);
        }
        return 1;
    case 6:
        if (*(u16 *)((u8 *)arg2) != 0xFFFF) {
            u8 *p = getNpcContextField8(*(u16 *)((u8 *)arg2));
            f32 len;
            sp28.v.v[0] = s1->x - *(f32 *)(p + 0);
            sp28.v.v[1] = s1->y - *(f32 *)(p + 4);
            sp28.v.v[2] = s1->z - *(f32 *)(p + 8);
            len = vec3Length(sp28.v.v);
            if (len > 0.0f) {
                sp28.v.v[0] = sp28.v.v[0] / len * 0.5f;
                sp28.v.v[1] = sp28.v.v[1] / len * 0.5f;
                sp28.v.v[2] = sp28.v.v[2] / len * 0.5f;
                syncType1ActorFrameToAnchorIfZeroGate(s1->obj, sp28.v.v);
            }
        }
        return 1;
    case 5:
        {
        u8 *a5 = ((u8 *)arg2);
        if (getNpcCurrentHealth(s1->obj) > 0) {
            extrapolateNpcPositionForCurrentMode(((u8 *)arg2));
            if (s1->kind != 4) {
                play3DSoundEvent(0, (struct Unk3DVecCopy *)s1, (struct Unk3DVecCopy *)s1->vel, 24.0f, 0.5f, 0, 0x2A, 0x7D, 0x5A);
            } else {
                play3DSoundEvent(0, (struct Unk3DVecCopy *)s1, (struct Unk3DVecCopy *)s1->vel, 12.0f, 0.5f, 0, 0x2A, 0x6E, 0x50);
            }
            if (getObjectDetailLevel(s1->obj) == 1 && gCinematicActive == 0) {
                func_mission_overlay_800EFD6C(0x1F4);
            }
            if (dealDamageToNpc((struct UnkNpcHealth *)s1->obj, *(u16 *)(a5 + 6)) <= 0) {
                unregisterAndFreeNpcSlot(s1->slot90, ((u8 *)arg0));
                unregisterAndFreeNpcSlot(s1->slot92, ((u8 *)arg0));
                unregisterAndFreeNpcSlot(s1->slot94, ((u8 *)arg0));
                if (s1->slot96 != 0xFFFF) {
                    unregisterAndFreeNpcSlot(s1->slot96, ((u8 *)arg0));
                }
                popNpcSlotFromTail(gNpcCategoryHeads[10], ((u8 *)arg0));
                npcTieVariantHandleDestruction((u8 *)s1, *(u16 *)a5, *(u16 *)(a5 + 2), *(u16 *)(a5 + 4));
                {
                    u8 *r = s1->def;
                    datItemSetObjectiveBooleanCount(*(s32 *)(r + 0x78), *(s32 *)(r + 0x7C), *(s32 *)(r + 0x70), *(s32 *)(r + 0x74), *(s32 *)(r + 0x80), *(s32 *)(s1->def + 0x84));
                }
                tallyMidDetailObject(((u8 *)arg0));
                setObjectFlagBit4(((u8 *)arg0));
            }
        }
        if (*(u16 *)a5 != 0xFFFF) {
            destroyNpcSlotByIndex(*(u16 *)a5);
        }
        return 1;
        }
    case 9:
        {
        u8 *a9 = ((u8 *)arg2);
        switch (a9[0x18]) {
        case 0:
            if (*(s32 *)a9 == 0 && s1->kind == 2) {
                s1->bBA = 1;
                if (*(f32 *)(a9 + 0xC) == 0.0f) {
                    s1->bBB = 1;
                } else {
                    s1->bBB = 0;
                }
                s1->iA8 = 0;
                s1->fAC = *(f32 *)(a9 + 8);
                s1->sB8 = *(f32 *)(a9 + 4);
                s1->fB0 = *(f32 *)(a9 + 0x10);
                s1->fB4 = *(f32 *)(a9 + 0x14);
            }
            break;
        case 6:
            sp28.m.a = *(u16 *)a9;
            sp28.m.b = 0xFFFF;
            sp28.m.c = 7;
            sp28.m.d = *(u16 *)(a9 + 2);
            sp28.m.e = 0.0f;
            slotDispatcherIter(*(u16 *)(((u8 *)arg0) + 0x16), 5, &sp28);
            return 1;
        case 7:
            a9 = *(u8 **)a9;
            if (*a9 == '+') {
                f32 v = getActorCurrentValueByType(s1->obj);
                u8 *d = s1->def;
                initActorAsType4((struct UnkType1Actor *)s1->obj, (char *)a9 + 1, v, *(f32 *)(d + 0xB0), *(s32 *)(d + 0xAC));
                {
                    u8 *d2 = s1->def;
                    u16 f = (*(s32 *)(d2 + 0xA4) != 0) << 6;
                    if (*(s32 *)(d2 + 0xA8) != 0) {
                        f |= 0x80;
                    }
                    updateObjectFlags110(s1->obj, f, f ^ 0xFFFF);
                }
            }
            return 1;
        case 8:
            if (getNpcCurrentHealth(s1->obj) > 0) {
                u8 *b;
                s32 o;
                unregisterAndFreeNpcSlot(s1->slot92, ((u8 *)arg0));
                b = (u8 *)gNpcCategoryHeads;
                o = 0x2C;
                if (*(s32 *)a9 == 1) {
                    o = 0x2E;
                }
                s1->slot92 = popNpcSlotFromTail(*(u16 *)(o + b), ((u8 *)arg0));
                unregisterAndFreeNpcSlot(s1->slot94, ((u8 *)arg0));
                o = 0x12;
                if (*(s32 *)a9 == 1) {
                    o = 0xE;
                }
                s1->slot94 = popNpcSlotFromTail(*(u16 *)(o + b), ((u8 *)arg0));
                if (s1->slot96 != 0xFFFF) {
                    unregisterAndFreeNpcSlot(s1->slot96, ((u8 *)arg0));
                    if (*(s32 *)(s1->def + 0xB8) != 0) {
                        o = 0x18;
                        if (*(s32 *)a9 == 1) {
                            o = 0x1A;
                        }
                        s1->slot96 = popNpcSlotFromTail(*(u16 *)(o + b), ((u8 *)arg0));
                    }
                }
                setObjectDetailLevel(s1->obj, *(s32 *)a9);
            }
            break;
        }
        }
        break;
    }
    return 1;
}

s32 npcTieVariantTickEffects(void *, s32);

void npcRadarDishInit(struct D_80130BB8_type *self, void *unused1, struct UnkObjectSpawnData *unused2) {
    void *arg0 = self;
    u8 *npc = *(u8 **)((u8 *)arg0 + 4);
    u8 *def = *(u8 **)(npc + 0x34);

    npc[0x87] = 0;
    npc[0xBA] = 0;
    *(s16 *)(npc + 0x88) = 0;
    setNpcHealth(*(struct UnkNpcHealth **)(npc + 0x38), *(u8 **)(npc + 0x34) + 0x6C, *(u8 **)(npc + 0x34));
    initActorMotionParams((struct UnkActorMotion *)*(s32 *)(npc + 0x38), ((f32 *)(def + 0xC0))[gMissionDifficulty], ((f32 *)(def + 0xC4))[gMissionDifficulty], ((f32 *)(def + 0xC8))[gMissionDifficulty], ((f32 *)(def + 0xCC))[gMissionDifficulty]);
    setObjectDetailLevel(*(struct UnkNpcDetail **)(npc + 0x38), *(s32 *)(*(u8 **)(npc + 0x34) + 0xB4));
    initObjectAnimSubstruct((u8 *)*(s32 *)(npc + 0x38), *(f32 *)(def + 0xD0), *(f32 *)(def + 0xD4), *(f32 *)(def + 0xD8), *(f32 *)(def + 0xDC), npcTieVariantTickEffects, 0, 10.0f, 15.0f, 0);
}

const u32 D_mission_overlay_800A7D04[] = { 0x8FC2001C, 0x3C018005, 0xC420FE44 };
