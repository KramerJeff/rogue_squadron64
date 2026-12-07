#ifndef LEVEL_J_H
#define LEVEL_J_H

#include "PR/ultratypes.h"

s32 lvj_initializeObjectTracking(void);
s32 lvj_handlePlayerRespawn(void);
s32 lvj_calculateFriendliesSaved(void);
s32 lvj_checkComplexObjectives(f32 dt);

#endif
