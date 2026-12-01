#include "common.h"
#include "main/98960.h"
#include "common_types.h"

#include "PR/gu.h"

#include "main/02420.h"
#include "main/04030.h"
#include "main/192E0.h"
#include "main/1D000.h"
#include "main/3F160.h"
#include "main/56F50.h"
// Defined in main/56F50.c returning u8, but the original callers use the whole return register (they saw an
// int-returning declaration), so callers declare it here and main/56F50.h does not.
s32 checkAndReturnByteFlagAsU8(void *, s32, void *, f32);
#include "main/5A750.h"
#include "main/64EA0.h"
#include "main/bss_80139020.h"
#include "main/61290.h"
#include "main/47220.h"
#include "level_objectives.h"
#include "npc_common.h"

static inline f32 sqrtfAsm(f32 x) { f32 r; __asm__ volatile("sqrt.s %0,%1" : "=f"(r) : "f"(x)); return r; }

void allocateNpcMeshVertexBuffer(u8 *arg0, u8 *arg1)
{
  u8 *mesh;
  u8 *list;
  u8 *e;
  void **out;
  u32 vi;
  s32 j;
  u16 *ids;
  s32 k;
  u8 *p;
  mesh = *((u8 **) ((*((u8 **) (arg1 + 0x1C))) + 8));
  *((u8 **) (arg0 + 4)) = mesh;
  list = *((u8 **) ((*((u8 **) ((*((u8 **) (arg1 + 0x1C))) + 8))) + 0x20));
  out = rs_malloc(((*((s32 *) (mesh + 0x14))) + ((*((s32 *) (list + 0xC))) * 4)) * 4, 0);
  *((void ***) arg0) = out;
  vi = 0;
  if ((*((s32 *) (mesh + 0x14))) != 0)
  {
    do
    {
      k = *((s32 *) (list + 0xC));
      e = *((u8 **) (list + 8));
      if (k > 0)
      {
        do
        {
          if (((*((u32 *) e)) & 0x18) == 0x18)
          {
            j = 0;
            ids = (u16 *) (e + (((*((u32 *) (e + 4))) & 0xFC0000) >> 16));
            do
            {
              if ((*ids) == vi)
              {
                *out = (e + (((*((u32 *) (e + 4))) & 0x3F000) >> 10)) + (j * 4);
                out++;
              }
              j++;
              ids++;
            }
            while (j < 4);
          }
          k--;
          e += ((*((u32 *) (e + 4))) & 0x3F000000) >> 22;
        }
        while (k > 0);
      }
      *out = 0;
      out++;
      vi++;
    }
    while (vi < (*((u32 *) (mesh + 0x14))));
  }
  k = 3;
  p = arg0 + 0xB4;
  do
  {
    *((u16 *) (p + 0x28)) = 0;
    k--;
    p -= 0x3C;
  }
  while (k >= 0);
  *((u32 *) (mesh + 0xC)) |= 0x09010008;
}

INCLUDE_ASM("asm/nonmatchings/main/7B470", transformMeshVerticesForNpc);

#if 0
// NON_MATCHING: score 77 - 65536 now stays in the loop (divisor through a local) and the clamps reuse r/g/b like the target; left: the target copies arg0 to t5 (arg0 has no a0 preference there), so a0/a1/a3/t1 differ, plus the clamp branch layout and a b/a register swap. Tried: typed parameter instead of the void * copy.
struct NpcMeshLight {
    u8 c[4];
    f32 d[4];
    f32 thresh;
    s16 v[3];
    u16 pad;
    u16 flags;
    u8 pad2[0x1A];
};

struct NpcMeshDef {
    u8 pad0[0xC];
    u32 flags;
    u8 pad1[4];
    s32 vertexCount;
    u8 pad2[0xC];
    s16 *verts;
};

struct NpcMeshState {
    u32 **out;
    struct NpcMeshDef *mesh;
    struct NpcMeshLight light[4];
};

