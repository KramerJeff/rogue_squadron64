#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "recomp_runtime.h"
#include "recomp_funcs.h"

#define LIBM_DATA_VRAM 0x8003A0D0u
#define LIBM_DATA_SIZE 0x1B0u

float sinf(float x);
float cosf(float x);

static unsigned bits_of(float f) {
    unsigned b;
    memcpy(&b, &f, 4);
    return b;
}

static float from_bits(unsigned b) {
    float f;
    memcpy(&f, &b, 4);
    return f;
}

static float pick(int i) {
    float r = (float)rand() / (float)RAND_MAX;
    switch (i % 6) {
        case 0:
            return (r - 0.5f) * 12.566371f;
        case 1:
            return (r - 0.5f) * 400.0f;
        case 2:
            return (r - 0.5f) * 0.01f;
        case 3:
            return (r - 0.5f) * 1.0e6f;
        case 4:
            return (r - 0.5f) * 6.0e8f;
        default:
            return from_bits((unsigned)rand() * 2654435761u);
    }
}

static int run(int which, int *checks) {
    static const unsigned special[] = { 0x00000000u, 0x80000000u, 0x7F800000u, 0xFF800000u, 0x7FC00000u,
                                        0x4D800000u, 0x4D7FFFFFu, 0x39800000u, 0x397FFFFFu, 0x3FC00000u, 0x3FBFFFFFu };
    int bad = 0;
    int i;
    for (i = 0; i < 200000 + (int)(sizeof(special) / sizeof(special[0])); i++) {
        recomp_context ctx;
        float x = i < (int)(sizeof(special) / sizeof(special[0])) ? from_bits(special[i]) : pick(i);
        float want;
        float got = which ? cosf(x) : sinf(x);
        rs64_recomp_init(&ctx);
        ctx.f12.fl = x;
        if (which) {
            recomp___cosf(rs64_recomp_rdram, &ctx);
        } else {
            recomp___sinf(rs64_recomp_rdram, &ctx);
        }
        want = ctx.f0.fl;
        (*checks)++;
        if (bits_of(want) != bits_of(got)) {
            if (bad < 5) {
                fprintf(stderr, "%s(%08X): original %08X, native %08X\n", which ? "cosf" : "sinf", bits_of(x), bits_of(want),
                        bits_of(got));
            }
            bad++;
        }
    }
    return bad;
}

int main(void) {
    unsigned char data[LIBM_DATA_SIZE];
    int checks = 0;
    int bad_sin;
    int bad_cos;
    srand(4321);
    if (rs64_recomp_rom_words(LIBM_DATA_VRAM, LIBM_DATA_SIZE, data) != 0) {
        printf("SKIP: cannot read %s\n", RS64_TYLER_ROM);
        return 77;
    }
    bad_sin = run(0, &checks);
    bad_cos = run(1, &checks);
    if (bad_sin != 0 || bad_cos != 0) {
        fprintf(stderr, "FAIL sinf differs from libultra's %d times, cosf %d times, of %d\n", bad_sin, bad_cos, checks);
        return 1;
    }
    printf("difftest_libm: ok (%d checks)\n", checks);
    return 0;
}
