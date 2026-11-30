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
// NON_MATCHING: score 98 - structure matches (loop shape, offsets, hoisted 0/255/256); differs: 65536.0f is hoisted into a register (target loads it in the loop), arg0 is not copied out of a0 (target uses t5), so register numbers shift. Tried: t /= form, t > 0 form, split pointer for c[0], vy/ly locals.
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
    f32 cr, cg, cb, ca;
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
                        t = t / (65536.0f - k);
                        r += (f32)cp->c[0] + l->d[0] * t;
                        g += (f32)l->c[1] + l->d[1] * t;
                        b += (f32)l->c[2] + l->d[2] * t;
                        a += (f32)l->c[3] + l->d[3] * t;
                    }
                }
            }
            if (r < 0.0f) { cr = 0.0f; } else { cr = r; if (cr > 255.0f) { cr = 255.0f; } }
            if (g < 0.0f) { cg = 0.0f; } else { cg = g; if (cg > 255.0f) { cg = 255.0f; } }
            if (b < 0.0f) { cb = 0.0f; } else { cb = b; if (cb > 255.0f) { cb = 255.0f; } }
            if (a < 0.0f) { ca = 0.0f; } else { ca = a; if (ca > 255.0f) { ca = 255.0f; } }
            col = ((s32)cr << 24) | ((s32)cg << 16) | ((s32)cb << 8) | (s32)ca;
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

INCLUDE_ASM("asm/nonmatchings/main/7B470", npcShieldUpdate);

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

typedef struct { u32 w[12]; } HaBlk48;
typedef struct { f32 x, y, z; } HaV3;
typedef struct { u8 pad0[0xC]; u8 *next; u8 *prev; } HaMesh;

extern f32 D_main_800A0D80;
extern u8 D_main_800A0D84[];
extern u8 D_main_800A0D88[];
extern void *D_main_bss_8013A970;

u8 *walkMeshdef0List(s32);
void transformMeshVerticesForNpc(void *);

INCLUDE_ASM("asm/nonmatchings/main/7B470", heavyAttachedAudioEmitterNpcHandler);

