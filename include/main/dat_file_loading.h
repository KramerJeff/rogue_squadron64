#ifndef MAIN_DAT_FILE_LOADING_H
#define MAIN_DAT_FILE_LOADING_H

#include "common_types.h"

#include "dat.h"

struct dat_file_header *loadDatFile(s32);
void  updateActiveGridCellState(Vec3f);
void  freeLevelDatBuffers(void);
void *getLevelDatItemByName(char*);
void *getDatItemByName(struct dat_file_header*, char*);
s32   isNpcWithinActiveReferenceRange(Vec3f);
s32   isPointXzWithinRangeOfRef(Vec3f, Vec3f);

/* Definitions in main/dat_file_loading.c. */
struct dat_file_header;
void parseDatItemCommon(void *item, f32 *pos);
void * findDatItemInTableByName(struct dat_file_header *hdr, u32 *out, char *name);
void lookupActivePlayerCraftGridCell(void);

#endif
