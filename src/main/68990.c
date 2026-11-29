#include "common.h"
#include "PR/ultratypes.h"

typedef struct {
    u16 *grid;
    u8 *cells;
    u8 pad8[8];
    f32 heightScale;
    u8 pad14[4];
    f32 baseHeight;
    u8 pad1C[4];
    f32 x0;
    f32 x1;
    u8 pad28[4];
    f32 z0;
    f32 z1;
    u8 pad34[4];
    u16 stride;
    u16 rows;
} TerrainGridInfo;

typedef struct {
    u16 texIndex;
    u8 flags;
    s8 minHeight;
    s8 maxHeight;
    s8 h[5][5];
} HmpTile;

typedef struct {
    f32 x;
    f32 y;
    f32 z;
} TerrainNormal;

extern TerrainGridInfo D_main_bss_80136DC0;
extern f32 D_main_bss_80136DD8;
extern u16 D_main_bss_80136DF8;
extern u16 D_main_bss_80136DFA;
extern s32 D_main_bss_801375C0;

f32 sampleHmpTileHeightBicubic(f32 x0, f32 y0, f32 z0, f32 dx, f32 dy, f32 dz, HmpTile *tile);

static inline f32 sqrtfAsm(f32 x) { f32 r; __asm__ volatile("sqrt.s %0,%1" : "=f"(r) : "f"(x)); return r; }

f32 wrapAngleToCyclicRange(f32 x, f32 z, void *unused, f32 *out) {
    s32 ix;
    s32 iz;
    s32 tx;
    s32 tz;
    s32 fx;
    s32 fz;
    f32 u;
    f32 v;
    f32 scale;
    f32 h;
    HmpTile *cell;
    s32 h0;

    u = x - D_main_bss_80136DC0.x0;
    if (u < 0.0f) {
        u = (u - 2.0f * (f32)(s32)(u * 0.5f)) + 2.0f;
    } else if (D_main_bss_80136DC0.x1 <= u) {
        u -= 2.0f * (f32)(s32)(u * 0.5f);
    }
    u = 2.0f * u;
    ix = u;
    u -= ix;
    fx = ix / 4;
    tx = fx;
    fx = ix - tx * 4;
    ix = tx;
    v = z - D_main_bss_80136DC0.z0;
    if (v < 0.0f) {
        v = (v - 2.0f * (f32)(s32)(v * 0.5f)) + 2.0f;
    } else if (D_main_bss_80136DC0.z1 <= v) {
        v -= 2.0f * (f32)(s32)(v * 0.5f);
    }
    v = 2.0f * v;
    iz = v;
    v -= iz;
    fz = iz / 4;
    tz = fz;
    fz = iz - tz * 4;
    iz = tz;
    if (ix < 0 || ix >= D_main_bss_80136DC0.stride || iz < 0 || iz >= D_main_bss_80136DC0.rows) {
        if (out != NULL) {
            out[0] = x;
            out[1] = 0.0f;
            out[2] = z;
            out[3] = 0.0f;
            out[5] = 0.0f;
            out[4] = 1.0f;
        }
        return 0.0f;
    }
    scale = D_main_bss_80136DC0.heightScale * 0.00390625f;
    cell = (HmpTile *)(D_main_bss_80136DC0.cells + (D_main_bss_80136DC0.grid[ix + iz * D_main_bss_80136DC0.stride] & 0x1FFF) * 0x1E);
    if (u - v >= 0.0f) {
        h0 = cell->h[fz][fx + 1];
        ix = cell->h[fz][fx] - h0;
        iz = cell->h[fz + 1][fx + 1] - h0;
        h = (1.0f - u) * (f32)ix;
        h += v * (f32)iz;
        h += (f32)h0;
        if (out != NULL) {
            out[3] = (f32)ix * scale;
            out[4] = 1.0f;
            out[5] = (f32)-iz * scale;
        }
    } else {
        h0 = cell->h[fz + 1][fx];
        ix = cell->h[fz + 1][fx + 1] - h0;
        iz = cell->h[fz][fx] - h0;
        h = u * (f32)ix;
        h += (1.0f - v) * (f32)iz;
        h += (f32)h0;
        if (out != NULL) {
            out[3] = (f32)-ix * scale;
            out[4] = 1.0f;
            out[5] = (f32)iz * scale;
        }
    }
    h *= scale;
    h += D_main_bss_80136DD8;
    if (out != NULL) {
        scale = sqrtfAsm(out[3] * out[3] + 1.0f + out[5] * out[5]);
        out[3] /= scale;
        out[0] = x;
        out[1] = h;
        out[2] = z;
        out[4] /= scale;
        out[5] /= scale;
    }
    return h;
}

