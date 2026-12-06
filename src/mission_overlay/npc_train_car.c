#include "common.h"

#include "PR/ultratypes.h"
#include "mission_overlay/npc_actor_helpers.h"
#include "main/npc_spawn_groups.h"
#include "main/math_vec_trig.h"
#include "main/npc_slots.h"
#include "main/streamed_voices_3d_audio.h"
#include "main/mesh_objects.h"
#include "main/animation_phase_pools.h"
#include "main/main_heap.h"
#include "main/random_numbers.h"
#include "main/dat_file_loading.h"
#include "main/random_effect_npcs.h"
#include "main/dat_npc_setup.h"
#include "main/speech_playback.h"
#include "main/craft_npc_spawning.h"
#include "main/debris_npcs.h"
#include "main/explosion_effects.h"
#include "main/bss_80130B10.h"
#include "main/bss_80139020.h"
#include "common_variables.h"
#include "mission_overlay/dat_event_triggers.h"
#include "mission_overlay/object_context_pool.h"
#include "mission_overlay/song_slots_cues.h"
#include "mission_overlay/slot_action_dispatch.h"
#include "mission_overlay/scripted_actor_effects.h"

typedef struct {
    f32 v[3];
} AttVec3;

/* obj->unk1A8: the object state createAndInitObject allocates (0xE0 bytes). */
struct AttachState {
    f32 unk0;       /* 0x00: bobbing phase */
    f32 unk4;       /* 0x04: bobbing speed */
    f32 unk8;
    f32 unkC;
    f32 unk10[3];   /* 0x10: per-limb flash ramp */
    f32 unk1C[3];   /* 0x1C: per-limb flash amount */
    u8 unk28[0x44]; /* 0x28: audio node */
    u8 unk6C[0x44]; /* 0x6C: engine audio node */
    u8 unkB0;       /* 0xB0: audio 0x28 active */
    u8 unkB1;       /* 0xB1: audio 0x6C active */
    u8 unkB2;       /* 0xB2: audio 0x6C parameter */
    u8 unkB3;
    u8 unkB4[4];
};

#include "npc_common.h"

/* A self-relative list in a dat item: `count` links start at (u8 *)&list + offset. */
struct DatRelList {
    s32 count;
    s32 offset;
};

/* A link to another dat item. */
struct DatLink {
    u16 unk0;
    u16 idx; /* index in the level's dat item table */
};

/* 0xC8 onwards of the engine (0x2F) and the defense car (0x30). The f32 arrays are read per difficulty, at
   [D_main_bss_80137CE4 + k] (index-first), so the entries of neighbouring parameters overlap. */
struct CraftGunData {
    s32 unkC8;                          /* 0xC8: passed to func_mission_overlay_800EFDE0 */
    s32 unkCC;                          /* 0xCC */
    f32 unkD0[5];                       /* 0xD0: motion params (initActorMotionParams) */
    f32 unkE4;                          /* 0xE4 */
    f32 unkE8;
    f32 unkEC;
    f32 unkF0;
    f32 unkF4[5];                       /* 0xF4: attachment weight; 0xF8-0x104 visibility ranges */
    f32 unk108;                         /* 0x108 */
    f32 unk10C;
    f32 unk110;
    f32 unk114;
    s32 unk118;
    union {
        struct {
            s32 unk11C;                 /* 0x11C: objective boolean */
            s32 unk120;                 /* 0x120: objective count */
            s32 unk124;                 /* 0x124: objective count threshold */
            s32 unk128;                 /* 0x128: second gate: objective boolean */
            s32 unk12C;                 /* 0x12C: objective count */
            s32 unk130;                 /* 0x130: objective count threshold */
            struct DatRelList next;     /* 0x134: the car behind */
        } engine;
        struct DatRelList next;         /* 0x11C (defense car): the car behind */
    } u11C;
};

/* The level dat item (types 0x2F-0x31, 0x34, 0x35 for the train cars). */
struct CraftTemplate {
    u16 type;                           /* 0x00 */
    u8 pad02[4];
    u16 unk6;                           /* 0x06: npc slot of the spawned item */
    u8 pad08[8];
    f32 pos[3];                         /* 0x10 */
    f32 rot[3];                         /* 0x1C */
    f32 scale[3];                       /* 0x28 */
    u16 unk34[0x1C];                    /* 0x34 */
    s32 unk6C;                          /* 0x6C: health */
    struct UnkObjectiveArgs objective;  /* 0x70: on destruction */
    s32 unk88;                          /* 0x88: destroy when out of range */
    s32 nameOffset;                     /* 0x8C */
    f32 unk90;
    f32 unk94;
    f32 unk98;
    f32 unk9C;
    f32 unkA0;                          /* 0xA0: bobbing amplitude */
    s32 unkA4;                          /* 0xA4: detail level */
    s32 unkA8;                          /* 0xA8: fourth slot wanted */
    struct UnkObjectiveArgs objective2; /* 0xAC: when the hatch hit points run out */
    s32 unkC4;                          /* 0xC4: hatch hit points, per difficulty */
    union {
        struct CraftGunData gun;        /* 0x2F, 0x30 */
        struct {
            s32 unkC8;                  /* 0xC8: objective boolean */
            s32 unkCC;                  /* 0xCC: objective count */
            s32 unkD0;                  /* 0xD0: objective count threshold */
            struct DatRelList next;     /* 0xD4: the car behind */
        } rebel;                        /* 0x34 (rebel engine) */
        struct DatRelList next;         /* 0x31, 0x35: the car behind */
    } u;                                /* 0xC8 */
};

struct AttachObj {
    u8 pad0[0x198];
    u16 unk198;
    u8 pad19A[0x1A8 - 0x19A];
    struct AttachState *unk1A8;
};

/* The train car NPC context (self->unk04). Rows 0..3 of the frame: position, forward, up, velocity. */
struct AttachActor {
    f32 unk0[3];                        /* 0x00: position */
    AttVec3 unkC;                       /* 0x0C: forward */
    AttVec3 unk18;                      /* 0x18: up */
    f32 unk24[3];                       /* 0x24: velocity */
    struct D_main_bss_801394E8_type *unk30; /* 0x30: mesh */
    struct CraftTemplate *unk34;
    struct AttachObj *unk38;
    struct meshdef0_inner *unk3C[3];   /* 0x3C: limb part mesh nodes (D_8010AC90 unk0 names) */
    struct meshdef0_inner *unk48[3];   /* 0x48: (unkC names) */
    struct meshdef0_inner *unk54[3];   /* 0x54: (unk18 names) */
    struct meshdef0 *unk60[3];         /* 0x60: the node defs of unk3C */
    struct meshdef0 *unk6C[3];         /* 0x6C: of unk48 */
    struct meshdef0 *unk78[3];         /* 0x78: of unk54 */
    f32 unk84;                          /* 0x84: radius */
    f32 unk88;                          /* 0x88: scale */
    f32 unk8C[3];
    f32 unk98[3];
    struct CraftNpcCtx *unkA4;          /* 0xA4: path */
    u16 unkA8;                          /* 0xA8: npc slot ids */
    u16 unkAA;
    u16 unkAC;
    u16 unkAE;
    s8 unkB0;                           /* 0xB0: out-of-range counter */
    u8 unkB1;                           /* 0xB1: hatch destroyed */
    u8 unkB2;                           /* 0xB2: 0 engine, 1 defense, 2 container, 3 r_engine, 4 r_cargo */
    s8 unkB3;                           /* 0xB3: explosions left */
    s16 unkB4;                          /* 0xB4: 0 start, 1 alive, 2 burning, 3 wait, 4 falling */
    s16 unkB6;
    f32 unkB8;                          /* 0xB8: fall: added to unk24[1] every frame */
    f32 unkBC;                          /* 0xBC: fall spin angle */
    f32 unkC0;                          /* 0xC0: explosion timer */
    u8 unkC4;                           /* 0xC4: fall spin axis */
    u8 unkC5;
    u8 unkC6;                           /* 0xC6: ready to fall */
    u8 unkC7;
    u16 unkC8;
    u16 unkCA[16];                      /* 0xCA: the cars behind the engine */
    u8 unkEA[16];
    s16 unkFA;
    s8 unkFC;                           /* 0xFC: frames until the car list is built */
    u8 unkFD;                           /* 0xFD: car list built */
};

struct AttachCueDef {
    f32 pos[3][3];
    f32 val[3];
};

struct AttachCueEvent {
    s16 unk0;
    s16 unk2;
    f32 unk4;
    f32 unk8;
    f32 unkC;
    f32 unk10;
    u8 unk14;
    u8 pad15[0xB];
};

extern s32 D_main_bss_80137CE4;
extern char D_mission_overlay_800A7FB0[];
extern char D_mission_overlay_800A7FB8[];
extern char D_mission_overlay_800A7FC0[];
extern struct AttachCueDef D_mission_overlay_8010ABA0[];
/* D_mission_overlay_8010ABAC is D_mission_overlay_8010ABA0[0].pos[1] (splat named the ABA0 + 0xC relocation).
   The original indexed ABA0; the asm relocates against ABAC, so playAttachmentMaterialSoundVariantB reads the
   table as rows of 12 floats from pos[1]: [k] is ABA0[k].pos[1] and [k][7] is ABA0[k].val[1]. */
extern f32 D_mission_overlay_8010ABAC[][12];

struct Unk3DAudioNode;
struct Unk3DVecCopy;

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/npc_train_car", D_mission_overlay_800A7F60);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/npc_train_car", D_mission_overlay_800A7F68);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/npc_train_car", D_mission_overlay_800A7F74);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/npc_train_car", D_mission_overlay_800A7F80);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/npc_train_car", D_mission_overlay_800A7F88);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/npc_train_car", D_mission_overlay_800A7F94);

extern f32 D_mission_overlay_8010C0B0; /* last speech time */
extern f32 D_mission_overlay_8010C0B4; /* last speech time */
s32 playAttachmentMaterialSoundVariantA(struct D_80130BB8_type *arg0, s32 arg1);
s32 playAttachmentMaterialSoundVariantB(struct D_80130BB8_type *arg0, s32 arg1);
s32 playAttachmentCueWithSlotIter(struct D_80130BB8_type *arg0);
s32 playAttachmentMaterialSoundSimple(struct D_80130BB8_type *arg0);
void playDualTextureAttachmentCueMode0(struct D_80130BB8_type *arg0, s32 arg1);
void playDualTextureAttachmentCueMode1(struct D_80130BB8_type *arg0, s32 arg1);

