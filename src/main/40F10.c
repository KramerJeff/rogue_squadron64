#include "common.h"

#include "main/3F160.h"
#include "main/40F10.h"
#include "main/04030.h"
#include "main/02420.h"
#include "main/08510.h"
#include "main/192E0.h"
#include "main/1D000.h"
#include "main/5A750.h"
#include "main/64EA0.h"
#include "main/bss_80139020.h"
#include "main/55AF0.h"

extern void *D_main_bss_80130BD0;
extern s16 D_main_bss_80130BD4;
extern void *D_main_bss_80130C04;
extern void *D_main_bss_80130C08;

typedef struct { s16 prev; s16 next; u8 pad[0x68]; } PartCell;

void allocAndInitParticlePool(void) {
    PartCell *p;
    s32 i;
    u8 *pal;

    p = rs_malloc(0x3600, 0);
    D_main_bss_80130BD0 = p;
    i = 0;
    do {
        p[i].prev = i != 0 ? i - 1 : -1;
        p[i].next = i != 0x7f ? i + 1 : -1;
        i++;
    } while (i < 0x80);
    D_main_bss_80130BD4 = 0;
    D_main_bss_80130C08 = (void *)loadAssetAndIterateSubchunks("part_spr", 0, 0, 0, 0);
    D_main_bss_80130C04 = load_asset("part_pal");
    i = 0;
    do {
        pal = (u8 *)(i * 4 + (s32)D_main_bss_80130C04);
        i++;
        pal[3] = pal[0x200];
    } while (i < 0x80);
}

typedef struct { s32 a, b, c; } BurstV3w;

typedef struct BurstNode {
    struct BurstNode *a;
    struct BurstNode *b;
} BurstNode;

/* A float that is also cleared as a word. */
typedef union {
    f32 f;
    s32 bits;
} BurstWord;

typedef struct {
    f32 w0;
    f32 f4;
    f32 f8;
    f32 fC;
    u8 pad10[0x10];
    s32 w20;
    s32 w24;
    s32 w28;
    u8 pad2C[0x14];
    f32 f40;
    f32 f44;
    f32 f48;
    u8 pad4C[0x28];
    u16 h74;
    u8 pad76[2];
    s32 w78;
    u16 h7C;
    u8 pad7E[2];
    BurstNode n80;
    s32 w88;
    s32 w8C;
    void *p90;
    s32 w94;
    u8 pad98[4];
    u8 v9C[0x30];
    s32 wCC;
    s32 wD0;
    s32 wD4;
    s32 wD8;
    s32 wDC;
    s32 wE0;
    s32 wE4;
    u8 padE8[4];
    s32 wEC;
    u8 padF0[0x38];
    BurstWord f128;
    BurstWord f12C;
    u16 h130;
    u8 pad132[2];
    s32 w134;
    u8 pad138[8];
    u16 h140;
    u8 pad142[2];
    f32 f144;
    f32 f148;
    f32 f14C;
    f32 f150[3]; /* 0x150: x, y, z offset added to each spawned particle */
    f32 f15C;
    u8 b160;
} BurstNpc;

void computeNpcGroupCentroidAndCull(u8 *, f32, f32 *, void *, void *);

