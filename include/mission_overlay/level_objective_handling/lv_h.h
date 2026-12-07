#ifndef LEVEL_H_H
#define LEVEL_H_H

#include "PR/ultratypes.h"

s32  lvh_initializeObjectTracking(void);
void lvh_playFalconArrivalCutscene(void);
void lvh_playDeathStarApproachDialogue(void);
void lvh_playWingmanHitDialogue(void);
void lvh_playMoreFightersDialogue(void);
void lvh_playIncomingTiesDialogue(void);
void lvh_playRogueNineLostLine(void);
void lvh_playStabilizerHitDialogue(void);
void lvh_playFireTorpedoesLine(void);
s32  lvh_handlePlayerRespawn(void);
s32  lvh_calculateFriendliesSaved(void);
s32  lvh_checkComplexObjectives(f32 dt);

#endif
