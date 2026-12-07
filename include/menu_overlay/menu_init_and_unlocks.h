#ifndef MENU_MENU_INIT_AND_UNLOCKS_H
#define MENU_MENU_INIT_AND_UNLOCKS_H

#include "PR/ultratypes.h"
#include "game_settings.h"
#include "levels.h"

void menuOverlayInit(struct GameSettings*, u8, s32);
u8   runLevelSelectScreen(struct GameSettings*, s32);
s32  runDebugOptionChooser(u8, char*);
s32  getAvailablePlayerCraftFlagsConsiderUnlocks(enum Level);
s32  getAvailablePlayerCraftFlagsIgnoreUnlocks(enum Level);
void unlockLevelsAndCraftsBasedOnMedalsEarned(u8*);
f32  advanceFrameAndGetDeltaTime(void);
s32  getLevelHardwiredDifficulty(u8);
u8   getSecondaryWeaponForLevelAndCraft(u8, u8, u8);
s32  hasKasanMoorDefected(u8);
u8   runHangarMenuFromOverlay(struct GameSettings*, u8, s32);
u8   getLevelIntroCrawlId(u8);

#endif