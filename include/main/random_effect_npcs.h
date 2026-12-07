#ifndef MAIN_RANDOM_EFFECT_NPCS_H
#define MAIN_RANDOM_EFFECT_NPCS_H

#include "PR/ultratypes.h"

void spawnRandomScaleColoredEffectFromCaller(void *, f32, f32, u8 *);

/* Texture ids filled by loadExplosionTextures from "ionexp_IMGS" and "ionex2_IMGS". */
extern u16 D_main_bss_80139900[6];
extern u16 D_main_bss_80139910[8];

/* Definitions in main/random_effect_npcs.c. */
struct D_80130BB8_type;
s32 randomlyScaledColoredEffectNpcHandler(struct D_80130BB8_type *npc, u16 cmd, void *arg);
void loadExplosionTextures(void);
void spawnRandomScaleEffectDefault(void *pos);
void spawnNpcType0xAFromTemplate(void *pos, f32 scale);
void spawnRandomScaleColoredEffectAltVariant(s32 arg0, f32 arg1);
void spawnMinimalRandomNpc(f32 *arg0, f32 arg1, void *arg2);

#endif
