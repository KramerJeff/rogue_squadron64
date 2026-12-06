#include "common.h"
#include "main/streamed_voices_3d_audio.h"
#include "main/192E0.h"

#include "PR/ultratypes.h"
#include "mission_overlay/npc_actor_helpers.h"
#include "main/random_numbers.h"
#include "main/math_vec_trig.h"
#include "main/npc_slots.h"
#include "main/mesh_objects.h"
#include "main/explosion_effects.h"
#include "main/debris_npcs.h"
#include "main/random_effect_npcs.h"
#include "main/matrix_frame_math.h"
#include "common_variables.h"
#include "main/main_heap.h"
#include "main/dat_file_loading.h"
#include "main/dat_npc_setup.h"
#include "main/bss_80139020.h"
#include "mission_overlay/dat_event_triggers.h"
#include "mission_overlay/object_context_pool.h"
#include "mission_overlay/song_slots_cues.h"
#include "mission_overlay/slot_action_dispatch.h"
#include "mission_overlay/scripted_actor_effects.h"

#include "npc_common.h"

struct ShuttleVec3 {
    f32 x, y, z;
};

/* The words from 0xC8 on for the imperial shuttle and the v_hls_hi (one gun channel). The arrays marked
   "per difficulty" are read at index D_main_bss_80137CE4 (and the motion pair at that index and the next). */
struct ShuttleTmplGun {
    f32 motion[2];                      /* 0xC8: per difficulty, to initActorMotionParams */
    f32 anim[4];                        /* 0xD0: to initObjectAnimSubstruct */
    f32 attachDist[3];                  /* 0xE0: per difficulty, to resolveNpcAttachmentPos */
};

/* The words from 0xC8 on for the mshuttle (main guns, then the "scnd" channel). */
struct ShuttleTmplTwoGun {
    s32 unkC8;                          /* 0xC8: to func_mission_overlay_800EFDE0 */
    f32 motion[2];                      /* 0xCC: per difficulty, to initActorMotionParams */
    f32 anim[4];                        /* 0xD4: main guns, to initObjectAnimSubstruct */
    u8 padE4[4];
    f32 unkE8[2];                       /* 0xE8: per difficulty, to evaluateTargetTrackingVisibility */
    f32 scndAnim[4];                    /* 0xF0: "scnd" channel, to initObjectAnimSubstruct */
    f32 attachDist[3];                  /* 0x100: per difficulty, both channels */
};

/* The level dat item a shuttle is placed from (type 0x24 imperial shuttle, 0x2C v_hls_hi, 0x48 mshuttle,
   0x4D raptor). The words from 0xC8 on depend on the kind (byType). */
struct ShuttleTmpl {
    u16 type;                           /* 0x00 */
    u8 pad02[0xE];
    f32 pos[3];                         /* 0x10 */
    f32 rot[3];                         /* 0x1C */
    f32 scale[3];                       /* 0x28 */
    u16 unk34[0x1C];                    /* 0x34 */
    s32 unk6C;                          /* 0x6C: health */
    struct UnkObjectiveArgs objective;  /* 0x70 */
    s32 unk88;                          /* 0x88: destroy when out of range */
    s32 nameOffset;                     /* 0x8C */
    f32 unk90;                          /* 0x90 */
    f32 unk94;                          /* 0x94 */
    f32 unk98;                          /* 0x98 */
    f32 unk9C;                          /* 0x9C */
    s32 unkA0;                          /* 0xA0 */
    s32 unkA4;                          /* 0xA4 */
    s32 unkA8;                          /* 0xA8 */
    f32 unkAC;                          /* 0xAC */
    s32 unkB0;                          /* 0xB0: wings start open */
    s32 unkB4;                          /* 0xB4 */
    s32 unkB8;                          /* 0xB8 */
    s32 unkBC;                          /* 0xBC: detail level */
    s32 unkC0;                          /* 0xC0: fourth slot wanted */
    s32 unkC4;                          /* 0xC4 */
    union {
        struct ShuttleTmplGun gun;          /* types 0 and 1 */
        struct ShuttleTmplTwoGun twoGun;    /* type 2 (mshuttle) */
    } byType;                           /* 0xC8 */
};

struct ShuttleDatItem {
    u8 unk00[2];
    u8 kind;                            /* 0x02 */
};

/* Spawn record when the slot flag 0x20 is set. */
struct ShuttleParent {
    char *name;                         /* 0x00 */
    struct ShuttleDatItem *kind;        /* 0x04 */
    struct ShuttleVec3 *pos;            /* 0x08 */
    struct ShuttleTmpl *tmpl;           /* 0x0C */
};

/* Same layout as HmNode in main/heavy_mech_effects.c. */
struct ShuttleHmNode {
    struct ShuttleHmNode *next;
    struct ShuttleHmNode *prev;
    struct ShuttleHmNode *parent;
    struct ShuttleHmNode *child;
    u8 pad10[0xC];
    Mat4x3 m;                           /* 0x1C */
};

struct ShuttleBone {
    u8 pad0[0x4C];
    s32 flags;                          /* 0x4C */
    f32 pivot[3];                       /* 0x50 */
    f32 scale[3];                       /* 0x5C */
    f32 quat[4];                        /* 0x68 */
    f32 offset[3];                      /* 0x78 */
};

/* Rows: position, forward, up, velocity. */
union ShuttleFrame {
    Mat4x3 m;
    struct ShuttleVec3 row[4];
};

