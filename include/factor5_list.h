#ifndef FACTOR5_LIST_H
#define FACTOR5_LIST_H

#include "PR/ultratypes.h"
#include "common_types.h"

struct SndFVector {
    f32 v[3];
};

struct SndEmitter {
    struct SndEmitter *next;  /* 0x00 */
    struct SndEmitter *prev;  /* 0x04 */
    s32   flags;              /* 0x08 */
    struct SndFVector pos;    /* 0x0C */
    struct SndFVector vel;    /* 0x18 */
    f32   maxDis;             /* 0x24 */
    f32   maxVol;             /* 0x28 */
    f32   minVol;             /* 0x2C */
    f32   volPush;            /* 0x30 */
    s32   vid;                /* 0x34 */
    s32   group;              /* 0x38 */
    u16   fxid;               /* 0x3C */
    u16   volLevelCnt;        /* 0x3E */
    f32   fade;               /* 0x40 */
}; // size 0x44

#endif