void transformMeshVerticesForNpc(void *state) {
    struct NpcMeshState *arg0 = state;
    u32 **out;
    s16 *vert;
    s32 n;
    s32 i;
    f32 r, g, b, a;
    f32 t, len, k;
    f32 cr;
    s32 d;
    s16 vy;
    s16 ly;
    u32 *p;
    u32 col;
    struct NpcMeshLight *l;
    struct NpcMeshLight *cp;

    out = arg0->out;
    n = arg0->mesh->vertexCount;
    vert = arg0->mesh->verts;
    if (n > 0) {
        do {
            a = 0.0f;
            b = 0.0f;
            g = 0.0f;
            r = 0.0f;
            l = arg0->light;
            cp = arg0->light;
            for (i = 0; i < 4; l++, i++, cp++) {
                if (l->flags != 0) {
                    if (l->flags & 2) {
                        len = sqrtfAsm(vert[0] * vert[0] + vert[2] * vert[2]);
                        t = len;
                        if (len > 0.0f) {
                            t = (f32)(l->v[0] * vert[0] + l->v[2] * vert[2]) * 256.0f / len;
                        }
                    } else if (l->flags & 4) {
                        vy = vert[1];
                        ly = l->v[1];
                        d = ly - vy;
                        if (vy >= ly) {
                            d = vy - ly;
                        }
                        t = (256.0f - (f32)d) * 256.0f;
                    } else {
                        t = (f32)(l->v[0] * vert[0] + l->v[1] * vert[1] + l->v[2] * vert[2]);
                    }
                    k = l->thresh;
                    t = t - k;
                    if (!(t <= 0.0f)) {
                        f32 div = 65536.0f;
                        div -= k;
                        t = t / div;
                        r += (f32)cp->c[0] + l->d[0] * t;
                        g += (f32)l->c[1] + l->d[1] * t;
                        b += (f32)l->c[2] + l->d[2] * t;
                        a += (f32)l->c[3] + l->d[3] * t;
                    }
                }
            }
            if (r < 0.0f) { cr = 0.0f; } else { cr = r; if (cr > 255.0f) { cr = 255.0f; } }
            r = cr;
            if (g < 0.0f) { cr = 0.0f; } else { cr = g; if (cr > 255.0f) { cr = 255.0f; } }
            g = cr;
            if (b < 0.0f) { cr = 0.0f; } else { cr = b; if (cr > 255.0f) { cr = 255.0f; } }
            b = cr;
            if (a < 0.0f) { cr = 0.0f; } else { cr = a; if (cr > 255.0f) { cr = 255.0f; } }
            col = ((s32)r << 24) | ((s32)g << 16) | ((s32)b << 8) | (s32)cr;
            if (*out != NULL) {
                p = *out;
                do {
                    out++;
                    *p = col;
                    p = *out;
                } while (p != NULL);
            }
            n--;
            vert += 4;
            out++;
        } while (n > 0);
    }
    arg0->mesh->flags |= 0x20;
    arg0->mesh->flags &= ~0x180;
}
#endif

#define F32(p, o) (*(f32 *)((p) + (o)))
#define S16(p, o) (*(s16 *)((p) + (o)))

void npcDeformingMeshUpdate(u8 *arg0, f32 dt) {
    Mat4x3 m;
    f32 v[3];
    f32 o[3];
    f32 len;
    f32 zero = 0.0f;
    u8 *p;
    u8 *base;
    s32 i;

    base = arg0 + 0x28;
    for (i = 0; i < 4; i++) {
        p = base + i * 0x3C;
        if (*(u16 *)p != 0) {
            F32(p, 0x10) += F32(p, 0x14) * dt;
            if (F32(p, 0x10) < 1.0f) {
                buildRotationMatrixSlot0(m, F32(p, 4) * dt);
                if (F32(p, 8) != zero) {
                    composeRotationMatrixSlot1(m, F32(p, 8) * dt);
                }
                if (F32(p, 0xC) != zero) {
                    composeRotationMatrixSlot2(m, F32(p, 0xC) * dt);
                }
                v[0] = S16(p, -8);
                v[1] = S16(p, -6);
                v[2] = S16(p, -4);
                rotateVec3ByMat3x3(m, v, o);
                {
                    f32 a = o[0];
                    len = sqrtfAsm(a * a + o[1] * o[1] + o[2] * o[2]);
                    len = len * 0.00390625f;
                    if (zero < len) {
                        S16(p, -8) = a / len;
                        S16(p, -6) = o[1] / len;
                        S16(p, -4) = o[2] / len;
                    }
                }
                F32(p, -0x10) = F32(p, 0x18) * sinf(F32(p, 0x10) * 3.1415927f);
            } else {
                *(u16 *)p = 0;
            }
        }
    }
}