void applyCraftAnimAndDetailParams(struct D_80130BB8_type *arg0, struct AttachState *state) {
    struct AttachActor *actor = arg0->unk04;
    struct CraftTemplate *tmpl = actor->unk34;
    s32 i;
    s32 j;
    s32 kind;

    actor->unkB4 = 0;
    for (j = 0; j < 3; j++) {
        actor->unk8C[j] = 0;
        actor->unk98[j] = 0;
        state->unk10[j] = 1.0f;
        state->unk1C[j] = 0;
    }
    actor->unkB6 = 0;
    state->unkB3 = 0;
    state->unkC = actor->unk34->unk90;
    actor->unkC6 = 0;
    actor->unkB1 = 0;
    setNpcHealth(actor->unk38, &actor->unk34->unk6C, actor->unk34);
    setObjectDetailLevel(actor->unk38, actor->unk34->unkA4);
    kind = actor->unkB2;
    switch (kind) {
    case 0:
        i = D_main_bss_80137CE4;
        state->unk8 = (i + actor->unk34->u.gun.unkD0)[2];
        initActorMotionParams((struct UnkActorMotion *)actor->unk38, (i + actor->unk34->u.gun.unkD0)[0],
                              (i + actor->unk34->u.gun.unkD0)[1], (i + actor->unk34->u.gun.unkD0)[3],
                              (i + actor->unk34->u.gun.unkD0)[4]);
        initObjectAnimSubstruct((u8 *)actor->unk38, tmpl->u.gun.unkE4, tmpl->u.gun.unkE8, tmpl->u.gun.unkEC,
                                tmpl->u.gun.unkF0, playAttachmentMaterialSoundVariantA, 0,
                                D_mission_overlay_8010ABA0[actor->unkB2].val[0], 15.0f, 0);
        initObjectAnimSubstruct((u8 *)actor->unk38, tmpl->u.gun.unkE4, tmpl->u.gun.unkE8, tmpl->u.gun.unkEC,
                                tmpl->u.gun.unkF0, playAttachmentMaterialSoundVariantB, 1,
                                D_mission_overlay_8010ABA0[actor->unkB2].val[1], 15.0f, 0);
        initAnimSubstructFromParams((struct UnkAnimSubFull *)state->unkB4, tmpl->u.gun.unk108, tmpl->u.gun.unk10C,
                                    tmpl->u.gun.unk110, tmpl->u.gun.unk114, playAttachmentCueWithSlotIter,
                                    D_mission_overlay_8010ABA0[actor->unkB2].val[2], 50.0f, 0);
        actor->unkFC = 3;
        actor->unkFD = 0;
        D_mission_overlay_8010C0B4 = 0.0f;
        break;
    case 1:
        i = D_main_bss_80137CE4;
        state->unk8 = (i + actor->unk34->u.gun.unkD0)[2];
        initActorMotionParams((struct UnkActorMotion *)actor->unk38, (i + actor->unk34->u.gun.unkD0)[0],
                              (i + actor->unk34->u.gun.unkD0)[1], (i + actor->unk34->u.gun.unkD0)[3],
                              (i + actor->unk34->u.gun.unkD0)[4]);
        initObjectAnimSubstruct((u8 *)actor->unk38, tmpl->u.gun.unkE4, tmpl->u.gun.unkE8, tmpl->u.gun.unkEC,
                                tmpl->u.gun.unkF0, playDualTextureAttachmentCueMode0, 0,
                                D_mission_overlay_8010ABA0[actor->unkB2].val[0], 15.0f, 0);
        initObjectAnimSubstruct((u8 *)actor->unk38, tmpl->u.gun.unkE4, tmpl->u.gun.unkE8, tmpl->u.gun.unkEC,
                                tmpl->u.gun.unkF0, playDualTextureAttachmentCueMode1, kind,
                                D_mission_overlay_8010ABA0[actor->unkB2].val[1], 15.0f, 0);
        initAnimSubstructFromParams((struct UnkAnimSubFull *)state->unkB4, tmpl->u.gun.unk108, tmpl->u.gun.unk10C,
                                    tmpl->u.gun.unk110, tmpl->u.gun.unk114, playAttachmentMaterialSoundSimple,
                                    D_mission_overlay_8010ABA0[actor->unkB2].val[2], 50.0f, 0);
        break;
    case 3:
        actor->unkFC = kind;
        actor->unkFD = 0;
        D_mission_overlay_8010C0B0 = 0.0f;
        break;
    }
}

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/npc_train_car", D_mission_overlay_800A7FB0);

s32 playAttachmentMaterialSoundVariantA(struct D_80130BB8_type *arg0, s32 arg1) {
    struct AttachActor *actor = arg0->unk04;
    struct AttachState *state = actor->unk38->unk1A8;
    u8 buf[0x30];
    f32 progress;
    f32 weight;

    lookupHmtTextureByName(actor->unk30, D_mission_overlay_800A7FB0, arg1, buf, 0, 0);
    if (arg1 != 3) {
        setObjectSubstructF10IfReady(actor->unk38, 0.033333335f, 0);
        if (arg1 == 0) {
            state->unk10[0] = 0;
        }
    }
    weight = (D_main_bss_80137CE4 + actor->unk34->u.gun.unkF4)[0];
    if (weight != 0.0f) {
        resolveNpcAttachmentPos(actor->unk38, buf, D_mission_overlay_8010ABA0[actor->unkB2].val[0], weight);
    }
    if (tickProgressChannel(actor->unk38, buf, 0, &progress) == 1) {
        triggerCueWithSlotEffect(actor->unk38, 2, buf, D_mission_overlay_8010ABA0[actor->unkB2].pos[0], 0,
                                 D_mission_overlay_8010ABA0[actor->unkB2].val[0], progress);
        play3DSoundEvent(0, (struct Unk3DVecCopy *)actor, (struct Unk3DVecCopy *)actor->unk24, 15.0f, 0.31f, 0, 0x1D, 0x6E, 0x28);
    }
    return 0;
}

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/npc_train_car", D_mission_overlay_800A7FB8);

s32 playAttachmentMaterialSoundVariantB(struct D_80130BB8_type *arg0, s32 arg1) {
    struct AttachActor *actor = arg0->unk04;
    struct AttachState *state = actor->unk38->unk1A8;
    u8 buf[0x30];
    f32 progress;
    f32 weight;

    lookupHmtTextureByName(actor->unk30, D_mission_overlay_800A7FB8, arg1, buf, 0, 0);
    if (arg1 == 0) {
        setObjectSubstructF10IfReady(actor->unk38, 0.033333335f, 1);
        state->unk10[1] = 0;
    }
    weight = (D_main_bss_80137CE4 + actor->unk34->u.gun.unkF4)[0];
    if (weight != 0.0f) {
        resolveNpcAttachmentPos(actor->unk38, buf, D_mission_overlay_8010ABA0[actor->unkB2].val[1], weight);
    }
    if (tickProgressChannel(actor->unk38, buf, (void *)1, &progress) == 1) {
        triggerCueWithSlotEffect(actor->unk38, 2, buf, D_mission_overlay_8010ABAC[actor->unkB2], 0,
                                 /* index-first, for the target's addu order */
                                 (actor->unkB2 + D_mission_overlay_8010ABAC)[0][7], progress);
        play3DSoundEvent(0, (struct Unk3DVecCopy *)actor, (struct Unk3DVecCopy *)actor->unk24, 15.0f, 0.3f, 0, 0xD, 0x6E, 0x28);
    }
    return 0;
}

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/npc_train_car", D_mission_overlay_800A7FC0);

s32 playAttachmentCueWithSlotIter(struct D_80130BB8_type *arg0) {
    struct AttachActor *actor = arg0->unk04;
    struct AttachState *state = actor->unk38->unk1A8;
    u8 buf[0x30];
    struct AttachCueEvent event;
    f32 progress;
    s32 hit;
    u16 slot;

    lookupHmtTextureByName(actor->unk30, D_mission_overlay_800A7FC0, actor->unkB6, buf, 0, 0);
    actor->unkB6 = (actor->unkB6 + 1) % 5;
    hit = tickProgressChannel(actor->unk38, buf, state->unkB4, &progress);
    if (hit == 1) {
        event.unk0 = 0;
        event.unk2 = getObjectNpcTypeId((struct UnkObjectNpcOwner *)actor->unk38);
        event.unk4 = 0.033333335f;
        event.unk8 = 5.0f;
        event.unkC = 6.0f;
        event.unk10 = 10.0f;
        event.unk14 = hit;
        slot = triggerCueWithSlotEffect(actor->unk38, 0xB, buf, NULL, 0, D_mission_overlay_8010ABA0[actor->unkB2].val[2],
                                        progress);
        if (slot != 0xFFFF) {
            slotDispatcherIter(slot, 0xA, &event);
        }
        play3DSoundEvent(0, (struct Unk3DVecCopy *)actor, (struct Unk3DVecCopy *)actor->unk24, 15.0f, 0.3f, 0, 0x30, 0x6E, 0x28);
    }
    return 0;
}

