#include "common.h"

#include "main/4A300.h"
#include "hmp.h"
#include "main/3F160.h"
#include "main/42AF0.h"

typedef struct GridCell {
    /* 0x00 */ u16 unk0;
    /* 0x02 */ u16 next;
    /* 0x04 */ u16 unk4;
    /* 0x06 */ u16 unk6;
    /* 0x08 */ u16 unk8;
    /* 0x0A */ u16 tiles[5];
    /* 0x14 */ u16 flags;
    /* 0x16 */ u16 unk16;
    /* 0x18 */ s16 x;
    /* 0x1A */ s16 z;
    /* 0x1C */ u16 unk1C;
    /* 0x1E */ u16 unk1E;
    /* 0x20 */ u8 pad20[0x30 - 0x20];
    /* 0x30 */ u8 unk30;
    /* 0x31 */ u8 pad31[0x44 - 0x31];
    /* 0x44 */ s8 *heights;
    /* 0x48 */ void *unk48;
    /* 0x4C */ u8 pad4C[0x54 - 0x4C];
    /* 0x54 */ u8 unk54[0xB8 - 0x54];
} GridCell; // size 0xB8

extern u16 *D_main_bss_80137A4C;
extern u16 D_main_bss_80137A58;
extern Vec3f *D_main_bss_80137A54;
extern GridCell *D_main_bss_80137A5C;
extern struct hmp_context D_main_bss_80136DC0;

void *buildGridCellLabel(GridCell *);
void emitGridCellTileStrip(GridCell *, struct hmp_context *);
void emitGridCellTileStripAdjacent(GridCell *, struct hmp_context *);
void emitGridCellTileStripDiagonal(GridCell *, struct hmp_context *);
void mapCellGeometryToGridSpace(GridCell *);
float sqrtf(float);

static inline f32 sqrtf_inline(f32 x) {
    f32 r;
    __asm__("sqrt.s %0, %1" : "=f"(r) : "f"(x));
    return r;
}

s32 flushPendingGridCellTiles(void) {
    GridCell *cell;
    s32 i;

    cell = &D_main_bss_80137A5C[D_main_bss_80137A5C[3].next];
    while (D_main_bss_80137A58 < 10) {
        if (cell->unk16 == 4) {
            return 0;
        }
        if ((cell->unk6 == 0xFFFF || cell->unk8 != 0xFFFF) && !(cell->flags & 0x40) && cell->tiles[0] != 0) {
            for (i = 0; cell->tiles[i] != 0; i++) {
                if (i >= 5) {
                    break;
                }
                D_main_bss_80137A4C[D_main_bss_80137A58++] = cell->tiles[i];
                cell->tiles[i] = 0;
            }
            cell->flags |= 3;
        }
        cell = &D_main_bss_80137A5C[cell->next];
    }
    return 1;
}

typedef struct DebrisData {
    /* 0x00 */ f32 color[3];
    /* 0x0C */ u8 unkC;
    /* 0x0D */ u8 unkD;
    /* 0x0E */ u8 unkE;
    /* 0x0F */ u8 unkF;
    /* 0x10 */ f32 pos[3];
    /* 0x1C */ f32 radius;
    /* 0x20 */ u16 cells[64];
    /* 0xA0 */ u32 flags;
    /* 0xA4 */ u8 *frames;
    /* 0xA8 */ u8 frameStart;
    /* 0xA9 */ u8 frameEnd;
    /* 0xAC */ f32 rate;
    /* 0xB0 */ f32 frame;
} DebrisData;

typedef struct DebrisMsg {
    /* 0x00 */ f32 pos[3];
    /* 0x0C */ f32 radius;
    /* 0x10 */ u16 flags;
    /* 0x12 */ u16 unk12;
    /* 0x14 */ u8 *frames;
    /* 0x18 */ u8 frameStart;
    /* 0x19 */ u8 frameEnd;
    /* 0x1C */ f32 rate;
} DebrisMsg;

extern u16 D_main_bss_80136FC0;
extern struct hmp_related_linked_list *gDoublyLinkedNodePool12;
extern u16 D_main_bss_80139596;
void getGridCellFromWorldPos(DebrisData *, u16 *);

void emitGridCellTileStrip(GridCell *cell, struct hmp_context *ctx) {
    s32 idx;
    s8 *c;
    s8 *left;
    s8 *right;
    s8 *up;
    s8 *down;
    Vec3f *n;
    f32 h;
    f32 hSq;
    f32 dx, dz, len;

    idx = cell->x + cell->z * ctx->width;
    c = ctx->tiles[ctx->tile_indices[idx] & 0x1FFF].height_values;
    h = 256.0f / ctx->unk10;
    if (cell->tiles[0] == 0) {
        if (D_main_bss_80137A58 == 0 && flushPendingGridCellTiles() == 0) {
            return;
        }
        cell->tiles[0] = D_main_bss_80137A4C[--D_main_bss_80137A58];
    }
    n = &D_main_bss_80137A54[cell->tiles[0]];
    if (cell->x > 0) {
        left = ctx->tiles[ctx->tile_indices[idx - 1] & 0x1FFF].height_values;
    } else {
        left = ctx->tiles[ctx->tile_indices[idx] & 0x1FFF].height_values;
    }
    if (cell->x < ctx->width - 1) {
        right = ctx->tiles[ctx->tile_indices[idx + 1] & 0x1FFF].height_values;
    } else {
        right = ctx->tiles[ctx->tile_indices[idx] & 0x1FFF].height_values;
    }
    if (cell->z > 0) {
        up = ctx->tiles[ctx->tile_indices[idx - ctx->width] & 0x1FFF].height_values;
    } else {
        up = ctx->tiles[ctx->tile_indices[idx] & 0x1FFF].height_values;
    }
    if (cell->z < ctx->height - 1) {
        down = ctx->tiles[ctx->tile_indices[idx + ctx->width] & 0x1FFF].height_values;
    } else {
        down = ctx->tiles[ctx->tile_indices[idx] & 0x1FFF].height_values;
    }
    hSq = h * h;

    dx = left[3] - c[1];
    dz = up[15] - c[5];
    len = sqrtf_inline(dx * dx + hSq + dz * dz);
    n[0][0] = dx / len;
    n[0][1] = h / len;
    n[0][2] = dz / len;

    dx = c[3] - right[1];
    dz = up[19] - c[9];
    len = sqrtf_inline(dx * dx + hSq + dz * dz);
    n[1][0] = dx / len;
    n[1][1] = h / len;
    n[1][2] = dz / len;

    dx = left[23] - c[21];
    dz = c[15] - down[5];
    len = sqrtf_inline(dx * dx + hSq + dz * dz);
    n[2][0] = dx / len;
    n[2][1] = h / len;
    n[2][2] = dz / len;

    dx = c[23] - right[21];
    dz = c[19] - down[9];
    len = sqrtf_inline(dx * dx + hSq + dz * dz);
    n[3][0] = dx / len;
    n[3][1] = h / len;
    n[3][2] = dz / len;

    cell->flags = (cell->flags & ~3) | 2;
}

