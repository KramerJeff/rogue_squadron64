#ifndef LEVEL_E_H
#define LEVEL_E_H

#include "PR/ultratypes.h"

s32 lve_initializeObjectTracking(void);
s32 lve_handlePlayerRespawn(void);
s32 lve_calculateFriendliesSaved(void);
s32 lve_checkComplexObjectives(f32 dt);

#endif
