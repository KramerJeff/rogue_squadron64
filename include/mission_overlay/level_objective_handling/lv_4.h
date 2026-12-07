#ifndef LEVEL_4_H
#define LEVEL_4_H

#include "PR/ultratypes.h"

s32 lv4_initializeObjectTracking(void);
s32 lv4_checkComplexObjectives(f32 dt);
void lv4_playOneDownVoice(void);
void lv4_playFirstYWingLostVoice(void);
void lv4_playSecondYWingLostVoice(void);
void lv4_playGoldSquadronLostVoice(void);
void lv4_playGoodWorkVoice(void);
void lv4_playNiceShotVoice(void);
void lv4_startInterceptorCutscene(void);
void lv4_sendYWingsTowardIntercity(void);
void lv4_damageCutsceneTies(void);
void lv4_completeObjective3(void);
void lv4_playBombUpgradeVoice(void);
void lv4_playAttackSpeedVoice(void);
void lv4_armYWingUnoDamage(void);
void lv4_armCoverCall(void);
void lv4_damageYWingUno(void);
void lv4_damageYWingDos(void);
void lv4_damageYWingTres(void);
s32 lv4_handlePlayerRespawn(void);
s32 lv4_calculateFriendliesSaved(void);

#endif
