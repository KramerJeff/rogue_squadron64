#ifndef MAIN_LEVEL_CONFIG_H
#define MAIN_LEVEL_CONFIG_H

#include "PR/ultratypes.h"
#include "common_types.h"

void decrypt_ns_hmt(u8*, s32, u32);
void applyLevelScreenAndCameraSettings(void);
s32  isCraftAvailableByIdx(s32);
u16  getScreenWidth(void);
u16  getScreenHeight(void);
s32  getLevelMeshFlagsPrimary(void);
s32  getLevelMeshFlagsSecondary(void);
s32  getLevelExpansionMemoryBudget(void);
s32  getLevelTimeLimit(void);
s32  getLevelSkySectorMeshFlags(void);
s32  getLevelHorizonMeshFlags(void);
void copyLevelHorizonColor(struct rgba*);
s16  getLevelHorizonBandHeight(void);

struct LevelConfig {
    s32 craftAvailabilityFlags; /* 0x00 */
    u16 dlPoolSizeKb; /* 0x04: memoryConfig.dlPoolSize in KiB */
    u16 textureArenaSizeKb; /* 0x06: memoryConfig.textureArenaSize in KiB */
    u16 outBufSizeKb; /* 0x08: memoryConfig.outBufSize in KiB */
    u16 unk0A; /* 0x0A */
    s32 meshFlags; /* 0x0C: ORed into the flags of the two level meshes in terrain_grid_raster.c */
    s32 unk10; /* 0x10 */
    s32 skySectorMeshFlags; /* 0x14: flags of the 8 sky-dome sector meshes */
    s32 horizonMeshFlags; /* 0x18: flags of the 8 horizon-band meshes */
    f32 skyHorizonY; /* 0x1C */
    f32 skyPitchDivisor; /* 0x20 */
    struct rgba horizonColor; /* 0x24: colour of the horizon band at the sky mesh edge */
    struct rgba clearColor; /* 0x28: screen clear colour, also the horizon band colour at its raised edge */
    s16 horizonBandHeight; /* 0x2C: added to y for the raised edge of the horizon band */
    s16 unk2E; /* 0x2E */
}; // size 0x30

#endif