s32 randomBurstNpcHandlerVariant(struct D_80130BB8_type *self, u16 arg1, void *arg2) {
    BurstNpc *s = self->unk04;
    f32 v[3];
    f32 sp28[3];
    u8 mtx[0x30];
    u8 *ctx;
    u16 id;
    f32 one;
    f32 i;
    f32 t;
    void *a2; /* Matching artifact: copy of arg2 for the case 4 tail. */
    BurstNode *head;

    switch (arg1) {
    case 1:
        s = rs_malloc(0x164, 0);
        self->unk04 = s;
        zmemcpy((u8 *)s, arg2, 0x80);
        s->h130 = 0xFFFF;
        s->h140 = 0xFFFF;
        s->f128.bits = 0;
        s->f12C.bits = 0;
        s->w134 = 0;
        s->b160 = 0;
        s->w8C = 0;
        s->w88 = 0;
        s->n80.b = 0;
        s->n80.a = 0;
        s->p90 = &s->wCC;
        s->w94 = 0;
        s->wD4 = 0;
        s->wD0 = 0;
        s->wCC = 0;
        s->wDC = 0;
        s->wE4 = 0;
        s->wE0 = 0;
        s->wEC = 0;
        s->f150[0] = s->f150[1] = s->f150[2] = s->f144 = s->f148 = s->f14C = 0.0f;
        s->wD8 = s->w78 | 0x40000000;
        clearStructPair2C30((struct meshdef1 *)&s->wCC);
        popNpcSlotFromTail(D_main_bss_80139560[10], self);
        break;
    case 2:
        destroyNpcSlotChain(s->h140);
        if (s->h130 != 0xFFFF) {
            v[0] = v[1] = v[2] = 0.0f;
            computeNpcGroupCentroidAndCull((u8 *)s, 10000.0f, v, NULL, NULL);
        }
        break;
    case 3:
        if (s->b160 != 0) {
            s->f128.f = 0.0f;
            if (s->h130 == 0xFFFF) {
                destroyNpcSlotByIndex(self->unk16);
            }
        } else {
            s->f128.f = s->f128.f + *(f32 *)arg2 * (s->f40 + s->f44 * (f32)((s16)rand() % 100) / 100.0f);
        }
        s->f12C.f = s->f12C.f + *(f32 *)arg2;
        break;
    case 4:
        a2 = arg2;
        v[0] = v[1] = v[2] = 0.0f;
        if (s->h140 != 0xFFFF && 0.0f < s->f12C.f) {
            id = getNextSlotNpcTypeId(s->h140);
            if (id != 0xFFFF) {
                ctx = getNpcContextField8(id);
                one = 1.0f;
                mat34CrossRowsAndCopyPos((f32 (*)[3])mtx, (f32 (*)[3])ctx, one);
                transformVec3ByMat34((f32 (*)[3])mtx, &s->f144, v);
                v[0] = v[0] - s->f4;
                s->f4 = s->f4 + v[0];
                v[1] = v[1] - s->f8;
                s->f8 = s->f8 + v[1];
                v[2] = v[2] - s->fC;
                s->fC = s->fC + v[2];
                s->f150[0] = v[0] / s->f12C.f * s->f15C;
                s->f150[1] = v[1] / s->f12C.f * s->f15C;
                s->f150[2] = v[2] / s->f12C.f * s->f15C;
                if ((s->h7C & 2) && one < s->f128.f) {
                    *(BurstV3w *)&s->w20 = *(BurstV3w *)(ctx + 0xC);
                    vec3Cross((f32 *)s->pad2C, (f32 *)(ctx + 0xC), (f32 *)(ctx + 0x18));
                }
            } else {
                s->b160 = 1;
            }
        }
        v[0] = -v[0] * 0.25f;
        v[1] = -v[1] * 0.25f;
        v[2] = -v[2] * 0.25f;
        if (1.0f <= s->f128.f) {
            for (i = 1.0f; i <= s->f128.f; i += 1.0f) {
                t = i / s->f128.f + -1.0f;
                sp28[0] = v[0] * t;
                sp28[1] = v[1] * t;
                sp28[2] = v[2] * t;
                spawnNpcFormationWithRandomOrientation((u8 *)s, s->f150, &s->h130, sp28);
                if (s->h74 != 0) {
                    s->h74 = s->h74 - 1;
                    if (s->h74 == 0) {
                        s->b160 = 1;
                        break;
                    }
                }
            }
            s->f128.f = s->f128.f - (i - 1.0f);
        }
        s->f40 = s->f40 - s->f48 * s->f12C.f;
        if (s->f40 < 0.0f) {
            s->b160 = 1;
        }
        s->wEC = 0;
        computeNpcGroupCentroidAndCull((u8 *)s, s->f12C.f, v, &s->wEC, a2);
        s->f12C.f = 0.0f;
        if (s->wEC != 0) {
            initVec4TripletFromArgs((f32 (*)[3])s->v9C, 0.25f, 0.25f, 0.25f);
            setVec3At0x24((f32 (*)[3])s->v9C, s->f4, s->f8, s->fC);
            if (transformVec3ToNpcLocalWithScale(*(void **)a2, 0, &s->f4, s->w0, 0) & 0xFF) {
                head = **(BurstNode ***)a2;
                s->n80.a = head;
                if (head != NULL) {
                    head->b = &s->n80;
                }
                s->n80.b = NULL;
                **(BurstNode ***)a2 = &s->n80;
            }
        }
        break;
    case 0x1000:
        *(void **)arg2 = s;
        break;
    }
    return 1;
}

