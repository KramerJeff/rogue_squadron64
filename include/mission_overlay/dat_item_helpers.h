#ifndef MISSION_DAT_ITEM_HELPERS_H
#define MISSION_DAT_ITEM_HELPERS_H

#include "PR/ultratypes.h"

f32  calculateDatItemDistanceToPlayer(char *);
f32  getScaledPlayerCraftSpeed(void);
void rampNamedDatItemPathSpeed(u8*, f32, s32, f32);
s32  initAnchoredActorTowardNamedDatItem(char *, char *);
s32  getDatItemHealth(char *);
f32  getDatItemHealthPercentage(char *);
void setHomingCueTurnRate(f32);
void playObjectiveVoiceLine1(u32);
void playObjectiveVoiceLine2(u32, f32);
void playStageMusicForNamedDatItem(char *, s32);
void switchStageMusicForDatItem(u8*, s32);
void triggerSoundCueByType(s32);
void fadeOutSpeechForDatItem(void);

#endif
