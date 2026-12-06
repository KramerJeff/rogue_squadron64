#include "common.h"

#include "main/main_heap.h"
#include "main/grid_cell_cache.h"
#include "main/service_workers.h"
#include "main/bss_80130BD0.h"
#include "main/texture_loader.h"
#include "main/terrain_grid_raster.h"
#include "hmp.h"

/* Doubly linked cell lists: entry 2 heads the list that is moved onto entry 4 (the free list). */
struct GridCellNode {
    u16 prev;       /* 0x00 */
    u16 next;       /* 0x02 */
    u16 unk04;      /* 0x04 */
    u16 unk06;      /* 0x06 */
    u16 unk08;      /* 0x08 */
    union {
        u16 slot[6];    /* 0x0A: slot[0..4]; slot[5] is s.flags */
        struct {
            u16 pad[5];
            u16 flags;  /* 0x14 */
        } s;
    } u;
    u16 index;      /* 0x16 */
    s16 col;        /* 0x18 */
    s16 row;        /* 0x1A */
    u16 unk1C;      /* 0x1C: texture map entry of the tile, 0xFFFF for none */
    u16 unk1E;      /* 0x1E: gDoublyLinkedNodePool12 node, 0xFFFF for none */
    u8 pad20[0x10];
    u8 unk30[5];    /* 0x30 */
    u8 unk35;       /* 0x35 */
    u16 unk36[5];   /* 0x36 */
    s16 unk40;      /* 0x40 */
    s16 unk42;      /* 0x42 */
    s8 *unk44;      /* 0x44: the tile's height_values */
    void *unk48;    /* 0x48 */
    u16 unk4C;      /* 0x4C */
    u16 unk4E;      /* 0x4E */
    f32 unk50;      /* 0x50 */
    struct {
        u8 unk0;
        u8 unk1;
        u8 unk2;
        u8 unk3;
    } unk54[25];    /* 0x54 */
}; // size = 0xB8

struct GridLayerNode {
    u16 prev;       /* 0x00 */
    u16 next;       /* 0x02 */
    u16 materialId; /* 0x04 */
    u16 tlutId;     /* 0x06 */
    u16 unk08;      /* 0x08 */
    u8 isLoaded;    /* 0x0A */
    u8 pad0B;
}; // size = 0xC

struct HudTextureRef {
    u8 unk00[4];
    u16 materialId;     /* 0x04 */
    u16 tlutId;         /* 0x06 */
    u8 unk08[2];
    u8 isLoaded;        /* 0x0A */
};

struct HudTextureRequest {
    u8 unk00[0x14];
    struct HudTextureRef *texture; /* 0x14 */
    s32 index;                     /* 0x18 */
    u8 busySlot;                   /* 0x1C */
}; // size = 0x20

/* Scratch block loadLevelTextureCache builds its placeholder textures in. */
struct LevelTexCache {
    struct texture_entry tex;  /* 0x0000 */
    struct material_entry mat; /* 0x0034 */
    u8 pixels[0x1000];         /* 0x0058 */
    u8 palette[0x314];         /* 0x1058 */
}; // size = 0x136C

extern struct GridCellNode *D_main_bss_80137A5C;
extern struct GridLayerNode *D_main_bss_80137614;
extern s32 D_main_bss_80137A44;
extern u16 D_main_bss_80137A46;
extern s32 D_main_bss_80137610;
extern u16 D_main_bss_80137A58;
extern s32 D_main_bss_80137A60;
extern s32 D_main_bss_80137A70;
extern u16 D_main_bss_80137A72;
extern u16 *D_main_bss_80137A4C;
extern void *D_main_bss_80137A54;
extern void *D_main_bss_80137A68[2];

