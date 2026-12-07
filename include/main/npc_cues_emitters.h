#ifndef MAIN_NPC_CUES_EMITTERS_H
#define MAIN_NPC_CUES_EMITTERS_H

#include "PR/ultratypes.h"

extern u8 weaponLightFrameStarts[16];
extern char *weaponHobObjectNames[15];

void loadWeaponsHobObjects(void);
void freeEffectAssetBuffers(void);
/* Spawns a weapon or effect cue of kind `kind` for owner NPC `owner` at frame `frame`, scaled by `scale`. */
s32  dispatchCueByCategory(s32, u16, f32 *, f32 *, s32, f32, f32);

u16 findNpcHitAlongVelocityExcluding(f32 *, u16, f32, s32, u16, void *);
void spawnTerrainPointLight(f32 *);

#endif