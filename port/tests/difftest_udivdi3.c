#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "recomp_runtime.h"
#include "recomp_funcs.h"

uint64_t __udivdi3(uint64_t a, uint64_t b);

static uint64_t state = 0x9E3779B97F4A7C15ull;

static uint64_t next64(void) {
    state ^= state << 13;
    state ^= state >> 7;
    state ^= state << 17;
    return state;
}

static uint64_t pick(int i, int which) {
    uint64_t r = next64();
    switch ((i + which * 3) % 7) {
        case 0:
            return r & 0xFFFFFFFFull;
        case 1:
            return r;
        case 2:
            return r >> (r & 63);
        case 3:
            return 1ull << (r & 63);
        case 4:
            return which ? 1 : UINT64_MAX;
        case 5:
            return (r & 0xFFFF) + 1;
        default:
            return r | 0x8000000000000000ull;
    }
}

static gpr sext(uint32_t w) {
    return (gpr)(int64_t)(int32_t)w;
}

static uint64_t original(uint64_t a, uint64_t b) {
    recomp_context ctx;
    rs64_recomp_init(&ctx);
    ctx.r4 = sext((uint32_t)(a >> 32));
    ctx.r5 = sext((uint32_t)a);
    ctx.r6 = sext((uint32_t)(b >> 32));
    ctx.r7 = sext((uint32_t)b);
    recomp___udivdi3(rs64_recomp_rdram, &ctx);
    return ((uint64_t)(uint32_t)ctx.r2 << 32) | (uint32_t)ctx.r3;
}

static int same(uint64_t a, uint64_t b, int *bad) {
    uint64_t want = original(a, b);
    uint64_t got = __udivdi3(a, b);
    if (want != got) {
        if (*bad < 5) {
            fprintf(stderr, "__udivdi3(%016llX, %016llX): original %016llX, native %016llX\n", (unsigned long long)a,
                    (unsigned long long)b, (unsigned long long)want, (unsigned long long)got);
        }
        (*bad)++;
    }
    return 1;
}

int main(void) {
    int checks = 0;
    int bad = 0;
    int i;
    for (i = 0; i < 200000; i++) {
        uint64_t a = pick(i, 0);
        uint64_t b = pick(i, 1);
        if (b == 0) {
            b = 1;
        }
        if (i % 11 == 0 && a > b) {
            uint64_t t = a;
            a = b;
            b = t;
        }
        checks += same(a, b, &bad);
    }
    for (i = 0; i < 20000; i++) {
        uint32_t elapsed = (uint32_t)next64();
        if (i % 4 == 0) {
            elapsed &= 0xFFFFF;
        }
        uint64_t nanos = __udivdi3((uint64_t)elapsed * 1000000000ull, 62500000ull);
        checks += same((uint64_t)elapsed * 1000000000ull, 62500000ull, &bad);
        checks += same(nanos, 1000, &bad);
    }
    if (bad != 0) {
        fprintf(stderr, "FAIL __udivdi3: %d of %d differ from the original\n", bad, checks);
        return 1;
    }
    if (__udivdi3(12345, 0) != UINT64_MAX || __udivdi3(0, 0) != UINT64_MAX) {
        fprintf(stderr, "FAIL __udivdi3 by zero does not give all ones\n");
        return 1;
    }
    printf("difftest_udivdi3: ok (%d checks)\n", checks);
    return 0;
}
