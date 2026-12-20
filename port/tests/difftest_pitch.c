#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "recomp_runtime.h"
#include "recomp_funcs.h"
#include "../src/audio/pitch.h"

u32 D_main_800A2FD0[128];
u32 D_main_800A31D0[128];
u32 D_main_800A33D0[769];
u32 D_main_800A3FD4[769];
f32 D_main_800A4BD8[128];
f32 D_main_800A4DD8[10];
s32 synthInfoMixFrq;

static int failures;

static u32 rnd32(void) {
    return ((u32)rand() << 16) ^ (u32)rand();
}

static void load_tables(void) {
    if (rs64_recomp_rom_words(0x800A2FD0u, sizeof(D_main_800A2FD0), D_main_800A2FD0) != 0 ||
        rs64_recomp_rom_words(0x800A31D0u, sizeof(D_main_800A31D0), D_main_800A31D0) != 0 ||
        rs64_recomp_rom_words(0x800A33D0u, sizeof(D_main_800A33D0), D_main_800A33D0) != 0 ||
        rs64_recomp_rom_words(0x800A3FD4u, sizeof(D_main_800A3FD4), D_main_800A3FD4) != 0 ||
        rs64_recomp_rom_words(0x800A4BD8u, sizeof(D_main_800A4BD8), D_main_800A4BD8) != 0 ||
        rs64_recomp_rom_words(0x800A4DD8u, sizeof(D_main_800A4DD8), D_main_800A4DD8) != 0) {
        fprintf(stderr, "SKIP: cannot read the matching ROM\n");
        exit(77);
    }
}

static void set_mix_frq(s32 frq) {
    synthInfoMixFrq = frq;
    rs64_recomp_store32(0x801440C0u, (u32)frq);
}

static void report(const char *name, u32 in1, u32 in2, u32 want, u32 got) {
    if (failures < 10) {
        fprintf(stderr, "FAIL %s(0x%X, 0x%X): original 0x%X, C 0x%X\n", name, in1, in2, want, got);
    }
    failures++;
}

static u32 call1(void (*f)(uint8_t *, recomp_context *), u32 a0, u32 a1) {
    recomp_context ctx;
    rs64_recomp_init(&ctx);
    ctx.r4 = rs64_recomp_addr(a0);
    ctx.r5 = rs64_recomp_addr(a1);
    f(rs64_recomp_rdram, &ctx);
    return (u32)ctx.r2;
}

static void check_rate(u8 note, s32 info) {
    u32 want = call1(recomp_musyxComputeNotePlaybackRate, note, (u32)info);
    u32 got = (u32)musyxComputeNotePlaybackRate(note, info);
    if (want != got) {
        report("musyxComputeNotePlaybackRate", note, (u32)info, want, got);
    }
}

static void check_pair(int b, u16 bend, u16 pitch) {
    recomp_context ctx;
    u32 lo, hi, want_lo, want_hi;
    rs64_recomp_init(&ctx);
    ctx.r4 = bend;
    ctx.r5 = rs64_recomp_addr(0x80200000u);
    ctx.r6 = rs64_recomp_addr(0x80200004u);
    ctx.r7 = pitch;
    if (b) {
        recomp_computeNoteRatePairFromTableB(rs64_recomp_rdram, &ctx);
        computeNoteRatePairFromTableB(bend, &lo, &hi, pitch);
    } else {
        recomp_computeNoteRatePairFromTableA(rs64_recomp_rdram, &ctx);
        computeNoteRatePairFromTableA(bend, &lo, &hi, pitch);
    }
    want_lo = rs64_recomp_load32(0x80200000u);
    want_hi = rs64_recomp_load32(0x80200004u);
    if (want_lo != lo || want_hi != hi) {
        report(b ? "computeNoteRatePairFromTableB" : "computeNoteRatePairFromTableA", bend, pitch,
               want_lo ^ want_hi, lo ^ hi);
    }
}

