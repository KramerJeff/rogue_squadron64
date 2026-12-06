#ifndef MAIN_ASSET_SUBCHUNK_LOADING_H
#define MAIN_ASSET_SUBCHUNK_LOADING_H

#include "textures.h"

void full_header_image_offset_convert(struct texture_entry*, u32);
u16  loadAndRelocateAsset(char*, char*, u32);
u16 *loadAssetAndIterateSubchunks(char *, char *, u16 *, s32, s32);

#endif