extern s32 gNpcNextOpenSlot;
typedef struct { u8 b0, b1, b2, b3; } SfW4;
typedef struct { s32 a, b, c; } SfV3;

u16 spawnNpcFormationWithRandomOrientation(u8 *d, f32 *arg1, void *arg2, f32 *arg3) {
    u8 *s;
    u16 id;
    f32 sp10[3];
    f32 sp20[4];
    f32 sp30[4];
    f32 sp40[4];
    s32 sp50[4];
    u16 tmp;
    f32 ft;
    f32 fs;
    f32 fs2;
    s16 ri;
    u16 t28;

    id = (u16)D_main_bss_80130BD4;
    if (id == 0xFFFF) {
        return 0xFFFF;
    }
    if ((*(u16 *)(d + 0x7C) & 0x40) && gNpcNextOpenSlot < 4) {
        return 0xFFFF;
    }
    {
        s = (u8 *)D_main_bss_80130BD0 + (u16)id * 0x6C;
        tmp = *(u16 *)(s + 2);
        D_main_bss_80130BD4 = tmp;
        if (tmp != 0xFFFF) {
            *(u16 *)((u8 *)D_main_bss_80130BD0 + (u16)D_main_bss_80130BD4 * 0x6C) = 0xFFFF;
        }
        if (arg2 != 0) {
            *(u16 *)(s + 2) = *(u16 *)arg2;
            if (*(u16 *)(s + 2) != 0xFFFF) {
                *(u16 *)((u8 *)D_main_bss_80130BD0 + *(u16 *)(s + 2) * 0x6C) = id;
            }
            *(u16 *)(s + 0) = 0xFFFF;
            *(u16 *)arg2 = id;
        }
        *(u16 *)(s + 0x20) = *(u16 *)(d + 0x7C);
        if (*(f32 *)(d + 0x38) != 0.0f) {
            vec3Cross(sp10, d + 0x20, d + 0x2C);
            quatFromAxisAngleSafe(sp20, sp10, (f32)(s16)((s16)rand() % 360));
            rotateVec3ByQuat(sp20, d + 0x20, sp10);
            ri = (s16)rand() % 100;
            ft = *(f32 *)(d + 0x38);
            ft *= (f32)ri;
            ft /= 100.0f;
            *(f32 *)(s + 4) = ft * sp10[0] + arg3[0];
            *(f32 *)(s + 8) = ft * sp10[1] + arg3[1];
            ft *= sp10[2];
            ft += arg3[2];
            *(f32 *)(s + 0xC) = ft;
        } else {
            *(SfV3 *)(s + 4) = *(SfV3 *)arg3;
        }
        if (*(s16 *)(d + 0x3C) != 0) {
            quatFromAxisAngle(sp20, d + 0x20, (f32)((s16)((rand() & 0xFFFF) % (s16)*(u16 *)(d + 0x3C)) - (s16)*(u16 *)(d + 0x3C) / 2));
        } else {
            quatFromCardinalAxis(sp20, 0, 0);
        }
        if (*(s16 *)(d + 0x3E) != 0) {
            quatFromAxisAngle(sp30, d + 0x2C, (f32)((s16)((rand() & 0xFFFF) % (s16)*(u16 *)(d + 0x3E)) - (s16)*(u16 *)(d + 0x3E) / 2));
        } else {
            quatFromCardinalAxis(sp30, 0, 0);
        }
        quatMultiply(sp20, sp30, sp40);
        if (*(f32 *)(d + 0x1C) != 0.0f) {
            fs = ((*(f32 *)(d + 0x1C) * (f32)(s16)((s16)rand() % 100)) / 100.0f + 1.0f) - *(f32 *)(d + 0x1C) * 0.5f;
            rotateVec3ByQuat(sp40, d + 0x10, sp10);
            *(f32 *)(s + 0x10) = sp10[0] * fs;
            *(f32 *)(s + 0x14) = sp10[1] * fs;
            *(f32 *)(s + 0x18) = sp10[2] * fs;
        } else {
            rotateVec3ByQuat(sp40, d + 0x10, (f32 *)(s + 0x10));
        }
        /* Only the x term is NULL-checked, as in the target. The only caller (randomBurstNpcHandlerVariant)
         * passes s->f150 (an f32[3]), so arg1 is never NULL. */
        if (arg1 != 0) {
            *(f32 *)(s + 0x10) = *(f32 *)(s + 0x10) + arg1[0];
        }
        *(f32 *)(s + 0x14) = *(f32 *)(s + 0x14) + arg1[1];
        *(f32 *)(s + 0x18) = *(f32 *)(s + 0x18) + arg1[2];
        ft = *(f32 *)(d + 0x4C) + (*(f32 *)(d + 0x50) * (f32)(s16)((s16)rand() % 100)) / 100.0f;
        *(f32 *)(s + 0x1C) = ft;
        if (*(u16 *)(d + 0x7C) & 0x40) {
            *(f32 *)(s + 0x28) = ft;
            sp50[0] = (s32)d;
            sp50[1] = (s32)s;
            sp50[2] = 0;
            sp50[3] = 0;
            *(u16 *)(s + 0x24) = spawnNpcOfType(*(npc_update *)(d + 0x60), sp50, (*(u16 *)(d + 0x7C) & 0x80) ? 2 : 1, 0xF);
            *(u16 *)(s + 0x26) = findFreeNpcSlotByKey((struct D_80130BB8_type *)0xFFFF, *(u16 *)(s + 0x24));
        } else {
            *(u16 *)(s + 0x44) = 0;
            if (*(u16 *)(d + 0x7C) & 8) {
                *(u16 *)(s + 0x44) |= rand() & 0x1C00;
            }
            *(s32 *)(s + 0x64) = *(s32 *)(d + 0x64);
            if (*(u8 *)(d + 0x6C) >= 2) {
                *(u16 *)(s + 0x24) = *(u8 *)(d + 0x6C) << 8;
                if (*(u16 *)(d + 0x7C) & 0x30) {
                    t28 = (u32)(f32)*(u16 *)(d + 0x6E);
                } else {
                    t28 = (u32)((f32)*(u16 *)(s + 0x24) / *(f32 *)(s + 0x1C));
                }
                *(u16 *)(s + 0x28) = t28;
            } else {
                *(u16 *)(s + 0x24) = 0x100;
                *(u16 *)(s + 0x28) = 0;
            }
            *(u16 *)(s + 0x26) = 0;
            *(u16 *)(s + 0x46) = **(u16 **)(s + 0x64);
            *(s32 *)(s + 0x68) = *(s32 *)(d + 0x68);
            if (*(u8 *)(d + 0x6D) != 0) {
                *(u16 *)(s + 0x2A) = *(u8 *)(d + 0x6D) << 8;
                *(s16 *)(s + 0x2E) = (u32)((f32)*(u16 *)(s + 0x2A) / *(f32 *)(s + 0x1C));
                *(u16 *)(s + 0x44) |= 0x200;
                *(SfW4 *)(s + 0x60) = **(SfW4 **)(s + 0x68);
                *(u16 *)(s + 0x2C) = 0;
            } else {
                *(u16 *)(s + 0x2A) = 0x100;
                *(u16 *)(s + 0x2E) = 0;
                *(u16 *)(s + 0x2C) = 0;
            }
            fs2 = (f32)*(u16 *)(d + 0x70) * 0.00390625f;
            *(f32 *)(s + 0x58) = fs2;
            *(f32 *)(s + 0x54) = fs2;
            if (*(u16 *)(d + 0x72) != 0 && *(u16 *)(d + 0x72) != *(u16 *)(d + 0x70)) {
                *(s16 *)(s + 0x30) = (s32)((f32)(*(u16 *)(d + 0x72) - *(u16 *)(d + 0x70)) / *(f32 *)(s + 0x1C));
            } else {
                *(s16 *)(s + 0x30) = 0;
            }
            if (*(u16 *)(d + 0x7C) & 1) {
                *(u16 *)(s + 0x44) |= 0x100;
            }
        }
        return id;
    }
}