#if 0
// NON_MATCHING: score 99 - the original passes three unset matrix values on, which valid C cannot reproduce
s32 heavyAttachedAudioEmitterNpcHandler(u8 *npc, u16 msg, u8 *arg) {
    Mat4x3 m28;
    Mat4x3 inv58;
    f32 rel[3];
    f32 mm[12];
    Mat4x3 mC8;
    Mat4x3 mF8;
    Mat4x3 m128;
    f32 v158[3];
    Mat4x3 m168;
    u8 *d;

    d = *(u8 **)(npc + 4);
    switch (msg) {
    case 1: {
        u8 *a = arg;
        f32 one;
        f32 inv;
        u8 *ctx;

        d = rs_malloc(0x180, 0);
        *(u8 **)(npc + 4) = d;
        *(u8 **)(npc + 8) = d + 8;
        *(HaBlk48 *)(d + 8) = *(HaBlk48 *)a;
        d[0x17C] = 0;
        *(u8 **)d = walkMeshdef0List(*(s32 *)(a + 0x40));
        *(u8 **)(npc + 0xC) = *(u8 **)d;
        allocateNpcMeshVertexBuffer(d + 0x38, *(u8 **)d);
        *(s32 *)(**(u8 ***)d + 0x58) = 0;
        one = 1.0f;
        inv = one / *(f32 *)(**(u8 ***)d + 0x34);
        *(f32 *)(d + 0x13C) = inv * *(f32 *)(a + 0x30);
        *(f32 *)(d + 0x140) = inv * *(f32 *)(a + 0x34);
        *(f32 *)(d + 0x144) = inv * *(f32 *)(a + 0x38);
        inv = *(f32 *)(d + 0x13C);
        if (inv < *(f32 *)(d + 0x140)) {
            inv = *(f32 *)(d + 0x140);
        }
        if (inv < *(f32 *)(d + 0x144)) {
            inv = *(f32 *)(d + 0x144);
        }
        *(f32 *)(d + 0x138) = *(f32 *)(**(u8 ***)d + 0x44) * inv;
        popNpcSlotFromTail(D_main_bss_80139560[6], (void *)npc);
        popNpcSlotFromTail(D_main_bss_80139560[14], (void *)npc);
        *(u16 *)(d + 0x178) = *(u16 *)(a + 0x3C);
        ctx = getNpcContextField8(*(u16 *)(a + 0x3C));
        mat34CrossRowsAndCopyPos(m28, (void *)ctx, one);
        m28[3][0] = m28[3][1] = m28[3][2] = 0.0f;
        mat3x3InverseInto(inv58, m28);
        rel[0] = *(f32 *)(d + 8) - *(f32 *)(ctx + 0);
        rel[1] = *(f32 *)(d + 0xC) - *(f32 *)(ctx + 4);
        rel[2] = *(f32 *)(d + 0x10) - *(f32 *)(ctx + 8);
        /*
         * Original bug: mm[9..11] is never written (sp+0xBC..0xC7), yet mat34CrossRowsAndCopyPos copies it into
         * the position row of the matrix at d+0x148. Zeroed here; the intended value is not known.
         */
        mm[9] = 0.0f;
        mm[10] = 0.0f;
        mm[11] = 0.0f;
        transformVec3ByMat34(inv58, rel, &mm[0]);
        transformVec3ByMat34(inv58, (void *)(d + 0x14), &mm[3]);
        transformVec3ByMat34(inv58, (void *)(d + 0x20), &mm[6]);
        mat34CrossRowsAndCopyPos((void *)(d + 0x148), (void *)mm, one);
        break;
    }
    case 2:
        rs_free(*(void **)(d + 0x38));
        releaseMeshAsset(*(void **)d);
        break;
    case 3: {
        f32 dt = *(f32 *)arg;
        u8 *ctx = getNpcContextField8(*(u16 *)(d + 0x178));

        mat34CrossRowsAndCopyPos(mC8, (void *)ctx, 1.0f);
        mat3x4Multiply(mC8, (void *)(d + 0x148), mF8);
        extractOrthonormalFrameFromStruct((void *)(d + 8), mF8);
        *(HaV3 *)(d + 0x2C) = *(HaV3 *)(ctx + 0x24);
        npcDeformingMeshUpdate(d + 0x38, dt);
        break;
    }
    case 4: {
        u8 *a = arg;
        s32 i;
        u8 *p;
        HaMesh *mesh;

        for (i = 0, p = d; i < 4; i++, p += 0x3C) {
            if (*(u16 *)(p + 0x60) != 0) {
                break;
            }
        }
        if (i < 4 && checkAndReturnByteFlagAsU8(*(void **)a, *(void **)d, d + 8, *(f32 *)(d + 0x138))) {
            mat34CrossRowsAndCopyPosPtr((void *)(*(u8 **)d + 0x28), (void *)(d + 8), (void *)(d + 0x13C));
            transformMeshVerticesForNpc(d + 0x38);
            mesh = *(HaMesh **)d;
            /* list insert; the do/while(0) is needed for the target's load order */
            do {
                if ((mesh->next = **(u8 ***)a) != NULL) {
                    *(u8 **)(*(u8 **)(*(u8 **)d + 0xC) + 4) = *(u8 **)d + 0xC;
                }
                *(s32 *)(*(u8 **)d + 0x10) = 0;
                **(u8 ***)a = *(u8 **)d + 0xC;
            } while (0);
        }
        break;
    }
    case 5: {
        u8 *a = arg;
        s32 ci;

        if (*(u16 *)(a + 4) != 7) {
            ci = 0xC;
            if (*(void **)(a + 8) != NULL) {
                u8 *col;
                HaSlot *s;
                u8 *base;
                s32 i;

                switch (*(u16 *)(a + 4)) {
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
                spawnRandomScaleColoredEffectFromCaller(*(void **)(a + 8), 0.2f, 1.4f, col);
                play3DSoundEvent(0, (struct Unk3DVecCopy *)(d + 8), (struct Unk3DVecCopy *)(d + 0x2C), 16.0f, 0.8f, 0, 0xC, 0x7F, 0x50);
                base = d + 0x38;
                for (i = 0; i < 4; i++) {
                    if (*(u16 *)(base + i * 0x3C + 0x28) == 0) {
                        s = (HaSlot *)&base[i * 0x3C + 8];
                        goto found;
                    }
                }
                s = NULL;
            found:
                if (s != NULL) {
                    u8 *pal;

                    mat3x3InverseInto(m128, (void *)(*(u8 **)d + 0x28));
                    rotateVec3ByMat3x3(m128, (void *)(*(u8 **)(a + 8) + 0xC), v158);
                    normalize_vector(v158);
                    pal = (u8 *)(ci * 4 + (s32)D_main_bss_8013A970);
                    buildRotationMatrixSlot1(m168, (s16)rand());
                    rand();
                    /* the original writes v[0] three times here and overwrites it all below */
                    s->v[0] = m168[0][0] * 256.0f;
                    s->v[0] = m168[1][0] * 256.0f;
                    s->v[0] = m168[2][0] * 256.0f;
                    s->r = pal[0];
                    s->g = pal[1];
                    s->b = pal[2];
                    s->a = 0;
                    s->dr = pal[4] - pal[0];
                    s->dg = pal[5] - pal[1];
                    s->db = pal[6] - pal[2];
                    s->unk10 = 255.0f;
                    s->unk14 = 0.0f;
                    s->active = 1;
                    s->rx = 0.0f;
                    s->speed = 1.0f;
                    s->ry = 0.0f;
                    s->amp = 128.0f;
                    s->rz = 0.0f;
                    s->t = 0.0f;
                    s->unk14 = D_main_800A0D80;
                    s->v[0] = v158[0] * -256.0f;
                    s->v[1] = v158[1] * -256.0f;
                    s->v[2] = v158[2] * -256.0f;
                }
            }
        }
        if (*(u16 *)a != 0xFFFF) {
            destroyNpcSlotByIndex(*(u16 *)a);
        }
        break;
    }
    }
    return 1;
}
#endif

/* "shield_PAL" plus the garbage byte the target has in the string's alignment padding */
const char D_main_8003D624[12] = "shield_PAL\0" "0";

/* the target only matches when the destination address is an inline argument (it lives in s0 across the call) */
static inline void loadAssetInto(void **dst, const char *name) { *dst = load_asset((char *)name); }

void loadShieldPalette(void) {
    loadAssetInto(&D_main_bss_8013A970, D_main_8003D624);
}

INCLUDE_ASM("asm/nonmatchings/main/7B470", fake_func_8007C298);