void emitGridCellTileStripAdjacent(GridCell *cell, struct hmp_context *ctx) {
    s32 idx;
    s8 *c;
    s8 *left;
    s8 *right;
    s8 *up;
    s8 *down;
    Vec3f *n;
    f32 h;
    f32 hSq;
    f32 dx, dz, len;

    idx = cell->x + cell->z * ctx->width;
    c = ctx->tiles[ctx->tile_indices[idx] & 0x1FFF].height_values;
    h = 256.0f / ctx->unk10;
    if (cell->tiles[1] == 0) {
        if (D_main_bss_80137A58 == 0 && flushPendingGridCellTiles() == 0) {
            return;
        }
        cell->tiles[1] = D_main_bss_80137A4C[--D_main_bss_80137A58];
    }
    n = &D_main_bss_80137A54[cell->tiles[1]];
    if (cell->x > 0) {
        left = ctx->tiles[ctx->tile_indices[idx - 1] & 0x1FFF].height_values;
    } else {
        left = ctx->tiles[ctx->tile_indices[idx] & 0x1FFF].height_values;
    }
    if (cell->x < ctx->width - 1) {
        right = ctx->tiles[ctx->tile_indices[idx + 1] & 0x1FFF].height_values;
    } else {
        right = ctx->tiles[ctx->tile_indices[idx] & 0x1FFF].height_values;
    }
    if (cell->z > 0) {
        up = ctx->tiles[ctx->tile_indices[idx - ctx->width] & 0x1FFF].height_values;
    } else {
        up = ctx->tiles[ctx->tile_indices[idx] & 0x1FFF].height_values;
    }
    if (cell->z < ctx->height - 1) {
        down = ctx->tiles[ctx->tile_indices[idx + ctx->width] & 0x1FFF].height_values;
    } else {
        down = ctx->tiles[ctx->tile_indices[idx] & 0x1FFF].height_values;
    }
    hSq = h * h;

    dx = c[1] - c[3];
    dz = up[17] - c[7];
    len = sqrtf_inline(dx * dx + hSq + dz * dz);
    n[0][0] = dx / len;
    n[0][1] = h / len;
    n[0][2] = dz / len;

    dx = left[13] - c[11];
    dz = c[5] - c[15];
    len = sqrtf_inline(dx * dx + hSq + dz * dz);
    n[1][0] = dx / len;
    n[1][1] = h / len;
    n[1][2] = dz / len;

    dx = c[11] - c[13];
    dz = c[7] - c[17];
    len = sqrtf_inline(dx * dx + hSq + dz * dz);
    n[2][0] = dx / len;
    n[2][1] = h / len;
    n[2][2] = dz / len;

    dx = c[13] - right[11];
    dz = c[9] - c[19];
    len = sqrtf_inline(dx * dx + hSq + dz * dz);
    n[3][0] = dx / len;
    n[3][1] = h / len;
    n[3][2] = dz / len;

    dx = c[21] - c[23];
    dz = c[17] - down[7];
    len = sqrtf_inline(dx * dx + hSq + dz * dz);
    n[4][0] = dx / len;
    n[4][1] = h / len;
    n[4][2] = dz / len;


    cell->flags = (cell->flags & ~3) | 1;
}

INCLUDE_ASM("asm/nonmatchings/main/4A300", emitGridCellTileStripDiagonal);

