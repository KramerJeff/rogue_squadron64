#include "common.h"
#include "main/streamed_voices_3d_audio.h"

#include "main/bss_80139020.h"

#include "main/asset_subchunk_loading.h"
#include "main/npc_cues_emitters.h"
#include "main/npc_slots.h"
#include "PR/os.h"
#include "main/math_vec_trig.h"
#include "main/craft_npc_spawning.h"
#include "main/mesh_objects.h"
#include "main/explosion_effects.h"
#include "main/string_utils.h"
#include "main/random_effect_npcs.h"
#include "mission_overlay/song_slots_cues.h"
#include "main/terrain_sampling.h"
#include "main/grid_cell_mesh.h"
#include "factor5_list.h"
#include "levels.h"
#include "main/object_collision.h"


u8 D_main_8009ECF0[] = {
    0x20,
    0x20,
    0x10,
    0x20,
    0x10,
    0x20,
    0x20,
    0x00,
    0x30,
    0x30,
    0x50,
    0x40,
    0x30,
    0x60,
    0x20,
    0x00,
};

char *D_main_8009ED00[] = {
    "red_laser",
    "red_laser",
    "green_laser",
    "red_laser",
    "green_laser",
    "red_laser",
    "red_laser",
    NULL,
    NULL,
    NULL,
    "i_missile",
    "i_missile",
    "ion_laser",
    "ph_torp",
    "i_missile",
};

f32 D_main_8009ED3C[] ={
    0.7f,
    1.2f,
    2.0f,
    4.0f,
    0.0f,
    1.0f,
    0.0f,
};

// DO NOT DELTE ME I AM REQUIRED FOR MATCHING
u32 data_pad_5D220[] = {
    0xC4400000,
    0xC4620000,
};

struct Vec3s {
    f32 x, y, z;
};

struct Blk30 {
    u32 w[12];
};

/* Rows of a cue's frame: position, forward, up, velocity. */
struct CueRows {
    struct Vec3s pos; /* 0x00 */
    struct Vec3s fwd; /* 0x0C */
    struct Vec3s up;  /* 0x18 */
    struct Vec3s vel; /* 0x24 */
};

union CueFrame {
    Mat4x3 m;
    struct CueRows r;
};

/* The state of a weapon cue (laser bolt, missile, torpedo), rs_malloc'ed in message 1. */
struct CueTracker {
    struct D_main_bss_801394E8_type mesh; /* 0x00 */
    union CueFrame frame;                 /* 0xB4 */
    f32 scale[3];                         /* 0xE4 */
    f32 age;                              /* 0xF0 */
    f32 lifetime;                         /* 0xF4 */
    u16 owner;                            /* 0xF8 */
    u16 trail;                            /* 0xFA: trail debris NPC slot */
    u16 strength;                         /* 0xFC */
    u8 kind;                              /* 0xFE: weapon category, 0x40/0x80 flags */
    u8 audio;                             /* 0xFF: audio node index, 0xFF = none */
    struct Vec3s unk100;                  /* 0x100 */
    f32 speed;                            /* 0x10C */
    f32 unk110;                           /* 0x110 */
    f32 turnRate;                         /* 0x114 */
    u16 slot;                             /* 0x118 */
    u16 target;                           /* 0x11A */
    u8 active;                            /* 0x11C */
}; // size 0x120

void vec3Cross(f32 *, f32 *, f32 *);
void orthonormalizeFrame(void *);

void checkTrackedNpcProximityForCue(struct CueTracker *arg0, f32 arg1) {
    struct Blk30 blk;
    struct Vec3s d;
    f32 axis[3];
    f32 quat[4];
    struct D_80130BB8_type *ctx;
    u16 idx;
    f32 lim;
    f32 ang;

    if (arg0->active == 1) {
        idx = findActiveNpcInSlotChain(arg0->slot, NULL);
        if (idx != 0xFFFF) {
            ctx = getNpcContextByIndex(idx);
            blk = *(struct Blk30 *)ctx->unk08;
            if (ctx->unk0C != 0) {
                transformMeshPartIntoWorld((struct D_main_bss_801394E8_type *)ctx->unk0C, (f32 *)&blk);
            }
            d.x = ((f32 *)&blk)[0] - arg0->frame.r.pos.x;
            d.y = ((f32 *)&blk)[1] - arg0->frame.r.pos.y;
            d.z = ((f32 *)&blk)[2] - arg0->frame.r.pos.z;
            vec3Cross(axis, arg0->frame.m[1], (f32 *)&d);
            if (vec3Length(axis) > 0.00001f) {
                lim = arg0->turnRate * 30.0f * arg1;
                normalize_vector((f32 *)&d);
                ang = constMinusSinfApprox(vec3Dot((f32 *)&d, arg0->frame.m[1])) * 57.29578f;
                if (lim < ang) {
                    ang = lim;
                } else if (ang < -lim) {
                    ang = -lim;
                }
                quatFromAxisAngleSafe(quat, axis, ang);
                rotateVec3ByQuat(quat, arg0->frame.m[1], (f32 *)&d);
                arg0->frame.r.fwd = d;
                rotateVec3ByQuat(quat, arg0->frame.m[2], (f32 *)&d);
                arg0->frame.r.up = d;
                orthonormalizeFrame(arg0->frame.m);
                if (vec3Dot((f32 *)&arg0->unk100, arg0->frame.m[1]) <= arg0->unk110) {
                    arg0->active = 0;
                }
            }
            arg0->frame.r.vel.x = arg0->frame.r.fwd.x * arg0->speed;
            arg0->frame.r.vel.y = arg0->frame.r.fwd.y * arg0->speed;
            arg0->frame.r.vel.z = arg0->frame.r.fwd.z * arg0->speed;
        } else {
            arg0->active = 0;
        }
    }
}

static inline f32 sqrtfAsm(f32 x) { f32 r; __asm__ volatile("sqrt.s %0,%1" : "=f"(r) : "f"(x)); return r; }

struct SprayHit {
    u8 pad00[0x18];
    f32 dist;
    u8 pad1C[0xC];
};

struct SprayHitMsg {
    u16 unk0;
    u16 unk2;
    u16 unk4;
    u16 unk6;
    void *hit;
};

