#ifndef FACTOR5_LIST_H
#define FACTOR5_LIST_H

#include "PR/ultratypes.h"
#include "common_types.h"

struct SndEmitterNode {
    struct SndEmitterNode *next; /* 0x00 */
    struct SndEmitterNode *prev; /* 0x04 */
    u32   flags; /* 0x08 */
    Vec3f pos;   /* 0x0C */
    Vec3f vel;   /* 0x18 */
    f32   maxDis; /* 0x24 */
    f32   maxVol; /* 0x28 */
    f32   minVol; /* 0x2C */
    f32   volPush; /* 0x30 */
    s32   vid;   /* 0x34 */
    u32   group; /* 0x38 */
    u16   fxid;  /* 0x3C */
    u16   volLevelCnt; /* 0x3E */
}; // size 0x40

#endif
