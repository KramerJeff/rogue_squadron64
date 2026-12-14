#include "PR/ultratypes.h"

u8 *swizzleTextureRowsToTmem(u8 *dst, u8 *src, u32 width, u32 stride, u32 height) {
    u32 rowBytes = (stride >> 4) * 8;
    u32 srcStep = rowBytes - ((stride >> 1) - ((width + 1) >> 1));
    u32 row, i, k;
    for (row = 0; row < height; row++) {
        u32 swap = (row & 1) ? 4 : 0;
        for (i = 0; i < rowBytes; i += 8) {
            for (k = 0; k < 8; k++) {
                dst[i + k] = src[i + (k ^ swap)];
            }
        }
        dst += rowBytes;
        src += srcStep;
    }
    return dst;
}

void zmemcpy(u8 *dst, const u8 *src, u32 len) {
    u32 i;
    for (i = 0; i < len; i++) {
        dst[i] = src[i];
    }
}