static inline f32 sqrtfAsm(f32 x) { f32 r; __asm__ volatile("sqrt.s %0,%1" : "=f"(r) : "f"(x)); return r; }
#define F(p, o) (*(f32 *)((u8 *)(p) + (o)))
#define H(p, o) (*(u16 *)((u8 *)(p) + (o)))
void computeNpcGroupCentroidAndCull(u8 *ctx, f32 dt, f32 *arg2, void *arg3, void *arg4) {
    u8 **kids = (u8 **)(ctx + 0x134);
    f32 sx, sy, sz;
    f32 drag = F(ctx, 0x54);
    u16 i;
    f32 c[3];
    u16 cur;
    u8 *part;
    u16 next;

    /* cur and next double as the first loop's index and active-child count */
    sx = sy = sz = 0.0f;
    cur = next = 0;
    if (kids[0] != NULL) {
        for (; kids[cur] != NULL; cur++) {
            u8 *k = kids[cur];
            if (*(u8 *)(k + 0x20) == 0) {
                sx += F(k, 0xC);
                sy += F(k, 0x10);
                sz += F(k, 0x14);
            } else {
                next++;
            }
        }
    }
    c[0] = sx * dt;
    c[1] = sy * dt;
    c[2] = sz * dt;
    if (next == 0) {
        kids = NULL;
    }
    for (cur = H(ctx, 0x130); cur != 0xFFFF; cur = next) {
        part = (u8 *)D_main_bss_80130BD0 + cur * 0x6C;
        F(part, 0x1C) -= dt;
        next = H(part, 2);
        if (F(part, 0x1C) < 0.0f || ((H(part, 0x20) & 0x40) && getNextSlotNpcTypeId(H(part, 0x26)) == 0xFFFF)) {
            if (H(part, 0x20) & 0x40) {
                if (getNextSlotNpcTypeId(H(part, 0x26)) != 0xFFFF) {
                    destroyNpcSlotByIndex(H(part, 0x24));
                }
                destroyNpcSlotChain(H(part, 0x26));
            }
            if (H(part, 0) != 0xFFFF) {
                H((u8 *)D_main_bss_80130BD0 + H(part, 0) * 0x6C, 2) = next;
                if (next != 0xFFFF) {
                    H((u8 *)D_main_bss_80130BD0 + next * 0x6C, 0) = H(part, 0);
                }
            } else {
                H(ctx, 0x130) = next;
                if (next != 0xFFFF) {
                    H((u8 *)D_main_bss_80130BD0 + next * 0x6C, 0) = 0xFFFF;
                }
            }
            H(part, 2) = (u16)D_main_bss_80130BD4;
            if ((u16)D_main_bss_80130BD4 == 0xFFFF) {
                H(part, 0) = 0xFFFF;
            } else {
                H((u8 *)D_main_bss_80130BD0 + (u16)D_main_bss_80130BD4 * 0x6C, 0) = cur;
                H(part, 0) = 0xFFFF;
            }
            D_main_bss_80130BD4 = cur;
            continue;
        }
        {
            f32 t;
            /* i doubles as the frame-counter snapshot */

            sx = c[0];
            sy = c[1];
            sz = c[2];

            if (kids != NULL) {
                for (i = 0; kids[i] != NULL; i++) {
                    u8 *k = kids[i];
                    if (*(u8 *)(k + 0x20) != 0) {
                        f32 px, cx, kx, py, cy, ky, pz, cz, kz;
                        f32 sq0, sq1, d2, r2;

                        px = F(part, 4);
                        cx = F(ctx, 4);
                        kx = F(k, 0);
                        t = px + cx - kx;
                        sq0 = t * t;
                        py = F(part, 8);
                        cy = F(ctx, 8);
                        ky = F(k, 4);
                        t = py + cy - ky;
                        sq1 = t * t;
                        pz = F(part, 0xC);
                        cz = F(ctx, 0xC);
                        kz = F(k, 8);
                        t = pz + cz - kz;
                        d2 = sq0 + sq1 + t * t;
                        r2 = F(k, 0x18);
                        if (d2 < r2) {
                            /* d2 is reused for the weight and t for the pull factor */
                            f32 d = sqrtfAsm(d2);
                            d2 = (1.0f - d2 / r2) * dt;
                            t = F(k, 0x1C) * d2 / d;
                            if (t != 0.0f) {
                                sx += (kx - px - cx) * t;
                                sy += (ky - py - cy) * t;
                                sz += (kz - pz - cz) * t;
                            }
                            sx += F(k, 0xC) * d2;
                            sy += F(k, 0x10) * d2;
                            sz += F(k, 0x14) * d2;
                        }
                    }
                }
            }
            F(part, 0x10) += sx;
            sx = F(part, 0x10) * dt;
            F(part, 0x14) += sy;
            sy = F(part, 0x14) * dt;
            F(part, 0x18) += sz;
            sz = F(part, 0x18) * dt;
            if (drag != 0.0f) {
                sx -= sx * drag;
                sy -= sy * drag;
                sz -= sz * drag;
            }
            F(part, 4) += sx + arg2[0];
            F(part, 8) += sy + arg2[1];
            F(part, 0xC) += sz + arg2[2];
            if (H(part, 0x20) & 0x40) {
                if (getNextSlotNpcTypeId(H(part, 0x26)) != 0xFFFF) {
                    void *st[4];
                    st[0] = ctx;
                    st[1] = part;
                    *(f32 *)&st[2] = dt;
                    st[3] = arg4;
                    slotDispatcherIter(H(part, 0x24), 4, st);
                }
                continue;
            }
            *(s16 *)(part + 0x3C) = (s32)(F(part, 4) * 256.0f * 4.0f);
            *(s16 *)(part + 0x3E) = (s32)(F(part, 8) * 256.0f * 4.0f);
            *(s16 *)(part + 0x40) = (s32)(F(part, 0xC) * 256.0f * 4.0f);
            i = H(part, 0x26) & 0xFF00;
            H(part, 0x26) = (u32)((f32)H(part, 0x26) + (f32)H(part, 0x28) * dt);
            if ((H(part, 0x26) & 0xFF00) != i) {
                if (H(part, 0x26) >= H(part, 0x24)) {
                    if (H(part, 0x20) & 0x10) {
                        H(part, 0x26) = H(part, 0x24) - 0x100;
                        H(part, 0x28) = 0;
                    } else {
                        H(part, 0x26) = H(part, 0x26) - H(part, 0x24);
                    }
                }
                H(part, 0x46) = ((u16 *)*(void **)(part + 0x64))[H(part, 0x26) >> 8];
            }
            i = H(part, 0x2C) & 0xFF00;
            H(part, 0x2C) = (u32)((f32)H(part, 0x2C) + (f32)H(part, 0x2E) * dt);
            if ((H(part, 0x2C) & 0xFF00) != i) {
                *(SfW4 *)(part + 0x60) = ((SfW4 *)*(void **)(part + 0x68))[H(part, 0x2C) >> 8];
            }
            F(part, 0x54) += (f32)*(s16 *)(part + 0x30) * 0.00390625f * dt;
            if (F(part, 0x54) < 0.0001f) {
                F(part, 0x54) = 0.0001f;
            }
            F(part, 0x58) = F(part, 0x54);
            if (arg3 != NULL) {
                BurstNode **head = (BurstNode **)arg3;
                BurstNode *n = *head;
                *(BurstNode **)(part + 0x34) = n;
                if (n != NULL) {
                    n->b = (BurstNode *)(part + 0x34);
                }
                *(s32 *)(part + 0x38) = 0;
                *head = (BurstNode *)(part + 0x34);
            }
        }
    }
}
#undef F
#undef H