s32 playDualTextureAttachmentCue(struct D_80130BB8_type *arg0, s32 arg1, s32 mode) {
    struct AttachActor *actor = arg0->unk04;
    struct AttachState *state = actor->unk38->unk1A8;
    u8 buf0[0x30];
    u8 buf1[0x30];
    u8 extra[0x30];
    AttVec3 saved;
    f32 progress0;
    f32 progress1;
    f32 weight;
    u8 ok;

    lookupHmtTextureByName(actor->unk30, (mode == 0) ? D_mission_overlay_800A7FB0 : D_mission_overlay_800A7FB8, 0, buf0,
                           (s32)extra, 0);
    lookupHmtTextureByName(actor->unk30, (mode == 0) ? D_mission_overlay_800A7FB0 : D_mission_overlay_800A7FB8, 1, buf1,
                           (s32)extra, 1);
    weight = (D_main_bss_80137CE4 + actor->unk34->u.gun.unkF4)[0];
    if (weight != 0.0f) {
        resolveNpcAttachmentPos(actor->unk38, buf0, D_mission_overlay_8010ABA0[actor->unkB2].val[mode], weight);
        resolveNpcAttachmentPos(actor->unk38, buf1, D_mission_overlay_8010ABA0[actor->unkB2].val[mode], weight);
    }
    if (mode == 0) {
        ok = tickProgressChannel(actor->unk38, buf0, 0, &progress0) == 1 &&
             tickProgressChannel(actor->unk38, buf1, 0, &progress1) == 1;
    } else {
        saved = actor->unkC;
        actor->unkC.v[0] = -actor->unkC.v[0];
        actor->unkC.v[1] = -actor->unkC.v[1];
        actor->unkC.v[2] = -actor->unkC.v[2];
        ok = tickProgressChannel(actor->unk38, buf0, (void *)1, &progress0) == 1 &&
             tickProgressChannel(actor->unk38, buf1, (void *)1, &progress1) == 1;
        actor->unkC = saved;
    }
    if (ok == 1) {
        state->unk10[mode] = 0;
        triggerCueWithSlotEffect(actor->unk38, 2, buf0, D_mission_overlay_8010ABA0[actor->unkB2].pos[mode], 0,
                                 D_mission_overlay_8010ABA0[actor->unkB2].val[mode], progress0);
        triggerCueWithSlotEffect(actor->unk38, 2, buf1, D_mission_overlay_8010ABA0[actor->unkB2].pos[mode], 0,
                                 D_mission_overlay_8010ABA0[actor->unkB2].val[mode], progress1);
        play3DSoundEvent(0, (struct Unk3DVecCopy *)actor, (struct Unk3DVecCopy *)actor->unk24, 15.0f, 0.3f, 0, 0xD, 0x6E, 0x28);
    }
    return 0;
}

s32 playAttachmentMaterialSoundSimple(struct D_80130BB8_type *arg0) {
    struct AttachActor *actor = arg0->unk04;
    struct AttachState *state = actor->unk38->unk1A8;
    u8 buf[0x30];
    AttVec3 saved;
    f32 progress;
    f32 weight;
    u8 hit;

    saved = actor->unkC;
    actor->unkC.v[0] = -actor->unkC.v[0];
    actor->unkC.v[1] = -actor->unkC.v[1];
    actor->unkC.v[2] = -actor->unkC.v[2];
    lookupHmtTextureByName(actor->unk30, D_mission_overlay_800A7FC0, actor->unkB6, buf, 0, 0);
    weight = (D_main_bss_80137CE4 + actor->unk34->u.gun.unkF4)[0];
    if (weight != 0.0f) {
        resolveNpcAttachmentPos(actor->unk38, buf, D_mission_overlay_8010ABA0[actor->unkB2].val[2], weight);
    }
    hit = tickProgressChannel(actor->unk38, buf, state->unkB4, &progress);
    actor->unkC = saved;
    actor->unkB6 ^= 1;
    if (hit == 1) {
        triggerCueWithSlotEffect(actor->unk38, 0xB, buf, NULL, 0, D_mission_overlay_8010ABA0[actor->unkB2].val[2],
                                 progress);
        play3DSoundEvent(0, (struct Unk3DVecCopy *)actor, (struct Unk3DVecCopy *)actor->unk24, 15.0f, 0.3f, 0, 0x30, 0x6E, 0x28);
    }
    return 0;
}

typedef struct {
    f32 m[4][3];
} AttMat;

extern s32 gObjectiveCounts[0x80];
extern u8 gObjectiveBooleans[0x80];
void transformVec3ByMat34(Mat4x3, f32 *, f32 *);

void transformCraftAnchorsAndApplySubFx(struct AttachActor *actor, f32 dt) {
    struct AttachState *state;
    s32 i;
    s32 kind;
    s32 c7;
    u8 vis;
    AttMat saved;
    AttMat mtx;
    AttVec3 savedFwd;
    struct CraftTemplate *tmpl;

    kind = actor->unkB2;
    if (kind < 5) {
        if (kind >= 2) {
            return;
        }
    }
    {
        state = actor->unk38->unk1A8;
        for (i = 0; (actor->unkB2 == 0) ? i < 2 : i < 3; i++) {

            if (isPendingChildNpcActive((struct UnkPendingChildHolder *)actor->unk38) != 1) {
                continue;
            }
            vis = 0;
            /* The actor's first 0x30 bytes are its frame (unk0, unkC, unk18, unk24 rows), copied as one block.
               Kept as a cast: C89 has no anonymous union to give AttachActor a matrix view of those rows. */
            saved = *(AttMat *)actor;
            buildRotationMatrixSlot0(mtx.m, actor->unk98[i]);
            composeRotationMatrixSlot1(mtx.m, actor->unk8C[i]);
            transformVec3ByMat34(mtx.m, saved.m[1], actor->unkC.v);
            transformVec3ByMat34(mtx.m, saved.m[2], actor->unk18.v);
            switch (actor->unkB2) {
            case 0:
                if (i == 0) {
                    vis = validateActorTargetLOS((struct UnkLosActor *)actor->unk38);
                } else if (i == 1) {
                    vis = evaluateTargetTrackingVisibility((struct UnkLosActor *)actor->unk38,
                                                           (D_main_bss_80137CE4 + actor->unk34->u.gun.unkF4)[4],
                                                           (D_main_bss_80137CE4 + actor->unk34->u.gun.unkF4)[3]);
                }
                break;
            case 1:
                if (i == 0) {
                    vis = validateActorTargetLOS((struct UnkLosActor *)actor->unk38);
                } else {
                    savedFwd = actor->unkC;
                    actor->unkC.v[0] = -actor->unkC.v[0];
                    actor->unkC.v[1] = -actor->unkC.v[1];
                    actor->unkC.v[2] = -actor->unkC.v[2];
                    vis = evaluateTargetTrackingVisibility((struct UnkLosActor *)actor->unk38,
                                                           (D_main_bss_80137CE4 + actor->unk34->u.gun.unkF4)[4],
                                                           (D_main_bss_80137CE4 + actor->unk34->u.gun.unkF4)[3]);
                    actor->unkC = savedFwd;
                }
                break;
            default:
                continue;
            }
            if (vis == 1) {
                switch (i) {
                case 0:
                    applyToObjectSubstructByFlag((u8 *)actor->unk38, dt, 0, 0);
                    break;
                case 1:
                    applyToObjectSubstructByFlag((u8 *)actor->unk38, dt, 0, 1);
                    break;
                case 2:
                    tickObjectAnimSubstruct(actor->unk38, state->unkB4, dt, 0.0f);
                    break;
                }
            }
            *(AttMat *)actor = saved;
        }
        if (actor->unkB2 == 0) {
            tmpl = actor->unk34;
            if (tmpl->u.gun.u11C.engine.unk128 != 0 && gObjectiveBooleans[tmpl->u.gun.u11C.engine.unk128 - 1] == 0) {
                return;
            }
            if (tmpl->u.gun.u11C.engine.unk12C != 0 &&
                gObjectiveCounts[tmpl->u.gun.u11C.engine.unk12C - 1] < tmpl->u.gun.u11C.engine.unk130) {
                return;
            }
            if (state->unkB3 == 0) {
                state->unkB3 = 1;
                initActorMotionParams((struct UnkActorMotion *)actor->unk38, 180.0f,
                                      (D_main_bss_80137CE4 + actor->unk34->u.gun.unkD0)[1],
                                      (D_main_bss_80137CE4 + actor->unk34->u.gun.unkD0)[3],
                                      (D_main_bss_80137CE4 + actor->unk34->u.gun.unkD0)[4]);
                setPoolEntryPhaseAndMarkActive(actor->unkC8, 5000.0f, 0);
                actor->unkC7 = 0;
            }
            c7 = actor->unkC7;
            if (c7 == 3) {
                setPoolEntryPhase(actor->unkC8, 0.0f);
                actor->unkC7++;
            } else if (c7 != 4) {
                actor->unkC7 = c7 + 1;
            }
            tickObjectAnimSubstruct(actor->unk38, state->unkB4, dt, 0.0f);
        }
    }
}

struct DebrisDef {
    char *unk0[3];  /* 0x00: limb material names (the 3C, 48 and 54 parts) */
    char *unkC[3];
    char *unk18[3];
    AttVec3 unk24[3];
    f32 unk48[3];
    f32 unk54[3];
    f32 unk60[3];
    f32 unk6C[3];
    f32 unk78[3];
    f32 unk84[3];
};

extern struct DebrisDef D_mission_overlay_8010AC90[];
extern AttVec3 D_mission_overlay_8010AB08;
void mat34CrossRowsAndCopyPos(void *, struct AttachActor *, f32);
void vec3Cross(f32 *, f32 *, f32 *);

static inline f32 craftSignedYaw(AttVec3 *v) {
    AttVec3 cross;
    AttVec3 ref;
    AttVec3 cur;
    f32 angle;

    angle = constMinusSinfApprox(vec3Dot(D_mission_overlay_8010AB08.v, v->v) /
                                 (vec3Length(D_mission_overlay_8010AB08.v) * vec3Length(v->v))) *
            57.29578f;
    ref = D_mission_overlay_8010AB08;
    ref.v[1] = 0.0f;
    cur = *v;
    cur.v[1] = 0.0f;
    vec3Cross(cross.v, ref.v, cur.v);
    if (0.0f <= cross.v[1]) {
        return angle;
    }
    return -angle;
}

static inline f32 craftSignedPitch(AttVec3 *v) {
    f32 angle;

    angle = constMinusSinfApprox(vec3Dot(D_mission_overlay_8010AB08.v, v->v) /
                                 (vec3Length(D_mission_overlay_8010AB08.v) * vec3Length(v->v))) *
            57.29578f;
    if (v->v[1] <= 0.0f) {
        return angle;
    }
    return -angle;
}

