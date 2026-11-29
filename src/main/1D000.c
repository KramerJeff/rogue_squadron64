#include "common.h"

#include "PR/gu.h"
#include "rs_math.h"
#include "main/192E0.h"
#include "main/1D000.h"

static inline f32 sqrtfAsm(f32 x) { f32 r; __asm__ volatile("sqrt.s %0,%1" : "=f"(r) : "f"(x)); return r; }

f32 sinfApprox(f32 y) {
    f32 s2;
    f32 t3;
    f32 t5;
    f32 t7;
    f32 p;
    f32 x;
    f32 z;
    s32 a;
    s32 b;
    s32 c;
    s32 d;
    u8 mid;

    if (y > 0.999999f) {
        return 1.5707964f;
    }
    if (y < -0.999999f) {
        return -1.5707964f;
    }
    a = y < 0.70710677f;
    b = y > -0.70710677f;
    mid = a & b;
    if (!mid) {
        /* x is only set here, and only read again under the same !mid test */
        x = y;
        if (x < 0.0f) {
            z = -sqrtfAsm(1.0f - x * x);
        } else {
            z = sqrtfAsm(1.0f - x * x);
        }
    } else {
        z = y;
    }
    c = z < 0.001f;
    d = z > -0.001f;
    if (!(c & d)) {
        s2 = z * z;
        t3 = z * s2;
        t5 = t3 * s2;
        t7 = t5 * s2;
        p = t7 * s2;
        z = z + t3 * 0.16666667f + t5 * 0.075f + t7 * 0.04464286f + p * 0.047446f;
    }
    if (!mid) {
        if (x < 0.0f) {
            return -1.5707964f - z;
        }
        return 1.5707964f - z;
    }
    return z;
}

f32 constMinusSinfApprox(f32 arg0) {
    return M_HALF_PI_F - sinfApprox(arg0);
}

f32 atan2Approx(f32 arg0, f32 arg1) {
    f32 temp_fa0;
    f32 temp_fa1;

    temp_fa0 = (arg0 * arg0) + (arg1 * arg1);
    if (temp_fa0 > 0.0f) {
        temp_fa0 = sqrtf(temp_fa0);
        temp_fa1 = arg1 / temp_fa0;
        temp_fa0 = arg0 / temp_fa0;
        if (fabs((f64) temp_fa0) < fabs((f64) temp_fa1)) {
            if (temp_fa0 >= 0.0f) {
                if (temp_fa1 >= 0.0f) {
                    return sinfApprox(temp_fa0);
                }
                return 3.1415927f - sinfApprox(temp_fa0);
            }
            if (temp_fa1 >= 0.0f) {
                return 6.2831855f - sinfApprox(-temp_fa0);
            }
            return 3.1415927f + sinfApprox(-temp_fa0);
        }
        if (temp_fa0 >= 0.0f) {
            if (temp_fa1 >= 0.0f) {
                return 1.5707964f - sinfApprox(temp_fa1);
            }
            return 1.5707964f + sinfApprox(-temp_fa1);
        }
        if (temp_fa1 >= 0.0f) {
            return 4.712389f + sinfApprox(temp_fa1);
        }
        return 4.712389f - sinfApprox(-temp_fa1);
    }
    return 0.0f;
}

