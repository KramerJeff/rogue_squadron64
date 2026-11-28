#include "common.h"

#include "hmp.h"
#include "levels.h"

#include "main/192E0.h"
#include "main/1D000.h"
#include "main/42AF0.h"

extern f32 D_main_bss_80130C50;
extern f32 D_main_bss_80130C54;
extern f32 D_main_bss_80130C58;
extern s16 D_main_bss_80130C70[0x50];
extern s16 D_main_bss_80130D10[0x50];
extern s8  D_main_bss_80130DB0[0x40][0x40];
extern s8  D_main_bss_80131DB0[0x40][0x40];
extern struct hmp_context D_main_bss_80136DC0;
extern u16 D_main_bss_80136FC0;
extern struct hmp_header *hmpFile;
extern u16 D_main_bss_80136FC8;
extern struct hmp_related_linked_list *gDoublyLinkedNodePool12;

void allocAndInitDoublyLinkedNodePool12(s32 arg0) {
    u16 why;
    s32 var_v1;

    gDoublyLinkedNodePool12 = rs_malloc(arg0 * sizeof(struct hmp_related_linked_list), 0U);
    for (var_v1 = 0; var_v1 < arg0; var_v1++) {
        gDoublyLinkedNodePool12[var_v1].prev = var_v1 - 1;
        gDoublyLinkedNodePool12[var_v1].next = var_v1 + 1;
        gDoublyLinkedNodePool12[var_v1].ukn08 = 0;
    }
    why = 0xFFFF;
    D_main_bss_80136FC8 = why;
    D_main_bss_80136FC0 = 0;
    gDoublyLinkedNodePool12[arg0 - 1].next = why;
    gDoublyLinkedNodePool12[0].prev = why;
}

s32 rasterizeEdgeXSpansAscending(Vec3f arg0, Vec3f arg1, s32 arg2) {
    f32 temp_ft0;
    s32 var_a3;
    s32 why2;
    f32 z0, z1;

    z1 = arg1[2];
    z0 = arg0[2];
    if (z1 > z0) {
        temp_ft0 = (arg1[0] - arg0[0]) / (z1 - z0);
        var_a3 = z0;
        why2 = z1;
        if (temp_ft0 < 0.0f) {
            for (; var_a3 < why2; var_a3++) {
                D_main_bss_80130C70[arg2++] = arg0[0] + ((var_a3 + 1) - arg0[2]) * temp_ft0;
            }
            D_main_bss_80130C70[arg2] = arg1[0];
        } else {
            if ((arg2 == 0) || (arg0[0] < D_main_bss_80130C70[arg2])) {
                D_main_bss_80130C70[arg2] = arg0[0];
            }
            for (var_a3++; var_a3 <= why2; var_a3++) {
                D_main_bss_80130C70[++arg2] = arg0[0] + (var_a3 - arg0[2]) * temp_ft0;
            }
        }
    }
    return arg2;
}

s32 rasterizeEdgeXSpansDescending(Vec3f arg0, Vec3f arg1, s32 arg2) {
    f32 temp_ft0;
    s32 var_a3;
    s32 why2;
    f32 z0, z1;

    z1 = arg1[2];
    z0 = arg0[2];
    if (z1 > z0) {
        temp_ft0 = (arg1[0] - arg0[0]) / (z1 - z0);
        var_a3 = z0;
        why2 = z1;
        if (temp_ft0 < 0.0f) {
            if ((arg2 == 0) || (arg0[0] > D_main_bss_80130D10[arg2])) {
                D_main_bss_80130D10[arg2] = arg0[0];
            }
            for (var_a3++; var_a3 <= why2; var_a3++) {
                D_main_bss_80130D10[++arg2] = arg0[0] + (var_a3 - arg0[2]) * temp_ft0;
            }
        } else {
            for (; var_a3 < why2; var_a3++) {
                D_main_bss_80130D10[arg2++] = arg0[0] + ((var_a3 + 1) - arg0[2]) * temp_ft0;
            }
            D_main_bss_80130D10[arg2] = arg1[0];
        }
    }
    return arg2;
}

INCLUDE_ASM("asm/nonmatchings/main/42AF0", scanConvertTriangleToSpanTable);

#if 0
// NON_MATCHING: score 68 - FPU regalloc in the span loops (v in $f2 not $f4, n[1] not reloaded for the 3rd div) and swap-loop load order
void scanConvertTriangleToSpanTable(Vec3f arg0, Vec3f arg1, Vec3f arg2, f32 arg3) {
    Vec3f e1;
    Vec3f e2;
    Vec3f n;
    f32 *t;
    f32 d;
    f32 v;
    f32 r;
    s32 count;
    s32 y;
    s32 x;
    s32 end;
    s32 start;
    s16 *lo;
    s16 *hi;
    s32 lim;

    while (arg1[2] < arg0[2] || arg2[2] < arg0[2]) {
        t = arg0;
        arg0 = arg1;
        arg1 = arg2;
        arg2 = t;
    }
    e1[0] = arg1[0] - arg0[0];
    e1[1] = arg1[1] - arg0[1];
    e1[2] = arg1[2] - arg0[2];
    e2[0] = arg2[0] - arg0[0];
    e2[1] = arg2[1] - arg0[1];
    e2[2] = arg2[2] - arg0[2];
    vec3Cross(n, e1, e2);
    normalize_vector(n);
    if (n[1] < 0.2 && n[1] > -0.2) {
        d = (e1[2] * e2[0]) - (e1[0] * e2[2]);
        if (d < 0.0f) {
            d = -d;
        }
        if (d < 10.0f && d > -10.0f) {
            return;
        }
    }
    d = (-arg0[0] * n[0]) + (-arg0[1] * n[1]) + (-arg0[2] * n[2]);
    if (arg1[2] > arg2[2]) {
        if (((arg1[0] - arg0[0]) / (arg1[2] - arg0[2])) - ((arg2[0] - arg0[0]) / (arg2[2] - arg0[2])) < 0.0f) {
            count = rasterizeEdgeXSpansAscending(arg0, arg1, 0);
            rasterizeEdgeXSpansDescending(arg2, arg1, rasterizeEdgeXSpansDescending(arg0, arg2, 0));
        } else {
            count = rasterizeEdgeXSpansAscending(arg2, arg1, rasterizeEdgeXSpansAscending(arg0, arg2, 0));
            rasterizeEdgeXSpansDescending(arg0, arg1, 0);
        }
    } else if (((arg2[0] - arg0[0]) / (arg2[2] - arg0[2])) - ((arg1[0] - arg0[0]) / (arg1[2] - arg0[2])) < 0.0f) {
        count = rasterizeEdgeXSpansAscending(arg0, arg2, 0);
        rasterizeEdgeXSpansDescending(arg1, arg2, rasterizeEdgeXSpansDescending(arg0, arg1, 0));
    } else {
        count = rasterizeEdgeXSpansAscending(arg1, arg2, rasterizeEdgeXSpansAscending(arg0, arg1, 0));
        rasterizeEdgeXSpansDescending(arg0, arg2, 0);
    }
    start = arg0[2];
    end = start + count;
    if (n[1] > 0.0f) {
        for (y = start, hi = D_main_bss_80130D10, lo = D_main_bss_80130C70; y <= end; y++, hi++, lo++) {
            for (x = *lo, lim = *hi; x <= lim; x++) {
                v = -d / n[1];
                v -= (n[0] * (n[0] > 0.0f ? x + 1 : x)) / n[1];
                v -= (n[2] * (n[2] > 0.0f ? y + 1 : y)) / n[1];
                v = (s32) (v * arg3);
                if (v > 127.0f) {
                    r = 127.0f;
                } else {
                    r = v;
                    if (r < -128.0f) {
                        r = -128.0f;
                    }
                }
                D_main_bss_80131DB0[y][x] = r;
            }
        }
    } else {
        for (y = start, hi = D_main_bss_80130D10, lo = D_main_bss_80130C70; y <= end; y++, hi++, lo++) {
            for (x = *lo, lim = *hi; x <= lim; x++) {
                v = -d / n[1];
                v -= (n[0] * (n[0] > 0.0f ? x + 1 : x)) / n[1];
                v -= (n[2] * (n[2] > 0.0f ? y + 1 : y)) / n[1];
                v = (s32) (v * arg3);
                if (v > 127.0f) {
                    r = 127.0f;
                } else {
                    r = v;
                    if (r < -128.0f) {
                        r = -128.0f;
                    }
                }
                D_main_bss_80130DB0[y][x] = r;
            }
        }
    }
}
#endif

extern s32 D_main_bss_80132DB0;
extern s32 D_main_bss_80132DB4;
extern s32 D_main_bss_80132DB8;
extern s32 D_main_bss_80132DBC;
extern f32 D_main_bss_80136DD0;