struct UnkByteDebrisTemplate {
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
};

struct CueSpawnTmpl {
    f32 scale[3];           /* 0x00 */
    union CueFrame *frame;  /* 0x0C: position and orientation of the cue */
    f32 unk10;              /* 0x10: speed */
    s32 type;               /* 0x14 */
    u16 owner;              /* 0x18 */
    s16 unk1A;              /* 0x1A: spawn a trail */
    u16 amount;             /* 0x1C */
};

/* Message 0xB: asks an NPC for its type. */
struct CueTypeQuery {
    u16 unk0;
    s16 type;
};

struct CueDrawMsg {
    struct UnkRenderCtx *ctx;
};

/* Message 10: set a parameter. */
struct CueSetMsg {
    s16 id;        /* 0x00 */
    u16 target;    /* 0x02 */
    u8 pad04[8];
    f32 turnRate;  /* 0x0C */
    f32 angle;     /* 0x10 */
    u8 pad14[4];
    f32 value;     /* 0x18 */
    u8 flag;       /* 0x1C */
};

/* A 3D audio node (0x44 bytes) of the cue sound pool. */
struct CueAudioNode {
    struct factor5_list_node node; /* 0x00 */
    u32 unk40;                     /* 0x40 */
};

struct MissionStatsLocal {
    u32 completion_time;
    u32 shots_fired;
    u32 shots_landed;
};
extern struct MissionStatsLocal missionStats;

extern u32 D_main_bss_8013889C;
extern u16 D_main_bss_8013957C;
extern u16 D_main_bss_80139566;
extern u16 D_main_bss_80139568;
extern struct CueAudioNode D_main_bss_80139620[];
extern u8 D_main_bss_80139730;
extern u8 D_main_bss_80139734[4];
extern u8 D_main_bss_8013973A;
extern s32 D_main_bss_80139740;
extern f32 D_main_bss_80139B58[3];
extern u8 D_main_bss_80138058[];
void *rs_malloc(u32, u16);
f32 cosf(f32);
void mat34CrossRowsAndCopyPosPtr(Mat4x3, Mat4x3, Vec3f);
void spawnByteAnimDebrisWithParam(f32 *arg0, u8 arg1);

static inline s32 findNpcInScaledBoxRegionInl(f32 *arg0, f32 arg1, u16 arg2, u16 arg3, f32 *arg4) {
    struct findActiveNpcInSlotChain_arg1 iter;
    f32 box[3];
    u16 idx;
    u16 best;
    f32 bestDist;
    u32 obj;

    box[0] = arg0[9] * arg1;
    box[1] = arg0[10] * arg1;
    box[2] = arg0[11] * arg1;
    best = 0xFFFF;
    bestDist = 2.0f;
    idx = findActiveNpcInSlotChain(arg3, &iter);
    // original game bug, kept to match: every candidate writes its hit into the caller's buffer arg4, so a later,
    // farther hit overwrites the nearest one and the caller pairs `best` with another NPC's hit and part
    // (audit P8-D1-2).
    while (idx != 0xFFFF) {
        if (arg2 == 0xFFFF || arg2 != idx) {
            obj = getNpcContextByIndex(idx)->unk0C;
            if (obj != 0 && findSegmentObjectSphereHit((struct D_main_bss_801394E8_type *)obj, (struct Struct3f *)arg0, box, (struct SegmentSphereHit *)arg4)) {
                if (arg4[6] < bestDist) {
                    bestDist = arg4[6];
                    best = idx;
                }
            }
        }
        idx = revalidateNpcSlotIterator(&iter);
    }
    return best;
}