#if 0
void mat3x3InverseInto(Mat4x3 arg0, Mat4x3 arg1) {
    f32 temp_fa0;
    f32 temp_fa1;
    f32 temp_ft1;
    f32 temp_ft1_2;
    f32 temp_ft1_3;
    f32 temp_ft2;
    f32 temp_ft2_2;
    f32 temp_ft3;
    f32 temp_ft3_2;
    f32 temp_fv0;
    f32 temp_fv1;

    temp_fa1 = arg1[1][1];
    temp_ft1 = arg1[2][2];
    temp_fv1 = arg1[2][1];
    temp_fv0 = arg1[1][2];
    temp_ft2 = arg1[1][0];
    temp_ft3 = arg1[2][0];
    temp_fa0   =   (temp_fa1 * temp_ft1) - (temp_fv1 * temp_fv0);
    // If you change the `-` here to a `+` you get REALLY close to match, but its obviously wrong.
    temp_ft1_2 = -((temp_ft2 * temp_ft1) - (temp_ft3 * temp_fv0));
    temp_ft2_2 =   (temp_ft2 * temp_fv1) - (temp_ft3 * temp_fa1);
    temp_ft3_2 = 1.0f / ((arg1[0][0] * temp_fa0) + (arg1[0][1] * temp_ft1_2) + (arg1[0][2] * temp_ft2_2));
    arg0[0][0] =  temp_ft3_2 * temp_fa0;
    arg0[1][0] =  temp_ft3_2 * temp_ft1_2;
    arg0[2][0] =  temp_ft3_2 * temp_ft2_2;
    arg0[0][1] = -temp_ft3_2 * ((arg1[0][1] * arg1[2][2]) - (arg1[2][1] * arg1[0][2]));
    arg0[1][1] =  temp_ft3_2 * ((arg1[0][0] * arg1[2][2]) - (arg1[2][0] * arg1[0][2]));
    arg0[2][1] = -temp_ft3_2 * ((arg1[0][0] * arg1[2][1]) - (arg1[2][0] * arg1[0][1]));
    arg0[0][2] =  temp_ft3_2 * ((arg1[0][1] * arg1[1][2]) - (arg1[1][1] * arg1[0][2]));
    arg0[1][2] = -temp_ft3_2 * ((arg1[0][0] * arg1[1][2]) - (arg1[1][0] * arg1[0][2]));
    arg0[2][2] =  temp_ft3_2 * ((arg1[0][0] * arg1[1][1]) - (arg1[1][0] * arg1[0][1]));
    arg0[3][0] = ((-arg1[3][0] * arg0[0][0]) - (arg1[3][1] * arg0[0][1])) - (arg1[3][2] * arg0[0][2]);
    arg0[3][1] = ((-arg1[3][0] * arg0[1][0]) - (arg1[3][1] * arg0[1][1])) - (arg1[3][2] * arg0[1][2]);
    arg0[3][2] = ((-arg1[3][0] * arg0[2][0]) - (arg1[3][1] * arg0[2][1])) - (arg1[3][2] * arg0[2][2]);
}
#else
INCLUDE_ASM("asm/nonmatchings/main/1D000", mat3x3InverseInto);
#endif

typedef struct { s16 i[4][4]; u16 f[4][4]; } FmMtx;
void floatMatrixToFixed(FmMtx *m, f32 *mf) {
    s32 i, j, e;
    f32 *src;
    FmMtx *p;
    f32 *row;
    src = mf;
    for (i = 0; i < 3; i++) {
        p = m;
        row = src + (i << 1) + i;
        for (j = 0; j < 3; j++) {
            p->i[j][i] = (e = row[j] * 65536.0f) >> 16;
            p->f[j][i] = e;
        }
        e = mf[9] * 16777216.0f;
        p->i[3][i] = e >> 16;
        p->f[3][i] = e;
        mf++;
    }
    p->i[2][3] = p->f[2][3] = 0;
    p->i[1][3] = p->f[1][3] = 0;
    p->i[0][3] = p->f[0][3] = 0;
    p->i[3][3] = 1;
    p->f[3][3] = 0;
}

void clearVec4QuadStruct(Mat4x3 arg0) {
    arg0[2][0] = arg0[2][1] = arg0[3][2] = arg0[1][0] = arg0[1][2] = arg0[3][1] = arg0[0][1] = arg0[0][2] = arg0[3][0] = 0.0f;
    arg0[0][0] = arg0[1][1] = arg0[2][2] = 1.0f;
}

void addVec3At0x24(Mat4x3 arg0, f32 arg1, f32 arg2, f32 arg3) {
    arg0[3][0] += arg1;
    arg0[3][1] += arg2;
    arg0[3][2] += arg3;
}

void setVec3At0x24(Mat4x3 arg0, f32 arg1, f32 arg2, f32 arg3) {
    arg0[3][0] = arg1;
    arg0[3][1] = arg2;
    arg0[3][2] = arg3;
    arg0[2][0] = arg0[2][1] = arg0[1][0] = arg0[1][2] = arg0[0][1] = arg0[0][2] = 0.0f;
    arg0[0][0] = arg0[1][1] = arg0[2][2] = 1.0f;
}

void applyScaleToMat3x4(Mat4x3 arg0, f32 arg1, f32 arg2, f32 arg3) {
    Mat4x3 sp10;

    sp10[0][0] = arg1;
    sp10[1][1] = arg2;
    sp10[2][2] = arg3;
    sp10[2][0] = sp10[2][1] = sp10[3][2] = sp10[1][0] = sp10[1][2] = sp10[3][1] = sp10[0][1] = sp10[0][2] = sp10[3][0] = 0.0f;
    mat3x4Multiply(sp10, arg0, arg0);
}

