#include "common.h"

#include "main/463D0.h"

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

typedef struct {
    u8 pad0[0xA];
    u16 a;
    u16 b;
    u16 c;
    u16 d;
    u16 e;
    u8 pad14[0xB8 - 0x14];
} GridVariantSrc;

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

s32 isCraftAvailableByIdx(s32);

INCLUDE_ASM("asm/nonmatchings/main/463D0", initGridLayerFromLevelData);

INCLUDE_ASM("asm/nonmatchings/main/463D0", updateGridLayerScroll);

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

INCLUDE_ASM("asm/nonmatchings/main/463D0", fake_func_8004661C);