void tickCraftSplineOrientation(struct AttachActor *actor, f32 dt) {
    AttMat m;
    AttMat inv;
    AttVec3 dir;
    AttVec3 local;
    u8 meshBuf[0x30];
    AttVec3 axis;
    f32 quat[4];
    AttMat m2;
    AttVec3 flat;
    f32 quat2[4];
    struct AttachState *state;
    u8 hit;
    u8 big;
    s32 i;
    f32 angle;
    f32 result;
    f32 limit;

    state = actor->unk38->unk1A8;
    for (i = 0; (actor->unkB2 == 0) ? i < 2 : i < 3; i++) {
        mat34CrossRowsAndCopyPos(m.m, actor, 1.0f);
        mat3x3InverseInto(inv.m, m.m);
        hit = isPendingChildNpcActive((struct UnkPendingChildHolder *)actor->unk38);
        if (hit == 1 && computeActorAnchorDeltaAfterLOS((struct UnkLosActor *)actor->unk38) == 1) {
            transformVec3ByMat34(inv.m, getObjectMeshTransformOrLocal(actor->unk38, meshBuf), local.v);
            local.v[0] = 0.0f;
            local.v[1] += D_mission_overlay_8010AC90[actor->unkB2].unk24[i].v[1] * actor->unk88;
            local.v[2] += D_mission_overlay_8010AC90[actor->unkB2].unk24[i].v[2] * actor->unk88;
            vec3NormalizeInto(dir.v, local.v);
            buildRotationMatrixSlot0(m.m, actor->unk98[i]);
            composeRotationMatrixSlot1(m.m, actor->unk8C[i]);
            transformVec3ByMat34(m.m, D_mission_overlay_8010AB08.v, local.v);
            angle = constMinusSinfApprox(vec3Dot(local.v, dir.v)) * 57.29578f;
            if (angle > 0.001f) {
                big = 0;
                if (angle > 10.0f) {
                    big = 1;
                }
                limit = state->unk8 * (dt * 30.0f);
                if (limit < angle) {
                    angle = limit;
                }
                vec3Cross(axis.v, local.v, dir.v);
                normalize_vector(axis.v);
                quatFromAxisAngle(quat, axis.v, angle);
                rotateVec3ByQuat(quat, local.v, dir.v);
                actor->unk8C[i] = 0.0f;
                result = craftSignedPitch(&dir);
                actor->unk98[i] = result;
                if (D_mission_overlay_8010AC90[actor->unkB2].unk6C[i] < result) {
                    actor->unk98[i] = D_mission_overlay_8010AC90[actor->unkB2].unk6C[i];
                    big = 0;
                } else if (result < D_mission_overlay_8010AC90[actor->unkB2].unk78[i]) {
                    actor->unk98[i] = D_mission_overlay_8010AC90[actor->unkB2].unk78[i];
                    big = 0;
                }
                if (big) {
                    struct AttachState *st = actor->unk38->unk1A8;
                    if (st->unkB0 == 0) {
                        st->unkB0 = 1;
                        play3DSoundEventVariant(st->unk28, actor, actor->unk24, 8.0f, 0.1f, 7, 0x27, 1, 0x6E, 0x28);
                    }
                }
            } else {
                struct AttachState *st = actor->unk38->unk1A8;
                if (st->unkB0 == 1) {
                    st->unkB0 = 0;
                    factor5RemoveListNode(st->unk28);
                }
            }
        } else {
            buildRotationMatrixSlot0(m2.m, actor->unk98[i]);
            composeRotationMatrixSlot1(m2.m, actor->unk8C[i]);
            transformVec3ByMat34(m2.m, D_mission_overlay_8010AB08.v, quat);
            angle = constMinusSinfApprox(vec3Dot(D_mission_overlay_8010AB08.v, quat)) * 57.29578f;
            if (angle > 0.001f) {
                if (angle > 10.0f) {
                    struct AttachState *st = actor->unk38->unk1A8;
                    if (st->unkB0 == 0) {
                        st->unkB0 = 1;
                        play3DSoundEventVariant(st->unk28, actor, actor->unk24, 8.0f, 0.1f, 7, 0x27, 1, 0x6E, 0x28);
                    }
                }
                limit = state->unk8 * (dt * 30.0f);
                if (limit < angle) {
                    angle = limit;
                }
                vec3Cross(flat.v, quat, D_mission_overlay_8010AB08.v);
                normalize_vector(flat.v);
                quatFromAxisAngle(quat2, flat.v, angle);
                rotateVec3ByQuat(quat2, quat, axis.v);
                flat.v[1] = 0.0f;
                flat.v[0] = axis.v[0];
                flat.v[2] = axis.v[2];
                angle = craftSignedYaw(&flat);
                buildRotationMatrixSlot1(m2.m, -angle);
                transformVec3ByMat34(m2.m, axis.v, flat.v);
                flat.v[0] = 0.0f;
                actor->unk8C[i] = angle;
                actor->unk98[i] = craftSignedPitch(&flat);
            } else {
                struct AttachState *st = actor->unk38->unk1A8;
                if (st->unkB0 == 1) {
                    st->unkB0 = 0;
                    factor5RemoveListNode(st->unk28);
                }
            }
        }
    }
}

void tickCraftSplineOrientationDual(struct AttachActor *actor, f32 dt) {
    AttMat m;
    AttMat inv;
    AttVec3 dir;
    AttVec3 local;
    u8 meshBuf[0x30];
    struct AttachState *state;
    s32 kind;
    s32 i;
    s16 ok;
    u8 big;
    f32 angle;
    f32 result;
    f32 limit;

    kind = actor->unkB2;
    state = actor->unk38->unk1A8;
    if (kind < 5) {
        if (kind >= 2) {
            return;
        }
    }
    if (kind == 0) {
        tickCraftSplineOrientation(actor, dt);
        return;
    }
    for (i = 0; i < 3; i++) {
        mat34CrossRowsAndCopyPos(m.m, actor, 1.0f);
        mat3x3InverseInto(inv.m, m.m);
        if (actor->unkB2 != 1) {
            return;
        }
        switch (i) {
        case 0:
            ok = isPendingChildNpcActive((struct UnkPendingChildHolder *)actor->unk38) == 1 && computeActorAnchorDeltaAfterLOS((struct UnkLosActor *)actor->unk38) == 1;
            break;
        case 1:
        case 2:
            ok = 0;
            dir = actor->unkC;
            actor->unkC.v[0] = -actor->unkC.v[0];
            actor->unkC.v[1] = -actor->unkC.v[1];
            actor->unkC.v[2] = -actor->unkC.v[2];
            if (isPendingChildNpcActive((struct UnkPendingChildHolder *)actor->unk38) == 1) {
                ok = (u8)evaluateTargetTrackingVisibility((struct UnkLosActor *)actor->unk38,
                                                          (D_main_bss_80137CE4 + actor->unk34->u.gun.unkF4)[2],
                                                          (D_main_bss_80137CE4 + actor->unk34->u.gun.unkF4)[1]) == 1;
            }
            actor->unkC = dir;
            break;
        default:
            continue;
        }
        if (ok == 1) {
            AttVec3 axis;
            f32 quat[4];

            transformVec3ByMat34(inv.m, getObjectMeshTransformOrLocal(actor->unk38, meshBuf), local.v);
            local.v[0] += D_mission_overlay_8010AC90[actor->unkB2].unk24[i].v[0] * actor->unk88;
            local.v[1] += D_mission_overlay_8010AC90[actor->unkB2].unk24[i].v[1] * actor->unk88;
            local.v[2] += D_mission_overlay_8010AC90[actor->unkB2].unk24[i].v[2] * actor->unk88;
            vec3NormalizeInto(dir.v, local.v);
            buildRotationMatrixSlot0(m.m, actor->unk98[i] + D_mission_overlay_8010AC90[actor->unkB2].unk48[i]);
            composeRotationMatrixSlot1(m.m, actor->unk8C[i]);
            transformVec3ByMat34(m.m, D_mission_overlay_8010AB08.v, local.v);
            angle = constMinusSinfApprox(vec3Dot(local.v, dir.v)) * 57.29578f;
            if (angle > 0.001f) {
                big = 0;
                if (angle > 10.0f) {
                    big = 1;
                }
                limit = state->unk8 * (dt * 30.0f);
                if (limit < angle) {
                    angle = limit;
                }
                vec3Cross(axis.v, local.v, dir.v);
                normalize_vector(axis.v);
                quatFromAxisAngle(quat, axis.v, angle);
                rotateVec3ByQuat(quat, local.v, dir.v);
                axis.v[1] = 0.0f;
                axis.v[0] = dir.v[0];
                axis.v[2] = dir.v[2];
                angle = craftSignedYaw(&axis);
                buildRotationMatrixSlot1(m.m, -angle + D_mission_overlay_8010AC90[actor->unkB2].unk48[i]);
                transformVec3ByMat34(m.m, dir.v, axis.v);
                axis.v[0] = 0.0f;
                actor->unk8C[i] = angle + D_mission_overlay_8010AC90[actor->unkB2].unk48[i];
                result = craftSignedPitch(&axis);
                actor->unk98[i] = result + D_mission_overlay_8010AC90[actor->unkB2].unk48[i];
                if (D_mission_overlay_8010AC90[actor->unkB2].unk48[i] == 0.0f) {
                    if (actor->unk8C[i] > D_mission_overlay_8010AC90[actor->unkB2].unk54[i]) {
                        actor->unk8C[i] = D_mission_overlay_8010AC90[actor->unkB2].unk54[i];
                        big = 0;
                    } else if (actor->unk8C[i] < D_mission_overlay_8010AC90[actor->unkB2].unk60[i]) {
                        actor->unk8C[i] = D_mission_overlay_8010AC90[actor->unkB2].unk60[i];
                        big = 0;
                    }
                    if (D_mission_overlay_8010AC90[actor->unkB2].unk6C[i] < actor->unk98[i]) {
                        actor->unk98[i] = D_mission_overlay_8010AC90[actor->unkB2].unk6C[i];
                        big = 0;
                    } else if (actor->unk98[i] < D_mission_overlay_8010AC90[actor->unkB2].unk78[i]) {
                        actor->unk98[i] = D_mission_overlay_8010AC90[actor->unkB2].unk78[i];
                        big = 0;
                    }
                } else {
                    if (actor->unk8C[i] > 180.0f) {
                        if (D_mission_overlay_8010AC90[actor->unkB2].unk54[i] < 360.0f - actor->unk8C[i]) {
                            actor->unk8C[i] = 360.0f - D_mission_overlay_8010AC90[actor->unkB2].unk54[i];
                            big = 0;
                        }
                    } else if (D_mission_overlay_8010AC90[actor->unkB2].unk54[i] < actor->unk8C[i]) {
                        actor->unk8C[i] = D_mission_overlay_8010AC90[actor->unkB2].unk54[i];
                        big = 0;
                    }
                    if (actor->unk98[i] > 180.0f) {
                        if (D_mission_overlay_8010AC90[actor->unkB2].unk6C[i] < 360.0f - actor->unk98[i]) {
                            actor->unk98[i] = 360.0f - D_mission_overlay_8010AC90[actor->unkB2].unk6C[i];
                            big = 0;
                        }
                    } else if (-actor->unk98[i] < D_mission_overlay_8010AC90[actor->unkB2].unk78[i]) {
                        actor->unk98[i] = -D_mission_overlay_8010AC90[actor->unkB2].unk78[i];
                        big = 0;
                    }
                }
                if (big) {
                    struct AttachState *st = actor->unk38->unk1A8;
                    if (st->unkB0 == 0) {
                        st->unkB0 = 1;
                        play3DSoundEventVariant(st->unk28, actor, actor->unk24, 8.0f, 0.1f, 7, 0x27, 1, 0x6E, 0x28);
                    }
                }
            } else {
                struct AttachState *st = actor->unk38->unk1A8;
                if (st->unkB0 == 1) {
                    st->unkB0 = 0;
                    factor5RemoveListNode(st->unk28);
                }
            }
        } else {
            AttMat m2;
            AttVec3 rotated;
            AttVec3 tvec;
            AttVec3 flat;
            f32 quat2[4];

            buildRotationMatrixSlot0(m2.m, actor->unk98[i]);
            composeRotationMatrixSlot1(m2.m, actor->unk8C[i]);
            transformVec3ByMat34(m2.m, D_mission_overlay_8010AB08.v, tvec.v);
            angle = constMinusSinfApprox(vec3Dot(D_mission_overlay_8010AB08.v, tvec.v)) * 57.29578f;
            if (angle > 0.001f) {
                if (angle > 10.0f) {
                    struct AttachState *st = actor->unk38->unk1A8;
                    if (st->unkB0 == 0) {
                        st->unkB0 = 1;
                        play3DSoundEventVariant(st->unk28, actor, actor->unk24, 8.0f, 0.1f, 7, 0x27, 1, 0x6E, 0x28);
                    }
                }
                limit = state->unk8 * (dt * 30.0f);
                if (limit < angle) {
                    angle = limit;
                }
                vec3Cross(flat.v, tvec.v, D_mission_overlay_8010AB08.v);
                normalize_vector(flat.v);
                quatFromAxisAngle(quat2, flat.v, angle);
                rotateVec3ByQuat(quat2, tvec.v, rotated.v);
                flat.v[1] = 0.0f;
                flat.v[0] = rotated.v[0];
                flat.v[2] = rotated.v[2];
                angle = craftSignedYaw(&flat);
                buildRotationMatrixSlot1(m2.m, -angle);
                transformVec3ByMat34(m2.m, rotated.v, flat.v);
                flat.v[0] = 0.0f;
                actor->unk8C[i] = angle;
                actor->unk98[i] = craftSignedPitch(&flat);
            } else {
                struct AttachState *st = actor->unk38->unk1A8;
                if (st->unkB0 == 1) {
                    st->unkB0 = 0;
                    factor5RemoveListNode(st->unk28);
                }
            }
        }
    }
}

