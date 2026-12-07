#ifndef MAIN_GRID_CELL_MESH_H
#define MAIN_GRID_CELL_MESH_H

#include "PR/ultratypes.h"

s32 reclaimGridNormalBlocks(void);

/* Definitions in main/grid_cell_mesh.c. */
struct light_object;
void computeTerrainVertexColor(u8 *out, f32 *normal, struct light_object **lights, f32 x, f32 y, f32 z);
void addPointLightsToVertexColor(u8 *out, f32 *normal, struct light_object **lights, u8 *base, f32 x, f32 y, f32 z);

struct GridCell;
struct DebrisData;
struct hmp_context;
void computeGridCellCornerNormals(struct GridCell *, struct hmp_context *);
void computeGridCellHalfNormals(struct GridCell *, struct hmp_context *);
void computeGridCellQuarterNormals(struct GridCell *, struct hmp_context *);
void lightGridCellVertices(struct GridCell *);
s32 linkLightToGridCells(struct DebrisData *, s32);
void updateGridCellColors(struct GridCell *);

struct D_80130BB8_type;
struct DebrisMsg;
s32  terrainPointLightNpcHandler(struct D_80130BB8_type *, u16, void *);

#endif
