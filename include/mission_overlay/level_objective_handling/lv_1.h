#ifndef LEVEL_1_H
#define LEVEL_1_H

#include "PR/ultratypes.h"

s32  lv1_initializeObjectTracking(void);
void lv1_playWheresOurCoverVoice(void);
void lv1_announceConvoyStart(void);
void lv1_playGoodShootingVoice(void);
void lv1_playStayWithConvoyVoice(void);
void lv1_playWatchForFightersVoice(void);
void lv1_playConvoyFailingVoice(void);
void lv1_playGoodShootingAndStayVoices(void);
s32  lv1_handlePlayerRespawn(void);
s32  lv1_calculateFriendliesSaved(void);
s32  lv1_checkComplexObjectives(f32 dt);

#endif
