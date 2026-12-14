#include "PR/ultratypes.h"
#include <stdio.h>
#include <string.h>

u8 *swizzleTextureRowsToTmem(u8 *dst, u8 *src, u32 width, u32 stride, u32 height);
void zmemcpy(u8 *dst, const u8 *src, u32 len);
void mat3x4Multiply(f32 (*a)[3], f32 (*b)[3], f32 (*out)[3]);
void vec3Cross(f32 *out, f32 *a, f32 *b);
void convertMat3x4ToN64Mtx(void *out, f32 (*m)[3]);

static int test_convertMat3x4ToN64Mtx(void) {
    static const u32 want_identity[16] = {0x00010000, 0, 0x00000001, 0, 0, 0x00010000, 0x01000200, 0x03000001,
                                          0, 0, 0, 0, 0, 0, 0, 0};
    f32 m[4][3] = {{1, 0, 0}, {0, 1, 0}, {0, 0, 1}, {1, 2, 3}};
    u32 out[16];
    memset(out, 0xEE, sizeof(out));
    convertMat3x4ToN64Mtx(out, m);
    if (memcmp(out, want_identity, sizeof(out)) != 0) {
        fprintf(stderr, "convertMat3x4ToN64Mtx identity wrong\n");
        return 1;
    }
    m[0][0] = 0.5f;
    m[1][0] = -1.25f;
    m[3][0] = -0.5f / 256.0f;
    convertMat3x4ToN64Mtx(out, m);
    if (out[0] != 0x0000FFFE || out[8] != 0x8000C000 || out[6] != 0xFFFF0200 || out[14] != 0x80000000) {
        fprintf(stderr, "convertMat3x4ToN64Mtx fractions wrong %08x %08x %08x %08x\n", out[0], out[8], out[6], out[14]);
        return 1;
    }
    return 0;
}
void transformVec3ByMat34(f32 (*m)[3], f32 *v, f32 *out);
void rotateVec3ByMat3x3(f32 (*m)[3], f32 *v, f32 *out);

static int test_vec3Cross(void) {
    f32 a[3] = {1, 2, 3};
    f32 b[3] = {4, 5, 6};
    f32 out[3];
    vec3Cross(out, a, b);
    if (out[0] != -3 || out[1] != 6 || out[2] != -3) {
        fprintf(stderr, "vec3Cross wrong\n");
        return 1;
    }
    vec3Cross(a, a, b);
    if (a[0] != -3 || a[1] != 6 || a[2] != -3) {
        fprintf(stderr, "vec3Cross into a wrong\n");
        return 1;
    }
    return 0;
}

static int test_transformVec3(void) {
    f32 m[4][3];
    f32 v[3] = {1, 2, 3};
    f32 out[3];
    int i;
    for (i = 0; i < 12; i++) {
        m[i / 3][i % 3] = (f32)(i + 1);
    }
    transformVec3ByMat34(m, v, out);
    if (out[0] != 24 || out[1] != 43 || out[2] != 62) {
        fprintf(stderr, "transformVec3ByMat34 wrong\n");
        return 1;
    }
    rotateVec3ByMat3x3(m, v, out);
    if (out[0] != 14 || out[1] != 32 || out[2] != 50) {
        fprintf(stderr, "rotateVec3ByMat3x3 wrong\n");
        return 1;
    }
    transformVec3ByMat34(m, v, v);
    if (v[0] != 24 || v[1] != 43 || v[2] != 62) {
        fprintf(stderr, "transformVec3ByMat34 in place wrong\n");
        return 1;
    }
    return 0;
}

static int test_mat3x4Multiply(void) {
    static const f32 want[12] = {102, 108, 114, 246, 261, 276, 390, 414, 438, 150, 358, 566};
    f32 a[4][3], b[4][3], out[4][3];
    int i;
    for (i = 0; i < 12; i++) {
        a[i / 3][i % 3] = (f32)(i + 1);
        b[i / 3][i % 3] = (f32)(i + 13);
    }
    mat3x4Multiply(a, b, out);
    if (memcmp(out, want, sizeof(want)) != 0) {
        fprintf(stderr, "mat3x4Multiply wrong\n");
        return 1;
    }
    mat3x4Multiply(a, b, a);
    if (memcmp(a, want, sizeof(want)) != 0) {
        fprintf(stderr, "mat3x4Multiply into a wrong\n");
        return 1;
    }
    for (i = 0; i < 12; i++) {
        a[i / 3][i % 3] = (f32)(i + 1);
    }
    mat3x4Multiply(a, b, b);
    if (memcmp(b, want, sizeof(want)) != 0) {
        fprintf(stderr, "mat3x4Multiply into b wrong\n");
        return 1;
    }
    return 0;
}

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
    if (test_vec3Cross() != 0 || test_transformVec3() != 0 || test_convertMat3x4ToN64Mtx() != 0) {
        return 1;
    }
    if (test_mat3x4Multiply() != 0) {
        return 1;
    }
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
