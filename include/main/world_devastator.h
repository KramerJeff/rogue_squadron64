#ifndef MAIN_WORLD_DEVASTATOR_H
#define MAIN_WORLD_DEVASTATOR_H

#include "PR/ultratypes.h"

void resetVacuumTextureAnimsRegistered(void);

/* Definitions in main/world_devastator.c. */
struct NpcTexEffectOwner;
struct SlotChainOwner_7CEA0;
struct NamedEmitterCtx_7CEA0;
struct UnkSpawnNpcOwner;
struct NpcContext;
struct UnkObjectSpawnData;
s32 fireWdTurretTwinShot(struct NpcTexEffectOwner *);
s32 fireWdTurretTwinShotType2(struct NpcTexEffectOwner *);
s32 fireWdTurretTripleMuzzleShot(struct NpcTexEffectOwner *, s32);
s32 fireWdTurretAlternatingShot(struct NpcTexEffectOwner *, s32);
s32 fireWdTurretGuidedShot(struct SlotChainOwner_7CEA0 *);
void spawnWorldDevastatorVortices(struct NamedEmitterCtx_7CEA0 *, void *);
void initShieldGeneratorActor(struct NpcContext *, void *, struct UnkObjectSpawnData *);

#endif