void binPolygonIntoTerrainGrid(Vec3f *arg0) {
    Vec3f pts[5];
    f32 *p;
    f32 scale;
    f32 minX, maxX, minZ, maxZ;
    s32 x0, z0, x1, z1;
    s32 i, j, k;
    s32 t;

    maxX = arg0[0][0];
    maxZ = arg0[0][2];
    p = arg0[1];
    scale = 512.0f / D_main_bss_80136DD0;
    minX = maxX;
    minZ = maxZ;
    do {
        if (p[0] < minX) {
            minX = p[0];
        } else if (maxX < p[0]) {
            maxX = p[0];
        }
        if (p[2] < minZ) {
            minZ = p[2];
        } else if (maxZ < p[2]) {
            maxZ = p[2];
        }
        p += 3;
    } while ((s32) p < (s32) arg0[5]);
    t = minX < 0.0f;
    x0 = (s32) minX - t;
    D_main_bss_80132DB0 = x0;
    t = maxX >= 0.0f;
    x1 = (s32) maxX + t;
    D_main_bss_80132DB4 = x1;
    t = minZ < 0.0f;
    z0 = (s32) minZ - t;
    D_main_bss_80132DB8 = z0;
    t = maxZ >= 0.0f;
    z1 = (s32) maxZ + t;
    D_main_bss_80132DBC = z1;
    for (j = 0; j < 5; j++) {
        pts[j][0] = arg0[j][0] - x0;
        pts[j][1] = arg0[j][1];
        pts[j][2] = arg0[j][2] - z0;
    }
    D_main_bss_80132DB4 -= D_main_bss_80132DB0;
    D_main_bss_80132DBC -= D_main_bss_80132DB8;
    for (i = 0; i < D_main_bss_80132DBC; i++) {
        for (k = 0; k < D_main_bss_80132DB4; k++) {
            D_main_bss_80130DB0[i][k] = D_main_bss_80131DB0[i][k] = -0x80;
        }
    }
    scanConvertTriangleToSpanTable(pts[0], pts[1], pts[2], scale);
    scanConvertTriangleToSpanTable(pts[0], pts[2], pts[3], scale);
    scanConvertTriangleToSpanTable(pts[0], pts[3], pts[4], scale);
    scanConvertTriangleToSpanTable(pts[0], pts[4], pts[1], scale);
    scanConvertTriangleToSpanTable(pts[1], pts[4], pts[3], scale);
    scanConvertTriangleToSpanTable(pts[3], pts[2], pts[1], scale);
}

struct GridFace {
    struct GridFace *prev; /* 0x00 */
    struct GridFace *next; /* 0x04 */
    s16 posX;              /* 0x08 */
    s16 posY;              /* 0x0A */
    s16 posZ;              /* 0x0C */
    s16 pad0E;
    u8 lod[5];             /* 0x10 */
    u8 pad15;
    u16 blend[5];          /* 0x16 */
};

struct GridMesh {
    u8 pad00[0x14];
    u16 flags;             /* 0x14 */
    u8 pad16[0xA];
    struct GridFace face;  /* 0x20 */
};

struct GridNode {
    struct GridNode *next; /* 0x00 */
    struct GridNode *prev; /* 0x04 */
    f32 dist;              /* 0x08 */
    s32 col;               /* 0x0C */
    s32 row;               /* 0x10 */
    struct GridMesh *mesh; /* 0x14 */
}; // size 0x18

extern struct GridNode *D_main_bss_80132DC0[][0x40];
extern f32 D_main_8009DE94[];
extern f32 D_main_8009DEB4;
extern struct {
    u8 pad00[0xC];
    u32 flags;
} gGameSettings;
void selectGridCellTileVariant(struct GridMesh *, struct GridFace *, s32, s32);
void buildGridCellMesh(struct GridMesh *);

extern void *D_main_bss_80136E1C;
extern u16 D_main_bss_80130C4C;
struct GridMesh *getGridCellValueAt(s32, s32, s32, s32);
void processGridCellByDistance(struct GridMesh *, f32);

INCLUDE_ASM("asm/nonmatchings/main/42AF0", streamTerrainGridCellsByDistance);

#if 0
// NON_MATCHING: score 241 - first draft: structure right, regalloc of the caller-saved t-regs (first/last/count/clip) and tile-pointer recompute blocks differ
struct GridNode *streamTerrainGridCellsByDistance(Vec3f *arg0, Vec3f arg1) {
    u16 *base;
    s32 wd;
    struct GridNode *last;
    struct GridNode *first;
    struct GridNode *node;
    struct GridNode *v;
    struct GridFace *face;
    struct hmp_tile *t;
    u16 *tile;
    s8 *hi;
    s8 *lo;
    s32 count;
    s32 clip;
    s32 w;
    s32 h;
    s32 x;
    s32 row;
    s32 r;
    f32 dx;
    f32 dz;
    f32 d;

    last = NULL;
    first = NULL;
    count = 0;
    clip = 0;
    w = D_main_bss_80132DB4;
    h = D_main_bss_80132DBC;
    dz = ((f32) D_main_bss_80132DB8 - arg0[0][2]) + 0.5f;
    base = D_main_bss_80136DC0.tile_indices;
    wd = D_main_bss_80136DC0.width;
    if (D_main_bss_80132DB0 < 0) {
        tile = base;
        clip = 1;
    } else if (D_main_bss_80132DB0 < wd) {
        tile = base + D_main_bss_80132DB0;
    } else {
        tile = base + wd - 1;
        clip = 1;
    }
    if (D_main_bss_80132DB8 >= D_main_bss_80136DC0.height) {
        clip = 1;
        tile += D_main_bss_80136DC0.width * (D_main_bss_80136DC0.height - 1);
    } else if (D_main_bss_80132DB8 < 0) {
        clip = 1;
    } else {
        tile += D_main_bss_80136DC0.width * D_main_bss_80132DB8;
    }
    if (D_main_bss_80132DB0 + D_main_bss_80132DB4 >= D_main_bss_80136DC0.width) {
        clip = 1;
    }
    if (D_main_bss_80132DB8 + D_main_bss_80132DBC >= D_main_bss_80136DC0.height) {
        clip = 1;
    }
    for (row = 0; row < h; row++) {
        dx = ((f32) D_main_bss_80132DB0 - arg0[0][0]) + 0.5f;
        for (x = 0; x < w; x++) {
            hi = &D_main_bss_80130DB0[row][x];
            if (*hi == -0x80 && D_main_bss_80131DB0[row][x] == *hi) {
                goto empty;
            }
            t = &D_main_bss_80136DC0.tiles[*tile & 0x1FFF];
            if (*hi < t->min_height || t->max_height < *(lo = &D_main_bss_80131DB0[row][x])) {
                D_main_bss_80131DB0[row][x] = 0x7F;
                *hi = 0x7F;
                goto empty;
            }
            node = &((struct GridNode *) D_main_bss_80136E1C)[count];
            count++;
            if (count >= D_main_bss_80130C4C) {
                break;
            }
            node->mesh = getGridCellValueAt(x + D_main_bss_80132DB0, row + D_main_bss_80132DB8, 1, count);
            if (node->mesh != NULL) {
                node->col = x;
                node->row = row;
                node->dist = (dx * dx) + (dz * dz);
                processGridCellByDistance(node->mesh, 1.0f);
            }
            if (node->mesh == NULL) {
                count--;
                *lo = 0x7E;
                *hi = 0x7E;
                goto empty;
            }
            D_main_bss_80132DC0[row][x] = node;
            face = &node->mesh->face;
            face->posX = (((f32) (x + D_main_bss_80132DB0) * 2.0f + D_main_bss_80136DC0.unk20[0]) - arg1[0]) * 512.0f * 0.5f;
            face->posY = 0;
            face->lod[0] = 0;
            face->posZ = (((f32) (row + D_main_bss_80132DB8) * 2.0f + D_main_bss_80136DC0.unk2C[0]) - arg1[2]) * 512.0f * 0.5f;
            if (last == NULL) {
                first = node;
                first->prev = NULL;
                first->next = NULL;
            } else {
                d = node->dist;
                if (last->dist < d) {
                    while ((v = last->next) != NULL && !(d <= v->dist)) {
                        last = v;
                    }
                    node->next = v;
                    if (v != NULL) {
                        v->prev = node;
                    } else {
                        first = node;
                    }
                    node->prev = last;
                    last->next = node;
                } else {
                    while ((v = last->prev) != NULL && !(v->dist <= d)) {
                        last = v;
                    }
                    node->prev = v;
                    if (v != NULL) {
                        v->next = node;
                    }
                    node->next = last;
                    last->prev = node;
                }
            }
            last = node;
            goto next;
        empty:
            D_main_bss_80132DC0[row][x] = NULL;
        next:
            if (!clip || ((x + D_main_bss_80132DB0) >= 0 && (x + D_main_bss_80132DB0) + 1 < D_main_bss_80136DC0.width)) {
                tile++;
            }
            dx += 1.0f;
        }
        if (!clip) {
            tile += D_main_bss_80136DC0.width - w;
        } else {
            if (D_main_bss_80132DB0 < 0) {
                tile = D_main_bss_80136DC0.tile_indices;
            } else if (D_main_bss_80132DB0 < D_main_bss_80136DC0.width) {
                tile = D_main_bss_80136DC0.tile_indices + D_main_bss_80132DB0;
            } else {
                tile = D_main_bss_80136DC0.tile_indices + D_main_bss_80136DC0.width - 1;
            }
            r = D_main_bss_80132DB8 + row;
            if (r + 1 >= D_main_bss_80136DC0.height) {
                tile += D_main_bss_80136DC0.width * (D_main_bss_80136DC0.height - 1);
            } else if (r >= 0) {
                tile += D_main_bss_80136DC0.width * (r + 1);
            }
        }
        dz += 1.0f;
    }
    return first;
}
#endif


