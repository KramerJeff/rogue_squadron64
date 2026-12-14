#include <math.h>

#include "pitch.h"

extern u32 D_main_800A2FD0[128];
extern u32 D_main_800A31D0[128];
extern u32 D_main_800A33D0[769];
extern u32 D_main_800A3FD4[769];
extern f32 D_main_800A4BD8[128];
extern f32 D_main_800A4DD8[10];
extern s32 synthInfoMixFrq;

#define VOLUME_SCALE D_main_800A4DD8[0]
#define GAIN D_main_800A4DD8[1]
#define OUTPUT_SCALE D_main_800A4DD8[2]
#define PAN_SCALE D_main_800A4DD8[3]
#define PAN_TABLE (&D_main_800A4DD8[4])
#define PAN_TABLE_LAST 5

static u32 mul20(u32 a, u32 b) {
    return (u32)(((u64)a * b) >> 20);
}

static u32 divide_by_mix_frq(u32 value) {
    u64 frq = (u64)(s64)synthInfoMixFrq;
    if (frq == 0) {
        return 0;
    }
    return (u32)(((u64)value << 12) / frq);
}

s32 musyxComputeNotePlaybackRate(u8 note, s32 sampleInfo) {
    u32 info = sampleInfo == -1 ? 0x40005622u : (u32)sampleInfo;
    u32 base = info >> 24;
    u32 factor = base < note ? D_main_800A2FD0[note - base] : D_main_800A31D0[base - note];
    return (s32)divide_by_mix_frq(mul20(info & 0xFFFFFF, factor));
}

s32 divideByMixerBaseFrequency(u16 value) {
    return (s32)divide_by_mix_frq(value);
}

u16 scaleFixedPointByRatioA(u16 value) {
    return (u16)mul20(value, 0x10D390);
}

u16 scaleFixedPointByRatioB(u16 value) {
    return (u16)mul20(value, 0xF1A1C);
}

u16 scaleByPitchTableA(u16 value, u8 index) {
    return (u16)mul20(value, D_main_800A2FD0[index & 0x7F]);
}

u16 scaleByPitchTableB(u16 value, u8 index) {
    return (u16)mul20(value, D_main_800A31D0[index & 0x7F]);
}

static void rate_pair(const u32 *table, u16 bend, u32 *lo, u32 *hi, u16 pitch) {
    u32 shift = (bend / 0x300) & 31;
    u32 step = bend % 0x300;
    *lo = mul20(pitch, table[step]) << shift;
    *hi = mul20(pitch, table[step + 1]) << shift;
}

void computeNoteRatePairFromTableA(u16 bend, u32 *lo, u32 *hi, u16 pitch) {
    rate_pair(D_main_800A33D0, bend, lo, hi, pitch);
}

void computeNoteRatePairFromTableB(u16 bend, u32 *lo, u32 *hi, u16 pitch) {
    rate_pair(D_main_800A3FD4, bend, lo, hi, pitch);
}

static f32 volume_entry(u32 i) {
    return i < 128 ? D_main_800A4BD8[i] : D_main_800A4DD8[i - 128];
}

static f32 volume_curve(s32 level) {
    u32 v = (u32)(level < 0x7F0000 ? level : 0x7F0000);
    u32 i = (v >> 16) & 0x7F;
    f32 frac = (f32)(s32)(v & 0xFFFF) * VOLUME_SCALE;
    f32 a = volume_entry(i);
    f32 b = volume_entry(i + 1);
    return a + (b - a) * frac;
}

static f32 pan_curve(u32 position) {
    u32 i = position >> 22;
    f32 frac = (f32)(s32)(position & 0x3FFFFF) * PAN_SCALE;
    f32 a;
    f32 b;
    if (i >= PAN_TABLE_LAST) {
        i = PAN_TABLE_LAST - 1;
    }
    a = PAN_TABLE[i];
    b = PAN_TABLE[i + 1];
    return a + (b - a) * frac;
}

static s16 to_sample(f32 x) {
    return (s16)(s32)lrintf(x);
}

void computeVoiceVolumePanCoefficients(s16 *left, s16 *right, s32 volume, s32 pan, s32 span, s16 *spanOut,
                                       s32 aux, s16 *auxOut) {
    f32 gain = volume_curve(volume);
    f32 l;
    f32 r;
    f32 a;
    *spanOut = to_sample(pan_curve((u32)span) * gain * GAIN * OUTPUT_SCALE);
    gain = gain * pan_curve(0x7FFFFFu - (u32)span);
    if ((u32)pan == 0x800000u) {
        l = gain * GAIN;
        r = -l;
    } else {
        r = gain * pan_curve(0x7FFFFFu - (u32)pan);
        l = gain * pan_curve((u32)pan);
    }
    *left = to_sample(l * OUTPUT_SCALE);
    *right = to_sample(r * OUTPUT_SCALE);
    a = volume_curve(aux) * GAIN;
    *auxOut = to_sample(a * OUTPUT_SCALE);
}
