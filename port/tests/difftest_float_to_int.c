#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "recomp_runtime.h"
#include "recomp_funcs.h"

typedef float f32;
typedef int s32;

s32 floatToInt(f32 x);

static unsigned bits_of(f32 f) {
    unsigned b;
    memcpy(&b, &f, 4);
    return b;
}

static f32 from_bits(unsigned b) {
    f32 f;
    memcpy(&f, &b, 4);
    return f;
}

static f32 pick(int i) {
    f32 r = (f32)rand() / (f32)RAND_MAX;
    switch (i % 5) {
        case 0:
            return (r - 0.5f) * 4.0f;
        case 1:
            return (r - 0.5f) * 200.0f;
        case 2:
            return (r - 0.5f) * 1.0e6f;
        case 3:
            return (r - 0.5f) * 4.0e9f;
        default:
            return from_bits(((unsigned)rand() * 2654435761u) & 0xCEFFFFFFu);
    }
}

static int in_range(f32 x) {
    return x == x && x < 2147483648.0f && x >= -2147483648.0f;
}

static int out_of_range(void) {
    static const unsigned odd[] = { 0x7FC00000u, 0xFFC00000u, 0x7F800001u, 0x7F800000u, 0xFF800000u,
                                    0x4F000000u, 0x7F7FFFFFu, 0xCF000001u, 0xFF7FFFFFu };
    int bad = 0;
    unsigned i;
    for (i = 0; i < sizeof(odd) / sizeof(odd[0]); i++) {
        s32 got = floatToInt(from_bits(odd[i]));
        if (got != 0x7FFFFFFF) {
            fprintf(stderr, "floatToInt(%08X) = %08X, want 7FFFFFFF\n", odd[i], (unsigned)got);
            bad++;
        }
    }
    return bad;
}

static int compare(int *checks) {
    static const unsigned special[] = { 0x00000000u, 0x80000000u, 0x3F000000u, 0xBF000000u, 0x3F7FBE77u,
                                        0xBF7FBE77u, 0x3FC00000u, 0xBFC00000u, 0x4EFFFFFFu, 0xCF000000u,
                                        0x3F7FFFFFu, 0xBF7FFFFFu, 0x00000001u, 0x80000001u };
    int n = (int)(sizeof(special) / sizeof(special[0]));
    int bad = 0;
    int i;
    for (i = 0; i < 200000 + n; i++) {
        recomp_context ctx;
        f32 x = i < n ? from_bits(special[i]) : pick(i);
        s32 want, got;
        if (!in_range(x)) {
            continue;
        }
        got = floatToInt(x);
        rs64_recomp_init(&ctx);
        ctx.f12.fl = x;
        recomp_floatToInt(rs64_recomp_rdram, &ctx);
        want = (s32)ctx.r2;
        (*checks)++;
        if (want != got) {
            if (bad < 5) {
                fprintf(stderr, "floatToInt(%08X): original %08X, native %08X\n", bits_of(x), (unsigned)want, (unsigned)got);
            }
            bad++;
        }
    }
    return bad;
}

int main(void) {
    int checks = 0;
    int odd, bad;
    srand(2718);
    odd = out_of_range();
    bad = compare(&checks);
    if (odd != 0 || bad != 0) {
        fprintf(stderr, "FAIL floatToInt: %d out-of-range results wrong, %d of %d differ from the original\n", odd, bad, checks);
        return 1;
    }
    printf("difftest_float_to_int: ok (%d checks)\n", checks);
    return 0;
}
