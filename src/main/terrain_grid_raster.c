#include "common.h"
#include "main/main_heap.h"
#include "main/display_list_builder.h"

#include "hmp.h"
#include "levels.h"

#include "main/192E0.h"
#include "main/math_vec_trig.h"
#include "main/terrain_grid_raster.h"
#include "main/npc_slots.h"
#include "main/grid_layer.h"
#include "main/dat_file_loading.h"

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
    s32 lim;
    s32 i;

    while (arg0[2] > arg1[2] || arg0[2] > arg2[2]) {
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
        for (y = start, i = 0; y <= end; y++, i++) {
            for (x = D_main_bss_80130C70[i], lim = D_main_bss_80130D10[i]; x <= lim; x++) {
                v = -d / n[1];
                v -= n[0] > 0.0f ? (n[0] * (x + 1)) / n[1] : (n[0] * x) / n[1];
                v -= n[2] > 0.0f ? (n[2] * (y + 1)) / n[1] : (n[2] * y) / n[1];
                v = (s32) (v * arg3);
                if (v > 127.0f) {
                    r = 127.0f;
                } else if (v < -128.0f) {
                    r = -128.0f;
                } else {
                    r = v;
                }
                D_main_bss_80131DB0[y][x] = r;
            }
        }
    } else {
        for (y = start, i = 0; y <= end; y++, i++) {
            for (x = D_main_bss_80130C70[i], lim = D_main_bss_80130D10[i]; x <= lim; x++) {
                v = -d / n[1];
                v -= n[0] > 0.0f ? (n[0] * (x + 1)) / n[1] : (n[0] * x) / n[1];
                v -= n[2] > 0.0f ? (n[2] * (y + 1)) / n[1] : (n[2] * y) / n[1];
                v = (s32) (v * arg3);
                if (v > 127.0f) {
                    r = 127.0f;
                } else if (v < -128.0f) {
                    r = -128.0f;
                } else {
                    r = v;
                }
                D_main_bss_80130DB0[y][x] = r;
            }
        }
    }
}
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
    } while ((s32) p < (s32) (arg0 + 5));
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
    u32 flags;     /* 0x0C */
    u8 pad10[0x13];
    u8 unk23;      /* 0x23 */
} gGameSettings;
void buildGridCellMesh(struct GridMesh *);