INCLUDE_ASM("asm/nonmatchings/main/68990", sampleTerrainSurfaceAtWorldXz);

#if 0
// NON_MATCHING: score 5 - only the reload of z (sp+0x7C) is placed later than in the target, in the out-of-range block and before the final out[0..2] stores; tried several store orders and a permuter run
f32 sampleTerrainSurfaceAtWorldXz(f32 x, f32 z, void *unused, f32 *out) {
    s8 n[4][4];
    TerrainNormal nrm[3];
    s32 ix;
    s32 iz;
    s32 tx;
    s32 tz;
    s32 fx;
    s32 fz;
    f32 u;
    f32 v;
    f32 s;
    f32 s2;
    f32 scale;
    f32 h;
    f32 len;
    f32 dx;
    f32 dz;
    f32 w;
    HmpTile *cell;
    HmpTile *nb;
    s32 h0;

    s = 256.0f / D_main_bss_80136DC0.heightScale;
    u = x - D_main_bss_80136DC0.x0;
    if (u < 0.0f) {
        u = (u - 2.0f * (f32)(s32)(u * 0.5f)) + 2.0f;
    } else if (D_main_bss_80136DC0.x1 <= u) {
        u -= 2.0f * (f32)(s32)(u * 0.5f);
    }
    u = 2.0f * u;
    ix = u;
    u -= ix;
    fx = ix / 4;
    tx = fx;
    fx = ix - tx * 4;
    ix = tx;
    v = z - D_main_bss_80136DC0.z0;
    if (v < 0.0f) {
        v = (v - 2.0f * (f32)(s32)(v * 0.5f)) + 2.0f;
    } else if (D_main_bss_80136DC0.z1 <= v) {
        v -= 2.0f * (f32)(s32)(v * 0.5f);
    }
    v = 2.0f * v;
    iz = v;
    v -= iz;
    fz = iz / 4;
    tz = fz;
    fz = iz - tz * 4;
    iz = tz;
    if (ix < 0 || ix >= D_main_bss_80136DC0.stride || iz < 0 || iz >= D_main_bss_80136DC0.rows) {
        if (out != NULL) {
            out[2] = z;
            out[0] = x;
            out[1] = 0.0f;
            out[3] = 0.0f;
            out[5] = 0.0f;
            out[4] = 1.0f;
        }
        return 0.0f;
    }
    cell = (HmpTile *)(D_main_bss_80136DC0.cells + (D_main_bss_80136DC0.grid[ix + iz * D_main_bss_80136DC0.stride] & 0x1FFF) * 0x1E);
    n[1][1] = cell->h[fz][fx];
    n[1][2] = cell->h[fz][fx + 1];
    n[2][1] = cell->h[fz + 1][fx];
    n[2][2] = cell->h[fz + 1][fx + 1];
    scale = D_main_bss_80136DC0.heightScale * 0.00390625f;
    if (fx == 0) {
        if (ix > 0) {
            nb = (HmpTile *)(D_main_bss_80136DC0.cells + (D_main_bss_80136DC0.grid[ix - 1 + iz * D_main_bss_80136DC0.stride] & 0x1FFF) * 0x1E);
        } else {
            nb = cell;
        }
        n[1][0] = nb->h[fz][2];
        n[2][0] = nb->h[fz + 1][2];
    } else {
        n[1][0] = cell->h[fz][fx - 1];
        n[2][0] = cell->h[fz + 1][fx - 1];
    }
    if (fx == 3) {
        if (ix < D_main_bss_80136DC0.stride - 1) {
            nb = (HmpTile *)(D_main_bss_80136DC0.cells + (D_main_bss_80136DC0.grid[ix + 1 + iz * D_main_bss_80136DC0.stride] & 0x1FFF) * 0x1E);
        } else {
            nb = cell;
        }
        n[1][3] = nb->h[fz][1];
        n[2][3] = nb->h[fz + 1][1];
    } else {
        n[1][3] = cell->h[fz][fx + 2];
        n[2][3] = cell->h[fz + 1][fx + 2];
    }
    if (fz == 0) {
        if (iz > 0) {
            nb = (HmpTile *)(D_main_bss_80136DC0.cells + (D_main_bss_80136DC0.grid[ix + (iz - 1) * D_main_bss_80136DC0.stride] & 0x1FFF) * 0x1E);
        } else {
            nb = cell;
        }
        n[0][1] = nb->h[2][fx];
        n[0][2] = nb->h[2][fx + 1];
    } else {
        n[0][1] = cell->h[fz - 1][fx];
        n[0][2] = cell->h[fz - 1][fx + 1];
    }
    if (fz == 3) {
        if (iz < D_main_bss_80136DC0.rows - 1) {
            nb = (HmpTile *)(D_main_bss_80136DC0.cells + (D_main_bss_80136DC0.grid[ix + (iz + 1) * D_main_bss_80136DC0.stride] & 0x1FFF) * 0x1E);
        } else {
            nb = cell;
        }
        n[3][1] = nb->h[1][fx];
        n[3][2] = nb->h[1][fx + 1];
    } else {
        n[3][1] = cell->h[fz + 2][fx];
        n[3][2] = cell->h[fz + 2][fx + 1];
    }
    dx = n[1][0] - n[1][2];
    dz = n[0][1] - n[2][1];
    len = sqrtfAsm(dx * dx + s * s + dz * dz);
    nrm[1].x = dx / len;
    nrm[1].y = s / len;
    nrm[1].z = dz / len;
    dx = n[2][1] - n[2][3];
    dz = n[1][2] - n[3][2];
    len = sqrtfAsm(dx * dx + s * s + dz * dz);
    nrm[2].x = dx / len;
    nrm[2].y = s / len;
    nrm[2].z = dz / len;
    if (u - v >= 0.0f) {
        ix = n[1][1] - n[1][2];
        iz = n[2][2] - n[1][2];
        w = 1.0f - u;
        h = w * (f32)ix;
        h += v * (f32)iz;
        h += (f32)n[1][2];
        if (out != NULL) {
            dx = n[1][1] - n[1][3];
            dz = n[0][2] - n[2][2];
            len = sqrtfAsm(dx * dx + s * s + dz * dz);
            nrm[0].x = dx / len;
            nrm[0].y = s / len;
            nrm[0].z = dz / len;
            out[3] = nrm[0].x + (nrm[1].x - nrm[0].x) * w + (nrm[2].x - nrm[0].x) * v;
            out[4] = nrm[0].y + (nrm[1].y - nrm[0].y) * w + (nrm[2].y - nrm[0].y) * v;
            out[5] = nrm[0].z + (nrm[1].z - nrm[0].z) * w + (nrm[2].z - nrm[0].z) * v;
            len = 1.0f / sqrtfAsm(out[3] * out[3] + out[4] * out[4] + out[5] * out[5]);
            out[3] *= len;
            out[4] *= len;
            out[5] *= len;
        }
    } else {
        ix = n[2][2] - n[2][1];
        iz = n[1][1] - n[2][1];
        w = 1.0f - v;
        h = u * (f32)ix;
        h += w * (f32)iz;
        h += (f32)n[2][1];
        if (out != NULL) {
            dx = n[2][0] - n[2][2];
            dz = n[1][1] - n[3][1];
            len = sqrtfAsm(dx * dx + s * s + dz * dz);
            nrm[0].x = dx / len;
            nrm[0].y = s / len;
            nrm[0].z = dz / len;
            out[3] = nrm[0].x + (nrm[2].x - nrm[0].x) * u + (nrm[1].x - nrm[0].x) * w;
            out[4] = nrm[0].y + (nrm[2].y - nrm[0].y) * u + (nrm[1].y - nrm[0].y) * w;
            out[5] = nrm[0].z + (nrm[2].z - nrm[0].z) * u + (nrm[1].z - nrm[0].z) * w;
            len = 1.0f / sqrtfAsm(out[3] * out[3] + out[4] * out[4] + out[5] * out[5]);
            out[3] *= len;
            out[4] *= len;
            out[5] *= len;
        }
    }
    h *= scale;
    h += D_main_bss_80136DD8;
    if (out != NULL) {
        out[0] = x;
        out[1] = h;
        out[2] = z;
    }
    return h;
}
#endif