void allocAndInitGridCellArray(s32 count) {
    s32 i;
    s32 j;
    struct GridCellNode *cell;
    struct GridCellNode *head;
    void *buf;

    /* The loops write through the globals rather than through locals: gcc hoists the global loads
       out of the loops and then reuses the stored value, which is what gives the target's registers. */
    D_main_bss_80137A5C = rs_malloc(count * sizeof(struct GridCellNode), 0);
    D_main_bss_80137610 = count;
    for (i = 0; i < count; i++) {
        D_main_bss_80137A5C[i].index = i;
    }
    for (i = 5; i < count; i++) {
        cell = &D_main_bss_80137A5C[i];
        cell->prev = i - 1;
        cell->next = i + 1;
        cell->unk1E = 0xFFFF;
        cell->unk04 = 0xFFFF;
        cell->unk06 = 0xFFFF;
        cell->unk08 = 0xFFFF;
        cell->unk48 = &cell->unk54[0];
        cell->unk35 = 0;
        cell->unk4E = 0;
        cell->unk40 = 5;
        cell->unk42 = 0x80;
        for (j = 24; j >= 0; j--) {
            cell->unk54[j].unk3 = 0xFF;
        }
        cell->u.slot[4] = 0;
        cell->u.slot[3] = 0;
        cell->u.slot[2] = 0;
        cell->u.slot[1] = 0;
        cell->u.slot[0] = 0;
    }
    head = D_main_bss_80137A5C;
    head[5].prev = 3;
    head[count - 1].next = 4;
    for (i = 0; i < 3; i++) {
        head[i].next = 0xFFFF;
        head[i].prev = 0xFFFF;
        head[i].unk04 = 0xFFFF;
        head[i].unk06 = 0xFFFF;
        head[i].unk08 = 0xFFFF;
    }
    cell = &D_main_bss_80137A5C[3];
    D_main_bss_80137A70 = count * 2;
    cell->next = 5;
    D_main_bss_80137A5C[3].prev = 0xFFFF;
    cell->unk04 = 0xFFFF;
    cell->unk06 = 0xFFFF;
    cell->unk08 = 0xFFFF;
    cell = &D_main_bss_80137A5C[4];
    D_main_bss_80137A5C[4].prev = count - 1;
    cell->next = 0xFFFF;
    cell->unk04 = 0xFFFF;
    cell->unk06 = 0xFFFF;
    cell->unk08 = 0xFFFF;
    D_main_bss_80137A54 = rs_malloc((count * 8 + count * 2 + 1) * 12, 0);
    D_main_bss_80137A4C = rs_malloc(D_main_bss_80137A70 * 2, 0);
    for (i = 0; i < D_main_bss_80137A70; i++) {
        D_main_bss_80137A4C[i] = i * 5 + 1;
    }
    D_main_bss_80137A58 = D_main_bss_80137A72;
    D_main_bss_80137A60 = count / 10;
    buf = rs_malloc(D_main_bss_80137A60 * 200, 0);
    D_main_bss_80137A68[0] = buf;
    D_main_bss_80137A68[1] = (u8 *)buf + D_main_bss_80137A60 * 100;
}

int sprintf(char *, const char *, ...);
void rs_free(void *);
extern struct HudTextureRequest D_main_bss_80137620[];
extern u8 D_main_bss_80137A20[];
extern OSId D_main_bss_80137A40;
extern void *D_main_bss_80137A48;
void hudDisplayUpdateWorker(OSId *arg0);

