#ifndef MAIN_4A300_H
#define MAIN_4A300_H

#include "PR/ultratypes.h"

s32 flushPendingGridCellTiles(void);

/* Definitions in main/4A300.c. */
struct light_object;
void transformWorldPosToGridSpace(u8 *out, f32 *normal, struct light_object **lights, f32 x, f32 y, f32 z);
void unpackGridVertexBytes(u8 *out, f32 *normal, struct light_object **lights, u8 *base, f32 x, f32 y, f32 z);

struct D_80130BB8_type;
struct DebrisMsg;
s32  byteAnimatedDebrisNpcHandler(struct D_80130BB8_type *, u16, struct DebrisMsg *);

#endif
