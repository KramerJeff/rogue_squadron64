#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "recomp_runtime.h"
#include "recomp_funcs.h"
#include "../src/audio/musyx_cpu_mix.h"

u16 D_main_800A1790[256];
s32 D_main_800A1990[1424];

#define SRC_BASE 0x80200000u
#define DST_BASE 0x80201000u

static int failures;
static int checks;

static void check_decode(void) {
    u8 src[16];
    s16 dst[26];
    recomp_context ctx;
    int i;
    for (i = 0; i < 16; i++) {
        src[i] = (u8)rand();
        rs64_recomp_store8(SRC_BASE + i, src[i]);
    }
    src[2] = (u8)(rand() % 0x59);
    rs64_recomp_store8(SRC_BASE + 2, src[2]);
    rs64_recomp_init(&ctx);
    ctx.r4 = rs64_recomp_addr(SRC_BASE);
    ctx.r5 = rs64_recomp_addr(DST_BASE);
    recomp_decodeAdpcmSampleBlock(rs64_recomp_rdram, &ctx);
    decodeAdpcmSampleBlock(src, dst);
    checks++;
    for (i = 0; i < 26; i++) {
        u16 want = rs64_recomp_load16(DST_BASE + i * 2);
        if (want != (u16)dst[i]) {
            if (failures < 10) {
                fprintf(stderr, "FAIL decodeAdpcmSampleBlock sample %d: original 0x%04X, C 0x%04X\n", i, want, (u16)dst[i]);
            }
            failures++;
            return;
        }
    }
}

static void check_expand(void) {
    u8 src[64];
    u16 dst[64 + 4];
    u32 n = (u32)(rand() % 64);
    recomp_context ctx;
    u32 i;
    for (i = 0; i < sizeof(src); i++) {
        src[i] = (u8)rand();
        rs64_recomp_store8(SRC_BASE + i, src[i]);
    }
    for (i = 0; i < 68; i++) {
        dst[i] = 0xA5A5;
        rs64_recomp_store16(DST_BASE + i * 2, 0xA5A5);
    }
    rs64_recomp_init(&ctx);
    ctx.r4 = rs64_recomp_addr(SRC_BASE);
    ctx.r5 = rs64_recomp_addr(DST_BASE);
    ctx.r6 = n;
    recomp_expandBytesToPcm16ViaTable(rs64_recomp_rdram, &ctx);
    expandBytesToPcm16ViaTable(src, dst, n);
    checks++;
    for (i = 0; i < 68; i++) {
        u16 want = rs64_recomp_load16(DST_BASE + i * 2);
        if (want != dst[i]) {
            if (failures < 10) {
                fprintf(stderr, "FAIL expandBytesToPcm16ViaTable n %u index %u: original 0x%04X, C 0x%04X\n", n, i,
                        want, dst[i]);
            }
            failures++;
            return;
        }
    }
}

int main(void) {
    int i;
    if (rs64_recomp_rom_words(0x800A1790u, sizeof(D_main_800A1790), D_main_800A1790) != 0 ||
        rs64_recomp_rom_words(0x800A1990u, sizeof(D_main_800A1990), D_main_800A1990) != 0) {
        fprintf(stderr, "SKIP: cannot read the matching ROM\n");
        return 77;
    }
    for (i = 0; i < 256; i += 2) {
        u16 t = D_main_800A1790[i];
        D_main_800A1790[i] = D_main_800A1790[i + 1];
        D_main_800A1790[i + 1] = t;
    }
    srand(0x5EED);
    for (i = 0; i < 20000; i++) {
        check_decode();
        check_expand();
    }
    printf("%d checks, %d failures\n", checks, failures);
    return failures != 0;
}
