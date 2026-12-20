#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "recomp_runtime.h"
#include "recomp_funcs.h"
#include "../src/audio/musyx_voice.h"

u32 D_main_800A2FD0[128];
u32 D_main_800A31D0[128];
u32 D_main_800A33D0[769];
u32 D_main_800A3FD4[769];
f32 D_main_800A4BD8[128];
f32 D_main_800A4DD8[10];
s32 synthInfoMixFrq;

#define VOICES 4
#define VOICE_BASE 0x80300000u
#define SAMPLE_BASE 0x80310000u
#define ADSR_BASE 0x80310100u

typedef struct Field {
    u32 offset;
    u32 width;
} Field;

static const Field fields[] = {
    {0x00, 1}, {0x01, 1}, {0x02, 2}, {0x04, 2}, {0x06, 2}, {0x08, 8}, {0x10, 4}, {0x14, 4},
    {0x18, 2}, {0x1A, 2}, {0x1C, 2}, {0x1E, 2}, {0x20, 2}, {0x22, 2}, {0x24, 2}, {0x26, 2},
    {0x28, 2}, {0x2A, 2}, {0x2C, 4}, {0x30, 2}, {0x32, 2}, {0x34, 4}, {0x38, 4}, {0x3C, 4},
    {0x40, 4}, {0x44, 2}, {0x46, 2}, {0x48, 2}, {0x4A, 2}, {0x4C, 4}, {0x50, 4}, {0x54, 4},
    {0x58, 2}, {0x5A, 2}, {0x5C, 4}, {0x60, 4}, {0x64, 4}, {0x68, 4}, {0x6C, 1}, {0x6D, 1},
    {0x6E, 2}, {0x70, 4}, {0x74, 4}, {0x78, 4}, {0x7C, 4}, {0x80, 4}, {0x84, 1}, {0x85, 1},
    {0x86, 2},
};

static RS64MusyxVoice voices[VOICES];
static int failures;
static int checks;

static u32 rnd32(void) {
    return ((u32)rand() << 16) ^ (u32)rand();
}

static void to_rdram(void) {
    u32 v, i;
    for (v = 0; v < VOICES; v++) {
        u8 *b = (u8 *)&voices[v];
        u32 base = VOICE_BASE + v * 0x88;
        for (i = 0; i < sizeof(fields) / sizeof(fields[0]); i++) {
            const Field *f = &fields[i];
            u64 x = 0;
            memcpy(&x, b + f->offset, f->width);
            if (f->width == 1) {
                rs64_recomp_store8(base + f->offset, (u8)x);
            } else if (f->width == 2) {
                rs64_recomp_store16(base + f->offset, (u16)x);
            } else if (f->width == 4) {
                rs64_recomp_store32(base + f->offset, (u32)x);
            } else {
                rs64_recomp_store32(base + f->offset, (u32)(x >> 32));
                rs64_recomp_store32(base + f->offset + 4, (u32)x);
            }
        }
    }
}

static void compare(const char *name, u32 a, u32 b) {
    u32 v, i;
    checks++;
    for (v = 0; v < VOICES; v++) {
        u8 *bytes = (u8 *)&voices[v];
        u32 base = VOICE_BASE + v * 0x88;
        for (i = 0; i < sizeof(fields) / sizeof(fields[0]); i++) {
            const Field *f = &fields[i];
            u64 got = 0;
            u64 want;
            memcpy(&got, bytes + f->offset, f->width);
            if (f->width == 1) {
                want = rs64_recomp_load8(base + f->offset);
            } else if (f->width == 2) {
                want = rs64_recomp_load16(base + f->offset);
            } else if (f->width == 4) {
                want = rs64_recomp_load32(base + f->offset);
            } else {
                want = ((u64)rs64_recomp_load32(base + f->offset) << 32) | rs64_recomp_load32(base + f->offset + 4);
            }
            if (want != got) {
                if (failures < 10) {
                    fprintf(stderr, "FAIL %s(0x%X, 0x%X): voice %u field 0x%02X original 0x%llX, C 0x%llX\n", name, a, b, v,
                            f->offset, (unsigned long long)want, (unsigned long long)got);
                }
                failures++;
                return;
            }
        }
    }
}

static void randomize(void) {
    u32 v;
    for (v = 0; v < VOICES; v++) {
        u32 *w = (u32 *)&voices[v];
        u32 i;
        for (i = 0; i < 0x88 / 4; i++) {
            w[i] = rnd32();
        }
        voices[v].adsrSustain = (f32)(rnd32() % 100000) / 7.0f;
        voices[v].envLevel = (f32)(rnd32() % 100000) / 3.0f;
        voices[v].position = (f64)rnd32() / 5.0;
        if (rand() % 3 == 0) {
            voices[v].active = 0;
        }
        if (rand() % 3 == 0) {
            voices[v].keyOn = 0;
        }
    }
    to_rdram();
}