typedef struct {
    s32 a, b, c;
} NpcV3w;

typedef struct NpcCtxInit {
    f32 f0;
    NpcV3w v4;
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
    s16 h7C;
} NpcCtxInit;

struct UnkTargetVec3Words {
    s32 v[3];
};

struct UnkNpcTargetCtx {
    u8 pad000[0x140];
    u16 unk140;
    u8 pad142[2];
    struct UnkTargetVec3Words unk144;
    u8 pad150[0xC];
    f32 unk15C;
};

INCLUDE_ASM("asm/nonmatchings/main/40F10", spawnRandomBurstNpc);

#if 0
// NON_MATCHING: score 2 - only li s1,0xffff and lui v0 (D_main_bss_80137E72) swapped: the 0xFFFF compare constant is a sched1 register birth with a later luid than the key's lui; target has it non-birth (set twice?)
static inline void initCtxInl(NpcCtxInit *self, u8 *tf) {
    f32 c10, c2, c1, c07, c5, zero;
    s32 pal;

    self->v4 = *(NpcV3w *)tf;
    *(NpcV3w *)&self->w20 = *(NpcV3w *)(tf + 0xC);
    vec3Cross((f32 *)&self->f2C, (f32 *)(tf + 0xC), (f32 *)(tf + 0x18));
    pal = (s32)D_main_bss_80130C08;
    zero = 0.0f;
    c10 = 10.0f;
    c2 = 2.0f;
    c1 = 1.0f;
    c07 = 0.7f;
    c5 = 5.0f;
    self->f18 = zero;
    self->f14 = zero;
    self->f10 = zero;
    self->f1C = zero;
    self->f38 = zero;
    self->h3E = 0;
    self->h3C = 0;
    self->f44 = zero;
    self->f48 = zero;
    self->f50 = zero;
    self->f54 = zero;
    self->w68 = 0;
    self->b6C = 0;
    self->h70 = 0xC;
    self->b6D = 0;
    self->h72 = 0;
    self->h74 = 0;
    self->h7C = 1;
    self->w78 = 0;
    self->f40 = c10;
    self->f4C = c2;
    self->f58 = c1;
    self->f5C = c07;
    self->w64 = pal;
    self->f0 = c5;
}

