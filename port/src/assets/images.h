#ifndef RS64_ASSETS_IMAGES_H
#define RS64_ASSETS_IMAGES_H

#include "PR/ultratypes.h"

struct partial_image_header;

void rs64_image_fix_partial(struct partial_image_header *img);
void *rs64_image_file_native(const u8 *file, u32 size, u32 *native_size);
void *rs64_image_file_replace(void *file, u32 size, u32 *native_size);
void *rs64_image_single_replace(void *file);

#endif
