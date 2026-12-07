#include "common.h"

#include "main/overlay_dma_flags.h"
#include "main/asset_dma_manifest.h"
#include "main/string_utils.h"

u32 D_main_80037630 = 0;

u8 setVideoReadyFlag(void) {
    D_main_80037630 = 1;
    return 1;
}

s32 clearDmaReadyFlag(void) {
    D_main_80037630 = 0;
    return 1;
}

s32 processOverlayDmaStruct(struct overlay_dma *arg0) {
    s32 var_s1;

    for (var_s1 = 0; var_s1 < arg0->transaction_count; var_s1++) {
        synchronousDmaTransfer(arg0->src_addrs[var_s1], arg0->dest_addrs[var_s1], arg0->dma_size[var_s1]);
    }
    if (arg0->bss_addr != 0) {
        rs_memset((u8 *)arg0->bss_addr, 0U, arg0->bss_size);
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
