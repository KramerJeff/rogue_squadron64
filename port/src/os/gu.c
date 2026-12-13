#include "PR/ultratypes.h"
#include "PR/gbi.h"
#include "PR/gu.h"
#include <math.h>

static void to_fixed(float mf[4][4], Mtx *m) {
    long *w = &m->m[0][0];
    int i, j;
    for (i = 0; i < 4; i++) {
        for (j = 0; j < 2; j++) {
            u32 e1 = (u32)(s32)(mf[i][j * 2] * 65536.0f);
            u32 e2 = (u32)(s32)(mf[i][j * 2 + 1] * 65536.0f);
            w[i * 2 + j] = (s32)((e1 & 0xFFFF0000u) | (e2 >> 16));
            w[8 + i * 2 + j] = (s32)((e1 << 16) | (e2 & 0xFFFFu));
        }
    }
}

static void to_float(Mtx *m, float mf[4][4]) {
    long *w = &m->m[0][0];
    int i, j;
    for (i = 0; i < 4; i++) {
        for (j = 0; j < 2; j++) {
            u32 hi = (u32)w[i * 2 + j];
            u32 lo = (u32)w[8 + i * 2 + j];
            mf[i][j * 2] = (s32)((hi & 0xFFFF0000u) | (lo >> 16)) / 65536.0f;
            mf[i][j * 2 + 1] = (s32)((hi << 16) | (lo & 0xFFFFu)) / 65536.0f;
        }
    }
}

static void identity(float mf[4][4]) {
    int i, j;
    for (i = 0; i < 4; i++) {
        for (j = 0; j < 4; j++) {
            mf[i][j] = i == j ? 1.0f : 0.0f;
        }
    }
}

void guScale(Mtx *m, float x, float y, float z) {
    float mf[4][4];
    identity(mf);
    mf[0][0] = x;
    mf[1][1] = y;
    mf[2][2] = z;
    to_fixed(mf, m);
}

void guMtxCatL(Mtx *m, Mtx *n, Mtx *res) {
    float a[4][4], b[4][4], r[4][4];
    int i, j, k;
    to_float(m, a);
    to_float(n, b);
    for (i = 0; i < 4; i++) {
        for (j = 0; j < 4; j++) {
            r[i][j] = 0.0f;
            for (k = 0; k < 4; k++) {
                r[i][j] += a[i][k] * b[k][j];
            }
        }
    }
    to_fixed(r, res);
}

void guPerspective(Mtx *m, u16 *perspNorm, float fovy, float aspect, float near, float far, float scale) {
    float mf[4][4];
    float half = fovy * 3.14159265358979f / 360.0f;
    float cot = cosf(half) / sinf(half);
    int i, j;
    identity(mf);
    mf[0][0] = cot / aspect;
    mf[1][1] = cot;
    mf[2][2] = (near + far) / (near - far);
    mf[2][3] = -1.0f;
    mf[3][2] = 2.0f * near * far / (near - far);
    mf[3][3] = 0.0f;
    for (i = 0; i < 4; i++) {
        for (j = 0; j < 4; j++) {
            mf[i][j] *= scale;
        }
    }
    if (perspNorm != NULL) {
        if (near + far <= 2.0f) {
            *perspNorm = 65535;
        } else {
            *perspNorm = (u16)(131072.0f / (near + far));
            if (*perspNorm == 0) {
                *perspNorm = 1;
            }
        }
    }
    to_fixed(mf, m);
}
