#ifndef MENU_OVERLAY_JFIF_HANDLING_H
#define MENU_OVERLAY_JFIF_HANDLING_H

#include "PR/ultratypes.h"
#include "PR/os_thread.h"

/* Definitions in menu_overlay/jfif_handling.c. */
struct JfifState;
s32 buildDebrisMeshFromCells(struct JfifState *, u8 *dst);
struct JfifState *loadJfifAsset(char *name, void *params, u8 *err, OSId dmaCtx);
void freeJfifDecodeState(struct JfifState *s);

#endif