extern struct {
    s32 count;
    struct CraftTemplate **ptrs;
} *D_main_bss_801375D8;

/* The first link of a dat item's self-relative list. */
#define DAT_REL_LINKS(list) ((struct DatLink *)((u8 *)&(list) + (list).offset))

void tickTrainCarStateMachine(struct AttachActor *car) {
    struct CraftTemplate *e;
    struct DatLink *link;
    s32 i;
    s32 more;

    if (car->unkFD != 0) {
        return;
    }
    if (--car->unkFC > 0) {
        return;
    }
    car->unkFD = 1;
    if (car->unkB2 == 0) {
        e = car->unk34;
        if (e->u.gun.u11C.engine.next.count == 0) {
            car->unkFA = 0;
            return;
        }
        link = DAT_REL_LINKS(e->u.gun.u11C.engine.next);
    } else {
        e = car->unk34;
        if (e->u.rebel.next.count == 0) {
            car->unkFA = 0;
            return;
        }
        link = DAT_REL_LINKS(e->u.rebel.next);
    }
    i = 0;
    more = 1;
    for (; i < 16; i++) {
        if (more == 0) {
            break;
        }
        e = D_main_bss_801375D8->ptrs[link->idx];
        car->unkCA[i] = e->unk6;
        car->unkEA[i] = 1;
        switch (e->type) {
        case 0x2F:
            more = e->u.gun.u11C.engine.next.count;
            link = DAT_REL_LINKS(e->u.gun.u11C.engine.next);
            break;
        case 0x30:
            more = e->u.gun.u11C.next.count;
            link = DAT_REL_LINKS(e->u.gun.u11C.next);
            break;
        case 0x34:
            more = e->u.rebel.next.count;
            link = DAT_REL_LINKS(e->u.rebel.next);
            break;
        case 0x31:
        case 0x35:
            more = e->u.next.count;
            link = DAT_REL_LINKS(e->u.next);
            break;
        }
    }
    car->unkFA = i;
}

/* The limb part's local matrix, built from its mesh node's pivot/scale/rotation flags (as in 56F50). */
static inline void debrisBoneBegin(Mat4x3 m, struct meshdef0 *bone) {
    clearVec4QuadStruct(m);
    if (bone->flags & 1) {
        addVec3At0x24(m, -bone->somevector0[0], -bone->somevector0[1], -bone->somevector0[2]);
    }
    if (bone->flags & 2) {
        applyScaleToMat3x4(m, bone->somevector1[0], bone->somevector1[1], bone->somevector1[2]);
    }
    if (bone->flags & 4) {
        composeQuatToMat3x4(m, bone->somequat0);
    }
}

static inline void debrisBoneEnd(Mat4x3 m, struct meshdef0 *bone) {
    if ((bone->flags & 9) == 9) {
        addVec3At0x24(m, bone->somevector2[0] + bone->somevector0[0], bone->somevector2[1] + bone->somevector0[1],
                      bone->somevector2[2] + bone->somevector0[2]);
    } else if ((bone->flags & 9) == 8) {
        addVec3At0x24(m, bone->somevector2[0], bone->somevector2[1], bone->somevector2[2]);
    } else if (bone->flags & 1) {
        addVec3At0x24(m, bone->somevector0[0], bone->somevector0[1], bone->somevector0[2]);
    }
}

/* dt is unused, but npcTrainCarUpdate passes it (mfc1 a1). */
void buildDebrisTransformStack(struct AttachActor *actor, f32 dt) {
    struct AttachState *state = actor->unk38->unk1A8;
    f32 (*m)[3];
    struct meshdef0 *bone;
    s32 i;

    if (getNpcCurrentHealth(actor->unk38) > 0) {
        for (i = 0; i < 3; i++) {
            if (actor->unk3C[i] != NULL) {
                m = actor->unk3C[i]->mtx;
                bone = actor->unk60[i];
                debrisBoneBegin(m, bone);
                composeRotationMatrixSlot1(m, actor->unk8C[i]);
                debrisBoneEnd(m, bone);
            }
            if (actor->unk48[i] != NULL) {
                m = actor->unk48[i]->mtx;
                bone = actor->unk6C[i];
                debrisBoneBegin(m, bone);
                if (actor->unk54[i] == NULL) {
                    addVec3At0x24(m, 0.0f, 0.0f,
                                  -state->unk1C[i] * D_mission_overlay_8010AC90[actor->unkB2].unk84[i]);
                }
                composeRotationMatrixSlot0(m, actor->unk98[i]);
                debrisBoneEnd(m, bone);
            }
            if (actor->unk54[i] != NULL) {
                m = actor->unk54[i]->mtx;
                bone = actor->unk78[i];
                debrisBoneBegin(m, bone);
                addVec3At0x24(m, 0.0f, 0.0f, -state->unk1C[i] * D_mission_overlay_8010AC90[actor->unkB2].unk84[i]);
                debrisBoneEnd(m, bone);
            }
        }
    }
    mat34CrossRowsAndCopyPos(actor->unk30->meshdef0[0].mtx, actor, actor->unk88);
}



extern u8 D_main_bss_80138058[];
void vec3Cross(f32 *, f32 *, f32 *);
void orthonormalizeFrame(void *);
f32 wrapAngleToCyclicRange(f32, f32, void *, s32);

static inline f32 fabsfAsm(f32 x) { f32 r; __asm__ volatile("abs.s %0,%1" : "=f"(r) : "f"(x)); return r; }

s32 slerpFrameTowardTargetAxis(struct AttachActor *frame, f32 dt) {
    AttVec3 target = { { 0.0f, 1.0f, 0.0f } };
    f32 axisQuat[4];
    AttVec3 axis;
    f32 cardQuat[4];
    f32 rot[4];
    f32 angle;

    angle = constMinusSinfApprox(vec3Dot(target.v, frame->unkC.v));
    angle *= 57.29578f;
    if (fabsfAsm(angle) > 1.0f) {
        vec3Cross(axis.v, frame->unkC.v, target.v);
        if (vec3Length(axis.v) > 0.00001f) {
            if (angle < 0.0f) {
                quatFromAxisAngle(axisQuat, axis.v, (angle < -5.0f) ? -5.0f : angle);
            } else if (angle > 0.0f) {
                quatFromAxisAngle(axisQuat, axis.v, (angle > 5.0f) ? 5.0f : angle);
            }
            quatFromCardinalAxis(cardQuat, frame->unkC4, frame->unkBC);
            frame->unkBC += dt * 10.0f;
            quatMultiply(cardQuat, axisQuat, rot);
            rotateVec3ByQuat(rot, frame->unkC.v, axis.v);
            frame->unkC = axis;
            rotateVec3ByQuat(rot, frame->unk18.v, axis.v);
            frame->unk18 = axis;
            orthonormalizeFrame(frame);
        }
    }
    frame->unkB8 += dt * 0.6f;
    frame->unk24[1] += frame->unkB8;
    frame->unk0[0] += frame->unk24[0] * dt;
    frame->unk0[1] += frame->unk24[1] * dt;
    frame->unk0[2] += frame->unk24[2] * dt;
    angle = wrapAngleToCyclicRange(frame->unk0[0], frame->unk0[2], D_main_bss_80138058, 0);
    if (angle <= frame->unk0[1]) {
        frame->unk0[1] = angle;
        return 1;
    }
    return 0;
}