void initVec4TripletFromArgs(Mat4x3 arg0, f32 arg1, f32 arg2, f32 arg3) {
    f32 zero = 0.0f;
    arg0[0][0] = arg1;
    arg0[1][1] = arg2;
    arg0[2][2] = arg3;
    arg0[2][0] = arg0[2][1] = arg0[3][2] = arg0[1][0] = arg0[1][2] = arg0[3][1] = arg0[0][1] = arg0[0][2] = arg0[3][0] = 0.0f;
}

void composeRotationMatrixSlot0(Mat4x3 arg0, f32 arg1) {
    Mat4x3 sp10;
    f32 temp_fs0;
    f32 temp_fv0;

    temp_fs0 = sinf(DEGREE_TO_RADIAN_F(arg1));
    temp_fv0 = cosf(DEGREE_TO_RADIAN_F(arg1));
    sp10[2][1] = temp_fs0;
    sp10[1][1] = temp_fv0;
    sp10[2][2] = temp_fv0;
    sp10[1][2] = -temp_fs0;
    sp10[1][0] = sp10[2][0] = sp10[3][1] = sp10[3][2] = sp10[0][1] = sp10[0][2] = sp10[3][0] = 0.0f;
    sp10[0][0] = 1.0f;
    mat3x4Multiply(sp10, arg0, arg0);
}

void buildRotationMatrixSlot0(Mat4x3 arg0, f32 arg1) {
    f32 temp_fs0;
    f32 temp_fv0;

    temp_fs0 = sinf(DEGREE_TO_RADIAN_F(arg1));
    temp_fv0 = cosf(DEGREE_TO_RADIAN_F(arg1));
    arg0[2][1] = temp_fs0;
    arg0[1][1] = temp_fv0;
    arg0[2][2] = temp_fv0;
    arg0[1][2] = -temp_fs0;
    arg0[1][0] = arg0[2][0] = arg0[3][1] = arg0[3][2] = arg0[0][1] = arg0[0][2] = arg0[3][0] = 0.0f;
    arg0[0][0] = 1.0f;
}

void composeRotationMatrixSlot1(Mat4x3 arg0, f32 arg1) {
    Mat4x3 sp10;
    f32 temp_fs0;
    f32 temp_fv0;

    temp_fs0 = sinf(DEGREE_TO_RADIAN_F(arg1));
    temp_fv0 = cosf(DEGREE_TO_RADIAN_F(arg1));
    sp10[0][2] = temp_fs0;
    sp10[0][0] = temp_fv0;
    sp10[2][2] = temp_fv0;
    sp10[2][0] = -temp_fs0;
    sp10[1][2] = sp10[2][1] = sp10[3][1] = sp10[3][2] = sp10[0][1] = sp10[1][0] = sp10[3][0] = 0.0f;
    sp10[1][1] = 1.0f;
    mat3x4Multiply(sp10, arg0, arg0);
}

void buildRotationMatrixSlot1(Mat4x3 arg0, f32 arg1) {
    f32 temp_fs0;
    f32 temp_fv0;

    temp_fs0 = sinf(DEGREE_TO_RADIAN_F(arg1));
    temp_fv0 = cosf(DEGREE_TO_RADIAN_F(arg1));
    arg0[0][2] = temp_fs0;
    arg0[0][0] = temp_fv0;
    arg0[2][2] = temp_fv0;
    arg0[2][0] = -temp_fs0;
    arg0[1][2] = arg0[2][1] = arg0[3][1] = arg0[3][2] = arg0[0][1] = arg0[1][0] = arg0[3][0] = 0.0f;
    arg0[1][1] = 1.0f;
}

void composeRotationMatrixSlot2(Mat4x3 arg0, f32 arg1) {
    Mat4x3 sp10;
    f32 temp_fs0;
    f32 temp_fv0;

    temp_fs0 = sinf(DEGREE_TO_RADIAN_F(arg1));
    temp_fv0 = cosf(DEGREE_TO_RADIAN_F(arg1));
    sp10[1][0] = temp_fs0;
    sp10[0][0] = temp_fv0;
    sp10[1][1] = temp_fv0;
    sp10[0][1] = -temp_fs0;
    sp10[2][0] = sp10[2][1] = sp10[3][1] = sp10[3][2] = sp10[0][2] = sp10[1][2] = sp10[3][0] = 0.0f;
    sp10[2][2] = 1.0f;
    mat3x4Multiply(sp10, arg0, arg0);
}

