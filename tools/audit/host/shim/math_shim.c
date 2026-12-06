/* Host versions of the hand-written matrix and vector helpers that the C math files call (main/192E0.s,
 * main/8F970.s). Written from the assembly:
 *
 *   mat3x4Multiply(a, b, out)   loads all 24 inputs before the first store, so out may alias a or b;
 *                               out[r][c] = sum_k a[r][k] * b[k][c] for r < 3,
 *                               out[3][c] = a[c][0] * b[3][0] + a[c][1] * b[3][1] + a[c][2] * b[3][2] + a[3][c]
 *   transformVec3ByMat34(m, v, out)  out[r] = m[r][0] v0 + m[r][1] v1 + m[r][2] v2 + m[3][r]
 *   rotateVec3ByMat3x3(m, v, out)    the same without the m[3] row
 *   vec3Cross(out, a, b)             all loads before the first store
 *   sqrtf_recomp(x)                  sqrt.s
 *
 * The assembly also sets the FR bit of the Status register around the arithmetic; that has no host equivalent
 * and no effect on the values. Compiled with the game flags so the types are the game's. */
#include "common.h"
#include "common_types.h"

float sqrtf(float);

void mat3x4Multiply(Mat4x3 a, Mat4x3 b, Mat4x3 out) {
    f32 A[12];
    f32 B[12];
    s32 i;

    for (i = 0; i < 12; i++) {
        A[i] = ((f32 *)a)[i];
        B[i] = ((f32 *)b)[i];
    }
    for (i = 0; i < 3; i++) {
        out[i][0] = A[i * 3] * B[0] + A[i * 3 + 1] * B[3] + A[i * 3 + 2] * B[6];
        out[i][1] = A[i * 3] * B[1] + A[i * 3 + 1] * B[4] + A[i * 3 + 2] * B[7];
        out[i][2] = A[i * 3] * B[2] + A[i * 3 + 1] * B[5] + A[i * 3 + 2] * B[8];
    }
    for (i = 0; i < 3; i++) {
        out[3][i] = A[i * 3] * B[9] + A[i * 3 + 1] * B[10] + A[i * 3 + 2] * B[11] + A[9 + i];
    }
}

void transformVec3ByMat34(Mat4x3 m, Vec3f v, Vec3f out) {
    f32 x = v[0];
    f32 y = v[1];
    f32 z = v[2];

    out[0] = m[0][0] * x + m[0][1] * y + m[0][2] * z + m[3][0];
    out[1] = m[1][0] * x + m[1][1] * y + m[1][2] * z + m[3][1];
    out[2] = m[2][0] * x + m[2][1] * y + m[2][2] * z + m[3][2];
}

void rotateVec3ByMat3x3(Mat4x3 m, Vec3f v, Vec3f out) {
    f32 x = v[0];
    f32 y = v[1];
    f32 z = v[2];

    out[0] = m[0][0] * x + m[0][1] * y + m[0][2] * z;
    out[1] = m[1][0] * x + m[1][1] * y + m[1][2] * z;
    out[2] = m[2][0] * x + m[2][1] * y + m[2][2] * z;
}

void vec3Cross(Vec3f out, Vec3f a, Vec3f b) {
    f32 a0 = a[0], a1 = a[1], a2 = a[2];
    f32 b0 = b[0], b1 = b[1], b2 = b[2];

    out[0] = a1 * b2 - a2 * b1;
    out[1] = a2 * b0 - a0 * b2;
    out[2] = a0 * b1 - a1 * b0;
}

f32 sqrtf_recomp(f32 x) {
    return sqrtf(x);
}
