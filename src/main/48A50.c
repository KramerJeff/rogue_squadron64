#include "common.h"

#include "main/02420.h"
#include "main/48A50.h"
#include "main/07800.h"
#include "main/bss_80130BD0.h"
#include "main/1EE30.h"
#include "main/42AF0.h"
#include "hmp.h"

/* Doubly linked cell lists: entry 2 heads the list that is moved onto entry 4 (the free list). */
struct GridCellNode {
    u16 prev;       /* 0x00 */
    u16 next;       /* 0x02 */
    u16 unk04;      /* 0x04 */
    u16 unk06;      /* 0x06 */
    u16 unk08;      /* 0x08 */
    u16 unk0A;      /* 0x0A */
    u16 unk0C;      /* 0x0C */
    u16 unk0E;      /* 0x0E */
    u16 unk10;      /* 0x10 */
    u16 unk12;      /* 0x12 */
    u16 flags;      /* 0x14 */
    u16 index;      /* 0x16 */
    s16 col;        /* 0x18 */
    s16 row;        /* 0x1A */
    u8 pad1C[2];
    u16 unk1E;      /* 0x1E */
    u8 pad20[0x15];
    u8 unk35;       /* 0x35 */
    u8 pad36[0xA];
    s16 unk40;      /* 0x40 */
    s16 unk42;      /* 0x42 */
    u8 pad44[4];
    void *unk48;    /* 0x48 */
    u8 pad4C[2];
    u16 unk4E;      /* 0x4E */
    u8 pad50[4];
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

INCLUDE_ASM("asm/nonmatchings/main/48A50", allocAndInitGridCellArray);

#if 0
// NON_MATCHING: score 44 - regalloc/scheduling: in the target the malloc result and the 3-cell init pointer share a0 and the loop counters a1 (here a0/a2 swapped); the A4C table loop keeps a copy of the bound in a2 and the pointer in a0
void allocAndInitGridCellArray(s32 count) {
    s32 i;
    s32 j;
    s32 k;
    struct GridCellNode *cell;
    struct GridCellNode *cells;
    struct GridCellNode *head;
    u16 *table;
    u16 val;
    s32 n;
    void *buf;

    cells = rs_malloc(count * sizeof(struct GridCellNode), 0);
    D_main_bss_80137A5C = cells;
    D_main_bss_80137610 = count;
    for (k = 0; k < count; k++) {
        cells[k].index = k;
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
        cell->unk12 = 0;
        cell->unk10 = 0;
        cell->unk0E = 0;
        cell->unk0C = 0;
        cell->unk0A = 0;
    }
    head = D_main_bss_80137A5C;
    head[5].prev = 3;
    head[count - 1].next = 4;
    for (i = 0; i < 3; i++) {
        head->next = 0xFFFF;
        head->prev = 0xFFFF;
        head->unk04 = 0xFFFF;
        head->unk06 = 0xFFFF;
        head->unk08 = 0xFFFF;
        head++;
    }
    D_main_bss_80137A70 = count * 2;
    cell = &D_main_bss_80137A5C[3];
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
    table = rs_malloc(D_main_bss_80137A70 * 2, 0);
    D_main_bss_80137A4C = table;
    n = D_main_bss_80137A70;
    val = 1;
    for (i = 0; i < n; i++) {
        *table++ = val;
        val += 5;
    }
    D_main_bss_80137A58 = D_main_bss_80137A72;
    D_main_bss_80137A60 = count / 10;
    buf = rs_malloc(D_main_bss_80137A60 * 200, 0);
    D_main_bss_80137A68[0] = buf;
    D_main_bss_80137A68[1] = (u8 *)buf + D_main_bss_80137A60 * 100;
}
#endif

int sprintf(char *, const char *, ...);
void hudDisplayUpdateWorker(OSId *);
extern OSId D_main_bss_80137A40;
extern void *D_main_bss_80137A48;
extern u8 D_main_bss_80137A20[];
extern struct {
    u8 pad00[0x1C];
    u8 busySlot;
    u8 pad1D[3];
} D_main_bss_80137620[32];

struct LevelTexCacheBuf {
    struct texture_entry tex;   /* 0x00 */
    struct material_entry mat;  /* 0x34 */
    u8 pixels[0x1000];          /* 0x58 */
    u8 palette[0x314];          /* 0x1058 */
};

INCLUDE_ASM_OFF(loadLevelTextureCache);

#if 1
// NON_MATCHING: draft
void loadLevelTextureCache(s32 arg0) {
    s32 i;
    s32 id;
    u8 *p;
    s32 one;
    struct LevelTexCacheBuf *buf;
    struct GridLayerNode *layers;
    struct GridLayerNode *node;
    struct GridLayerNode *tail;
    u16 slot;

    D_main_bss_80137A44 = (u32)(getLoadedTextureCount() - arg0) / 2112 + 4;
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

    buf = rs_malloc(sizeof(struct LevelTexCacheBuf), 0);
    p = (u8 *)buf + 0xFFF;
    for (i = 0xFFF; i >= 0; i--) {
        p[0x58] = i;
        p--;
    }
    for (i = 0; i < 0x100; i++) {
        buf->palette[i * 3 + 2] = i * 16;
        buf->palette[i * 3] = i * 16;
        buf->palette[i * 3 + 1] = i * 16;
    }
    one = 1;
    buf->mat.alwaysa = one;
    buf->tex.one = one;
    buf->mat.material_type = one;
    buf->tex.pixel_offsets[0] = buf->pixels;
    buf->tex.height = 0x40;
    buf->tex.width = 0x40;
    buf->tex.flags_type = 0x20;
    buf->tex.plte_offset = buf->palette;
    buf->mat.zero = 0;
    buf->tex.texture_name_offset = buf->mat.material_name;
    buf->mat.misc_float = 0.2f;
    buf->mat.one = 1.0f;
    for (i = 5; i < D_main_bss_80137A44; i++) {
        sprintf(buf->mat.material_name, "ltex_cache_%d", i);
        D_main_bss_80137614[i].materialId = registerHmtTextureInTable(&buf->mat, &buf->tex, 0);
        D_main_bss_80137614[i].tlutId = getTextureAttrBySlot(D_main_bss_80137614[i].materialId);
        D_main_bss_80137614[i].unk08 = 0xFFFF;
    }
    rs_free(buf);
    D_main_bss_80137A48 = (void *)findAssetAcrossSegments(D_main_bss_80138920, NULL, D_main_bss_80137CFC, "level/tex", 0);
    for (i = 0; i < 0x20; i++) {
        D_main_bss_80137A20[i] = 0;
        D_main_bss_80137620[i].busySlot = i;
    }
    D_main_bss_80137A40 = registerServiceWorker(0x42, 0x800, 0xA, hudDisplayUpdateWorker);
    startServiceWorker(D_main_bss_80137A40);
    getLoadedTextureCount();
}
#endif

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

INCLUDE_ASM("asm/nonmatchings/main/48A50", getGridCellValueAt);

extern struct hmp_context D_main_bss_80136DC0;
extern u16 D_main_bss_80136DFA;
extern struct hmp_related_linked_list *gDoublyLinkedNodePool12;
struct GridCellNode *getGridCellValueAt(s32, s32, s32);
void processGridCellByDistance(struct GridCellNode *, f32);

INCLUDE_ASM("asm/nonmatchings/main/48A50", clampGridCellLookup);

#if 0
// NON_MATCHING: score 43 - regalloc: x/y swapped (target x=s2, y=s1; col=s4, row=s3 now match); the target returns the new cell via move v0,a1 late (here an early copy) and an idx temp lands in v1 instead of v0
struct GridCellNode *clampGridCellLookup(s32 col, s32 row) {
    s32 x;
    s32 y;
    s32 idx;
    s32 lim;
    s32 entryIdx;
    s32 inRange;
    s32 cur;
    u16 entry;
    struct GridCellNode *head;
    struct GridCellNode *cell;
    struct GridCellNode *cells;

