#include <stdio.h>
#include <string.h>

#include "recomp_runtime.h"

#define FR_BIT 0x04000000u

static int failures;

static void expect(int ok, const char *what) {
    if (!ok) {
        fprintf(stderr, "FAIL %s\n", what);
        failures++;
    }
}

int main(void) {
    recomp_context ctx;
    rs64_recomp_init(&ctx);

    expect(ctx.mips3_float_mode == 0, "FR starts clear");
    ctx.f_odd[(1 - 1) * 2] = 0x3F800000u;
    expect(ctx.f0.u32h == 0x3F800000u, "FR=0: mtc1 to f1 lands in the high half of f0");
    expect(ctx.f1.u32l == 0, "FR=0: mtc1 to f1 leaves the f1 slot alone");
    ctx.f_odd[(31 - 1) * 2] = 0x40000000u;
    expect(ctx.f30.u32h == 0x40000000u, "FR=0: mtc1 to f31 lands in the high half of f30");

    cop0_status_write(&ctx, rs64_recomp_addr(0x20000000u | FR_BIT));
    expect(ctx.mips3_float_mode == 1, "setting FR enables mips3 float mode");
    expect((uint32_t)cop0_status_read(&ctx) == (0x20000000u | FR_BIT), "status reads back");
    ctx.f_odd[(1 - 1) * 2] = 0x40400000u;
    expect(ctx.f1.u32l == 0x40400000u, "FR=1: mtc1 to f1 writes f1");
    expect(ctx.f1.fl == 3.0f, "FR=1: f1 reads back as a single");
    expect(ctx.f0.u32h == 0x3F800000u, "FR=1: f0's high half is untouched");
    ctx.f_odd[(29 - 1) * 2] = 0x41000000u;
    expect(ctx.f29.u32l == 0x41000000u, "FR=1: mtc1 to f29 writes f29");

    cop0_status_write(&ctx, rs64_recomp_addr(0x20000000u));
    expect(ctx.mips3_float_mode == 0, "clearing FR leaves mips3 float mode");
    expect(ctx.f_odd[(1 - 1) * 2] == 0x3F800000u, "FR=0 again: f1 reads the high half of f0");

    if (failures != 0) {
        return 1;
    }
    printf("FR bit model: all checks passed\n");
    return 0;
}
