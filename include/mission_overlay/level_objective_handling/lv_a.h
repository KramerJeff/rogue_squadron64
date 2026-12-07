#ifndef LEVEL_A_H
#define LEVEL_A_H

#include "PR/ultratypes.h"

s32  lva_initializeObjectTracking(void);
void lva_playStickToObjectivesVoice(void);
void lva_playCheckYourFireVoice1(void);
void lva_playCheckYourFireVoice2(void);
void lva_playGetBackToBaseVoice(void);
void lva_playWhatAreYouDoingVoice(void);
void lva_playCheckYourFireVoice3(void);
void lva_completeGoalCount32(void);
void lva_completeGoalCount31(void);
void lva_completeGoalCount35(void);
void lva_completeGoalCount36(void);
void lva_completeGoalCount37(void);
void lva_completeGoalCount38(void);
void lva_playGoodShootingVoice(void);
void lva_playGoodWorkVoice(void);
void lva_playThoseAreCiviliansVoice(void);
void lva_playImperialActivityVoice(void);
void lva_playBlueOnesAreCivilianVoice(void);
void lva_playCivilianWhatAreYouDoingVoice(void);
void lva_playBespinReminderVoice(void);
void lva_playScannerTroubleDialogue(void);
void lva_playIncomingTiesDialogue(void);
void lva_playAdvancedLasersFoundLine(void);
s32  lva_handlePlayerRespawn(void);
s32  lva_calculateFriendliesSaved(void);
s32  lva_checkComplexObjectives(f32 dt);

#endif
