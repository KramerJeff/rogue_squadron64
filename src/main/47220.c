#include "common.h"

#include "main/47220.h"
#include "main/6C310.h"
#include "main/42AF0.h"
#include "common_variables.h"
#include "game_settings.h"
#include "levels.h"
#include "hmp.h"
#include "main/02420.h"
#include "main/1D000.h"
#include "main/56F50.h"
#include "main/64EA0.h"
#include "main/65540.h"
#include "cinematic_overlay/1381D0.h"
#include "main/3F160.h"
#include "main/700B0.h"
#include "npc_common.h"

struct UnkLevelDat {
    struct dat_file_header *unk00;
    f32 originX; /* 0x04 */
    f32 originZ; /* 0x08 */
    f32 maxX;    /* 0x0C */
    f32 maxZ;    /* 0x10 */
    s32 width;   /* 0x14 */
    s32 depth;   /* 0x18 */
    u16 *unk1C;  /* head node index per grid cell */
};

/* Type 0 dat item (spawn and placement records): the fields this file touches. */
struct DatType0Item {
    struct dat_item_header header; /* 0x00 */
    Vec3f pos;                     /* 0x10 */
    Vec3f rot;                     /* 0x1C */
    Vec3f scale;                   /* 0x28 */
    u16 unk34;                     /* 0x34 */
    u8 pad36[0x16];
    u32 flags;                     /* 0x4C: 2 = no mesh name offset, 4 = not placed in the grid */
    u8 pad50[4];
    s32 unk54;                     /* 0x54 */
    u8 pad58[4];
    char *meshName;                /* 0x5C */
};

/* Any dat item seen as header and position (all a type 2 item has that the loader reads). */
struct DatPosItem {
    struct dat_item_header header; /* 0x00 */
    Vec3f pos;                     /* 0x10 */
};

/* Type 3 dat item (spline). */
struct DatType3Item {
    struct dat_item_header header; /* 0x00 */
    u8 pad10[0x10];
    void *unk20;                   /* 0x20 */
    u8 pad24[4];
    u32 unk28;                     /* 0x28: count for 0x2C */
    void *unk2C;                   /* 0x2C */
};

/* Type 6 dat item (boxes: LOD regions, music). */
struct DatType6Item {
    struct dat_item_header header; /* 0x00 */
    Vec3f pos;                     /* 0x10 */
    u8 pad1C[0xC];
    f32 sizeX;                     /* 0x28 */
    f32 unk2C;                     /* 0x2C */
    f32 sizeZ;                     /* 0x30 */
    u32 flags;                     /* 0x34: 0x80 = has an NPC handler */
};

/* Type 7 dat item (event triggers). */
struct DatType7Item {
    struct dat_item_header header; /* 0x00 */
    Vec3f pos;                     /* 0x10 */
    u8 pad1C[4];
    u32 flags;                     /* 0x20: 4 = not placed in the grid */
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

extern struct hmp_context D_main_bss_80136DC0;
extern Vec3f D_main_bss_80136FB0;
extern u8 D_main_bss_80130B3A;
extern u8 D_main_bss_80130BA0;
extern s32 D_main_bss_80137CE4;
extern s32 D_main_bss_801375D4;
extern struct DatType0Item **D_main_bss_801375D0;

int sprintf(char *, const char *, ...);
void parseDatEventTriggers(u8 **, s32);                         /* mission_overlay/0AB2D0 */
struct D_main_bss_801394E8_type *walkMeshdef0List(u8 *name);    /* main/56F50 */

struct dat_file_header *loadDatFile(s32 levelDir) {
    char path[40];
    Vec3f mn;
    Vec3f mx;
    struct dat_file_header *dat;
    s32 i;
    f32 v;

    sprintf(path, "%s/dat", levelDir);
    dat = load_asset(path);
    mn[0] = D_main_bss_80136DC0.unk20[0];
    mn[2] = D_main_bss_80136DC0.unk2C[0];
    mx[0] = D_main_bss_80136DC0.unk20[1];
    mx[2] = D_main_bss_80136DC0.unk2C[1];
    mn[1] = mx[1] = 0.0f;

