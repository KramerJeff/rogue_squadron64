#ifndef MAIN_ANIMATION_PHASE_POOLS_H
#define MAIN_ANIMATION_PHASE_POOLS_H

#include "PR/ultratypes.h"

void tickAnimatedTextures(f32);
void allocAnimationPhasePool(s32);
void freeAnimationPhasePool(void);
void resetTextureAnimSlots(void);

/* Definitions in main/animation_phase_pools.c. */
u16 loadAnimatedTextureFrames(char *name, char *assetName);
void setPoolEntryPhaseAndMarkActive(u16 idx, f32 phase, s32 flags);
void setPoolEntryPhase(u16 idx, f32 phase);
u32 getPoolEntryFrameIndex(u16 idx);
s32 registerTextureAnimSlot(char *textureName, u8 firstEntry, u8 entryCount, f32 rate, u16 mode);
void tickTextureAnimSlots(f32 dt);

#endif
