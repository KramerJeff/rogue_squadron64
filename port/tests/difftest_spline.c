#define _GNU_SOURCE
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>

#include "recomp_runtime.h"
#include "recomp_funcs.h"

typedef float f32;

void evalCubicSplineAtTime(void *spline, f32 t, void *out);

#define TABLE_VRAM 0x800186E0u
#define TABLE_SIZE 0x34u
#define HDR 0x80100000u
#define PTS 0x80100100u
#define OUT 0x80100040u
#define MAX_N 24
#define PAD_WORDS 8
#define FR_BIT 0x04000000u

static unsigned char *low;

static uint32_t bits_of(f32 f) {
    uint32_t b;
    memcpy(&b, &f, 4);
    return b;
}

static f32 frand(f32 lo, f32 hi) {
    return lo + (hi - lo) * ((f32)rand() / (f32)RAND_MAX);
}

static int alloc_low(void) {
    unsigned long hint;
    for (hint = 0x10000000ul; hint < 0xF0000000ul; hint += 0x01000000ul) {
        void *p = mmap((void *)hint, 0x10000, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
        if (p == MAP_FAILED) {
            continue;
        }
        if ((unsigned long)p + 0x10000 <= 0xFFFFFFFFul) {
            low = p;
            return 0;
        }
        munmap(p, 0x10000);
    }
    return -1;
}

struct spline {
    int n;
    f32 pre[3];
    f32 pts[MAX_N * 3];
    f32 keys[MAX_N];
    f32 pad[PAD_WORDS];
};

static void make_spline(struct spline *s, int kind) {
    int i;
    f32 k = kind == 1 ? frand(-500.0f, -50.0f) : kind == 2 ? frand(-20.0f, 5.0f) : frand(0.0f, 10.0f);
    s->n = 4 + rand() % (MAX_N - 3);
    for (i = 0; i < s->n * 3; i++) {
        s->pts[i] = frand(-3000.0f, 3000.0f);
    }
    for (i = 0; i < s->n; i++) {
        s->keys[i] = k;
        k += frand(0.01f, 4.0f);
    }
    for (i = 0; i < PAD_WORDS; i++) {
        s->pad[i] = frand(-3000.0f, 3000.0f);
    }
    for (i = 0; i < 3; i++) {
        s->pre[i] = frand(-3000.0f, 3000.0f);
    }
}

static f32 pick_time(const struct spline *s) {
    int r = rand() % 10;
    int last = s->n - 3;
    switch (r) {
    case 0:
        return s->keys[rand() % s->n];
    case 1:
        return s->keys[0] - frand(0.0f, 10.0f);
    case 2:
        return s->keys[s->n - 1] + frand(0.0f, 10.0f);
    case 3:
        return -frand(0.0f, 50.0f);
    case 4:
        return rand() % 2 ? 0.0f : -0.0f;
    case 5:
        return s->keys[last] + frand(-0.5f, 0.5f);
    default:
        return frand(s->keys[0], s->keys[last]);
    }
}

static void write_n64(const struct spline *s) {
    uint32_t keys = PTS + (uint32_t)s->n * 12;
    int i;
    rs64_recomp_store32(HDR, (uint32_t)s->n);
    rs64_recomp_store32(HDR + 4, PTS);
    rs64_recomp_store32(HDR + 8, keys);
    for (i = 0; i < 3; i++) {
        rs64_recomp_storef(PTS - 12 + 4 * i, s->pre[i]);
    }
    for (i = 0; i < s->n * 3; i++) {
        rs64_recomp_storef(PTS + 4 * i, s->pts[i]);
    }
    for (i = 0; i < s->n; i++) {
        rs64_recomp_storef(keys + 4 * i, s->keys[i]);
    }
    for (i = 0; i < PAD_WORDS; i++) {
        rs64_recomp_storef(keys + 4 * s->n + 4 * i, s->pad[i]);
    }
}

static uint32_t *write_native(const struct spline *s) {
    uint32_t *hdr = (uint32_t *)low;
    f32 *pts = (f32 *)(low + 0x100);
    f32 *keys = pts + s->n * 3;
    memcpy(pts - 3, s->pre, sizeof(s->pre));
    memcpy(pts, s->pts, sizeof(f32) * s->n * 3);
    memcpy(keys, s->keys, sizeof(f32) * s->n);
    memcpy(keys + s->n, s->pad, sizeof(s->pad));
    hdr[0] = (uint32_t)s->n;
    hdr[1] = (uint32_t)(uintptr_t)pts;
    hdr[2] = (uint32_t)(uintptr_t)keys;
    return hdr;
}

static void run_original(f32 t, f32 out[3], uint32_t *status_after) {
    recomp_context ctx;
    int k;
    rs64_recomp_init(&ctx);
    ctx.status_reg = 0x20000000u;
    ctx.r4 = rs64_recomp_addr(HDR);
    ctx.r5 = (gpr)(int32_t)bits_of(t);
    ctx.r6 = rs64_recomp_addr(OUT);
    ctx.f28.u64 = 0x1122334455667788ull;
    ctx.f30.u64 = 0x99AABBCCDDEEFF00ull;
    recomp_evalCubicSplineAtTime(rs64_recomp_rdram, &ctx);
    for (k = 0; k < 3; k++) {
        out[k] = rs64_recomp_loadf(OUT + 4 * k);
    }
    *status_after = ctx.status_reg;
    if (ctx.f28.u64 != 0x1122334455667788ull || ctx.f30.u64 != 0x99AABBCCDDEEFF00ull || ctx.mips3_float_mode != 0) {
        *status_after |= 1;
    }
}

static int catmull_rom_check(const struct spline *s, f32 t, const f32 got[3]) {
    int seg, k;
    double u;
    for (seg = 1; seg <= s->n - 3; seg++) {
        if (t <= s->keys[seg]) {
            break;
        }
    }
    if (seg > s->n - 3 || t < s->keys[seg - 1] || s->keys[seg] == s->keys[seg - 1]) {
        return 0;
    }
    u = ((double)t - s->keys[seg - 1]) / ((double)s->keys[seg] - s->keys[seg - 1]);
    for (k = 0; k < 3; k++) {
        double p0 = s->pts[(seg - 1) * 3 + k], p1 = s->pts[seg * 3 + k];
        double p2 = s->pts[(seg + 1) * 3 + k], p3 = s->pts[(seg + 2) * 3 + k];
        double want = 0.5 * (2.0 * p1 + (-p0 + p2) * u + (2.0 * p0 - 5.0 * p1 + 4.0 * p2 - p3) * u * u +
                             (-p0 + 3.0 * p1 - 3.0 * p2 + p3) * u * u * u);
        if (fabs(want - got[k]) > 0.05 + 1e-4 * fabs(want)) {
            return -1;
        }
    }
    return 1;
}

int main(void) {
    static struct spline s;
    unsigned char table[TABLE_SIZE];
    int i, j, k, checks = 0, bad = 0, cr_checked = 0, cr_bad = 0, status_bad = 0, first = 1;
    srand(12345);
    if (rs64_recomp_rom_words(TABLE_VRAM, TABLE_SIZE, table) != 0) {
        printf("SKIP: cannot read %s\n", RS64_TYLER_ROM);
        return 77;
    }
    if (alloc_low() != 0) {
        fprintf(stderr, "FAIL could not map memory below 4 GiB\n");
        return 1;
    }
    for (i = 0; i < 4000; i++) {
        make_spline(&s, i % 5 == 3 ? 1 : i % 5 == 4 ? 2 : 0);
        write_n64(&s);
        for (j = 0; j < 8; j++) {
            f32 t = pick_time(&s), want[3], got[3];
            uint32_t status;
            uint32_t *hdr;
            run_original(t, want, &status);
            if (status != 0x20000000u) {
                status_bad++;
            }
            hdr = write_native(&s);
            evalCubicSplineAtTime(hdr, t, got);
            for (k = 0; k < 3; k++) {
                checks++;
                if (bits_of(want[k]) != bits_of(got[k])) {
                    bad++;
                    if (first) {
                        first = 0;
                        fprintf(stderr, "first mismatch: n %d t %a (0x%08X) comp %d want %a got %a\n", s.n, t,
                                bits_of(t), k, want[k], got[k]);
                    }
                }
            }
            if (i % 5 == 0) {
                int r = catmull_rom_check(&s, t, want);
                cr_checked += r != 0;
                cr_bad += r < 0;
            }
        }
    }
    printf("evalCubicSplineAtTime: %d components compared, %d differ; %d Catmull-Rom checks, %d off; %d bad FR restores\n",
           checks, bad, cr_checked, cr_bad, status_bad);
    if (status_bad != 0) {
        fprintf(stderr, "FAIL the original did not restore FR and the saved registers\n");
        return 1;
    }
    if (cr_checked < 1000 || cr_bad != 0) {
        fprintf(stderr, "FAIL the original is not a Catmull-Rom spline on in-range times\n");
        return 1;
    }
    if (bad != 0) {
        fprintf(stderr, "FAIL evalCubicSplineAtTime differs from the original\n");
        return 1;
    }
    return 0;
}
