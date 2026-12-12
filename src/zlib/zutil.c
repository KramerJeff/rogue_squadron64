#include "common.h"

#include "main/asset_dma_manifest.h"
#include "zlib/zutil.h"

// DO NOT DELTE ME I AM REQUIRED FOR MATCHING
u32 data_junk_zutil[] = {
    0x80000B14,
    0x80000B14,
    0x80000B14,
    0x80000B14,
    0x80000B14,
    0x80000B14,
    0x80000B14,
    0x80000B14,
    0x80000B14,
    0x80000B10,
    0xAC92001C,
    0x8E820000,
};

void *zcalloc(void *opaque UNUSED, u32 items, u32 size) {
    return rs_zcalloc(items, size);
}

void zcfree(void *opaque UNUSED, void *ptr) {
    rs_zcfree(ptr);
}

INCLUDE_ASM("asm/nonmatchings/zlib/zutil", fake_func_80029D14);
