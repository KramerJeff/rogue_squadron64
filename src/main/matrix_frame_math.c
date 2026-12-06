#include "common.h"

#include "rs_math.h"
#include "main/math_vec_trig.h"
#include "main/matrix_frame_math.h"

void mat34CrossRowsAndCopyPos(Mat4x3 arg0, Mat4x3 arg1, f32 arg2) {
    arg0[0][0] = ((arg1[2][1] * arg1[1][2]) - (arg1[2][2] * arg1[1][1])) * arg2;
    arg0[1][0] = ((arg1[2][2] * arg1[1][0]) - (arg1[2][0] * arg1[1][2])) * arg2;
    arg0[2][0] = ((arg1[2][0] * arg1[1][1]) - (arg1[2][1] * arg1[1][0])) * arg2;
    arg0[0][1] = arg1[2][0] * arg2;
    arg0[1][1] = arg1[2][1] * arg2;
    arg0[2][1] = arg1[2][2] * arg2;
    arg0[0][2] = arg1[1][0] * arg2;
    arg0[1][2] = arg1[1][1] * arg2;
    arg0[2][2] = arg1[1][2] * arg2;
    arg0[3][0] = arg1[0][0];
    arg0[3][1] = arg1[0][1];
    arg0[3][2] = arg1[0][2];
}

void mat34CrossRowsAndCopyPosPtr(Mat4x3 arg0, Mat4x3 arg1, Vec3f arg2) {
    arg0[0][0] = ((arg1[2][1] * arg1[1][2]) - (arg1[2][2] * arg1[1][1])) * arg2[0];
    arg0[1][0] = ((arg1[2][2] * arg1[1][0]) - (arg1[2][0] * arg1[1][2])) * arg2[0];
    arg0[2][0] = ((arg1[2][0] * arg1[1][1]) - (arg1[2][1] * arg1[1][0])) * arg2[0];
    arg0[0][1] = arg1[2][0] * arg2[1];
    arg0[1][1] = arg1[2][1] * arg2[1];
    arg0[2][1] = arg1[2][2] * arg2[1];
    arg0[0][2] = arg1[1][0] * arg2[2];
    arg0[1][2] = arg1[1][1] * arg2[2];
    arg0[2][2] = arg1[1][2] * arg2[2];
    arg0[3][0] = arg1[0][0];
    arg0[3][1] = arg1[0][1];
    arg0[3][2] = arg1[0][2];
}

// The type of arg1 might be wrong, can't say for certain at the moment...
void extractOrthonormalFrameFromStruct(Mat4x3 arg0, Mat4x3 arg1) {
    arg0[0][0] = arg1[3][0];
    arg0[0][1] = arg1[3][1];
    arg0[0][2] = arg1[3][2];
    arg0[1][0] = arg1[0][2];
    arg0[1][1] = arg1[1][2];
    arg0[1][2] = arg1[2][2];
    arg0[2][0] = arg1[0][1];
    arg0[2][1] = arg1[1][1];
    arg0[2][2] = arg1[2][1];
    orthonormalizeFrame(arg0);
}

void composeEulerRotationXYZ(Mat4x3 arg0, f32 arg1, f32 arg2, f32 arg3) {
    Mat4x3 sp10;
    buildRotationMatrixSlot0(sp10, arg1);
    composeRotationMatrixSlot1(sp10, arg2);
    composeRotationMatrixSlot2(sp10, arg3);
    arg0[1][0] = sp10[0][2];
    arg0[1][1] = sp10[1][2];
    arg0[1][2] = sp10[2][2];
    arg0[2][0] = sp10[0][1];
    arg0[2][1] = sp10[1][1];
    arg0[2][2] = sp10[2][1];
}

void computeBillboardFacingVector(Mat4x3 arg0, Vec3f arg1) {
    Vec3f sp10;
    Vec3f sp20;
    Mat4x3 sp30;

    arg1[1] = RADIAN_TO_DEGREE_F(atan2Approx(arg0[1][0], arg0[1][2]));
    buildRotationMatrixSlot1(sp30, -arg1[1]);
    transformVec3ByMat34(sp30, arg0[1], sp10);
    transformVec3ByMat34(sp30, arg0[2], sp20);
    sp10[0] = 0.0f;
    arg1[0] = RADIAN_TO_DEGREE_F(-atan2Approx(sp10[1], sp10[2]));
    buildRotationMatrixSlot0(sp30, -arg1[0]);
    transformVec3ByMat34(sp30, sp20, sp10);
    if (sp10[1] >= 0.0f) {
        arg1[2] = 0.0f;
    } else {
        arg1[2] = 180.0f;
        arg1[0] = -arg1[0];
        arg1[1] = -arg1[1];
    }
}

void orthonormalizeFrame(Mat4x3 arg0) {
    Vec3f sp10;

    normalize_vector(arg0[1]);
    vec3Cross(sp10, arg0[2], arg0[1]);
    normalize_vector(sp10);
    vec3Cross(arg0[2], arg0[1], sp10);
}

static inline f32 fabsfAsm(f32 x) { f32 r; __asm__ volatile("abs.s %0,%1" : "=f"(r) : "f"(x)); return r; }

void orthonormalizeFrameAndSnapToZero(Mat4x3 arg0) {
    Vec3f sp10;

    normalize_vector(arg0[1]);
    vec3Cross(sp10, arg0[2], arg0[1]);
    normalize_vector(sp10);
    vec3Cross(arg0[2], arg0[1], sp10);
    if (fabsfAsm(arg0[1][0]) < 1e-7f) {
        arg0[1][0] = 0.0f;
    }
    if (fabsfAsm(arg0[1][1]) < 1e-7f) {
        arg0[1][1] = 0.0f;
    }
    if (fabsfAsm(arg0[1][2]) < 1e-7f) {
        arg0[1][2] = 0.0f;
    }
    if (fabsfAsm(arg0[2][0]) < 1e-7f) {
        arg0[2][0] = 0.0f;
    }
    if (fabsfAsm(arg0[2][1]) < 1e-7f) {
        arg0[2][1] = 0.0f;
    }
    if (fabsfAsm(arg0[2][2]) < 1e-7f) {
        arg0[2][2] = 0.0f;
    }
}

// Garbage word in the rodata alignment padding after the 1e-7f literal.
const u32 D_main_8003ADBC_pad = 0xAFB00014;

struct UnkBoundingBox {
    u8 pad00[0x10];
    f32 min[3];
    u8 pad1C[0xC];
    f32 size[3];
};

s32 isPointWithinBoundingBox(f32 *arg0, struct UnkBoundingBox *arg1, s32 arg2) {
    if (arg0[0] < arg1->min[0]) {
        return 0;
    }
    if (arg1->min[0] + arg1->size[0] < arg0[0]) {
        return 0;
    }
    if (arg0[2] < arg1->min[2]) {
        return 0;
    }
    if (arg1->min[2] + arg1->size[2] < arg0[2]) {
        return 0;
    }
    if (arg2 == 0) {
        if (arg0[1] < arg1->min[1]) {
            return 0;
        }
        if (arg1->min[1] + arg1->size[1] < arg0[1]) {
            return 0;
        }
    }
    return 1;
}

INCLUDE_ASM("asm/nonmatchings/main/matrix_frame_math", fake_func_8005A11C);
