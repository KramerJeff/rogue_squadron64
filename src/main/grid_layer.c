#include "common.h"

#include "main/grid_layer.h"
#include "main/main_heap.h"
#include "main/192E0.h"
#include "main/dat_file_loading.h"
#include "main/bss_80136FD0.h"

typedef struct {
    u8 pad0[5];
    u8 bytes[0x19];
} GridTileEnt;

typedef struct {
    GridTileEnt e[4];
} GridTileSet;

typedef struct {
    u16 v;
    u16 w;
} GridCellEnt;

/* view of the grid header at D_main_bss_80136DC0 */
typedef struct {
    u16 *cells;
    GridTileEnt *tiles;
    u8 pad8[4];
    GridCellEnt *tbl;
    u8 pad10[0x28];
    u16 width;
} GridHdr;

typedef struct SelCell {
    u8 pad0[0xA];
    u16 unkA;
    u16 unkC;
    u16 unkE;
    u16 unk10;
    u16 unk12;
    u16 flags;
    u8 pad16[2];
    s16 x;
    s16 y;
    u8 pad1C[0x28];
    u8 *tile;
} SelCell;

/* the four template grid cells at D_main_bss_80137170 (same layout as GridCell in main/grid_cell_mesh.c) */
typedef struct {
    u8 pad0[0xA];
    u16 a;
    u16 b;
    u16 c;
    u16 d;
    u16 e;
    u16 flags;
    u8 pad16[2];
    s16 x;
    s16 z;
    u8 pad1C[2];
    u16 unk1E;
    u8 pad20[0x10];
    u8 unk30;
    u8 pad31[0x44 - 0x31];
    u8 *heights;
    u8 pad48[0x57 - 0x48];
    u8 unk57;
    u8 pad58[0xB8 - 0x58];
} GridVariantSrc;

/* "player_StartPosition" item of the level .dat */
typedef struct {
    u8 pad0[0x60];
    s32 unk60;
    s32 unk64;
    f32 unk68;
    f32 unk6C;
} GridStartPosItem;

typedef struct {
    u8 b[4];
} GridColor;

typedef struct {
    GridColor c[46];
} GridColorSet;

typedef struct LblCell {
    u8 pad0[0x14];
    u16 flags;
    u8 pad16[2];
    s16 x;
    s16 y;
    u8 pad1C[0x38];
    GridColor label[25];
} LblCell;

typedef struct {
    u16 *cell;
    u16 off;
    u16 cnt;
    u16 id;
    f32 pos;
    f32 w;
} CraftGridEnt;

extern GridHdr D_main_bss_80136DC0;
extern CraftGridEnt D_main_bss_80136FF0[];
extern u8 D_main_bss_80137130[];
extern s32 D_main_bss_80137140;
extern u8 *D_main_bss_80137148[];
extern u8 D_main_bss_80137151;
extern s32 D_main_bss_80137168;
extern GridVariantSrc D_main_bss_80137170[];
extern GridColorSet D_main_bss_801371C4[];
extern GridTileSet D_main_bss_801374D0[];
extern s32 D_main_bss_801375C0;
extern s32 D_main_8009DEC0;

extern f32 D_main_bss_80136FA8;
extern u8 D_main_bss_80137150;
extern f32 D_main_bss_80137154;
extern f32 D_main_bss_80137158;
extern f32 D_main_bss_8013715C;
extern f32 D_main_bss_80137160;
extern f32 D_main_bss_80137164;
extern u16 D_main_bss_801374B0[16];
extern f32 D_main_bss_80136FD0[8];
/* heights of tile 0 and tile 2 of D_main_bss_801374D0[0]; splat names them as their own symbols */
extern u8 D_main_bss_801374D5[];
extern u8 D_main_bss_8013750C[];

s32 isCraftAvailableByIdx(s32);
f32 sinf(f32);
/* defined in main/grid_cell_mesh.c with its own GridCell type (same layout) */
void emitGridCellTileStrip(GridVariantSrc *, struct hmp_context *);
void emitGridCellTileStripAdjacent(GridVariantSrc *, struct hmp_context *);
void emitGridCellTileStripDiagonal(GridVariantSrc *, struct hmp_context *);
void mapCellGeometryToGridSpace(GridVariantSrc *);