typedef struct {
    f32 f0;
    s32 w4;
    f32 f8;
    s32 wC, w10, w14;
    f32 f18, f1C;
    u8 b20;
} BurstSpawnerState;

extern BurstSpawnerState D_main_bss_80130BE0;
extern u16 D_main_bss_80137E72;

/* Inlined copy of assignNpcTargetAndPosition (defined below); spawnRandomBurstNpc inlines its body.
 * arg0 is s32 so the id zero-extend happens at argument binding, before the key's lui (the target's
 * order); the two calls go through unprototyped casts so the s32 id is passed without a second andi,
 * as if this file had no u16 prototypes for them. */
static inline void assignTargetInl(s32 arg0, u16 arg1, struct UnkTargetVec3Words *arg2, f32 arg3) {
    struct UnkNpcTargetCtx *ctx = NULL;

    if (arg0 != 0xFFFF && arg1 != 0xFFFF) {
        ((s32 (*)())slotDispatcherIter)(arg0, 0x1000, &ctx);
        if (ctx != NULL) {
            if (ctx->unk140 == 0xFFFF) {
                ctx->unk140 = ((u16 (*)())findFreeNpcSlotByKey)(arg0, arg1);
            }
            if (arg2 != NULL) {
                ctx->unk144 = *arg2;
            }
            ctx->unk15C = arg3;
        }
    }
}

