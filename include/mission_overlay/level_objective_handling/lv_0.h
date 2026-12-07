#ifndef LEVEL_0_H
#define LEVEL_0_H

#include "PR/ultratypes.h"

s32  lv0_initializeObjectTracking(void);
s32  lv0_checkComplexObjectives(f32 dt);
void func_mission_overlay_801018EC(void);
void lv0_setCount73ToSix(void);
s32  lv0_handlePlayerRespawn(void);
s32  lv0_calculateFriendliesSaved(void);

#endif
