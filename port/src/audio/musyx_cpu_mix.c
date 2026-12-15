#include <stdint.h>
#include <string.h>

#include "musyx_cpu_mix.h"

#define MIX_PTR(type, a) ((type *)(uintptr_t)(a))

enum { FETCH_S16, FETCH_LUT };

typedef struct MixRegs {
    u32 src;
    u32 dst;
    u32 end;
    u32 loop;
    u32 lines;
    u32 step;
    s32 scale;
    s32 acc;
    s32 delta;
    s32 next;
    u32 frac;
    int fetch;
    u32 stride;
} MixRegs;

static s32 fetch(const MixRegs *r, u32 a) {
    if (r->fetch == FETCH_S16) {
        return *MIX_PTR(s16, a);
    }
    return (s16)D_main_800A1790[*MIX_PTR(u8, a)];
}

static void store_dword(u32 a, u64 v) {
    u16 *p = MIX_PTR(u16, a);
    p[0] = (u16)(v >> 48);
    p[1] = (u16)(v >> 32);
    p[2] = (u16)(v >> 16);
    p[3] = (u16)v;
}

static void zero_line(u32 a) {
    memset(MIX_PTR(u8, a), 0, 16);
}

static void zero_lines_from(MixRegs *r) {
    do {
        zero_line(r->dst);
        r->dst += 16;
    } while (--r->lines != 0);
}

static void finish_after_end(MixRegs *r, u64 packed) {
    store_dword(r->dst, packed);
    if ((r->dst & 0xF) != 0) {
        r->dst += 8;
    } else {
        r->dst += 8;
        store_dword(r->dst, 0);
        r->dst += 8;
    }
    while (--r->lines != 0) {
        zero_line(r->dst);
        r->dst += 16;
    }
}

static int interp_four(MixRegs *r, u64 *out) {
    u64 packed = 0;
    int k;
    for (k = 0; k < 4; k++) {
        packed = (packed << 16) | (((u32)r->acc >> 15) & 0xFFFF);
        r->frac += r->step;
        r->acc += r->delta;
        if ((s32)r->frac <= 0) {
            u32 old = r->src;
            r->src += r->stride;
            if (old == r->end) {
                r->src = r->loop;
                if (r->loop == 0) {
                    *out = packed << (16 * (3 - k));
                    return 1;
                }
            }
            r->acc = r->next;
            r->next = fetch(r, r->src);
            r->delta = (s32)((u32)(r->next - r->acc) * (u32)r->scale);
            r->acc = (s32)((u32)r->acc << 15);
            r->frac &= 0x7FFFFFFF;
        }
    }
    *out = packed;
    return 0;
}

static void interp_run(RS64MixJob *job, RS64MixState *st, u8 first, int kind) {
    MixRegs r;
    u64 packed;
    int half;
    r.src = job->src;
    r.dst = job->dst;
    r.end = job->end - 1;
    r.loop = job->loop;
    r.lines = job->count >> 3;
    r.step = job->step >> 1;
    r.scale = job->scale;
    r.fetch = kind;
    r.stride = kind == FETCH_S16 ? 2 : 1;
    r.frac = 0;
    if (first == 1) {
        u32 old = r.src;
        r.acc = fetch(&r, r.src);
        r.src += r.stride;
        if (old == r.end) {
            r.src = r.loop;
            if (r.loop == 0) {
                zero_lines_from(&r);
                goto save;
            }
        }
        r.next = fetch(&r, r.src);
        r.delta = (s32)((u32)(r.next - r.acc) * (u32)r.scale);
        r.acc = (s32)((u32)r.acc << 15);
    } else {
        r.acc = st->acc;
        r.delta = st->delta;
        r.next = st->next;
        r.frac = (u32)st->frac << 15;
    }
    do {
        for (half = 0; half < 2; half++) {
            if (interp_four(&r, &packed)) {
                finish_after_end(&r, packed);
                goto save;
            }
            store_dword(r.dst, packed);
            r.dst += 8;
        }
    } while (--r.lines != 0);
save:
    st->frac = (u16)(r.frac >> 15);
    st->acc = r.acc;
    st->delta = r.delta;
    st->next = (s16)r.next;
}

void resampleVoicePointTableSamples(RS64MixJob *job, RS64MixState *state) {
    interp_run(job, state, state->first, FETCH_S16);
}

void resampleVoiceLutSamples(RS64MixJob *job, RS64MixState *state, u8 first) {
    interp_run(job, state, first, FETCH_LUT);
}

