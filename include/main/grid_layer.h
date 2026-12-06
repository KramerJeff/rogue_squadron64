#ifndef MAIN_GRID_LAYER_H
#define MAIN_GRID_LAYER_H

#include "PR/ultratypes.h"
#include "hmp.h"

void initGridLayerFromLevelData(struct hmp_context*, s32);
void updateGridLayerScroll(f32);
void populateCraftSelectGrid(s32);
void loadGridCellTilesByDistance(f32);

struct SelCell;
struct LblCell;
void selectGridCellTileVariant(struct SelCell *, void *, s32, s32); /* only the first argument is used */
u8  *buildGridCellLabel(struct LblCell *);

#endif