void initGridLayerFromLevelData(struct hmp_context *arg0, s32 arg1) {
    GridStartPosItem *dat;
    s32 i;
    s32 v;
    struct hmp_tile *p;
    struct hmp_tile *e;
    u16 *cp;

    D_main_bss_80137150 = 0;
    dat = getLevelDatItemByName("player_StartPosition");
    if (dat == 0) {
        return;
    }
    v = dat->unk60;
    if (v == 0) {
        return;
    }
    D_main_bss_801375C0 = 0x7F - v;
    e = arg0->tiles;
    D_main_bss_80137164 = (f32)dat->unk64;
    D_main_bss_8013715C = dat->unk68;
    D_main_bss_80137160 = dat->unk6C;
    D_main_bss_80136FA8 = D_main_bss_80137164 * arg0->unk10 * 0.00390625f;
    p = e;
    for (i = 0; i < arg1; i++, p++) {
        if (!(p->min_height < D_main_bss_801375C0)) {
            p->flags |= 8;
            p->min_height = (f32)D_main_bss_801375C0 - D_main_bss_80137164;
        } else {
            if (p->max_height < D_main_bss_801375C0) {
                continue;
            }
            p->flags |= 0x10;
        }
        p->max_height = (f32)D_main_bss_801375C0 + D_main_bss_80137164;
        D_main_bss_80137150 = 1;
    }
    i = 0;
    e = arg0->tiles;
    v = 0;
    if (arg0->width * arg0->height > 0) {
        do {
            cp = (u16 *)(i * 2 + (s32)arg0->tile_indices); /* integer address arithmetic, needed to match */
            if (e[*cp & 0x1FFF].flags & 0x18) {
                *cp |= 0x2000;
                arg0->tile_indices[i] &= 0x3FFF;
                if (e[arg0->tile_indices[i] & 0x1FFF].flags & 0x10) {
                    v++;
                }
            }
            i++;
        } while (i < arg0->width * arg0->height);
    }
    if (v > 0) {
        D_main_bss_80137148[0] = rs_malloc(v * 25, 0);
        D_main_bss_80137148[1] = rs_malloc(v * 25, 0);
    }
    zmemcpy((u8 *)&D_main_bss_80137450, (u8 *)arg0, sizeof(struct hmp_context));
    D_main_bss_80137450.tile_indices = D_main_bss_801374B0;
    D_main_bss_80137450.height = 4;
    D_main_bss_80137450.width = 4;
    D_main_bss_80137450.tiles = (struct hmp_tile *)D_main_bss_801374D0;
    D_main_bss_80137450.unk08 = 0;
    for (v = 0; v < 4; v++) {
        D_main_bss_80137170[v].x = v % 2 + 1;
        D_main_bss_80137170[v].z = v / 2 + 1;
        D_main_bss_80137170[v].unk30 = 0;
        D_main_bss_80137170[v].e = 0;
        D_main_bss_80137170[v].d = 0;
        D_main_bss_80137170[v].c = 0;
        D_main_bss_80137170[v].b = 0;
        D_main_bss_80137170[v].a = 0;
        D_main_bss_80137170[v].flags = 0;
        D_main_bss_80137170[v].unk1E = 0xFFFF;
    }
    for (v = 0; v < 4; v++) {
        for (i = 0; i < 4; i++) {
            D_main_bss_801374B0[v * 4 + i] = (v + 1) % 2 * 2 + (i + 1) % 2;
        }
    }
    D_main_bss_80137151 = 0;
    D_main_bss_80137168 = 0;
    {
        f32 z = 0.0f; /* one shared 0.0f; two literal stores do not match */
        D_main_bss_80137158 = z;
        D_main_bss_80137154 = z;
    }
}

/* height of wave sample k in this row: sine table value times the row amplitude, around D_main_bss_801375C0 */
#define WAVE_HEIGHT(k, s) (s32)(D_main_bss_80136FD0[k] * (s) + (f32)D_main_bss_801375C0)