/* One ripple of a deforming shield mesh (0x3C bytes); npcDeformingMeshUpdate animates the four of them. */
typedef struct {
    u8 r, g, b, a;
    f32 dr;
    f32 dg;
    f32 db;
    f32 unk10;
    f32 unk14;
    s16 v[3];
    u16 pad1E;
    u16 active;
    u16 pad22;
    f32 rx;
    f32 ry;
    f32 rz;
    f32 t;
    f32 speed;
    f32 amp;
} HaSlot;

/* The block allocateNpcMeshVertexBuffer / npcDeformingMeshUpdate / transformMeshVerticesForNpc work on. */
typedef struct {
    void **out;                            /* 0x00 */
    struct D_main_bss_801394E8_type *mesh; /* 0x04 */
    HaSlot slot[4];                        /* 0x08 */
} HaMeshState; // size 0xF8

/* The level.dat item a shield is spawned from. */
typedef struct {
    u8 pad00[6];
    u16 unk06;
    u8 pad08[8];
    f32 pos[3];      /* 0x10 */
    u8 pad1C[0xC];
    f32 scale;       /* 0x28 */
    u8 pad2C[0x6C - 0x2C];
    s32 rangeCheck;  /* 0x6C */
    u8 pad70[4];
    s32 countIdx;    /* 0x74 */
    s32 countMin;    /* 0x78 */
    s32 boolIdx;     /* 0x7C */
    s32 boolValue;   /* 0x80 */
} ShieldItem;

/* The 0x180-byte state of npcShieldUpdate and heavyAttachedAudioEmitterNpcHandler. */
typedef struct {
    struct D_main_bss_801394E8_type *mesh; /* 0x000 */
    ShieldItem *item;                      /* 0x004 */
    Mat4x3 frame;                          /* 0x008: position, two axes, velocity */
    HaMeshState ms;                        /* 0x038 */
    f32 timer;                             /* 0x130 */
    u8 pad134[4];
    f32 radius;                            /* 0x138 */
    f32 scale[3];                          /* 0x13C */
    Mat4x3 local;                          /* 0x148 */
    u16 ctx;                               /* 0x178 */
    s16 outOfRange;                        /* 0x17A */
    u8 phase;                              /* 0x17C */
} ShieldState; // size 0x180

/* The hit message (5). */
typedef struct {
    u16 victim;
    u8 pad02[2];
    u16 kind;
    u8 pad06[2];
    struct { u8 pad00[0xC]; f32 dir[3]; } *src;
} ShieldHit;

/* Block copies of a whole frame and of one of its rows. */
typedef struct { Mat4x3 m; } HaFrame;
typedef struct { f32 x, y, z; } HaV3;

extern f32 D_main_800A0D80;
extern u8 D_main_800A0D84[];
extern u8 D_main_800A0D88[];
extern void *D_main_bss_8013A970;

struct D_main_bss_801394E8_type *walkMeshdef0List(u8 *);
void transformMeshVerticesForNpc(void *);
static inline f32 fabsfAsm(f32 x) { f32 r; __asm__ volatile("abs.s %0,%1" : "=f"(r) : "f"(x)); return r; }

static inline HaSlot *findFreeRipple(HaMeshState *ms) {
    s32 i;

    for (i = 0; i < 4; i++) {
        if (ms->slot[i].active == 0) {
            return &ms->slot[i];
        }
    }
    return NULL;
}

/* Colour (start colour c[0], end colour c[1]) and the default animation of a new ripple. */
static inline void initRipple(HaSlot *s, struct UnkColor4b *c) {
    s->r = c[0].r;
    s->g = c[0].g;
    s->b = c[0].b;
    s->a = 0;
    s->dr = c[1].r - c[0].r;
    s->dg = c[1].g - c[0].g;
    s->db = c[1].b - c[0].b;
    s->unk10 = 255.0f;
    s->unk14 = 0.0f;
    s->active = 1;
    s->rx = 0.0f;
    s->ry = 0.0f;
    s->rz = 0.0f;
    s->t = 0.0f;
    s->speed = 1.0f;
    s->amp = 128.0f;
}

