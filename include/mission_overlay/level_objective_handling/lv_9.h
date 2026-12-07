#ifndef LEVEL_9_H
#define LEVEL_9_H

#include "PR/ultratypes.h"

s32  lv9_initializeObjectTracking(void);
s32  lv9_checkComplexObjectives(f32 dt);
void lv9_playDeflectorsVoiceAndSetFlags(void);
void lv9_playR2DataReceivedVoice(void);
void lv9_delayGenCameraCheck(void);
void lv9_tryScheduleGenCamera(void);
void lv9_startGenCamera(void);
void lv9_delayObjective2Check(void);
void lv9_tryCompleteObjective2(void);
void lv9_completeRescue1(void);
void lv9_completeRescue2(void);
void lv9_completeRescue3(void);
void lv9_playLastGroupScannedVoice(void);
void lv9_announceAllDone(void);
void lv9_playImClearVoice(void);
void lv9_playCoverCallVoices(void);
void lv9_queueCountChain1(void);
void lv9_increaseCount10(void);
void lv9_increaseCount13(void);
void lv9_increaseCount11(void);
void lv9_increaseCount12(void);
void lv9_setBoolean14(void);
void lv9_playRebelsLocatedAndQueueChain2(void);
void lv9_increaseCount14(void);
void lv9_increaseCount17(void);
void lv9_increaseCount15(void);
void lv9_increaseCount16(void);
void lv9_setBoolean15(void);
void lv9_playImClearAndQueueChain3(void);
void lv9_increaseCount18(void);
void lv9_increaseCount1B(void);
void lv9_increaseCount19(void);
void lv9_increaseCount1A(void);
void lv9_setBoolean16(void);
void lv9_playImClearAndQueueChain4(void);
void lv9_increaseCount1C(void);
void lv9_increaseCount1F(void);
void lv9_increaseCount1D(void);
void lv9_increaseCount1E(void);
void lv9_setBoolean17(void);
void lv9_playSeekerMissilesFoundLine(void);
void lv9_setBoolean78(void);
s32  lv9_handlePlayerRespawn(void);
s32  lv9_calculateFriendliesSaved(void);

#endif
