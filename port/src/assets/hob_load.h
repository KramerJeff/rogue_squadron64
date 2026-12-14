#ifndef RS64_ASSETS_HOB_LOAD_H
#define RS64_ASSETS_HOB_LOAD_H

#include "PR/ultratypes.h"
#include "hob.h"

struct Rs64HobFile {
    u16 object_count;
    u16 pad02;
    u32 size;
    struct object_entry objects[1];
};

struct Rs64HobFile *rs64_hob_load(const u8 *file, u32 size, u16 heap_flags);

#endif
