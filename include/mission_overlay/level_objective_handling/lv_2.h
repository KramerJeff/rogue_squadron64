#ifndef LEVEL_2_H
#define LEVEL_2_H

#include "PR/ultratypes.h"

s32  lv2_initializeObjectTracking(void);
s32  lv2_checkComplexObjectives(f32 dt);
void lv2_playTiesIncomingVoice(void);
void lv2_playProtectCrewVoiceSite1(void);
void lv2_playProtectCrewVoiceSite2(void);
void lv2_playProtectCrewVoiceSite3(void);
void lv2_playTakeOutTanksVoice1(void);
void lv2_playTakeOutTanksVoice2(void);
void lv2_playTakeOutTanksVoice3(void);
void lv2_playKeepSearchingVoiceSite1(void);
void lv2_playKeepSearchingVoiceSite2(void);
void lv2_playKeepSearchingVoiceSite3(void);
void lv2_announceNonnahUnderAttack1(void);
void lv2_announceNonnahUnderAttack2(void);
void lv2_announceNonnahUnderAttack3(void);
void lv2_queueInboundFightersCamera04(void);
void lv2_showInboundFightersCamera04(void);
void lv2_queueInboundFightersCamera05(void);
void lv2_showInboundFightersCamera05(void);
void lv2_queueInboundFightersCamera06(void);
void lv2_showInboundFightersCamera06(void);
s32  lv2_handlePlayerRespawn(void);
s32  lv2_calculateFriendliesSaved(void);

#endif
