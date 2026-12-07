#ifndef MISSION_NPC_TURRET_H
#define MISSION_NPC_TURRET_H

#include "PR/ultratypes.h"

struct TurretOwner;

s32 spawnNpcDestructionEffect(struct TurretOwner *arg0);
s32 playNpcAmbientEffect(u8 *arg0);
s32 spawnNpcImpactEffectVariant(u8 *arg0);
s32 playNpcStateChangeEffect(u8 *arg0);

#endif
