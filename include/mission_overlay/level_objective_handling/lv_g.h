#ifndef LEVEL_G_H
#define LEVEL_G_H

#include "PR/ultratypes.h"

s32  lvg_checkComplexObjectives(f32);
void lvg_clearReverseWarning(void);
void lvg_updateRouteMusicAndEndCue(f32);
s32  lvg_initializeObjectTracking(void);
s32  lvg_handlePlayerRespawn(void);
s32  lvg_calculateFriendliesSaved(void);

#endif