#if 0
// NON_MATCHING: score 16 - scheduling only: target puts li 1/ptr init for each loop between sqrt and div (ours after the stores, forced by the do-while barrier that stops reload_cse turning sll 1 into sllv) and keeps i++/slti after the stores in the loop
void emitGridCellTileStripDiagonal(GridCell *cell, struct hmp_context *ctx) {
    s32 idx;
    s8 *c;
    s8 *left;
    s8 *right;
    s8 *up;
    s8 *down;
    s8 *p;
    s32 i;
    Vec3f *n;
    f32 h;
    f32 dx, dz, len;

    idx = cell->x + cell->z * ctx->width;
    c = ctx->tiles[ctx->tile_indices[idx] & 0x1FFF].height_values;
    h = 256.0f / ctx->unk10;
    if (cell->tiles[2] == 0) {
        if (D_main_bss_80137A58 < 3 && flushPendingGridCellTiles() == 0) {
            return;
        }
        cell->tiles[2] = D_main_bss_80137A4C[--D_main_bss_80137A58];
        cell->tiles[3] = D_main_bss_80137A4C[--D_main_bss_80137A58];
        cell->tiles[4] = D_main_bss_80137A4C[--D_main_bss_80137A58];
    }
    if (cell->x > 0) {
        left = ctx->tiles[ctx->tile_indices[idx - 1] & 0x1FFF].height_values;
    } else {
        left = ctx->tiles[ctx->tile_indices[idx] & 0x1FFF].height_values;
    }
    if (cell->x < ctx->width - 1) {
        right = ctx->tiles[ctx->tile_indices[idx + 1] & 0x1FFF].height_values;
    } else {
        right = ctx->tiles[ctx->tile_indices[idx] & 0x1FFF].height_values;
    }
    if (cell->z > 0) {
        up = ctx->tiles[ctx->tile_indices[idx - ctx->width] & 0x1FFF].height_values;
    } else {
        up = ctx->tiles[ctx->tile_indices[idx] & 0x1FFF].height_values;
    }
    if (cell->z < ctx->height - 1) {
        down = ctx->tiles[ctx->tile_indices[idx + ctx->width] & 0x1FFF].height_values;
    } else {
        down = ctx->tiles[ctx->tile_indices[idx] & 0x1FFF].height_values;
    }

    dx = left[8] - c[6];
    dz = c[0] - c[10];
    len = sqrtf_inline(dx * dx + h * h + dz * dz);
    n = &D_main_bss_80137A54[cell->tiles[2]];
    n[0][0] = dx / len;
    n[0][1] = h / len;
    n[0][2] = dz / len;
    do {
    } while (0);
    for (i = 1; i < 4; i++) {
        dx = c[i + 4] - c[i + 6];
        dz = c[i + 0] - c[i + 10];
        len = sqrtf_inline(dx * dx + h * h + dz * dz);
        n[i][0] = dx / len;
        n[i][1] = h / len;
        n[i][2] = dz / len;
    }
    dx = c[8] - right[6];
    dz = c[4] - c[14];
    len = sqrtf_inline(dx * dx + h * h + dz * dz);
    n[4][0] = dx / len;
    n[4][1] = h / len;
    n[4][2] = dz / len;

    dx = left[18] - c[16];
    dz = c[10] - c[20];
    len = sqrtf_inline(dx * dx + h * h + dz * dz);
    n = &D_main_bss_80137A54[cell->tiles[3]];
    n[0][0] = dx / len;
    n[0][1] = h / len;
    n[0][2] = dz / len;
    do {
    } while (0);
    for (i = 1; i < 4; i++) {
        dx = c[i + 14] - c[i + 16];
        dz = c[i + 10] - c[i + 20];
        len = sqrtf_inline(dx * dx + h * h + dz * dz);
        n[i][0] = dx / len;
        n[i][1] = h / len;
        n[i][2] = dz / len;
    }
    dx = c[18] - right[16];
    dz = c[14] - c[24];
    len = sqrtf_inline(dx * dx + h * h + dz * dz);
    n[4][0] = dx / len;
    n[4][1] = h / len;
    n[4][2] = dz / len;

    dx = c[0] - c[2];
    dz = up[16] - c[6];
    len = sqrtf_inline(dx * dx + h * h + dz * dz);
    n = &D_main_bss_80137A54[cell->tiles[4]];
    n[0][0] = dx / len;
    n[0][1] = h / len;
    n[0][2] = dz / len;
    dx = c[2] - c[4];
    dz = up[18] - c[8];
    len = sqrtf_inline(dx * dx + h * h + dz * dz);
    n[1][0] = dx / len;
    n[1][1] = h / len;
    n[1][2] = dz / len;
    dx = c[10] - c[12];
    dz = c[6] - c[16];
    len = sqrtf_inline(dx * dx + h * h + dz * dz);
    n[2][0] = dx / len;
    n[2][1] = h / len;
    n[2][2] = dz / len;
    dx = c[12] - c[14];
    dz = c[8] - c[18];
    len = sqrtf_inline(dx * dx + h * h + dz * dz);
    n[3][0] = dx / len;
    n[3][1] = h / len;
    n[3][2] = dz / len;
    dx = c[20] - c[22];
    dz = c[16] - down[6];
    len = sqrtf_inline(dx * dx + h * h + dz * dz);
    n[4][0] = dx / len;
    n[4][1] = h / len;
    n[4][2] = dz / len;

    dx = c[22] - c[24];
    dz = c[18] - down[8];
    len = sqrtf_inline(dx * dx + h * h + dz * dz);
    n = &D_main_bss_80137A54[cell->tiles[0]];
    n[4][0] = dx / len;
    n[4][1] = h / len;
    n[4][2] = dz / len;

    cell->flags &= ~3;
}
#endif

void transformWorldPosToGridSpace(u8 *out, f32 *normal, struct light_object **lights, f32 x, f32 y, f32 z) {
    struct light_object *light;
    struct light_object *sun;
    f32 r, g, b;
    f32 d;
    f32 dot, distSq, t, radius;

    sun = D_main_bss_80136DC0.lights[0];
    dot = normal[0] * sun->location[0] + normal[1] * sun->location[1] + normal[2] * sun->location[2];
    if (dot > 0.0f) {
        r = D_main_bss_80136DC0.rgb[0] + sun->rgb_intensity[0] * dot;
        g = D_main_bss_80136DC0.rgb[1] + sun->rgb_intensity[1] * dot;
        b = D_main_bss_80136DC0.rgb[2] + sun->rgb_intensity[2] * dot;
    } else {
        r = D_main_bss_80136DC0.rgb[0];
        g = D_main_bss_80136DC0.rgb[1];
        b = D_main_bss_80136DC0.rgb[2];
    }
    light = *lights++;
    while (light != NULL) {
        if (light->intesity_boost) {
            distSq = x - light->location[0];
            if (distSq < 0.0f) {
                distSq = -distSq;
            }
            dot = z - light->location[2];
            if (dot < 0.0f) {
                dot = -dot;
            }
            radius = light->size_scale;
            if (!(radius <= distSq) && !(radius <= dot)) {
                if (dot < distSq) {
                    t = 1.0f - distSq / radius;
                } else {
                    t = 1.0f - dot / radius;
                }
                dot = sqrtf_inline(t);
                goto accum;
            }
        } else {
            distSq = x - light->location[0];
            dot = normal[0] * distSq;
            distSq *= distSq;
            d = y - light->location[1];
            dot += normal[1] * d;
            distSq += d * d;
            d = z - light->location[2];
            dot += normal[2] * d;
            distSq += d * d;
            if (0.01f < dot) {
                radius = light->size_scale;
                if (distSq < radius * radius) {
                    if (distSq < 0.0001f) {
                        r += light->rgb_intensity[0];
                        g += light->rgb_intensity[1];
                        b += light->rgb_intensity[2];
                    } else {
                        dot *= 1.0f / sqrtf_inline(distSq) - 1.0f / radius;
accum:
                        r += light->rgb_intensity[0] * dot;
                        g += light->rgb_intensity[1] * dot;
                        b += light->rgb_intensity[2] * dot;
                    }
                }
            }
        }
        light = *lights++;
    }
    if (r >= 256.0f) {
        out[0] = 255;
    } else if (r < 0.0f) {
        out[0] = 0;
    } else {
        out[0] = (u32)r;
    }
    if (g >= 256.0f) {
        out[1] = 255;
    } else if (g < 0.0f) {
        out[1] = 0;
    } else {
        out[1] = (u32)g;
    }
    if (b >= 256.0f) {
        out[2] = 255;
    } else if (b < 0.0f) {
        out[2] = 0;
    } else {
        out[2] = (u32)b;
    }
}