typedef struct ShuttleCtx {
    union ShuttleFrame frame;               /* 0x00 */
    struct D_main_bss_801394E8_type *mesh;  /* 0x30 */
    struct ShuttleTmpl *tmpl;               /* 0x34 */
    void *object;                           /* 0x38 */
    struct ShuttleHmNode *wingA;            /* 0x3C */
    struct ShuttleHmNode *wingB;            /* 0x40 */
    struct ShuttleBone *boneA;              /* 0x44 */
    struct ShuttleBone *boneB;              /* 0x48 */
    f32 radius;                             /* 0x4C */
    f32 scale;                              /* 0x50 */
    u16 unk54;                              /* 0x54: NPC slot ids */
    u16 unk56;
    u16 unk58;
    u16 unk5A;
    s16 lampFrame;                          /* 0x5C */
    s16 state;                              /* 0x5E: 0 idle, 1 active, 2 falling, 3 crashed, 4 gone */
    f32 wingAngle;                          /* 0x60 */
    f32 wingPos;                            /* 0x64: 0 folded .. 1 open */
    f32 wingRate;                           /* 0x68 */
    s32 outOfRange;                         /* 0x6C */
    f32 spinAxis[3];                        /* 0x70 */
    f32 spinSpeed;                          /* 0x7C */
    u8 audio[0x44];                         /* 0x80 */
    u8 audioOn;                             /* 0xC4 */
    u8 type;                                /* 0xC5: 0 imp_shuttle, 1 v_hls_hi, 2 mshuttle, 3 raptor */
    u8 padC6[2];
    struct DatNode dat;                     /* 0xC8 */
} ShuttleCtx; // size = 0x100

typedef struct {
    /* 0x00 */ s16 unk00;
    /* 0x02 */ s16 npcTypeId;
    /* 0x04 */ f32 x;
    /* 0x08 */ f32 y;
    /* 0x0C */ f32 z;
    /* 0x10 */ f32 unk10;
    /* 0x14 */ u8 flag;
    /* 0x15 */ u8 pad15[0xB];
} ShuttleSlotEvent; // size 0x20

/* The pooled object at ShuttleCtx.object (opaque here; the callees each take their own view of it). */
struct ShuttleObject {
    u8 pad000[0x198];
    u16 unk198;                         /* 0x198: owner NPC slot (createAndInitObject copies self->unk16) */
};

extern s32 D_main_bss_80137CE4;
extern f32 D_mission_overlay_8010A850[];
extern f32 D_mission_overlay_8010A85C[];
extern f32 D_mission_overlay_8010A868[];


s32 npcTickEffectChannelA(struct D_80130BB8_type *self, s32 arg1);
s32 npcTickEffectChannelB(struct D_80130BB8_type *self, s32 arg1);
s32 npcTickEffectChannelWithSlotDispatch(struct D_80130BB8_type *self);

void npcInitWithMotionParams(struct D_80130BB8_type *self, void *data, struct UnkObjectSpawnData *spawn) {
    ShuttleCtx *ctx = self->unk04;
    struct ShuttleTmpl *tmpl = ctx->tmpl;

    ctx->state = 0;
    ctx->lampFrame = 0;
    setNpcHealth(ctx->object, &tmpl->unk6C, (void *)tmpl);
    setObjectDetailLevel(ctx->object, ctx->tmpl->unkBC);
    /* (index + array)[k], not array[index + k]: the other order swaps the operands of the addu. */
    switch (ctx->type) {
    case 0:
        initActorMotionParams(ctx->object, (D_main_bss_80137CE4 + tmpl->byType.gun.motion)[0],
                              (D_main_bss_80137CE4 + tmpl->byType.gun.motion)[1],
                              (D_main_bss_80137CE4 + tmpl->byType.gun.motion)[0],
                              (D_main_bss_80137CE4 + tmpl->byType.gun.motion)[1]);
        initObjectAnimSubstruct(ctx->object, tmpl->byType.gun.anim[0], tmpl->byType.gun.anim[1],
                                tmpl->byType.gun.anim[2], tmpl->byType.gun.anim[3], npcTickEffectChannelA, 0, 10.0f,
                                15.0f, 0);
        break;
    case 1:
        initActorMotionParams(ctx->object, (D_main_bss_80137CE4 + tmpl->byType.gun.motion)[0],
                              (D_main_bss_80137CE4 + tmpl->byType.gun.motion)[1],
                              (D_main_bss_80137CE4 + tmpl->byType.gun.motion)[0],
                              (D_main_bss_80137CE4 + tmpl->byType.gun.motion)[1]);
        initObjectAnimSubstruct(ctx->object, tmpl->byType.gun.anim[0], tmpl->byType.gun.anim[1],
                                tmpl->byType.gun.anim[2], tmpl->byType.gun.anim[3], npcTickEffectChannelB, 0, 10.0f,
                                15.0f, 0);
        break;
    case 2:
        initActorMotionParams(ctx->object, (D_main_bss_80137CE4 + tmpl->byType.twoGun.motion)[0],
                              (D_main_bss_80137CE4 + tmpl->byType.twoGun.motion)[1],
                              (D_main_bss_80137CE4 + tmpl->byType.twoGun.motion)[0],
                              (D_main_bss_80137CE4 + tmpl->byType.twoGun.motion)[1]);
        initObjectAnimSubstruct(ctx->object, tmpl->byType.twoGun.anim[0], tmpl->byType.twoGun.anim[1],
                                tmpl->byType.twoGun.anim[2], tmpl->byType.twoGun.anim[3], npcTickEffectChannelB, 0,
                                10.0f, 15.0f, 0);
        initObjectAnimSubstruct(ctx->object, tmpl->byType.twoGun.scndAnim[0], tmpl->byType.twoGun.scndAnim[1],
                                tmpl->byType.twoGun.scndAnim[2], tmpl->byType.twoGun.scndAnim[3],
                                npcTickEffectChannelWithSlotDispatch, 1, 5.0f, 50.0f, 0);
        break;
    }
}

