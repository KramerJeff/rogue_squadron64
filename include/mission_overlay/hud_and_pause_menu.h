#ifndef MISSION_HUD_AND_PAUSE_MENU_H
#define MISSION_HUD_AND_PAUSE_MENU_H

#include "PR/ultratypes.h"
#include "hud.h"
#include "common_types.h"

void updateHudHealthIndicator(struct HudContext*, f32);
void setHudSecondaryWeaponInfo(struct HudContext*);
s32  handleHUD(struct D_80130BB8_type*, u16, UNIDENTIFIED_TYPE*);
void resetHudLivesAndRadar(void);
s32  evalPauseMenuInputMode(s32, s32);
void spawnHudNpc(void);
void resetHudLivesAndRadar(void);
f32  getPlayerHealthPercentage(s32);

/* Definitions in mission_overlay/hud_and_pause_menu.c. */
struct rgba;
struct CockpitPartView;
void initCockpitPartFace(u8 *part, u8 **nodePtr, s32 flag);
void startHudScreenFade(struct rgba *color, f32 rate);
void setCockpitPartTexture(struct CockpitPartView *part, u16 texId, struct rgba *color);
s32 probeNumberedAssetFilename(char *path, char *basePath, s32 variant);

#endif
