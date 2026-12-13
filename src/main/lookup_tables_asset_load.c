// Priority-sorted lists of UI elements (struct UiLookupTable, in hud.h): insert, remove, re-prioritise,
// get/set an entry's active byte, and rebuildActiveDisplayObjectList, which links the active, visible elements
// through their next/prev pointers. Also load_asset / load_asset_with_malloc_flags, which allocate a buffer
// and read a whole asset from the data blob into it (the synchronous open/read/close requests of asset_dma_manifest.c).
#include "common.h"

#include "PR/os.h"
#include "common_types.h"
#include "hmp.h"
#include "main/player_struct_init.h"
#include "main/terrain_grid_raster.h"
#include "main/grid_cell_cache.h"

#include "main/main_heap.h"
#include "main/lookup_tables_asset_load.h"
#include "main/asset_dma_manifest.h"

void insertLookupEntry(struct UiLookupTable *table, void *elem, u8 priority) {
    u8 i;
    u8 j;

    for (i = 0; i < table->size; i++) {
        if (table->list[i].elem == elem) return;
    }

    for (i = 0; i < table->size; i++) {
        if (table->list[i].priority >= priority) break;
    }

    for (j = table->size; j > i ; j--) {
        table->list[j].elem     = table->list[j - 1].elem;
        table->list[j].priority = table->list[j - 1].priority;
        table->list[j].active   = table->list[j - 1].active;
    }

    table->list[i].elem     = elem;
    table->list[i].priority = priority;
    table->list[i].active   = 0;
    table->size++;
}

void removeLookupTableEntry(struct UiLookupTable *table, struct ui_element_mk2 *elem) {
    u8 i;
    u8 j;

    if (table->size != 0) {
        for (i = 0; i < table->size; i++) {
            if (table->list[i].elem == elem) break;
        }

        if (i != table->size) {
            for (j = i; j < table->size - 1; j++) {
                table->list[j].elem     = table->list[j + 1].elem;
                table->list[j].priority = table->list[j + 1].priority;
                table->list[j].active   = table->list[j + 1].active;
            }
        }
        table->size--;
    }
}

struct ui_element_mk2 *rebuildActiveDisplayObjectList(struct UiLookupTable *table) {
    u8 count;
    u8 i;
    struct ui_element_mk2 *elem;
    struct ui_element_mk2 *cur;
    struct ui_element_mk2 **active;

    active = rs_malloc(0x100 * sizeof(struct ui_element_mk2*), 0U);
    active[0] = NULL;
    count = 0;
    for (i = 0; i < table->size; i++) {
        if (table->list[i].active == 0) continue;
        elem = table->list[i].elem;
        if (((elem->flags & 1) != 0) && (elem->rgba.a == 0)) continue;
        if (elem->texture_count == 0) continue;
        if (elem->tileRows == 0) continue;
        active[count++] = elem;
    }

    for (i = 0; i < count; i++) {
        cur = active[i];
        if (i != 0) {
            cur->next = (struct ui_element *)active[i - 1];
        } else {
            cur->next = NULL;
        }
        cur = active[i];
        if (i != (count - 1)) {
            cur->prev = (struct ui_element *)active[i + 1];
        } else {
            cur->prev = NULL;
        }
    }

    elem = active[0];
    rs_free(active);
    return elem;
}


struct UiLookupTable *allocateSlotTable(u16 capacity) {
    struct UiLookupTable *table;

    table = rs_malloc(sizeof(struct UiLookupTable), 0U);
    table->list = rs_malloc(capacity * sizeof(struct UiLookupEntry), 0U);
    table->size = 0;
    table->capacity = capacity;
    return table;
}

void destroyLookupTable(struct UiLookupTable *table) {
    rs_free(table->list);
    rs_free(table);
}

u32 getLookupEntryActive(struct UiLookupTable *table, struct ui_element_mk2 *elem) {
    u8 i;

    for (i = 0; i < table->size; i++) {
        if (table->list[i].elem == elem) return table->list[i].active;
    }
    return 0;
}

void setLookupEntryActive(struct UiLookupTable *table, void *elem, u8 active) {
    u8 i;

    for (i = 0; i < table->size; i++) {
        if (table->list[i].elem == elem) {
            table->list[i].active = active;
            return;
        }
    }
}

void setLookupEntryPriority(struct UiLookupTable *table, struct ui_element_mk2 *elem, u8 priority) {
    u8 i;
    u8 active;

    for (i = 0; i < table->size; i++) {
        if (table->list[i].elem == elem) {
            active = table->list[i].active;
            removeLookupTableEntry(table, elem);
            insertLookupEntry(table, elem, priority);
            for (i = 0; i < table->size; i++) {
                if (table->list[i].elem == elem) {
                    table->list[i].active = active;
                    break;
                }
            }
            return;
        }
    }
}

void *load_asset_with_malloc_flags(char *name, u16 mallocFlags) {
    u32 size;
    void *buf;
    void *handle;

    size = get_asset_size_extra(gDataManifestSlot, name);
    buf = rs_malloc(size, mallocFlags);
    handle = (void *)findAssetAcrossSegments(gMainLoopWorkerId, NULL, gDataManifestSlot, name, 0U);
    setupAssetDma(gMainLoopWorkerId, NULL, handle, 0U, size, buf);
    teardownAssetDma(gMainLoopWorkerId, handle);
    return buf;
}

void *load_asset(char *name) {
    u32 size;
    void *buf;
    void *handle;

    size = get_asset_size_extra(gDataManifestSlot, name);
    buf = rs_malloc(size, 0U);
    handle = (void *)findAssetAcrossSegments(gMainLoopWorkerId, NULL, gDataManifestSlot, name, 0U);
    setupAssetDma(gMainLoopWorkerId, NULL, handle, 0U, size, buf);
    teardownAssetDma(gMainLoopWorkerId, handle);
    return buf;
}

INCLUDE_ASM("asm/nonmatchings/main/lookup_tables_asset_load", fake_func_80064934);