s32 npcTickEffectChannelA(struct D_80130BB8_type *self, s32 arg1) {
    Mat4x3 buf;
    f32 progress;
    ShuttleCtx *ctx = self->unk04;
    f32 offset;
    u8 result;

    if (ctx->wingAngle < 90.0f) {
        return 0;
    }
    if (ctx->lampFrame == 0) {
        if (arg1 == 0) {
            lookupHmtTextureByName(ctx->mesh, "a_c", 0, buf[0], 0, 0);
            setObjectSubstructF10IfReady(ctx->object, 0.16666667f, 0);
        } else {
            lookupHmtTextureByName(ctx->mesh, "a_c", 1, buf[0], 0, 0);
            ctx->lampFrame ^= 1;
        }
    } else {
        if (arg1 == 0) {
            lookupHmtTextureByName(ctx->mesh, "b_d", 0, buf[0], 0, 0);
            setObjectSubstructF10IfReady(ctx->object, 0.16666667f, 0);
        } else {
            lookupHmtTextureByName(ctx->mesh, "b_d", 1, buf[0], 0, 0);
            ctx->lampFrame ^= 1;
        }
    }
    offset = (D_main_bss_80137CE4 + ctx->tmpl->byType.gun.attachDist)[0];
    if (offset != 0.0f) {
        resolveNpcAttachmentPos(ctx->object, buf, 10.0f, offset);
    }
    result = tickProgressChannel(ctx->object, buf[0], 0, &progress);
    if (result != 1) {
        return 0;
    }
    triggerCueWithSlotEffect(ctx->object, 2, buf[0], D_mission_overlay_8010A850, result, 10.0f, progress);
    play3DSoundEvent(NULL, (void *)ctx, (void *)ctx->frame.m[3], 18.0f, 0.3f, 0, 0x48, 0x6E, 0x28);
    return 0;
}

s32 npcTickEffectChannelB(struct D_80130BB8_type *self, s32 arg1) {
    Mat4x3 buf;
    f32 progress;
    ShuttleCtx *ctx = self->unk04;
    f32 offset;
    u8 result;

    if (ctx->wingAngle < 70.0f) {
        return 0;
    }
    if (ctx->lampFrame == 0) {
        if (arg1 == 0) {
            lookupHmtTextureByName(ctx->mesh, "a_b", 0, buf[0], 0, 0);
            setObjectSubstructF10IfReady(ctx->object, 0.16666667f, 0);
        } else {
            lookupHmtTextureByName(ctx->mesh, "a_b", 1, buf[0], 0, 0);
            ctx->lampFrame ^= 1;
        }
    } else {
        if (arg1 == 0) {
            lookupHmtTextureByName(ctx->mesh, "c_d", 0, buf[0], 0, 0);
            setObjectSubstructF10IfReady(ctx->object, 0.16666667f, 0);
        } else {
            lookupHmtTextureByName(ctx->mesh, "c_d", 1, buf[0], 0, 0);
            ctx->lampFrame ^= 1;
        }
    }
    if (ctx->type == 1) {
        offset = (D_main_bss_80137CE4 + ctx->tmpl->byType.gun.attachDist)[0];
    } else {
        offset = (D_main_bss_80137CE4 + ctx->tmpl->byType.twoGun.attachDist)[0];
    }
    if (offset != 0.0f) {
        resolveNpcAttachmentPos(ctx->object, buf, 10.0f, offset);
    }
    result = tickProgressChannel(ctx->object, buf[0], 0, &progress);
    if (result != 1) {
        return 0;
    }
    triggerCueWithSlotEffect(ctx->object, 2, buf[0], D_mission_overlay_8010A85C, result, 10.0f, progress);
    play3DSoundEvent(NULL, (void *)ctx, (void *)ctx->frame.m[3], 18.0f, 0.3f, 0, 0x48, 0x6E, 0x28);
    return 0;
}


s32 npcTickEffectChannelWithSlotDispatch(struct D_80130BB8_type *self) {
    Mat4x3 buf;
    ShuttleSlotEvent event;
    f32 progress;
    ShuttleCtx *ctx = self->unk04;
    f32 offset;
    s32 result;
    u16 cue;

    if (ctx->wingAngle < 70.0f) {
        return 0;
    }
    lookupHmtTextureByName(ctx->mesh, "scnd", ctx->lampFrame, buf[0], 0, 0);
    ctx->lampFrame ^= 1;
    offset = (D_main_bss_80137CE4 + ctx->tmpl->byType.twoGun.attachDist)[0];
    if (offset != 0.0f) {
        resolveNpcAttachmentPos(ctx->object, buf, 5.0f, offset);
    }
    result = tickProgressChannel(ctx->object, buf[0], 1, &progress);
    if (result != 1) {
        return 0;
    }
    cue = triggerCueWithSlotEffect(ctx->object, 0xB, buf[0], D_mission_overlay_8010A868, 0, 5.0f, progress);
    event.unk00 = 0;
    event.x = 0.0f;
    event.y = 0.0f;
    event.z = 0.0f;
    event.flag = result;
    event.unk10 = -1.0f;
    event.npcTypeId = getObjectNpcTypeId(ctx->object);
    slotDispatcherIter(cue, 0xA, &event);
    play3DSoundEvent(NULL, (void *)ctx, (void *)ctx->frame.m[3], 18.0f, 0.3f, 0, 0x30, 0x78, 0x50);
    return 0;
}


static inline f32 fabsfAsm(f32 x) { f32 r; __asm__ volatile("abs.s %0,%1" : "=f"(r) : "f"(x)); return r; }

