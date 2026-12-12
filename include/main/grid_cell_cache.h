#ifndef MAIN_GRID_CELL_CACHE_H
#define MAIN_GRID_CELL_CACHE_H

#include "PR/ultratypes.h"

struct GridCellNode;
extern void *gGridCellNormals;
extern struct GridCellNode *gGridCells;
extern void *gGridLitColorBufs[2];
extern u8 (*gGridLitColorBufsFrame)[100];

void allocAndInitGridCellArray(s32);
void loadLevelTextureCache(s32);
void recycleGridCellToFreeList(void);
void freeGridCellBuffers(void);
void freeTerrainTextureCache(void);

/* Definitions in main/grid_cell_cache.c. */
struct GridCellNode;
struct GridCellNode *getGridCellValueAt(s32, s32, s32);
void touchGridCell(struct GridCellNode *, f32);

#endif