    i = 0;
    if (dat->type0_count != 0) {
        struct DatType0Item **list = (struct DatType0Item **)((u8 *)dat + (u32)dat->type0_ptrs);

        dat->type0_ptrs = (struct dat_entry_type_0 **)list;
        /* Count tested again after the store, as in the target; a for loop here compiles to sltu against i. */
        if (dat->type0_count != 0) {
            do {
                struct DatType0Item *item;

                item = (struct DatType0Item *)((u8 *)list + (u32)list[i]);
                list[i] = item;
                if (item->header.item_name != NULL) {
                    item->header.item_name = (char *)item + (u32)item->header.item_name;
                    item->unk34 = 0xFFFF;
                    item->header.unk06 = 0xFFFF;
                    item->unk54 = 0x80000000;
                }
                if (!(item->flags & 2)) {
                    if (item->meshName != NULL) {
                        item->meshName = (char *)item + (u32)item->meshName;
                    }
                }
                if (D_main_bss_80130B39 != 0) {
                    switch (item->header.subtype) {
                        case 0x00:
                        case 0x0D:
                        case 0x14:
                        case 0x21:
                        case 0x28:
                        case 0x2A:
                        case 0x2B:
                        case 0x2E:
                        case 0x33:
                        case 0x41:
                        case 0x42:
                        case 0x44:
                        case 0x4A:
                        case 0x4B:
                            break;
                        case 0x32:
                            if (D_main_bss_80130BA0 != 0) {
                                item->header.subtype = 0xFFFF;
                            }
                            break;
                        default:
                            item->header.subtype = 0xFFFF;
                            break;
                    }
                } else if (gCurrentLevel == LEVEL_CORELLIA && gGameSettings.unk23 == 0 &&
                           item->header.subtype == DAT_TYPE_0_TIE_FIGHTER) {
                    item->header.subtype = DAT_TYPE_0_TIE_BOMBER;
                }
                v = item->pos[0];
                if (v < mn[0]) {
                    mn[0] = v;
                } else if (mx[0] < v) {
                    mx[0] = v;
                }
                v = item->pos[1];
                if (v < mn[1]) {
                    mn[1] = v;
                } else if (mx[1] < v) {
                    mx[1] = v;
                }
                v = item->pos[2];
                if (v < mn[2]) {
                    mn[2] = v;
                } else if (mx[2] < v) {
                    mx[2] = v;
                }
                i++;
            } while (i < dat->type0_count);
        }
    } else {
        dat->type0_ptrs = NULL;
    }

    i = 0;
    if (dat->type2_count != 0) {
        struct DatPosItem **list = (struct DatPosItem **)((u8 *)dat + (u32)dat->type2_ptrs);

        dat->type2_ptrs = (struct dat_entry_type_2 **)list;
        if (dat->type2_count != 0) {
            do {
                struct DatPosItem *item;

                item = (struct DatPosItem *)((u8 *)list + (u32)list[i]);
                list[i] = item;
                if (item->header.item_name != NULL) {
                    item->header.item_name = (char *)item + (u32)item->header.item_name;
                }
                v = item->pos[0];
                if (v < mn[0]) {
                    mn[0] = v;
                } else if (mx[0] < v) {
                    mx[0] = v;
                }
                v = item->pos[1];
                if (v < mn[1]) {
                    mn[1] = v;
                } else if (mx[1] < v) {
                    mx[1] = v;
                }
                v = item->pos[2];
                if (v < mn[2]) {
                    mn[2] = v;
                } else if (mx[2] < v) {
                    mx[2] = v;
                }
                i++;
            } while (i < dat->type2_count);
        }
    } else {
        dat->type2_ptrs = NULL;
    }