void npcShuttleHandleDestruction(ShuttleCtx *ctx, s32 arg1, s32 arg2, s32 damageType) {
    f32 velocity[4];
    f32 position[3];
    f32 transform[12];
    f32 speed;
    f32 size;
    f32 scale;
    s32 count;
    s32 i;

    // the switch value shares the loop counter; with a separate variable the target's registers do not match
    i = (damageType == 0xC) * 2;
    switch (i) {
    case 0:
        spawnNpcType0xAFromTemplate((s32)ctx->frame.m[0], ctx->radius * 4.0f);
        ctx->state = 4;
        zmemcpy((u8 *)transform, (u8 *)&ctx->frame, 0x30);
        if (ctx->type == 0) {
            transform[9] = ctx->radius;
            transform[10] = ctx->radius;
            transform[11] = ctx->radius;
        } else {
            transform[9] = ctx->radius * 0.6f;
            transform[10] = ctx->radius * 0.6f;
            transform[11] = ctx->radius * 0.6f;
        }
        scale = ctx->radius;
        gameStateByteGatedNpcHelper(2, (s32)transform, 0, scale * 0.8f, scale * 1.2f, 0.5f);
        spawnDestructionEffectBurst(ctx->frame.m[0], 0xFFFF, 1.0f, 0.7f, 1.2f, 0.5f);
        count = (s16)((s16)rand() % 5) + 5;
        for (i = 0; i < count; i++) {
            composeRandomRotationMatrix(position, velocity, ctx->radius * 0.5f, 0x87, 0, 0);
            position[0] += ctx->frame.m[0][0];
            position[1] += ctx->frame.m[0][1];
            position[2] += ctx->frame.m[0][2];
            scaleVec3ByRandomRange(velocity, 3.0f, 4.0f);
            speed = fabsfAsm(((f32)(rand() & 0x7F) - 64.0f) * 0.03125f * 5.0f) + 40.0f;
            size = fabsfAsm(((f32)(rand() & 0x7F) - 64.0f) * 0.0078125f) + 1.0f;
            spawnDebris1Npc((s32)position, (s32)velocity, speed, size,
                            fabsfAsm(((f32)(rand() & 0x7F) - 64.0f) / 213.33333f) + 0.3f);
        }
        break;
    case 1:
        ctx->state = 2;
        switch ((s16)rand() % 3) {
        case 0:
            spawnDestructionEffectBurst(ctx->frame.m[0], ((struct ShuttleObject *)ctx->object)->unk198, 2.0f, 0.7f,
                                        1.2f, 1.5f);
            break;
        case 1:
            spawnDestructionDebris(((struct ShuttleObject *)ctx->object)->unk198, ctx, 0.6f, 20.0f, 3.0f);
            break;
        case 2:
            spawnDirectionalDebrisBurst(ctx->frame.m[0], ((struct ShuttleObject *)ctx->object)->unk198, 1.0f, 0.5f,
                                        0.0f, 5.0f);
            break;
        }
        break;
    case 2:
    default:
        ctx->state = 2;
        break;
    }
    do {
        ctx->spinAxis[0] = ((f32)(rand() & 0x7F) - 64.0f) * 0.015625f;
        ctx->spinAxis[1] = ((f32)(rand() & 0x7F) - 64.0f) * 0.015625f;
        ctx->spinAxis[2] = ((f32)(rand() & 0x7F) - 64.0f) * 0.015625f;
    } while (vec3Length(ctx->spinAxis) == 0.0f);
    normalize_vector(ctx->spinAxis);
    ctx->spinSpeed = fabsfAsm(((f32)(rand() & 0x7F) - 64.0f) * 0.0625f) + 4.0f;
}

/* Message 4 (draw). */
struct ShuttleDrawMsg {
    struct UnkRenderCtx *render;        /* 0x00 */
};

/* Message 5 (hit). */
struct ShuttleHitMsg {
    u16 unk00;                          /* 0x00: projectile slot */
    u16 unk02;
    u16 unk04;                          /* 0x04: damage type */
    u16 unk06;                          /* 0x06: damage */
    f32 *unk08;                         /* 0x08: hit position and velocity */
};

/* Message 9: the layout after the first word depends on the sub-kind at 0x18. */
struct ShuttleSetMsg {
    union {
        s32 asInt;
        f32 asFloat;
        char *asName;
        struct {
            u16 hi;
            u16 lo;
        } h;
    } unk00;                            /* 0x00 */
    union {
        s32 asInt;
        f32 asFloat;
    } unk04;                            /* 0x04 */
    union {
        struct {
            u8 unk08;
            u8 unk09;
            u8 unk0A;
        } b;
        f32 asFloat;
    } unk08;                            /* 0x08 */
    f32 unk0C;                          /* 0x0C */
    u8 unk10;                           /* 0x10 */
    u8 pad11[7];
    u8 unk18;                           /* 0x18 */
};

/* Sent with slotDispatcherIter in message 9 sub-kind 6. */
struct ShuttleEvent {
    u16 unk00;
    u16 unk02;
    u16 unk04;
    u16 unk06;
    s32 unk08;
};

extern u8 D_main_bss_80130B39;
extern u8 D_main_bss_80138058[];
extern f32 D_mission_overlay_8010A874[];
struct D_main_bss_801394E8_type *walkMeshdef0List(char *);
u8 *lookupHmtMaterialByName(void *, char *, void *);
f32 cosf(f32);
f32 wrapAngleToCyclicRange(f32, f32, void *, f32 *);

/* Opens or folds the wings: wingPos runs between 0 and 1 at wingRate, wingAngle follows it on a cosine. */
static inline void shuttleWingFlap(ShuttleCtx *ctx, f32 dt) {
    if (ctx->wingRate > 0.0f) {
        ctx->wingPos += ctx->wingRate * dt;
        if (ctx->wingPos > 1.0f) {
            ctx->wingPos = 1.0f;
            ctx->wingRate = 0.0f;
        }
        ctx->wingAngle = (1.0f - (cosf(ctx->wingPos * 3.1415927f) + 1.0f) * 0.5f) * 110.0f;
    } else if (ctx->wingRate < 0.0f) {
        ctx->wingPos += ctx->wingRate * dt;
        if (ctx->wingPos < 0.0f) {
            ctx->wingPos = 0.0f;
            ctx->wingRate = 0.0f;
        }
        ctx->wingAngle = (1.0f - (cosf(ctx->wingPos * 3.1415927f) + 1.0f) * 0.5f) * 110.0f;
    }
}

