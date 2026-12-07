#ifndef MAIN_LOOKUP_TABLES_ASSET_LOAD_H
#define MAIN_LOOKUP_TABLES_ASSET_LOAD_H

#include "hud.h"

void  insertLookupEntry(struct UiLookupTable*, struct ui_element_mk2*, u8);
void  removeLookupTableEntry(struct UiLookupTable*, struct ui_element_mk2*);
struct ui_element_mk2 *rebuildActiveDisplayObjectList(struct UiLookupTable*);
struct UiLookupTable *allocateSlotTable(u16);
void  destroyLookupTable(struct UiLookupTable*);
u32   getLookupEntryActive(struct UiLookupTable*, struct ui_element_mk2*);
void  setLookupEntryActive(struct UiLookupTable*, struct ui_element_mk2*, u8);
void  setLookupEntryPriority(struct UiLookupTable*, struct ui_element_mk2*, u8);
void *load_asset_with_malloc_flags(char*, u16);
void *load_asset(char*);

#endif