s32 npcShieldUpdate(struct D_80130BB8_type *npc, u16 msg, void *arg) {
    Mat4x3 m;
    f32 v[3];
    Mat4x3 m2;
    ShieldState *d;
    HaSlot *s;
    struct UnkColor4b *pal;
    struct UnkColor4b *c;
    /* i is also the palette index of message 5 and item is reread in message 3: the target keeps each in s2 */
    s32 i;
    ShieldItem *item;

    d = npc->unk04;
    switch (msg) {
    case 1: {
        item = arg;

        d = rs_malloc(0x180, 0);
        npc->unk04 = d;
        npc->unk08 = d->frame;
        d->item = item;
        d->frame[0][0] = item->pos[0];
        d->frame[0][1] = item->pos[1];
        d->frame[0][2] = item->pos[2];
        d->frame[2][0] = 0.0f;
        d->frame[2][1] = 1.0f;
        d->frame[2][2] = 0.0f;
        d->frame[1][0] = 0.0f;
        d->frame[1][1] = 0.0f;
        d->frame[1][2] = 1.0f;
        d->frame[3][0] = d->frame[3][1] = d->frame[3][2] = 0.0f;
        d->outOfRange = 0;
        d->phase = 0;
        d->mesh = walkMeshdef0List("shield");
        npc->unk0C = (u32)d->mesh;
        allocateNpcMeshVertexBuffer((u8 *)&d->ms, (u8 *)d->mesh);
        d->mesh->object_entry->header_end_offset = 0;
        d->mesh->object_entry->afloat_list[3] = 1.0f;
        d->mesh->object_entry->afloat_list[4] = d->mesh->object_entry->afloat_list[5] =
            d->mesh->object_entry->afloat_list[6] = 0.0f;
        s = findFreeRipple(&d->ms);
        pal = D_main_bss_8013A970;
        buildRotationMatrixSlot1(m, (s16)rand());
        rand();
        s->v[0] = m[0][0] * 256.0f;
        s->v[0] = m[1][0] * 256.0f;
        s->v[0] = m[2][0] * 256.0f;
        c = &pal[6];
        initRipple(s, c);
        /* the order of these overrides decides the schedule of the whole block */
        s->unk14 = 40000.0f;
        s->v[0] = 0x100;
        s->v[1] = s->v[2] = 0;
        s->rz = 180.0f;
        s->speed = s->rx = s->ry = 0.0f;
        s->t = 0.5f;
        s->active |= 4;
        d->timer = 0.0f;
        d->scale[0] = 1.0f / d->mesh->object_entry->afloat * item->scale;
        d->radius = d->mesh->object_entry->afloat_list[2] * d->item->scale;
        mat34CrossRowsAndCopyPos(d->mesh->meshdef0[0].mtx, d->frame, d->scale[0]);
        popNpcSlotFromTail(D_main_bss_80139560[6], npc);
        popNpcSlotFromTail(D_main_bss_80139560[14], npc);
        return 1;
    }
    case 2:
        rs_free(d->ms.out);
        d->item->unk06 = 0xFFFF;
        if (d->phase == 0) {
            parseDatItemCommon(d->item, d->item->pos);
        }
        releaseMeshAsset(d->mesh);
        return 1;
    case 3: {
        f32 dt = *(f32 *)arg;

        if (d->phase == 0) {
            if (d->item->rangeCheck != 0) {
                if (isNpcWithinActiveReferenceRange(d->frame[0])) {
                    d->outOfRange = 0;
                } else if (++d->outOfRange > 20) {
                    destroyNpcSlotByIndex(npc->unk16);
                    break;
                }
            }
            item = d->item;
            if (item->boolIdx != 0 && gObjectiveBooleans[item->boolIdx - 1] == item->boolValue) {
                d->phase = 1;
            }
            if (item->countIdx != 0 && gObjectiveCounts[item->countIdx - 1] >= item->countMin) {
                d->phase = 1;
            }
            d->timer -= dt;
            if (d->timer < 0.0f) {
                s = findFreeRipple(&d->ms);
                if (s != NULL) {
                    s32 k;
                    s32 n = 3; /* a variable: the target divides with div, not by a constant */
                    f32 ry;

                    pal = D_main_bss_8013A970;
                    buildRotationMatrixSlot1(m, (s16)rand());
                    k = (s16)rand() % n;
                    s->v[0] = m[0][0] * 256.0f;
                    s->v[0] = m[1][0] * 256.0f;
                    s->v[0] = m[2][0] * 256.0f;
                    pal += k * 2;
                    initRipple(s, pal);
                    s->unk14 = 40000.0f;
                    ry = 180 - (s16)((s16)rand() % 360);
                    s->ry = ry;
                    if (fabsfAsm(ry) < 90.0f) {
                        if (ry < 0.0f) {
                            s->ry = ry + -90.0f;
                        } else {
                            s->ry = ry + 90.0f;
                        }
                    }
                    s->active |= 2;
                    d->timer = (f32)(rand() & 0xFF) / 255.0f + 1.0f;
                }
            }
        } else if (d->phase == 1) {
            for (i = 0; i < 4; i++) {
                if (d->ms.slot[i].active != 0 && d->ms.slot[i].speed == 0.0f) {
                    d->ms.slot[i].speed = 1.0f;
                }
            }
            s = findFreeRipple(&d->ms);
            if (s != NULL) {
                pal = D_main_bss_8013A970;
                buildRotationMatrixSlot1(m, (s16)rand());
                rand();
                s->v[0] = m[0][0] * 256.0f;
                s->v[0] = m[1][0] * 256.0f;
                s->v[0] = m[2][0] * 256.0f;
                c = &pal[6];
                initRipple(s, c);
                /* the order of these overrides decides the schedule of the whole block */
                s->v[0] = s->v[2] = 0;
                s->v[1] = -0x100;
                s->amp = 255.0f;
                s->active |= 4;
                s->unk14 = 50000.0f;
                s->t = 0.5f;
                s->speed = 0.0f;
                d->timer = 1.0f;
                d->phase = 2;
            }
        } else if (d->phase == 2) {
            for (i = 0; i < 4; i++) {
                if (d->ms.slot[i].active != 0 && d->ms.slot[i].v[1] == -0x100) {
                    d->ms.slot[i].unk14 = d->timer * 50000.0f;
                    break;
                }
            }
            d->timer -= dt;
            if (d->timer < -1.0f) {
                /*
                 * As in the original, nothing checks that a slot was found. Phase 1 left that ripple with speed 0,
                 * so it never runs out and i stays below 4.
                 */
                d->ms.slot[i].speed = 0.5f;
                d->phase = 3;
            }
        } else {
            /* this form gives the target's rotated loop (first slot tested on its own) */
            for (i = 0; i < 4 && d->ms.slot[i].active == 0; i++) {
            }
            if (i >= 4) {
                destroyNpcSlotByIndex(npc->unk16);
                break;
            }
        }
        npcDeformingMeshUpdate((u8 *)&d->ms, dt);
        return 1;
    }
    case 4: {
        void ***a = arg;
        struct D_main_bss_801394E8_type *mesh;

        if (checkAndReturnByteFlagAsU8(*a, (s32)d->mesh, d->frame, d->radius)) {
            transformMeshVerticesForNpc(&d->ms);
            mesh = d->mesh;
            /* list insert; the do/while(0) is needed for the target's load order */
            do {
                if ((mesh->meshdef0[0].next_meshdef0_pointer = (struct meshdef0 *)**a) != NULL) {
                    d->mesh->meshdef0[0].next_meshdef0_pointer->inner.prev_meshdef0_pointer = (struct meshdef0 *)d->mesh->meshdef0;
                }
                d->mesh->meshdef0[0].prev_meshdef0_pointer = NULL;
                **a = d->mesh->meshdef0;
            } while (0);
        }
        break;
    }
    case 5: {
        ShieldHit *a = arg;

        if (a->kind != 7 && a->src != NULL) {
            u8 *col;

            i = 0xC;
            switch (a->kind) {
            case 0:
            case 1:
            case 3:
            case 5:
            case 6:
                col = D_main_800A0D84;
                break;
            case 2:
            case 4:
                col = D_main_800A0D88;
                i = 0xE;
                break;
            default:
                col = NULL;
                break;
            }
            spawnRandomScaleColoredEffectFromCaller(a->src, 0.2f, 1.4f, col);
            play3DSoundEvent(0, (struct Unk3DVecCopy *)d->frame[0], (struct Unk3DVecCopy *)d->frame[3], 16.0f, 0.8f, 0, 0xC, 0x7F, 0x50);
            if (d->phase == 0) {
                s = findFreeRipple(&d->ms);
                if (s != NULL) {
                    struct UnkColor4b *col4;

                    mat3x3InverseInto(m, d->mesh->meshdef0[0].mtx);
                    rotateVec3ByMat3x3(m, a->src->dir, v);
                    normalize_vector(v);
                    /* integer address arithmetic: the pointer forms put the base first in the addu */
                    col4 = (struct UnkColor4b *)(i * 4 + (s32)D_main_bss_8013A970);
                    buildRotationMatrixSlot1(m2, (s16)rand());
                    rand();
                    s->v[0] = m2[0][0] * 256.0f;
                    s->v[0] = m2[1][0] * 256.0f;
                    s->v[0] = m2[2][0] * 256.0f;
                    initRipple(s, col4);
                    s->unk14 = D_main_800A0D80;
                    s->v[0] = v[0] * -256.0f;
                    s->v[1] = v[1] * -256.0f;
                    s->v[2] = v[2] * -256.0f;
                }
            }
        }
        if (a->victim != 0xFFFF) {
            destroyNpcSlotByIndex(a->victim);
        }
        break;
    }
    }
    return 1;
}