extern f32 D_main_bss_80136DD0;
void transformWorldPosToGridSpace(u8 *out, f32 *normal, struct light_object **lights, f32 x, f32 y, f32 z);

void mapCellGeometryToGridSpace(GridCell *cell) {
    struct light_object *lights[10];
    s32 count;
    s32 n;
    s8 *h;
    Vec3f *nrm;
    f32 fx, fz, hs;

    count = 0;
    if (D_main_bss_80136DC0.unk08 != NULL) {
        n = D_main_bss_80136DC0.unk08[cell->x + cell->z * D_main_bss_80136DC0.width];
        if (n != 0xFFFF) {
            for (n = gDoublyLinkedNodePool12[n & 0x7FFF].next; n != 0xFFFF; n = gDoublyLinkedNodePool12[n].next) {
                if (gDoublyLinkedNodePool12[n].unk04 == 2) {
                    lights[count++] = (struct light_object *)gDoublyLinkedNodePool12[n].ukn08;
                }
                if (count >= 9) {
                    break;
                }
            }
        }
    }
    lights[count] = NULL;
    do { // needed to match: keeps the lights[count] store ahead of the code below
    } while (0);
    hs = D_main_bss_80136DD0 * 0.00390625f * 0.5f;
    nrm = &D_main_bss_80137A54[cell->tiles[0]];
    h = cell->heights;
    fx = cell->x;
    fz = cell->z;
    transformWorldPosToGridSpace(&cell->unk54[0 * 4], *nrm++, lights, fx + 0.0f, h[0] * hs, fz + 0.0f);
    transformWorldPosToGridSpace(&cell->unk54[4 * 4], *nrm++, lights, fx + 1.0f, h[4] * hs, fz + 0.0f);
    transformWorldPosToGridSpace(&cell->unk54[20 * 4], *nrm++, lights, fx + 0.0f, h[20] * hs, fz + 1.0f);
    transformWorldPosToGridSpace(&cell->unk54[24 * 4], *nrm++, lights, fx + 1.0f, h[24] * hs, fz + 1.0f);
    if (cell->unk30 < 2) {
        nrm = &D_main_bss_80137A54[cell->tiles[1]];
        transformWorldPosToGridSpace(&cell->unk54[2 * 4], *nrm++, lights, fx + 0.5f, h[2] * hs, fz + 0.0f);
        transformWorldPosToGridSpace(&cell->unk54[10 * 4], *nrm++, lights, fx + 0.0f, h[10] * hs, fz + 0.5f);
        transformWorldPosToGridSpace(&cell->unk54[12 * 4], *nrm++, lights, fx + 0.5f, h[12] * hs, fz + 0.5f);
        transformWorldPosToGridSpace(&cell->unk54[14 * 4], *nrm++, lights, fx + 1.0f, h[14] * hs, fz + 0.5f);
        transformWorldPosToGridSpace(&cell->unk54[22 * 4], *nrm++, lights, fx + 0.5f, h[22] * hs, fz + 1.0f);
        if (cell->unk30 == 0) {
            nrm = &D_main_bss_80137A54[cell->tiles[2]];
            transformWorldPosToGridSpace(&cell->unk54[5 * 4], *nrm++, lights, fx + 0.0f, h[5] * hs, fz + 0.25f);
            transformWorldPosToGridSpace(&cell->unk54[6 * 4], *nrm++, lights, fx + 0.25f, h[6] * hs, fz + 0.25f);
            transformWorldPosToGridSpace(&cell->unk54[7 * 4], *nrm++, lights, fx + 0.5f, h[7] * hs, fz + 0.25f);
            transformWorldPosToGridSpace(&cell->unk54[8 * 4], *nrm++, lights, fx + 0.75f, h[8] * hs, fz + 0.25f);
            transformWorldPosToGridSpace(&cell->unk54[9 * 4], *nrm++, lights, fx + 1.0f, h[9] * hs, fz + 0.25f);
            nrm = &D_main_bss_80137A54[cell->tiles[3]];
            transformWorldPosToGridSpace(&cell->unk54[15 * 4], *nrm++, lights, fx + 0.0f, h[15] * hs, fz + 0.75f);
            transformWorldPosToGridSpace(&cell->unk54[16 * 4], *nrm++, lights, fx + 0.25f, h[16] * hs, fz + 0.75f);
            transformWorldPosToGridSpace(&cell->unk54[17 * 4], *nrm++, lights, fx + 0.5f, h[17] * hs, fz + 0.75f);
            transformWorldPosToGridSpace(&cell->unk54[18 * 4], *nrm++, lights, fx + 0.75f, h[18] * hs, fz + 0.75f);
            transformWorldPosToGridSpace(&cell->unk54[19 * 4], *nrm++, lights, fx + 1.0f, h[19] * hs, fz + 0.75f);
            nrm = &D_main_bss_80137A54[cell->tiles[4]];
            transformWorldPosToGridSpace(&cell->unk54[1 * 4], *nrm++, lights, fx + 0.25f, h[1] * hs, fz + 0.0f);
            transformWorldPosToGridSpace(&cell->unk54[3 * 4], *nrm++, lights, fx + 0.75f, h[3] * hs, fz + 0.0f);
            transformWorldPosToGridSpace(&cell->unk54[11 * 4], *nrm++, lights, fx + 0.25f, h[11] * hs, fz + 0.5f);
            transformWorldPosToGridSpace(&cell->unk54[13 * 4], *nrm++, lights, fx + 0.75f, h[13] * hs, fz + 0.5f);
            transformWorldPosToGridSpace(&cell->unk54[21 * 4], *nrm++, lights, fx + 0.25f, h[21] * hs, fz + 1.0f);
            nrm = &D_main_bss_80137A54[cell->tiles[0]];
            transformWorldPosToGridSpace(&cell->unk54[23 * 4], nrm[4], lights, fx + 0.75f, h[23] * hs, fz + 1.0f);
        }
    }
}

