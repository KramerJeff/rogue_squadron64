#include "common.h"

#include "main/48A50.h"
#include "main/07800.h"
#include "main/bss_80130BD0.h"

u8 *getTextureDataByMaterialId(u16);
u8 *getTextureTlutEntry(u16);
s32 returnOne_80023334(u16, void *);
s32 returnOne_8002335C(u16, void *);

INCLUDE_ASM("asm/nonmatchings/main/48A50", allocAndInitGridCellArray);

INCLUDE_ASM("asm/nonmatchings/main/48A50", loadLevelTextureCache);

INCLUDE_ASM("asm/nonmatchings/main/48A50", buildGridCellAdjacencyTable);

INCLUDE_ASM("asm/nonmatchings/main/48A50", getGridCellValueAt);

INCLUDE_ASM("asm/nonmatchings/main/48A50", clampGridCellLookup);

INCLUDE_ASM("asm/nonmatchings/main/48A50", processGridCellByDistance);

/* Doubly linked cell lists: entry 2 heads the list that is moved onto entry 4 (the free list). */
struct GridCellNode {
    u16 prev;       /* 0x00 */
    u16 next;       /* 0x02 */
    u8 unk04[0xB4];
}; // size = 0xB8

struct GridLayerNode {
    u16 prev;       /* 0x00 */
    u16 next;       /* 0x02 */
    u8 unk04[8];
}; // size = 0xC

extern struct GridCellNode *D_main_bss_80137A5C;
extern struct GridLayerNode *D_main_bss_80137614;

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

extern void *D_main_bss_80137A4C;
extern void *D_main_bss_80137A54;
extern void *D_main_bss_80137A68;
void rs_free(void *);

void freeGridCellBuffers(void) {
    rs_free(D_main_bss_80137A5C);
    rs_free(D_main_bss_80137A54);
    rs_free(D_main_bss_80137A4C);
    rs_free(D_main_bss_80137A68);
}

extern OSId D_main_bss_80137A40;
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