void loadLevelTextureCache(s32 arg0) {
    struct LevelTexCache *cache;
    s32 i;
    u16 id;
    struct GridLayerNode *node;
    struct GridLayerNode *layers;
    struct GridLayerNode *tail;

    D_main_bss_80137A44 = (u32)(getLoadedTextureCount() - arg0) / 0x840 + 4;
    D_main_bss_80137614 = rs_malloc(D_main_bss_80137A44 * sizeof(struct GridLayerNode), 0);
    for (i = 5; i < D_main_bss_80137A44; i++) {
        layers = D_main_bss_80137614;
        layers[i].prev = i - 1;
        layers[i].next = i + 1;
    }
    D_main_bss_80137614[5].prev = 3;
    D_main_bss_80137614[D_main_bss_80137A44 - 1].next = 4;
    node = D_main_bss_80137614;
    for (i = 0; i < 3; i++) {
        node->next = 0xFFFF;
        node->prev = 0xFFFF;
        node++;
    }
    tail = D_main_bss_80137614;
    tail[3].prev = 0xFFFF;
    tail[3].next = 5;
    tail[4].prev = D_main_bss_80137A46 - 1;
    tail[4].next = 0xFFFF;
    cache = rs_malloc(sizeof(struct LevelTexCache), 0);
    /* Counts up: loop.c reverses this loop and must then strength-reduce the address (the target
       counts down with the pointer in v0); a count-down loop leaves the address giv "not worth while". */
    for (i = 0; i < 0x1000; i++) {
        cache->pixels[i] = i;
    }
    for (i = 0; i < 0x100; i++) {
        cache->palette[i * 3] = cache->palette[i * 3 + 1] = cache->palette[i * 3 + 2] = i << 4;
    }
    cache->mat.material_type = 1;
    cache->mat.alwaysa = 1;
    cache->tex.one = 1;
    cache->tex.pixel_offsets[0] = cache->pixels;
    cache->tex.height = 0x40;
    cache->tex.width = 0x40;
    cache->tex.flags_type = 0x20;
    cache->tex.plte_offset = cache->palette;
    cache->mat.zero = 0;
    cache->tex.texture_name_offset = cache->mat.material_name;
    cache->mat.misc_float = 0.2f;
    cache->mat.one = 1.0f;
    for (i = 5; i < D_main_bss_80137A44; i++) {
        sprintf(cache->mat.material_name, "ltex_cache_%d", i);
        D_main_bss_80137614[i].materialId = registerHmtTextureInTable(&cache->mat, &cache->tex, 0);
        D_main_bss_80137614[i].tlutId = getTextureAttrBySlot(D_main_bss_80137614[i].materialId);
        D_main_bss_80137614[i].unk08 = 0xFFFF;
    }
    rs_free(cache);
    D_main_bss_80137A48 = (void *)findAssetAcrossSegments(D_main_bss_80138920, NULL, D_main_bss_80137CFC, "level/tex", 0);
    for (i = 0; i < 0x20; i++) {
        D_main_bss_80137A20[i] = 0;
        D_main_bss_80137620[i].busySlot = i;
    }
    D_main_bss_80137A40 = registerServiceWorker(0x42, 0x800, 10, hudDisplayUpdateWorker);
    startServiceWorker(D_main_bss_80137A40);
    getLoadedTextureCount();
}

/* Entries 3 and 4 are list heads, 5.. are chained. */
void buildGridCellAdjacencyTable(void) {
    s32 i;
    struct GridLayerNode *node;
    struct GridLayerNode *layers;
    struct GridLayerNode *tail;

    for (i = 5; i < D_main_bss_80137A44; i++) {
        layers = D_main_bss_80137614;
        layers[i].prev = i - 1;
        layers[i].next = i + 1;
    }
    D_main_bss_80137614[5].prev = 3;
    D_main_bss_80137614[D_main_bss_80137A44 - 1].next = 4;
    node = D_main_bss_80137614;
    for (i = 0; i < 3; i++) {
        node->next = 0xFFFF;
        node->prev = 0xFFFF;
        node++;
    }
    tail = D_main_bss_80137614;
    tail[3].prev = 0xFFFF;
    tail[3].next = 5;
    tail[4].prev = D_main_bss_80137A46 - 1;
    tail[4].next = 0xFFFF;
}

extern struct hmp_context D_main_bss_80136DC0;
extern u16 D_main_bss_80136DFA;
extern struct hmp_related_linked_list *gDoublyLinkedNodePool12;
extern u16 D_main_bss_80136FC0;
struct GridCellNode *getGridCellValueAt(s32, s32, s32);
struct GridCellNode *clampGridCellLookup(s32, s32);
void processGridCellByDistance(struct GridCellNode *, f32);

/* Returns a cell for an in-range (col, row); out of range goes to clampGridCellLookup. With mode set, the
   cell already registered for that map entry is returned. Otherwise a cell is taken from the list headed by
   entry 3, released from what it held before, and set up for the new position. The `& 0x1FFF) == 0xFFFF`
   test can never be true; it is in the original. */