void spawnRandomBurstNpc(u16 arg0) {
    NpcCtxInit tmpl;
    u8 *ctx;
    u16 id;

    ctx = getNpcContextField8(arg0);
    if (ctx != NULL) {
        initCtxInl(&tmpl, ctx);
        tmpl.f0 = 5.0f;
        tmpl.w64 = (s32)D_main_bss_80130C08;
        tmpl.b6C = 6;
        tmpl.w68 = (s32)D_main_bss_80130C04;
        tmpl.b6D = 0x10;
        tmpl.h70 = 0x19;
        tmpl.h72 = 0x100;
        tmpl.f58 = 1.0f;
        tmpl.f14 = -1.0f;
        tmpl.h3C = 0x168;
        tmpl.h7C |= 2;
        id = spawnNpcOfType(randomBurstNpcHandlerVariant, &tmpl, 4, 15);
        D_main_bss_80130BE0.b20 = 1;
        D_main_bss_80130BE0.w4 = 0;
        D_main_bss_80130BE0.wC = 0;
        D_main_bss_80130BE0.w10 = 0;
        D_main_bss_80130BE0.w14 = 0;
        D_main_bss_80130BE0.f1C = 1.0f;
        D_main_bss_80130BE0.f0 = 113.0f;
        D_main_bss_80130BE0.f8 = 115.0f;
        D_main_bss_80130BE0.f18 = 128.0f;
        /* struct view: the in_struct load depends on the stores above, so it stays last as in the target */
        assignTargetInl(id, ((struct { u16 v; } *)&D_main_bss_80137E72)->v, NULL, 0.0f);
    }
}
#endif


void freeNpcBurstSpawnerTables(void) {
    rs_free(D_main_bss_80130BD0);
    rs_free(D_main_bss_80130C08);
    rs_free(D_main_bss_80130C04);
}