s32 scaleObjectPosToGridUnits(DebrisData *obj, s32 link) {
    struct hmp_context *ctx;
    struct hmp_tile *tile;
    f32 rr, hs;
    f32 dz, dx, dy, d;
    s32 z0, z1, x0, x1;
    s32 count;
    s32 off;
    s32 idx;
    s32 n;
    s32 head;

    obj->pos[0] *= 0.5f;
    obj->pos[1] *= 0.5f;
    obj->pos[2] *= 0.5f;
    obj->radius *= 0.5f;
    ctx = &D_main_bss_80136DC0;
    rr = obj->radius * obj->radius;
    hs = ctx->unk10 * 0.00390625f * 0.5f;
    count = 0;
    z0 = obj->pos[2] - obj->radius;
    if (z0 < 0) {
        z0 = 0;
    }
    z1 = obj->pos[2] + obj->radius;
    if (z1 >= ctx->height) {
        z1 = ctx->height - 1;
    }
    x1 = obj->pos[0] + obj->radius;
    if (x1 >= ctx->width) {
        x1 = ctx->width - 1;
    }
    if (z0 <= z1) {
    do {
        x0 = obj->pos[0] - obj->radius;
        if (x0 < 0) {
            x0 = 0;
        }
        idx = x0 + z0 * D_main_bss_80136DC0.width;
        off = idx;
        for (; x0 <= x1; x0++) {
            tile = &D_main_bss_80136DC0.tiles[D_main_bss_80136DC0.tile_indices[off] & 0x1FFF];
            dz = obj->pos[2] - z0;
            if (0.0f < dz) {
                dz -= 1.0f;
            }
            dx = obj->pos[0] - x0;
            if (0.0f < dx) {
                dx -= 1.0f;
            }
            dy = tile->min_height * hs - obj->pos[1];
            if (dy < 0.0f) {
                dy = obj->pos[1] - tile->max_height * hs;
                if (dy < 0.0f) {
                    dy = 0.0f;
                }
            }
            d = dx * dx + dy * dy + dz * dz;
            if (obj->unkE != 0 || d < rr) {
                count++;
                if (!link) {
                    continue;
                }
                head = D_main_bss_80136FC0;
                if (head == 0xFFFF) {
                    return count;
                }
                n = gDoublyLinkedNodePool12[head].next;
                if (n != 0xFFFF) {
                    gDoublyLinkedNodePool12[n].prev = gDoublyLinkedNodePool12[head].prev;
                }
                n = gDoublyLinkedNodePool12[head].prev;
                if (n != 0xFFFF) {
                    gDoublyLinkedNodePool12[n].next = gDoublyLinkedNodePool12[head].next;
                } else {
                    D_main_bss_80136FC0 = gDoublyLinkedNodePool12[head].next;
                }
                n = D_main_bss_80136DC0.unk08[off];
                if (n != 0xFFFF) {
                    n &= 0x7FFF;
                    while (gDoublyLinkedNodePool12[n].unk04 != 2) {
                        if (gDoublyLinkedNodePool12[n].next == 0xFFFF) {
                            gDoublyLinkedNodePool12[n].next = head;
                            gDoublyLinkedNodePool12[head].prev = n;
                            n = 0xFFFF;
                            gDoublyLinkedNodePool12[head].next = 0xFFFF;
                            break;
                        }
                        n = gDoublyLinkedNodePool12[n].next;
                    }
                    if (n != 0xFFFF) {
                        gDoublyLinkedNodePool12[head].prev = gDoublyLinkedNodePool12[n].prev;
                        if (gDoublyLinkedNodePool12[head].prev != 0xFFFF) {
                            gDoublyLinkedNodePool12[gDoublyLinkedNodePool12[n].prev].next = head;
                        } else {
                            D_main_bss_80136DC0.unk08[off] = head;
                        }
                        gDoublyLinkedNodePool12[head].next = n;
                        gDoublyLinkedNodePool12[n].prev = head;
                    }
                } else {
                    gDoublyLinkedNodePool12[head].prev = n;
                    gDoublyLinkedNodePool12[head].next = n;
                    D_main_bss_80136DC0.unk08[off] = head;
                }
                gDoublyLinkedNodePool12[head].unk04 = 2;
                gDoublyLinkedNodePool12[head].unk06 = idx;
                gDoublyLinkedNodePool12[head].ukn08 = (u32)obj;
            }
            off++;
            idx++;
        }
    } while (++z0 <= z1);
    }
    if (!link) {
        obj->pos[0] = 2.0f * obj->pos[0];
        obj->pos[1] = 2.0f * obj->pos[1];
        obj->pos[2] = 2.0f * obj->pos[2];
        obj->radius = 2.0f * obj->radius;
    }
    return count;
}


void unpackGridVertexBytes(u8 *out, f32 *normal, struct light_object **lights, u8 *base, f32 x, f32 y, f32 z) {
    struct light_object *light;
    f32 r, g, b;
    f32 d;
    f32 dot, distSq, radius, scale;

    light = *lights++;
    r = base[0];
    g = base[1];
    b = base[2];
    while (light != NULL) {
        distSq = x - light->location[0];
        dot = normal[0] * distSq;
        distSq *= distSq;
        d = y - light->location[1];
        dot += normal[1] * d;
        distSq += d * d;
        d = z - light->location[2];
        dot += normal[2] * d;
        distSq += d * d;
        if (0.01f < dot) {
            radius = light->size_scale;
            if (distSq < radius * radius) {
                if (distSq < 0.0001f) {
                    r += light->rgb_intensity[0];
                    g += light->rgb_intensity[1];
                    b += light->rgb_intensity[2];
                } else {
                    dot *= 1.0f / sqrtf_inline(distSq) - 1.0f / radius;
                    r += light->rgb_intensity[0] * dot;
                    g += light->rgb_intensity[1] * dot;
                    b += light->rgb_intensity[2] * dot;
                }
            }
        }
        light = *lights++;
    }
    if (r >= 256.0f) {
        out[0] = 255;
    } else if (r < 0.0f) {
        out[0] = 0;
    } else {
        out[0] = (u32)r;
    }
    if (g >= 256.0f) {
        out[1] = 255;
    } else if (g < 0.0f) {
        out[1] = 0;
    } else {
        out[1] = (u32)g;
    }
    if (b >= 256.0f) {
        out[2] = 255;
    } else if (b < 0.0f) {
        out[2] = 0;
    } else {
        out[2] = (u32)b;
    }
}

extern u8 (*D_main_bss_80137A50)[100];
extern s32 D_main_bss_80137A74;

