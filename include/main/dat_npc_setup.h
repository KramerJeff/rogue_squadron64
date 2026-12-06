#ifndef MAIN_DAT_NPC_SETUP_H
#define MAIN_DAT_NPC_SETUP_H

#include "PR/ultratypes.h"

s32  load_dat_file_assets(void);
s32  missionCleanupNoopHook(void);
void datItemSetObjectiveBooleanCount(s32, s32, s32, s32, s32, s32);

/* Definitions in main/dat_npc_setup.c. */
u16 setupNpcUpdateFunctions(u8 *item);
u16 spawnDatStructureNpcByType(u8 *item);
s32 parseDatSpawnPositions(u8 *arg0, s32 arg1);
s32 isDatItemConditionMet(u8 *item);
void applyDatObjectiveTriggerEffect(u8 *item, u8 which);

#endif
