#ifndef MAIN_DAT_FILE_LOADING_H
#define MAIN_DAT_FILE_LOADING_H

#include "common_types.h"

#include "dat.h"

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

extern struct LevelDat gLevelDat;
extern Vec3f gCameraItemReferencePos;

struct dat_file_header *loadDatFile(char *levelDir);
void  updateActiveGridCellState(Vec3f);
void  freeLevelDatBuffers(void);
void *getLevelDatItemByName(char*);
void *getDatItemByName(struct dat_file_header*, char*);
s32   isNpcWithinActiveReferenceRange(Vec3f);
s32   isPointXzWithinRangeOfRef(Vec3f, Vec3f);

/* Definitions in main/dat_file_loading.c. */
struct dat_file_header;
void insertDatItemIntoGrid(void *item, f32 *pos);
void * findDatItemInTableByName(struct dat_file_header *hdr, u32 *out, char *name);
void lookupActivePlayerCraftGridCell(void);

struct NpcContext;
union DatPropMsg;
s32 npcStaticPropUpdate(struct NpcContext *, u16, void *);

#endif
