#ifndef MISSION_CRAFT_ANIMATION_SLOTS_H
#define MISSION_CRAFT_ANIMATION_SLOTS_H

#include "PR/ultratypes.h"

void despawnCraftAnimationSlotNpcs(u8);
void despawnCraftAnimationSlotNpcsAndMarkStopping(u8);
void tickCraftAnimationSlot(u8, f32);
void freeCraftAnimationSlot(u8);
void resetCraftAnimationStateForSlot(u8);

/* Definitions in mission_overlay/craft_animation_slots.c. */
void setCraftAnimationSlotParams(u8 slot, u8 mode, f32 duration);
u8 getCraftAnimationSlotFlag(u8 slot);
f32 getCraftAnimationSlotValue(u8 slot);

struct CraftAnimList;
void allocateCraftAnimationStateForSlot(u8 *, u8, struct CraftAnimList *);

#endif