INCLUDE_ASM("asm/nonmatchings/main/68990", sampleHmpTileHeightBicubic);

#if 0
// NON_MATCHING: score 130 - target keeps 4 separate index givs (5j, 5j+1, 5j+5, 5j+6) where this folds them into one base with offsets, and spills (j+1)-z0; tried 2D/flat indexing, int/float edges, statement orders
f32 sampleHmpTileHeightBicubic(f32 x0, f32 y0, f32 z0, f32 dx, f32 dy, f32 dz, HmpTile *tile) {
    s32 i;
    s32 j;
    s32 c;
    f32 e1;
    f32 e2;
    f32 num;
    f32 den;
    f32 t;
    f32 best;

    if (x0 + dx < -0.001f) {
        x0 += 4.0f;
    }
    if (z0 + dz < -0.001f) {
        z0 += 4.0f;
    }
    best = 1.0f;
    for (j = 0; j < 4; j++) {
        for (i = 0; i < 4; i++) {
            c = ((s8 *)tile->h)[(j + 1) * 5 + i + 1];
            e1 = ((s8 *)tile->h)[j * 5 + i + 1] - c;
            e2 = ((s8 *)tile->h)[(j + 1) * 5 + i] - c;
            num = (((f32)i + 1.0f) - x0) * e2 + ((f32)c - y0) + (((f32)j + 1.0f) - z0) * e1;
            den = e2 * dx + dy + e1 * dz;
            if (num >= 0.0f && num < den) {
                t = num / den;
                if (t < best && (s32)(x0 + dx * t) == i && (s32)(z0 + dz * t) == j) {
                    best = t;
                }
            }
            c = ((s8 *)tile->h)[j * 5 + i];
            e1 = c - ((s8 *)tile->h)[j * 5 + i + 1];
            e2 = c - ((s8 *)tile->h)[(j + 1) * 5 + i];
            num = ((f32)i - x0) * e1 + ((f32)c - y0) + ((f32)j - z0) * e2;
            den = e1 * dx + dy + e2 * dz;
            if (num >= 0.0f && num < den) {
                t = num / den;
                if (t < best && (s32)(x0 + dx * t) == i && (s32)(z0 + dz * t) == j) {
                    best = t;
                }
            }
        }
    }
    return best;
}
#endif

