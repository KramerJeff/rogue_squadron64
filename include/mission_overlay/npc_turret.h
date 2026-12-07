#ifndef MISSION_NPC_TURRET_H
#define MISSION_NPC_TURRET_H

#include "PR/ultratypes.h"

struct TurretOwner;

s32 fireTurretGuidedShots(struct TurretOwner *self);
s32 fireTurretSingleLaser(u8 *self);
s32 fireTurretLasersOrGuidedShots(u8 *self);
s32 fireTurretTwinLasers(u8 *self);

#endif
