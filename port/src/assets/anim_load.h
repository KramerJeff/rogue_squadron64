#ifndef RS64_ASSETS_ANIM_LOAD_H
#define RS64_ASSETS_ANIM_LOAD_H

#include "PR/ultratypes.h"

struct Rs64AnimKey {
    s32 count;
    s32 flags;
    s16 *times;
    s16 *pos;
    s16 *scl;
    s16 *rot;
    s16 *piv;
};

struct Rs64AnimTrack {
    struct Rs64AnimKey *keys;
    s32 flags;
    s16 vec[3];
    u16 nodeCount;
};

struct Rs64AnimHeader {
    u32 count;
    struct Rs64AnimTrack *tracks;
};

struct Rs64AnimHeader *rs64_anim_load(const u8 *file, u32 size, u16 heap_flags);
void *rs64_anim_replace(void *file, u32 size, u16 heap_flags);

#endif
