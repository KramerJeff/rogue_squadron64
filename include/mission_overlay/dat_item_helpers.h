#ifndef MISSION_DAT_ITEM_HELPERS_H
#define MISSION_DAT_ITEM_HELPERS_H

#include "PR/ultratypes.h"

f32  calculateDatItemDistanceToPlayer(const char *);
f32  getScaledPlayerCraftSpeed(void);
void rampNamedDatItemPathSpeed(const char *, f32, s32, f32);
s32  initAnchoredActorTowardNamedDatItem(char *, char *);
s32  getDatItemHealth(char *);
f32  getDatItemHealthPercentage(char *);
void setHomingShotMaxSpeed(f32);
void playObjectiveVoiceLine1(u32);
void playObjectiveVoiceLine2(u32, f32);
void playStageMusicForNamedDatItem(const char *, s32);
void switchStageMusicForDatItem(const char *, s32);
void triggerSoundCueByType(s32);
void fadeOutSpeechForDatItem(void);

#endif