struct GridCellNode *getGridCellValueAt(s32 col, s32 row, s32 mode) {
    s32 idx;
    s32 entryIdx;
    s32 link;
    u16 i;
    struct GridCellNode *cells;
    struct GridCellNode *cell;
    struct hmp_tile *tile;

    if (col < 0 || col >= D_main_bss_80136DC0.width || row < 0 || row >= D_main_bss_80136DC0.height) {
        return clampGridCellLookup(col, row);
    }
    idx = col + row * D_main_bss_80136DC0.width;
    i = D_main_bss_80136DC0.unk08[idx];
    entryIdx = i;
    if (entryIdx != 0xFFFF && (i & 0x8000) && mode) {
        return (struct GridCellNode *)gDoublyLinkedNodePool12[entryIdx & 0x7FFF].ukn08;
    }
    if ((D_main_bss_80136DC0.tile_indices[idx] & 0x1FFF) == 0xFFFF) {
        return NULL;
    }
    cells = D_main_bss_80137A5C;
    cell = &cells[cells[3].next];
    while (cell->unk06 != 0xFFFF && cell->unk08 == 0xFFFF) {
        cell = &D_main_bss_80137A5C[cell->next];
    }
    if (cell->index == 4 || D_main_bss_80136FC0 == 0xFFFF) {
        return NULL;
    }
    if (cell->unk1E != 0xFFFF) {
        if (cell->u.s.flags & 0x20) {
            link = cell->unk04;
            if (link != 0xFFFF) {
                D_main_bss_80137A5C[link].unk06 = cell->unk06;
            }
            link = cell->unk06;
            if (link != 0xFFFF) {
                D_main_bss_80137A5C[link].unk04 = cell->unk04;
            }
            for (i = 0; i < 5; i++) {
                cell->u.slot[i] = 0;
            }
        } else {
            i = cell->unk1E;
            if (gDoublyLinkedNodePool12[i].prev != 0xFFFF) {
                gDoublyLinkedNodePool12[gDoublyLinkedNodePool12[i].prev].next = gDoublyLinkedNodePool12[i].next;
            } else {
                D_main_bss_80136DC0.unk08[cell->col + cell->row * D_main_bss_80136DC0.width] = gDoublyLinkedNodePool12[i].next;
            }
            if (gDoublyLinkedNodePool12[i].next != 0xFFFF) {
                gDoublyLinkedNodePool12[gDoublyLinkedNodePool12[i].next].prev = gDoublyLinkedNodePool12[i].prev;
            }
            gDoublyLinkedNodePool12[D_main_bss_80136FC0].prev = i;
            gDoublyLinkedNodePool12[i].next = D_main_bss_80136FC0;
            D_main_bss_80136FC0 = i;
            if (!(cell->u.s.flags & 0x40)) {
                i = 0;
                if (cell->u.slot[0] != 0) {
                    /* needed to match: the block-scoped local keeps gcc from rotating this loop (exit test
                       stays at the top), and the second exit is a goto to done so that the back jump is
                       not inverted */
                    for (;;) {
                        u16 slot;

                        if (i >= 5) {
                            break;
                        }
                        slot = D_main_bss_80137A58++;
                        D_main_bss_80137A4C[slot] = cell->u.slot[i];
                        cell->u.slot[i] = 0;
                        i++;
                        /* at i == 5 this reads the flags word, as the original does */
                        if (cell->u.slot[i] == 0) {
                            goto done;
                        }
                    }
                }
            } else {
                for (i = 0; i < 5; i++) {
                    cell->u.slot[i] = 0;
                }
            }
        }
done:
        cell->unk1E = 0xFFFF;
    }
    cell->col = col;
    cell->row = row;
    tile = &D_main_bss_80136DC0.tiles[D_main_bss_80136DC0.tile_indices[idx] & 0x1FFF];
    cell->unk50 = (tile->min_height + (tile->max_height - tile->min_height) * 0.5f) * D_main_bss_80136DC0.unk10 *
                  0.00390625f * 0.5f;
    cell->u.s.flags = 3;
    return cell;
}

/* Clamps (col, row) into the height map and returns the cell for it, creating it when missing. As in the
   original, an in-range col with row >= 0 always clamps y to the last row. D_main_bss_80136DFA is
   D_main_bss_80136DC0.height; the asm names it separately. */