INCLUDE_ASM("asm/nonmatchings/main/42AF0", buildGridCellMeshForFace);

#if 0
// NON_MATCHING: score 21 - loop 2 hoists lui of D_main_bss_80132DBC/DB4 (target reloads them), which shifts the arg0 spill reload reg t1->t3
s32 buildGridCellMeshForFace(struct GridNode *arg0, struct GridFace **arg1) {
    struct GridFace *found;
    struct GridNode *node;
    struct GridNode *stop;
    struct GridNode *g;
    struct GridFace *face;
    struct GridFace *gf;
    struct GridMesh *mesh;
    struct GridMesh *m;
    s32 lod;
    s32 cost;
    s32 flags;
    s8 level;
    f32 t;
    f32 d;
    s32 row;

    found = NULL;
    if (arg0 == NULL) {
        return (s32) found;
    }
    lod = 0;
    stop = NULL;
    while (arg0->dist < D_main_8009DE94[lod + 1]) {
        lod++;
    }
    node = arg0;
    cost = 0;
    while (1) {
        mesh = node->mesh;
        d = node->dist;
        flags = mesh->flags;
        face = &mesh->face;
        while (d < D_main_8009DE94[lod + 1]) {
            lod++;
            if (lod == 3) {
                stop = node->next;
            }
        }
        switch (lod) {
            case 0:
                cost += 1;
                level = 2;
                t = 0.0f;
                break;
            case 1:
                cost += 2;
                level = 1;
                t = (node->dist - D_main_8009DE94[2]) / (D_main_8009DE94[1] - D_main_8009DE94[2]);
                break;
            case 2:
                cost += 2;
                level = 1;
                t = 0.0f;
                break;
            case 3:
                cost += 3;
                level = 0;
                t = (node->dist - D_main_8009DE94[4]) / (D_main_8009DE94[3] - D_main_8009DE94[4]);
                break;
            default:
                cost += 3;
                level = 0;
                t = 0.0f;
                break;
        }
        if (flags & 8) {
            t = 0.0f;
            level = 1;
            if (gGameSettings.flags & 0x08000000) {
                m = node->mesh;
                ((u8 *) m)[0xB6] = 0;
                ((u8 *) m)[0xB5] = 0;
                ((u8 *) m)[0xA6] = 0;
                ((u8 *) m)[0xA4] = 0;
                ((u8 *) m)[0x66] = 0;
                ((u8 *) m)[0x64] = 0;
                ((u8 *) m)[0x56] = 0;
                ((u8 *) m)[0x55] = 0;
            }
        } else if (flags & 4) {
            level = 2;
            if (gGameSettings.flags & 0x08000000) {
                m = node->mesh;
                ((u8 *) m)[0x56] = 0xFF;
                ((u8 *) m)[0x55] = 0xFF;
                ((u8 *) m)[0x54] = 0xFF;
                m = node->mesh;
                ((u8 *) m)[0x66] = 0;
                ((u8 *) m)[0x65] = 0;
                ((u8 *) m)[0x64] = 0;
                ((u8 *) node->mesh)[0xA4] = 0xFF;
                ((u8 *) node->mesh)[0xA5] = 0xFF;
                ((u8 *) node->mesh)[0xA6] = 0;
                ((u8 *) node->mesh)[0xB4] = 0xFF;
                ((u8 *) node->mesh)[0xB5] = 0;
                ((u8 *) node->mesh)[0xB6] = 0xFF;
            }
        }
        face->lod[4] = level;
        if (level == 2) {
            face->lod[0] = face->lod[1] = face->lod[2] = face->lod[3] = level;
            face->blend[0] = face->blend[1] = face->blend[2] = face->blend[3] = face->blend[4] = 0;
        } else {
            face->lod[0] = face->lod[1] = face->lod[2] = face->lod[3] = level;
            face->blend[0] = face->blend[1] = face->blend[2] = face->blend[3] = face->blend[4] = (u32) (t * 65535.0f);
        }
        if (node->mesh->flags & 0xC0) {
            selectGridCellTileVariant(node->mesh, face, level, flags);
        }
        buildGridCellMesh(node->mesh);
        if (node->prev == NULL) {
            node->mesh->face.prev = NULL;
            break;
        }
        node->prev->mesh->face.next = &node->mesh->face;
        node->mesh->face.prev = &node->prev->mesh->face;
        if (found == NULL && node->dist < D_main_8009DEB4) {
            node->prev->mesh->face.next = NULL;
            node->mesh->face.prev = NULL;
            found = &node->prev->mesh->face;
            *arg1 = found;
        }
        node = node->prev;
    }
    for (; node != stop; node = node->next) {
        face = &node->mesh->face;
        if (face->lod[0] == 0) {
            row = node->row;
            lod = node->col;
            if ((row > 0 && (g = D_main_bss_80132DC0[row - 1][lod]) != NULL && g->mesh->face.lod[0] == 2) ||
                (row < D_main_bss_80132DBC - 1 && (g = D_main_bss_80132DC0[row + 1][lod]) != NULL && g->mesh->face.lod[0] == 2) ||
                (lod > 0 && (g = D_main_bss_80132DC0[row][lod - 1]) != NULL && g->mesh->face.lod[0] == 2) ||
                (lod < D_main_bss_80132DB4 - 1 && (g = D_main_bss_80132DC0[row][lod + 1]) != NULL && g->mesh->face.lod[0] == 2)) {
                face->lod[0] = face->lod[1] = face->lod[2] = face->lod[3] = face->lod[4] = 1;
                face->blend[0] = face->blend[1] = face->blend[2] = face->blend[3] = face->blend[4] = 0;
            }
        }
    }
    for (node = arg0; node != NULL; node = node->prev) {
        lod = node->col;
        face = &node->mesh->face;
        row = node->row;
        if (row > 0 && (g = D_main_bss_80132DC0[row - 1][lod]) != NULL) {
            gf = &g->mesh->face;
            if (gf->lod[0] < face->lod[0]) {
                gf->lod[4] = face->lod[3];
                gf->blend[4] = face->blend[3];
            } else {
                face->lod[3] = gf->lod[4];
                face->blend[3] = gf->blend[4];
            }
        }
        if (lod > 0 && (g = D_main_bss_80132DC0[row][lod - 1]) != NULL) {
            gf = &g->mesh->face;
            if (gf->lod[0] < face->lod[0]) {
                gf->lod[2] = face->lod[1];
                gf->blend[2] = face->blend[1];
            } else {
                face->lod[1] = gf->lod[2];
                face->blend[1] = gf->blend[2];
            }
        }
    }
    arg0->mesh->face.next = NULL;
    return cost;
}
#endif

struct Mat4x3Box {
    Mat4x3 m;
};

f32 sinf(f32);
f32 cosf(f32);
void recycleGridCellToFreeList(void);
struct GridNode *streamTerrainGridCellsByDistance(Vec3f *, Vec3f);
s32 buildGridCellMeshForFace(struct GridNode *, struct GridFace **);
extern u8 *D_main_bss_80138D1C;
extern Vec3f D_main_bss_80130C10[5];
extern s32 D_main_bss_80137A50;
extern s32 D_main_bss_80137A60;
extern s32 D_main_bss_80137A68[2];
extern s32 D_main_bss_80137A74;
extern u32 D_main_bss_8013889C;
extern f32 D_main_8009DEAC;
extern f32 D_main_8009DEB0;

INCLUDE_ASM("asm/nonmatchings/main/42AF0", buildVisibleTerrainGridAroundCamera);

