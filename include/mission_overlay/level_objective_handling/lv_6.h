#ifndef LEVEL_6_H
#define LEVEL_6_H

#include "PR/ultratypes.h"

s32  lv6_checkComplexObjectives(f32 dt);
s32  lv6_initializeObjectTracking(void);
s32  lv6_handlePlayerRespawn(void);
s32  lv6_calculateFriendliesSaved(void);
void lv6_playScannersFirstVoice(void);
void lv6_playNearScannersVoice(void);
void lv6_playBombUpgradeVoice(void);
void lv6_playLevelSettingsMusic(void);

#endif
