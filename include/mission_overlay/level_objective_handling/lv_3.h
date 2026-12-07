#ifndef LEVEL_3_H
#define LEVEL_3_H

#include "PR/ultratypes.h"

s32  lv3_initializeObjectTracking(void);
s32  lv3_checkComplexObjectives(f32 dt);
void lv3_playHanSoloArrival(void);
void lv3_queueCityUnderAttack(void);
void lv3_startCityUnderAttack(void);
void lv3_clearBoolean6(void);
void lv3_playFormUpVoice(void);
void lv3_revealObjective1(void);
void lv3_playProbeDroidsVoice(void);
void lv3_playTechCenterVoice(void);
void lv3_playBombersIncomingVoice(void);
void lv3_queueMadineCall(void);
void lv3_playMadineCall(void);
void lv3_showMadineCamera(void);
void lv3_triggerSoundCue5(void);
void lv3_setBoolean1F(void);
void lv3_setBoolean10(void);
void lv3_setBoolean9ClearBoolean8(void);
void lv3_playMoreBombersVoice(void);
void lv3_playEvacuateTowersVoice(void);
void lv3_setBoolean11(void);
void lv3_queueScoutWalkerAlert(void);
void lv3_showScoutWalkerAlert(void);
void lv3_announceMadineShuttle(void);
void lv3_playTorpedoUpgradeVoice(void);
void lv3_playWalkerApproachVoice(void);
void lv3_playTowCableHintVoice(void);
void lv3_damageGovtBuilding1(void);
void lv3_damageTechCenter(void);
void lv3_damageGovtBuilding2(void);
void lv3_clearBoolean6F(void);
s32  lv3_handlePlayerRespawn(void);
s32  lv3_calculateFriendliesSaved(void);

#endif