void buildGridCellMesh(GridCell *cell) {
    GridCell *other;
    struct light_object *lights[9];
    s32 count;
    s32 n;
    u16 mode;
    u8 *base;
    u8 *mesh;
    s8 *h;
    Vec3f *nrm;
    f32 fx, fz, hs;

    if (cell->flags & 0x20) {
        if (cell->flags & 0x40) {
            cell->unk48 = buildGridCellLabel(cell);
            return;
        }
        other = &D_main_bss_80137A5C[cell->unk8];
        if (!(other->flags & 0x40)) {
            mode = other->flags & 3;
            if (mode == 0) {
                cell->unk48 = other->unk54;
                return;
            }
            if (other->unk30 < 3 && mode == 3) {
                emitGridCellTileStrip(other, &D_main_bss_80136DC0);
            }
            if (other->unk30 < 2 && (other->flags & 3) == 2) {
                emitGridCellTileStripAdjacent(other, &D_main_bss_80136DC0);
            }
            if (other->unk30 == 0) {
                emitGridCellTileStripDiagonal(other, &D_main_bss_80136DC0);
            }
            mapCellGeometryToGridSpace(other);
        }
        cell->unk48 = other->unk54;
        return;
    }
    if (!(cell->flags & 0x40)) {
        mode = cell->flags & 3;
        if (cell->unk30 < mode) {
            if (cell->unk30 < 3 && mode == 3) {
                emitGridCellTileStrip(cell, &D_main_bss_80136DC0);
            }
            if (cell->unk30 < 2 && (cell->flags & 3) == 2) {
                emitGridCellTileStripAdjacent(cell, &D_main_bss_80136DC0);
            }
            if (cell->unk30 == 0) {
                emitGridCellTileStripDiagonal(cell, &D_main_bss_80136DC0);
            }
            mapCellGeometryToGridSpace(cell);
            cell->unk54[3] = 1;
        }
    }
    base = cell->unk54;
    if (cell->flags & 0xC0) {
        base = buildGridCellLabel(cell);
    }
    n = gDoublyLinkedNodePool12[cell->unk1E].next;
    if (n == 0xFFFF || gDoublyLinkedNodePool12[n].unk04 != 1) {
        cell->unk48 = base;
        return;
    }
    if (D_main_bss_80137A74 <= 0) {
        cell->unk48 = cell->unk54;
        return;
    }
    D_main_bss_80137A74--;
    mesh = D_main_bss_80137A50[D_main_bss_80137A74];
    cell->unk48 = mesh;
    count = 0;
    do {
        lights[count++] = (struct light_object *)gDoublyLinkedNodePool12[n].ukn08;
        n = gDoublyLinkedNodePool12[n].next;
    } while (n != 0xFFFF && gDoublyLinkedNodePool12[n].unk04 == 1 && count < 8);
    lights[count] = NULL;
    fx = cell->x;
    hs = D_main_bss_80136DD0 * 0.00390625f * 0.5f;
    h = cell->heights;
    fz = cell->z;
    nrm = &D_main_bss_80137A54[cell->tiles[0]];
    unpackGridVertexBytes(&mesh[0 * 4], *nrm++, lights, &base[0 * 4], fx + 0.0f, h[0] * hs, fz + 0.0f);
    unpackGridVertexBytes(&mesh[4 * 4], *nrm++, lights, &base[4 * 4], fx + 1.0f, h[4] * hs, fz + 0.0f);
    unpackGridVertexBytes(&mesh[20 * 4], *nrm++, lights, &base[20 * 4], fx + 0.0f, h[20] * hs, fz + 1.0f);
    unpackGridVertexBytes(&mesh[24 * 4], *nrm++, lights, &base[24 * 4], fx + 1.0f, h[24] * hs, fz + 1.0f);
    if (cell->unk30 < 2) {
        nrm = &D_main_bss_80137A54[cell->tiles[1]];
        unpackGridVertexBytes(&mesh[2 * 4], *nrm++, lights, &base[2 * 4], fx + 0.5f, h[2] * hs, fz + 0.0f);
        unpackGridVertexBytes(&mesh[10 * 4], *nrm++, lights, &base[10 * 4], fx + 0.0f, h[10] * hs, fz + 0.5f);
        unpackGridVertexBytes(&mesh[12 * 4], *nrm++, lights, &base[12 * 4], fx + 0.5f, h[12] * hs, fz + 0.5f);
        unpackGridVertexBytes(&mesh[14 * 4], *nrm++, lights, &base[14 * 4], fx + 1.0f, h[14] * hs, fz + 0.5f);
        unpackGridVertexBytes(&mesh[22 * 4], *nrm++, lights, &base[22 * 4], fx + 0.5f, h[22] * hs, fz + 1.0f);
        if (cell->unk30 == 0) {
            nrm = &D_main_bss_80137A54[cell->tiles[2]];
            unpackGridVertexBytes(&mesh[5 * 4], *nrm++, lights, &base[5 * 4], fx + 0.0f, h[5] * hs, fz + 0.25f);
            unpackGridVertexBytes(&mesh[6 * 4], *nrm++, lights, &base[6 * 4], fx + 0.25f, h[6] * hs, fz + 0.25f);
            unpackGridVertexBytes(&mesh[7 * 4], *nrm++, lights, &base[7 * 4], fx + 0.5f, h[7] * hs, fz + 0.25f);
            unpackGridVertexBytes(&mesh[8 * 4], *nrm++, lights, &base[8 * 4], fx + 0.75f, h[8] * hs, fz + 0.25f);
            unpackGridVertexBytes(&mesh[9 * 4], *nrm++, lights, &base[9 * 4], fx + 1.0f, h[9] * hs, fz + 0.25f);
            nrm = &D_main_bss_80137A54[cell->tiles[3]];
            unpackGridVertexBytes(&mesh[15 * 4], *nrm++, lights, &base[15 * 4], fx + 0.0f, h[15] * hs, fz + 0.75f);
            unpackGridVertexBytes(&mesh[16 * 4], *nrm++, lights, &base[16 * 4], fx + 0.25f, h[16] * hs, fz + 0.75f);
            unpackGridVertexBytes(&mesh[17 * 4], *nrm++, lights, &base[17 * 4], fx + 0.5f, h[17] * hs, fz + 0.75f);
            unpackGridVertexBytes(&mesh[18 * 4], *nrm++, lights, &base[18 * 4], fx + 0.75f, h[18] * hs, fz + 0.75f);
            unpackGridVertexBytes(&mesh[19 * 4], *nrm++, lights, &base[19 * 4], fx + 1.0f, h[19] * hs, fz + 0.75f);
            nrm = &D_main_bss_80137A54[cell->tiles[4]];
            unpackGridVertexBytes(&mesh[1 * 4], *nrm++, lights, &base[1 * 4], fx + 0.25f, h[1] * hs, fz + 0.0f);
            unpackGridVertexBytes(&mesh[3 * 4], *nrm++, lights, &base[3 * 4], fx + 0.75f, h[3] * hs, fz + 0.0f);
            unpackGridVertexBytes(&mesh[11 * 4], *nrm++, lights, &base[11 * 4], fx + 0.25f, h[11] * hs, fz + 0.5f);
            unpackGridVertexBytes(&mesh[13 * 4], *nrm++, lights, &base[13 * 4], fx + 0.75f, h[13] * hs, fz + 0.5f);
            unpackGridVertexBytes(&mesh[21 * 4], *nrm++, lights, &base[21 * 4], fx + 0.25f, h[21] * hs, fz + 1.0f);
            nrm = &D_main_bss_80137A54[cell->tiles[0]];
            unpackGridVertexBytes(&mesh[23 * 4], nrm[4], lights, &base[23 * 4], fx + 0.75f, h[23] * hs, fz + 1.0f);
        }
    }
}

