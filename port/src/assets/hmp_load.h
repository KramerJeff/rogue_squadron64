#ifndef RS64_ASSETS_HMP_LOAD_H
#define RS64_ASSETS_HMP_LOAD_H

#include "PR/ultratypes.h"
#include "hmp.h"

struct hmp_header *rs64_hmp_load(const u8 *file, u32 size);
void rs64_hmp_tex_swap(void *tex, u32 size);

#endif
