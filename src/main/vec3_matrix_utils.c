// Small Vec3f and Mat4x3 helpers: transform a point by an affine matrix, normalize, cross product, and the
// inverse of an affine matrix (the same math as mat3x3InverseInto in math_vec_trig.c).
#include "common.h"

#include "main/8F970.h"
#include "main/vec3_matrix_utils.h"

void transformVec3ByAffineMatrix(Mat4x3 m, Vec3f v, Vec3f out) {
    out[0] = (m[0][0] * v[0]) + (m[0][1] * v[1]) + (m[0][2] * v[2]) + m[3][0];
    out[1] = (m[1][0] * v[0]) + (m[1][1] * v[1]) + (m[1][2] * v[2]) + m[3][1];
    out[2] = (m[2][0] * v[0]) + (m[2][1] * v[1]) + (m[2][2] * v[2]) + m[3][2];
}

void normalizeVec3(Vec3f v) {
    f32 temp_fa0;
    f32 temp_fv0;
    f32 len;
    f32 temp_fv1;

    len = sqrtf_recomp((v[0] * v[0]) + (v[1] * v[1]) + (v[2] * v[2]));
    v[0] /= len;
    v[1] /= len;
    v[2] /= len;
}

void crossProductVec3(Vec3f out, Vec3f a, Vec3f b) {
    out[0] = (a[1] * b[2]) - (a[2] * b[1]);
    out[1] = (a[2] * b[0]) - (a[0] * b[2]);
    out[2] = (a[0] * b[1]) - (a[1] * b[0]);
}

void invertOrientationMatrix(Mat4x3 dst, Mat4x3 src) {
    f32 cof00;
    f32 cof01;
    f32 cof02;
    f32 invDet;
    f32 det;

    cof00   =   (src[1][1] * src[2][2]) - (src[2][1] * src[1][2]);
    cof01 = -((src[1][0] * src[2][2]) - (src[2][0] * src[1][2]));
    cof02 =   (src[1][0] * src[2][1]) - (src[2][0] * src[1][1]);
    det = (src[0][0] * cof00) + (src[0][1] * cof01) + (src[0][2] * cof02);
    invDet = 1.0f / det;
    dst[0][0] =  invDet * cof00;
    dst[1][0] =  invDet * cof01;
    dst[2][0] =  invDet * cof02;
    dst[0][1] = -invDet * ((src[0][1] * src[2][2]) - (src[2][1] * src[0][2]));
    dst[1][1] =  invDet * ((src[0][0] * src[2][2]) - (src[2][0] * src[0][2]));
    dst[2][1] = -invDet * ((src[0][0] * src[2][1]) - (src[2][0] * src[0][1]));
    dst[0][2] =  invDet * ((src[0][1] * src[1][2]) - (src[1][1] * src[0][2]));
    dst[1][2] = -invDet * ((src[0][0] * src[1][2]) - (src[1][0] * src[0][2]));
    dst[2][2] =  invDet * ((src[0][0] * src[1][1]) - (src[1][0] * src[0][1]));
    dst[3][0] = (-src[3][0] * dst[0][0]) - (src[3][1] * dst[0][1]) - (src[3][2] * dst[0][2]);
    dst[3][1] = (-src[3][0] * dst[1][0]) - (src[3][1] * dst[1][1]) - (src[3][2] * dst[1][2]);
    dst[3][2] = (-src[3][0] * dst[2][0]) - (src[3][1] * dst[2][1]) - (src[3][2] * dst[2][2]);
}

// DO NOT DELETE ME I AM REQUIRED FOR MATCHING
const u32 rodata_junk[] = {
    0x00000000,
    0x8FA9002C,
    0x8DAB0008,
};

INCLUDE_ASM("asm/nonmatchings/main/vec3_matrix_utils", fake_func_80099FDC);