INCLUDE_ASM("asm/nonmatchings/main/4A300", getGridCellFromWorldPos);

#if 0
// NON_MATCHING: score 7 - cc1 output identical to target; tools/modern-asn64.py wrongly inserts a nop between mult and the following mul.s
void getGridCellFromWorldPos(DebrisData *obj, u16 *out) {
    struct hmp_related_linked_list *node;
    struct hmp_tile *tile;
    u16 *tilep;
    u16 *listp;
    f32 x, y, z, r;
    f32 hs;
    f32 dz, dx, d, dy;
    s32 z0, z1, x0, x1;
    s32 xi;
    s32 idx;
    s32 budget;
    s32 n;
    u16 head;

    r = obj->radius;
    z = obj->pos[2];
    x = obj->pos[0];
    y = obj->pos[1];
    z0 = z - r;
    hs = D_main_bss_80136DC0.unk10 * 0.00390625f * 0.5f;
    if (z0 < 0) {
        z0 = 0;
    }
    z1 = z + r;
    if (z1 >= D_main_bss_80136DC0.height) {
        z1 = D_main_bss_80136DC0.height - 1;
    }
    x1 = x + r;
    if (x1 >= D_main_bss_80136DC0.width) {
        x1 = D_main_bss_80136DC0.width - 1;
    }
    x0 = x - r;
    if (x0 < 0) {
        x0 = 0;
    }
    idx = x0 + z0 * D_main_bss_80136DC0.width;
    x1 -= x0;
    budget = 64;
    x -= x0;
    tilep = &D_main_bss_80136DC0.tile_indices[idx];
    listp = &D_main_bss_80136DC0.unk08[idx];
    x0 = D_main_bss_80136DC0.width - x1 - 1;
    r *= r;
    for (; z0 <= z1; z0++) {
        dz = z - z0;
        if (0.5f < dz) {
            dz -= 1.0f;
        }
        dz *= dz;
        for (xi = 0; xi <= x1; xi++) {
            dx = x - xi;
            if (0.5f < dx) {
                dx -= 1.0f;
            }
            d = dz + dx * dx;
            if (d < r) {
                tile = (struct hmp_tile *)((*tilep & 0x1FFF) * sizeof(struct hmp_tile) + (u32)D_main_bss_80136DC0.tiles);
                dy = tile->min_height * hs - y;
                if (dy < 0.0f) {
                    dy = y - tile->max_height * hs;
                    if (dy < 0.0f) {
                        dy = 0.0f;
                    }
                }
                if (d + dy * dy < r) {
                    if (D_main_bss_80136FC0 == 0xFFFF) {
                        *out = 0xFFFF;
                        return;
                    }
                    node = &gDoublyLinkedNodePool12[D_main_bss_80136FC0];
                    *out++ = D_main_bss_80136FC0;
                    n = *listp;
                    if (n != 0xFFFF) {
                        n &= 0x7FFF;
                        while (gDoublyLinkedNodePool12[n].unk04 == 0) {
                            if (gDoublyLinkedNodePool12[n].next == 0xFFFF) {
                                gDoublyLinkedNodePool12[n].next = D_main_bss_80136FC0;
                                node->prev = n;
                                n = 0xFFFF;
                                head = node->next;
                                node->next = 0xFFFF;
                                D_main_bss_80136FC0 = head;
                                break;
                            }
                            n = gDoublyLinkedNodePool12[n].next;
                        }
                        if (n != 0xFFFF) {
                            node->prev = gDoublyLinkedNodePool12[n].prev;
                            if (node->prev != 0xFFFF) {
                                gDoublyLinkedNodePool12[gDoublyLinkedNodePool12[n].prev].next = D_main_bss_80136FC0;
                            } else {
                                *listp = D_main_bss_80136FC0;
                            }
                            gDoublyLinkedNodePool12[n].prev = D_main_bss_80136FC0;
                            head = node->next;
                            node->next = n;
                            D_main_bss_80136FC0 = head;
                        }
                    } else {
                        *listp = D_main_bss_80136FC0;
                        head = node->next;
                        node->prev = 0xFFFF;
                        node->next = 0xFFFF;
                        D_main_bss_80136FC0 = head;
                    }
                    budget--;
                    node->unk04 = 1;
                    node->unk06 = idx;
                    node->ukn08 = (u32)obj;
                    if (budget == 0) {
                        if (D_main_bss_80136FC0 != 0xFFFF) {
                            gDoublyLinkedNodePool12[D_main_bss_80136FC0].prev = 0xFFFF;
                        }
                        return;
                    }
                }
            }
            tilep++;
            listp++;
            idx++;
        }
        tilep += x0;
        listp += x0;
        idx += x0;
    }
    *out = 0xFFFF;
    if (D_main_bss_80136FC0 != 0xFFFF) {
        gDoublyLinkedNodePool12[D_main_bss_80136FC0].prev = 0xFFFF;
    }
}
#endif

