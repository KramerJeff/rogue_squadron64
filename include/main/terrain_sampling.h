#ifndef MAIN_TERRAIN_SAMPLING_H
#define MAIN_TERRAIN_SAMPLING_H

#include "PR/ultratypes.h"
#include "common_types.h"

/* Definitions in main/terrain_sampling.c. */
s32 isTerrainCellBlockedAtWorldXz(f32 x, f32 z, void *unused); /* callers pass a third argument it ignores */

f32 sampleTerrainHeightAtWorldXz(f32 x, f32 z, void *unused, f32 *out);
f32 sampleTerrainSurfaceAtWorldXz(f32 x, f32 z, void *unused, f32 *out);
s32 raycastTerrain(f32 *pos, f32 *dir, void *ignored, f32 *out); /* ignored is passed on to sampleTerrainHeightAtWorldXz */

#endif