struct D_main_bss_801394E8_type *walkMeshdef0List(char *);

/* Swaps a destroyed car's mesh for its wreck. An inline defined here: its strings sit before
   tickWalkerCraftWithLimbsAndDestruction's literals in .rodata. */
static inline void trainCarSwapToWreckMesh(struct AttachActor *ctx) {
    releaseMeshAsset(ctx->unk30);
    if (ctx->unkB2 == 3 || ctx->unkB2 == 4) {
        ctx->unk30 = walkMeshdef0List("r_tr_dst");
    } else {
        ctx->unk30 = walkMeshdef0List("tr_destro");
    }
    getNpcContextByIndex(ctx->unk38->unk198)->unk0C = (u32)ctx->unk30;
    mat34CrossRowsAndCopyPos(ctx->unk30->meshdef0[0].mtx, ctx, ctx->unk88);
}

struct WalkerBurstTemplate {
    f32 unk00;
    f32 unk04[3];
    f32 unk10;
    f32 unk14;
    f32 unk18;
    u8 pad1C[0x38 - 0x1C];
    f32 unk38;
    s16 unk3C;
    s16 unk3E;
    f32 unk40;
    u8 pad44[0x48 - 0x44];
    f32 unk48;
    u8 pad4C[0x54 - 0x4C];
    f32 unk54;
    f32 unk58;
    u8 pad5C[0x64 - 0x5C];
    s32 unk64;
    s32 unk68;
    u8 unk6C;
    u8 unk6D;
    u8 pad6E[2];
    s16 unk70;
    s16 unk72;
    u8 pad74[4];
    s32 unk78;
    u16 unk7C;
    u8 pad7E[2];
};

extern s32 D_main_bss_80130C04;
extern s32 D_main_bss_80130C08;

void tickWalkerCraftWithLimbsAndDestruction(struct AttachActor *arg0) {
    struct WalkerBurstTemplate tmpl;
    f32 offset[3];
    u16 idx;
    f32 zero = 0.0f;

    initNpcContextFromTransform(&tmpl, arg0, 0);
    tmpl.unk6C = 2;
    tmpl.unk6D = 0x10;
    tmpl.unk70 = 0x80;
    tmpl.unk72 = 0x400;
    tmpl.unk64 = D_main_bss_80130C08 + 0x18;
    tmpl.unk14 = -3.0f;
    tmpl.unk3C = 0;
    tmpl.unk3E = 0;
    tmpl.unk68 = D_main_bss_80130C04;
    tmpl.unk58 = 1.0f;
    tmpl.unk7C |= 2;
    tmpl.unk18 = zero;
    tmpl.unk10 = zero;
    tmpl.unk40 = 4.0f;
    tmpl.unk38 = 0.1f;
    tmpl.unk54 = 0.8f;
    tmpl.unk48 = 1.0f;
    tmpl.unk78 |= 0x09000000;
    idx = spawnRandomBurstNpcVariantWrapper(&tmpl);
    offset[0] = zero;
    offset[2] = zero;
    offset[1] = -0.1f;
    assignNpcTargetAndPosition(idx, arg0->unk38->unk198, offset, 0.3f);
    idx = spawnRandomBurstNpcVariantWrapper(&tmpl);
    offset[0] = zero;
    offset[1] = -0.1f;
    offset[2] = -0.6f;
    assignNpcTargetAndPosition(idx, arg0->unk38->unk198, offset, 0.3f);
    idx = spawnRandomBurstNpcVariantWrapper(&tmpl);
    offset[0] = zero;
    offset[1] = -0.1f;
    offset[2] = 0.6f;
    assignNpcTargetAndPosition(idx, arg0->unk38->unk198, offset, 0.3f);
}

/* Path parameters per car kind (D_mission_overlay_8010AB14, stride 0x1C). */
struct CraftPathDef {
    f32 unk00; /* 0x00: path unk14 */
    f32 unk04; /* 0x04: path unk10 */
    f32 unk08; /* 0x08 */
    f32 unk0C; /* 0x0C */
    f32 unk10; /* 0x10: path unk4, scaled */
    f32 unk14; /* 0x14: path unk18 */
    u16 unk18;
    u16 unk1A; /* 0x1A */
};

/* Message 4 (draw). */
struct CraftDrawMsg {
    struct UnkRenderCtx *render; /* 0x00 */
    s32 unk04;
    struct CraftNode **nodes;    /* 0x08 */
};

/* Message 5 (hit). */
struct CraftHitMsg {
    u16 unk00;    /* 0x00: projectile slot */
    u16 unk02;    /* 0x02: shooter */
    u16 unk04;    /* 0x04: 0xB own fire, 0xC hatch hit */
    u16 unk06;    /* 0x06: damage */
    f32 *unk08;   /* 0x08 */
};

/* Message 9: the layout after the first word depends on the sub-kind at 0x18. */
struct CraftSetMsg {
    union {
        s32 asInt;
        f32 asFloat;
    } unk00;      /* 0x00 */
    union {
        s32 asInt;
        f32 asFloat;
    } unk04;      /* 0x04 */
    union {
        struct {
            u8 unk08;
            u8 unk09;
            u8 unk0A;
        } b;
        f32 asFloat;
    } unk08;      /* 0x08 */
    f32 unk0C;    /* 0x0C */
    u8 unk10;     /* 0x10 */
    u8 pad11[7];
    u8 unk18;     /* 0x18: sub-kind */
    u8 pad19[3];
};

extern f32 D_mission_overlay_8010AB00[];
extern struct CraftPathDef D_mission_overlay_8010AB14[];
void composeEulerRotationXYZ(Mat4x3, f32, f32, f32);
void zmemcpy(u8 *, u8 *, u32);
u8 *lookupHmtMaterialByName(void *, char *, s32 *);
f32 sinf(f32);

/* The engine (kind 0) or the rebel engine (kind 3) checks the cars behind it, last first: the dead ones are told
   to fall (message 9, sub-kind 10), up to the first one still alive. */
static inline void trainCarCheckDeadCars(struct AttachActor *ctx) {
    struct CraftSetMsg set;
    s32 i;

    tickTrainCarStateMachine(ctx);
    if ((ctx->unkB2 == 0 || ctx->unkB2 == 3) && ctx->unkFD == 1) {
        for (i = ctx->unkFA - 1; i >= 0; i--) {
            if (ctx->unkEA[i] == 1) {
                if (getNpcCurrentHealth((struct UnkNpcHealth *)getNpcContextByIndex(ctx->unkCA[i])->unk10) > 0) {
                    break;
                }
                set.unk18 = 10;
                ctx->unkEA[i] = 0;
                slotDispatcherIter(ctx->unkCA[i], 9, &set);
            }
        }
    }
}

/* Bobs the car up and down. */
static inline void trainCarBob(struct AttachActor *ctx, f32 dt) {
    struct AttachState *st = ctx->unk38->unk1A8;

    st->unk0 += dt * st->unk4;
    if (st->unk0 > 1.0f) {
        st->unk0 -= 2.0f;
    }
    ctx->unk0[1] += sinf(st->unk0 * 3.1415927f) * ctx->unk34->unkA0 * 0.25f;
}

/* Stops both audio loops. */
static inline void trainCarStopAudio(struct AttachActor *ctx) {
    struct AttachState *st;

    st = ctx->unk38->unk1A8;
    if (st->unkB0 == 1) {
        st->unkB0 = 0;
        factor5RemoveListNode((void *)st->unk28);
    }
    st = ctx->unk38->unk1A8;
    if (st->unkB1 == 1) {
        st->unkB1 = 0;
        factor5RemoveListNode((void *)st->unk6C);
    }
}