#if 0
// NON_MATCHING: score 6 - regalloc: fov*pi product tied into $f20 instead of $f8 (and trunc scratch $f8 vs $f10)
s32 buildVisibleTerrainGridAroundCamera(Vec3f arg0, s32 arg1, f32 arg2) {
    struct Mat4x3Box m;
    Vec3f v;
    f32 fov;
    f32 x;
    f32 a;
    struct Mat4x3Box *p;
    u8 *cam;
    void *cell;
    s32 idx;

    cam = D_main_bss_80138D1C;
    recycleGridCellToFreeList();
    p = (struct Mat4x3Box *) (cam + 0x28);
    idx = D_main_bss_80137A68[D_main_bss_8013889C & 1];
    D_main_bss_80130C10[0][0] = (p->m[3][0] - D_main_bss_80136DC0.unk14[0]) * 0.5f;
    D_main_bss_80130C10[0][1] = (p->m[3][1] - D_main_bss_80136DC0.unk14[1]) * 0.5f;
    x = D_main_bss_80130C50 * -4.0f;
    fov = (arg2 + 4.0f) * 0.5f;
    a = (fov * 3.1415927f) / 180.0f;
    D_main_bss_80137A74 = D_main_bss_80137A60;
    D_main_bss_80130C10[0][2] = (p->m[3][2] - D_main_bss_80136DC0.unk14[2]) * 0.5f;
    D_main_bss_80137A50 = idx;
    v[0] = x;
    v[1] = -3.0f;
    v[2] = 3.0f / (sinf(a) / cosf(a));
    a = sinf(((90.0f - fov) * 3.1415927f) / 180.0f);
    D_main_8009DEB0 = (D_main_8009DEAC * D_main_bss_80130C50) / a;
    normalize_vector(v);
    v[0] *= D_main_8009DEB0;
    v[1] *= D_main_8009DEB0;
    v[2] *= D_main_8009DEB0;
    m = *p;
    m.m[3][0] = D_main_bss_80130C10[0][0];
    m.m[3][1] = D_main_bss_80130C10[0][1];
    m.m[3][2] = D_main_bss_80130C10[0][2];
    transformVec3ByMat34(m.m, v, D_main_bss_80130C10[1]);
    v[0] = -v[0];
    transformVec3ByMat34(m.m, v, D_main_bss_80130C10[2]);
    v[1] = -v[1];
    transformVec3ByMat34(m.m, v, D_main_bss_80130C10[3]);
    v[0] = -v[0];
    transformVec3ByMat34(m.m, v, D_main_bss_80130C10[4]);
    arg0[0] = 2.0f * (s32) (D_main_bss_80130C10[0][0] + (D_main_bss_80136DC0.unk14[0] * 0.5f));
    arg0[2] = 2.0f * (s32) (D_main_bss_80130C10[0][2] + (D_main_bss_80136DC0.unk14[2] * 0.5f));
    arg0[1] = D_main_bss_80136DC0.unk14[1];
    binPolygonIntoTerrainGrid(D_main_bss_80130C10);
    cell = streamTerrainGridCellsByDistance(D_main_bss_80130C10, arg0);
    if (cell == NULL) {
        return 0;
    }
    buildGridCellMeshForFace(cell, (struct GridFace **) arg1);
    return *(s32 *) ((u8 *) cell + 0x14) + 0x20;
}
#endif

void markLowLodCellsInGrid(f32 arg0, f32 arg1, f32 arg2, f32 arg3) {
    s32 var_a0;
    s32 var_a1;
    s32 var_a2;
    s32 var_t0;
    s32 var_t2;

    var_t2 = (s32) ((arg0 - D_main_bss_80136DC0.unk20[0]) * 0.5f);
    if (var_t2 < 0) {
        var_t2 = 0;
    }
    var_a2 = (s32) ((arg1 - D_main_bss_80136DC0.unk20[0]) * 0.5f);
    if (var_a2 >= (s32) D_main_bss_80136DC0.width) {
        var_a2 = D_main_bss_80136DC0.width - 1;
    }
    var_a1 = (s32) ((arg2 - D_main_bss_80136DC0.unk2C[0]) * 0.5f);
    if (var_a1 < 0) {
        var_a1 = 0;
    }
    var_t0 = (s32) ((arg3 - D_main_bss_80136DC0.unk2C[0]) * 0.5f);
    if (var_t0 >= (s32) D_main_bss_80136DC0.height) {
        var_t0 = D_main_bss_80136DC0.height - 1;
    }
    for (; var_a1 <= var_t0; var_a1++) {
        for (var_a0 = var_t2; var_a0 <= var_a2; var_a0++) {
            D_main_bss_80136DC0.tile_indices[var_a0 + (var_a1 * D_main_bss_80136DC0.width)] |= 0x8000;
            D_main_bss_80136DC0.tiles[D_main_bss_80136DC0.tile_indices[var_a0 + (var_a1 * D_main_bss_80136DC0.width)] & 0x1FFF].flags |= 1;
        }
    }
}

void markHighLodCellsInGrid(f32 arg0, f32 arg1, f32 arg2, f32 arg3) {
    s32 var_a0;
    s32 var_a1;
    s32 var_a2;
    s32 var_t0;
    s32 var_t2;

    var_t2 = (s32) ((arg0 - D_main_bss_80136DC0.unk20[0]) * 0.5f);
    if (var_t2 < 0) {
        var_t2 = 0;
    }
    var_a2 = (s32) ((arg1 - D_main_bss_80136DC0.unk20[0]) * 0.5f);
    if (var_a2 >= (s32) D_main_bss_80136DC0.width) {
        var_a2 = D_main_bss_80136DC0.width - 1;
    }
    var_a1 = (s32) ((arg2 - D_main_bss_80136DC0.unk2C[0]) * 0.5f);
    if (var_a1 < 0) {
        var_a1 = 0;
    }
    var_t0 = (s32) ((arg3 - D_main_bss_80136DC0.unk2C[0]) * 0.5f);
    if (var_t0 >= (s32) D_main_bss_80136DC0.height) {
        var_t0 = D_main_bss_80136DC0.height - 1;
    }
    for (; var_a1 <= var_t0; var_a1++) {
        for (var_a0 = var_t2; var_a0 <= var_a2; var_a0++) {
            D_main_bss_80136DC0.tile_indices[var_a0 + (var_a1 * D_main_bss_80136DC0.width)] |= 0x4000;
            D_main_bss_80136DC0.tiles[D_main_bss_80136DC0.tile_indices[var_a0 + (var_a1 * D_main_bss_80136DC0.width)] & 0x1FFF].flags |= 2;
        }
    }
}

INCLUDE_ASM("asm/nonmatchings/main/42AF0", load_level_hmp);

struct CutsceneActor {
    struct CutsceneActor *next; /* 0x00 */
    struct CutsceneActor *prev; /* 0x04 */
    s32 unk08;                  /* 0x08 */
    s32 unk0C;                  /* 0x0C */
    void *unk10;                /* 0x10 */
    s32 unk14;                  /* 0x14 */
    s32 unk18;                  /* 0x18 */
    Mat4x3 mtx;                 /* 0x1C */
    void *unk4C;                /* 0x4C */
    s32 unk50;
    s32 unk54;
    s32 unk58;
    s32 unk5C;
    s32 unk60;
    s32 unk64;
    s32 unk68;
    void *unk6C;
    s32 unk70;
    s32 unk74;
    u8 pad78[0x30];
    s32 unkA8; /* 0xA8 */
    void *unkAC;
    s32 unkB0;
    s32 unkB4;
    s32 unkB8;
    s32 unkBC;
    s32 unkC0;
    s32 unkC4;
    s32 unkC8;
    s32 unkCC;
    s32 unkD0;
    u8 padD4[0x30];
    u16 unk104;   /* 0x104 */
    s32 unk108;   /* 0x108 */
    Vec3f unk10C; /* 0x10C */
}; // size 0x118

struct CutsceneActorArg {
    u8 *unk0;
    s32 unk4;
    struct CutsceneActor **unk8;
};

struct CameraHolder {
    void *unk0;
    u8 *cam;
};

void clearStructPair2C30(void *);
s32 getLevelCutsceneActorCallbackPrimary(void);
s32 getLevelCutsceneActorCallbackSecondary(void);
u8 isCameraTransitionIdle(void);
s32 requestViFeatureChange(s32);
s32 beginSceneRenderFrame(s32);
s32 setViewStateBytesAndFadeScale(s32, s32, s32, f32, f32);
s32 slotDispatcherIter(u16, s32, void *);
u16 spawnNpcOfType(void *, void *, u32, u8);
s32 setMissionLevelInitByte(s8);
s32 cinematicSplineWalkerNpcHandler(void *, u16, void *);
s32 buildVisibleTerrainGridAroundCamera(Vec3f, s32, f32);
void computeGridLayerScrollOffset(u8 *);
extern s32 D_8010CA1C;
extern s32 D_main_bss_80130B50;
extern u8 D_main_bss_80138838;
extern struct CameraHolder D_main_bss_80138D18;
extern u8 D_main_bss_80130B39;
extern u8 D_main_bss_80136E18[3];
extern f32 D_main_bss_80136FBC;
extern s32 D_main_bss_80138898;
extern s32 D_main_bss_80138928;

