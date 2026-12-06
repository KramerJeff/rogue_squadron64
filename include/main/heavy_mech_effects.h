#ifndef MAIN_HEAVY_MECH_EFFECTS_H
#define MAIN_HEAVY_MECH_EFFECTS_H

#include "PR/ultratypes.h"
#include "common_types.h"

void initWaterSprayEffectAndSfx(void);

struct UnkChainNode;
void concatChildTransformAlongChain(struct UnkChainNode *, f32 *);

struct UnkHeavyMechTemplate;
struct UnkHeavyMechSource;
u16 spawnHeavyMechSubEffect(struct UnkHeavyMechTemplate *, struct UnkHeavyMechSource *, char *name);

#endif