static int constant_four(MixRegs *r, u64 *out, u32 last_shift) {
    u64 packed = 0;
    int k;
    for (k = 0; k < 4; k++) {
        u32 weight = r->frac >> 16;
        s32 a;
        s32 b;
        s32 mix;
        r->frac += r->step;
        a = fetch(r, r->src);
        b = fetch(r, r->src + r->stride);
        if ((s32)r->frac <= 0) {
            r->frac &= 0x7FFFFFFF;
            r->src += r->stride;
        }
        r->src += (u32)r->scale;
        mix = (s32)((u32)(b - a) * weight) + (s32)((u32)a << 15);
        if (!(r->src < r->end)) {
            r->src -= r->end;
            if (r->loop == 0) {
                if (k < 3) {
                    packed = (packed << 16) | (((u32)mix >> 15) & 0xFFFF);
                    *out = packed << (16 * (3 - k));
                } else {
                    *out = (packed << 16) | ((u32)(mix >> last_shift) & 0xFFFF);
                }
                return 1;
            }
            r->src += r->loop;
        }
        packed = (packed << 16) | ((u32)(mix >> 15) & 0xFFFF);
    }
    *out = packed;
    return 0;
}

static void constant_run(RS64MixJob *job, RS64MixState *st, u8 first, int kind) {
    MixRegs r;
    u64 packed;
    int half;
    r.src = job->src;
    r.dst = job->dst;
    r.end = job->end;
    r.loop = job->loop;
    r.lines = job->count >> 3;
    r.step = job->step >> 1;
    r.fetch = kind;
    r.stride = kind == FETCH_S16 ? 2 : 1;
    r.scale = kind == FETCH_S16 ? (s32)((u32)job->scale << 1) : job->scale;
    r.frac = first == 1 ? 0 : (u32)st->frac << 15;
    do {
        for (half = 0; half < 2; half++) {
            if (constant_four(&r, &packed, kind == FETCH_S16 ? 16 : 15)) {
                finish_after_end(&r, packed);
                goto save;
            }
            store_dword(r.dst, packed);
            r.dst += 8;
        }
    } while (--r.lines != 0);
save:
    st->frac = (u16)(r.frac >> 15);
}

void resampleVoiceConstantSamples(RS64MixJob *job, RS64MixState *state, u8 first) {
    constant_run(job, state, first, FETCH_S16);
}

void resampleVoiceLutSamplesPacked(RS64MixJob *job, RS64MixState *state, u8 first) {
    constant_run(job, state, first, FETCH_LUT);
}

static void copy_run(RS64MixJob *job, int kind) {
    MixRegs r;
    u32 lines = job->count >> 3;
    u32 at = job->src;
    u32 dst = job->dst;
    int i;
    r.fetch = kind;
    r.stride = kind == FETCH_S16 ? 2 : 1;
    do {
        u16 *out = MIX_PTR(u16, dst);
        for (i = 0; i < 8; i++) {
            u16 v = kind == FETCH_S16 ? *MIX_PTR(u16, at) : D_main_800A1790[*MIX_PTR(u8, at)];
            at += r.stride;
            if (at == job->end) {
                at -= r.stride;
                if (job->loop != 0) {
                    at = job->loop;
                }
            }
            out[i] = v;
        }
        dst += 16;
    } while (--lines != 0);
}

void copyVoiceSamplesS16(RS64MixJob *job) {
    copy_run(job, FETCH_S16);
}

void copyVoiceSamplesLut(RS64MixJob *job) {
    copy_run(job, FETCH_LUT);
}

void zeroAudioBufferWords(void *dst, u32 count) {
    u8 *p = dst;
    u32 lines = count >> 2;
    do {
        memset(p, 0, 16);
        p += 16;
    } while (--lines != 0);
}

void decodeAdpcmSampleBlock(const u8 *src, s16 *dst) {
    s32 sample = (s16)((src[0] << 8) | src[1]);
    u32 state = src[2];
    int i;
    for (i = 0; i < 26; i++) {
        u32 byte = src[3 + (i >> 1)];
        u32 nibble = (i & 1) ? byte >> 4 : byte & 0xF;
        s32 entry = D_main_800A1990[(state << 4) + nibble];
        state = (u32)entry & 0xFF;
        sample += entry >> 8;
        if (sample >= 0x7FFF) {
            sample = 0x7FFF;
        } else if (sample < -0x8000) {
            sample = -0x7FFF;
        }
        dst[i] = (s16)sample;
    }
}

void expandBytesToPcm16ViaTable(const u8 *src, u16 *dst, u32 count) {
    u32 i;
    for (i = 0; i < count; i++) {
        dst[i] = D_main_800A1790[src[i]];
    }
}