    i = 0;
    if (dat->type3_count != 0) {
        struct DatType3Item **list = (struct DatType3Item **)((u8 *)dat + (u32)dat->type3_ptrs);

        dat->type3_ptrs = (struct dat_entry_type_3 **)list;
        if (dat->type3_count != 0) {
            do {
                struct DatType3Item *item;

                item = (struct DatType3Item *)((u8 *)list + (u32)list[i]);
                list[i] = item;
                if (item->header.item_name != NULL) {
                    item->header.item_name = (char *)item + (u32)item->header.item_name;
                }
                if (item->unk20 != NULL) {
                    item->unk20 = (u8 *)item + (u32)item->unk20;
                }
                if (item->unk28 != 0) {
                    item->unk2C = (u8 *)item + (u32)item->unk2C;
                }
                i++;
            } while (i < dat->type3_count);
        }
    } else {
        dat->type3_ptrs = NULL;
    }

    i = 0;
    if (dat->type6_count != 0) {
        struct DatType6Item **list = (struct DatType6Item **)((u8 *)dat + (u32)dat->type6_ptrs);

        dat->type6_ptrs = (struct dat_entry_type_6 **)list;
        if (dat->type6_count != 0) {
            do {
                struct DatType6Item *item;

                item = (struct DatType6Item *)((u8 *)list + (u32)list[i]);
                list[i] = item;
                if (item->header.item_name != NULL) {
                    item->header.item_name = (char *)item + (u32)item->header.item_name;
                    item->header.unk06 = 0xFFFF;
                }
                switch (item->header.subtype) {
                    case DAT_TYPE_6_HIGH_LOD_BOX:
                        markHighLodCellsInGrid(item->pos[0], item->pos[0] + item->sizeX, item->pos[2],
                                               item->pos[2] + item->sizeZ);
                        break;
                    case DAT_TYPE_6_LOW_LOD_BOX:
                        markLowLodCellsInGrid(item->pos[0], item->pos[0] + item->sizeX, item->pos[2],
                                              item->pos[2] + item->sizeZ);
                        break;
                }
                i++;
            } while (i < dat->type6_count);
        }
    } else {
        dat->type6_ptrs = NULL;
    }

    i = 0;
    if (dat->type7_count != 0) {
        struct DatType7Item **list = (struct DatType7Item **)((u8 *)dat + (u32)dat->type7_ptrs);

        dat->type7_ptrs = (struct dat_entry_type_7 **)list;
        if (dat->type7_count != 0) {
            do {
                struct DatType7Item *item;

                item = (struct DatType7Item *)((u8 *)list + (u32)list[i]);
                list[i] = item;
                if (item->header.item_name != NULL) {
                    item->header.item_name = (char *)item + (u32)item->header.item_name;
                    item->header.unk06 = 0xFFFF;
                }
                i++;
            } while (i < dat->type7_count);
        }
    } else {
        dat->type7_ptrs = NULL;
    }

    if (dat->buckets != NULL) {
        dat->buckets = (struct data_hashmap_bucket **)((u8 *)dat->buckets + (u32)dat);
        for (i = 0; i < 0x100; i++) {
            struct data_hashmap_bucket *b;

            if (dat->buckets[i] != NULL) {
                b = (struct data_hashmap_bucket *)((u8 *)dat->buckets[i] + (u32)dat->buckets);
                dat->buckets[i] = b;
                for (; b->dat_entry != (void *)-1; b++) {
                    switch ((u32)b->dat_entry) {
                        case 0:
                            b->dat_entry = dat->type0_ptrs[(u32)b->entry_name];
                            b->entry_name = ((struct dat_item_header *)b->dat_entry)->item_name;
                            break;
                        case 2:
                            b->dat_entry = dat->type2_ptrs[(u32)b->entry_name];
                            b->entry_name = ((struct dat_item_header *)b->dat_entry)->item_name;
                            break;
                        case 3:
                            b->dat_entry = dat->type3_ptrs[(u32)b->entry_name];
                            b->entry_name = ((struct dat_item_header *)b->dat_entry)->item_name;
                            break;
                        case 6:
                            b->dat_entry = dat->type6_ptrs[(u32)b->entry_name];
                            b->entry_name = ((struct dat_item_header *)b->dat_entry)->item_name;
                            break;
                        case 7:
                            b->dat_entry = dat->type7_ptrs[(u32)b->entry_name];
                            b->entry_name = ((struct dat_item_header *)b->dat_entry)->item_name;
                            break;
                        default:
                            b->dat_entry = NULL;
                            b->entry_name = NULL;
                            break;
                    }
                }
            }
        }
    }