s32 byteAnimatedDebrisNpcHandler(struct D_80130BB8_type *npc, s32 arg1, DebrisMsg *arg) {
    s32 msg = arg1 & 0xFFFF;
    DebrisData *data;
    s32 idx;
    s32 prev;
    s32 next;
    u8 *frames;
    f32 frame;
    s32 i;

    data = (DebrisData *)npc->unk04;
    switch (msg) {
        case 1:
            popNpcSlotFromTail(D_main_bss_80139596, npc);
            data->flags = 0;
            data->cells[0] = 0xFFFF;
            data->unkC = msg;
            data->unkE = 0;
            if (arg != NULL) {
                arg->flags |= 3;
                byteAnimatedDebrisNpcHandler(npc, 0x1000, arg);
                return 1;
            }
            data->flags = 0x10000;
            break;
        case 0x1000:
            if (arg == NULL) {
                break;
            }
            if (arg->flags & 1) {
                data->pos[0] = (arg->pos[0] - D_main_bss_80136DC0.unk14[0]) * 0.5f;
                data->pos[1] = (arg->pos[1] - D_main_bss_80136DC0.unk14[1]) * 0.5f;
                data->pos[2] = (arg->pos[2] - D_main_bss_80136DC0.unk14[2]) * 0.5f;
                data->radius = arg->radius * 0.5f;
                data->flags |= 1;
            }
            if (arg->flags & 2) {
                if (arg->flags & 0x100) {
                    data->frames = arg->frames;
                    data->frameStart = arg->frameStart;
                    data->frameEnd = arg->frameEnd;
                    data->rate = arg->rate;
                    data->frame = data->frameStart;
                    data->color[0] = data->frames[data->frameStart * 4 + 0];
                    data->color[1] = data->frames[data->frameStart * 4 + 1];
                    data->color[2] = data->frames[data->frameStart * 4 + 2];
                    data->flags |= arg->flags & 0x300;
                } else {
                    data->color[0] = ((u8 *)&arg->frames)[0];
                    data->color[1] = ((u8 *)&arg->frames)[1];
                    data->color[2] = ((u8 *)&arg->frames)[2];
                }
            }
            break;
        case 2:
            for (i = 0; i < 64; i++) {
                idx = data->cells[i];
                if (idx == 0xFFFF) {
                    break;
                }
                next = gDoublyLinkedNodePool12[idx].next;
                prev = gDoublyLinkedNodePool12[idx].prev;
                if (next != 0xFFFF) {
                    gDoublyLinkedNodePool12[next].prev = prev;
                }
                if (prev != 0xFFFF) {
                    gDoublyLinkedNodePool12[prev].next = next;
                } else {
                    D_main_bss_80136DC0.unk08[gDoublyLinkedNodePool12[idx].unk06] = next;
                }
                next = gDoublyLinkedNodePool12[idx].next = D_main_bss_80136FC0;
                if (next != 0xFFFF) {
                    gDoublyLinkedNodePool12[next].prev = idx;
                }
                D_main_bss_80136FC0 = idx;
            }
            gDoublyLinkedNodePool12[D_main_bss_80136FC0].prev = 0xFFFF;
            break;
        case 3:
            if (data->flags & 0x100) {
                frame = data->frame + *(f32 *)arg * data->rate;
                i = frame;
                data->frame = frame;
                if (i >= data->frameEnd) {
                    if (data->flags & 0x200) {
                        destroyNpcSlotByIndex(npc->unk16);
                        return 1;
                    }
                    data->frame = (frame - (f32)i) + (f32)data->frameStart;
                    i = data->frame;
                }
                data->color[0] = data->frames[i * 4 + 0];
                data->color[1] = data->frames[i * 4 + 1];
                data->color[2] = data->frames[i * 4 + 2];
            }
            if (data->flags & 1) {
                data->flags &= ~1;
            for (i = 0; i < 64; i++) {
                idx = data->cells[i];
                if (idx == 0xFFFF) {
                    break;
                }
                next = gDoublyLinkedNodePool12[idx].next;
                prev = gDoublyLinkedNodePool12[idx].prev;
                if (next != 0xFFFF) {
                    gDoublyLinkedNodePool12[next].prev = prev;
                }
                if (prev != 0xFFFF) {
                    gDoublyLinkedNodePool12[prev].next = next;
                } else {
                    D_main_bss_80136DC0.unk08[gDoublyLinkedNodePool12[idx].unk06] = next;
                }
                next = gDoublyLinkedNodePool12[idx].next = D_main_bss_80136FC0;
                if (next != 0xFFFF) {
                    gDoublyLinkedNodePool12[next].prev = idx;
                }
                D_main_bss_80136FC0 = idx;
            }
            gDoublyLinkedNodePool12[D_main_bss_80136FC0].prev = 0xFFFF;
                getGridCellFromWorldPos(data, data->cells);
            }
            break;
        case 4:
            break;
    }
    return 1;
}

void buildGridCellMeshNoLabel(GridCell *arg0) {
    GridCell *cell;
    u16 mode;

    if (arg0->flags & 0x40) {
        arg0->unk48 = buildGridCellLabel(arg0);
        return;
    }
    cell = &D_main_bss_80137A5C[arg0->unk8];
    if (!(cell->flags & 0x40)) {
        mode = cell->flags & 3;
        if (mode == 0) {
            arg0->unk48 = cell->unk54;
            return;
        }
        if (cell->unk30 < 3 && mode == 3) {
            emitGridCellTileStrip(cell, &D_main_bss_80136DC0);
        }
        if (cell->unk30 < 2 && (cell->flags & 3) == 2) {
            emitGridCellTileStripAdjacent(cell, &D_main_bss_80136DC0);
        }
        if (cell->unk30 == 0) {
            emitGridCellTileStripDiagonal(cell, &D_main_bss_80136DC0);
        }
        mapCellGeometryToGridSpace(cell);
    }
    arg0->unk48 = cell->unk54;
}


INCLUDE_ASM("asm/nonmatchings/main/4A300", fake_func_8004CCF8);

// The two words after this file's last float literal: garbage the original linker left in the alignment padding.
__asm__(".section .rodata\n"
        ".word 0x2E020010\n"
        ".word 0x1440FFFA\n"
        ".section .text\n");
