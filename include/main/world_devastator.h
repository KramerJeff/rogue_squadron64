#ifndef MAIN_WORLD_DEVASTATOR_H
#define MAIN_WORLD_DEVASTATOR_H

#include "PR/ultratypes.h"

void resetVacuumTextureAnimsRegistered(void);

/* Definitions in main/world_devastator.c. */
struct WdTurretShotOwner;
struct WdGuidedShotOwner;
struct WdVortexSpawnCtx;
struct WdShieldInitOwner;
struct NpcContext;
struct UnkObjectSpawnData;
s32 fireWdTurretTwinShot(struct WdTurretShotOwner *);
s32 fireWdTurretTwinShotType2(struct WdTurretShotOwner *);
s32 fireWdTurretTripleMuzzleShot(struct WdTurretShotOwner *, s32);
s32 fireWdTurretAlternatingShot(struct WdTurretShotOwner *, s32);
s32 fireWdTurretGuidedShot(struct WdGuidedShotOwner *);
void spawnWorldDevastatorVortices(struct WdVortexSpawnCtx *, void *);
void initShieldGeneratorActor(struct NpcContext *, void *, struct UnkObjectSpawnData *);

#endif
