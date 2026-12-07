#ifndef LEVEL_5_H
#define LEVEL_5_H

#include "PR/ultratypes.h"


s32 lv5_initializeObjectTracking(void);
void lv5_startShieldDownSequence(void);
void lv5_playCoverCallVoice1(void);
void lv5_playCoverCallVoice2(void);
void lv5_playNotGonnaWorkVoice(void);
void lv5_playGoodShootingVoice(void);
void lv5_playShieldGeneratorVoice(void);
void lv5_playKasanTrapDialogue(void);
void lv5_playBaseShieldVoice(void);
void lv5_playShieldUpgradeVoice(void);
void lv5_playStayLowVoice(void);
void lv5_setLevelStateByte0(void);
s32 lv5_handlePlayerRespawn(void);
s32 lv5_calculateFriendliesSaved(void);
s32 lv5_checkComplexObjectives(f32 dt);

#endif
