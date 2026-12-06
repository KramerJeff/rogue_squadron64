#ifndef MAIN_TERRAIN_SAMPLING_H
#define MAIN_TERRAIN_SAMPLING_H

#include "PR/ultratypes.h"
#include "common_types.h"

/* Definitions in main/terrain_sampling.c. */
s32 isTerrainCellBlockedAtWorldXz(f32 x, f32 z, void *unused); /* callers pass a third argument it ignores */

#endif