void initNpcContextFromTransform(NpcCtxInit *self, u8 *tf, s32 unused) {
    /* Matching artifact: the constants need named locals, loaded together before the stores. */
    f32 c10;
    f32 c2;
    f32 c1;
    f32 c07;
    f32 c5;
    f32 zero;
    s32 pal;

    if (tf != NULL) {
        self->v4 = *(NpcV3w *)tf;
        *(NpcV3w *)&self->w20 = *(NpcV3w *)(tf + 0xC);
        vec3Cross((f32 *)&self->f2C, (f32 *)(tf + 0xC), (f32 *)(tf + 0x18));
    } else {
        f32 one = 1.0f;

        self->w20 = 0;
        self->w24 = 0;
        self->w30 = 0;
        self->w34 = 0;
        self->f28 = one;
        self->f2C = one;
    }
    pal = (s32)D_main_bss_80130C08;
    zero = 0.0f;
    c10 = 10.0f;
    c2 = 2.0f;
    c1 = 1.0f;
    c07 = 0.7f;
    c5 = 5.0f;
    self->h70 = 0xC;
    self->h3E = 0;
    self->h3C = 0;
    self->w68 = 0;
    self->b6C = 0;
    self->b6D = 0;
    self->h72 = 0;
    self->h74 = 0;
    self->h7C = 1;
    self->w78 = 0;
    self->f18 = zero;
    self->f14 = zero;
    self->f10 = zero;
    self->f1C = zero;
    self->f38 = zero;
    self->f40 = c10;
    self->f44 = zero;
    self->f48 = zero;
    self->f4C = c2;
    self->f50 = zero;
    self->f54 = zero;
    self->f58 = c1;
    self->f5C = c07;
    self->w64 = pal;
    self->f0 = c5;
}

u16 spawnRandomBurstNpcVariantWrapper(void *arg0) {
    return spawnNpcOfType(randomBurstNpcHandlerVariant, arg0, 4, 15);
}

void destroyNpcSlotByIndexU16(u16 arg0) {
    destroyNpcSlotByIndex(arg0);
}

struct UnkChildAttachCtx {
    u8 pad000[0x134];
    void *children[3];
};

void attachChildNpcByIndex(u16 arg0, void *arg1) {
    struct UnkChildAttachCtx *ctx = NULL;
    s32 i;

    if (arg0 != 0xFFFF) {
        slotDispatcherIter(arg0, 0x1000, (UNIDENTIFIED_TYPE *)&ctx);
        if (ctx != NULL) {
            for (i = 0; i < 2; i++) {
                if (ctx->children[i] == NULL) {
                    ctx->children[i] = arg1;
                    ctx->children[i + 1] = NULL;
                    return;
                }
            }
        }
    }
}

void assignNpcTargetAndPosition(u16 arg0, u16 arg1, struct UnkTargetVec3Words *arg2, f32 arg3) {
    struct UnkNpcTargetCtx *ctx = NULL;

    if (arg0 != 0xFFFF && arg1 != 0xFFFF) {
        slotDispatcherIter(arg0, 0x1000, (UNIDENTIFIED_TYPE *)&ctx);
        if (ctx != NULL) {
            if (ctx->unk140 == 0xFFFF) {
                ctx->unk140 = findFreeNpcSlotByKey(arg0, arg1);
            }
            if (arg2 != NULL) {
                ctx->unk144 = *arg2;
            }
            ctx->unk15C = arg3;
        }
    }
}

struct UnkNpcVec3Words {
    s32 v[3];
};

struct UnkNpcForwardCtx {
    u8 pad0[4];
    struct UnkNpcVec3Words unk4;
};

void setNpcForwardVectorByIndex(u16 arg0, Vec3f arg1) {
    struct UnkNpcForwardCtx *ctx = NULL;

    if (arg0 != 0xFFFF) {
        slotDispatcherIter(arg0, 0x1000, (UNIDENTIFIED_TYPE *)&ctx);
        if (ctx != NULL) {
            ctx->unk4 = *(struct UnkNpcVec3Words *)arg1;
        }
    }
}

void *resolveNpcContextByIndex(u16 arg0) {
    void *ctx = NULL;

    if (arg0 != 0xFFFF) {
        slotDispatcherIter(arg0, 0x1000, (UNIDENTIFIED_TYPE *)&ctx);
        if (ctx != NULL) {
            return ctx;
        }
    }
    return NULL;
}

INCLUDE_ASM("asm/nonmatchings/main/40F10", fake_func_80041EEC);

/* Garbage words in the alignment padding after the last literal. */
const u32 D_main_8003A4C8[2] = { 0x00220821, 0x8C30A770 };