INCLUDE_ASM("asm/nonmatchings/main/68990", sampleTerrainAtNpcPosition);

#if 0
// NON_MATCHING: score 393 - complete; fp regalloc (t/zero swapped), block layout of the hit tails, and one lw 0x6DC0 that has no %lo reloc in the target (reloc_addrs fix needed)
s32 sampleTerrainAtNpcPosition(f32 *pos, f32 *dir, void *arg2, f32 *out) {
    f32 py;
    f32 dx;
    f32 dy;
    f32 px;
    f32 pz;
    f32 dz;
    f32 t;
    f32 sx;
    f32 sz;
    f32 tx;
    f32 tz;
    f32 r1;
    f32 r2;
    f32 r3;
    f32 fx1;
    f32 fx2;
    f32 fx3;
    f32 fz1;
    f32 fz2;
    f32 fz3;
    f32 a;
    f32 b;
    u16 *p;
    s32 outside;
    s32 k;
    HmpTile *cell;

    t = 0.0f;
    px = (pos[0] - D_main_bss_80136DC0.x0) * 0.5f;
    if (px == 0.0f) {
        px = 0.1f;
    }
    pz = (pos[2] - D_main_bss_80136DC0.z0) * 0.5f;
    if (pz == 0.0f) {
        pz = 0.1f;
    }
    dx = dir[0] * 0.5f;
    dz = dir[2] * 0.5f;
    dy = dir[1] / D_main_bss_80136DC0.heightScale * 256.0f;
    py = (pos[1] - D_main_bss_80136DC0.baseHeight) / D_main_bss_80136DC0.heightScale * 256.0f;
    outside = 0;
    if (px < 0.0f) {
        p = D_main_bss_80136DC0.grid;
        outside = 1;
    } else if ((f32)D_main_bss_80136DC0.stride <= px) {
        outside = 1;
        p = &D_main_bss_80136DC0.grid[D_main_bss_80136DC0.stride - 1];
    } else if (dx < 0.0f && px - (f32)(s32)px == 0.0f) {
        p = &D_main_bss_80136DC0.grid[(s32)px - 1];
    } else {
        p = &D_main_bss_80136DC0.grid[(s32)px];
    }
    if ((f32)D_main_bss_80136DC0.rows <= pz) {
        outside = 1;
        p += D_main_bss_80136DC0.stride * (D_main_bss_80136DC0.rows - 1);
    } else if (pz < 0.0f) {
        outside = 1;
    } else if (dz < 0.0f && pz - (f32)(s32)pz == 0.0f) {
        p += D_main_bss_80136DC0.stride * ((s32)pz - 1);
    } else {
        p += D_main_bss_80136DF8 * (s32)pz;
    }
    if ((f32)D_main_bss_80136DF8 <= px + dx || px + dx < 0.0f) {
        outside = 1;
    }
    if ((f32)D_main_bss_80136DFA <= pz + dz || pz + dz < 0.0f) {
        outside = 1;
    }
    for (;;) {
        if (px < 0.0f) {
            if (dx < 0.0f) {
                sx = -1.0f - (px - (f32)(s32)px);
            } else {
                sx = (1.0f - (f32)(s32)px) - px;
            }
        } else {
            if (dx < 0.0f) {
                k = (s32)px;
            } else {
                k = (s32)px + 1;
            }
            sx = (f32)k - px;
            if (sx == 0.0f) {
                sx = -1.0f;
            }
        }
        if (pz < 0.0f) {
            if (dz < 0.0f) {
                sz = -1.0f - (pz - (f32)(s32)pz);
            } else {
                sz = (1.0f - (f32)(s32)pz) - pz;
            }
        } else {
            if (dz < 0.0f) {
                k = (s32)pz;
            } else {
                k = (s32)pz + 1;
            }
            sz = (f32)k - pz;
            if (sz == 0.0f) {
                sz = -1.0f;
            }
        }
        tx = 1.0f;
        if (dx != 0.0f) {
            tx = sx / dx;
        }
        tz = 1.0f;
        if (dz != 0.0f) {
            tz = sz / dz;
        }
        if (tx >= 1.0 && tz >= 1.0f) {
            if (dx == 0.0f && dz == 0.0f) {
                break;
            }
            cell = (HmpTile *)(D_main_bss_80136DC0.cells + (*p & 0x1FFF) * 0x1E);
            if (cell->minHeight < py || cell->minHeight < py + dy) {
                if (px < 0.0f) {
                    fx1 = ((px + 1.0f) - (f32)(s32)px) * 4.0f;
                } else {
                    fx1 = (px - (f32)(s32)px) * 4.0f;
                }
                if (pz < 0.0f) {
                    fz1 = ((pz + 1.0f) - (f32)(s32)pz) * 4.0f;
                } else {
                    fz1 = (pz - (f32)(s32)pz) * 4.0f;
                }
                r1 = sampleHmpTileHeightBicubic(fx1, py, fz1, dx * 4.0f, dy, dz * 4.0f, cell);
                if (!(r1 >= 1.0f)) {
                    t += r1 - r1 * t;
                    break;
                }
            }
            t = 1.0f;
            break;
        } else if (tx < tz) {
            cell = (HmpTile *)(D_main_bss_80136DC0.cells + (*p & 0x1FFF) * 0x1E);
            if (cell->minHeight < py || cell->minHeight < py + dy * tx) {
                if (px < 0.0f) {
                    fx2 = ((px + 1.0f) - (f32)(s32)px) * 4.0f;
                } else {
                    fx2 = (px - (f32)(s32)px) * 4.0f;
                }
                if (pz < 0.0f) {
                    fz2 = ((pz + 1.0f) - (f32)(s32)pz) * 4.0f;
                } else {
                    fz2 = (pz - (f32)(s32)pz) * 4.0f;
                }
                r2 = sampleHmpTileHeightBicubic(fx2, py, fz2, sx * 4.0f, dy * tx, dz * tx * 4.0f, cell);
                if (r2 < 1.0f) {
                    t += tx * r2 * (1.0f - t);
                    break;
                }
            }
            a = dz * tx;
            b = dy * tx;
            t += tx * (1.0f - t);
            px += sx;
            dx -= sx;
            pz += a;
            py += b;
            dy -= b;
            dz -= a;
            if (!outside || ((k = (s32)px) > 0 && k < D_main_bss_80136DC0.stride)) {
                if (dx >= 0.0f) {
                    p++;
                } else {
                    p--;
                }
            }
        } else {
            cell = (HmpTile *)(D_main_bss_80136DC0.cells + (*p & 0x1FFF) * 0x1E);
            if (cell->minHeight < py || cell->minHeight < py + dy * tz) {
                if (px < 0.0f) {
                    fx3 = ((px + 1.0f) - (f32)(s32)px) * 4.0f;
                } else {
                    fx3 = (px - (f32)(s32)px) * 4.0f;
                }
                if (pz < 0.0f) {
                    fz3 = ((pz + 1.0f) - (f32)(s32)pz) * 4.0f;
                } else {
                    fz3 = (pz - (f32)(s32)pz) * 4.0f;
                }
                r3 = sampleHmpTileHeightBicubic(fx3, py, fz3, dx * tz * 4.0f, dy * tz, sz * 4.0f, cell);
                if (r3 < 1.0f) {
                    t += tz * r3 * (1.0f - t);
                    break;
                }
            }
            a = dx * tz;
            b = dy * tz;
            t += tz * (1.0f - t);
            pz += sz;
            dz -= sz;
            px += a;
            dx -= a;
            py += b;
            dy -= b;
            if (!outside || ((k = (s32)pz) > 0 && k < D_main_bss_80136DC0.rows)) {
                if (dz >= 0.0f) {
                    p += D_main_bss_80136DC0.stride;
                } else {
                    p -= D_main_bss_80136DC0.stride;
                }
            }
        }
    }
    if (t < 1.0f) {
        if (out != NULL) {
            wrapAngleToCyclicRange(pos[0] + dir[0] * t, pos[2] + dir[2] * t, arg2, out);
            out[6] = t;
            out[7] = sqrtfAsm(dir[0] * dir[0] + dir[1] * dir[1] + dir[2] * dir[2]) * t;
        }
        return 1;
    }
    return 0;
}
#endif

