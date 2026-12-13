#ifndef MAIN_DAT_NPC_SETUP_H
#define MAIN_DAT_NPC_SETUP_H

#include "PR/ultratypes.h"

extern u16 gGroundTroopAnimSlots[];
extern u8 gTurretFireEnabled[];

s32  load_dat_file_assets(void);
s32  missionCleanupNoopHook(void);
void datItemSetObjectiveBooleanCount(s32, s32, s32, s32, s32, s32);

/* Definitions in main/dat_npc_setup.c. */
u16 setupNpcUpdateFunctions(u8 *item);
u16 spawnDatStructureNpcByType(void *datItem);
s32 getDatItemSpawnMode(u8 *item, s32 difficulty);
s32 isDatItemConditionMet(u8 *item);
void applyDatObjectiveTriggerEffect(void *datItem, u8 which);

#endif