extern void *D_main_bss_80136E1C;
extern u16 D_main_bss_80130C4C;
struct GridMesh *getGridCellValueAt(s32, s32, s32);
void processGridCellByDistance(struct GridMesh *, f32);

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
    s32 idx;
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
    wd = D_main_bss_80136DC0.width;
    base = D_main_bss_80136DC0.tile_indices;
    if (D_main_bss_80132DB0 < 0) {
        tile = base;
        clip = 1;
    } else if (D_main_bss_80132DB0 >= wd) {
        tile = base;
        tile += wd - 1;
        clip = 1;
    } else {
        tile = base;
        tile += D_main_bss_80132DB0;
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
            idx = x + row * 64;
            hi = &D_main_bss_80130DB0[0][idx];
            if (*hi == -0x80 && D_main_bss_80131DB0[0][idx] == *hi) {
                goto empty;
            }
            t = &D_main_bss_80136DC0.tiles[*tile & 0x1FFF];
            if (*hi < t->min_height || t->max_height < *(lo = &D_main_bss_80131DB0[0][idx])) {
                D_main_bss_80131DB0[0][idx] = 0x7F;
                *hi = 0x7F;
                D_main_bss_80132DC0[row][x] = NULL;
                goto next;
            }
            node = &((struct GridNode *) D_main_bss_80136E1C)[count];
            count++;
            if (count >= D_main_bss_80130C4C) {
                break;
            }
            if ((node->mesh = getGridCellValueAt(x + D_main_bss_80132DB0, row + D_main_bss_80132DB8, 1)) != NULL) {
                node->col = x;
                node->row = row;
                node->dist = (dx * dx) + (dz * dz);
                processGridCellByDistance(node->mesh, 1.0f);
            }
            if (node->mesh == NULL) {
                count--;
                *lo = 0x7E;
                *hi = 0x7E;
                D_main_bss_80132DC0[row][x] = NULL;
                goto next;
            }
            D_main_bss_80132DC0[row][x] = node;
            face = &node->mesh->face;
            face->posX = (((f32) (x + D_main_bss_80132DB0) * 2.0f + D_main_bss_80136DC0.unk20[0]) - arg1[0]) * 512.0f * 0.5f;
            face->posZ = (((f32) (row + D_main_bss_80132DB8) * 2.0f + D_main_bss_80136DC0.unk2C[0]) - arg1[2]) * 512.0f * 0.5f;
            face->posY = 0;
            face->lod[0] = 0;
            if (last == NULL) {
                first = node;
                first->prev = NULL;
                first->next = NULL;
            } else {
                d = node->dist;
                if (last->dist < d) {
                    while (last->next != NULL) {
                        if (d <= last->next->dist) {
                            break;
                        }
                        last = last->next;
                    }
                    v = last->next;
                    node->next = v;
                    if (v != NULL) {
                        v->prev = node;
                    } else {
                        first = node;
                    }
                    node->prev = last;
                    last->next = node;
                } else {
                    while (last->prev != NULL) {
                        if (last->prev->dist <= d) {
                            break;
                        }
                        last = last->prev;
                    }
                    v = last->prev;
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
            } else if (D_main_bss_80132DB0 >= D_main_bss_80136DC0.width) {
                tile = D_main_bss_80136DC0.tile_indices + (D_main_bss_80136DC0.width - 1);
            } else {
                tile = D_main_bss_80136DC0.tile_indices + D_main_bss_80132DB0;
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
            if (row > 0 && (g = D_main_bss_80132DC0[row - 1][lod]) != NULL && g->mesh->face.lod[0] == 2) {
                face->lod[0] = face->lod[1] = face->lod[2] = face->lod[3] = face->lod[4] = 1;
                face->blend[0] = face->blend[1] = face->blend[2] = face->blend[3] = face->blend[4] = 0;
            } else if (row < D_main_bss_80132DBC - 1 && (g = D_main_bss_80132DC0[row + 1][lod]) != NULL && g->mesh->face.lod[0] == 2) {
                face->lod[0] = face->lod[1] = face->lod[2] = face->lod[3] = face->lod[4] = 1;
                face->blend[0] = face->blend[1] = face->blend[2] = face->blend[3] = face->blend[4] = 0;
            } else if (lod > 0 && (g = D_main_bss_80132DC0[row][lod - 1]) != NULL && g->mesh->face.lod[0] == 2) {
                face->lod[0] = face->lod[1] = face->lod[2] = face->lod[3] = face->lod[4] = 1;
                face->blend[0] = face->blend[1] = face->blend[2] = face->blend[3] = face->blend[4] = 0;
            } else if (lod < D_main_bss_80132DB4 - 1 && (g = D_main_bss_80132DC0[row][lod + 1]) != NULL && g->mesh->face.lod[0] == 2) {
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

struct Mat4x3Box {
    Mat4x3 m;
};

f32 sinf(f32);
f32 cosf(f32);
void recycleGridCellToFreeList(void);
extern u8 *D_main_bss_80138D1C;
extern Vec3f D_main_bss_80130C10[5];
extern s32 D_main_bss_80137A50;
extern s32 D_main_bss_80137A60;
extern s32 D_main_bss_80137A68[2];
extern s32 D_main_bss_80137A74;
extern u32 D_main_bss_8013889C;
extern f32 D_main_8009DEAC;
extern f32 D_main_8009DEB0;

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
    a = sinf(a) / cosf(a);
    v[2] = 3.0f / a;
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

int sprintf(char *, const char *, ...);
s32 get_asset_size_extra(s32, char *);
s32 findAssetAcrossSegments(OSId, void *, s32, char *, u16);
u8 setupAssetDma(OSId, void *, void *, u32, u32, void *);
s32 teardownAssetDma(OSId, void *);
s32 scaleObjectPosToGridUnits(void *, s32);
s32 getLevelTimeLimit(void);
extern s32 D_main_bss_80137CFC;
extern OSId D_main_bss_80138920;

/* The lighting block as an array: the global light at 0x0C is light 0. */
struct LightingView {
    u32 count;                      /* 0x00 */
    struct rgba shadow;             /* 0x04 */
    struct rgba world;              /* 0x08 */
    struct light_object lights[1];  /* 0x0C */
};

struct LevelLight {
    struct LevelLight *next; /* 0x00 */
    struct LevelLight *prev; /* 0x04 */
    u8 active;               /* 0x08 */
    u8 pad09[0xF];
    Vec3f pos;               /* 0x18 */
    Vec3f dir;               /* 0x24 */
    u8 pad30[0x28];
}; // size 0x58

extern struct LevelLight D_main_bss_80136E20[4];
extern struct LevelLight *D_main_bss_80138D24;
extern Vec3f D_main_bss_80136FB0;

#define LIGHTS (((struct LightingView *) hmpFile->light_data)->lights)

/*
 * arg0 is `const`: that marks its stack home read-only, so sched2 may hoist the reload of arg0 above the
 * last D_main_bss_80136FB0 store (needed to match). Variables with several roles, as the target's
 * registers show: `size` is also the tile roughness sum, `i` also the asset handle, `n` also the row.
 * The header declares two parameters; loadLevelAssets passes a third, unused one.
 */
s32 load_level_hmp(const s32 arg0, char *arg1) {
    char path[40];
    Vec3f v;
    s32 size;
    s32 i;
    s32 count;
    s32 n;
    s32 pass;
    s32 c;
    s32 d;
    s32 tiles;
    f32 x;
    f32 z;

    sprintf(path, "%s/hmp", arg1);
    size = get_asset_size_extra(D_main_bss_80137CFC, path);
    hmpFile = rs_malloc(size, 0);
    i = findAssetAcrossSegments(D_main_bss_80138920, NULL, D_main_bss_80137CFC, path, 0);
    setupAssetDma(D_main_bss_80138920, NULL, (void *) i, 0, size, hmpFile);
    teardownAssetDma(D_main_bss_80138920, (void *) i);
    hmpFile->tiles = (struct hmp_tile *) ((u8 *) hmpFile->tiles + (s32) hmpFile);
    hmpFile->light_data = (struct lighting_data *) ((u8 *) hmpFile->light_data + (s32) hmpFile);
    D_main_bss_80136DC0.tile_indices = hmpFile->tile_indices;
    D_main_bss_80136DC0.tiles = hmpFile->tiles;

    tiles = hmpFile->tile_count;
    for (i = 0; i < tiles; i++) {
        size = 0;
        for (n = 1; n < 4; n++) {
            for (c = 1; c < 4; c++) {
                d = D_main_bss_80136DC0.tiles[i].height_values[n * 5 + c] - D_main_bss_80136DC0.tiles[i].height_values[(c - 1) + n * 5];
                if (d >= 0) {
                    size += d;
                } else {
                    size += D_main_bss_80136DC0.tiles[i].height_values[(c - 1) + n * 5] - D_main_bss_80136DC0.tiles[i].height_values[n * 5 + c];
                }
                d = D_main_bss_80136DC0.tiles[i].height_values[n * 5 + c] - D_main_bss_80136DC0.tiles[i].height_values[(c + 1) + n * 5];
                if (d >= 0) {
                    size += d;
                } else {
                    size += D_main_bss_80136DC0.tiles[i].height_values[(c + 1) + n * 5] - D_main_bss_80136DC0.tiles[i].height_values[n * 5 + c];
                }
                d = D_main_bss_80136DC0.tiles[i].height_values[n * 5 + c] - D_main_bss_80136DC0.tiles[i].height_values[c + (n - 1) * 5];
                if (d >= 0) {
                    size += d;
                } else {
                    size += D_main_bss_80136DC0.tiles[i].height_values[c + (n - 1) * 5] - D_main_bss_80136DC0.tiles[i].height_values[n * 5 + c];
                }
                d = D_main_bss_80136DC0.tiles[i].height_values[n * 5 + c] - D_main_bss_80136DC0.tiles[i].height_values[c + (n + 1) * 5];
                if (d >= 0) {
                    size += d;
                } else {
                    size += D_main_bss_80136DC0.tiles[i].height_values[c + (n + 1) * 5] - D_main_bss_80136DC0.tiles[i].height_values[n * 5 + c];
                }
            }
        }
        if (size < 20) {
            D_main_bss_80136DC0.tiles[i].flags |= 1;
        }
    }

    x = hmpFile->floats[0];
    D_main_bss_80136DC0.unk20[0] = x;
    D_main_bss_80136DC0.unk20[1] = x + hmpFile->width * 2.0f;
    z = hmpFile->floats[2];
    D_main_bss_80136DC0.unk2C[0] = z;
    D_main_bss_80136DC0.unk2C[1] = z + hmpFile->height * 2.0f;
    D_main_bss_80136DC0.unk20[2] = hmpFile->width * 2.0f;
    D_main_bss_80136DC0.unk2C[2] = hmpFile->height * 2.0f;
    D_main_bss_80136DC0.width = hmpFile->width;
    D_main_bss_80136DC0.height = hmpFile->height;
    D_main_bss_80136DC0.unk10 = hmpFile->scales[1] * 256.0f;
    D_main_bss_80136DC0.unk14[0] = x;
    D_main_bss_80136DC0.unk14[1] = hmpFile->floats[1];
    D_main_bss_80136DC0.unk14[2] = z;
    D_main_bss_80136DC0.unk08 = rs_malloc(D_main_bss_80136DC0.width * D_main_bss_80136DC0.height * 2, 0);
    for (i = 0; i < D_main_bss_80136DC0.width * D_main_bss_80136DC0.height; i++) {
        D_main_bss_80136DC0.unk08[i] = 0xFFFF;
    }
    for (i = 0; i < D_main_bss_80136DC0.width * D_main_bss_80136DC0.height; i++) {
        if (D_main_bss_80136DC0.tiles[D_main_bss_80136DC0.tile_indices[i] & 0x1FFF].flags & 1) {
            D_main_bss_80136DC0.tile_indices[i] |= 0x8000;
        }
    }

    sprintf(path, "%s_TEX", arg1);
    size = get_asset_size_extra(D_main_bss_80137CFC, path);
    D_main_bss_80136DC0.tex_pointer = rs_malloc(size, 0);
    i = findAssetAcrossSegments(D_main_bss_80138920, NULL, D_main_bss_80137CFC, path, 0);
    setupAssetDma(D_main_bss_80138920, NULL, (void *) i, 0, size, D_main_bss_80136DC0.tex_pointer);
    teardownAssetDma(D_main_bss_80138920, (void *) i);
    for (i = 0; i < hmpFile->texture_count; i++) {
        ((u16 *) D_main_bss_80136DC0.tex_pointer)[(i << 1) | 1] = 0xFFFF;
    }

    pass = 0;
    n = 0;
    count = 0;
    populateCraftSelectGrid(hmpFile->texture_count);
    for (; pass < 2; pass++) {
        for (i = 0; i < (s32) hmpFile->light_data->light_object_count; i++) {
            if (LIGHTS[i].active == 0) {
                if (LIGHTS[i].unk0F != 0 && gGameSettings.unk23 == 0) {
                    continue;
                }
                if (n > 0 || pass != 0) {
                    continue;
                }
                normalize_vector(LIGHTS[i].location);
                if (LIGHTS[i].mode != 0) {
                    LIGHTS[i].rgb_intensity[0] = -LIGHTS[i].rgb_intensity[0];
                    LIGHTS[i].rgb_intensity[1] = -LIGHTS[i].rgb_intensity[1];
                    LIGHTS[i].rgb_intensity[2] = -LIGHTS[i].rgb_intensity[2];
                }
                if (arg0 == 0) {
                    D_main_bss_80136E20[n].next = NULL;
                    if (n == 0) {
                        D_main_bss_80136E20[0].prev = NULL;
                    } else {
                        D_main_bss_80136E20[n].prev = &D_main_bss_80136E20[n - 1];
                        D_main_bss_80136E20[n - 1].next = &D_main_bss_80136E20[n];
                    }
                    D_main_bss_80136E20[n].active = 1;
                    D_main_bss_80136E20[n].pos[0] = LIGHTS[i].location[0];
                    D_main_bss_80136E20[n].pos[1] = LIGHTS[i].location[1];
                    D_main_bss_80136E20[n].pos[2] = LIGHTS[i].location[2];
                    v[0] = LIGHTS[i].rgb_intensity[0] / 255.0f;
                    v[1] = LIGHTS[i].rgb_intensity[1] / 255.0f;
                    v[2] = LIGHTS[i].rgb_intensity[2] / 255.0f;
                    normalize_vector(v);
                    D_main_bss_80136E20[n].dir[0] = v[0];
                    D_main_bss_80136E20[n].dir[1] = v[1];
                    D_main_bss_80136E20[n].dir[2] = v[2];
                }
                D_main_bss_80136DC0.lights[n++] = &LIGHTS[i];
            } else if (LIGHTS[i].active == 1) {
                if (LIGHTS[i].mode != 0 && pass == 1) {
                    LIGHTS[i].rgb_intensity[0] = -LIGHTS[i].rgb_intensity[0];
                    LIGHTS[i].rgb_intensity[1] = -LIGHTS[i].rgb_intensity[1];
                    LIGHTS[i].rgb_intensity[2] = -LIGHTS[i].rgb_intensity[2];
                }
                if (pass == 0) {
                    count += scaleObjectPosToGridUnits(&LIGHTS[i], 0);
                } else {
                    scaleObjectPosToGridUnits(&LIGHTS[i], 1);
                }
            }
        }
        if (pass == 0) {
            allocAndInitDoublyLinkedNodePool12(count + D_main_bss_80130C4C + getLevelTimeLimit());
            if (count == 0) {
                break;
            }
        }
    }
    if (n < 4) {
        D_main_bss_80136DC0.lights[n] = NULL;
    }
    D_main_bss_80136DC0.rgb[0] = hmpFile->light_data->terrain_shadow_color.r;
    D_main_bss_80136DC0.rgb[1] = hmpFile->light_data->terrain_shadow_color.g;
    D_main_bss_80136DC0.rgb[2] = hmpFile->light_data->terrain_shadow_color.b;
    D_main_bss_80136FB0[0] = hmpFile->light_data->world_light_color.r / 255.0f;
    D_main_bss_80136FB0[1] = hmpFile->light_data->world_light_color.g / 255.0f;
    D_main_bss_80136FB0[2] = hmpFile->light_data->world_light_color.b / 255.0f;
    if (arg0 == 0) {
        if (n < 4) {
            D_main_bss_80136E20[n].next = NULL;
            if (n == 0) {
                D_main_bss_80136E20[0].prev = NULL;
            } else {
                D_main_bss_80136E20[n].prev = &D_main_bss_80136E20[n - 1];
                D_main_bss_80136E20[n - 1].next = &D_main_bss_80136E20[n];
            }
            D_main_bss_80136E20[n].active = 0;
            D_main_bss_80136E20[n].dir[0] = 0.5f;
            D_main_bss_80136E20[n].dir[1] = 0.5f;
            D_main_bss_80136E20[n].dir[2] = 0.5f;
            n++;
        }
        if (n > 0) {
            D_main_bss_80138D24 = D_main_bss_80136E20;
        }
    }
    return 1;
}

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

s32 getLevelCutsceneActorCallbackPrimary(void);
s32 getLevelCutsceneActorCallbackSecondary(void);
u8 isCameraTransitionIdle(void);
s32 requestViFeatureChange(s32);
s32 beginSceneRenderFrame(s32);
s32 cinematicSplineWalkerNpcHandler(void *, u16, void *);
extern s32 D_8010CA1C;
extern s32 D_main_bss_80130B50;
extern u8 D_main_bss_80138838;
extern struct CameraHolder D_main_bss_80138D18;
extern u8 D_main_bss_80130B39;
extern u8 D_main_bss_80136E18[3];
extern f32 D_main_bss_80136FBC;
extern s32 D_main_bss_80138898;
extern s32 D_main_bss_80138928;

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
            clearStructPair2C30((struct meshdef1 *)&s->unk4C);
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
            clearStructPair2C30((struct meshdef1 *)&s->unkA8);
            s->unk0C = 0;
            s->unk08 = 0;
            s->prev = NULL;
            s->next = NULL;
            s->unk10 = &s->unk4C;
            s->unk14 = 0;
            clearVec4QuadStruct(s->mtx);
            applyScaleToMat3x4(s->mtx, 1.0f, D_main_bss_80136DD0 * 0.0625f, 1.0f);
            s->unk108 = 0;
            s->unk104 = spawnNpcOfType((npc_update)cinematicSplineWalkerNpcHandler, NULL, 4, 100);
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
                *(void **) ((u8 *) s + 0x6C) = cell; // needed to match: a non-struct store keeps it ahead of the D_main_bss_80136DD0 load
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

extern struct hmp_tile *D_main_bss_80136DC4;
void rs_free(void *);

void computeGridTileEdgeAdjacencyMasks(void) {
    u8 *masks;
    u16 *p;
    s32 x;
    s32 y;
    s32 i;
    s32 m;
    u16 v;
    u8 flags;
    struct hmp_tile *t;
    s32 a;
    s32 d;
    s32 b;
    s32 c;

    masks = rs_malloc(hmpFile->tile_count, 0);
    rs_memset(masks, 0xFF, hmpFile->tile_count);
    p = D_main_bss_80136DC0.tile_indices;
    for (y = 0; y < D_main_bss_80136DC0.height; y++) {
        for (x = 0; x < D_main_bss_80136DC0.width; x++, p++) {
            m = masks[*p & 0x1FFF];
            if (x > 0) {
                v = D_main_bss_80136DC0.tile_indices[y * D_main_bss_80136DC0.width + x - 1];
                if (!(v & 0xC000)) {
                    m &= ~0x10;
                }
                if (!(v & 0x8000)) {
                    m &= ~1;
                }
            }
            if (x < D_main_bss_80136DC0.width - 1) {
                v = D_main_bss_80136DC0.tile_indices[y * D_main_bss_80136DC0.width + x + 1];
                if (!(v & 0xC000)) {
                    m &= ~0x20;
                }
                if (!(v & 0x8000)) {
                    m &= ~2;
                }
            }
            if (y > 0) {
                v = D_main_bss_80136DC0.tile_indices[x + (y - 1) * D_main_bss_80136DC0.width];
                if (!(v & 0xC000)) {
                    m &= ~0x40;
                }
                if (!(v & 0x8000)) {
                    m &= ~4;
                }
            }
            if (y < D_main_bss_80136DC0.height - 1) {
                v = D_main_bss_80136DC0.tile_indices[x + (y + 1) * D_main_bss_80136DC0.width];
                if (!(v & 0xC000)) {
                    m &= ~0x80;
                }
                if (!(v & 0x8000)) {
                    m &= ~0x80;
                }
            }
            masks[*p & 0x1FFF] = m;
        }
    }
    for (i = 0, t = D_main_bss_80136DC4; i < hmpFile->tile_count; i++, t++) {
        flags = t->flags;
        m = masks[i];
        if (flags & 0x18) {
            continue;
        }
        if (flags & 2) {
            if (m & 0x40) {
                t->height_values[1] = t->height_values[0] + (t->height_values[2] - t->height_values[0]) / 2;
                t->height_values[3] = t->height_values[2] + (t->height_values[4] - t->height_values[2]) / 2;
            }
            if (m & 0x10) {
                t->height_values[5] = t->height_values[0] + (t->height_values[10] - t->height_values[0]) / 2;
                t->height_values[15] = t->height_values[10] + (t->height_values[20] - t->height_values[10]) / 2;
            }
            if (m & 0x20) {
                t->height_values[9] = t->height_values[4] + (t->height_values[14] - t->height_values[4]) / 2;
                t->height_values[19] = t->height_values[14] + (t->height_values[24] - t->height_values[14]) / 2;
            }
            if (m & 0x80) {
                t->height_values[21] = t->height_values[20] + (t->height_values[22] - t->height_values[20]) / 2;
                t->height_values[23] = t->height_values[22] + (t->height_values[24] - t->height_values[22]) / 2;
            }
            t->height_values[6] = t->height_values[0] + (t->height_values[12] - t->height_values[0]) / 2;
            t->height_values[7] = t->height_values[2] + (t->height_values[12] - t->height_values[2]) / 2;
            t->height_values[8] = t->height_values[2] + (t->height_values[14] - t->height_values[2]) / 2;
            t->height_values[11] = t->height_values[10] + (t->height_values[12] - t->height_values[10]) / 2;
            t->height_values[13] = t->height_values[12] + (t->height_values[14] - t->height_values[12]) / 2;
            t->height_values[16] = t->height_values[10] + (t->height_values[22] - t->height_values[10]) / 2;
            t->height_values[17] = t->height_values[12] + (t->height_values[22] - t->height_values[12]) / 2;
            t->height_values[18] = t->height_values[12] + (t->height_values[24] - t->height_values[12]) / 2;
        } else if (flags & 1) {
            if (m & 4) {
                a = t->height_values[0];
                d = t->height_values[4] - a;
                t->height_values[1] = a + d / 4;
                t->height_values[2] = a + d / 2;
                t->height_values[3] = a + (d * 3) / 4;
            }
            if (m & 2) {
                a = t->height_values[4];
                d = t->height_values[24] - a;
                t->height_values[9] = a + d / 4;
                t->height_values[14] = a + d / 2;
                t->height_values[19] = a + (d * 3) / 4;
            }
            if (m & 1) {
                a = t->height_values[0];
                d = t->height_values[20] - a;
                t->height_values[5] = a + d / 4;
                t->height_values[10] = a + d / 2;
                t->height_values[15] = a + (d * 3) / 4;
            }
            if (m & 8) {
                a = t->height_values[20];
                d = t->height_values[24] - a;
                t->height_values[21] = a + d / 4;
                t->height_values[22] = a + d / 2;
                t->height_values[23] = a + (d * 3) / 4;
            }
            a = t->height_values[0];
            d = t->height_values[24] - a;
            t->height_values[6] = a + d / 4;
            t->height_values[12] = a + d / 2;
            t->height_values[18] = a + (d * 3) / 4;
            b = (t->height_values[24] - t->height_values[4]) / 4 + t->height_values[4];
            a = t->height_values[6];
            d = b - a;
            t->height_values[7] = a + d / 3;
            t->height_values[8] = a + (d * 2) / 3;
            t->height_values[13] = t->height_values[12] + (((t->height_values[24] - t->height_values[4]) / 2 + t->height_values[4]) - t->height_values[12]) / 2;
            c = t->height_values[18];
            a = ((t->height_values[20] - t->height_values[0]) * 3) / 4 + t->height_values[0];
            d = c - a;
            t->height_values[16] = a + d / 3;
            t->height_values[17] = a + (d * 2) / 3;
            a = (t->height_values[20] - t->height_values[0]) / 2 + t->height_values[0];
            t->height_values[11] = a + (t->height_values[12] - a) / 2;
        }
    }
    rs_free(masks);
}

void allocAndInitGridCellArray(s32);
void copyLevelConfigColorTriple(u8 *);
u16 load_full_header_image(char *);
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

INCLUDE_ASM("asm/nonmatchings/main/terrain_grid_raster", fake_func_800457CC);
