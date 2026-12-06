#ifndef MISSION_OBJECTIVE_TRACKING_H
#define MISSION_OBJECTIVE_TRACKING_H

#include "PR/ultratypes.h"

#include "levels.h"
#include "crafts.h"

void initializeObjectiveTracking(void);
void func_mission_overlay_800C72E8(void);
void calculateFriendliesSaved(void);
void checkComplexObjectives(f32); /* passes dt on to the level's handler */
s32  dealDamagetoDatItem(u8*, s32);
enum Level getCurrentLevel(void);
enum PlayerCraft getLocalPlayerVehicleId(void);
u32  setObjectiveBoolean(s32, u8);
void setObjectiveBooleans(u8*, s8);
s32  getObjectiveBoolean(s32);
u32  setObjectiveCount(s32, u32);
u32  increaseObjectiveCount(s32, s32);
s32  getObjectiveCount(s32);
s32  getAndSetByteAtLevelStateTable(s32, s32);
void setObjectiveHiddenFlag(s32, s32);
void activateObjectiveCompleteFlag(s32);
f32  getObjectiveTimer(s32);
f32  setObjectiveTimer(s32, f32);
void setHudEnableBit4(void);
void setHudEnableBit8(void);
void setFriendliesSaved(s32);
s16  randMod(s32);
u8   addBooleanCountHandleWrapper(void (*)(), s32, s32, s32, s32);
u8   addTimerHandleWrapper(void (*)(), f32);
void setHudFlagBit40AndStoreArg(u8*);

/* Definitions in mission_overlay/objective_tracking.c. */
s32 getSceneStatePtr(void);
f32 getGlobalFloatGameState(void);
f32 getObjectiveGlobalFloat(void);
s32 isLevelStateByteZero(void);

#endif