INCLUDE_ASM("asm/nonmatchings/main/42AF0", cutsceneActorNpcHandler);

#if 0
// NON_MATCHING: score 4 - scheduling only: sw cell to unk6C lands after addiu s0,s2,0x1C instead of first in the branch
s32 cutsceneActorNpcHandler(void **arg0, u16 arg1, void *argp) {
    struct CutsceneActorArg *arg2;
    void *cell;
    Vec3f pos;
    Vec3f dir;
    struct CutsceneActor *s;
    u8 cond;
    f32 far;
    f32 near;
    struct CutsceneActor *head;
    f32 (*m)[3];

    s = arg0[1];
    switch (arg1) {
        case 2:
            break;
        case 1:
            s = rs_malloc(sizeof(struct CutsceneActor), 0);
            arg0[1] = s;
            s->unk4C = &s->unkA8;
            s->unk54 = 0;
            s->unk50 = 0;
            s->unk58 = getLevelCutsceneActorCallbackPrimary() | 0x80040000;
            s->unk5C = 0;
            s->unk64 = 0;
            s->unk60 = 0;
            s->unk6C = 0;
            s->unk74 = 0;
            s->unk70 = 0;
            clearStructPair2C30(&s->unk4C);
            s->unkA8 = 0;
            s->unkAC = &s->unk4C;
            s->unkB0 = 0;
            s->unkB4 = getLevelCutsceneActorCallbackSecondary() | 0x80050000;
            s->unkB8 = 0;
            s->unkC0 = 0;
            s->unkBC = 0;
            s->unkC8 = 0;
            s->unkD0 = 0;
            s->unkCC = 0;
            clearStructPair2C30(&s->unkA8);
            s->unk0C = 0;
            s->unk08 = 0;
            s->prev = NULL;
            s->next = NULL;
            s->unk10 = &s->unk4C;
            s->unk14 = 0;
            clearVec4QuadStruct(s->mtx);
            applyScaleToMat3x4(s->mtx, 1.0f, D_main_bss_80136DD0 * 0.0625f, 1.0f);
            s->unk108 = 0;
            s->unk104 = spawnNpcOfType(cinematicSplineWalkerNpcHandler, NULL, 4, 100);
            break;
        case 4:
            arg2 = argp;
            s->unkC8 = 0;
            if (gCurrentLevel == 10) {
                cell = NULL;
                D_main_8009DEAC = 22.0f;
            } else {
                cell = (void *) buildVisibleTerrainGridAroundCamera(pos, (s32) &s->unkC8, *(f32 *) (arg2->unk0 + 0x20));
            }
            computeGridLayerScrollOffset(arg2->unk0);
            far = *(f32 *) (arg2->unk0 + 0x28);
            near = far * D_main_bss_80136FBC;
            setViewStateBytesAndFadeScale(D_main_bss_80136E18[0], D_main_bss_80136E18[1], D_main_bss_80136E18[2], near, 32.0f / (far - near));
            setMissionLevelInitByte(1);
            cond = 0;
            if (D_main_bss_80130B39 != 1) {
                if (++s->unk108 >= 5 && !(D_main_bss_80130B50 & 1) && !(D_8010CA1C & 1)) {
                    cond = D_main_bss_80138838 == 0;
                }
            }
            if (cond == 1) {
                dir[0] = *(f32 *) (D_main_bss_80138D1C + 0x30);
                dir[1] = *(f32 *) (D_main_bss_80138D1C + 0x3C);
                dir[2] = *(f32 *) (D_main_bss_80138D1C + 0x48);
                normalize_vector(dir);
                if (vec3Dot(dir, s->unk10C) >= 0.9999f) {
                    D_main_bss_80138898 |= 0x11;
                    D_main_bss_80138928 &= ~0x11;
                    s->unk58 = (s->unk58 & 0xCFFFFFFF) | 0x30000000;
                    s->unkB4 = (s->unk58 & 0xCFFFFFFF) | 0x30000000;
                } else {
                    D_main_bss_80138928 |= 0x11;
                    D_main_bss_80138898 &= ~0x11;
                    s->unk58 &= 0xCFFFFFFF;
                    s->unkB4 &= 0xCFFFFFFF;
                }
                if (D_main_bss_80130B39 == 0 && !(D_main_bss_80138898 & 1) && !isCameraTransitionIdle()) {
                    D_main_bss_80138898 |= 0x11;
                    D_main_bss_80138928 &= ~0x11;
                }
            }
            s->unk10C[0] = *(f32 *) (D_main_bss_80138D18.cam + 0x30);
            s->unk10C[1] = *(f32 *) (D_main_bss_80138D18.cam + 0x3C);
            s->unk10C[2] = *(f32 *) (D_main_bss_80138D18.cam + 0x48);
            normalize_vector(s->unk10C);
            if (cell != NULL) {
                s->unk6C = cell;
                m = s->mtx;
                initVec4TripletFromArgs(m, 1.0f, D_main_bss_80136DD0 * 0.0625f, 1.0f);
                addVec3At0x24(m, pos[0], pos[1], pos[2]);
                head = *arg2->unk8;
                s->next = head;
                if (head != NULL) {
                    head->prev = s;
                }
                *arg2->unk8 = s;
                s->prev = NULL;
            }
            if (D_main_bss_80130B39 != 1 || gCurrentLevel != 0x13) {
                slotDispatcherIter(s->unk104, 4, arg2);
            }
            requestViFeatureChange(D_main_bss_80138898);
            beginSceneRenderFrame(D_main_bss_80138928);
            break;
    }
    return 1;
}
#endif