s32 audioCueDispatcherNpcHandler(struct D_80130BB8_type *self, u16 msgId, void *arg2) {
    struct UnkByteDebrisTemplate tmpl;
    struct SprayHitMsg hmsg;
    struct SprayHit hit;
    struct CueTracker *s;

    s = self->unk04;
    switch (msgId) {
    case 1: {
        struct CueSpawnTmpl *t = arg2;
        u16 player = getPlayerField2(0);

        switch (D_main_bss_8013973A) {
        case 1:
            self->unk14 |= 0x200;
            break;
        case 2:
            self->unk14 |= 0x400;
            break;
        }
        D_main_bss_8013973A = (D_main_bss_8013973A + 1) % 3;
        t->type &= 0x1F;
        switch (t->type) {
        case 1:
        case 4:
        case 5:
            s = self->unk04 = rs_malloc(0x120, 0);
            break;
        }
        createMeshInstanceFromSource(D_main_bss_801395E0[t->type], &s->mesh);
        if (t->owner == player) {
            s->mesh.unk04 = &D_main_8009ED3C[2];
        } else {
            s->mesh.unk04 = D_main_8009ED3C;
        }
        s->frame = *t->frame;
        s->frame.r.vel.x = s->frame.r.fwd.x * t->unk10;
        s->frame.r.vel.y = s->frame.r.fwd.y * t->unk10;
        s->frame.r.vel.z = s->frame.r.fwd.z * t->unk10;
        s->scale[0] = t->scale[0];
        s->scale[1] = t->scale[1];
        s->scale[2] = t->scale[2];
        self->unk08 = &s->frame;
        {
            f32 r = sqrtfAsm(s->mesh.object_entry->afloat_list[3]) * s->scale[2];

            s->frame.r.pos.x = t->frame->r.pos.x + s->frame.r.fwd.x * r + s->frame.r.vel.x / 30.0f;
            s->frame.r.pos.y = t->frame->r.pos.y + s->frame.r.fwd.y * r + s->frame.r.vel.y / 30.0f;
            s->frame.r.pos.z = t->frame->r.pos.z + s->frame.r.fwd.z * r + s->frame.r.vel.z / 30.0f;
        }
        s->strength = t->amount;
        s->owner = t->owner;
        s->age = 0.0f;
        s->lifetime = 1.5f;
        if (s->owner == player) {
            s->lifetime = 1.875f;
        }
        s->audio = 0xFF;
        s->kind = t->type;
        switch (s->kind) {
        case 1:
        case 4:
        case 5:
            s->slot = 0xFFFF;
            s->active = 0;
            s->speed = t->unk10;
        case 2:
        case 3:
        case 6:
            popNpcSlotFromTail(D_main_bss_80139568, self);
            break;
        default:
            popNpcSlotFromTail(D_main_bss_80139566, self);
            break;
        }
        if (gCurrentLevel == LEVEL_TALORAAN) {
            t->unk1A = 0;
        }
        if (t->unk1A != 0) {
            if (s->owner != player && vec3Dot(&D_main_8009ED3C[4], s->frame.m[1]) <= -0.17364810f) {
                struct CueTypeQuery q;

                q.unk0 = 0xFFFF;
                q.type = -1;
                slotDispatcherIter(s->owner, 0xB, &q);
                if (q.type == 0xD) {
                    spawnByteAnimDebrisWithParam(s->frame.m[0], 0xB0);
                }
                s->trail = 0xFFFF;
            } else {
                tmpl.unk00 = s->frame.r.pos.x;
                tmpl.unk04 = s->frame.r.pos.y;
                tmpl.unk08 = s->frame.r.pos.z;
                tmpl.unk0C = 1.3f;
                tmpl.unk14 = D_main_bss_80139740;
                tmpl.unk18 = D_main_8009ECF0[s->kind];
                tmpl.unk19 = D_main_8009ECF0[s->kind] + 0x10;
                tmpl.unk1C = 60.0f;
                tmpl.unk10 = 0x100;
                s->trail = spawnNpcOfType(byteAnimatedDebrisNpcHandler, &tmpl, 2, self->unk19 + 10);
            }
        } else {
            s->trail = 0xFFFF;
        }
        break;
    }
    case 2:
        switch (s->kind & 0x1F) {
        case 1:
        case 4:
        case 5:
            if (s->slot != 0xFFFF && findActiveNpcInSlotChain(s->slot, NULL) != 0xFFFF) {
                unregisterAndFreeNpcSlot(s->target, getNpcContextByIndex(s->target));
            }
            break;
        }
        if (s->trail != 0xFFFF) {
            destroyNpcSlotByIndex(s->trail);
        }
        if (s->audio != 0xFF) {
            factor5RemoveListNode(&D_main_bss_80139620[s->audio].node);
            D_main_bss_80139734[D_main_bss_80139730++] = s->audio;
        }
        break;
    case 3: {
        f32 *dt = arg2;
        u8 explode = 0;
        u8 big = 0;
        u16 found;
        u32 phase;
        s32 k;
        f32 step; /* case-level, not per block: a block-local step changes the float registers */
        s16 excl; /* s16 so the -1 reaches the inline unconverted (li -1, andi hoisted to the loop) */

        s->age += *dt;
        if (s->lifetime <= s->age) {
            if (s->kind & 0x40) {
                /* jumps onto the explode = 1 below: reorg turns this into bnezl with the store in the slot */
                goto boom;
            }
            s->kind &= 0x1F;
            if (s->trail != 0xFFFF) {
                destroyNpcSlotByIndex(s->trail);
                s->trail = 0xFFFF;
            }
            s->scale[2] -= 0.2f;
            if (s->strength >= 2) {
                s->strength--;
            }
            if (s->scale[2] <= 0.0f) {
                destroyNpcSlotByIndex(self->unk16);
                return 1;
            }
        }
        phase = D_main_bss_8013889C % 3;
        if (phase == 0 && (self->unk14 & 0x600) == 0) {
            step = *dt * 3.5f;
            excl = s->age < 1.0f ? s->owner : -1;
            found = findNpcInScaledBoxRegionInl(s->frame.m[0], step, excl, D_main_bss_8013957C, (f32 *)&hit);
            if (found != 0xFFFF) {
                if (hit.dist <= 0.34f) {
                } else if (hit.dist <= 0.67f) {
                    self->unk14 |= 0x200;
                    found = 0xFFFF;
                } else {
                    self->unk14 |= 0x400;
                    found = 0xFFFF;
                }
            }
        } else if (phase == 1 && (self->unk14 & 0x600) == 0x200) {
            step = *dt * 3.5f;
            excl = s->age < 1.0f ? s->owner : -1;
            found = findNpcInScaledBoxRegionInl(s->frame.m[0], step, excl, D_main_bss_8013957C, (f32 *)&hit);
            if (found != 0xFFFF) {
                if (hit.dist <= 0.34f) {
                } else if (hit.dist <= 0.67f) {
                    self->unk14 = (self->unk14 & ~0x200) | 0x400;
                    found = 0xFFFF;
                } else {
                    self->unk14 &= ~0x600;
                    found = 0xFFFF;
                }
            }
        } else if (phase == 2 && (self->unk14 & 0x600) == 0x400) {
            step = *dt * 3.5f;
            excl = s->age < 1.0f ? s->owner : -1;
            found = findNpcInScaledBoxRegionInl(s->frame.m[0], step, excl, D_main_bss_8013957C, (f32 *)&hit);
            if (found != 0xFFFF) {
                if (hit.dist <= 0.34f) {
                } else if (hit.dist <= 0.67f) {
                    self->unk14 &= ~0x600;
                    found = 0xFFFF;
                } else {
                    self->unk14 = (self->unk14 | 0x200) & ~0x400;
                    found = 0xFFFF;
                }
            }
        } else {
            found = 0xFFFF; /* set here, not before the chain, so found and phase share a0 */
        }
        if (found != 0xFFFF) {
            if (s->owner == getPlayerField2(0)) {
                missionStats.shots_landed++;
            }
            hmsg.unk0 = self->unk16;
            hmsg.unk2 = s->owner;
            hmsg.unk4 = s->kind & 0x1F;
            hmsg.unk6 = s->strength;
            hmsg.hit = &hit;
            slotDispatcherIter(found, 5, &hmsg);
            if (hmsg.unk0 == 0xFFFF) {
                spawnRandomScaleEffectDefault((s32)&hit);
                goto sound;
            }
        }
        if (!(s->kind & 0x80)) {
            if (wrapAngleToCyclicRange(s->frame.r.pos.x, s->frame.r.pos.z, D_main_bss_80138058, 0) <=
                s->frame.r.pos.y) {
            boom:
                explode = 1;
            } else {
                explode = 0;
            }
        }
        if (explode) {
            f32 v[3];

            v[0] = s->frame.r.pos.x - s->frame.r.vel.x * *dt;
            v[1] = s->frame.r.pos.y - s->frame.r.vel.y * *dt;
            v[2] = s->frame.r.pos.z - s->frame.r.vel.z * *dt;
            big = triggerObjectDestructionEffects(v, s->frame.m[1], s->owner, 0);
        sound:
            v[0] = 0.0f;
            v[1] = 0.0f;
            v[2] = 0.0f;
            if (big == 0) {
                play3DSoundEvent(NULL, (void *)s->frame.m[0], (void *)v, 24.0f, 0.5f, 0, 0xC, 0x78, 0x1E);
            } else {
                play3DSoundEvent(NULL, (void *)s->frame.m[0], (void *)v, 18.0f, 0.5f, 0, 0x74, 0x78, 0x1E);
            }
            destroyNpcSlotByIndex(self->unk16);
            return 1;
        }
        k = s->kind & 0x1F;
        if (k == 4 || k == 5 || k == 1) {
            checkTrackedNpcProximityForCue(s, *dt);
        }
        s->frame.r.pos.x += s->frame.r.vel.x * *dt;
        s->frame.r.pos.y += s->frame.r.vel.y * *dt;
        s->frame.r.pos.z += s->frame.r.vel.z * *dt;
        if (s->trail != 0xFFFF) {
            tmpl.unk00 = s->frame.r.pos.x;
            tmpl.unk04 = s->frame.r.pos.y;
            tmpl.unk08 = s->frame.r.pos.z;
            tmpl.unk0C = 1.3f;
            tmpl.unk10 = 1;
            slotDispatcherIter(s->trail, 0x1000, &tmpl);
        }
        {
            f32 d;
            f32 d2;

            /* one difference temporary reused for all three axes (register choice) */
            d = s->frame.r.pos.x - D_main_bss_80139B58[0];
            d2 = d * d;
            d = s->frame.r.pos.y - D_main_bss_80139B58[1];
            d2 += d * d;
            d = s->frame.r.pos.z - D_main_bss_80139B58[2];
            d2 += d * d;

            if (s->audio != 0xFF) {
                if (d2 > 2.25f) {
                    factor5RemoveListNode(&D_main_bss_80139620[s->audio].node);
                    D_main_bss_80139734[D_main_bss_80139730++] = s->audio;
                    s->audio = 0xFF;
                } else {
                    updateActive3DAudioSource((void *)&D_main_bss_80139620[s->audio], (void *)s->frame.m[0],
                                              (void *)s->frame.m[3], 0x50);
                    return 1;
                }
            } else if (D_main_bss_80139730 != 0 && d2 < 2.25f) {
                s->audio = D_main_bss_80139734[--D_main_bss_80139730];
                play3DSoundEventVariant((void *)&D_main_bss_80139620[s->audio], (void *)s->frame.m[0],
                                        (void *)s->frame.m[3], 1.5f, 0.5f, 0xF, 0x29, 0xA, 0x50, 0x14);
                return 1;
            }
        }
        break;
    }
    case 4:
        mat34CrossRowsAndCopyPosPtr(s->mesh.meshdef0[0].mtx, s->frame.m, s->scale);
        addNpcToVisibilityBucket(((struct CueDrawMsg *)arg2)->ctx, &s->mesh, s->frame.m[0], 1.0f);
        return 1;
    case 10: {
        struct CueSetMsg *msg = arg2;

        switch (msg->id) {
        case 1: {
            f32 val = s->strength * msg->value;
            if (val > 65535.0f) {
                val = 65535.0f;
            }
            s->strength = val;
            break;
        }
        case 2:
            if (msg->value != 0.0f) {
                s->lifetime = msg->value / vec3Length(s->frame.m[3]);
            }
            if (msg->flag != 0) {
                s->kind |= 0x80;
                if (msg->flag == 1) {
                    s->kind |= 0x40;
                }
            }
            return 1;
        case 0: {
            s32 kk = s->kind & 0x1F;

            if (kk == 4 || kk == 5 || kk == 1) {
                s->active = 0;
                if (msg->target != 0xFFFF && msg->angle != 0.0f) {
                    if (s->slot == 0xFFFF) {
                        s->slot = allocateNpcSlot(self);
                    }
                    if (s->slot != 0xFFFF) {
                        s->target = popNpcSlotFromTail(s->slot, getNpcContextByIndex(msg->target));
                        if (s->target != 0xFFFF) {
                            s->active = 1;
                            s->unk100 = s->frame.r.fwd;
                            s->unk110 = cosf(msg->angle * 0.017453292f);
                            s->turnRate = msg->turnRate;
                        }
                    }
                }
            }
            return 1;
        }
        default:
            return 1;
        }
        break;
    }
    case 11:
        if ((s->kind & 0x1F) == 0xC) {
            ((struct CueTypeQuery *)arg2)->type = 0x1001;
        } else {
            ((struct CueTypeQuery *)arg2)->type = 0x1000;
        }
        break;
    }
    return 1;
}

