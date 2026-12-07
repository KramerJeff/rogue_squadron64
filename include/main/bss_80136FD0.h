#ifndef BSS_80136FD0_H
#define BSS_80136FD0_H

#include "PR/ultratypes.h"

#include "hmp.h"
#include "common_types.h"

struct dat_file_header;

/* The loaded level DAT file and its placement grid (main/dat_file_loading.c). */
struct LevelDat {
    struct dat_file_header *file; /* 0x00 */
    f32 originX; /* 0x04 */
    f32 originZ; /* 0x08 */
    f32 maxX;    /* 0x0C */
    f32 maxZ;    /* 0x10 */
    s32 width;   /* 0x14 */
    s32 depth;   /* 0x18 */
    u16 *cellHeads; /* 0x1C: head node index per grid cell */
};

extern struct hmp_context gWaterTerrain;
extern s16 gHudHighResVariant;
extern s16 gHighResTextureVariant;
extern u32 gFrameCounter;

extern struct LevelDat gLevelDat;
extern Vec3f gCameraItemReferencePos;
extern u8 (*gGridLitColorBufsFrame)[100];

#endif