    if (D_main_bss_80130B3A == 1) {
        return dat;
    }
    D_main_bss_801375D8.unk00 = dat;

    if (mn[0] < 0.0f) {
        v = mn[0] - 4.0f - floatModulo(mn[0], 4.0f);
    } else {
        v = mn[0] - floatModulo(mn[0], 4.0f);
    }
    mn[0] = v;
    if (mn[2] < 0.0f) {
        v = mn[2] - 4.0f - floatModulo(mn[2], 4.0f);
    } else {
        v = mn[2] - floatModulo(mn[2], 4.0f);
    }
    mn[2] = v;
    if (mx[0] < 0.0f) {
        v = mx[0] - floatModulo(mx[0], 4.0f);
    } else {
        v = mx[0] + 4.0f - floatModulo(mx[0], 4.0f);
    }
    mx[0] = v;
    if (mx[2] < 0.0f) {
        v = mx[2] - floatModulo(mx[2], 4.0f);
    } else {
        v = mx[2] + 4.0f - floatModulo(mx[2], 4.0f);
    }
    mx[2] = v;

    D_main_bss_801375D8.width = (s32)((mx[0] - mn[0]) * 0.25f);
    if (D_main_bss_801375D8.width <= 0) {
        D_main_bss_801375D8.width = 1;
    }
    D_main_bss_801375D8.depth = (s32)((mx[2] - mn[2]) * 0.25f);
    if (D_main_bss_801375D8.depth <= 0) {
        D_main_bss_801375D8.depth = 1;
    }
    D_main_bss_801375D8.originX = mn[0];
    D_main_bss_801375D8.originZ = mn[2];
    D_main_bss_801375D8.maxX = mx[0];
    D_main_bss_801375D8.maxZ = mx[2];

    if (D_main_bss_80130B39 == 0) {
        parseDatEventTriggers((u8 **)dat->type7_ptrs, dat->type7_count);
    }
    load_dat_file_assets();

    if (D_main_bss_80130B39 != 0) {
        for (i = 0; i < D_main_bss_801375D8.unk00->type0_count; i++) {
            struct DatType0Item *item = (struct DatType0Item *)D_main_bss_801375D8.unk00->type0_ptrs[i];
            u16 subtype = item->header.subtype;

            if (subtype != 0xFFFF && subtype != DAT_TYPE_0_GENERIC_BUILDING && subtype != DAT_TYPE_0_SHIELD &&
                subtype != DAT_TYPE_0_POWER_GENERATOR) {
                if (item->meshName == NULL) {
                    item->meshName = getAssetNameForNpcType(subtype);
                }
                item->header.subtype = 0;
            }
        }
    }

    D_main_bss_801375D8.unk1C = rs_malloc(D_main_bss_801375D8.width * D_main_bss_801375D8.depth * 2, 0);
    for (i = 0; i < D_main_bss_801375D8.width * D_main_bss_801375D8.depth; i++) {
        D_main_bss_801375D8.unk1C[i] = 0xFFFF;
    }

    D_main_bss_801375D4 = 0;
    for (i = 0; i < dat->type0_count; i++) {
        struct DatType0Item *item = (struct DatType0Item *)dat->type0_ptrs[i];
        s32 kind;

        if (!(item->flags & 4)) {
            if (D_main_bss_80130B39 == 0) {
                kind = parseDatSpawnPositions((u8 *)item, D_main_bss_80137CE4);
            } else {
                kind = 1;
            }
            if (kind == 1) {
                item = (struct DatType0Item *)dat->type0_ptrs[i];
                parseDatItemCommon(item, item->pos);
            } else if (kind == 2) {
                D_main_bss_801375D4++;
            }
        }
    }

