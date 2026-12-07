#ifndef LEVEL_B_H
#define LEVEL_B_H

#include "PR/ultratypes.h"

s32  lvb_initializeObjectTracking(void);
s32  lvb_checkComplexObjectives(f32);
void lvb_updateMusicTrack(f32);
void lvb_playFightersAtTwoSevenDialogue(void);
void lvb_playWatchForFightersDialogue(void);
void lvb_playSeekerTorpedoesFoundLine(void);
s32  lvb_handlePlayerRespawn(void);
s32  lvb_calculateFriendliesSaved(void);

#endif
