#ifndef MISSION_DAT_ITEM_HELPERS_H
#define MISSION_DAT_ITEM_HELPERS_H

#include "PR/ultratypes.h"

f32  calculateDatItemDistanceToPlayer(u8*);
f32  getScaledPlayerCraftSpeed(void);
void rampNamedDatItemPathSpeed(u8*, f32, s32, f32);
s32  initAnchoredActorTowardNamedDatItem(u8*, u8*);
s32  getDatItemHealth(u8*);
f32  getDatItemHealthPercentage(u8*);
void setHomingCueTurnRate(f32);
void playObjectiveVoiceLine1(u32);
void playObjectiveVoiceLine2(u32, f32);
void playStageMusicForNamedDatItem(u8*, s32);
void playStageAmbientForNamedDatItem(u8*, s32);
void triggerSoundCueByType(s32);
void resetSpeechPlaybackState(void);

#endif