static void check_pan(s32 vol, s32 pan, s32 span, s32 aux) {
    recomp_context ctx;
    const u32 sp = 0x80300000u;
    s16 l, r, s, a;
    rs64_recomp_init(&ctx);
    ctx.r29 = rs64_recomp_addr(sp);
    ctx.r4 = rs64_recomp_addr(0x80200010u);
    ctx.r5 = rs64_recomp_addr(0x80200014u);
    ctx.r6 = rs64_recomp_addr((u32)vol);
    ctx.r7 = rs64_recomp_addr((u32)pan);
    rs64_recomp_store32(sp + 0x10, (u32)span);
    rs64_recomp_store32(sp + 0x14, 0x80200018u);
    rs64_recomp_store32(sp + 0x18, (u32)aux);
    rs64_recomp_store32(sp + 0x1C, 0x8020001Cu);
    recomp_computeVoiceVolumePanCoefficients(rs64_recomp_rdram, &ctx);
    computeVoiceVolumePanCoefficients(&l, &r, vol, pan, span, &s, aux, &a);
    if (rs64_recomp_load16(0x80200010u) != (u16)l || rs64_recomp_load16(0x80200014u) != (u16)r ||
        rs64_recomp_load16(0x80200018u) != (u16)s || rs64_recomp_load16(0x8020001Cu) != (u16)a) {
        report("computeVoiceVolumePanCoefficients", (u32)vol, (u32)pan, rs64_recomp_load16(0x80200010u), (u16)l);
    }
}

static s32 rnd_level(void) {
    switch (rand() % 8) {
    case 0:
        return 0;
    case 1:
        return 0x7F0000;
    case 2:
        return 0x7F0000 + (s32)(rnd32() & 0x0FFFFFFF);
    default:
        return (s32)(rnd32() % 0x7F0000);
    }
}

static s32 rnd_pan(void) {
    switch (rand() % 8) {
    case 0:
        return 0;
    case 1:
        return 0x7FFFFF;
    case 2:
        return 0x800000;
    case 3:
        return 0x400000;
    default:
        return (s32)(rnd32() & 0x7FFFFF);
    }
}

int main(void) {
    int i, n, b;
    load_tables();
    set_mix_frq(22050);
    for (n = 0; n < 128; n++) {
        for (b = 0; b < 128; b++) {
            check_rate((u8)n, (s32)(((u32)b << 24) | 0x5622));
        }
    }
    check_rate(64, -1);
    check_rate(0, -1);
    check_rate(127, -1);
    for (i = 0; i < 10000; i++) {
        u16 x = (u16)rnd32();
        u8 k = (u8)(rnd32() % 128);
        u32 want;
        set_mix_frq(i & 1 ? 22050 : 32000 + (s32)(rnd32() % 16000));
        check_rate((u8)(rnd32() % 128), (s32)(((rnd32() % 128) << 24) | (rnd32() & 0xFFFFFF)));
        want = call1(recomp_divideByMixerBaseFrequency, x, 0);
        if (want != (u32)divideByMixerBaseFrequency(x)) {
            report("divideByMixerBaseFrequency", x, 0, want, (u32)divideByMixerBaseFrequency(x));
        }
        want = call1(recomp_scaleFixedPointByRatioA, x, 0) & 0xFFFF;
        if (want != scaleFixedPointByRatioA(x)) {
            report("scaleFixedPointByRatioA", x, 0, want, scaleFixedPointByRatioA(x));
        }
        want = call1(recomp_scaleFixedPointByRatioB, x, 0) & 0xFFFF;
        if (want != scaleFixedPointByRatioB(x)) {
            report("scaleFixedPointByRatioB", x, 0, want, scaleFixedPointByRatioB(x));
        }
        want = call1(recomp_scaleByPitchTableA, x, k) & 0xFFFF;
        if (want != scaleByPitchTableA(x, k)) {
            report("scaleByPitchTableA", x, k, want, scaleByPitchTableA(x, k));
        }
        want = call1(recomp_scaleByPitchTableB, x, k) & 0xFFFF;
        if (want != scaleByPitchTableB(x, k)) {
            report("scaleByPitchTableB", x, k, want, scaleByPitchTableB(x, k));
        }
        check_pair(0, (u16)rnd32(), (u16)rnd32());
        check_pair(1, (u16)rnd32(), (u16)rnd32());
        check_pan(rnd_level(), rnd_pan(), (s32)(rnd32() & 0x7FFFFF), rnd_level());
    }
    check_pair(0, 0x2FF, 0xFFFF);
    check_pair(1, 0x2FF, 0xFFFF);
    check_pair(0, 0xFFFF, 0xFFFF);
    check_pan(0x7F0000, 0x7FFFFF, 0x7FFFFF, 0x7F0000);
    check_pan(0, 0, 0, 0);
    if (failures != 0) {
        fprintf(stderr, "%d mismatches\n", failures);
        return 1;
    }
    return 0;
}