struct GridCellNode *clampGridCellLookup(s32 col, s32 row) {
    s32 x;
    s32 y;
    s32 lim;
    s32 entryIdx;
    s32 inRange;
    s32 cur;
    u16 entry;
    struct GridCellNode *head;
    struct GridCellNode *cell;

    if (col < 0) {
        /* needed to match: the do-while (0) makes flow weight the references inside it as loop
           references, which gives row a higher allocation priority than col (row s3, col s4) */
        do {
            x = 0;
            if (row >= 0) {
                lim = D_main_bss_80136DFA;
                y = row;
                goto clampY;
            }
        } while (0);
        y = 0;
        goto done;
    }
    inRange = col < D_main_bss_80136DC0.width;
    if (!inRange) {
        x = D_main_bss_80136DC0.width - 1;
        if (row >= 0) {
            lim = D_main_bss_80136DC0.height;
            y = row;
clampY:
            if (row >= lim) {
                y = lim - 1;
            }
        } else {
            y = 0;
        }
    } else if (row < 0) {
        x = 0;
        if (col >= 0) {
            x = col;
            if (!inRange) {
                x = D_main_bss_80136DC0.width - 1;
            }
        }
        y = 0;
    } else {
        x = 0;
        if (col >= 0) {
            x = col;
            if (!inRange) {
                x = D_main_bss_80136DC0.width - 1;
            }
        }
        y = D_main_bss_80136DFA - 1;
    }
done:
    entry = D_main_bss_80136DC0.unk08[x + y * D_main_bss_80136DC0.width];
    entryIdx = entry;
    if (entryIdx != 0xFFFF && (entry & 0x8000)) {
        head = (struct GridCellNode *)gDoublyLinkedNodePool12[entryIdx & 0x7FFF].ukn08;
        cur = head->unk06;
        while (cur != 0xFFFF) {
            cell = &D_main_bss_80137A5C[(u16)cur];
            if (cell->col == col && cell->row == row) {
                break;
            }
            cur = cell->unk06;
        }
        if (cur != 0xFFFF) {
            return cell;
        }
        processGridCellByDistance(head, 1.0f);
        cell = getGridCellValueAt(x, y, 0);
        if (cell == NULL) {
            return NULL;
        }
        cell->col = col;
        cell->row = row;
        cell->u.s.flags |= 0x20;
        cell->unk06 = head->unk06;
        if (cell->unk06 != 0xFFFF) {
            D_main_bss_80137A5C[head->unk06].unk04 = cell->index;
        }
        /* needed to match: the do-while (0) keeps the scheduler from moving the return value copy
           (move v0,a1) above these stores */
        do {
            cell->unk08 = head->index;
            cell->unk04 = cell->unk08;
            head->unk06 = cell->index;
        } while (0);
        return cell;
    }
    head = getGridCellValueAt(x, y, 1);
    if (head == NULL) {
        return NULL;
    }
    processGridCellByDistance(head, 1.0f);
    return clampGridCellLookup(col, row);
}

extern u16 *D_main_bss_80136DCC; /* D_main_bss_80136DC0.tex_pointer; the asm names it separately */
extern s32 D_main_8009DED0;

