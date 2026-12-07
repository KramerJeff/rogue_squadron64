#ifndef MAIN_SKY_AND_WALKER_EFFECTS_H
#define MAIN_SKY_AND_WALKER_EFFECTS_H

#include "PR/ultratypes.h"

void allocAllInitialNpcSlots(void);

struct SkyNpc;
s32 cinematicSplineWalkerNpcHandler(struct SkyNpc *, u16, u8 **);

#endif