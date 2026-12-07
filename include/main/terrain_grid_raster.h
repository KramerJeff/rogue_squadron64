#ifndef MAIN_TERRAIN_GRID_RASTER_H
#define MAIN_TERRAIN_GRID_RASTER_H

#include "common_types.h"

#include "PR/ultratypes.h"
struct D_80130BB8_type;

struct hmp_related_linked_list {
    u16 prev;  /* 0x0 */
    u16 next;  /* 0x2 */
    u16 unk04; /* 0x4 */
    u16 unk06; /* 0x6 */
    u32 ukn08; /* 0x8 */
}; // size 0xC

void allocAndInitDoublyLinkedNodePool12(s32);
s32  rasterizeEdgeXSpansAscending(Vec3f, Vec3f, s32);
s32  rasterizeEdgeXSpansDescending(Vec3f, Vec3f, s32);
void scanConvertTriangleToSpanTable(Vec3f, Vec3f, Vec3f, f32);
void markLowLodCellsInGrid(f32, f32, f32, f32);
void markHighLodCellsInGrid(f32, f32, f32, f32);
s32  load_level_hmp(s32, char*);
void computeGridTileEdgeAdjacencyMasks(void);
void teardownAnimatedMapGridLayer(void);
void setGridLayerScrollX(f32);
void setGridLayerScrollBounds(f32, f32);

/* Definitions in main/terrain_grid_raster.c. */
struct GridNode;
struct GridFace;
void binPolygonIntoTerrainGrid(Vec3f *arg0);
struct GridNode * streamTerrainGridCellsByDistance(Vec3f *arg0, Vec3f arg1);
s32 buildGridCellMeshForFace(struct GridNode *arg0, struct GridFace **arg1);
s32 buildVisibleTerrainGridAroundCamera(Vec3f arg0, s32 arg1, f32 arg2);
s32 cutsceneActorNpcHandler(struct D_80130BB8_type *self, u16 arg1, void *argp);
void loadLevelAssets(s32 arg0);
void computeGridLayerScrollOffset(u8 *arg0);

#endif