void processGridCellByDistance(struct GridCellNode *cell, f32 dist) {
    u32 i;
    u16 slot;
    u16 entry;
    u16 tileIdx;
    s32 e;
    s32 nx;
    s32 pv;
    s32 ent;
    struct GridCellNode *cells;
    struct GridCellNode *pool;
    struct GridCellNode *link;
    struct GridLayerNode *layer;
    struct hmp_tile *tile;
    u16 *map;
    u16 *tex;
    struct hmp_context *ctx;
    s32 ofs;

    if (dist < 0.8f) {
        if (cell->prev == 3) {
            return;
        }
        if (dist < 0.5f) {
            return;
        }
    }
    if (cell->unk1E != 0xFFFF) {
        if (cell->next != 0xFFFF) {
            D_main_bss_80137A5C[cell->next].prev = cell->prev;
        }
        cells = D_main_bss_80137A5C;
        cells[cell->prev].next = cell->next;
        cell->next = cells[0].next;
        if (cell->next != 0xFFFF) {
            cells[cell->next].prev = cell->index;
        }
        cell->prev = 0;
        D_main_bss_80137A5C[0].next = cell->index;
        if (cell->u.s.flags & 0x20) {
            processGridCellByDistance(&D_main_bss_80137A5C[cell->unk08], 1.0f);
        }
    } else {
        i = cell->col + cell->row * D_main_bss_80136DC0.width;
        pool = D_main_bss_80137A5C;
        slot = D_main_bss_80136FC0;
        pool[cell->next].prev = cell->prev;
        pool[cell->prev].next = cell->next;
        cell->next = pool[0].next;
        if (cell->next != 0xFFFF) {
            pool[cell->next].prev = cell->index;
        }
        cell->prev = 0;
        D_main_bss_80137A5C[0].next = cell->index;
        if (cell->u.s.flags & 0x20) {
            link = &D_main_bss_80137A5C[cell->unk08];
            i = link->col + link->row * D_main_bss_80136DC0.width;
            cell->unk1E = link->unk1E;
            processGridCellByDistance(link, 1.0f);
        } else {
            cell->unk08 = 0xFFFF;
            cell->unk06 = 0xFFFF;
            cell->unk04 = 0xFFFF;
            nx = gDoublyLinkedNodePool12[slot].next;
            if (nx != 0xFFFF) {
                gDoublyLinkedNodePool12[nx].prev = gDoublyLinkedNodePool12[slot].prev;
            }
            pv = gDoublyLinkedNodePool12[slot].prev;
            if (pv != 0xFFFF) {
                gDoublyLinkedNodePool12[pv].next = gDoublyLinkedNodePool12[slot].next;
            } else {
                D_main_bss_80136FC0 = gDoublyLinkedNodePool12[slot].next;
            }
            gDoublyLinkedNodePool12[slot].next = D_main_bss_80136DC0.unk08[i];
            if (gDoublyLinkedNodePool12[slot].next != 0xFFFF) {
                gDoublyLinkedNodePool12[D_main_bss_80136DC0.unk08[i]].prev = slot;
            }
            gDoublyLinkedNodePool12[slot].prev = 0xFFFF;
            gDoublyLinkedNodePool12[slot].unk04 = 0;
            do {
                gDoublyLinkedNodePool12[slot].unk06 = i;
            } while (0);
            D_main_bss_80136DC0.unk08[i] = slot | 0x8000;
            gDoublyLinkedNodePool12[slot].ukn08 = (u32)cell;
            cell->unk1E = slot;
        }
        do {
            /* integer address arithmetic: ofs holds the tile offset here and the tex entry address below; sharing
               one variable gives the later address the a2 preference this one has */
            ofs = i * 2;
            tileIdx = *(u16 *)(ofs + (s32)D_main_bss_80136DC0.tile_indices);
        } while (0);
        tile = &D_main_bss_80136DC0.tiles[tileIdx & 0x1FFF];
        if (tileIdx & 0x8000) {
            cell->u.s.flags |= 4;
        }
        if (*(u16 *)(ofs + (s32)D_main_bss_80136DC0.tile_indices) & 0x4000) {
            cell->u.s.flags |= 8;
        }
        if (tile->flags & 8) {
            cell->u.s.flags |= 0x40;
        }
        if (tile->flags & 0x10) {
            cell->u.s.flags |= 0x80;
        }
        cell->unk44 = tile->height_values;
        cell->unk30[4] = 0;
        cell->unk30[3] = 0;
        cell->unk30[2] = 0;
        cell->unk30[1] = 0;
        cell->unk30[0] = 0;
        cell->unk36[4] = 0;
        cell->unk36[3] = 0;
        cell->unk36[2] = 0;
        cell->unk36[1] = 0;
        cell->unk36[0] = 0;
        cell->unk54[0].unk3 = 1;
        cell->unk4C = 0;
        cell->unk1C = tile->texmap_idx;
    }
    /* the shift is done before the return check and copied after it (target: a1, then move t1,a1); holding it in tex shares tex's pseudo */
    tex = (u16 *)(cell->unk1C << 1);
    if (cell->unk1C == 0xFFFF) {
        return;
    }
    slot = (s32)tex;
    ctx = &D_main_bss_80136DC0;
    // TODO(revisit): owner-approved dead-code trick (2026-12-03): a dead store behind a NULL check on tex.
    // flow deletes the store (nx is reassigned below) and jump2 the empty branch, but the test keeps the shift
    // in tex live past ctx's birth, which keeps ctx out of a1 so that it takes t2.
    if (tex == NULL) {
        nx = 0;
    }
    ofs = slot * 2 + (s32)ctx->tex_pointer;
    nx = *(u16 *)ofs;
    if (nx & 0x8000) {
        *(u16 *)ofs = nx | 0x4000;
        tex = (u16 *)ctx->tex_pointer;
        slot = (tex[slot] & 0x3FFF) << 1;
        ent = tex[slot | 1];
        /* compiled-out macro: the do-while doubles the weight of the 0xFFFF constant's refs, so it is allocated
           before ctx and takes t0 */
        do {
            if (ent != 0xFFFF) {
                layer = &D_main_bss_80137614[ent & 0x3FFF];
                if (layer->isLoaded) {
                    tex[(cell->unk1C << 1) | 1] = layer->materialId;
                }
            }
        } while (0);
    }
    map = D_main_bss_80136DCC;
    entry = map[(u16)(slot | 1)];
    e = entry;
    if (e != 0xFFFF) {
        layer = &D_main_bss_80137614[e & 0x3FFF];
        if (!layer->isLoaded) {
            return;
        }
        if (layer->next != 0xFFFF) {
            D_main_bss_80137614[layer->next].prev = layer->prev;
        }
        D_main_bss_80137614[layer->prev].next = layer->next;
        layer->next = D_main_bss_80137614[0].next;
        if (layer->next != 0xFFFF) {
            D_main_bss_80137614[layer->next].prev = entry;
        }
        layer->prev = 0;
        D_main_bss_80137614[0].next = entry;
        cell->unk4C = layer->materialId;
        return;
    }
    for (i = 0; i < 0x20; i++) {
        if (D_main_bss_80137A20[i] == 0) {
            break;
        }
    }
    entry = D_main_bss_80137614[3].next;
    if (entry == 4 || i >= 0x20) {
        return;
    }
    layer = &D_main_bss_80137614[entry];
    ((u16 *)D_main_bss_80136DC0.tex_pointer)[(u16)(slot | 1)] = entry;
    if (layer->unk08 != 0xFFFF) {
        ((u16 *)D_main_bss_80136DC0.tex_pointer)[layer->unk08 | 1] = 0xFFFF;
    }
    D_main_bss_80137614[layer->next].prev = layer->prev;
    D_main_bss_80137614[layer->prev].next = layer->next;
    layer->next = D_main_bss_80137614[0].next;
    if (layer->next != 0xFFFF) {
        D_main_bss_80137614[layer->next].prev = entry;
    }
    layer->prev = 0;
    D_main_bss_80137614[0].next = entry;
    layer->unk08 = slot;
    layer->isLoaded = 0;
    D_main_bss_80137A20[i] = 1;
    D_main_bss_80137620[i].texture = (struct HudTextureRef *)layer;
    D_main_bss_80137620[i].index = ((u16 *)D_main_bss_80136DC0.tex_pointer)[layer->unk08];
    sendServiceMessage(D_main_bss_80138920, D_main_bss_80137A40, (struct D_80111100_type *)&D_main_bss_80137620[i], 0);
    D_main_8009DED0++;
}

