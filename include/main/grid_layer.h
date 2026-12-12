#ifndef MAIN_GRID_LAYER_H
#define MAIN_GRID_LAYER_H

#include "PR/ultratypes.h"
#include "hmp.h"

extern struct hmp_context gWaterTerrain;

void initWaterFromLevelData(struct hmp_context*, s32);
void updateWaterWaves(f32);
void initTerrainTextureAnims(s32);
void updateTerrainTextureAnims(f32);

struct SelCell;
struct LblCell;
void applyWaterTileHeights(struct SelCell *, void *, s32, s32); /* only the first argument is used */
u8  *getWaterCellColors(struct LblCell *);

#endif
