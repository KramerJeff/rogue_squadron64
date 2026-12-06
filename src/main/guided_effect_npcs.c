#include "common.h"

#include "main/guided_effect_npcs.h"
#include "main/npc_slots.h"
#include "main/192E0.h"
#include "mission_overlay/npc_actor_helpers.h"
#include "main/npc_cues_emitters.h"
#include "main/math_vec_trig.h"
#include "main/streamed_voices_3d_audio.h"
#include "main/bss_80139020.h"
#include "main/grid_cell_mesh.h"
#include "main/mesh_objects.h"
#include "main/object_collision.h"
#include "main/craft_npc_spawning.h"
#include "main/random_effect_npcs.h"
#include "main/debris_npcs.h"
#include "mission_stats.h"
#include "common_variables.h"

void vec3Cross(f32 *, f32 *, f32 *);
void orthonormalizeFrame(f32 *);

static inline f32 fabsfAsm(f32 x) { f32 r; __asm__ volatile("abs.s %0,%1" : "=f"(r) : "f"(x)); return r; }
static inline f32 sqrtfAsm(f32 x) { f32 r; __asm__ volatile("sqrt.s %0,%1" : "=f"(r) : "f"(x)); return r; }

typedef AimConeVec3 GuidedVec3;

/* Rows of the effect's frame: position, forward, up, velocity. */
typedef struct {
    GuidedVec3 pos; /* 0x00 */
    GuidedVec3 dir; /* 0x0C */
    GuidedVec3 up;  /* 0x18 */
    GuidedVec3 vel; /* 0x24 */
} GuidedRows;

typedef union {
    Mat4x3 m;
    GuidedRows r;
} GuidedFrame;

/* A 3D audio node (0x44 bytes). */
typedef struct {
    struct factor5_list_node node; /* 0x00 */
    u32 unk40;                     /* 0x40 */
} GuidedAudioNode;

/* The state of a guided weapon effect (missile, torpedo), the context of guidedEffectNpcHandler. */
typedef struct {
    struct D_main_bss_801394E8_type *mesh; /* 0x00 */
    GuidedFrame frame;                     /* 0x04 */
    GuidedVec3 scale;                      /* 0x34 */
    f32 age;                               /* 0x40 */
    u16 owner;                             /* 0x44 */
    u16 trail;                             /* 0x46: trail debris NPC slot */
    u16 strength;                          /* 0x48 */
    s16 type;                              /* 0x4A: weapon category */
    u16 targetChain;                       /* 0x4C: slot chain that holds the target */
    u16 targetLink;                        /* 0x4E */
    u8 homing;                             /* 0x50 */
    u8 homingArmed;                        /* 0x51 */
    u8 expired;                            /* 0x52 */
    u8 avoidTerrain;                       /* 0x53 */
    f32 lifetime;                          /* 0x54 */
    f32 speed;                             /* 0x58 */
    f32 accel;                             /* 0x5C */
    f32 steerTimer;                        /* 0x60 */
    f32 steerPeriod;                       /* 0x64 */
    f32 turnRate;                          /* 0x68 */
    f32 maxSpeed;                          /* 0x6C */
    f32 homingDelay;                       /* 0x70 */
    f32 beepTimer;                         /* 0x74 */
    u16 event;                             /* 0x78: spawnMultiEventNpcWrapper NPC, sent action 12 on expiry */
    u8 lockWarning;                        /* 0x7A: the target is the player */
    u8 lockToneOn;                         /* 0x7B */
    GuidedAudioNode lockTone;              /* 0x7C */
    u8 audio;                              /* 0xC0: flight sound node index, 0xFF = none */
    u8 puffOnExpire;                       /* 0xC1: type 0xE: burst into 7 cues when it expires */
    u8 unkC2;                              /* 0xC2: set by message 10 id 5, not read here */
    u8 burst;                              /* 0xC3: aim that burst at NPC targets */
} GuidedEffect; // size 0xC4

/* The pool of flight sound nodes and the stack of free node indices. */
GuidedAudioNode D_main_bss_80139750[4];
u8 D_main_bss_80139860;
s8 bss_pad_5FA70[3];
u8 D_main_bss_80139864[4];

extern u8 D_main_bss_80138058[];
f32 wrapAngleToCyclicRange(f32, f32, void *, s32);