struct EffectSource {
    u8 pad00[0x90];
    f32 pos[3];
    u8 pad9C[0xD0 - 0x9C];
    f32 radius;
    u8 padD4[2];
    u16 strength;
};

struct NpcEffectMsg {
    u16 unk0;
    u16 unk2;
    u16 unk4;
    u16 unk6;
    s32 unk8;
};


void collectNearbyNpcsForEffect(struct EffectSource *arg0, u16 arg1) {
    struct findActiveNpcInSlotChain_arg1 iter;
    struct NpcEffectMsg msg;
    f32 d[3];
    u16 idx;
    u32 obj;
    f32 distSq;
    f32 r;

    msg.unk0 = 0xFFFF;
    msg.unk2 = 0xFFFF;
    msg.unk4 = 9;
    msg.unk8 = 0;
    idx = findActiveNpcInSlotChain(D_main_bss_8013957C, &iter);
    while (idx != 0xFFFF) {
        if (idx != arg1) {
            obj = getNpcContextByIndex(idx)->unk0C;
            if (obj != 0) {
                transformMeshPartIntoWorld((struct D_main_bss_801394E8_type *)obj, d);
                d[0] -= arg0->pos[0];
                d[1] -= arg0->pos[1];
                d[2] -= arg0->pos[2];
                r = arg0->radius;
                distSq = d[0] * d[0] + d[1] * d[1] + d[2] * d[2];
                if (distSq <= r * r) {
                    msg.unk6 = arg0->strength * sqrtfAsm((r - sqrtfAsm(distSq)) / r);
                    slotDispatcherIter(idx, 5, (void *)&msg);
                }
            }
        }
        idx = revalidateNpcSlotIterator(&iter);
    }
}

