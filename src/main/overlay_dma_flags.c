// A boot flag nothing reads (set by setVideoReadyFlag, cleared by clearDmaReadyFlag), and
// processOverlayDmaStruct, which runs the DMA transfers of an overlay_dma description and clears its bss.
// Called by loadOverlay (overlay_loading.c).
#include "common.h"

#include "main/overlay_dma_flags.h"
#include "main/asset_dma_manifest.h"
#include "main/string_utils.h"

u32 gVideoReadyFlag = 0;

u8 setVideoReadyFlag(void) {
    gVideoReadyFlag = 1;
    return 1;
}

s32 clearDmaReadyFlag(void) {
    gVideoReadyFlag = 0;
    return 1;
}

s32 processOverlayDmaStruct(struct overlay_dma *dma) {
    s32 i;

    for (i = 0; i < dma->transaction_count; i++) {
        synchronousDmaTransfer(dma->src_addrs[i], dma->dest_addrs[i], dma->dma_size[i]);
    }
    if (dma->bss_addr != 0) {
        rs_memset((void *)dma->bss_addr, 0U, dma->bss_size);
    }
    return 1;
}

INCLUDE_ASM("asm/nonmatchings/main/overlay_dma_flags", fake_func_80003424);

// DO NOT DELETE ME I AM REQUIRED FOR MATCHING
u32 data_pad_03F80[] = {
    0x48861800,
    0x48821900,
    0x2545FFFF,
};
