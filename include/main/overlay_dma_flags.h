#ifndef MAIN_OVERLAY_DMA_FLAGS_H
#define MAIN_OVERLAY_DMA_FLAGS_H

#include "common_types.h"

#include "main/overlay_loading.h"

u8   setVideoReadyFlag(void);
s32  clearDmaReadyFlag(void);
s32  processOverlayDmaStruct(struct overlay_dma*);

#endif
