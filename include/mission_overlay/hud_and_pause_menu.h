#ifndef MISSION_HUD_AND_PAUSE_MENU_H
#define MISSION_HUD_AND_PAUSE_MENU_H

#include "PR/ultratypes.h"
#include "hud.h"
#include "common_types.h"

void updateHudHealthIndicator(struct func_800C0084_type*, f32);
void setHudSecondaryWeaponInfo(struct func_800C0084_type*);
s32  handleHUD(struct D_80130BB8_type*, u16, UNIDENTIFIED_TYPE*);
void broadcastSceneShutdownAndCleanup(void);
s32  evalPauseMenuInputMode(s32, s32);
void spawnHudNpc(void);
void broadcastSceneShutdownAndCleanup(void);
f32  getPlayerHealthPercentage(s32);

/* Definitions in mission_overlay/hud_and_pause_menu.c. */
struct rgba;
struct UnkRenderTargetObject;
void findHudElementExtremes(u8 *out, u8 **objp, s32 flag);
void broadcastSceneEventWithPayload(struct rgba *arg0, f32 arg1);
void setRenderObjectTargetOrClear(struct UnkRenderTargetObject *arg0, u16 arg1, struct rgba *arg2);
s32 probeNumberedAssetFilename(char *arg0, char *arg1, s32 arg2);

#endif