#if 0
// This funtion is VERY WIP, choosing to move on for now, needs to be revisited
// The first for-loop is decently accurate, I think.
void computeGridTileEdgeAdjacencyMasks(void) {
    u8 temp_a2;
    s32 temp_a2_2;
    s32 temp_a2_3;
    s32 temp_a2_4;
    s32 temp_a2_5;
    s32 temp_t0_7;
    s32 temp_t0_8;
    s32 temp_v0_2;
    s32 var_a0;
    s32 var_a0_2;
    s32 var_a0_3;
    s32 var_a0_4;
    s32 var_a0_5;
    s32 var_a0_6;
    s32 var_a0_7;
    s32 var_a1;
    s32 var_t2;
    s32 var_v0;
    s32 var_v0_2;
    s32 var_v0_3;
    s32 var_v0_4;
    s32 var_v0_5;
    s32 var_v0_6;
    s32 var_v0_7;
    s32 var_v1;
    s32 var_v1_2;
    s32 var_v1_3;
    s32 var_v1_4;
    s32 var_v1_5;
    s8 temp_a0;
    s8 temp_a1;
    s8 temp_a1_2;
    s8 temp_a2_6;
    s8 temp_t0;
    s8 temp_t0_2;
    s8 temp_t0_3;
    s8 temp_t0_4;
    s8 temp_t0_5;
    s8 temp_t0_6;
    s8 temp_t1_2;
    s8 temp_v1_11;
    u16 *var_a3;
    u32 temp_v1;
    u32 temp_v0_3;
    u32 temp_v1_10;
    u32 temp_v1_6;
    u32 temp_v1_7;
    u32 temp_v1_8;
    u32 temp_v1_9;
    u8 *temp_v0;
    u8 temp_t1;
    u8 temp_v1_5;
    u32 var_t1;
    void *var_a3_2;

    temp_v0 = rs_malloc(hmpFile->tile_count, 0U);
    rs_memset(temp_v0, 0xFFU, hmpFile->tile_count);
    for (var_a1 = 0; var_a1 < D_main_bss_80136DC0.height; var_a1++) {
        for (var_a0 = 0; var_a0 < D_main_bss_80136DC0.width; var_a0++) {
            var_t1 = temp_v0[D_main_bss_80136DC0.tile_indices[var_a1 + var_a0] & 0x1FFF];
            if (var_a0 > 0) {
                temp_v1 = D_main_bss_80136DC0.tile_indices[(var_a1 * D_main_bss_80136DC0.width) + var_a0 - 1];
                if (!(temp_v1 & 0xC000)) {
                    var_t1 &= ~0x10;
                }
                if (!(temp_v1 & 0x8000)) {
                    var_t1 &= ~1;
                }
            }
            if (var_a0 < (D_main_bss_80136DC0.width - 1)) {
                temp_v1 = D_main_bss_80136DC0.tile_indices[(var_a1 * D_main_bss_80136DC0.width) + var_a0 + 1];
                if (!(temp_v1 & 0xC000)) {
                    var_t1 &= ~0x20;
                }
                if (!(temp_v1 & 0x8000)) {
                    var_t1 &= ~2;
                }
            }
            if (var_a1 > 0) {
                temp_v1 = D_main_bss_80136DC0.tile_indices[var_a0 + ((var_a1 - 1) * D_main_bss_80136DC0.width)];
                if (!(temp_v1 & 0xC000)) {
                    var_t1 &= ~0x40;
                }
                if (!(temp_v1 & 0x8000)) {
                    var_t1 &= ~4;
                }
            }
            if (var_a1 < (D_main_bss_80136DC0.height - 1)) {
                temp_v1 = D_main_bss_80136DC0.tile_indices[var_a0 + ((var_a1 + 1) * D_main_bss_80136DC0.width)];
                if (!(temp_v1 & 0xC000)) {
                    var_t1 &= ~0x80;
                }
                if (!(temp_v1 & 0x8000)) {
                    var_t1 &= ~0x80;
                }
            }
            temp_v0[D_main_bss_80136DC0.tile_indices[var_a1 + var_a0] & 0x1FFF] = var_t1;
        }
    }
    for (var_t2 = 0; var_t2 < hmpFile->tile_count; var_t2++) {
        temp_v1_5 = D_main_bss_80136DC0.tiles[var_t2].flags;
        var_t1 = temp_v0[var_t2];
        if (temp_v1_5 & 0x18) continue;
        if (temp_v1_5 & 2) {
            if (var_t1 & 0x40) {
                temp_v1_6 = D_main_bss_80136DC0.tiles[var_t2].height_values[4] - D_main_bss_80136DC0.tiles[var_t2].height_values[2];
                D_main_bss_80136DC0.tiles[var_t2].height_values[1] = D_main_bss_80136DC0.tiles[var_t2].height_values[0] + ((D_main_bss_80136DC0.tiles[var_t2].height_values[2] - D_main_bss_80136DC0.tiles[var_t2].height_values[0]) / 2);
                D_main_bss_80136DC0.tiles[var_t2].height_values[3] = D_main_bss_80136DC0.tiles[var_t2].height_values[2] + ((temp_v1_6 + (temp_v1_6 >> 0x1F)) / 2);
            }
            if (var_t1 & 0x10) {
                temp_v1_6 = D_main_bss_80136DC0.tiles[var_t2].height_values[2] - D_main_bss_80136DC0.tiles[var_t2].height_values[10];
                D_main_bss_80136DC0.tiles[var_t2].height_values[5] = D_main_bss_80136DC0.tiles[var_t2].height_values[0] + ((D_main_bss_80136DC0.tiles[var_t2].height_values[10] - D_main_bss_80136DC0.tiles[var_t2].height_values[0]) / 2);
                D_main_bss_80136DC0.tiles[var_t2].height_values[15] = D_main_bss_80136DC0.tiles[var_t2].height_values[10] + ((temp_v1_6 + (temp_v1_6 >> 0x1F)) / 2);
            }
            if (var_t1 & 0x20) {
                temp_v1_6 = D_main_bss_80136DC0.tiles[var_t2].height_values[24] - D_main_bss_80136DC0.tiles[var_t2].height_values[14];
                D_main_bss_80136DC0.tiles[var_t2].height_values[9] = D_main_bss_80136DC0.tiles[var_t2].height_values[4] + ((D_main_bss_80136DC0.tiles[var_t2].height_values[14] - D_main_bss_80136DC0.tiles[var_t2].height_values[4]) / 2);
                D_main_bss_80136DC0.tiles[var_t2].height_values[19] = D_main_bss_80136DC0.tiles[var_t2].height_values[14] + ((temp_v1_6 + (temp_v1_6 >> 0x1F)) / 2);
            }
            if (var_t1 & 0x80) {
                temp_v1_6 = D_main_bss_80136DC0.tiles[var_t2].height_values[24] - D_main_bss_80136DC0.tiles[var_t2].height_values[22];
                D_main_bss_80136DC0.tiles[var_t2].height_values[21] = D_main_bss_80136DC0.tiles[var_t2].height_values[20] + ((D_main_bss_80136DC0.tiles[var_t2].height_values[22] - D_main_bss_80136DC0.tiles[var_t2].height_values[20]) / 2);
                D_main_bss_80136DC0.tiles[var_t2].height_values[23] = D_main_bss_80136DC0.tiles[var_t2].height_values[22] + ((temp_v1_6 + (temp_v1_6 >> 0x1F)) / 2);
            }
            D_main_bss_80136DC0.tiles[var_t2].height_values[6]  = D_main_bss_80136DC0.tiles[var_t2].height_values[0]  + ((D_main_bss_80136DC0.tiles[var_t2].height_values[12] - D_main_bss_80136DC0.tiles[var_t2].height_values[0])  / 2);
            D_main_bss_80136DC0.tiles[var_t2].height_values[7]  = D_main_bss_80136DC0.tiles[var_t2].height_values[2]  + ((D_main_bss_80136DC0.tiles[var_t2].height_values[12] - D_main_bss_80136DC0.tiles[var_t2].height_values[2])  / 2);
            D_main_bss_80136DC0.tiles[var_t2].height_values[8]  = D_main_bss_80136DC0.tiles[var_t2].height_values[2]  + ((D_main_bss_80136DC0.tiles[var_t2].height_values[14] - D_main_bss_80136DC0.tiles[var_t2].height_values[2])  / 2);
            D_main_bss_80136DC0.tiles[var_t2].height_values[11] = D_main_bss_80136DC0.tiles[var_t2].height_values[10] + ((D_main_bss_80136DC0.tiles[var_t2].height_values[12] - D_main_bss_80136DC0.tiles[var_t2].height_values[10]) / 2);
            D_main_bss_80136DC0.tiles[var_t2].height_values[13] = D_main_bss_80136DC0.tiles[var_t2].height_values[12] + ((D_main_bss_80136DC0.tiles[var_t2].height_values[14] - D_main_bss_80136DC0.tiles[var_t2].height_values[12]) / 2);
            D_main_bss_80136DC0.tiles[var_t2].height_values[16] = D_main_bss_80136DC0.tiles[var_t2].height_values[10] + ((D_main_bss_80136DC0.tiles[var_t2].height_values[22] - D_main_bss_80136DC0.tiles[var_t2].height_values[10]) / 2);
            D_main_bss_80136DC0.tiles[var_t2].height_values[17] = D_main_bss_80136DC0.tiles[var_t2].height_values[12] + ((D_main_bss_80136DC0.tiles[var_t2].height_values[22] - D_main_bss_80136DC0.tiles[var_t2].height_values[12]) / 2);
            temp_v1_6 = D_main_bss_80136DC0.tiles[var_t2].height_values[24] - D_main_bss_80136DC0.tiles[var_t2].height_values[22];
            D_main_bss_80136DC0.tiles[var_t2].height_values[18] = D_main_bss_80136DC0.tiles[var_t2].height_values[12] + ((temp_v1_6 + (temp_v1_6 >> 0x1F)) / 2);
        } else if (temp_v1_5 & 1) {
            if (var_t1 & 4) {
                temp_a2 = D_main_bss_80136DC0.tiles[var_t2].height_values[4] - D_main_bss_80136DC0.tiles[var_t2].height_values[0];
                if (temp_a2 < 0) {
                    var_a0_2 = temp_a2 + 3;
                } else {
                    var_a0_2 = temp_a2;
                }
                var_v1 = temp_a2 * 3;
                D_main_bss_80136DC0.tiles[var_t2].height_values[1] = (D_main_bss_80136DC0.tiles[var_t2].height_values[0] + (var_a0_2 >> 2));
                D_main_bss_80136DC0.tiles[var_t2].height_values[2] = (D_main_bss_80136DC0.tiles[var_t2].height_values[0] + (temp_a2 / 2));
                if (var_v1 < 0) {
                    var_v1 += 3;
                }
                D_main_bss_80136DC0.tiles[var_t2].height_values[3] = (D_main_bss_80136DC0.tiles[var_t2].height_values[0] + (var_v1 >> 2));
            }
            if (var_t1 & 2) {
                temp_a2 = D_main_bss_80136DC0.tiles[var_t2].height_values[24] - D_main_bss_80136DC0.tiles[var_t2].height_values[4];
                if (temp_a2 < 0) {
                    var_a0_2 = temp_a2 + 3;
                } else {
                    var_a0_2 = temp_a2;
                }
                var_v1 = temp_a2 * 3;
                D_main_bss_80136DC0.tiles[var_t2].height_values[9] = (D_main_bss_80136DC0.tiles[var_t2].height_values[4] + (var_a0_2 >> 2));
                D_main_bss_80136DC0.tiles[var_t2].height_values[14] = (D_main_bss_80136DC0.tiles[var_t2].height_values[4] + (temp_a2 / 2));
                if (var_v1 < 0) {
                    var_v1 += 3;
                }
                D_main_bss_80136DC0.tiles[var_t2].height_values[19] = (D_main_bss_80136DC0.tiles[var_t2].height_values[4] + (var_v1 >> 2));
            }
        }
    }
    // var_t2 = 0;
    // if (hmpFile->tile_count != 0) {
    //     var_a3_2 = D_main_bss_80136DC4 + 0x10;
    //     do {
    //         temp_v1_5 = var_a3_2->unk-E;
    //         temp_t1 = temp_v0[var_t2];
    //         if (!(temp_v1_5 & 0x18)) {
    //             if (temp_v1_5 & 2) {
    //                 var_v0_2 = temp_t1 & 0x10;
    //                 if (temp_t1 & 0x40) {
    //                     temp_v1_6 = var_a3_2->unk-7 - var_a3_2->unk-9;
    //                     var_a3_2->unk-A = (s8) ((u8) var_a3_2->unk-B + ((s32) (var_a3_2->unk-9 - var_a3_2->unk-B) / 2));
    //                     var_a3_2->unk-8 = (s8) ((u8) var_a3_2->unk-9 + ((s32) (temp_v1_6 + (temp_v1_6 >> 0x1F)) >> 1));
    //                     var_v0_2 = temp_t1 & 0x10;
    //                 }
    //                 var_v0_3 = temp_t1 & 0x20;
    //                 if (var_v0_2 != 0) {
    //                     temp_v1_7 = var_a3_2->unk9 - var_a3_2->unk-1;
    //                     var_a3_2->unk-6 = (s8) ((u8) var_a3_2->unk-B + ((s32) (var_a3_2->unk-1 - var_a3_2->unk-B) / 2));
    //                     var_a3_2->unk4 = (s8) ((u8) var_a3_2->unk-1 + ((s32) (temp_v1_7 + (temp_v1_7 >> 0x1F)) >> 1));
    //                     var_v0_3 = temp_t1 & 0x20;
    //                 }
    //                 var_v0_4 = temp_t1 & 0x80;
    //                 if (var_v0_3 != 0) {
    //                     temp_v1_8 = var_a3_2->unkD - var_a3_2->unk3;
    //                     var_a3_2->unk-2 = (s8) ((u8) var_a3_2->unk-7 + ((s32) (var_a3_2->unk3 - var_a3_2->unk-7) / 2));
    //                     var_a3_2->unk8 = (s8) ((u8) var_a3_2->unk3 + ((s32) (temp_v1_8 + (temp_v1_8 >> 0x1F)) >> 1));
    //                     var_v0_4 = temp_t1 & 0x80;
    //                 }
    //                 if (var_v0_4 != 0) {
    //                     temp_v1_9 = var_a3_2->unkD - var_a3_2->unkB;
    //                     var_a3_2->unkA = (s8) ((u8) var_a3_2->unk9 + ((s32) (var_a3_2->unkB - var_a3_2->unk9) / 2));
    //                     var_a3_2->unkC = (s8) ((u8) var_a3_2->unkB + ((s32) (temp_v1_9 + (temp_v1_9 >> 0x1F)) >> 1));
    //                 }
    //                 temp_a1 = var_a3_2->unk-9;
    //                 var_a3_2->unk-5 = (s8) ((u8) var_a3_2->unk-B + ((s32) (var_a3_2->unk1 - var_a3_2->unk-B) / 2));
    //                 var_a3_2->unk-4 = (s8) ((u8) var_a3_2->unk-9 + ((s32) (var_a3_2->unk1 - temp_a1) / 2));
    //                 var_a3_2->unk-3 = (s8) ((u8) var_a3_2->unk-9 + ((s32) (var_a3_2->unk3 - temp_a1) / 2));
    //                 var_a3_2->unk0 = (s8) ((u8) var_a3_2->unk-1 + ((s32) (var_a3_2->unk1 - var_a3_2->unk-1) / 2));
    //                 var_a3_2->unk2 = (s8) ((u8) var_a3_2->unk1 + ((s32) (var_a3_2->unk3 - var_a3_2->unk1) / 2));
    //                 var_a3_2->unk5 = (s8) ((u8) var_a3_2->unk-1 + ((s32) (var_a3_2->unkB - var_a3_2->unk-1) / 2));
    //                 temp_v1_10 = var_a3_2->unkD - var_a3_2->unk1;
    //                 var_a3_2->unk6 = (s8) ((u8) var_a3_2->unk1 + ((s32) (var_a3_2->unkB - var_a3_2->unk1) / 2));
    //                 var_a3_2->unk7 = (s8) ((u8) var_a3_2->unk1 + ((s32) (temp_v1_10 + (temp_v1_10 >> 0x1F)) >> 1));
    //             } else if (temp_v1_5 & 1) {
    //                 var_v0_5 = temp_t1 & 2;
    //                 if (temp_t1 & 4) {
    //                     temp_t0 = var_a3_2->unk-B;
    //                     temp_a2 = var_a3_2->unk-7 - temp_t0;
    //                     var_a0_2 = temp_a2;
    //                     if (temp_a2 < 0) {
    //                         var_a0_2 = temp_a2 + 3;
    //                     }
    //                     var_v1 = temp_a2 * 3;
    //                     var_a3_2->unk-A = (s8) (temp_t0 + (var_a0_2 >> 2));
    //                     var_a3_2->unk-9 = (s8) (temp_t0 + (temp_a2 / 2));
    //                     if (var_v1 < 0) {
    //                         var_v1 += 3;
    //                     }
    //                     var_a3_2->unk-8 = (s8) (temp_t0 + (var_v1 >> 2));
    //                     var_v0_5 = temp_t1 & 2;
    //                 }
    //                 var_v0_6 = temp_t1 & 1;
    //                 if (var_v0_5 != 0) {
    //                     temp_t0_2 = var_a3_2->unk-7;
    //                     temp_a2_2 = var_a3_2->unkD - temp_t0_2;
    //                     var_a0_3 = temp_a2_2;
    //                     if (temp_a2_2 < 0) {
    //                         var_a0_3 = temp_a2_2 + 3;
    //                     }
    //                     var_v1_2 = temp_a2_2 * 3;
    //                     var_a3_2->unk-2 = (s8) (temp_t0_2 + (var_a0_3 >> 2));
    //                     var_a3_2->unk3 = (s8) (temp_t0_2 + (temp_a2_2 / 2));
    //                     if (var_v1_2 < 0) {
    //                         var_v1_2 += 3;
    //                     }
    //                     var_a3_2->unk8 = (s8) (temp_t0_2 + (var_v1_2 >> 2));
    //                     var_v0_6 = temp_t1 & 1;
    //                 }
    //                 var_v0_7 = temp_t1 & 8;
    //                 if (var_v0_6 != 0) {
    //                     temp_t0_3 = var_a3_2->unk-B;
    //                     temp_a2_3 = var_a3_2->unk9 - temp_t0_3;
    //                     var_a0_4 = temp_a2_3;
    //                     if (temp_a2_3 < 0) {
    //                         var_a0_4 = temp_a2_3 + 3;
    //                     }
    //                     var_v1_3 = temp_a2_3 * 3;
    //                     var_a3_2->unk-6 = (s8) (temp_t0_3 + (var_a0_4 >> 2));
    //                     var_a3_2->unk-1 = (s8) (temp_t0_3 + (temp_a2_3 / 2));
    //                     if (var_v1_3 < 0) {
    //                         var_v1_3 += 3;
    //                     }
    //                     var_a3_2->unk4 = (s8) (temp_t0_3 + (var_v1_3 >> 2));
    //                     var_v0_7 = temp_t1 & 8;
    //                 }
    //                 if (var_v0_7 != 0) {
    //                     temp_t0_4 = var_a3_2->unk9;
    //                     temp_a2_4 = var_a3_2->unkD - temp_t0_4;
    //                     var_a0_5 = temp_a2_4;
    //                     if (temp_a2_4 < 0) {
    //                         var_a0_5 = temp_a2_4 + 3;
    //                     }
    //                     var_v1_4 = temp_a2_4 * 3;
    //                     var_a3_2->unkA = (s8) (temp_t0_4 + (var_a0_5 >> 2));
    //                     var_a3_2->unkB = (s8) (temp_t0_4 + (temp_a2_4 / 2));
    //                     if (var_v1_4 < 0) {
    //                         var_v1_4 += 3;
    //                     }
    //                     var_a3_2->unkC = (s8) (temp_t0_4 + (var_v1_4 >> 2));
    //                 }
    //                 temp_t0_5 = var_a3_2->unk-B;
    //                 temp_a2_5 = var_a3_2->unkD - temp_t0_5;
    //                 var_a0_6 = temp_a2_5;
    //                 if (temp_a2_5 < 0) {
    //                     var_a0_6 = temp_a2_5 + 3;
    //                 }
    //                 var_v1_5 = temp_a2_5 * 3;
    //                 var_a3_2->unk-5 = (s8) (temp_t0_5 + (var_a0_6 >> 2));
    //                 var_a3_2->unk1 = (s8) (temp_t0_5 + (temp_a2_5 / 2));
    //                 if (var_v1_5 < 0) {
    //                     var_v1_5 += 3;
    //                 }
    //                 temp_a0 = var_a3_2->unk-7;
    //                 var_a3_2->unk7 = (s8) (temp_t0_5 + (var_v1_5 >> 2));
    //                 temp_v0_2 = ((s32) (var_a3_2->unkD - temp_a0) / 4) + temp_a0;
    //                 temp_t0_6 = var_a3_2->unk-5;
    //                 temp_t1_2 = var_a3_2->unk-B;
    //                 temp_a1_2 = var_a3_2->unk-7;
    //                 var_a0_7 = (var_a3_2->unk9 - temp_t1_2) * 3;
    //                 temp_v0_3 = (((s32) (var_a3_2->unkD - temp_a1_2) / 2) + temp_a1_2) - var_a3_2->unk1;
    //                 var_a3_2->unk2 = (s8) ((u8) var_a3_2->unk1 + ((s32) (temp_v0_3 + (temp_v0_3 >> 0x1F)) >> 1));
    //                 var_a3_2->unk-4 = (s8) (temp_t0_6 + ((temp_v0_2 - temp_t0_6) / 3));
    //                 temp_v1_11 = var_a3_2->unk7;
    //                 var_a3_2->unk-3 = (s8) (temp_t0_6 + (((temp_v0_2 - temp_t0_6) * 2) / 3));
    //                 if (var_a0_7 < 0) {
    //                     var_a0_7 += 3;
    //                 }
    //                 temp_t0_7 = (var_a0_7 >> 2) + temp_t1_2;
    //                 temp_a2_6 = var_a3_2->unk-B;
    //                 var_a3_2->unk5 = (s8) (temp_t0_7 + ((temp_v1_11 - temp_t0_7) / 3));
    //                 temp_t0_8 = ((s32) (var_a3_2->unk9 - temp_a2_6) / 2) + temp_a2_6;
    //                 var_a3_2->unk6 = (s8) (temp_t0_7 + (((temp_v1_11 - temp_t0_7) * 2) / 3));
    //                 var_a3_2->unk0 = (s8) (temp_t0_8 + ((s32) (var_a3_2->unk1 - temp_t0_8) / 2));
    //             }
    //         }
    //         var_t2 += 1;
    //         var_a3_2 += 0x1E;
    //     } while (var_t2 < (s32) hmpFile->tile_count);
    // }
    rs_free(temp_v0);
}
#else
INCLUDE_ASM("asm/nonmatchings/main/42AF0", computeGridTileEdgeAdjacencyMasks);
#endif