    if (D_main_bss_801375D4 != 0) {
        s32 n;

        D_main_bss_801375D0 = rs_malloc(D_main_bss_801375D4 * 4, 0);
        n = 0;
        for (i = 0; i < dat->type0_count; i++) {
            struct DatType0Item *item = (struct DatType0Item *)dat->type0_ptrs[i];

            if (!(item->flags & 4) && parseDatSpawnPositions((u8 *)item, D_main_bss_80137CE4) == 2) {
                D_main_bss_801375D0[n++] = (struct DatType0Item *)dat->type0_ptrs[i];
            }
        }
    } else {
        D_main_bss_801375D0 = NULL;
    }

    if (D_main_bss_80130B39 == 0) {
        for (i = 0; i < dat->type7_count; i++) {
            struct DatType7Item *item = (struct DatType7Item *)dat->type7_ptrs[i];

            if (!(item->flags & 4)) {
                parseDatItemCommon(item, item->pos);
            }
        }
        for (i = 0; i < dat->type6_count; i++) {
            struct DatType6Item *item = (struct DatType6Item *)dat->type6_ptrs[i];

            if (item->flags & 0x80) {
                setupNpcUpdateFunctions((u8 *)item);
            }
        }
    }

    sprintf(path, "%s/opkg", levelDir);
    load_hmt_and_hob(path, D_main_bss_80136FB0, 1, 0);
    if (gGameSettings.unk23 != 0) {
        sprintf(path, "%s/opkg2", levelDir);
        load_hmt_and_hob(path, D_main_bss_80136FB0, 1, 0);
    }
    if (gCurrentLevel == LEVEL_TALORAAN) {
        struct D_main_bss_801394E8_type *mesh = walkMeshdef0List((u8 *)"b_tsp_hi");

        if (mesh != NULL) {
            mesh->object_entry->afloat_list[2] *= 1.5f;
            releaseMeshAsset(mesh);
        }
    }
    return NULL;
}

INCLUDE_ASM("asm/nonmatchings/main/47220", updateActiveGridCellState);

#if 0
// NON_MATCHING: score 6 - instructions identical; relocs differ: target names D_main_bss_801375D8+0x14/+0x18 as D_main_bss_801375EC/F0 (needs D_main_bss_801375D8 size:0x20 in symbol_files)
void updateActiveGridCellState(Vec3f pos) {
    s32 x0;
    s32 x1;
    s32 z;
    s32 z1;
    s32 x;
    s32 cell;
    s32 i;
    f32 fx;
    f32 fz;
    f32 quarter = 0.25f;
    f32 ten = 10.0f;
    u16 n;
    u16 next;
    u16 prev;
    s32 kind;
    u8 hit;
    struct DatPosItem *item;

    fx = (pos[0] - D_main_bss_801375D8.originX) * quarter;
    x0 = fx - ten;
    fz = (pos[2] - D_main_bss_801375D8.originZ) * quarter;
    if (x0 < 0) {
        x0 = 0;
    } else if (x0 >= D_main_bss_801375D8.width) {
        x0 = D_main_bss_801375D8.width - 1;
    }
    z = fz - ten;
    if (z < 0) {
        z = 0;
    } else if (z >= D_main_bss_801375D8.depth) {
        z = D_main_bss_801375D8.depth - 1;
    }
    x1 = fx + ten;
    if (x1 < 0) {
        x1 = 0;
    } else if (x1 >= D_main_bss_801375D8.width) {
        x1 = D_main_bss_801375D8.width - 1;
    }
    z1 = fz + ten;
    if (z1 < 0) {
        z1 = 0;
    } else if (z1 >= D_main_bss_801375D8.depth) {
        z1 = D_main_bss_801375D8.depth - 1;
    }
    for (; z < z1; z++) {
        x = x0;
        cell = x + z * D_main_bss_801375D8.width;
        for (; x < x1; x++, cell++) {
            n = D_main_bss_801375D8.unk1C[(u16)cell];
            while (n != 0xFFFF) {
                item = (struct DatPosItem *)gDoublyLinkedNodePool12[n].ukn08;
                kind = item->header.subtype;
                if (D_main_bss_80130B39 == 0) {
                    hit = 0;
                    if (gDoublyLinkedNodePool12[n].unk04 == 3) {
                        if (isPointXzWithinRangeOfRef(pos, item->pos)) {
                            hit = isDatItemConditionMet((u8 *)gDoublyLinkedNodePool12[n].ukn08) != 0;
                        }
                    }
                } else {
                    hit = 0;
                    if (gDoublyLinkedNodePool12[n].unk04 == 3) {
                        hit = isPointXzWithinRangeOfRef(pos, item->pos) != 0;
                    }
                }
                if (hit) {
                    next = gDoublyLinkedNodePool12[n].next;
                    prev = gDoublyLinkedNodePool12[n].prev;
                    if (next != 0xFFFF) {
                        gDoublyLinkedNodePool12[next].prev = prev;
                    }
                    if (prev != 0xFFFF) {
                        gDoublyLinkedNodePool12[prev].next = next;
                    } else {
                        D_main_bss_801375D8.unk1C[(u16)cell] = next;
                    }
                    if (kind != 0xFFFF) {
                        setupNpcUpdateFunctions((u8 *)gDoublyLinkedNodePool12[n].ukn08);
                    }
                    gDoublyLinkedNodePool12[n].next = D_main_bss_80136FC0;
                    if (D_main_bss_80136FC0 != 0xFFFF) {
                        gDoublyLinkedNodePool12[D_main_bss_80136FC0].prev = n;
                    }
                    D_main_bss_80136FC0 = n;
                    gDoublyLinkedNodePool12[n].prev = 0xFFFF;
                    n = next;
                } else {
                    n = gDoublyLinkedNodePool12[n].next;
                }
            }
        }
    }
    for (i = 0; i < D_main_bss_801375D4; i++) {
        if (D_main_bss_801375D0[i] != NULL && isDatItemConditionMet((u8 *)D_main_bss_801375D0[i])) {
            setupNpcUpdateFunctions((u8 *)D_main_bss_801375D0[i]);
            D_main_bss_801375D0[i] = NULL;
        }
    }
}
#endif

extern s32 D_8010CA1C;
extern Vec3f D_main_bss_801375F8;

s32 applyNamedEffectParameterDefault(char *name, char *out, s32 arg2, u8 arg3); /* cinematic_overlay/1381D0 */

/* Body of isNpcWithinActiveReferenceRange (defined below), inlined into parseDatItemSubtypes1To5. */
static inline s32 isNpcWithinActiveReferenceRangeInline(Vec3f pos) {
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
    return isPointXzWithinRangeOfRef(ref, pos);
}

/* Context of parseDatItemSubtypes1To5 (self->unk04): a static prop placed from a type 0 dat item. */
struct DatPropCtx {
    struct D_main_bss_801394E8_type *mesh; /* 0x00 */
    struct DatType0Item *item;             /* 0x04 */
    Vec3f pos;                             /* 0x08 */
    u8 pad14[0x24];
    s32 outOfRange;                        /* 0x38: ticks spent out of range */
    f32 radius;                            /* 0x3C */
    struct DatNode dat;                    /* 0x40 */
};

/* The message argument of parseDatItemSubtypes1To5. */
union DatPropMsg {
    struct DatType0Item item;    /* 1: spawn */
    f32 dt;                      /* 3: tick */
    struct UnkRenderCtx *render; /* 4: draw */
    u16 slot;                    /* 5: hit, projectile slot */
};

s32 parseDatItemSubtypes1To5(struct D_80130BB8_type *self, u16 msg, union DatPropMsg *arg) {
    struct DatPropCtx *ctx = self->unk04;
    struct DatType0Item *item;
    char *name;
    u8 found;
    f32 s;
    char buf[16];

    switch (msg) {
        case 1:
            item = &arg->item;
            name = arg->item.meshName;
            if (D_main_bss_80130B39 == 1) {
                found = applyNamedEffectParameterDefault(name, buf, (s32)arg->item.pos, 0);
                if (found) {
                    name = buf;
                }
            }
            ctx->mesh = walkMeshdef0List((u8 *)name);
            if (ctx->mesh == NULL) {
                destroyNpcSlotByIndex(self->unk16);
                return 0;
            }
            ctx->mesh->unk08 |= 0x20;
            ctx->pos[0] = item->pos[0];
            ctx->pos[1] = item->pos[1];
            ctx->pos[2] = item->pos[2];
            buildRotationMatrixSlot0(ctx->mesh->meshdef0[0].mtx, item->rot[0]);
            composeRotationMatrixSlot1(ctx->mesh->meshdef0[0].mtx, item->rot[1]);
            composeRotationMatrixSlot2(ctx->mesh->meshdef0[0].mtx, item->rot[2]);
            applyScaleToMat3x4(ctx->mesh->meshdef0[0].mtx, item->scale[0], item->scale[1], item->scale[2]);
            addVec3At0x24(ctx->mesh->meshdef0[0].mtx, ctx->pos[0], ctx->pos[1], ctx->pos[2]);
            self->unk08 = ctx->pos;
            self->unk0C = (u32)ctx->mesh;
            popNpcSlotFromTail(D_main_bss_80139560[10], self);
            ctx->outOfRange = 0;
            ctx->item = item;
            if (ctx->item->scale[1] > ctx->item->scale[0]) {
                if (ctx->item->scale[2] < ctx->item->scale[1]) {
                    ctx->mesh->unk08 |= 0x400;
                    s = ctx->item->scale[1];
                } else {
                    ctx->mesh->unk08 |= 0x800;
                    s = ctx->item->scale[2];
                }
            } else if (ctx->item->scale[0] < ctx->item->scale[2]) {
                ctx->mesh->unk08 |= 0x800;
                s = ctx->item->scale[2];
            } else {
                s = ctx->item->scale[0];
            }
            ctx->radius = ctx->mesh->object_entry->afloat_list[2] * s;
            dispatchDatSubtypeByRandomIndex(&ctx->dat, (struct UnkDatMesh **)ctx->mesh);
            return 1;
        case 2:
            if (ctx->mesh != NULL) {
                parseDatItemCommon(ctx->item, ctx->item->pos);
                walkDatTreeAndCollectSubtypes(&ctx->dat, ctx->mesh);
                releaseMeshAsset(ctx->mesh);
            }
            self->unk16 = 0xFFFF;
            break;
        case 3:
            if (isNpcWithinActiveReferenceRangeInline(ctx->pos) != 0) {
                ctx->outOfRange = 0;
            } else if (++ctx->outOfRange >= 0x15) {
                destroyNpcSlotByIndex(self->unk16);
                return 1;
            }
            if (ctx->dat.unk00 != 0xFF) {
                walkDatTreeAndScaleLeafByFloat(&ctx->dat, (s32)ctx->mesh, arg->dt);
            }
            return 1;
        case 5:
            if (arg->slot != 0xFFFF) {
                arg->slot = 0xFFFF;
            }
            return 1;
        case 4:
            if (addNpcToVisibilityBucket(arg->render, ctx->mesh, (void *)ctx->pos, ctx->radius) != 0 &&
                ctx->dat.unk00 != 0xFF) {
                walkDatTreeAndVisitChildren(&ctx->dat, (struct UnkDatAttachOwner *)ctx->mesh,
                                            (struct UnkDatCamera *)arg);
            }
            break;
    }
    return 1;
}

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

s32 isNpcWithinActiveReferenceRange(Vec3f arg0) {
    return isNpcWithinActiveReferenceRangeInline(arg0);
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
