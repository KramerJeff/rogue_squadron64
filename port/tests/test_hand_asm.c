#include "PR/ultratypes.h"
#include <stdio.h>
#include <string.h>

u8 *swizzleTextureRowsToTmem(u8 *dst, u8 *src, u32 width, u32 stride, u32 height);
void zmemcpy(u8 *dst, const u8 *src, u32 len);

static int test_zmemcpy(void) {
    u8 src[64];
    u8 dst[64];
    int i;
    for (i = 0; i < 64; i++) {
        src[i] = (u8)(i * 7 + 1);
    }
    memset(dst, 0xEE, sizeof(dst));
    zmemcpy(dst + 3, src + 3, 37);
    if (memcmp(dst + 3, src + 3, 37) != 0 || dst[2] != 0xEE || dst[40] != 0xEE) {
        fprintf(stderr, "zmemcpy aligned-pair copy wrong\n");
        return 1;
    }
    memset(dst, 0xEE, sizeof(dst));
    zmemcpy(dst + 1, src + 6, 20);
    if (memcmp(dst + 1, src + 6, 20) != 0 || dst[0] != 0xEE || dst[21] != 0xEE) {
        fprintf(stderr, "zmemcpy misaligned copy wrong\n");
        return 1;
    }
    memset(dst, 0xEE, sizeof(dst));
    zmemcpy(dst, src, 0);
    if (dst[0] != 0xEE) {
        fprintf(stderr, "zmemcpy of 0 bytes wrote\n");
        return 1;
    }
    return 0;
}

int main(void) {
    if (test_zmemcpy() != 0) {
        return 1;
    }
    u8 src[32];
    u8 dst[32];
    u8 *end;
    int i;
    static const u8 want_aligned[16] = {0, 1, 2, 3, 4, 5, 6, 7, 12, 13, 14, 15, 8, 9, 10, 11};
    static const u8 want_packed[24] = {0, 1, 2, 3, 4, 5, 6, 7, 9, 10, 11, 12, 5, 6, 7, 8, 10, 11, 12, 13, 14, 15, 16, 17};
    for (i = 0; i < 32; i++) {
        src[i] = (u8)i;
    }
    memset(dst, 0xFF, sizeof(dst));
    end = swizzleTextureRowsToTmem(dst, src, 16, 16, 2);
    if (end != dst + 16 || memcmp(dst, want_aligned, 16) != 0) {
        fprintf(stderr, "aligned rows wrong\n");
        return 1;
    }
    memset(dst, 0xFF, sizeof(dst));
    end = swizzleTextureRowsToTmem(dst, src, 10, 16, 3);
    if (end != dst + 24 || memcmp(dst, want_packed, 24) != 0) {
        fprintf(stderr, "packed rows wrong\n");
        return 1;
    }
    return 0;
}
