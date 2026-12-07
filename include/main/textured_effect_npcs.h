#ifndef MAIN_TEXTURED_EFFECT_NPCS_H
#define MAIN_TEXTURED_EFFECT_NPCS_H

#include "PR/ultratypes.h"

void resetVacuumTextureAnimsRegistered(void);

/* Definitions in main/textured_effect_npcs.c. */
struct NpcTexEffectOwner;
struct SlotChainOwner_7CEA0;
struct NamedEmitterCtx_7CEA0;
struct UnkSpawnNpcOwner;
struct D_80130BB8_type;
struct UnkObjectSpawnData;
s32 fireWdTurretTwinShot(struct NpcTexEffectOwner *);
s32 fireWdTurretTwinShotType2(struct NpcTexEffectOwner *);
s32 fireWdTurretTripleMuzzleShot(struct NpcTexEffectOwner *, s32);
s32 fireWdTurretAlternatingShot(struct NpcTexEffectOwner *, s32);
s32 fireWdTurretGuidedShot(struct SlotChainOwner_7CEA0 *);
void spawnWorldDevastatorVortices(struct NamedEmitterCtx_7CEA0 *, void *);
void initShieldGeneratorActor(struct D_80130BB8_type *, void *, struct UnkObjectSpawnData *);

#endif