struct SprayLink {
    struct SprayLink *next;
    struct SprayLink *prev;
};

struct SpraySeg {
    struct SprayLink link; /* 0x00 */
    s16 off[3];            /* 0x08 */
    u8 pad0E[2];
    u16 unk10;             /* 0x10 */
    u16 unk12;             /* 0x12 */
    u8 pad14[0xC];
    f32 unk20;             /* 0x20 */
    f32 unk24;             /* 0x24 */
    u16 unk28;             /* 0x28 */
    u16 unk2A;             /* 0x2A */
    u8 r, g, b, a;         /* 0x2C */
}; // size 0x30

struct SprayState {
    struct SpraySeg seg0;    /* 0x00 */
    struct SpraySeg tail[2]; /* 0x30 */
    struct Vec3s pos;        /* 0x90 */
    struct Vec3s trail[2];   /* 0x9C */
    struct Vec3s vel;        /* 0xB4 */
    f32 unkC0[3];            /* 0xC0 */
    f32 unkCC;               /* 0xCC */
    f32 radius;              /* 0xD0 */
    u16 owner;               /* 0xD4 */
    u16 strength;            /* 0xD6 */
    u8 kind;                 /* 0xD8 */
    u8 done;                 /* 0xD9 */
}; // size 0xDC

struct SpraySrc {
    struct Vec3s pos;
    u8 pad0C[0x24 - 0x0C];
    struct Vec3s vel;
};

struct SprayInitMsg {
    f32 size;                /* 0x00 */
    u8 pad04[8];
    struct SpraySrc *src;    /* 0x0C */
    u8 pad10[7];
    u8 kind;                 /* 0x17 */
    u16 owner;               /* 0x18 */
    u8 pad1A[2];
    u16 strength;            /* 0x1C */
};

struct SprayListOwner {
    u8 pad00[0x20];
    struct SprayLink *head;
};

struct SprayDrawMsg {
    void *unk00;
    u8 pad04[0x14];
    f32 cam[3];                  /* 0x18 */
    u8 pad24[0x48 - 0x24];
    struct SprayListOwner *list; /* 0x48 */
};

struct SprayParamMsg {
    s16 id;
    u16 unk02;
    u8 pad04[0x14];
    f32 value; /* 0x18 */
};

struct SprayProbe {
    struct Vec3s pos;
    s32 unk0C;
    s32 unk10;
    f32 unk14;
    s32 unk18;
    s32 unk1C;
    s32 unk20;
    struct Vec3s dir;
};

extern u8 D_main_bss_80130B39;

/*
 * Case 1 reads D_main_bss_80139738 and D_main_bss_80139568 through a one-member struct cast. The target orders
 * these loads as if they could alias the stores to the new state block (gcc's MEM_IN_STRUCT rule): they are
 * aggregate members in the original. D_main_bss_80139568 is element [4] of the NPC slot pool D_main_bss_80139560
 * (`D_main_bss_80139560[4]` gives the same code, only the relocation name differs); D_main_bss_80139738 sits in
 * this file's cue state block at 0x80139730..0x80139743.
 */
