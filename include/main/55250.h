#ifndef MAIN_55250_H
#define MAIN_55250_H

#include "PR/ultratypes.h"

void tickWrappingTimerAccumulatorList(f32);
void allocAnimationPhasePool(s32);
void freeAnimationPhasePool(void);
void resetTextureAnimSlots(void);

/* Definitions in main/55250.c. */
u16 loadAssetIntoNewSlot(char *name, char *assetName);
void setPoolEntryPhaseAndMarkActive(u16 idx, f32 phase, s32 flags);
void setPoolEntryPhase(u16 idx, f32 phase);
u32 getPoolEntryFrameIndex(u16 arg0);
s32 registerTextureAnimSlot(char *arg0, u8 arg1, u8 arg2, f32 arg3, u16 arg4);
void tickTextureAnimSlots(f32 dt);

#endif
