#ifndef LEVEL_C_H
#define LEVEL_C_H

#include "PR/ultratypes.h"

s32  lvc_initializeObjectTracking(void);
s32  lvc_checkComplexObjectives(f32);
void lvc_updateTrainMusic(f32);
void lvc_playTrainUnderAttackDialogue(void);
void lvc_playTrainDamagedDialogue(void);
void lvc_scheduleSeerdonBlockadeCutscene(void);
void lvc_playSeerdonBlockadeCutscene(void);
void lvc_scheduleAtStCameraCutscene(void);
void lvc_playAtStCameraCutscene(void);
void lvc_scheduleBomberWarningCutscene(void);
void lvc_playBomberWarningCutscene(void);
void lvc_playInboundFightersDialogue(void);
void lvc_stopTrainAndCompleteObjective(void);
void lvc_playEnemyFightersDialogue(void);
void lvc_playAdvancedBombsFoundLine(void);
s32  lvc_handlePlayerRespawn(void);
s32  lvc_calculateFriendliesSaved(void);

#endif
