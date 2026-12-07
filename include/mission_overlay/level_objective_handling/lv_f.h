#ifndef LEVEL_F_H
#define LEVEL_F_H

#include "PR/ultratypes.h"

s32  lvf_initializeObjectTracking(void);
s32  lvf_checkComplexObjectives(f32);
void lvf_updateDevastatorMusic(f32);
void lvf_playFirstDevastatorDownLine(void);
void lvf_playSecondDevastatorDownLine(void);
void lvf_playAnotherVictoryLine(void);
void lvf_playLegJetsHintDialogue(void);
void lvf_playDevastatorsNearCityLine(void);
void lvf_playWeaponsMalfunctionLine(void);
void lvf_playInboundFightersLine(void);
void lvf_clearMusicHoldTimer(void);
s32  lvf_handlePlayerRespawn(void);
s32  lvf_calculateFriendliesSaved(void);

#endif
