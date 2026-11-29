#ifndef MAIN_5D220_H
#define MAIN_5D220_H

#include "PR/ultratypes.h"

extern u8 D_main_8009ECF0[];
extern char *D_main_8009ED00[];

void loadWeaponsHobObjects(void);
void freeEffectAssetBuffers(void);
/* Spawns a weapon or effect cue of category arg0 for NPC arg1 at frame arg2, scaled by arg3. */
s32  dispatchCueByCategory(s32, u16, f32 *, f32 *, s32, f32, f32);

#endif