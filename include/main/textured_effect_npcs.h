#ifndef MAIN_TEXTURED_EFFECT_NPCS_H
#define MAIN_TEXTURED_EFFECT_NPCS_H

#include "PR/ultratypes.h"

void clearObjectPoolStateFlag(void);

/* Definitions in main/textured_effect_npcs.c. */
struct NpcTexEffectOwner;
struct SlotChainOwner_7CEA0;
struct NamedEmitterCtx_7CEA0;
struct UnkSpawnNpcOwner;
struct D_80130BB8_type;
struct UnkObjectSpawnData;
s32 npcTexturedEffectUpdate(struct NpcTexEffectOwner *);
s32 npcTexturedEffectUpdateVariant(struct NpcTexEffectOwner *);
s32 npcTexturedEffectUpdateConditional(struct NpcTexEffectOwner *, s32);
s32 npcTexturedEffectUpdateConditionalAlt(struct NpcTexEffectOwner *, s32);
s32 npcTexturedEffectUpdateWithSlotChain(struct SlotChainOwner_7CEA0 *);
void spawnNamedTexturedEmitterNpc(struct NamedEmitterCtx_7CEA0 *, void *);
void npcSpawnInitMarkActive(struct D_80130BB8_type *, void *, struct UnkObjectSpawnData *);

#endif