s32 isTerrainCellBlockedAtWorldXz(f32 x, f32 z, void *unused) {
    s32 ix;
    s32 iz;
    s32 tx;
    s32 tz;
    s32 fx;
    s32 fz;
    u8 *cell;
    u8 flags;

    x -= D_main_bss_80136DC0.x0;
    if (x < 0.0f) {
        x = (x - 2.0f * (f32)(s32)(x * 0.5f)) + 2.0f;
    } else if (D_main_bss_80136DC0.x1 <= x) {
        x -= 2.0f * (f32)(s32)(x * 0.5f);
    }
    x = 2.0f * x;
    ix = x;
    /* the roundabout split into ix / 4 and the remainder is needed to match */
    fx = ix / 4;
    tx = fx;
    fx = ix - tx * 4;
    ix = tx;
    z -= D_main_bss_80136DC0.z0;
    if (z < 0.0f) {
        z = (z - 2.0f * (f32)(s32)(z * 0.5f)) + 2.0f;
    } else if (D_main_bss_80136DC0.z1 <= z) {
        z -= 2.0f * (f32)(s32)(z * 0.5f);
    }
    z = 2.0f * z;
    iz = z;
    fz = iz / 4;
    tz = fz;
    fz = iz - tz * 4;
    cell = D_main_bss_80136DC0.cells + (D_main_bss_80136DC0.grid[ix + tz * D_main_bss_80136DC0.stride] & 0x1FFF) * 0x1E;
    flags = cell[2];
    if ((flags & 8) || ((flags & 0x10) && (((s8 *)(cell + (fx + ((fz << 2) + fz))))[5] >= D_main_bss_801375C0))) {
        return 1;
    }
    return 0;
}

INCLUDE_ASM("asm/nonmatchings/main/68990", fake_func_80069AEC);

const u32 D_main_8003C8C8[2] = { 0x46003006, 0x46000007 };
