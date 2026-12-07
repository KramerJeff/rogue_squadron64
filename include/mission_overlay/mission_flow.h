#ifndef MISSION_MISSION_FLOW_H
#define MISSION_MISSION_FLOW_H

#include "PR/ultratypes.h"
#include "crafts.h"

extern u32 gMissionEventRequests;
extern f32 gMissionModeTimer;
extern u8  gMissionModeStep;
extern u32 gMissionFlags;
extern u32 gMissionMode;

void initMission(void);
void runMissionLoop(void);
void choosePlayerCraftAssets(enum PlayerCraft*);
void endMissionCleanup(void);
s32 beginMissionExitFade(void);
s32 advanceRespawnSequence(void);

#endif