void recycleGridCellToFreeList(void) {
    s32 i;
    s32 j;
    s32 idx;
    s32 idx2;
    u16 cur;
    u16 cur2;
    struct GridCellNode *node;
    struct GridCellNode *cells;
    struct GridLayerNode *node2;
    struct GridLayerNode *layers;

    cur = D_main_bss_80137A5C[2].next;
    idx = cur;
    if (idx != 0xFFFF) {
        node = (struct GridCellNode *)(idx * sizeof(struct GridCellNode) + (s32)D_main_bss_80137A5C);
        node->prev = D_main_bss_80137A5C[4].prev;
        D_main_bss_80137A5C[D_main_bss_80137A5C[4].prev].next = cur;
        if (node->next != 0xFFFF) {
            do {
                cur = D_main_bss_80137A5C[idx].next;
                idx = cur;
            } while (D_main_bss_80137A5C[idx].next != 0xFFFF);
        }
        D_main_bss_80137A5C[cur].next = 4;
        D_main_bss_80137A5C[4].prev = cur;
    }
    cells = D_main_bss_80137A5C;
    for (i = 2; i > 0; i--) {
        if ((cells[i].next = cells[i - 1].next) != 0xFFFF) {
            cells[cells[i].next].prev = i;
        }
    }
    D_main_bss_80137A5C[0].next = 0xFFFF;

    cur2 = D_main_bss_80137614[2].next;
    idx2 = cur2;
    if (idx2 != 0xFFFF) {
        node2 = (struct GridLayerNode *)(idx2 * sizeof(struct GridLayerNode) + (s32)D_main_bss_80137614);
        node2->prev = D_main_bss_80137614[4].prev;
        D_main_bss_80137614[D_main_bss_80137614[4].prev].next = cur2;
        if (node2->next != 0xFFFF) {
            do {
                cur2 = D_main_bss_80137614[idx2].next;
                idx2 = cur2;
            } while (D_main_bss_80137614[idx2].next != 0xFFFF);
        }
        D_main_bss_80137614[cur2].next = 4;
        D_main_bss_80137614[4].prev = cur2;
    }
    layers = D_main_bss_80137614;
    for (j = 2; j > 0; j--) {
        if ((layers[j].next = layers[j - 1].next) != 0xFFFF) {
            layers[layers[j].next].prev = j;
        }
    }
    D_main_bss_80137614[0].next = 0xFFFF;
}