void steerOrientationTowardTarget(GuidedEffect *s, f32 *tgt, f32 dt) {
    f32 d[3];
    GuidedVec3 n;
    f32 c[3];
    f32 q[4];
    f32 pr[3];
    f32 q2[4];
    f32 v[3];
    f32 up[3];
    f32 c2[3];
    f32 len;
    f32 lim;
    f32 ang;

    lim = 0.0f;
    s->steerTimer = s->steerTimer - dt;
    if (s->steerTimer <= lim) {
        s->steerTimer = s->steerPeriod;
        d[0] = tgt[0] - s->frame.r.pos.v[0];
        d[1] = tgt[1] - s->frame.r.pos.v[1];
        d[2] = tgt[2] - s->frame.r.pos.v[2];
        if (s->lockWarning != 0) {
            f32 l = vec3Length(d); /* needed to match: the compare uses the call result, len is a copy */

            len = l;
            s->beepTimer = s->beepTimer - dt;
            if (l > 6.0f) {
                if (s->beepTimer <= lim) {
                    if (s->lockToneOn == 1) {
                        s->lockToneOn = 0;
                        factor5RemoveListNode(&s->lockTone.node);
                    }
                    s->beepTimer = len / 25.0f;
                    play3DSoundEvent(NULL, (struct Unk3DVecCopy *)s->frame.m[0],
                                     (struct Unk3DVecCopy *)s->frame.m[3], 24.0f, 0.1f, 0, 0x40, 0x7F, 0x28);
                }
            } else {
                s->beepTimer = lim;
                if (s->lockToneOn == 0) {
                    s->lockToneOn = 1;
                    play3DSoundEventVariant((struct Unk3DAudioNode *)&s->lockTone, (struct Unk3DVecCopy *)s->frame.m[0],
                                            (struct Unk3DVecCopy *)s->frame.m[3], 24.0f, 0.1f, 7, 0x41, 1, 0x7F, 0x28);
                }
            }
        }
        if (vec3Length(d) < 4.0f) {
            s->avoidTerrain = 0;
        }
        vec3NormalizeInto(n.v, d);
        vec3Cross(c, s->frame.m[1], n.v);
        if (vec3Length(c) > 0.00001f) {
            lim = s->turnRate * 30.0f * dt;
            ang = constMinusSinfApprox(vec3Dot(n.v, s->frame.m[1])) * 57.29578f;
            if (ang > lim) {
                ang = lim;
            } else if (ang < -lim) {
                ang = -lim;
            }
            quatFromAxisAngleSafe(q, c, ang);
            rotateVec3ByQuat(q, s->frame.m[1], n.v);
            s->frame.r.dir = n;
            rotateVec3ByQuat(q, s->frame.m[2], n.v);
            s->frame.r.up = n;
            orthonormalizeFrame(s->frame.m[0]);
        }
        if (s->avoidTerrain == 1) {
            pr[0] = s->frame.r.pos.v[0] + ((s->frame.r.vel.v[0] == 0.0f) ? 0.0f : 1.0f / s->frame.r.vel.v[0] * 4.0f) * (dt * 30.0f);
            pr[1] = s->frame.r.pos.v[1] + ((s->frame.r.vel.v[1] == 0.0f) ? 0.0f : 1.0f / s->frame.r.vel.v[1] * 4.0f) * (dt * 30.0f);
            pr[2] = s->frame.r.pos.v[2] + ((s->frame.r.vel.v[2] == 0.0f) ? 0.0f : 1.0f / s->frame.r.vel.v[2] * 4.0f) * (dt * 30.0f);
            if (wrapAngleToCyclicRange(pr[0], pr[2], D_main_bss_80138058, 0) - s->frame.r.pos.v[1] < 0.1f) {
                lim = (s->turnRate + 2.0f) * s->speed * (dt * 30.0f);
                v[0] = s->frame.r.dir.v[0];
                v[1] = 0.0f;
                v[2] = s->frame.r.dir.v[2];
                up[0] = 0.0f;
                up[1] = 1.0f;
                up[2] = 0.0f;
                normalize_vector(v);
                vec3Cross(c2, up, v);
                if (vec3Length(c2) > 0.000001f) {
                    if (lim < 0.0f) {
                        ang = -15.0f;
                        quatFromAxisAngleSafe(q2, c2, (lim < ang) ? ang : lim);
                        rotateVec3ByQuat(q2, s->frame.m[1], n.v);
                        s->frame.r.dir = n;
                        rotateVec3ByQuat(q2, s->frame.m[2], n.v);
                        s->frame.r.up = n;
                        orthonormalizeFrame(s->frame.m[0]);
                    } else if (lim > 0.0f) {
                        ang = 15.0f;
                        quatFromAxisAngleSafe(q2, c2, (lim > ang) ? ang : lim);
                        rotateVec3ByQuat(q2, s->frame.m[1], n.v);
                        s->frame.r.dir = n;
                        rotateVec3ByQuat(q2, s->frame.m[2], n.v);
                        s->frame.r.up = n;
                        orthonormalizeFrame(s->frame.m[0]);
                    }
                }
            }
        }
    }
    s->accel = s->accel + 0.4f;
    s->speed = s->speed + s->accel;
    if (s->speed > s->maxSpeed) {
        s->speed = s->maxSpeed;
    }
    s->frame.r.vel.v[0] = s->frame.r.dir.v[0] * s->speed;
    s->frame.r.vel.v[1] = s->frame.r.dir.v[1] * s->speed;
    s->frame.r.vel.v[2] = s->frame.r.dir.v[2] * s->speed;
    s->frame.r.pos.v[0] = s->frame.r.pos.v[0] + s->frame.r.vel.v[0] * dt;
    s->frame.r.pos.v[1] = s->frame.r.pos.v[1] + s->frame.r.vel.v[1] * dt;
    s->frame.r.pos.v[2] = s->frame.r.pos.v[2] + s->frame.r.vel.v[2] * dt;
}