s32 sprayEffectEmitterNpcHandler(struct D_80130BB8_type *self, u16 msgId, void *arg2) {
    struct SprayHit hit;
    f32 v[3];
    struct SprayProbe probe;
    struct SprayState *s;
    s16 excl;
    u16 found;
    s32 i;

    s = (struct SprayState *)self->unk04;
    switch (msgId) {
    case 1: {
        struct SprayInitMsg *msg = arg2;

        s = self->unk04 = rs_malloc(0xDC, 0);
        s->seg0.unk10 = 0x300;
        s->seg0.r = 0xFF;
        s->seg0.g = 0xFF;
        s->seg0.b = 0xFF;
        s->seg0.a = 0xFF;
        s->seg0.off[0] = s->seg0.off[1] = s->seg0.off[2] = 0;
        s->seg0.unk28 = s->seg0.unk2A = 0;
        s->seg0.unk12 = ((struct { u16 v; } *)&D_main_bss_80139738)->v;
        s->seg0.unk20 = s->seg0.unk24 = msg->size;
        s->vel = msg->src->vel;
        s->unkC0[0] = msg->size;
        s->pos.x = msg->src->pos.x + s->vel.x / 30.0f;
        s->pos.y = msg->src->pos.y + s->vel.y / 30.0f;
        s->pos.z = msg->src->pos.z + s->vel.z / 30.0f;
        s->tail[0] = s->seg0;
        s->tail[1] = s->seg0;
        s->trail[0] = s->pos;
        s->trail[1] = s->pos;
        s->tail[0].unk20 = s->seg0.unk20 * 1.1f;
        s->tail[0].unk24 = s->seg0.unk24 * 1.1f;
        s->tail[0].a = 0xC0;
        s->unkC0[1] = s->unkC0[0];
        s->tail[1].unk20 = s->seg0.unk20 * 1.2f;
        s->tail[1].unk24 = s->seg0.unk24 * 1.2f;
        s->tail[1].a = 0x60;
        s->unkC0[2] = s->unkC0[0];
        s->strength = msg->strength;
        s->owner = msg->owner;
        s->unkCC = 0.0f;
        s->kind = msg->kind;
        s->radius = 2.5f;
        s->done = 0;
        popNpcSlotFromTail(((struct { u16 v; } *)&D_main_bss_80139568)->v, self);
        return 1;
    }
    case 2:
        if (s->done) {
            rs_memset(v, 0, 0xC);
            spawnScaledOrientedEffectTriple((f32 *)&s->pos, 1.0f);
            if (s->kind == 8) {
                play3DSoundEvent(0, (struct Unk3DVecCopy *)&s->pos, (struct Unk3DVecCopy *)v, 24.0f, 0.4f, 0, 0x21, 0x78, 0x50);
            } else {
                play3DSoundEvent(0, (struct Unk3DVecCopy *)&s->pos, (struct Unk3DVecCopy *)v, 24.0f, 0.4f, 0, 0x6E, 0x78, 0x50);
            }
            return 1;
        }
        break;
    case 3: {
        f32 dt = *(f32 *)arg2;

        s->pos.x += s->vel.x * dt;
        s->pos.y += s->vel.y * dt;
        s->pos.z += s->vel.z * dt;
        v[0] = s->trail[0].x - s->pos.x;
        v[1] = s->trail[0].y - s->pos.y;
        v[2] = s->trail[0].z - s->pos.z;
        s->trail[0].x = s->pos.x + v[0] * 0.1f;
        s->trail[0].y = s->pos.y + v[1] * 0.1f;
        s->trail[0].z = s->pos.z + v[2] * 0.1f;
        v[0] = s->trail[1].x - s->trail[0].x;
        v[1] = s->trail[1].y - s->trail[0].y;
        v[2] = s->trail[1].z - s->trail[0].z;
        s->trail[1].x = s->trail[0].x + v[0] * 0.1f;
        s->trail[1].y = s->trail[0].y + v[1] * 0.1f;
        s->trail[1].z = s->trail[0].z + v[2] * 0.1f;
        s->vel.y += dt * 12.0f;
        probe.pos = s->pos;
        probe.dir = s->vel;
        probe.unk18 = 0;
        probe.unk1C = 0;
        probe.unk20 = 0;
        probe.unk0C = 0;
        probe.unk10 = 0;
        probe.unk14 = 1.0f;
        excl = -1;
        if (s->unkCC < 1.0f) {
            excl = s->owner;
        }
        found = findNpcInScaledBoxRegionInl((f32 *)&probe, *(f32 *)arg2, excl, D_main_bss_8013957C, (f32 *)&hit);
        if (found != 0xFFFF) {
            struct SprayHitMsg hmsg;

            if (D_main_bss_80130B39 == 0 && s->owner == getPlayerField2(0)) {
                missionStats.shots_landed++;
            }
            hmsg.unk0 = self->unk16;
            hmsg.unk2 = s->owner;
            hmsg.unk4 = s->kind;
            hmsg.unk6 = s->strength;
            hmsg.hit = &hit;
            slotDispatcherIter(found, 5, &hmsg);
            s->done = 1;
        } else {
            f32 h = wrapAngleToCyclicRange(s->pos.x, s->pos.z, D_main_bss_80138058, 0);

            if (!(h <= s->pos.y)) {
                break;
            }
            s->pos.y = h;
            if (isTerrainCellBlockedAtWorldXz(s->pos.x, s->pos.z, D_main_bss_80138058) == 1) {
                spawnWaterSprayDebrisAndBurst((f32 *)&s->pos, 0.6f, 1.2f, 1.0f, 2.0f, 0.5f);
            }
        }
        if (s->radius > 0.0f) {
            collectNearbyNpcsForEffect((struct EffectSource *)s, found);
        }
        s->done = 1;
        destroyNpcSlotByIndex(self->unk16);
        return 1;
    }
    case 4: {
        struct SprayDrawMsg *msg = arg2;

        if (transformVec3ToNpcLocalWithScale(msg->unk00, 0, &s->pos, 0.5f, NULL)) {
            s->seg0.off[0] = (s->pos.x - msg->cam[0]) * 256.0f;
            s->seg0.off[1] = (s->pos.y - msg->cam[1]) * 256.0f;
            s->seg0.off[2] = (s->pos.z - msg->cam[2]) * 256.0f;
            {
                struct SprayLink *head = msg->list->head;
                s->seg0.link.next = head;
                if (head != NULL) {
                    head->prev = &s->seg0.link;
                }
                s->seg0.link.prev = NULL;
                msg->list->head = &s->seg0.link;
            }
            for (i = 0; i < 2; i++) {
                s->tail[i].off[0] = (s->trail[i].x - msg->cam[0]) * 256.0f;
                s->tail[i].off[1] = (s->trail[i].y - msg->cam[1]) * 256.0f;
                s->tail[i].off[2] = (s->trail[i].z - msg->cam[2]) * 256.0f;
                {
                    struct SprayLink *head = msg->list->head;
                    s->tail[i].link.next = head;
                    if (head != NULL) {
                        head->prev = (struct SprayLink *)&s->tail[i];
                    }
                    s->tail[i].link.prev = NULL;
                    msg->list->head = (struct SprayLink *)&s->tail[i];
                }
            }
        }
        return 1;
    }
    case 10: {
        struct SprayParamMsg *msg = arg2;

        switch (msg->id) {
        case 1: {
            f32 val = s->strength * msg->value;
            if (val > 65535.0f) {
                val = 65535.0f;
            }
            s->strength = val;
            break;
        }
        case 6:
            s->radius = msg->value;
            break;
        default:
            return 1;
        }
        break;
    }
    case 11:
        ((struct SprayParamMsg *)arg2)->unk02 = 0x1005;
        break;
    }
    return 1;
}

extern u8 D_main_bss_80130B39;
extern s32 D_main_bss_80137CE4;
extern void *D_main_bss_8013961C;
s32 guidedEffectNpcHandler(struct D_80130BB8_type *, u16, void *);
s32 sprayEffectEmitterNpcHandler(struct D_80130BB8_type *, u16, void *);
s32 audioCueDispatcherNpcHandler(struct D_80130BB8_type *, u16, void *);

#define CUE_TBL(n) (((u16 *)D_main_bss_8013961C)[D_main_bss_80137CE4 + (n)])