static void run(void (*f)(uint8_t *, recomp_context *), u32 a0, u32 a1, u32 a2, u32 a3, u32 *ret) {
    recomp_context ctx;
    rs64_recomp_init(&ctx);
    ctx.r4 = rs64_recomp_addr(a0);
    ctx.r5 = rs64_recomp_addr(a1);
    ctx.r6 = rs64_recomp_addr(a2);
    ctx.r7 = rs64_recomp_addr(a3);
    f(rs64_recomp_rdram, &ctx);
    if (ret != NULL) {
        *ret = (u32)ctx.r2;
    }
}

static void load_tables(void) {
    u32 scratch[8];
    if (rs64_recomp_rom_words(0x800A2FD0u, sizeof(D_main_800A2FD0), D_main_800A2FD0) != 0 ||
        rs64_recomp_rom_words(0x800A31D0u, sizeof(D_main_800A31D0), D_main_800A31D0) != 0 ||
        rs64_recomp_rom_words(0x800A33D0u, sizeof(D_main_800A33D0), D_main_800A33D0) != 0 ||
        rs64_recomp_rom_words(0x800A3FD4u, sizeof(D_main_800A3FD4), D_main_800A3FD4) != 0 ||
        rs64_recomp_rom_words(0x800A4BD8u, sizeof(D_main_800A4BD8), D_main_800A4BD8) != 0 ||
        rs64_recomp_rom_words(0x800A4DD8u, sizeof(D_main_800A4DD8), D_main_800A4DD8) != 0 ||
        rs64_recomp_rom_words(0x8003DE48u, 8, scratch) != 0 || rs64_recomp_rom_words(0x8003DE50u, 0x14, scratch) != 0) {
        fprintf(stderr, "SKIP: cannot read the matching ROM\n");
        exit(77);
    }
}

static s32 rnd_level(void) {
    return rand() % 4 == 0 ? (s32)(rnd32() & 0x0FFFFFFF) : (s32)(rnd32() % 0x7F0001);
}

static void check_sample(u32 voice, u8 flags) {
    RS64SampleInfo s;
    u32 i;
    u32 *w = (u32 *)&s;
    for (i = 0; i < 6; i++) {
        w[i] = rnd32();
    }
    if (rand() % 2) {
        s.addr = 0x80000000u | (s.addr & 0x0FFFFFFF);
    }
    s.compType = (u8)rnd32();
    for (i = 0; i < 6; i++) {
        rs64_recomp_store32(SAMPLE_BASE + i * 4, w[i]);
    }
    rs64_recomp_store8(SAMPLE_BASE + 0x18, s.compType);
    randomize();
    run(recomp_musyxInitVoiceFromSample, voice, SAMPLE_BASE, flags, 0, NULL);
    musyxInitVoiceFromSample((s32)voice, &s, flags);
    compare("musyxInitVoiceFromSample", voice, flags);
}

static void check_adsr(u8 voice) {
    u16 adsr[4];
    u32 i;
    for (i = 0; i < 4; i++) {
        adsr[i] = (u16)rnd32();
        rs64_recomp_store16(ADSR_BASE + i * 2, adsr[i]);
    }
    randomize();
    run(recomp_musyxStoreVoiceAdsrParams, voice, ADSR_BASE, 0, 0, NULL);
    musyxStoreVoiceAdsrParams(voice, adsr);
    compare("musyxStoreVoiceAdsrParams", voice, adsr[2]);
}

static void check_simple(const char *name, void (*rf)(uint8_t *, recomp_context *), void (*cf)(s32), u32 voice) {
    randomize();
    run(rf, voice, 0, 0, 0, NULL);
    cf((s32)voice);
    compare(name, voice, 0);
}

static void check_release(u8 voice, s32 mode) {
    randomize();
    run(recomp_musyxStartVoiceRelease, voice, (u32)mode, 0, 0, NULL);
    musyxStartVoiceRelease(voice, mode);
    compare("musyxStartVoiceRelease", voice, (u32)mode);
}

static void check_pitch(u32 voice, u16 pitch) {
    randomize();
    run(recomp_musyxSetVoicePitchBend, voice, pitch, 0, 0, NULL);
    musyxSetVoicePitchBend((s32)voice, pitch);
    compare("musyxSetVoicePitchBend", voice, pitch);
}

