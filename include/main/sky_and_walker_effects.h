#ifndef MAIN_SKY_AND_WALKER_EFFECTS_H
#define MAIN_SKY_AND_WALKER_EFFECTS_H

#include "PR/ultratypes.h"

void allocAllInitialNpcSlots(void);

struct SkyNpc;
s32 skyNpcHandler(struct NpcContext *, u16, void *);

#endif