/* Turns the expired effect back toward level flight and lets it fall. */
void levelOrientationToReferenceAxis(GuidedEffect *s, f32 dt) {
    GuidedVec3 ref = { { 0.0f, 1.0f, 0.0f } };
    f32 q[4];
    GuidedVec3 cr;
    f32 ang;
    f32 x;
    f32 y;

    ang = constMinusSinfApprox(vec3Dot(ref.v, s->frame.m[1])) * 57.29578f;
    if (1.0f < fabsfAsm(ang)) {
        vec3Cross(cr.v, s->frame.m[1], ref.v);
        if (vec3Length(cr.v) > 0.00001f) {
            if (ang < 0.0f) {
                quatFromAxisAngle(q, cr.v, (ang < -15.0f) ? -15.0f : ang);
            } else if (ang > 0.0f) {
                quatFromAxisAngle(q, cr.v, (ang > 15.0f) ? 15.0f : ang);
            }
            rotateVec3ByQuat(q, s->frame.m[1], cr.v);
            s->frame.r.dir = cr;
            rotateVec3ByQuat(q, s->frame.m[2], cr.v);
            s->frame.r.up = cr;
            orthonormalizeFrame(s->frame.m[0]);
        }
    }
    x = s->frame.r.dir.v[0] * s->speed;
    y = s->frame.r.dir.v[1] * s->speed;
    s->accel = s->accel + 0.4f;
    s->frame.r.vel.v[0] = x;
    s->frame.r.vel.v[1] = y + s->accel;
    s->frame.r.vel.v[2] = s->frame.r.dir.v[2] * s->speed;
    s->frame.r.pos.v[0] = s->frame.r.pos.v[0] + (s->frame.r.vel.v[0] * dt);
    s->frame.r.pos.v[1] = s->frame.r.pos.v[1] + (s->frame.r.vel.v[1] * dt);
    s->frame.r.pos.v[2] = s->frame.r.pos.v[2] + (s->frame.r.vel.v[2] * dt);
}

typedef AimConeVec3 TrailVec3;

typedef struct {
    u8 b[5];
} TrailTargetTypes;

typedef struct {
    s16 cmd;
    u16 arg;
    s32 zero;
    f32 a;
    f32 b;
    f32 c;
    u8 flag;
    u8 pad15[0x20 - 0x15];
} TrailCueCmd;

typedef struct {
    TrailVec3 pos;
    TrailVec3 dir;
    TrailVec3 up;
    TrailVec3 fwd;
} TrailCue;