void allocAndInitGridCellArray(s32);
void copyLevelConfigColorTriple(u8 *);
void initGridLayerFromLevelData(struct hmp_context *, s32);
void loadDatFile(char *);
u16 load_full_header_image(char *);
void setFrameLevelStateBytes(u8, u8, u8);
s32 setMissionLevelInitByte(s8);
int sprintf(char *, const char *, ...);
extern u8 D_main_bss_80130B39;
extern u16 D_main_bss_80130C4C;
extern u8 D_main_bss_80136E18[3];
extern char D_main_bss_80136F80[];
extern f32 D_main_bss_80136FAC;
extern f32 D_main_bss_80136FBC;
extern f32 D_main_bss_80130C5C;
extern f32 D_main_bss_80130C60;
extern f32 D_main_8009DEAC;
extern void *D_main_bss_80136E1C;
extern s32 D_main_bss_80138898;
extern s32 D_main_bss_80138928;

void loadLevelAssets(s32 arg0) {
    char sp10[0x28];
    f32 var_ft0;
    f32 var_fv0;

    D_main_bss_80130C4C = arg0;
    sprintf(D_main_bss_80136F80, "level/lv_%c", ((s32) gCurrentLevel < 10) ? gCurrentLevel + '0' : gCurrentLevel + 'W');
    hmpFile = NULL;
    if (gCurrentLevel != 10) {
        allocAndInitGridCellArray(arg0);
        D_main_bss_80136E1C = rs_malloc(arg0 * 0x18, 0);
    }
    ((s32 (*)(s32, char *, char *)) load_level_hmp)(0, D_main_bss_80136F80, D_main_bss_80136F80);
    loadDatFile(D_main_bss_80136F80);
    sprintf(sp10, "%s/ref_TM", D_main_bss_80136F80);
    load_full_header_image(sp10);
    initGridLayerFromLevelData(&D_main_bss_80136DC0, hmpFile->tile_count);
    D_main_bss_80136FBC = 0.9f;
    if (gCurrentLevel == 2) {
        D_main_bss_80136FBC = 0.3f;
    }
    D_main_bss_80136FAC = 5.0f;
    copyLevelConfigColorTriple(D_main_bss_80136E18);
    setFrameLevelStateBytes(D_main_bss_80136E18[0], D_main_bss_80136E18[1], D_main_bss_80136E18[2]);
    setMissionLevelInitByte(1);
    var_ft0 = 2.0f;
    D_main_bss_80130C54 = 16.0f;
    D_main_bss_80130C58 = 24.0f;
    D_main_8009DEAC = 16.0f;
    if (gCurrentLevel == 12) {
        var_ft0 = -2.0f;
    }
    var_fv0 = -8.0f;
    D_main_bss_80130C5C = var_ft0;
    if (gCurrentLevel == 12) {
        var_fv0 = -20.0f;
    }
    D_main_bss_80130C60 = var_fv0;
    D_main_bss_80130C50 = 1.0f;
    if ((D_main_bss_80130B39 == 0) && (gCurrentLevel != 0x11)) {
        computeGridTileEdgeAdjacencyMasks();
    }
    D_main_bss_80138928 = 0;
    D_main_bss_80138898 = 0;
}

