#ifndef LEVEL_I_H
#define LEVEL_I_H

#include "PR/ultratypes.h"

s32  lvi_checkComplexObjectives(f32 dt);
void lvi_finishOffGenerator(void);
void lvi_destroyGenerator(void);
s32  lvi_initializeObjectTracking(void);
s32  lvi_handlePlayerRespawn(void);
s32  lvi_calculateFriendliesSaved(void);
void lvi_scheduleAtAtCutscene(void);
void lvi_playAtAtCutscene(void);
void lvi_scheduleRogueTenDownCutscene(void);
void lvi_playRogueTenDownCutscene(void);
void lvi_playGoodShootingDialogue(void);
void lvi_playDontGetCockyDialogue(void);
void lvi_playRogueTenNeedsHelpLine(void);

#endif