/* The spawn block of heavyAttachedAudioEmitterNpcHandler (HeavyEmitterSpawn_7CEA0 in main/7CEA0). */
typedef struct {
    HaFrame frame;    /* 0x00 */
    f32 scale[3];     /* 0x30 */
    u16 ctx;          /* 0x3C */
    u8 *name;         /* 0x40 */
} HeavySpawn;

s32 heavyAttachedAudioEmitterNpcHandler(struct D_80130BB8_type *npc, u16 msg, void *arg) {
    Mat4x3 m28;
    Mat4x3 inv58;
    f32 rel[3];
    Mat4x3 mm; /* only rows 0-2 are set: mat34CrossRowsAndCopyPos does not read row 3 */
    Mat4x3 mC8;
    Mat4x3 mF8;
    Mat4x3 m128;
    f32 v158[3];
    Mat4x3 m168;
    ShieldState *d;

    d = npc->unk04;
    switch (msg) {
    case 1: {
        HeavySpawn *a = arg;
        f32 one;
        f32 inv;
        f32 (*ctx)[3];

        d = rs_malloc(0x180, 0);
        npc->unk04 = d;
        npc->unk08 = d->frame;
        *(HaFrame *)d->frame = a->frame;
        d->phase = 0;
        d->mesh = walkMeshdef0List(a->name);
        npc->unk0C = (u32)d->mesh;
        allocateNpcMeshVertexBuffer((u8 *)&d->ms, (u8 *)d->mesh);
        d->mesh->object_entry->header_end_offset = 0;
        one = 1.0f;
        inv = one / d->mesh->object_entry->afloat;
        d->scale[0] = inv * a->scale[0];
        d->scale[1] = inv * a->scale[1];
        d->scale[2] = inv * a->scale[2];
        inv = d->scale[0];
        if (inv < d->scale[1]) {
            inv = d->scale[1];
        }
        if (inv < d->scale[2]) {
            inv = d->scale[2];
        }
        d->radius = d->mesh->object_entry->afloat_list[2] * inv;
        popNpcSlotFromTail(D_main_bss_80139560[6], npc);
        popNpcSlotFromTail(D_main_bss_80139560[14], npc);
        d->ctx = a->ctx;
        ctx = getNpcContextField8(a->ctx);
        mat34CrossRowsAndCopyPos(m28, ctx, one);
        m28[3][0] = m28[3][1] = m28[3][2] = 0.0f;
        mat3x3InverseInto(inv58, m28);
        rel[0] = d->frame[0][0] - ctx[0][0];
        rel[1] = d->frame[0][1] - ctx[0][1];
        rel[2] = d->frame[0][2] - ctx[0][2];
        transformVec3ByMat34(inv58, rel, mm[0]);
        transformVec3ByMat34(inv58, d->frame[1], mm[1]);
        transformVec3ByMat34(inv58, d->frame[2], mm[2]);
        mat34CrossRowsAndCopyPos(d->local, mm, one);
        break;
    }
    case 2:
        rs_free(d->ms.out);
        releaseMeshAsset(d->mesh);
        break;
    case 3: {
        f32 dt = *(f32 *)arg;
        f32 (*ctx)[3] = getNpcContextField8(d->ctx);

        mat34CrossRowsAndCopyPos(mC8, ctx, 1.0f);
        mat3x4Multiply(mC8, d->local, mF8);
        extractOrthonormalFrameFromStruct(d->frame, mF8);
        *(HaV3 *)d->frame[3] = *(HaV3 *)ctx[3];
        npcDeformingMeshUpdate((u8 *)&d->ms, dt);
        break;
    }
    case 4: {
        void ***a = arg;
        s32 i;
        struct D_main_bss_801394E8_type *mesh;

        for (i = 0; i < 4; i++) {
            if (d->ms.slot[i].active != 0) {
                break;
            }
        }
        if (i < 4 && checkAndReturnByteFlagAsU8(*a, (s32)d->mesh, d->frame, d->radius)) {
            mat34CrossRowsAndCopyPosPtr(d->mesh->meshdef0[0].mtx, d->frame, d->scale);
            transformMeshVerticesForNpc(&d->ms);
            mesh = d->mesh;
            /* list insert; the do/while(0) is needed for the target's load order */
            do {
                if ((mesh->meshdef0[0].next_meshdef0_pointer = (struct meshdef0 *)**a) != NULL) {
                    d->mesh->meshdef0[0].next_meshdef0_pointer->inner.prev_meshdef0_pointer = (struct meshdef0 *)d->mesh->meshdef0;
                }
                d->mesh->meshdef0[0].prev_meshdef0_pointer = NULL;
                **a = d->mesh->meshdef0;
            } while (0);
        }
        break;
    }
    case 5: {
        ShieldHit *a = arg;
        s32 ci;

        if (a->kind != 7) {
            ci = 0xC;
            if (a->src != NULL) {
                u8 *col;
                HaSlot *s;

                switch (a->kind) {
                case 0:
                case 1:
                case 3:
                case 5:
                case 6:
                    col = D_main_800A0D84;
                    break;
                case 2:
                case 4:
                    col = D_main_800A0D88;
                    ci = 0xE;
                    break;
                default:
                    col = NULL;
                    break;
                }
                spawnRandomScaleColoredEffectFromCaller(a->src, 0.2f, 1.4f, col);
                play3DSoundEvent(0, (struct Unk3DVecCopy *)d->frame[0], (struct Unk3DVecCopy *)d->frame[3], 16.0f, 0.8f, 0, 0xC, 0x7F, 0x50);
                s = findFreeRipple(&d->ms);
                if (s != NULL) {
                    struct UnkColor4b *pal;

                    mat3x3InverseInto(m128, d->mesh->meshdef0[0].mtx);
                    rotateVec3ByMat3x3(m128, a->src->dir, v158);
                    normalize_vector(v158);
                    /* integer address arithmetic: the pointer forms put the base first in the addu */
                    pal = (struct UnkColor4b *)(ci * 4 + (s32)D_main_bss_8013A970);
                    buildRotationMatrixSlot1(m168, (s16)rand());
                    rand();
                    /* the original writes v[0] three times here and overwrites it all below */
                    s->v[0] = m168[0][0] * 256.0f;
                    s->v[0] = m168[1][0] * 256.0f;
                    s->v[0] = m168[2][0] * 256.0f;
                    initRipple(s, pal);
                    s->unk14 = D_main_800A0D80;
                    s->v[0] = v158[0] * -256.0f;
                    s->v[1] = v158[1] * -256.0f;
                    s->v[2] = v158[2] * -256.0f;
                }
            }
        }
        if (a->victim != 0xFFFF) {
            destroyNpcSlotByIndex(a->victim);
        }
        break;
    }
    }
    return 1;
}

/* "shield_PAL" plus the garbage byte the target has in the string's alignment padding */
const char D_main_8003D624[12] = "shield_PAL\0" "0";

/* the target only matches when the destination address is an inline argument (it lives in s0 across the call) */
static inline void loadAssetInto(void **dst, const char *name) { *dst = load_asset((char *)name); }

void loadShieldPalette(void) {
    loadAssetInto(&D_main_bss_8013A970, D_main_8003D624);
}

INCLUDE_ASM("asm/nonmatchings/main/7B470", fake_func_8007C298);
