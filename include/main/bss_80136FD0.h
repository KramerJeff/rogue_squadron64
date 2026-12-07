#ifndef BSS_80136FD0_H
#define BSS_80136FD0_H

#include "PR/ultratypes.h"

#include "hmp.h"
#include "common_types.h"

struct dat_file_header;

/* The loaded level DAT file and its placement grid (main/dat_file_loading.c). */
struct UnkLevelDat {
    struct dat_file_header *unk00;
    f32 originX; /* 0x04 */
    f32 originZ; /* 0x08 */
    f32 maxX;    /* 0x0C */
    f32 maxZ;    /* 0x10 */
    s32 width;   /* 0x14 */
    s32 depth;   /* 0x18 */
    u16 *unk1C;  /* head node index per grid cell */
};

extern struct hmp_context D_main_bss_80137450;
extern s16 D_main_bss_80137D00;
extern s16 D_main_bss_8013805C;
extern u32 D_main_bss_8013889C;

extern struct UnkLevelDat D_main_bss_801375D8;
extern Vec3f D_main_bss_801375F8;
extern u8 (*D_main_bss_80137A50)[100];

#endif