void updateGridLayerScroll(f32 dt) {
    f32 ph;
    f32 s;
    s32 i;
    s32 j;
    u8 *row0;  /* this row of the left tile's heights */
    u8 *row1;  /* this row of the right tile's heights */
    u8 *h1;    /* right tile's heights + 3 */
    u8 *h0;    /* left tile's heights + 4 */
    u8 *top1;  /* tile 1 */
    u8 *bot0;  /* tile 2 */
    u8 *bot1;  /* tile 3 */

    if (D_main_bss_80137150 == 0) {
        return;
    }
    D_main_bss_80137168 = 0;
    D_main_bss_80137151 = D_main_bss_80137151 == 0;
    D_main_bss_80137154 += D_main_bss_8013715C * 3.1415927f * dt;
    D_main_bss_80137158 += D_main_bss_80137160 * 3.1415927f * dt;
    ph = D_main_bss_80137154;
    for (i = 0; i < 8; i++) {
        D_main_bss_80136FD0[i] = sinf(ph);
        ph += 0.7853982f;
    }

    /* top pair of tiles (0 and 1) of the buffer being built */
    row0 = (D_main_bss_80137151 * 0x78) + D_main_bss_801374D5;
    top1 = (D_main_bss_80137151 * 0x78) + (D_main_bss_801374D5 + 0x19);
    row1 = top1 + 5;
    h1 = top1 + 8;
    h0 = row0 + 4;
    ph = D_main_bss_80137158;
    for (j = 0; j < 5; j++, row0 += 5, row1 += 5) {
        s = sinf(ph) * D_main_bss_80137164;
        row0[0] = h1[j * 5 + 1] = WAVE_HEIGHT(0, s);
        h0[j * 5 - 3] = WAVE_HEIGHT(1, s);
        h0[j * 5 - 2] = WAVE_HEIGHT(2, s);
        h0[j * 5 - 1] = WAVE_HEIGHT(3, s);
        h0[j * 5] = row1[0] = WAVE_HEIGHT(4, s);
        h1[j * 5 - 2] = WAVE_HEIGHT(5, s);
        h1[j * 5 - 1] = WAVE_HEIGHT(6, s);
        h1[j * 5] = WAVE_HEIGHT(7, s);
        ph += 0.7853982f;
    }
    /* the bottom pair's first row repeats the top pair's last row */
    ph -= 0.7853982f;

    /* bottom pair of tiles (2 and 3) */
    bot0 = (D_main_bss_80137151 * 0x78) + D_main_bss_8013750C;
    row0 = bot0 + 5;
    bot1 = (D_main_bss_80137151 * 0x78) + (D_main_bss_8013750C + 0x1E);
    row1 = bot1 + 5;
    h1 = bot1 + 8;
    h0 = bot0 + 9;
    for (j = 0; j < 5; j++, row0 += 5, row1 += 5) {
        s = sinf(ph) * D_main_bss_80137164;
        row0[0] = h1[j * 5 + 1] = WAVE_HEIGHT(0, s);
        h0[j * 5 - 3] = WAVE_HEIGHT(1, s);
        h0[j * 5 - 2] = WAVE_HEIGHT(2, s);
        h0[j * 5 - 1] = WAVE_HEIGHT(3, s);
        h0[j * 5] = row1[0] = WAVE_HEIGHT(4, s);
        h1[j * 5 - 2] = WAVE_HEIGHT(5, s);
        h1[j * 5 - 1] = WAVE_HEIGHT(6, s);
        h1[j * 5] = WAVE_HEIGHT(7, s);
        ph += 0.7853982f;
    }

    D_main_bss_80137450.tiles = (struct hmp_tile *)&D_main_bss_801374D0[D_main_bss_80137151];
    for (j = 0; j < 4; j++) {
        D_main_bss_80137170[j].heights = D_main_bss_801374D0[D_main_bss_80137151].e[j].bytes;
        emitGridCellTileStrip(&D_main_bss_80137170[j], &D_main_bss_80137450);
        emitGridCellTileStripAdjacent(&D_main_bss_80137170[j], &D_main_bss_80137450);
        emitGridCellTileStripDiagonal(&D_main_bss_80137170[j], &D_main_bss_80137450);
        mapCellGeometryToGridSpace(&D_main_bss_80137170[j]);
        D_main_bss_80137170[j].unk57 = 1;
    }
}

void selectGridCellTileVariant(SelCell *arg0, void *arg1, s32 arg2, s32 arg3) {
    s32 i = 0;
    s32 q;
    u8 *dst;
    s8 *src;
    u8 v;
    u8 *alt;

    if (arg0->flags & 0x40) {
        q = ((arg0->y & 1) * 2) + (arg0->x & 1);
        arg0->tile = D_main_bss_801374D0[D_main_bss_80137151].e[q].bytes;
        arg0->unkA = D_main_bss_80137170[q].a;
        arg0->unkC = D_main_bss_80137170[q].b;
        arg0->unkE = D_main_bss_80137170[q].c;
        arg0->unk10 = D_main_bss_80137170[q].d;
        arg0->unk12 = D_main_bss_80137170[q].e;
        return;
    }
    dst = D_main_bss_80137148[D_main_bss_80137151] + (D_main_bss_80137168 * 0x19);
    src = (s8 *)D_main_bss_80136DC0.tiles[D_main_bss_80136DC0.cells[arg0->x + (arg0->y * D_main_bss_80136DC0.width)] & 0x1FFF].bytes;
    alt = D_main_bss_801374D0[D_main_bss_80137151].e[((arg0->y & 1) * 2) + (arg0->x & 1)].bytes;

    do {
        u8 *d = dst + i;
        if (src[i] < D_main_bss_801375C0) {
            v = src[i];
        } else {
            v = alt[i];
        }
        *d = v;
        i++;
    } while (i < 0x19);
    arg0->tile = dst;
    D_main_bss_80137168++;
    if (D_main_8009DEC0 < D_main_bss_80137168) {
        D_main_8009DEC0 = D_main_bss_80137168;
    }
}