typedef struct {
    TrailTargetTypes types;
    struct UnkAimCone aim;
} TrailTargetQuery;

extern f32 D_main_8009ED60[4];

static const TrailTargetTypes kTrailTargetTypes = { { 0x1F, 5, 6, 7, 0xFF } };

static inline s32 findTrailPuffTargets(GuidedEffect *obj, u16 *hits, TrailTargetQuery *query) {
    s32 n;
    s32 i;

    query->types = kTrailTargetTypes;
    {
        f32 *src = obj->frame.r.pos.v;
        query->aim.pos.v[0] = src[0];
        query->aim.pos.v[1] = src[1];
        query->aim.pos.v[2] = src[2];
    }
    query->aim.dir = obj->frame.r.dir;
    query->aim.angleDeg = 35.0f;
    query->aim.maxRange = 35.0f;
    query->aim.minRange = 0.0f;
    query->aim.slotTypes = query->types.b;
    query->aim.self = 0xFFFF;
    query->aim.skipFlagged = 1;
    n = acquireNpcTargetsInAimCone(&query->aim);
    if (n > 0) {
        struct UnkAimCone *aim = &query->aim;

        /* repeat the hits to fill all 7 entries */
        for (i = 0; n < 7; i++, n++) {
            aim->ids[n] = aim->ids[i];
        }
    }
    zmemcpy((u8 *)hits, (u8 *)query->aim.ids, 0xE);
    return n;
}

s32 emitTrailPuffAndCue(GuidedEffect *arg0, f32 dt) {
    u16 hits[7];
    s32 i;
    s32 slot;
    /* the target's emit locals reuse the target query's stack space */
    union {
        TrailTargetQuery query;
        struct {
            TrailCueCmd cmd;
            f32 q0[4];
            f32 q1[4];
            f32 q2[4];
            f32 cr[3];
            u8 unused8C[0x1C]; /* frame space the code never touches */
        } emit;
    } u;
    TrailCue cue;

    if (arg0->burst == 0 || findTrailPuffTargets(arg0, hits, &u.query) == 0) {
        arg0->burst = 0;
    }
    u.emit.cmd.zero = 0;
    u.emit.cmd.flag = 1;
    u.emit.cmd.a = 15.0f;
    u.emit.cmd.b = 10.0f;
    u.emit.cmd.c = 7.5f;
    cue.pos = arg0->frame.r.pos;
    for (i = 0; i < 7; i++) {
        if (i == 0) {
            cue.dir = arg0->frame.r.dir;
            cue.up = arg0->frame.r.up;
            cue.fwd = cue.dir;
            vec3Cross(u.emit.cr, arg0->frame.r.up.v, arg0->frame.r.dir.v);
            quatFromAxisAngle(u.emit.q0, u.emit.cr, 6.25f);
        } else {
            quatFromAxisAngle(u.emit.q1, arg0->frame.r.dir.v, i * 60.0f);
            quatMultiply(u.emit.q1, u.emit.q0, u.emit.q2);
            rotateVec3ByQuat(u.emit.q2, arg0->frame.r.dir.v, cue.dir.v);
            rotateVec3ByQuat(u.emit.q2, arg0->frame.r.up.v, cue.up.v);
            cue.fwd = cue.dir;
        }
        slot = dispatchCueByCategory(0xA, arg0->owner, cue.pos.v, &D_main_8009ED60[1], 0, arg0->speed, 1.0f);
        if (arg0->burst != 0) {
            u.emit.cmd.cmd = 0;
            u.emit.cmd.arg = hits[i];
            slotDispatcherIter(slot, 0xA, &u.emit.cmd);
        }
        u.emit.cmd.cmd = 5;
        slotDispatcherIter(slot, 0xA, &u.emit.cmd);
    }

    return 1;
}

/* The spawn template dispatchCueByCategory (main/npc_cues_emitters) passes in message 1. */
typedef struct {
    GuidedVec3 scale;    /* 0x00 */
    GuidedFrame *frame;  /* 0x0C: position and orientation of the launcher */
    f32 speed;           /* 0x10 */
    s32 type;            /* 0x14 */
    u16 owner;           /* 0x18 */
    s16 unk1A;           /* 0x1A */
    u16 amount;          /* 0x1C */
} GuidedSpawnTmpl;

