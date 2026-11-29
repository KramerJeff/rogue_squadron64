#include "common.h"

#include "main/47220.h"
#include "main/6C310.h"
#include "main/42AF0.h"
#include "common_variables.h"

struct UnkLevelDat {
    struct dat_file_header *unk00;
    f32 originX; /* 0x04 */
    f32 originZ; /* 0x08 */
    u8 pad0C[8];
    s32 width;   /* 0x14 */
    s32 depth;   /* 0x18 */
    u16 *unk1C;  /* head node index per grid cell */
};

extern struct UnkLevelDat D_main_bss_801375D8;
extern u16 D_main_bss_80136FC0;
extern struct hmp_related_linked_list *gDoublyLinkedNodePool12;

void parseDatItemCommon(void *item, f32 *pos) {
    s32 x;
    s32 z;
    s32 cell;
    u16 head;
    struct hmp_related_linked_list *node;

    x = (s32)((pos[0] - D_main_bss_801375D8.originX) * 0.25f);
    if (x < 0) {
        x = 0;
    } else if (x >= D_main_bss_801375D8.width) {
        x = D_main_bss_801375D8.width - 1;
    }
    z = (s32)((pos[2] - D_main_bss_801375D8.originZ) * 0.25f);
    if (z < 0) {
        z = 0;
    } else if (z >= D_main_bss_801375D8.depth) {
        z = D_main_bss_801375D8.depth - 1;
    }
    cell = x + z * D_main_bss_801375D8.width;
    head = D_main_bss_80136FC0;
    if (head != 0xFFFF) {
        node = &gDoublyLinkedNodePool12[head];
        D_main_bss_80136FC0 = node->next;
        if (D_main_bss_80136FC0 != 0xFFFF) {
            gDoublyLinkedNodePool12[D_main_bss_80136FC0].prev = 0xFFFF;
        }
        node->next = D_main_bss_801375D8.unk1C[cell];
        if (node->next != 0xFFFF) {
            gDoublyLinkedNodePool12[node->next].prev = head;
        }
        node->prev = 0xFFFF;
        node->unk06 = cell;
        node->unk04 = 3;
        node->ukn08 = (u32)item;
        D_main_bss_801375D8.unk1C[cell] = head;
    }
}

INCLUDE_ASM("asm/nonmatchings/main/47220", loadDatFile);

INCLUDE_ASM("asm/nonmatchings/main/47220", updateActiveGridCellState);

INCLUDE_ASM("asm/nonmatchings/main/47220", parseDatItemSubtypes1To5);

extern void *D_main_bss_801375D0;
void rs_free(void *);

void freeLevelDatBuffers(void) {
    rs_free(D_main_bss_801375D0);
    D_main_bss_801375D0 = NULL;
    rs_free(D_main_bss_801375D8.unk00);
    rs_free(D_main_bss_801375D8.unk1C);
}


void *getLevelDatItemByName(char *arg0) {
    return getDatItemByName(D_main_bss_801375D8.unk00, arg0);
}

static inline void *getDatItemInline(struct dat_file_header *hdr, char *name) {
    u8 *s;
    u8 *t;
    u32 hash = 0xFFFF;
    struct data_hashmap_bucket *b;

    s = (u8 *)name;
    while (*s != 0) {
        hash = *s++ + (u16)hash * 33;
    }
    b = hdr->buckets[hash & 0xFF];
    if (b == NULL) {
        return NULL;
    }
    for (; b->dat_entry != (void *)-1; b++) {
        s = (u8 *)name;
        t = (u8 *)b->entry_name;
        while (*s == *t) {
            if (*s == 0) {
                break;
            }
            s++;
            t++;
        }
        if (*s == 0 && *t == 0) {
            return b->dat_entry;
        }
    }
    return NULL;
}

void *getDatItemByName(struct dat_file_header *hdr, char *name) {
    return getDatItemInline(hdr, name);
}

void *findDatItemInTableByName(struct dat_file_header *hdr, u32 *out, char *name) {
    u8 *item = getDatItemInline(hdr, name);

    if (item != NULL && out != NULL) {
        out[0] = *(u32 *)(item + 0x1C);
        out[1] = *(u32 *)(item + 0x20);
        out[2] = *(u32 *)(item + 0x20) + *(u32 *)(item + 0x1C) * 12;
    }
    return item;
}

extern s32 D_8010CA1C;
extern Vec3f D_main_bss_801375F8;

Vec3f *getCutsceneRuntimeContext(void);

s32 isNpcWithinActiveReferenceRange(Vec3f arg0) {
    f32 *ref;

    if (D_main_bss_80130B39 == 0) {
        if (!(D_8010CA1C & 8)) {
            ref = getCraftRecordByIdx(0);
        } else {
            ref = D_main_bss_801375F8;
        }
    } else {
        ref = (f32 *)getCutsceneRuntimeContext();
    }
    return isPointXzWithinRangeOfRef(ref, arg0);
}

s32 isPointXzWithinRangeOfRef(Vec3f arg0, Vec3f arg1) {
    f32 xdist;
    f32 zdist;

    xdist = (arg0[0] - arg1[0]) * 0.25f;
    zdist = (arg0[2] - arg1[2]) * 0.25f;
    if (144.0f < ((xdist * xdist) + (zdist * zdist))) {
        return 0;
    } else {
        return 1;
    }
}

static const u32 rodata_padding = 0x8FA605E8;

void lookupActivePlayerCraftGridCell(void) {
    f32 *pos;

    if (!(D_8010CA1C & 8)) {
        pos = getCraftRecordByIdx(0);
    } else {
        pos = D_main_bss_801375F8;
    }
    updateActiveGridCellState(pos);
}
