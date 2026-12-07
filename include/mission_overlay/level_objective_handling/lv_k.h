#ifndef LEVEL_K_H
#define LEVEL_K_H

#include "PR/ultratypes.h"

s32  lvk_checkComplexObjectives(f32 dt);
void lvk_signalMissionWon(void);
void lvk_signalMissionFailed(void);
s32  lvk_initializeObjectTracking(void);
s32  lvk_handlePlayerRespawn(void);
s32  lvk_calculateFriendliesSaved(void);
void lvk_setBooleans10To24(void);

#endif