void buildRotationMatrixSlot2(Mat4x3 arg0, f32 arg1) {
    f32 temp_fs0;
    f32 temp_fv0;

    temp_fs0 = sinf(DEGREE_TO_RADIAN_F(arg1));
    temp_fv0 = cosf(DEGREE_TO_RADIAN_F(arg1));
    arg0[1][0] = temp_fs0;
    arg0[0][0] = temp_fv0;
    arg0[1][1] = temp_fv0;
    arg0[0][1] = -temp_fs0;
    arg0[2][0] = arg0[2][1] = arg0[3][1] = arg0[3][2] = arg0[0][2] = arg0[1][2] = arg0[3][0] = 0.0f;
    arg0[2][2] = 1.0f;
}

f32 vec3Length(Vec3f arg0) {
    return sqrtf((arg0[0] * arg0[0]) + (arg0[1] * arg0[1]) + (arg0[2] * arg0[2]));
}

INCLUDE_ASM("asm/nonmatchings/main/1D000", normalize_vector);

#if 0
// NON_MATCHING: score 7 - two FPU registers swapped (y and z); a non-volatile sqrt.s matches
f32 normalize_vector(Vec3f v) {
    f32 len;

    len = sqrtfAsm(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
    v[0] /= len;
    v[2] /= len;
    v[1] /= len;
    return len;
}
#endif

f32 vec3NormalizeInto(Vec3f dst, Vec3f src) {
    f32 len;

    len = sqrtfAsm(src[0] * src[0] + src[1] * src[1] + src[2] * src[2]);
    dst[0] = src[0] / len;
    dst[1] = src[1] / len;
    dst[2] = src[2] / len;
    return len;
}

f32 vec3Dot(Vec3f arg0, Vec3f arg1) {
    return (arg0[0] * arg1[0]) + (arg0[1] * arg1[1]) + (arg0[2] * arg1[2]);
}

f32 vec2Cross2D(Vec3f arg0, Vec3f arg1) {
    return (arg0[0] * arg1[1]) - (arg0[1] * arg1[0]);
}

void quatFromCardinalAxis(Vec4f arg0, u8 arg1, f32 arg2) {
    f32 temp_fs0;

    arg0[1] = arg0[2] = arg0[3] = 0.0f;
    temp_fs0 = DEGREE_TO_RADIAN_F(arg2) / 2.0f;
    switch (arg1) {
    case 0:
        arg0[1] = 1.0f;
        break;
    case 1:
        arg0[2] = 1.0f;
        break;
    case 2:
        arg0[3] = 1.0f;
        break;
    case 3:
        arg0[1] = -1.0f;
        break;
    case 4:
        arg0[2] = -1.0f;
        break;
    case 5:
        arg0[3] = -1.0f;
        break;
    }
    arg0[0]  = cosf(temp_fs0);
    temp_fs0 = sinf(temp_fs0);
    arg0[1] *= temp_fs0;
    arg0[2] *= temp_fs0;
    arg0[3] *= temp_fs0;
}

INCLUDE_ASM("asm/nonmatchings/main/1D000", quatFromAxisAngleSafe);

#if 0
// NON_MATCHING: score 15 - sqrt.s is not a delay-slot candidate in the target (bc1tl instead), so an asm sqrt, but volatile sqrtfAsm cannot let c.eq.s move above it
void quatFromAxisAngleSafe(Vec4f q, Vec3f axis, f32 angle) {
    f32 half;
    f32 len;
    f32 sum;

    half = angle * 0.008726646f;
    sum = axis[0] * axis[0] + axis[1] * axis[1] + axis[2] * axis[2];
    /* dead store: pulls the CSE'd sqrt.s into the first block, straight into $f22 */
    len = sqrtf(sum);
    if ((half != 0.0f) & (sqrtf(sum) != 0.0f)) {
        q[0] = cosf(half);
        half = sinf(half) / sqrtf(sum);
        q[1] = axis[0] * half;
        q[2] = axis[1] * half;
        q[3] = axis[2] * half;
    } else {
        q[3] = 0.0f;
        q[2] = 0.0f;
        q[1] = 0.0f;
        q[0] = 1.0f;
    }
}
#endif

void quatFromAxisAngle(Vec4f arg0, Vec3f arg1, f32 arg2) {
    f32 temp_fs0;
    f32 temp_fv0;

    arg0[0]  = cosf(DEGREE_TO_RADIAN_F(arg2) / 2.0f);
    temp_fv0 = sinf(DEGREE_TO_RADIAN_F(arg2) / 2.0f);
    arg0[1] = arg1[0] * temp_fv0;
    arg0[2] = arg1[1] * temp_fv0;
    arg0[3] = arg1[2] * temp_fv0;
}

void quatMultiply(Vec4f arg0, Vec4f arg1, Vec4f arg2) {
    Vec3f sp10;

    arg2[0] = (arg0[0] * arg1[0]) - ((arg0[1] * arg1[1]) + (arg0[2] * arg1[2]) + (arg0[3] * arg1[3]));
    vec3Cross(sp10, &arg0[1], &arg1[1]);
    arg2[1] = (arg0[0] * arg1[1]) + (arg1[0] * arg0[1]) + sp10[0];
    arg2[2] = (arg0[0] * arg1[2]) + (arg1[0] * arg0[2]) + sp10[1];
    arg2[3] = (arg0[0] * arg1[3]) + (arg1[0] * arg0[3]) + sp10[2];
}

void rotateVec3ByQuat(Vec4f arg0, Vec3f arg1, Vec3f arg2) {
    Vec4f temp;

    temp[0] = -((arg0[1] * arg1[0]) + (arg0[2] * arg1[1]) + (arg0[3] * arg1[2]));
    temp[1] =   (arg0[0] * arg1[0]) + (arg0[2] * arg1[2]) - (arg0[3] * arg1[1]);
    temp[2] =   (arg0[0] * arg1[1]) + (arg0[3] * arg1[0]) - (arg0[1] * arg1[2]);
    temp[3] =   (arg0[0] * arg1[2]) + (arg0[1] * arg1[1]) - (arg0[2] * arg1[0]);
    arg2[0] =   (arg0[0] * temp[1]) - (temp[0] * arg0[1]) + (temp[3] * arg0[2]) - (temp[2] * arg0[3]);
    arg2[1] =   (arg0[0] * temp[2]) - (temp[0] * arg0[2]) + (temp[1] * arg0[3]) - (temp[3] * arg0[1]);
    arg2[2] =   (arg0[0] * temp[3]) - (temp[0] * arg0[3]) + (temp[2] * arg0[1]) - (temp[1] * arg0[2]);
}

void quatToRotationMatrix(Vec4f arg0, Mat4x3 arg1) {
    f32 temp_fa0;
    f32 temp_fa0_2;
    f32 temp_fs0;
    f32 temp_fs1;
    f32 temp_fs4;
    f32 temp_ft0;
    f32 temp_ft0_2;
    f32 temp_ft1;
    f32 temp_ft1_2;
    f32 temp_ft2;
    f32 temp_ft2_2;
    f32 temp_ft3;
    f32 temp_ft3_2;
    f32 temp_ft4;
    f32 temp_fv0;
    f32 temp_fv1;
    f32 temp_fv1_2;

    temp_ft3 = arg0[1];
    temp_fa0 = arg0[2];
    temp_ft2 = arg0[3];
    temp_ft1 = arg0[0];
    temp_fv1 = 2.0f / ((temp_ft3 * temp_ft3) + (temp_fa0 * temp_fa0) + (temp_ft2 * temp_ft2) + (temp_ft1 * temp_ft1));
    temp_fs0 = temp_ft3 * temp_fv1;
    temp_ft0 = temp_fa0 * temp_fv1;
    temp_fv1_2 = temp_ft2 * temp_fv1;
    temp_fs1 = temp_ft1 * temp_ft0;
    temp_fv0 = temp_ft1 * temp_fv1_2;
    temp_fs4 = temp_fa0 * temp_ft0;
    temp_ft2_2 = temp_ft2 * temp_fv1_2;
    temp_ft0_2 = temp_ft3 * temp_ft0;
    temp_ft4 = temp_ft3 * temp_fv1_2;
    temp_ft3_2 = temp_ft3 * temp_fs0;
    temp_ft1_2 = temp_ft1 * temp_fs0;
    temp_fa0_2 = temp_fa0 * temp_fv1_2;
    arg1[0][0] = 1.0f - (temp_fs4 + temp_ft2_2);
    arg1[1][0] = temp_ft0_2 + temp_fv0;
    arg1[2][0] = temp_ft4 - temp_fs1;
    arg1[0][1] = temp_ft0_2 - temp_fv0;
    arg1[1][1] = 1.0f - (temp_ft3_2 + temp_ft2_2);
    arg1[2][1] = temp_fa0_2 + temp_ft1_2;
    arg1[0][2] = temp_ft4 + temp_fs1;
    arg1[1][2] = temp_fa0_2 - temp_ft1_2;
    arg1[2][2] = 1.0f - (temp_ft3_2 + temp_fs4);
    arg1[3][0] = (arg1[3][1] = (arg1[3][2] = 0.0f));
}

INCLUDE_ASM("asm/nonmatchings/main/1D000", convertMat3x4ToQuat);

#if 0
// NON_MATCHING: score 2 - addu pair (&rj[k], &q[i]) after the second sqrt.s swapped; volatile sqrtfAsm is a barrier, a non-volatile asm sqrt matches
void convertMat3x4ToQuat(Mat4x3 arg0, Vec4f arg1) {
    extern u8 D_main_80037840[];
    f32 tr;
    f32 a;
    f32 b;
    f32 c;
    f32 s;
    f32 half;
    u8 i;
    s32 nv;
    u8 j;
    u8 k;
    f32 *q;
    f32 *ri;
    f32 *rj;
    f32 *rk;

    a = arg0[0][0];
    b = arg0[1][1];
    c = arg0[2][2];
    tr = a + b + c;
    if (tr > 0.0f) {
        f32 h = 0.5f;
        s = sqrtfAsm(tr + 1.0f);
        arg1[0] = s * h;
        s = h / s;
        arg1[1] = (arg0[2][1] - arg0[1][2]) * s;
        arg1[2] = (arg0[0][2] - arg0[2][0]) * s;
        arg1[3] = (arg0[1][0] - arg0[0][1]) * s;
        return;
    }
    i = 0;
    q = arg1 + 1;
    if (a < b) {
        i = 1;
    }
    {
        s32 rr = i * 12 + (s32)arg0;
        if (*(f32 *)(i * 4 + rr) < c) {
            i = 2;
        }
    }
    j = D_main_80037840[i];
    nv = j * 12;
    k = D_main_80037840[j];
    ri = (f32 *)(i * 12 + (s32)arg0);
    rj = (f32 *)(nv + (s32)arg0);
    half = 0.5f;
    s = sqrtfAsm((ri[i] - (rj[j] + (rk = (f32 *)(k * 12 + (s32)arg0))[k])) + 1.0f);
    q[i] = s * half;
    s = half / s;
    arg1[0] = (rk[j] - rj[k]) * s;
    q[j] = (rj[i] + ri[j]) * s;
    q[k] = (arg0[k][i] + ri[k]) * s;
}
#endif

void slerpQuaternions(Vec4f arg0, Vec4f arg1, f32 arg2, Vec4f arg3) {
    f32 temp_ft3;
    f64 temp_fs0;
    f64 temp_fs0_2;
    f64 temp_fs1;
    f64 var_fa0;
    f64 var_fs2;

    temp_ft3 = arg0[2];
    temp_fs0 = (arg0[1] * arg1[1]) + (temp_ft3 * arg1[2]) + (arg0[3] * arg1[3]) + (arg0[0] * arg1[0]);
    if ((temp_fs0 + 1.0) > 1e-5f) {
        if ((1.0 - temp_fs0) > 1e-5f) {
            f64 angleA;
            temp_fs1 = M_HALF_PI_F - sinfApprox(temp_fs0);
            angleA = (1.0f - arg2) * temp_fs1;
            temp_fs0_2 = sqrtfAsm(1.0f - (f32) (temp_fs0 * temp_fs0));
            var_fs2 = sinf(angleA) / temp_fs0_2;
            var_fa0 = sinf(arg2 * temp_fs1) / temp_fs0_2;
        } else {
            var_fa0 = arg2;
            var_fs2 = 1.0f - arg2;
        }
        arg3[1] = (f32) ((var_fs2 * (f64) arg0[1]) + (var_fa0 * (f64) arg1[1]));
        arg3[2] = (f32) ((var_fs2 * (f64) arg0[2]) + (var_fa0 * (f64) arg1[2]));
        arg3[3] = (f32) ((var_fs2 * (f64) arg0[3]) + (var_fa0 * (f64) arg1[3]));
        arg3[0] = (f32) ((var_fs2 * (f64) arg0[0]) + (var_fa0 * (f64) arg1[0]));
    } else {
        arg3[1] = (f32) -temp_ft3;
        arg3[2] = (f32) arg0[1];
        arg3[3] = (f32) -arg0[0];
        arg3[0] = (f32) arg0[3];
        var_fs2 = (f64) sinf((1.0f - arg2) * M_HALF_PI_F);
        var_fa0 = (f64) sinf(arg2 * M_HALF_PI_F);
        arg3[1] = (f32) ((var_fs2 * (f64) arg0[1]) + (var_fa0 * (f64) arg3[1]));
        arg3[2] = (f32) ((var_fs2 * (f64) arg0[2]) + (var_fa0 * (f64) arg3[2]));
        arg3[3] = (f32) ((var_fs2 * (f64) arg0[3]) + (var_fa0 * (f64) arg3[3]));
    }
}

void composeQuatToMat3x4(Mat4x3 arg0, Vec4f arg1) {
    Mat4x3 sp10;
    f32 temp_fa1;
    f32 temp_fs0;
    f32 temp_fs1;
    f32 temp_fs4;
    f32 temp_ft0;
    f32 temp_ft0_2;
    f32 temp_ft1;
    f32 temp_ft1_2;
    f32 temp_ft2;
    f32 temp_ft2_2;
    f32 temp_ft3;
    f32 temp_ft3_2;
    f32 temp_ft5;
    f32 temp_fv0;
    f32 temp_fv0_2;
    f32 temp_fv1;
    f32 temp_fv1_2;

    temp_ft2 = arg1[1];
    temp_ft3 = arg1[2];
    temp_ft1 = arg1[3];
    temp_ft0 = arg1[0];
    temp_fv1 = 2.0f / ((temp_ft2 * temp_ft2) + (temp_ft3 * temp_ft3) + (temp_ft1 * temp_ft1) + (temp_ft0 * temp_ft0));
    temp_fs0 = temp_ft2 * temp_fv1;
    temp_fv0 = temp_ft3 * temp_fv1;
    temp_fv1_2 = temp_ft1 * temp_fv1;
    temp_fs1 = temp_ft0 * temp_fv0;
    temp_ft5 = temp_ft0 * temp_fv1_2;
    temp_fs4 = temp_ft3 * temp_fv0;
    temp_ft1_2 = temp_ft1 * temp_fv1_2;
    temp_fv0_2 = temp_ft2 * temp_fv0;
    temp_fa1 = temp_ft2 * temp_fv1_2;
    temp_ft2_2 = temp_ft2 * temp_fs0;
    temp_ft0_2 = temp_ft0 * temp_fs0;
    temp_ft3_2 = temp_ft3 * temp_fv1_2;
    sp10[3][2] = 0.0f;
    sp10[3][1] = 0.0f;
    sp10[3][0] = 0.0f;
    sp10[0][0] = 1.0f - (temp_fs4 + temp_ft1_2);
    sp10[1][0] = temp_fv0_2 + temp_ft5;
    sp10[2][0] = temp_fa1 - temp_fs1;
    sp10[0][1] = temp_fv0_2 - temp_ft5;
    sp10[1][1] = 1.0f - (temp_ft2_2 + temp_ft1_2);
    sp10[2][1] = temp_ft3_2 + temp_ft0_2;
    sp10[0][2] = temp_fa1 + temp_fs1;
    sp10[1][2] = temp_ft3_2 - temp_ft0_2;
    sp10[2][2] = 1.0f - (temp_ft2_2 + temp_fs4);
    mat3x4Multiply((f32 (*)[3]) &sp10, arg0, arg0);
}

typedef struct {
    u8 pad0[0x10];
    s32 unk10;
    s32 unk14;
    u8 pad18[8];
    f32 unk20;
    f32 unk24;
    f32 unk28;
    Mat4x3 unk2C;
} NpcViewParams;

extern f32 D_main_80037844;
extern f32 D_main_80037848;
extern Vec3f D_main_8003784C;
extern u32 D_main_bss_8011A838;
extern f32 D_main_bss_8011A840;
extern u32 D_main_bss_8011A844;

#define COT_SCALE()                                    \
    {                                                  \
        f32 *cache = &D_main_80037844;                 \
        if (npc->unk20 == *cache) {                    \
            s = D_main_80037848 / p[2];                \
        } else {                                       \
            *cache = npc->unk20;                       \
            s = npc->unk20 * 0.008726646f;             \
            D_main_80037848 = cosf(s) / sinf(s);       \
            s = D_main_80037848 / p[2];                \
        }                                              \
    }

INCLUDE_ASM("asm/nonmatchings/main/1D000", transformVec3ToNpcLocalWithScale);

#if 0
// NON_MATCHING: score 54 - branch A a/b regs swapped ($f0/$f2, 2 nops), branch B x mul/ratio div scheduling; to enable, delete INCLUDE_RODATA D_main_80000984 and add const u32 rodata_pad_1D000[] = {0x3A20496C, 0x6C656761} at the end
u8 transformVec3ToNpcLocalWithScale(void *arg0, void *arg1, void *arg2, f32 r, f32 *arg4) {
#define npc ((NpcViewParams *)arg0)
    Vec3f p;
    Vec3f v;
    f32 s;
    f32 aspect;
    f32 x;
    f32 y;
    f32 b;
    f32 a;
    f32 c;
    f32 d;

    arg1 = (arg1 == NULL) ? (void *)npc->unk2C : arg1;
    transformVec3ByMat34(arg1, arg2, p);
    if (arg4 != NULL) {
        *arg4 = p[2];
    }
    if (r != 0.0f) {
        rotateVec3ByMat3x3(arg1, D_main_8003784C, v);
        r *= sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
        if (p[0] - r < -125.0f) {
            return 0;
        }
        if (p[1] - r < -125.0f) {
            return 0;
        }
        if (p[2] - r < -125.0f) {
            return 0;
        }
        if (p[0] + r > 125.0f) {
            return 0;
        }
        if (p[1] + r > 125.0f) {
            return 0;
        }
        if (p[2] + r > 125.0f) {
            return 0;
        }
        if (!(p[2] + r > 0.0f)) {
            return 0;
        }
        if (p[2] < npc->unk24) {
            p[2] = npc->unk24;
        }
        if (!(p[2] - r < npc->unk28)) {
            return 0;
        }
        COT_SCALE();
        r *= s;
        x = p[0] * s;
        y = p[1] * s;
        a = ((f32)npc->unk10 / (f32)npc->unk14) * ((f32)D_main_bss_8011A844 / (f32)D_main_bss_8011A838) *
            D_main_bss_8011A840;
        d = -1.0f;
        c = 1.0f;
        d -= y;
        c -= y;
        b = -a - x;
        a -= x;
        if (a < 0.0f) {
            if (c < 0.0f) {
                return a * a + c * c < r * r;
            }
            if (d > 0.0f) {
                return a * a + d * d < r * r;
            }
            return fabs(a) < r;
        }
        if (b > 0.0f) {
            if (c < 0.0f) {
                return b * b + c * c < r * r;
            }
            if (d > 0.0f) {
                return b * b + d * d < r * r;
            }
            return b < r;
        }
        if (c < 0.0f) {
            return fabs(c) < r;
        }
        if (d > 0.0f) {
            return d < r;
        }
        return 1;
    }
    if (p[0] < -125.0f) {
        return 0;
    }
    if (p[1] < -125.0f) {
        return 0;
    }
    if (p[2] < -125.0f) {
        return 0;
    }
    if (p[0] > 125.0f) {
        return 0;
    }
    if (p[1] > 125.0f) {
        return 0;
    }
    if (p[2] > 125.0f) {
        return 0;
    }
    if (!(p[2] > 0.0f)) {
        return 0;
    }
    if (!(p[2] < npc->unk28)) {
        return 0;
    }
    COT_SCALE();
    x = p[0];
    aspect = ((f32)npc->unk10 / (f32)npc->unk14) * ((f32)D_main_bss_8011A844 / (f32)D_main_bss_8011A838) *
             D_main_bss_8011A840;
    x *= s;
    a = x / aspect;
    y = p[1] * s;
    if ((a > -1.0f) & (a < 1.0f)) {
        return (y > -1.0f) & (y < 1.0f);
    }
    return 0;
#undef npc
}
#endif

f32 floatModulo(f32 arg0, f32 arg1) {
    f32 temp_fv0;

    temp_fv0 = arg0 / arg1;
    return (temp_fv0 - (s32) temp_fv0) * arg1;
}

INCLUDE_RODATA("asm/nonmatchings/main/1D000", D_main_80000984);