static void check_modulation(u32 voice) {
    recomp_context ctx;
    s32 vol = rnd_level();
    s32 pan = (s32)(rnd32() & 0x7FFFFF);
    s32 span = (s32)(rnd32() & 0x7FFFFF);
    s32 aux = rnd_level();
    randomize();
    rs64_recomp_init(&ctx);
    ctx.r4 = rs64_recomp_addr(voice);
    ctx.r5 = rs64_recomp_addr((u32)vol);
    ctx.r6 = rs64_recomp_addr((u32)pan);
    ctx.r7 = rs64_recomp_addr((u32)span);
    rs64_recomp_store32(0x807F0010u, (u32)aux);
    recomp_setVoiceModulationParams(rs64_recomp_rdram, &ctx);
    setVoiceModulationParams((s32)voice, vol, pan, span, aux);
    compare("setVoiceModulationParams", voice, (u32)vol);
}

static void check_queries(u32 voice) {
    u32 want;
    randomize();
    run(recomp_hwIsActive, voice, 0, 0, 0, &want);
    checks++;
    if ((want & 0xFF) != hwIsActive((s32)voice)) {
        fprintf(stderr, "FAIL hwIsActive(%u): original %u, C %u\n", voice, want & 0xFF, hwIsActive((s32)voice));
        failures++;
    }
    run(recomp_hwGetPos, voice, 0, 0, 0, &want);
    checks++;
    if (want != hwGetPos((s32)voice)) {
        fprintf(stderr, "FAIL hwGetPos(%u): original 0x%X, C 0x%X\n", voice, want, hwGetPos((s32)voice));
        failures++;
    }
    run(recomp_hwGlobalActivity, 0, 0, 0, 0, &want);
    checks++;
    if (want != (u32)hwGlobalActivity()) {
        fprintf(stderr, "FAIL hwGlobalActivity: original 0x%X, C 0x%X\n", want, (u32)hwGlobalActivity());
        failures++;
    }
}

static void check_copy(void) {
    u16 data[32];
    u32 index = 4 + rnd32() % 24;
    u32 i;
    for (i = 0; i < 32; i++) {
        data[i] = (u16)rnd32();
        rs64_recomp_store16(ADSR_BASE + i * 2, data[i]);
    }
    run(recomp_copyFourHalfwordsWriteback, ADSR_BASE, index, 0, 0, NULL);
    copyFourHalfwordsWriteback(data, index);
    checks++;
    for (i = 0; i < 32; i++) {
        if (rs64_recomp_load16(ADSR_BASE + i * 2) != data[i]) {
            fprintf(stderr, "FAIL copyFourHalfwordsWriteback(%u): halfword %u\n", index, i);
            failures++;
            return;
        }
    }
}

int main(void) {
    int i;
    srand(0x8F970);
    load_tables();
    rs64_musyx_voices = voices;
    rs64_recomp_store32(0x801496F8u, VOICE_BASE);
    for (i = 0; i < 2000; i++) {
        u32 voice = rnd32() % VOICES;
        check_sample(voice, (u8)(rand() % 2 ? 0 : rnd32()));
        check_adsr((u8)voice);
        check_release((u8)voice, rand() % 2 ? 0 : (s32)rnd32());
        check_simple("musyxTriggerVoiceAttack", recomp_musyxTriggerVoiceAttack, musyxTriggerVoiceAttack, voice);
        check_simple("musyxStopVoice", recomp_musyxStopVoice, musyxStopVoice, voice);
        check_simple("noopHandler_80092388", recomp_noopHandler_80092388, noopHandler_80092388, voice);
        check_simple("hwBreak", recomp_hwBreak, hwBreak, voice);
        check_simple("beginVoiceFadeRelease", recomp_beginVoiceFadeRelease, beginVoiceFadeRelease, voice);
        check_simple("deactivateVoice", recomp_deactivateVoice, deactivateVoice, voice);
        check_pitch(voice, (u16)(rand() % 2 ? rnd32() % 0x2100 : rnd32()));
        check_modulation(voice);
        check_queries(voice);
    }
    for (i = 0; i < 200; i++) {
        check_copy();
    }
    if (offsetof(RS64MusyxVoice, position) != 0x08 || offsetof(RS64MusyxVoice, adsrSustain) != 0x2C ||
        offsetof(RS64MusyxVoice, volRight) != 0x44 || offsetof(RS64MusyxVoice, envState) != 0x6C ||
        offsetof(RS64MusyxVoice, stopped) != 0x85 || sizeof(RS64MusyxVoice) != 0x88) {
        fprintf(stderr, "FAIL voice layout\n");
        failures++;
    }
    printf("%d checks, %d failures\n", checks, failures);
    return failures != 0;
}