/* The template of byteAnimatedDebrisNpcHandler (the smoke trail); also its message 0x1000. */
typedef struct {
    f32 unk00;
    f32 unk04;
    f32 unk08;
    f32 unk0C;
    s16 unk10;
    u8 pad12[2];
    s32 unk14;
    u8 unk18;
    u8 unk19;
    u8 pad1A[2];
    f32 unk1C;
} GuidedTrailTmpl;

typedef struct {
    u8 pad00[0x28];
} GuidedHit;

/* Message 5 sent to the NPC that was hit. */
typedef struct {
    u16 unk0;
    u16 unk2;
    u16 unk4;
    u16 unk6;
    GuidedHit *hit;
} GuidedHitMsg;

/* Message 5 received: hit by a projectile. */
typedef struct {
    u16 projectile; /* 0x00 */
    u8 pad02[6];
    void *hit;      /* 0x08 */
} GuidedHurtMsg;

typedef struct {
    struct UnkRenderCtx *ctx;
} GuidedDrawMsg;

/* Message 10: set a parameter. */
typedef struct {
    s16 id;            /* 0x00 */
    u16 target;        /* 0x02 */
    f32 steerPeriod;   /* 0x04 */
    f32 lifetime;      /* 0x08 */
    f32 maxSpeed;      /* 0x0C */
    f32 turnRate;      /* 0x10 */
    u8 avoidTerrain;   /* 0x14 */
    u8 pad15[3];
    f32 value;         /* 0x18 */
} GuidedSetMsg;

/* Message 11: asks an NPC for its type. */
typedef struct {
    u16 unk0;
    s16 type;
} GuidedTypeQuery;

extern s32 D_main_bss_80139740;
extern u8 *D_main_bss_80130C04;
extern u16 D_main_bss_80139566;
extern u16 D_main_bss_80139568;
extern u16 D_main_bss_8013957C;
extern f32 D_main_bss_80139B58[3];
struct D_main_bss_801394E8_type *walkMeshdef0List(u8 *name);
void mat34CrossRowsAndCopyPosPtr(Mat4x3, Mat4x3, Vec3f);
/* The definition (main/npc_cues_emitters) takes the excluded index as u16; this caller passes it as an int
 * (li a3,-1 / lhu with no andi), so the original prototype it saw had an int there. */
u16 findNpcInScaledBoxRegionExcludingPair(f32 *, u16, f32, s32, u16, void *);
void spawnByteAnimDebrisDefault(f32 *);