s32 dispatchCueByCategory(s32 arg0, u16 arg1, f32 *arg2, f32 *arg3, s32 arg4, f32 arg5, f32 arg6) {
    struct CueSpawnTmpl tmpl;
    npc_update handler;
    u16 ret;
    u8 cat;

    if (D_main_bss_80130B39 == 0 && arg1 == getPlayerField2(0)) {
        missionStats.shots_fired++;
    }
    tmpl.unk10 = arg5;
    tmpl.frame = (union CueFrame *)arg2;
    tmpl.type = arg0;
    tmpl.owner = arg1;
    tmpl.unk1A = arg4;
    /* The `if (D_main_bss_80130B39 == 0) func_mission_overlay_800EFD6C(0xFA)` in cases 9, 6, 11 and 2-5 is
       repeated in the source: the target has four separate calls, each falling into its own case's setup. */
    switch (arg0) {
    case 9:
        if (D_main_bss_80130B39 == 0) {
            func_mission_overlay_800EFD6C(0xFA);
        }
    case 8:
        tmpl.amount = CUE_TBL(8);
        tmpl.scale[0] = tmpl.scale[1] = tmpl.scale[2] = 0.1f;
        break;
    case 6:
        if (D_main_bss_80130B39 == 0) {
            func_mission_overlay_800EFD6C(0xFA);
        }
        tmpl.scale[0] = arg3[0] * 0.25f;
        tmpl.scale[1] = arg3[1] * 0.25f;
        tmpl.scale[2] = arg3[2] * 0.25f;
        tmpl.amount = CUE_TBL(4);
        break;
    case 11:
        if (D_main_bss_80130B39 == 0) {
            func_mission_overlay_800EFD6C(0xFA);
        }
    case 10:
        tmpl.amount = CUE_TBL(0xC);
        tmpl.scale[0] = tmpl.scale[1] = tmpl.scale[2] = 0.25f;
        break;
    case 14:
        tmpl.amount = CUE_TBL(0xC);
        tmpl.scale[0] = arg3[0] * 0.25f;
        tmpl.scale[1] = arg3[1] * 0.25f;
        tmpl.scale[2] = arg3[2] * 0.25f;
        break;
    case 13:
        tmpl.amount = CUE_TBL(0x14);
        tmpl.scale[0] = tmpl.scale[1] = tmpl.scale[2] = 0.25f;
        break;
    case 12:
        tmpl.amount = CUE_TBL(0x10);
        goto common;
    case 2:
    case 3:
    case 4:
    case 5:
        if (D_main_bss_80130B39 == 0) {
            func_mission_overlay_800EFD6C(0xFA);
        }
    default:
        if (arg1 == getPlayerField2(0)) {
            tmpl.amount = CUE_TBL(0x1C);
        } else {
            tmpl.amount = CUE_TBL(0);
        }
    common:
        if (arg3 != NULL) {
            tmpl.scale[0] = arg3[0] * 0.25f;
            tmpl.scale[1] = arg3[1] * 0.25f;
            tmpl.scale[2] = arg3[2] * 0.25f;
        } else {
            tmpl.scale[0] = tmpl.scale[1] = tmpl.scale[2] = 0.25f;
        }
        break;
    }
    tmpl.amount = tmpl.amount * arg6;
    switch (arg0) {
    case 11:
        ret = spawnNpcOfType(guidedEffectNpcHandler, &tmpl, 2, 0xC);
        break;
    case 10:
    case 13:
    case 14:
        ret = spawnNpcOfType(guidedEffectNpcHandler, &tmpl, 2, 0x23);
        break;
    case 9:
        ret = spawnNpcOfType(sprayEffectEmitterNpcHandler, &tmpl, 4, 0xC);
        break;
    case 8:
        ret = spawnNpcOfType(sprayEffectEmitterNpcHandler, &tmpl, 4, 0x23);
        break;
    case 12:
        ret = spawnNpcOfType(audioCueDispatcherNpcHandler, &tmpl, 2, 0x23);
        break;
    case 4:
    case 5:
        ret = spawnNpcOfType(audioCueDispatcherNpcHandler, &tmpl, 4, 0xC);
        break;
    case 1:
        ret = spawnNpcOfType(audioCueDispatcherNpcHandler, &tmpl, 4, 0x23);
        break;
    default:
        cat = 0xC;
        handler = audioCueDispatcherNpcHandler;
        if (arg0 == 0) {
            cat = 0x23;
        }
        ret = spawnNpcOfType(handler, &tmpl, 2, cat);
        break;
    }
    return ret;
}

INCLUDE_RODATA("asm/nonmatchings/main/npc_cues_emitters", D_main_8003B168);

extern char D_main_8003B168[];
extern s32 D_main_bss_80139740;
extern void *D_main_bss_8013961C;
extern s32 D_main_bss_80137CFC;
extern OSId D_main_bss_80138920;
extern u8 D_main_bss_80139734[4];
extern u8 D_main_bss_80139730;
extern u8 D_main_bss_8013973A;
extern f32 D_main_bss_8013973C;
void *rs_malloc(u32, u16);
s32 findAssetAcrossSegments(OSId, void *, s32, char *, u16);
s32 teardownAssetDma(OSId, void *);
u8 setupAssetDma(OSId, void *, void *, u32, u32, void *);
void initWeaponSlotIndexTable(void);
void *load_asset(char *);

void loadWeaponsHobObjects(void) {
    s32 i;
    s32 asset;
    u8 *p;

    load_hmt_and_hob("weapons", NULL, 0, 0);
    for (i = 0; i < 15; i++) {
        if (D_main_8009ED00[i] != NULL) {
            D_main_bss_801395E0[i] = getHobObjectByName((u8 *)D_main_8009ED00[i]);
            D_main_bss_801395E0[i]->meshdef0->inner.meshdef1_pointer->unk0C |= 0x10000;
        } else {
            D_main_bss_801395E0[i] = NULL;
        }
    }
    D_main_bss_80139738 = loadAndRelocateAsset(D_main_8003B168, NULL, 0);
    loadExplosionTextures();
    D_main_bss_80139740 = (s32)rs_malloc(0x400, 0);
    asset = findAssetAcrossSegments(D_main_bss_80138920, NULL, D_main_bss_80137CFC, "lights_PAL", 1);
    setupAssetDma(D_main_bss_80138920, NULL, (void *)asset, 0, 0x400, (void *)D_main_bss_80139740);
    teardownAssetDma(D_main_bss_80138920, (void *)asset);
    i = 3;
    p = &D_main_bss_80139734[i];
    do {
        *p-- = i--;
    } while (i >= 0);
    i = 4;
    D_main_bss_80139730 = i;
    initWeaponSlotIndexTable();
    D_main_bss_8013961C = load_asset("weapon_info");
    D_main_bss_8013973A = 0;
    D_main_bss_8013973C = 0.5f;
}

