#include <math.h>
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

void mat3x4Multiply(f32 (*a)[3], f32 (*b)[3], f32 (*out)[3]) {
    f32 r[4][3];
    int i, j;
    for (i = 0; i < 3; i++) {
        for (j = 0; j < 3; j++) {
            r[i][j] = a[i][0] * b[0][j] + a[i][1] * b[1][j] + a[i][2] * b[2][j];
        }
    }
    for (j = 0; j < 3; j++) {
        r[3][j] = a[j][0] * b[3][0] + a[j][1] * b[3][1] + a[j][2] * b[3][2] + a[3][j];
    }
    for (i = 0; i < 4; i++) {
        for (j = 0; j < 3; j++) {
            out[i][j] = r[i][j];
        }
    }
}

void vec3Cross(f32 *out, f32 *a, f32 *b) {
    f32 x = a[1] * b[2] - a[2] * b[1];
    f32 y = a[2] * b[0] - a[0] * b[2];
    f32 z = a[0] * b[1] - a[1] * b[0];
    out[0] = x;
    out[1] = y;
    out[2] = z;
}

void rotateVec3ByMat3x3(f32 (*m)[3], f32 *v, f32 *out) {
    f32 x = v[0], y = v[1], z = v[2];
    out[0] = m[0][0] * x + m[0][1] * y + m[0][2] * z;
    out[1] = m[1][0] * x + m[1][1] * y + m[1][2] * z;
    out[2] = m[2][0] * x + m[2][1] * y + m[2][2] * z;
}

void transformVec3ByMat34(f32 (*m)[3], f32 *v, f32 *out) {
    f32 x = v[0], y = v[1], z = v[2];
    out[0] = m[0][0] * x + m[0][1] * y + m[0][2] * z + m[3][0];
    out[1] = m[1][0] * x + m[1][1] * y + m[1][2] * z + m[3][1];
    out[2] = m[2][0] * x + m[2][1] * y + m[2][2] * z + m[3][2];
}

static void pack_mtx_row(u32 *out, f32 a, f32 b, f32 c, s32 w, f32 scale) {
    s32 x = (s32)lrintf(a * scale);
    s32 y = (s32)lrintf(b * scale);
    s32 z = (s32)lrintf(c * scale);
    out[0] = ((u32)x & 0xFFFF0000) | ((u32)y >> 16);
    out[1] = ((u32)z & 0xFFFF0000) | (u32)w;
    out[8] = ((u32)x << 16) | ((u32)y & 0xFFFF);
    out[9] = (u32)z << 16;
}

void convertMat3x4ToN64Mtx(void *out, f32 (*m)[3]) {
    u32 *words = out;
    pack_mtx_row(words, m[0][0], m[1][0], m[2][0], 0, 65536.0f);
    pack_mtx_row(words + 2, m[0][1], m[1][1], m[2][1], 0, 65536.0f);
    pack_mtx_row(words + 4, m[0][2], m[1][2], m[2][2], 0, 65536.0f);
    pack_mtx_row(words + 6, m[3][0], m[3][1], m[3][2], 1, 16777216.0f);
}

f32 sqrtf_recomp(f32 x) {
    return sqrtf(x);
}

s32 floatToInt(f32 x) {
    if (!(x < 2147483648.0f && x >= -2147483648.0f)) {
        return 0x7FFFFFFF;
    }
    return (s32)x;
}

u64 __udivdi3(u64 a, u64 b) {
    if (b == 0) {
        return 0xFFFFFFFFFFFFFFFFull;
    }
    return a / b;
}

void decrypt_ns_hmt(u8 *buf, s32 size, u32 key) {
    s32 i;
    for (i = 0; i < size; i++) {
        u8 c = buf[i];
        buf[i] = c ^ (u8)key;
        key = ((key >> 8) | (key << 24)) + c;
    }
}
