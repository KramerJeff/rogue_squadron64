#ifndef MISSION_100A00_H
#define MISSION_100A00_H

#include "PR/ultratypes.h"

void despawnCraftAnimationSlotNpcs(u8);
void despawnCraftAnimationSlotNpcsAndMarkStopping(u8);
void tickCraftAnimationSlot(u8, f32);
void freePlayerAuxBuffersIfActive(u8);
void resetCraftAnimationStateForSlot(u8);

/* Definitions in mission_overlay/100A00.c. */
void setCraftAnimationSlotParams(u8 slot, u8 flag, f32 value);
u8 getCraftAnimationSlotFlag(u8 arg0);
f32 getCraftAnimationSlotValue(u8 arg0);

struct CraftAnimList;
void allocateCraftAnimationStateForSlot(u8 *, u8, struct CraftAnimList *);

#endif
