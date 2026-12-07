#ifndef LEVEL_D_H
#define LEVEL_D_H

#include "PR/ultratypes.h"

s32  lvd_initializeObjectTracking(void);
s32  lvd_handlePlayerRespawn(void);
s32  lvd_calculateFriendliesSaved(void);
s32  lvd_checkComplexObjectives(f32 dt);
void lvd_playFirstTargetDownLine(void);
void lvd_playSeekerTorpedoesFoundLine(void);

#endif