static inline void shuttleBoneBegin(Mat4x3 m, struct ShuttleBone *bone) {
    clearVec4QuadStruct(m);
    if (bone->flags & 1) {
        addVec3At0x24(m, -bone->pivot[0], -bone->pivot[1], -bone->pivot[2]);
    }
    if (bone->flags & 2) {
        applyScaleToMat3x4(m, bone->scale[0], bone->scale[1], bone->scale[2]);
    }
    if (bone->flags & 4) {
        composeQuatToMat3x4(m, bone->quat);
    }
}

static inline void shuttleBoneEnd(Mat4x3 m, struct ShuttleBone *bone) {
    if ((bone->flags & 9) == 9) {
        addVec3At0x24(m, bone->offset[0] + bone->pivot[0], bone->offset[1] + bone->pivot[1],
                      bone->offset[2] + bone->pivot[2]);
    } else if ((bone->flags & 9) == 8) {
        addVec3At0x24(m, bone->offset[0], bone->offset[1], bone->offset[2]);
    } else if (bone->flags & 1) {
        addVec3At0x24(m, bone->pivot[0], bone->pivot[1], bone->pivot[2]);
    }
}

s32 npcShuttleUpdate(struct D_80130BB8_type *self, u16 msg, void *arg2) {
    ShuttleCtx *ctx;
    struct ShuttleTmpl *tmpl;
    struct ShuttleParent *parent;
    char *name;
    u8 kind;
    u16 flags;
    f32 inv;
    f32 dt;
    /* The target's frame has three buffers shared by all messages: sp+0x28 (quaternion or position),
       sp+0x38 (rotated row, debris velocity or slot event) and sp+0x48 (smoke transform). */
    f32 v[4];
    union {
        struct ShuttleVec3 s;
        f32 v[3];
        struct ShuttleEvent ev;
    } u;
    f32 transform[12];

    ctx = self->unk04;
    switch (msg) {
    case 1:
    case 8:
        tmpl = arg2;
        kind = 0;
        parent = arg2;
        if (!(self->unk14 & 0x20)) {
            ctx->tmpl = arg2;
            ctx->frame.m[0][0] = tmpl->pos[0];
            ctx->frame.m[0][1] = tmpl->pos[1];
            ctx->frame.m[0][2] = tmpl->pos[2];
            /* Integer add: a char * add puts the operands of the addu the other way round. */
            name = (char *)(tmpl->nameOffset + (s32)tmpl);
        } else {
            tmpl = parent->tmpl;
            ctx->tmpl = tmpl;
            if (parent->kind->kind == 3) {
                ctx->frame.row[0] = *parent->pos;
                name = parent->name;
            } else {
                name = "-";
                ctx->frame.m[0][0] = 0.0f;
                ctx->frame.m[0][1] = 0.0f;
                ctx->frame.m[0][2] = 0.0f;
            }
        }
        switch (tmpl->type) {
        case 0x24:
            kind = 0;
            ctx->mesh = walkMeshdef0List("imp_shuttle");
            break;
        case 0x2C:
            kind = 1;
            ctx->mesh = walkMeshdef0List("v_hls_hi");
            break;
        case 0x48:
            kind = 2;
            ctx->mesh = walkMeshdef0List("mshuttle");
            break;
        case 0x4D:
            kind = 3;
            ctx->mesh = walkMeshdef0List("raptor");
            break;
        }
        ctx->mesh->unk08 |= 0x40;
        ctx->mesh->unk04 = D_mission_overlay_8010A874;
        ctx->type = kind;
        composeEulerRotationXYZ(ctx->frame.m, tmpl->rot[0], tmpl->rot[1], tmpl->rot[2]);
        ctx->frame.m[3][0] = ctx->frame.m[3][1] = ctx->frame.m[3][2] = 0.0001f;
        inv = 1.0f / ctx->mesh->object_entry->afloat;
        ctx->scale = inv * tmpl->scale[0];
        initVec4TripletFromArgs(ctx->mesh->meshdef0[0].mtx, inv * tmpl->scale[0], inv * tmpl->scale[1], inv * tmpl->scale[2]);
        composeRotationMatrixSlot0(ctx->mesh->meshdef0[0].mtx, tmpl->rot[0]);
        composeRotationMatrixSlot1(ctx->mesh->meshdef0[0].mtx, tmpl->rot[1]);
        composeRotationMatrixSlot2(ctx->mesh->meshdef0[0].mtx, tmpl->rot[2]);
        addVec3At0x24(ctx->mesh->meshdef0[0].mtx, ctx->frame.m[0][0], ctx->frame.m[0][1], ctx->frame.m[0][2]);
        if (ctx->type != 3) {
            ctx->wingA = (struct ShuttleHmNode *)lookupHmtMaterialByName(ctx->mesh, "wngrot_a", &ctx->boneA);
            ctx->wingB = (struct ShuttleHmNode *)lookupHmtMaterialByName(ctx->mesh, "wngrot_b", &ctx->boneB);
        }
        self->unk08 = ctx;
        self->unk0C = (u32)ctx->mesh;
        ctx->unk54 = popNpcSlotFromTail(D_main_bss_80139560[14], self);
        ctx->unk56 = popNpcSlotFromTail(D_main_bss_80139560[tmpl->unkBC == 1 ? 0x19 : 0x18], self);
        ctx->unk58 = popNpcSlotFromTail(D_main_bss_80139560[tmpl->unkBC == 1 ? 5 : 0], self);
        if (tmpl->unkC0 != 0) {
            ctx->unk5A = popNpcSlotFromTail(D_main_bss_80139560[tmpl->unkBC == 1 ? 0xD : 0xC], self);
        } else {
            ctx->unk5A = 0xFFFF;
        }
        ctx->radius = ctx->mesh->object_entry->afloat_list[2] * ctx->tmpl->scale[0];
        createAndInitObject((struct UnkPooledObject **)&ctx->object, 0, self, npcInitWithMotionParams,
                            msg == 1 ? NULL : (void *)parent);
        if (*name == '+') {
            initActorAsType4(ctx->object, name + 1, ctx->tmpl->unk90, ctx->tmpl->unkAC, ctx->tmpl->unkA8);
            flags = (ctx->tmpl->unkA0 != 0) << 6;
            if (ctx->tmpl->unkA4 != 0) {
                flags |= 0x80;
            }
            updateObjectFlags110(ctx->object, flags, flags ^ 0xFFFF);
        } else if (*name != '-') {
            initActorAsType1(ctx->object, getLevelDatItemByName(name), ctx->tmpl->unk90, ctx->tmpl->unk9C,
                             ctx->tmpl->unk94, ctx->tmpl->unk98, 0.5f);
            ctx->state = 1;
            updateObjectFlags110(ctx->object, ctx->tmpl->unkB8 != 0 ? 0xA : 2, 0);
            if (tmpl->unkB4 != 0) {
                resetType1FxFields(ctx->object);
            }
        }
        ctx->outOfRange = 0;
        if (tmpl->unkB0 == 0) {
            ctx->wingAngle = 0.0f;
            ctx->wingPos = 0.0f;
        } else {
            /* Needed to match: the identical arms are cross-jumped and the test deleted after register
               allocation, but kind stays live up to here (target registers s3-s8) and the block boundary
               keeps the 110.0f load and store before the 1.0f one. */
            if (kind != 3) {
                ctx->wingAngle = 110.0f;
            } else {
                ctx->wingAngle = 110.0f;
            }
            ctx->wingPos = 1.0f;
        }
        ctx->wingRate = 0.0f;
        if (ctx->type != 3) {
            ctx->audioOn = 1;
            play3DSoundEventVariant((void *)ctx->audio, (void *)ctx, (void *)ctx->frame.m[3], 14.0f, 0.4f, 0xF, 0x39, 1, 0x78, 0x28);
        } else {
            ctx->audioOn = 1;
            play3DSoundEventVariant((void *)ctx->audio, (void *)ctx, (void *)ctx->frame.m[3], 18.0f, 0.6f, 0xF, 0x53, 1, 0x7F, 0x28);
        }
        dispatchDatSubtypeByRandomIndex(&ctx->dat, (void *)ctx->mesh);
        return 1;
    case 2:
        if (ctx->audioOn == 1) {
            factor5RemoveListNode((void *)ctx->audio);
        }
        initActorRenderDescriptorIfUninit(ctx->object, getNpcCurrentHealth(ctx->object) < 1, (void *)ctx->tmpl, 0,
                                          &ctx->tmpl->objective);
        clearPendingAndDestroyChildNpc(&ctx->object);
        walkDatTreeAndCollectSubtypes(&ctx->dat, ctx->mesh);
        releaseMeshAsset(ctx->mesh);
        return 1;
    case 3:
        dt = *(f32 *)arg2;
        func_mission_overlay_800AA6D0((void *)ctx, dt, ctx->tmpl->unk34);
        switch (ctx->state) {
        case 0:
            shuttleWingFlap(ctx, dt);
            break;
        case 1:
            dispatchEffectByActorType(ctx->object, dt);
            shuttleWingFlap(ctx, dt);
            switch (ctx->type) {
            case 0:
            case 1:
                func_mission_overlay_800EFDE0((s32)ctx->object, ctx->tmpl->unkC4, 6, dt);
                if (validateActorTargetLOS(ctx->object) == 1) {
                    applyToObjectSubstructByFlag(ctx->object, dt, 0.0f, 0);
                }
                break;
            case 2:
                {
                    struct ShuttleTmpl *t = ctx->tmpl;

                    func_mission_overlay_800EFDE0((s32)ctx->object, t->unkC4, t->byType.twoGun.unkC8, dt);
                    if (validateActorTargetLOS(ctx->object) == 1) {
                        applyToObjectSubstructByFlag(ctx->object, dt, 0.0f, 0);
                    }
                    if (evaluateTargetTrackingVisibility(ctx->object, (D_main_bss_80137CE4 + t->byType.twoGun.unkE8)[1],
                                                         (D_main_bss_80137CE4 + t->byType.twoGun.unkE8)[0]) == 1) {
                        applyToObjectSubstructByFlag(ctx->object, dt, 0.0f, 1);
                    }
                }
                break;
            }
            break;
        case 2:
            if (ctx->state == 2) {
                f32 ground;

                ctx->frame.m[0][0] += ctx->frame.m[3][0] * dt;
                ctx->frame.m[0][1] += ctx->frame.m[3][1] * dt;
                ctx->frame.m[0][2] += ctx->frame.m[3][2] * dt;
                if (spawnNpcAnchoredEffectSlot(ctx->object, dt, 100) == 1) {
                    ctx->state = 3;
                }
                ctx->frame.m[3][1] += dt * 2.2f;
                ground = wrapAngleToCyclicRange(ctx->frame.m[0][0], ctx->frame.m[0][2], D_main_bss_80138058, NULL);
                if (ground < ctx->frame.m[0][1]) {
                    ctx->frame.m[0][1] = ground;
                    ctx->state = 3;
                }
                quatFromAxisAngle(v, ctx->spinAxis, -ctx->spinSpeed);
                /* Needed to match: identical arms, deleted after register allocation; the label stops cse
                   from keeping &u in a saved register for both calls (target: addiu a2,sp,0x38 each time). */
                if (ctx->state == 3) {
                    rotateVec3ByQuat(v, ctx->frame.m[1], u.v);
                } else {
                    rotateVec3ByQuat(v, ctx->frame.m[1], u.v);
                }
                ctx->frame.row[1] = u.s;
                rotateVec3ByQuat(v, ctx->frame.m[2], u.v);
                ctx->frame.row[2] = u.s;
            }
            break;
        case 3:
            {
                f32 speed;
                f32 size;
                f32 scale;
                s32 count;
                s32 i;

                count = (s16)((s16)rand() % 5) + 5;
                for (i = 0; i < count; i++) {
                    composeRandomRotationMatrix(v, u.v, ctx->radius * 0.5f, 0x5A, 0, 0);
                    v[0] += ctx->frame.m[0][0];
                    v[1] += ctx->frame.m[0][1];
                    v[2] += ctx->frame.m[0][2];
                    scaleVec3ByRandomRange(u.v, 3.0f, 4.0f);
                    speed = fabsfAsm(((f32)(rand() & 0x7F) - 64.0f) * 0.03125f * 5.0f) + 40.0f;
                    size = fabsfAsm(((f32)(rand() & 0x7F) - 64.0f) * 0.0078125f) + 1.0f;
                    spawnDebris1Npc((s32)v, (s32)u.v, speed, size,
                                    fabsfAsm(((f32)(rand() & 0x7F) - 64.0f) / 213.33333f) + 0.3f);
                }
                spawnDestructionEffectBurst(ctx->frame.m[0], 0xFFFF, 2.0f, 1.5f, 1.2f, 0.8f);
                spawnOrientedEffectIfBudgetOk((void *)ctx, NULL, 0, 2.5f, 1.0f);
                zmemcpy((u8 *)transform, (u8 *)&ctx->frame, 0x30);
                if (ctx->type == 0) {
                    transform[9] = ctx->radius;
                    transform[10] = ctx->radius;
                    transform[11] = ctx->radius;
                } else {
                    transform[9] = ctx->radius * 0.6f;
                    transform[10] = ctx->radius * 0.6f;
                    transform[11] = ctx->radius * 0.6f;
                }
                scale = ctx->radius;
                gameStateByteGatedNpcHelper(2, (s32)transform, 0, scale * 0.8f, scale * 1.2f, 0.5f);
                spawnNpcType0xAFromTemplate((s32)ctx->frame.m[0], ctx->radius * 4.0f);
                if (ctx->type != 3) {
                    play3DSoundEvent(NULL, (void *)ctx, (void *)ctx->frame.m[3], 24.0f, 0.3f, 0, 0x22, 0x7D, 0x50);
                } else {
                    play3DSoundEvent(NULL, (void *)ctx, (void *)ctx->frame.m[3], 24.0f, 0.8f, 0, 0x22, 0x7F, 0x50);
                }
            }
            /* fall through */
        case 4:
            destroyNpcSlotByIndex(self->unk16);
            return 1;
        }
        if (ctx->tmpl->unk88 == 0 || isNpcWithinActiveReferenceRange(ctx->frame.m[0]) != 0) {
            ctx->outOfRange = 0;
        } else if (++ctx->outOfRange >= 0x15) {
            destroyNpcSlotByIndex(self->unk16);
            return 1;
        }
        destroyObjectOwnedNpcSlot(ctx->object);
        if (ctx->dat.unk00 != 0xFF) {
            walkDatTreeAndScaleLeafByFloat(&ctx->dat, (s32)ctx->mesh, *(f32 *)arg2);
        }
        return 1;
    case 4:
        {
            struct ShuttleDrawMsg *draw = arg2;

            if (ctx->type != 3) {
                struct ShuttleBone *bone;
                f32 (*m)[3];

                bone = ctx->boneA;
                m = ctx->wingA->m;
                shuttleBoneBegin(m, bone);
                composeRotationMatrixSlot2(m, ctx->wingAngle);
                shuttleBoneEnd(m, bone);
                bone = ctx->boneB;
                m = ctx->wingB->m;
                shuttleBoneBegin(m, bone);
                composeRotationMatrixSlot2(m, -ctx->wingAngle);
                shuttleBoneEnd(m, bone);
            }
            mat34CrossRowsAndCopyPos(ctx->mesh->meshdef0[0].mtx, ctx->frame.m, ctx->scale);
            if (addNpcToVisibilityBucket(draw->render, ctx->mesh, ctx->frame.m[0], ctx->radius) != 0 &&
                ctx->dat.unk00 != 0xFF) {
                walkDatTreeAndVisitChildren(&ctx->dat, (void *)ctx->mesh, (void *)draw);
            }
            if (ctx->audioOn == 1) {
                updateActive3DAudioSource((void *)ctx->audio, (void *)ctx, (void *)ctx->frame.m[3], 0x6E);
            }
        }
        return 1;
    case 6:
        if (*(u16 *)arg2 != 0xFFFF) {
            f32 *p;
            f32 len;

            p = getNpcContextField8(*(u16 *)arg2);
            v[0] = ctx->frame.m[0][0] - p[0];
            v[1] = ctx->frame.m[0][1] - p[1];
            v[2] = ctx->frame.m[0][2] - p[2];
            len = vec3Length(v);
            if (len > 0.0f) {
                v[0] = v[0] / len * 0.2f;
                v[1] = v[1] / len * 0.2f;
                v[2] = v[2] / len * 0.2f;
                syncType1ActorFrameToAnchorIfZeroGate(ctx->object, v);
            }
        }
        return 1;
    case 5:
        {
            struct ShuttleHitMsg *hit = arg2;

            if (getNpcCurrentHealth(ctx->object) > 0) {
                if (hit->unk08 != NULL) {
                    f32 s;

                    s = 0.2f;
                    vec3ExtrapolateFirstOrder(hit->unk08, 0, v, s);
                    if (hit->unk04 != 0xC) {
                        distanceAndDopplerNpcHelper(v, 0.05f, s);
                        spawnNpcType0xAFromTemplate((s32)v, s);
                    } else {
                        spawnRandomScaleColoredEffectAltVariant((s32)v, 0.4f);
                    }
                }
                if (ctx->type != 3) {
                    play3DSoundEvent(NULL, (void *)ctx, (void *)ctx->frame.m[3], 18.0f, 0.1f, 0, 0x4F, 0x78, 0x50);
                } else {
                    play3DSoundEvent(NULL, (void *)ctx, (void *)ctx->frame.m[3], 20.0f, 0.3f, 0, 0x4F, 0x78, 0x50);
                }
                if (getObjectDetailLevel(ctx->object) == 1 && D_main_bss_80130B39 == 0) {
                    func_mission_overlay_800EFD6C(500);
                }
                if (dealDamageToNpc(ctx->object, hit->unk06) <= 0) {
                    npcShuttleHandleDestruction(ctx, hit->unk00, hit->unk02, hit->unk04);
                    unregisterAndFreeNpcSlot(ctx->unk54, self);
                    unregisterAndFreeNpcSlot(ctx->unk56, self);
                    unregisterAndFreeNpcSlot(ctx->unk58, self);
                    if (ctx->unk5A != 0xFFFF) {
                        unregisterAndFreeNpcSlot(ctx->unk5A, self);
                    }
                    popNpcSlotFromTail(D_main_bss_80139560[10], self);
                    {
                        struct ShuttleTmpl *t = ctx->tmpl;

                        datItemSetObjectiveBooleanCount(t->objective.v[2], t->objective.v[3], t->objective.v[0],
                                                        t->objective.v[1], t->objective.v[4], ctx->tmpl->objective.v[5]);
                    }
                    tallyMidDetailObject(self);
                    setObjectFlagBit4((void *)self);
                }
            }
            if (hit->unk00 != 0xFFFF) {
                destroyNpcSlotByIndex(hit->unk00);
            }
        }
        return 1;
    case 9:
        {
            struct ShuttleSetMsg *set = arg2;

            switch (set->unk18) {
            case 0:
                if (set->unk00.asInt == 1) {
                    /* open (unk04 != 0) or fold the wings over unk08 seconds. The sound is written in both
                       arms: cross-jumping merges the tails, so the division ends up after the join. */
                    if ((s32)set->unk04.asFloat == 0) {
                        ctx->wingRate = -1.0f / set->unk08.asFloat;
                        if (ctx->type != 3) {
                            play3DSoundEvent(NULL, (void *)ctx, (void *)ctx->frame.m[3], 10.0f, 0.1f, 0, 0x50, 0x78,
                                             0x28);
                        }
                    } else {
                        ctx->wingRate = 1.0f / set->unk08.asFloat;
                        if (ctx->type != 3) {
                            play3DSoundEvent(NULL, (void *)ctx, (void *)ctx->frame.m[3], 10.0f, 0.1f, 0, 0x50, 0x78,
                                             0x28);
                        }
                    }
                }
                break;
            case 1:
                setType1ActorParams(ctx->object, set->unk00.asFloat, set->unk08.b.unk09, set->unk08.b.unk0A,
                                    set->unk08.b.unk08, set->unk04.asInt);
                return 1;
            case 6:
                if (ctx->type != 2) {
                    u.ev.unk00 = set->unk00.h.hi;
                    u.ev.unk02 = 0xFFFF;
                    u.ev.unk04 = 7;
                    u.ev.unk06 = set->unk00.h.lo;
                    u.ev.unk08 = 0;
                    slotDispatcherIter(self->unk16, 5, (void *)&u.ev);
                }
                break;
            case 7:
                {
                    char *n = set->unk00.asName;

                    if (*n == '+') {
                        initActorAsType4(ctx->object, n + 1, getActorCurrentValueByType(ctx->object),
                                         ctx->tmpl->unkAC, ctx->tmpl->unkA8);
                        flags = (ctx->tmpl->unkA0 != 0) << 6;
                        if (ctx->tmpl->unkA4 != 0) {
                            flags |= 0x80;
                        }
                        updateObjectFlags110(ctx->object, flags, flags ^ 0xFFFF);
                    }
                }
                return 1;
            case 8:
                if (getNpcCurrentHealth(ctx->object) > 0) {
                    unregisterAndFreeNpcSlot(ctx->unk56, self);
                    ctx->unk56 = popNpcSlotFromTail(D_main_bss_80139560[set->unk00.asInt == 1 ? 0x17 : 0x16], self);
                    unregisterAndFreeNpcSlot(ctx->unk58, self);
                    ctx->unk58 = popNpcSlotFromTail(D_main_bss_80139560[set->unk00.asInt == 1 ? 7 : 9], self);
                    if (ctx->unk5A != 0xFFFF) {
                        unregisterAndFreeNpcSlot(ctx->unk5A, self);
                        if (ctx->tmpl->unkC0 != 0) {
                            ctx->unk5A = popNpcSlotFromTail(D_main_bss_80139560[set->unk00.asInt == 1 ? 0xD : 0xC], self);
                        }
                    }
                    setObjectDetailLevel(ctx->object, set->unk00.asInt);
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

INCLUDE_ASM("asm/nonmatchings/mission_overlay/npc_shuttle", fake_func_800D4EC4);

/* Garbage words in the alignment padding after the last literal. */
__asm__(".section .rodata\n"
        ".word 0x8FC30020\n"
        ".word 0x30624000\n"
        ".section .text\n");