s32 npcTrainCarUpdate(struct D_80130BB8_type *self, u16 msg, void *arg2) {
    struct AttachActor *ctx;
    struct CraftTemplate *tmpl;
    struct AttachState *st;
    char *name;
    f32 inv;
    f32 dt;
    f32 step;
    s32 i;
    s32 j;

    ctx = self->unk04;
    switch (msg) {
    case 1:
        ctx->unk34 = arg2;
        tmpl = arg2;
        switch (tmpl->type) {
        case 0x2F:
        default:
            ctx->unkB2 = 0;
            name = "tr_engine";
            break;
        case 0x30:
            ctx->unkB2 = 1;
            name = "tr_defense";
            break;
        case 0x31:
            ctx->unkB2 = 2;
            name = "tr_container";
            break;
        case 0x34:
            ctx->unkB2 = 3;
            name = "r_tr_engine";
            break;
        case 0x35:
            ctx->unkB2 = 4;
            name = "r_tr_cargo";
            break;
        }
        ctx->unk30 = walkMeshdef0List(name);
        ctx->unk30->unk04 = D_mission_overlay_8010AB00;
        if (ctx->unkB2 == 0) {
            ctx->unkC8 = loadAssetIntoNewSlot("trn_eng_topmain", "imp_stuff/trainhatch");
        }
        ctx->unk0[0] = tmpl->pos[0];
        ctx->unk0[1] = tmpl->pos[1];
        ctx->unk0[2] = tmpl->pos[2];
        composeEulerRotationXYZ((void *)ctx, tmpl->rot[0], tmpl->rot[1], tmpl->rot[2]);
        ctx->unk24[0] = ctx->unk24[1] = ctx->unk24[2] = 0.0f;
        inv = 1.0f / ctx->unk30->object_entry->afloat;
        ctx->unk88 = inv * tmpl->scale[0];
        initVec4TripletFromArgs(ctx->unk30->meshdef0[0].mtx, inv * tmpl->scale[0], inv * tmpl->scale[1], inv * tmpl->scale[2]);
        composeRotationMatrixSlot0(ctx->unk30->meshdef0[0].mtx, tmpl->rot[0]);
        composeRotationMatrixSlot1(ctx->unk30->meshdef0[0].mtx, tmpl->rot[1]);
        composeRotationMatrixSlot2(ctx->unk30->meshdef0[0].mtx, tmpl->rot[2]);
        addVec3At0x24(ctx->unk30->meshdef0[0].mtx, ctx->unk0[0], ctx->unk0[1], ctx->unk0[2]);
        ctx->unk84 = ctx->unk30->object_entry->afloat_list[2] * ctx->unk88;
        self->unk08 = ctx;
        self->unk0C = (u32)ctx->unk30;
        ctx->unkB0 = 0;
        for (i = 0; i < 3; i++) {
            if (D_mission_overlay_8010AC90[ctx->unkB2].unk0[i] != NULL) {
                ctx->unk3C[i] = (struct meshdef0_inner *)lookupHmtMaterialByName(
                    ctx->unk30, D_mission_overlay_8010AC90[ctx->unkB2].unk0[i],
                    (s32 *)&ctx->unk60[i]);
            } else {
                ctx->unk3C[i] = NULL;
            }
            if (D_mission_overlay_8010AC90[ctx->unkB2].unkC[i] != NULL) {
                ctx->unk48[i] = (struct meshdef0_inner *)lookupHmtMaterialByName(
                    ctx->unk30, D_mission_overlay_8010AC90[ctx->unkB2].unkC[i],
                    (s32 *)&ctx->unk6C[i]);
            } else {
                ctx->unk48[i] = NULL;
            }
            if (D_mission_overlay_8010AC90[ctx->unkB2].unk18[i] != NULL) {
                ctx->unk54[i] = (struct meshdef0_inner *)lookupHmtMaterialByName(
                    ctx->unk30, D_mission_overlay_8010AC90[ctx->unkB2].unk18[i],
                    (s32 *)&ctx->unk78[i]);
            } else {
                ctx->unk54[i] = NULL;
            }
        }
        ctx->unkA8 = popNpcSlotFromTail(D_main_bss_80139560[14], self);
        ctx->unkAA = popNpcSlotFromTail(D_main_bss_80139560[tmpl->unkA4 == 1 ? 0x17 : 0x16], self);
        ctx->unkAC = popNpcSlotFromTail(D_main_bss_80139560[tmpl->unkA4 == 1 ? 7 : 9], self);
        if (tmpl->unkA8 != 0) {
            ctx->unkAE = popNpcSlotFromTail(D_main_bss_80139560[tmpl->unkA4 == 1 ? 0xD : 0xC], self);
        } else {
            ctx->unkAE = 0xFFFF;
        }
        createAndInitObject((struct UnkPooledObject **)&ctx->unk38, 0xE0, self, (void *)applyCraftAnimAndDetailParams,
                            NULL);
        st = ctx->unk38->unk1A8;
        st->unk0 = fabsfAsm(((f32)(rand() & 0x7F) - 64.0f) / 320.0f);
        st->unkB0 = 0;
        st->unkB1 = 0;
        st->unk4 = 1.0f;
        /* Integer add: a char * add puts the operands of the addu the other way round. */
        name = (char *)(tmpl->nameOffset + (s32)tmpl);
        if (*name != '-') {
            initActorAsType1((struct UnkType1Actor *)ctx->unk38, getLevelDatItemByName(name), st->unkC,
                             ctx->unk34->unk9C, ctx->unk34->unk94, ctx->unk34->unk98, 0.0f);
            updateObjectFlags110((struct UnkType1Actor *)ctx->unk38, 3, 0);
            {
                struct AttachState *s = ctx->unk38->unk1A8;

                if (ctx->unkB2 == 0 || ctx->unkB2 == 3) {
                    s->unkB1 = 1;
                    s->unkB2 = 0x78;
                    play3DSoundEventVariant((void *)s->unk6C, (void *)ctx, (void *)ctx->unk24, 10.0f, 0.6f, 0xF, 0x45, 1,
                                            0x78, 0);
                }
            }
        }
        ctx->unkA4 = allocateAndInitCraftNpcContext(D_mission_overlay_8010AB14[ctx->unkB2].unk0C * ctx->unk88,
                                                    D_mission_overlay_8010AB14[ctx->unkB2].unk08 * ctx->unk88,
                                                    D_mission_overlay_8010AB14[ctx->unkB2].unk1A);
        ctx->unkA4->unk14 = D_mission_overlay_8010AB14[ctx->unkB2].unk00;
        ctx->unkA4->unk4 = D_mission_overlay_8010AB14[ctx->unkB2].unk10 * ctx->unk88;
        ctx->unkA4->unk10 = D_mission_overlay_8010AB14[ctx->unkB2].unk04;
        ctx->unkA4->unk18 = D_mission_overlay_8010AB14[ctx->unkB2].unk14;
        break;
    case 2:
        trainCarStopAudio(ctx);
        if (ctx->unkA4 != NULL) {
            rs_free(ctx->unkA4);
        }
        initActorRenderDescriptorIfUninit((struct UnkActorRenderOwner *)ctx->unk38,
                                          getNpcCurrentHealth((struct UnkNpcHealth *)ctx->unk38) < 1,
                                          (struct UnkActorRenderDesc *)ctx->unk34, 0, &ctx->unk34->objective);
        clearPendingAndDestroyChildNpc((void **)&ctx->unk38);
        releaseMeshAsset(ctx->unk30);
        return 1;
    case 3:
        dt = *(f32 *)arg2;
        step = dt * 4.0f;
        st = ctx->unk38->unk1A8;
        for (j = 0; j < 3; j++) {
            if (st->unk10[j] < 1.0f) {
                st->unk10[j] += step;
                if (st->unk10[j] > 1.0f) {
                    st->unk10[j] = 1.0f;
                    st->unk1C[j] = 0.0f;
                } else if (st->unk10[j] < 0.2f) {
                    st->unk1C[j] = st->unk10[j] * 5.0f;
                } else {
                    st->unk1C[j] = 1.0f - (st->unk10[j] - 0.2f) * 1.25f;
                }
            }
        }
        switch (ctx->unkB4) {
        case 0:
            ctx->unkB4 = 1;
        case 1:
            func_mission_overlay_800AA6D0((struct MovingPoint *)ctx, dt, ctx->unk34->unk34);
            dispatchEffectByActorType((struct UnkType1Actor *)ctx->unk38, dt);
            trainCarBob(ctx, dt);
            buildDebrisTransformStack(ctx, dt);
            switch (ctx->unkB2) {
            case 3:
                trainCarCheckDeadCars(ctx);
                break;
            case 0:
                trainCarCheckDeadCars(ctx);
            case 1:
                if (ctx->unkB1 == 0) {
                    func_mission_overlay_800EFDE0((s32)ctx->unk38, ctx->unk34->u.gun.unkC8, ctx->unk34->u.gun.unkCC, dt);
                    tickCraftSplineOrientationDual(ctx, dt);
                    transformCraftAnchorsAndApplySubFx(ctx, dt);
                }
                break;
            }
            break;
        case 2:
            dispatchEffectByActorType((struct UnkType1Actor *)ctx->unk38, dt);
            trainCarBob(ctx, dt);
            buildDebrisTransformStack(ctx, dt);
            if (ctx->unkC5 == 0) {
                ctx->unkC5 = 1;
                tickWalkerCraftWithLimbsAndDestruction(ctx);
            } else {
                ctx->unkC0 -= dt;
                if (ctx->unkC0 <= 0.0f) {
                    ctx->unkC0 = (s16)((s16)rand() % 4) * 0.033333335f;
                    if (--ctx->unkB3 > 0) {
                        f32 pos[3];

                        pos[0] = ctx->unk0[0] + ((f32)(rand() & 0x7F) - 64.0f) / 640.0f;
                        pos[1] = ctx->unk0[1] - 0.6f;
                        pos[2] = ctx->unk0[2] + ((f32)(rand() & 0x7F) - 64.0f) * 0.015625f;
                        spawnNpcType0xAFromTemplate((s32)pos, fabsfAsm(((f32)(rand() & 0x7F) - 64.0f) * 0.015625f) + 1.0f);
                        play3DSoundEvent(NULL, (void *)ctx, (void *)ctx->unk24, 24.0f, 0.4f, 0, 0x2A, 0x6E, 0x50);
                    } else {
                        spawnNpcType0xAFromTemplate((s32)ctx, ctx->unk84 * 3.0f);
                        play3DSoundEvent(NULL, (void *)ctx, (void *)ctx->unk24, 24.0f, 0.5f, 0, 0x23, 0x7D, 0x50);
                        if (ctx->unkB2 == 0 || ctx->unkB2 == 3) {
                            ctx->unkC6 = 1;
                        } else {
                            trainCarSwapToWreckMesh(ctx);
                        }
                        /* Two stores (cross-jumped): a ternary keeps the value in v1. */
                        if (ctx->unkC6 == 0) {
                            ctx->unkB4 = 3;
                        } else {
                            ctx->unkB4 = 4;
                        }
                        ctx->unkB8 = 0.0f;
                        ctx->unkBC = 0.0f;
                        ctx->unkC4 = (rand() & 1) ? 2 : 5;
                    }
                }
            }
            break;
        case 4:
            {
                u8 landed;

                landed = slerpFrameTowardTargetAxis(ctx, dt);
                buildDebrisTransformStack(ctx, dt);
                if (landed == 1) {
                    f32 pos[3];
                    f32 dir[3];
                    Mat4x3 frame;
                    s32 k;
                    s32 n;
                    f32 a;
                    f32 b;

                    n = (s16)((s16)rand() % 5) + 5;
                    for (k = 0; k < n; k++) {
                        composeRandomRotationMatrix(pos, dir, ctx->unk84 * 0.5f, 0x5A, 0, 0);
                        pos[0] += ctx->unk0[0];
                        pos[1] += ctx->unk0[1];
                        pos[2] += ctx->unk0[2];
                        scaleVec3ByRandomRange(dir, 3.0f, 4.0f);
                        a = fabsfAsm(((f32)(rand() & 0x7F) - 64.0f) * 0.03125f * 5.0f);
                        a += 20.0f;
                        b = fabsfAsm(((f32)(rand() & 0x7F) - 64.0f) / 25.6f);
                        b += 2.0f;
                        spawnDebris1Npc((s32)pos, (s32)dir, a, b,
                                        fabsfAsm(((f32)(rand() & 0x7F) - 64.0f) / 213.33333f) + 0.3f);
                    }
                    spawnDestructionEffectBurst((f32 *)ctx, 0xFFFF, 2.0f, 1.5f, 1.2f, 0.8f);
                    zmemcpy((u8 *)frame, (u8 *)ctx, 0x30);
                    transformLimbStrideAnchorsLocal(self->unk16, frame[3], pos);
                    frame[0][0] += pos[0];
                    frame[0][1] += pos[1];
                    frame[0][2] += pos[2];
                    gameStateByteGatedNpcHelper(2, (s32)frame, 0, ctx->unk84 * 0.7f, ctx->unk84 * 1.1f, 0.5f);
                    spawnNpcType0xAFromTemplate((s32)ctx, ctx->unk84 * 3.5f);
                    play3DSoundEvent(NULL, (void *)ctx, (void *)ctx->unk24, 24.0f, 0.5f, 0, 0x23, 0x7D, 0x50);
                    destroyNpcSlotByIndex(self->unk16);
                    return 1;
                }
            }
            break;
        case 3:
            dispatchEffectByActorType((struct UnkType1Actor *)ctx->unk38, dt);
            trainCarBob(ctx, dt);
            buildDebrisTransformStack(ctx, dt);
            if (ctx->unkC6 != 0) {
                ctx->unkB4 = 4;
            }
            break;
        }
        if (ctx->unk34->unk88 == 0 || isNpcWithinActiveReferenceRange(ctx->unk0) != 0) {
            ctx->unkB0 = 0;
        } else if (++ctx->unkB0 >= 0x15) {
            destroyNpcSlotByIndex(self->unk16);
            return 1;
        }
        destroyObjectOwnedNpcSlot((struct UnkOwnedNpcObject *)ctx->unk38);
        return 1;
    case 4:
        {
            struct CraftDrawMsg *draw = arg2;

            st = ctx->unk38->unk1A8;
            if (st->unkB0 != 0) {
                updateActive3DAudioSource((void *)st->unk28, (void *)ctx, (void *)ctx->unk24, 0x6E);
            }
            if (st->unkB1 != 0) {
                updateActive3DAudioSource((void *)st->unk6C, (void *)ctx, (void *)ctx->unk24, st->unkB2);
            }
            addNpcToVisibilityBucket(draw->render, ctx->unk30, (void *)ctx, ctx->unk84);
            if (ctx->unkA4 != NULL) {
                advanceNpcOnCurvedPath(draw->nodes, draw->render, (void *)ctx, ctx->unkA4);
            }
        }
        return 1;
    case 5:
        {
            struct CraftHitMsg *hit = arg2;
            s32 *hp;
            s32 kind;

            if (hit->unk00 != 0xFFFF) {
                s32 clip;
                f32 *last;

                clip = -1;
                last = NULL;
                kind = ctx->unkB2;
                if (kind >= 0) {
                    if (kind < 3) {
                        if (hit->unk04 != 0xC && getPlayerField2(0) == hit->unk02) {
                            clip = 0x15D;
                            last = &D_mission_overlay_8010C0B4;
                        }
                    } else if (kind < 5) {
                        if (getPlayerField2(0) == hit->unk02) {
                            clip = 0xC4;
                            if (rand() & 1) {
                                clip = 0xAA;
                            }
                            last = &D_mission_overlay_8010C0B0;
                        }
                    } else {
                        /* Other kinds skip the speech check (one shared check, so clip/last get s3/s0). */
                        goto speechDone;
                    }
                    if (clip != -1 && D_main_bss_80130BA4 - *last >= 10.0f) {
                        *last = D_main_bss_80130BA4;
                        playSpeechClip(clip, 0x73, 0, 2);
                    }
                }
            }
        speechDone:
            switch (hit->unk04) {
            case 0xC:
                if (hit->unk08 != NULL) {
                    f32 pos[3];

                    vec3ExtrapolateFirstOrder(hit->unk08, 0, pos, 0.05f);
                    spawnRandomScaleColoredEffectAltVariant((s32)pos, 0.4f);
                }
                play3DSoundEvent(NULL, (void *)ctx, (void *)ctx->unk24, 18.0f, 0.3f, 0, 0x35, 0x78, 0x50);
                if (getObjectDetailLevel((struct UnkNpcDetail *)ctx->unk38) == 1 && D_main_bss_80130B39 == 0) {
                    func_mission_overlay_800EFD6C(500);
                }
                /* The base is computed before the unkB1 test and indexed index-first (addu idx,base). */
                hp = &ctx->unk34->unkC4;
                if (ctx->unkB1 == 0) {
                    if ((*(D_main_bss_80137CE4 + hp) -= hit->unk06) <= 0) {
                        struct CraftTemplate *t;
                        s32 k;

                        ctx->unkB1 = 1;
                        t = ctx->unk34;
                        datItemSetObjectiveBooleanCount(t->objective2.v[2], t->objective2.v[3], t->objective2.v[0],
                                                        t->objective2.v[1], t->objective2.v[4],
                                                        ctx->unk34->objective2.v[5]);
                        for (k = 0; k < 6; k++) {
                            spawnRandomParticleWithParent(0, self->unk16, 0.4f, 1);
                        }
                    }
                }
                break;
            case 0xB:
                if (hit->unk02 == self->unk16) {
                    break;
                }
            default:
                if (getNpcCurrentHealth((struct UnkNpcHealth *)ctx->unk38) > 0) {
                    extrapolateNpcPositionForCurrentMode((struct UnkMotionNpc *)hit);
                    play3DSoundEvent(NULL, (void *)ctx, (void *)ctx->unk24, 24.0f, 0.4f, 0, 0x2A, 0x6E, 0x50);
                    if (ctx->unkB2 == 0) {
                        struct CraftTemplate *t = ctx->unk34;

                        if (t->u.gun.u11C.engine.unk11C != 0 && gObjectiveBooleans[t->u.gun.u11C.engine.unk11C - 1] == 0) {
                            break;
                        }
                        if (t->u.gun.u11C.engine.unk120 != 0 &&
                            gObjectiveCounts[t->u.gun.u11C.engine.unk120 - 1] < t->u.gun.u11C.engine.unk124) {
                            break;
                        }
                    }
                    if (ctx->unkB2 == 3) {
                        struct CraftTemplate *t = ctx->unk34;

                        if (t->u.rebel.unkC8 != 0 && gObjectiveBooleans[t->u.rebel.unkC8 - 1] == 0) {
                            break;
                        }
                        if (t->u.rebel.unkCC != 0 && gObjectiveCounts[t->u.rebel.unkCC - 1] < t->u.rebel.unkD0) {
                            break;
                        }
                    }
                    if (getObjectDetailLevel((struct UnkNpcDetail *)ctx->unk38) == 1 && D_main_bss_80130B39 == 0) {
                        func_mission_overlay_800EFD6C(500);
                    }
                    if (dealDamageToNpc((struct UnkNpcHealth *)ctx->unk38, hit->unk06) <= 0) {
                        ctx->unkB4 = 2;
                        ctx->unkB3 = (s16)rand() % 8 + 10;
                        ctx->unkC5 = 0;
                        ctx->unkC0 = 0.0f;
                        unregisterAndFreeNpcSlot(ctx->unkA8, self);
                        if (ctx->unkAE != 0xFFFF) {
                            unregisterAndFreeNpcSlot(ctx->unkAE, self);
                        }
                        {
                            struct CraftTemplate *t = ctx->unk34;

                            datItemSetObjectiveBooleanCount(t->objective.v[2], t->objective.v[3], t->objective.v[0],
                                                            t->objective.v[1], t->objective.v[4],
                                                            ctx->unk34->objective.v[5]);
                        }
                        tallyMidDetailObject(self);
                        clearPendingChildNpc((struct UnkPendingChildOwner *)ctx->unk38);
                        setObjectFlagBit4((struct UnkObjectFlags14 *)self);
                        trainCarStopAudio(ctx);
                    }
                }
                break;
            }
            if (hit->unk00 != 0xFFFF) {
                destroyNpcSlotByIndex(hit->unk00);
            }
        }
        return 1;
    case 9:
        {
            struct CraftSetMsg *set = arg2;

            switch (set->unk18) {
            case 1:
                setType1ActorParams((struct UnkType1Actor *)ctx->unk38, set->unk00.asFloat, set->unk08.b.unk09,
                                    set->unk08.b.unk0A, set->unk08.b.unk08, set->unk04.asInt);
                return 1;
            case 10:
                ctx->unkC6 = 1;
                break;
            case 5:
                if ((ctx->unkB2 == 0 || ctx->unkB2 == 3) && ctx->unkFD != 0) {
                    s32 k;

                    for (k = 0; k < ctx->unkFA; k++) {
                        if (ctx->unkEA[k] == 1) {
                            slotDispatcherIter(ctx->unkCA[k], 9, set);
                        }
                    }
                }
                updateType1AnimRamp((struct UnkType1Actor *)ctx->unk38, set->unk04.asFloat, set->unk08.asFloat,
                                    set->unk0C, set->unk10);
                return 1;
            case 2: /* no-op: five labels make gcc emit the target's jump table */
                break;
            case 8:
                if (getNpcCurrentHealth((struct UnkNpcHealth *)ctx->unk38) > 0) {
                    unregisterAndFreeNpcSlot(ctx->unkAA, self);
                    ctx->unkAA = popNpcSlotFromTail(D_main_bss_80139560[set->unk00.asInt == 1 ? 0x17 : 0x16], self);
                    unregisterAndFreeNpcSlot(ctx->unkAC, self);
                    ctx->unkAC = popNpcSlotFromTail(D_main_bss_80139560[set->unk00.asInt == 1 ? 7 : 9], self);
                    if (ctx->unkAE != 0xFFFF) {
                        unregisterAndFreeNpcSlot(ctx->unkAE, self);
                        if (ctx->unk34->unkA8 != 0) {
                            ctx->unkAE = popNpcSlotFromTail(D_main_bss_80139560[set->unk00.asInt == 1 ? 0xD : 0xC], self);
                        }
                    }
                    setObjectDetailLevel((struct UnkNpcDetail *)ctx->unk38, set->unk00.asInt);
                }
                return 1;
            }
        }
        break;
    case 7:
        dispatchSlotAction5IfActive((s32)self, arg2);
        break;
    }
    return 1;
}



void playDualTextureAttachmentCueMode0(struct D_80130BB8_type *arg0, s32 arg1) {
    playDualTextureAttachmentCue(arg0, arg1, 0);
}

void playDualTextureAttachmentCueMode1(struct D_80130BB8_type *arg0, s32 arg1) {
    playDualTextureAttachmentCue(arg0, arg1, 1);
}

INCLUDE_ASM("asm/nonmatchings/mission_overlay/npc_train_car", fake_func_800E406C);
