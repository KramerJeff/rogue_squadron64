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

typedef struct CraftAnimEntry {
    char *attachName;
    u8 attachIndex;
    u8 flags;
    u8 pad06[2];
    f32 unk08;
    f32 unk0C;
} CraftAnimEntry;

typedef struct CraftAnimList {
    u8 count;
    u8 pad01[3];
    CraftAnimEntry *entries;
} CraftAnimList;
void allocateCraftAnimationStateForSlot(void *, u8, void *);

#endif