    {
        if (col < 0) {
            x = 0;
            if (row >= 0) {
                lim = D_main_bss_80136DFA;
                y = row;
                goto clampY;
            }
            goto zeroY;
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
                goto zeroY;
            }
        } else if (row < 0) {
            x = 0;
            if (col >= 0) {
                x = col;
                if (!inRange) {
                    x = D_main_bss_80136DC0.width - 1;
                }
            }
zeroY:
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
        entry = D_main_bss_80136DC0.unk08[x + y * D_main_bss_80136DC0.width];
        entryIdx = entry;
        if (entryIdx != 0xFFFF && (entry & 0x8000)) {
            head = (struct GridCellNode *)gDoublyLinkedNodePool12[entryIdx & 0x7FFF].ukn08;
            cur = head->unk06;
            if (cur != 0xFFFF) {
                cells = D_main_bss_80137A5C;
                idx = (u16)cur;
                do {
                    if (row) {
                        cell = &cells[idx];
                    } else {
                        cell = &cells[idx];
                    }
                    if (cell->col == col && cell->row == row) {
                        break;
                    }
                    cur = cell->unk06;
                    idx = (u16)cur;
                } while (cur != 0xFFFF);
                if (cur != 0xFFFF) {
                    return cell;
                }
            }
            processGridCellByDistance(head, 1.0f);
            cell = getGridCellValueAt(x, y, 0);
            if (cell == NULL) {
                return NULL;
            }
            cell->col = col;
            cell->row = row;
            cell->flags |= 0x20;
            cell->unk06 = head->unk06;
            if (cell->unk06 != 0xFFFF) {
                D_main_bss_80137A5C[head->unk06].unk04 = cell->index;
            }
            cell->unk08 = head->index;
            cell->unk04 = cell->unk08;
            head->unk06 = cell->index;
            return cell;
        }
        head = getGridCellValueAt(x, y, 1);
        if (head == NULL) {
            return NULL;
        }
        processGridCellByDistance(head, 1.0f);
        return clampGridCellLookup(col, row);
    }
}
#endif

INCLUDE_ASM("asm/nonmatchings/main/48A50", processGridCellByDistance);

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

extern void *D_main_bss_80137A48;

void teardownGridLayerWorker(void) {
    rs_free(D_main_bss_80137614);
    unregisterServiceWorker(D_main_bss_80137A40);
    teardownAssetDma(D_main_bss_80138920, D_main_bss_80137A48);
}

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
};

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

INCLUDE_ASM("asm/nonmatchings/main/48A50", fake_func_800496F4);

INCLUDE_RODATA("asm/nonmatchings/main/48A50", D_main_8003A810);
