#ifndef LEVEL_8_H
#define LEVEL_8_H

#include "PR/ultratypes.h"

s32  lv8_checkComplexObjectives(f32);
void lv8_updateCargoMusic(f32);
s32  lv8_initializeObjectTracking(void);
s32  lv8_handlePlayerRespawn(void);
s32  lv8_calculateFriendliesSaved(void);
void func_mission_overlay_80104EC8(void);
void func_mission_overlay_80104EE4(void);
void func_mission_overlay_80104F00(void);
void lv8_speedUpTrainEngine(void);
void lv8_resetCargoMusicState(void);

#endif