u8 *buildGridCellLabel(LblCell *arg0) {
    GridColor *src = D_main_bss_801371C4[((arg0->y & 1) * 2) + (arg0->x & 1)].c;
    s8 *h;
    s32 i;

    if (arg0->flags & 0x40) {
        return (u8 *)src;
    }
    h = (s8 *)D_main_bss_80136DC0.tiles[D_main_bss_80136DC0.cells[arg0->x + (arg0->y * D_main_bss_80136DC0.width)] & 0x1FFF].bytes;
    for (i = 0; i < 0x19; i++) {
        if (h[i] >= D_main_bss_801375C0) {
            arg0->label[i] = src[i];
        }
    }
    arg0->label[0].b[3] = 1;
    return arg0->label[0].b;
}

void populateCraftSelectGrid(s32 arg0) {
    f32 pos = 0.0f;
    u16 *p;
    s32 i;
    s32 j;
    s16 off;
    CraftGridEnt *e;
    f32 w;
    u8 *q;

    if (isCraftAvailableByIdx(7) != 0) {
        D_main_bss_80137140 = 0;
        return;
    }
    i = 15;
    q = D_main_bss_80137130 + i;
    do {
        *q-- = i;
    } while (--i >= 0);
    i = 0;
    off = arg0 + 3;
    e = D_main_bss_80136FF0;
    p = (u16 *)(((u8 *)D_main_bss_80136DC0.tbl) + arg0 * 4);
    while (1) {
        if (p[0] == 0xFFFF) break;
        e[i].cell = p;
        e[i].pos = pos;
        w = 2.0f;
        if (p[4] != 0) w = (f32)p[4];
        e[i].w = w;
        if (8.0f < w) e[i].w = 8.0f;
        e[i].off = off;
        e[i].cnt = p[2];
        e[i].id = p[0];
        *(u16 *)(((u8 *)D_main_bss_80136DC0.tbl) + p[0] * 4) = off | 0x8000;
        j = 0;
        if (p[2] != 0) {
            do {
                /* matching artifact: this operand order (an OR of the +2) is what the target does */
                *(u16 *)((((j * 4) | 2) + (u8 *)p + 0xC)) = 0xFFFF;
                j++;
            } while (j < p[2]);
        }
        off = off + 3;
        off = off + j;
        p = (u16 *)((u8 *)p + (j * 4 + 0xC));
        i++;
        pos += 0.06666667f;
        if (i >= 16) break;
    }
    D_main_bss_80137140 = i;
}

/* garbage words in the .rodata alignment padding */
const u32 D_main_8003A608[2] = { 0x1440000C, 0x00AA5006 };

void loadGridCellTilesByDistance(f32 arg0) {
    u8 sel[4];
    s32 n = 0;
    s32 i = 0;
    s16 v;
    CraftGridEnt *r;
    u8 first;
    s32 j;

    if (D_main_bss_80137140 > 0) {
        do {
            r = &D_main_bss_80136FF0[D_main_bss_80137130[i]];
            r->pos = r->pos + r->w * arg0;
            v = (r->off + ((s32)r->pos % r->cnt)) | 0x8000;
            if (n < 4) {
                if (D_main_bss_80136DC0.tbl[r->id].v & 0x4000) {
                    if ((D_main_bss_80136DC0.tbl[r->id].v & ~0x4000) != (u16)v) {
                        sel[n++] = i;
                        D_main_bss_80136DC0.tbl[r->id].v = v;
                    }
                }
            }
            i++;
        } while (i < D_main_bss_80137140);
    }
    i = 0;
    if (n > 0) {
        do {
            first = D_main_bss_80137130[sel[i]];
            j = sel[i];
            while (j < D_main_bss_80137140 - 1) {
                D_main_bss_80137130[j] = D_main_bss_80137130[j + 1];
                j++;
            }
            D_main_bss_80137130[j] = first;
            i++;
        } while (i < n);
    }
}

INCLUDE_ASM("asm/nonmatchings/main/grid_layer", fake_func_8004661C);
