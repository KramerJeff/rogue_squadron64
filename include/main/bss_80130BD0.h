#ifndef BSS_80138920_H
#define BSS_80138920_H

#include "PR/os.h"
#include "common_types.h"
#include "hmp.h"

extern s32  gDataManifestSlot;
extern OSId gMainLoopWorkerId;

extern struct hmp_context gLevelTerrain; /* the level's HMP terrain header */
extern struct rgba D_main_bss_80136E18;

struct GridCellNode;
extern void *gLevelTerrainLight0;
extern void *gGridCellNormals;
extern struct GridCellNode *gGridCells;
extern void *gGridLitColorBufs[2];

#endif