extern f32 D_main_8009DEAC;
extern f32 D_main_8009DEB4;
extern f32 D_main_bss_80130C5C;
extern f32 D_main_bss_80130C60;
extern f32 D_main_bss_80136FBC;
extern u8 *D_main_bss_80138D1C;

void computeGridLayerScrollOffset(u8 *arg0) {
    f32 t;
    f32 temp_fv1;

    temp_fv1 = *(f32 *) (D_main_bss_80138D1C + 0x50);
    if ((D_main_bss_80130C5C < temp_fv1) || (D_main_bss_80130C5C <= D_main_bss_80130C60)) {
        D_main_8009DEAC = D_main_bss_80130C54;
    } else if (temp_fv1 < D_main_bss_80130C60) {
        D_main_8009DEAC = D_main_bss_80130C58;
    } else {
        D_main_8009DEAC = D_main_bss_80130C54 + (((D_main_bss_80130C58 - D_main_bss_80130C54) * (temp_fv1 - D_main_bss_80130C5C)) / (D_main_bss_80130C60 - D_main_bss_80130C5C));
    }
    if (gCurrentLevel == 10) {
        D_main_8009DEAC = 22.0f;
    }
    if ((gCurrentLevel == 2) || (gCurrentLevel == 0x13)) {
        D_main_8009DEB4 = 0.0f;
    } else {
        t = D_main_bss_80136FBC * 0.7f;
        D_main_8009DEB4 = t;
        D_main_8009DEB4 = t * t * D_main_8009DEAC * D_main_8009DEAC;
    }
    *(f32 *) (arg0 + 0x28) = 2.0f * ((D_main_8009DEAC - (D_main_8009DEAC * 0.25f)) + 1.0f);
}

extern void *D_main_bss_80136E1C;
void rs_free(void *);
void teardownGridLayerWorker(void);
void freeGridCellBuffers(void);

void teardownAnimatedMapGridLayer(void) {
    if (hmpFile != NULL) {
        rs_free(D_main_bss_80136DC0.unk08);
        rs_free(D_main_bss_80136DC0.tex_pointer);
        rs_free(hmpFile);
        hmpFile = NULL;
    }
    if (gCurrentLevel != 10) {
        teardownGridLayerWorker();
        freeGridCellBuffers();
        rs_free(gDoublyLinkedNodePool12);
        rs_free(D_main_bss_80136E1C);
    }
}

void setGridLayerScrollX(f32 arg0) {
    D_main_bss_80130C50 = arg0;
}

void setGridLayerScrollBounds(f32 arg0, f32 arg1) {
    D_main_bss_80130C54 = arg0;
    D_main_bss_80130C58 = arg1;
}

INCLUDE_ASM("asm/nonmatchings/main/42AF0", fake_func_800457CC);