void rs_free(void *);

void freeGridCellBuffers(void) {
    rs_free(D_main_bss_80137A5C);
    rs_free(D_main_bss_80137A54);
    rs_free(D_main_bss_80137A4C);
    rs_free(D_main_bss_80137A68[0]);
}

extern OSId D_main_bss_80137A40;
extern void *D_main_bss_80137A48;

void teardownGridLayerWorker(void) {
    rs_free(D_main_bss_80137614);
    // original game bug, kept to match: unregisters the HUD texture worker without waiting for an in-flight
    // setupAssetDma reply; safe only because its queue drains during the last frame's wait (ISSUES.md P2a)
    unregisterServiceWorker(D_main_bss_80137A40);
    teardownAssetDma(D_main_bss_80138920, D_main_bss_80137A48);
}

extern u8 D_main_bss_80137A20[];

void hudDisplayUpdateWorker(OSId *arg0) {
    struct HudTextureRequest *request;
    u8 *data;
    u32 *tlut;
    s32 i;
    u32 size;

    while (1) {
        size = 0x820;
        request = recvServiceMessage(*arg0);
        data = getTextureDataByMaterialId(request->texture->materialId);
        tlut = (u32 *)getTextureTlutEntry(request->texture->tlutId);
        setupAssetDma(*arg0, NULL, D_main_bss_80137A48, request->index * 0x820, size, data);
        for (i = 0; i < 8; i++) {
            tlut[i] = ((u32 *)(data + 0x800))[i];
        }
        returnOne_80023334(request->texture->materialId, data);
        returnOne_8002335C(request->texture->tlutId, tlut);
        request->texture->isLoaded = 1;
        D_main_bss_80137A20[request->busySlot] = 0;
    }
}

INCLUDE_ASM("asm/nonmatchings/main/grid_cell_cache", fake_func_800496F4);

/* Rodata padding: three words that follow 0.5f (D_main_8003A810, which the C now emits) in the original, emitted
 * so the next file's rodata starts at the same offset. Not referenced. */
const u32 rodata_padding_grid_cell_cache[] = { 0xAFB005A8, 0xAFA70564, 0xAFA00010 };