s32 guidedEffectNpcHandler(struct D_80130BB8_type *self, u16 msg, void *arg2) {
    GuidedTrailTmpl tmpl;
    f32 vec[3];
    GuidedHit hit;
    GuidedHitMsg hmsg;
    GuidedEffect *s;

    s = self->unk04;
    switch (msg) {
    case 1: {
        GuidedSpawnTmpl *t = arg2;
        GuidedFrame *src;
        u8 *pal;

        s->mesh = walkMeshdef0List((u8 *)D_main_8009ED00[t->type]);
        s->mesh->unk04 = D_main_8009ED60;
        self->unk08 = &s->frame;
        self->unk0C = (u32)s->mesh;
        src = t->frame;
        s->scale = t->scale;
        s->frame.r.dir = src->r.dir;
        s->frame.r.up = src->r.up;
        s->frame.r.vel.v[0] = src->r.dir.v[0] * t->speed;
        s->frame.r.vel.v[1] = src->r.dir.v[1] * t->speed;
        s->frame.r.vel.v[2] = src->r.dir.v[2] * t->speed;
        {
            f32 r = sqrtfAsm(s->mesh->object_entry->afloat_list[3]) * s->scale.v[2];

            s->frame.r.pos.v[0] = src->r.pos.v[0] + src->r.dir.v[0] * r + s->frame.r.vel.v[0] / 30.0f;
            s->frame.r.pos.v[1] = src->r.pos.v[1] + src->r.dir.v[1] * r + s->frame.r.vel.v[1] / 30.0f;
            s->frame.r.pos.v[2] = src->r.pos.v[2] + src->r.dir.v[2] * r + s->frame.r.vel.v[2] / 30.0f;
        }
        s->speed = vec3Length(s->frame.m[3]);
        s->accel = 0.0f;
        s->strength = t->amount;
        s->owner = t->owner;
        s->age = 0.0f;
        s->homingDelay = 0.2f;
        s->type = t->type;
        s->targetChain = 0xFFFF;
        s->homingArmed = 0;
        s->homing = 0;
        s->expired = 0;
        s->steerTimer = 0.0f;
        s->steerPeriod = 0.0f;
        s->avoidTerrain = 1;
        if (s->type == 0xE) {
            s->lifetime = 0.2f;
            s->puffOnExpire = 1;
        } else {
            s->lifetime = 3.0f;
            s->puffOnExpire = 0;
        }
        if (D_main_bss_80130B39 != 0) {
            s->lifetime = 0.8f;
        }
        s->audio = 0xFF;
        s->unkC2 = 0;
        s->burst = 0;
        s->lockWarning = 0;
        s->lockToneOn = 0;
        s->beepTimer = 0.0f;
        s->maxSpeed = s->turnRate = 5.0f;
        tmpl.unk00 = s->frame.r.pos.v[0];
        tmpl.unk04 = s->frame.r.pos.v[1];
        tmpl.unk08 = s->frame.r.pos.v[2];
        tmpl.unk0C = 1.3f;
        tmpl.unk14 = D_main_bss_80139740;
        tmpl.unk18 = D_main_8009ECF0[s->type];
        tmpl.unk19 = D_main_8009ECF0[s->type] + 0x10;
        tmpl.unk1C = 60.0f;
        tmpl.unk10 = 0x100;
        s->trail = spawnNpcOfType((npc_update)byteAnimatedDebrisNpcHandler, &tmpl, 2, self->unk19 + 10);
        switch (s->type) {
        case 0xA:
        case 0xE:
            pal = D_main_bss_80130C04 + 0x140;
            popNpcSlotFromTail(D_main_bss_80139566, self);
            break;
        case 0xD:
            pal = D_main_bss_80130C04 + 0x180;
            popNpcSlotFromTail(D_main_bss_80139566, self);
            break;
        default:
            pal = D_main_bss_80130C04 + 0x160;
            popNpcSlotFromTail(D_main_bss_80139568, self);
            break;
        }
        popNpcSlotFromTail(D_main_bss_8013957C, self);
        vec[0] = vec[1] = 0.0f;
        vec[2] = -0.1f;
        s->event = spawnMultiEventNpcWrapper(self->unk16, 0.03f, 0xC, (s32)vec, (s32)pal, 0, 1);
        break;
    }
    case 2:
        if (s->trail != 0xFFFF) {
            destroyNpcSlotByIndex(s->trail);
        }
        if (s->lockToneOn == 1) {
            s->lockToneOn = 0;
            factor5RemoveListNode(&s->lockTone.node);
        }
        if (s->audio != 0xFF) {
            factor5RemoveListNode(&D_main_bss_80139750[s->audio].node);
            D_main_bss_80139864[D_main_bss_80139860++] = s->audio;
        }
        if (s->homing == 1 && s->targetChain != 0xFFFF && findActiveNpcInSlotChain(s->targetChain, NULL) != 0xFFFF) {
            unregisterAndFreeNpcSlot(s->targetLink, getNpcContextByIndex(s->targetLink));
        }
        releaseMeshAsset(s->mesh);
        return 1;
    case 3: {
        f32 dt = *(f32 *)arg2;
        u16 found;
        u16 idx;

        s->age += dt;
        if (s->homingDelay <= s->age && s->homingArmed == 1) {
            s->homing = 1;
        }
        if (s->expired == 0) {
            if (s->age >= s->lifetime) {
                s->expired = 1;
                s->accel = 0.0f;
                if (s->lockToneOn == 1) {
                    s->lockToneOn = 0;
                    factor5RemoveListNode(&s->lockTone.node);
                }
                if (s->event != 0xFFFF) {
                    sendSlotActionTwelve(s->event);
                }
                if (s->puffOnExpire != 0) {
                    emitTrailPuffAndCue(s, dt);
                    destroyNpcSlotByIndex(self->unk16);
                    return 1;
                }
            }
            if (s->homing == 0 || s->targetChain == 0xFFFF) {
            integrate:
                s->frame.r.pos.v[0] += s->frame.r.vel.v[0] * dt;
                s->frame.r.pos.v[1] += s->frame.r.vel.v[1] * dt;
                s->frame.r.pos.v[2] += s->frame.r.vel.v[2] * dt;
            } else if ((idx = findActiveNpcInSlotChain(s->targetChain, NULL)) != 0xFFFF) {
                struct D_80130BB8_type *npc = getNpcContextByIndex(idx);

                if (npc->unk0C != 0) {
                    GuidedFrame blk = *(GuidedFrame *)npc->unk08;

                    transformMeshPartIntoWorld((struct D_main_bss_801394E8_type *)npc->unk0C, blk.m[0]);
                    steerOrientationTowardTarget(s, blk.m[0], dt);
                } else {
                    steerOrientationTowardTarget(s, npc->unk08, dt);
                }
            } else {
                /* The target is gone: fly straight on. This block between the steering calls and the join keeps
                 * jump2 from cross-jumping the two steerOrientationTowardTarget calls. */
                s->homing = 0;
                goto integrate;
            }
            found = findNpcInScaledBoxRegionExcludingPair(s->frame.m[0], self->unk16, dt,
                                                          s->age < 1.0f ? s->owner : -1, D_main_bss_8013957C, &hit);
            if (found != 0xFFFF) {
                if (s->owner == getPlayerField2(0)) {
                    missionStats.shots_landed++;
                }
                hmsg.unk0 = self->unk16;
                hmsg.unk2 = s->owner;
                hmsg.unk4 = s->type;
                hmsg.unk6 = s->strength;
                hmsg.hit = &hit;
                slotDispatcherIter(found, 5, &hmsg);
                if (hmsg.unk0 == 0xFFFF) {
                    goto explode;
                }
            }
        } else {
            levelOrientationToReferenceAxis(s, dt);
        }
        {
            f32 h = wrapAngleToCyclicRange(s->frame.r.pos.v[0], s->frame.r.pos.v[2], D_main_bss_80138058, 0);

            if (h <= s->frame.r.pos.v[1]) {
                f32 v[3];

                s->frame.r.pos.v[1] = h;
            explode:
                v[0] = 0.0f;
                v[1] = 0.0f;
                v[2] = 0.0f;
                spawnRandomScaleEffectDefault((s32)s->frame.m[0]);
                play3DSoundEvent(NULL, (struct Unk3DVecCopy *)s->frame.m[0], (struct Unk3DVecCopy *)v, 24.0f, 0.5f, 0,
                                 0x21, 0x7D, 0x50);
                spawnByteAnimDebrisDefault(s->frame.m[0]);
                destroyNpcSlotByIndex(self->unk16);
                return 1;
            }
        }
        if (s->trail != 0xFFFF) {
            tmpl.unk00 = s->frame.r.pos.v[0];
            tmpl.unk04 = s->frame.r.pos.v[1];
            tmpl.unk08 = s->frame.r.pos.v[2];
            tmpl.unk0C = 1.3f;
            tmpl.unk10 = 1;
            slotDispatcherIter(s->trail, 0x1000, &tmpl);
        }
        {
            f32 d;
            f32 d2;

            d = s->frame.r.pos.v[0] - D_main_bss_80139B58[0];
            d2 = d * d;
            d = s->frame.r.pos.v[1] - D_main_bss_80139B58[1];
            d2 += d * d;
            d = s->frame.r.pos.v[2] - D_main_bss_80139B58[2];
            d2 += d * d;

            if (s->audio != 0xFF) {
                if (d2 > 2.25f) {
                    factor5RemoveListNode(&D_main_bss_80139750[s->audio].node);
                    D_main_bss_80139864[D_main_bss_80139860++] = s->audio;
                    s->audio = 0xFF;
                } else {
                    updateActive3DAudioSource((struct Unk3DAudioSource *)&D_main_bss_80139750[s->audio],
                                              (struct Unk3DVec *)s->frame.m[0], (struct Unk3DVec *)s->frame.m[3], 0x50);
                    return 1;
                }
            } else if (D_main_bss_80139860 != 0 && d2 < 2.25f) {
                s->audio = D_main_bss_80139864[--D_main_bss_80139860];
                play3DSoundEventVariant((struct Unk3DAudioNode *)&D_main_bss_80139750[s->audio],
                                        (struct Unk3DVecCopy *)s->frame.m[0], (struct Unk3DVecCopy *)s->frame.m[3],
                                        1.5f, 0.5f, 0xF, 0x33, 0xA, 0x50, 0x14);
                return 1;
            }
        }
        break;
    }
    case 4:
        mat34CrossRowsAndCopyPosPtr(s->mesh->meshdef0[0].mtx, s->frame.m, s->scale.v);
        addNpcToVisibilityBucket(((GuidedDrawMsg *)arg2)->ctx, s->mesh, s->frame.m[0], 1.0f);
        if (s->lockToneOn != 0) {
            updateActive3DAudioSource((struct Unk3DAudioSource *)&s->lockTone, (struct Unk3DVec *)s->frame.m[0],
                                      (struct Unk3DVec *)s->frame.m[3], 0x28);
            return 1;
        }
        break;
    case 10: {
        GuidedSetMsg *m = arg2;

        switch (m->id) {
        case 0:
            if (s->type == 0xE) {
                s->burst = 1;
                break;
            }
            if (m->target != 0xFFFF) {
                if (s->targetChain == 0xFFFF) {
                    s->targetChain = allocateNpcSlot(self);
                }
                if (s->targetChain != 0xFFFF) {
                    s->targetLink = popNpcSlotFromTail(s->targetChain, getNpcContextByIndex(m->target));
                    if (s->targetLink == 0xFFFF) {
                        break;
                    }
                    s->homingArmed = 1;
                    s->steerPeriod = m->steerPeriod;
                    if (m->lifetime != 0.0f) {
                        s->lifetime = m->lifetime;
                    } else {
                        s->lifetime = 12.0f;
                    }
                    if (m->avoidTerrain < 2) {
                        s->avoidTerrain = m->avoidTerrain;
                    } else {
                        s->avoidTerrain = 1;
                    }
                    if (m->maxSpeed > 0.0f) {
                        s->maxSpeed = m->maxSpeed;
                    }
                    if (m->turnRate >= 0.0f) {
                        s->turnRate = m->turnRate;
                    }
                    if (m->target == getPlayerField2(0)) {
                        s->lockWarning = 1;
                        break;
                    }
                }
            }
            return 1;
        case 3:
            s->maxSpeed = m->value;
        case 1: {
            f32 val = s->strength * m->value;

            if (val > 65535.0f) {
                val = 65535.0f;
            }
            s->strength = val;
            break;
        }
        case 4:
            s->homingDelay = m->value;
            break;
        case 5:
            s->unkC2 = 1;
            break;
        }
        break;
    }
    case 5:
        if (s->type == 0xB) {
            GuidedHurtMsg *m = arg2;

            if (m->hit != NULL) {
                spawnNpcType0xAFromTemplate((s32)m->hit, 0.4f);
            }
            play3DSoundEvent(NULL, (struct Unk3DVecCopy *)s->frame.m[0], (struct Unk3DVecCopy *)s->frame.m[0], 20.0f,
                             0.4f, 0, 0x22, 0x78, 0x50);
            if (m->projectile != 0xFFFF) {
                destroyNpcSlotByIndex(m->projectile);
            }
            /* needed to match: break here, return 1 at the two other destroy sites in message 3. With all three
             * the same, jump2 merges this copy into the first one; this way the other two merge into this one. */
            destroyNpcSlotByIndex(self->unk16);
            break;
        }
        return 1;
    case 11:
        switch (s->type) {
        case 0xA:
        case 0xB:
            ((GuidedTypeQuery *)arg2)->type = 0x1002;
            break;
        case 0xD:
            ((GuidedTypeQuery *)arg2)->type = 0x1003;
            break;
        case 0xE:
            ((GuidedTypeQuery *)arg2)->type = 0x1004;
            break;
        default:
            return 1;
        }
        break;
    }
    return 1;
}

void initWeaponSlotIndexTable(void) {
    s32 var_v1;
    u8 *why;

    var_v1 = 3;
    why = &D_main_bss_80139864[var_v1];
    for (; var_v1 >= 0; var_v1--) {
        *why-- = var_v1;
    }
    D_main_bss_80139860 = 4;
}

/* garbage words in the alignment padding after the last literal */
__asm__(".section .rodata\n"
        ".word 0x8E420030, 0x8E630010\n"
        ".section .text\n");
