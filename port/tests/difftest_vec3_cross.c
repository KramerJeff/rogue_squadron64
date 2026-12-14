#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "recomp_runtime.h"
#include "recomp_funcs.h"

typedef float f32;

void vec3Cross(f32 *out, f32 *a, f32 *b);
f32 sqrtf_recomp(f32 x);

static int check_sqrt(void) {
    int bad = 0;
    int i;
    for (i = 0; i < 100000; i++) {
        recomp_context ctx;
        f32 x = i < 50000 ? (f32)rand() / 3.0f : (f32)(rand() % 1000) / 1024.0f;
        f32 want, got = sqrtf_recomp(x);
        rs64_recomp_init(&ctx);
        ctx.f12.fl = x;
        recomp_sqrtf_recomp(rs64_recomp_rdram, &ctx);
        want = ctx.f0.fl;
        if (memcmp(&want, &got, 4) != 0) {
            bad++;
        }
    }
    return bad;
}

static float rnd(void) {
    return (float)(rand() % 20001 - 10000) / 97.0f;
}

static int run(int swap) {
    recomp_context ctx;
    float a[3], b[3], c[3], m[3];
    int i, k, bad = 0;
    for (i = 0; i < 1000; i++) {
        for (k = 0; k < 3; k++) {
            a[k] = rnd();
            b[k] = rnd();
            rs64_recomp_storef(0x80100000u + 4 * k, a[k]);
            rs64_recomp_storef(0x80100010u + 4 * k, b[k]);
        }
        rs64_recomp_init(&ctx);
        ctx.r4 = rs64_recomp_addr(0x80100020u);
        ctx.r5 = rs64_recomp_addr(0x80100000u);
        ctx.r6 = rs64_recomp_addr(0x80100010u);
        recomp_vec3Cross(rs64_recomp_rdram, &ctx);
        if (swap) {
            vec3Cross(c, b, a);
        } else {
            vec3Cross(c, a, b);
        }
        for (k = 0; k < 3; k++) {
            m[k] = rs64_recomp_loadf(0x80100020u + 4 * k);
            if (memcmp(&m[k], &c[k], 4) != 0) {
                bad++;
            }
        }
    }
    return bad;
}

int main(void) {
    int same = run(0);
    int swapped = run(1);
    int roots = check_sqrt();
    if (roots != 0) {
        fprintf(stderr, "FAIL sqrtf_recomp differs from the original %d times\n", roots);
        return 1;
    }
    if (same != 0) {
        fprintf(stderr, "FAIL vec3Cross differs from the original in %d components\n", same);
        return 1;
    }
    if (swapped == 0) {
        fprintf(stderr, "FAIL the harness did not notice swapped arguments\n");
        return 1;
    }
    return 0;
}
