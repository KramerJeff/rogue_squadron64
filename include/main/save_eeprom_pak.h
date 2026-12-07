#ifndef MAIN_SAVE_EEPROM_PAK_H
#define MAIN_SAVE_EEPROM_PAK_H

#include "PR/ultratypes.h"

s32 initMemoryPack(s32);
s32 saveLoadDispatcher(s32 mode, u32 slot, s32 rec, void *hdr, void *body, s32 size);
s32 loadOrSaveEepromRecord(s32 mode, u32 slot, s32 rec, void *dest, s32 size);

#endif
