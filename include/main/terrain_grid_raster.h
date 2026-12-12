#ifndef MAIN_TERRAIN_GRID_RASTER_H
#define MAIN_TERRAIN_GRID_RASTER_H

#include "common_types.h"

#include "PR/ultratypes.h"
#include "hmp.h"
struct NpcContext;

extern struct hmp_context gLevelTerrain; /* the level's HMP terrain header */
extern struct rgba gLevelClearColor;
extern void *gLevelTerrainLight0;

struct hmp_related_linked_list {
    u16 prev;      /* 0x0 */
    u16 next;      /* 0x2 */
    u16 kind;      /* 0x4: 0 grid cell, 1 point light, 2 level light, 3 dat item */
    u16 cellIndex; /* 0x6 */
    u32 payload;   /* 0x8 */
}; // size 0xC

void allocAndInitDoublyLinkedNodePool12(s32);
s32  rasterizeEdgeXSpansAscending(Vec3f, Vec3f, s32);
s32  rasterizeEdgeXSpansDescending(Vec3f, Vec3f, s32);
void scanConvertTriangleToSpanTable(Vec3f, Vec3f, Vec3f, f32);
void markLowLodCellsInGrid(f32, f32, f32, f32);
void markHighLodCellsInGrid(f32, f32, f32, f32);
s32  load_level_hmp(s32, char*);
void computeGridTileEdgeAdjacencyMasks(void);
void teardownLevelTerrain(void);
void setTerrainViewDistanceScale(f32);
void setTerrainViewDistanceRange(f32, f32);

/* Definitions in main/terrain_grid_raster.c. */
struct GridNode;
struct GridFace;
void binPolygonIntoTerrainGrid(Vec3f *poly);
struct GridNode * streamTerrainGridCellsByDistance(Vec3f *frustum, Vec3f origin);
s32 buildGridCellMeshForFace(struct GridNode *farthest, struct GridFace **nearListOut);
s32 buildVisibleTerrainGridAroundCamera(Vec3f origin, s32 nearListOut, f32 fovDegrees);
s32 terrainRenderNpcHandler(struct NpcContext *self, u16 msg, void *argp);
void loadLevelAssets(s32 maxCells);
void updateTerrainViewDistance(u8 *camera);

#endif