u16 findNpcInScaledBoxRegion(f32 *arg0, f32 arg1, u16 arg2, u16 arg3, f32 *arg4) {
    struct findActiveNpcInSlotChain_arg1 iter;
    f32 box[3];
    u16 idx;
    u16 best;
    f32 bestDist;
    u32 obj;

    box[0] = arg0[9] * arg1;
    box[1] = arg0[10] * arg1;
    box[2] = arg0[11] * arg1;
    best = 0xFFFF;
    bestDist = 2.0f;
    idx = findActiveNpcInSlotChain(arg3, &iter);
    // original game bug, kept to match: every candidate writes its hit into the caller's buffer arg4, so a later,
    // farther hit overwrites the nearest one and the caller pairs `best` with another NPC's hit and part
    // (audit P8-D1-2).
    while (idx != 0xFFFF) {
        if (arg2 == 0xFFFF || arg2 != idx) {
            obj = getNpcContextByIndex(idx)->unk0C;
            if (obj != 0 && findSegmentObjectSphereHit((struct D_main_bss_801394E8_type *)obj, (struct Struct3f *)arg0, box, (struct SegmentSphereHit *)arg4)) {
                if (arg4[6] < bestDist) {
                    bestDist = arg4[6];
                    best = idx;
                }
            }
        }
        idx = revalidateNpcSlotIterator(&iter);
    }
    return best;
}

u16 findNpcInScaledBoxRegionExcludingPair(f32 *arg0, u16 arg1, f32 arg2, s32 arg3, u16 arg4, void *arg5) {
    u16 excl = arg3; /* callers pass the excluded index as an int */
    struct findActiveNpcInSlotChain_arg1 iter;
    f32 box[3];
    u16 idx;
    u32 obj;

    box[0] = arg0[9] * arg2;
    box[1] = arg0[10] * arg2;
    box[2] = arg0[11] * arg2;
    idx = findActiveNpcInSlotChain(arg4, &iter);
    while (idx != 0xFFFF) {
        if (idx != arg1 && (excl == 0xFFFF || excl != idx)) {
            obj = getNpcContextByIndex(idx)->unk0C;
            if (obj != 0 && findSegmentObjectSphereHit((struct D_main_bss_801394E8_type *)obj, (struct Struct3f *)arg0, box, arg5)) {
                return idx;
            }
        }
        idx = revalidateNpcSlotIterator(&iter);
    }
    return 0xFFFF;
}

extern s32 D_main_bss_80139740;
extern void *D_main_bss_8013961C;
void rs_free(void *);

void freeEffectAssetBuffers(void) {
    rs_free(D_main_bss_8013961C);
    rs_free((void *)D_main_bss_80139740);
}

void spawnByteAnimDebrisDefault(f32 *arg0) {
    struct UnkByteDebrisTemplate tmpl;

    tmpl.unk00 = arg0[0];
    tmpl.unk04 = arg0[1] - 1.0f;
    tmpl.unk08 = arg0[2];
    tmpl.unk14 = D_main_bss_80139740;
    tmpl.unk19 = 0x10;
    tmpl.unk0C = 6.0f;
    tmpl.unk18 = 0;
    tmpl.unk10 = 0x300;
    tmpl.unk1C = 20.0f;
    spawnNpcOfType(byteAnimatedDebrisNpcHandler, &tmpl, 2, 15);
}

void spawnByteAnimDebrisWithParam(f32 *arg0, u8 arg1) {
    struct UnkByteDebrisTemplate tmpl;

    tmpl.unk00 = arg0[0];
    tmpl.unk04 = arg0[1] - 1.0f;
    tmpl.unk08 = arg0[2];
    tmpl.unk18 = arg1;
    tmpl.unk14 = D_main_bss_80139740;
    tmpl.unk19 = arg1 + 0x10;
    tmpl.unk0C = 6.0f;
    tmpl.unk10 = 0x300;
    tmpl.unk1C = 20.0f;
    spawnNpcOfType(byteAnimatedDebrisNpcHandler, &tmpl, 2, 15);
}

void loadTieBomberSprite(void) {
    D_main_bss_80139738 = loadAndRelocateAsset(D_main_8003B168, NULL, 0U);
}

struct RayCaster {
    u8 pad00[4];
    f32 pos[3];
    f32 dir[3];
    u8 pad1C[0xB6 - 0x1C];
    u16 selfIdx;
};

extern f32 D_main_bss_801395A0[3];
extern f32 D_main_bss_801395B0[6];

s32 findNpcAlongDirectionRay(struct RayCaster *arg0, s32 arg1, f32 *arg2, u16 arg3) {
    struct findActiveNpcInSlotChain_arg1 iter;
    u16 idx;
    u32 obj;

    D_main_bss_801395A0[0] = arg0->dir[0] * 0.5f;
    D_main_bss_801395A0[1] = arg0->dir[1] * 0.5f;
    D_main_bss_801395A0[2] = arg0->dir[2] * 0.5f;
    if (D_main_bss_801395A0[0] == 0.0f && D_main_bss_801395A0[1] == 0.0f && D_main_bss_801395A0[2] == 0.0f) {
        return 0;
    }
    idx = findActiveNpcInSlotChain(arg3, &iter);
    while (idx != 0xFFFF) {
        if (arg0->selfIdx != idx) {
            obj = getNpcContextByIndex(idx)->unk0C;
            if (obj != 0 && findSegmentObjectSphereHit((struct D_main_bss_801394E8_type *)obj, (struct Struct3f *)arg0->pos, D_main_bss_801395A0, (struct SegmentSphereHit *)D_main_bss_801395B0)) {
                arg2[0] = D_main_bss_801395B0[3];
                arg2[1] = D_main_bss_801395B0[4];
                arg2[2] = D_main_bss_801395B0[5];
                return 1;
            }
        }
        idx = revalidateNpcSlotIterator(&iter);
    }
    return 0;
}

INCLUDE_ASM("asm/nonmatchings/main/npc_cues_emitters", fake_func_8005EE64);
