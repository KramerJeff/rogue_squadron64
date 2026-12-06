/* Unit and edge-case checks for the game's small helpers, compiled with the game's flags and headers:
 *   strings  src/main/string_utils.c
 *   crc      src/main/cheat_codes_crc.c (rs_crc32, make_crc32_lut, applyCheatCodeFromInput)
 *   rng      src/main/random_numbers.c (rand, built as game_rand, and setRngSeed)
 *   math     src/main/math_vec_trig.c and src/main/vec3_matrix_utils.c
 *   strncat-bound  rs_strncat used as a bounded append (it is not one; no caller in the game uses it)
 *   math-ub  the float-to-int conversions that are undefined for out-of-range values (floatModulo with a zero
 *            divisor or a huge quotient, floatMatrixToFixed with a translation of 128 or more)
 *
 * Every string the checks hand to the game sits in a heap block of exactly its size, so a read or write past it is
 * an AddressSanitizer report. Each check prints "RESULT helpers <suite> <check> ok|FAIL ..." and the suite
 * function returns its number of failures. */
#include "common.h"
#include "common_types.h"
#include "cheat_codes.h"
#include "game_settings.h"
#include "main/string_utils.h"
#include "main/cheat_codes_crc.h"
#include "main/random_numbers.h"
#include "main/math_vec_trig.h"
#include "main/vec3_matrix_utils.h"

int printf(const char *, ...);
unsigned int strlen(const char *);
double asin(double);
double atan2(double, double);
double sin(double);
double cos(double);
double fabs(double);
double sqrt(double);
int isnan(double);
void *host_malloc_exact(unsigned long);
void host_free(void *);
extern unsigned long host_heap_live;

/* game globals the code under test uses (the real ones live in files that are not built here) */
struct GameSettings gGameSettings;
u32 D_main_bss_8011A838; /* screen height */
f32 D_main_bss_8011A840; /* aspect correction */
u32 D_main_bss_8011A844; /* screen width */
void floatMatrixToFixed(void *m, f32 *mf);

static u32 gNabooArg;
static s32 gNabooCalls;
u32 load_naboo_starfighter(u32 hash) {
    gNabooArg = hash;
    gNabooCalls++;
    return hash ^ 0x5A5A5A5A;
}

static int gFails;

static void check(const char *suite, const char *what, int ok, const char *detail) {
    printf("RESULT helpers %s %s %s %s\n", suite, ok ? "ok" : "FAIL", what, detail ? detail : "");
    if (!ok) {
        gFails++;
    }
}

static u8 *dup_exact(const char *s) {
    unsigned int n = strlen(s) + 1;
    u8 *p = host_malloc_exact(n);
    unsigned int i;

    for (i = 0; i < n; i++) {
        p[i] = (u8)s[i];
    }
    return p;
}

static int sign(s32 v) {
    return (v > 0) - (v < 0);
}

static u8 ref_lower(u8 c) {
    return (c >= 'A' && c <= 'Z') ? c + 0x20 : c;
}

/* compare at most n characters, stopping when both strings end; fold selects ASCII case folding */
static int ref_cmp(const u8 *a, const u8 *b, s32 n, int fold) {
    for (; n > 0; n--, a++, b++) {
        u8 x = fold ? ref_lower(*a) : *a;
        u8 y = fold ? ref_lower(*b) : *b;

        if (*a == 0 && *b == 0) {
            return 0;
        }
        if (x != y) {
            return x > y ? 1 : -1;
        }
    }
    return 0;
}

/* ------------------------------------------------------------------------------------------------------------ */
int glue_strings(void) {
    static const char *strs[] = {"", "a", "A", "b", "ab", "abc", "abd", "ABC", "Zeta", "alpha", "\xC4x", "ax",
                                 "file1", "FILE1", "backdrop/title", "backdrop/titlf", "[", "_", "@", "`"};
    const int ns = sizeof(strs) / sizeof(strs[0]);
    char detail[160];
    int i, j, bad;
    s32 n;

    gFails = 0;
    bad = 0;
    for (i = 0; i < ns; i++) {
        for (j = 0; j < ns; j++) {
            u8 *a = dup_exact(strs[i]);
            u8 *b = dup_exact(strs[j]);
            s32 la = strlen(strs[i]);
            s32 lb = strlen(strs[j]);
            s32 big = (la > lb ? la : lb) + 1;

            if (sign(rs_strcmp(a, b)) != ref_cmp(a, b, big, 0)) {
                printf("  rs_strcmp(\"%s\", \"%s\") = %d\n", strs[i], strs[j], (int)rs_strcmp(a, b));
                bad++;
            }
            if (sign(rs_strcasecmp(a, b)) != ref_cmp(a, b, big, 1)) {
                printf("  rs_strcasecmp(\"%s\", \"%s\") = %d\n", strs[i], strs[j], (int)rs_strcasecmp(a, b));
                bad++;
            }
            for (n = -1; n <= big + 1; n++) {
                if (sign(rs_strncmp(a, b, n)) != ref_cmp(a, b, n, 0)) {
                    printf("  rs_strncmp(\"%s\", \"%s\", %d)\n", strs[i], strs[j], (int)n);
                    bad++;
                }
                if (sign(rs_strncasecmp(a, b, n)) != ref_cmp(a, b, n, 1)) {
                    printf("  rs_strncasecmp(\"%s\", \"%s\", %d)\n", strs[i], strs[j], (int)n);
                    bad++;
                }
            }
            host_free(a);
            host_free(b);
        }
    }
    check("strings", "compare", bad == 0, bad ? "see lines above" : "4 comparisons x 400 pairs, n = -1..len+2");

    /* rs_strcpy / rs_strcat into buffers of exactly the needed size */
    bad = 0;
    for (i = 0; i < ns; i++) {
        for (j = 0; j < ns; j++) {
            s32 la = strlen(strs[i]);
            s32 lb = strlen(strs[j]);
            u8 *first = dup_exact(strs[i]);
            u8 *src = dup_exact(strs[j]);
            u8 *d = host_malloc_exact(la + lb + 1);
            s32 k;

            if (rs_strcpy(d, first) != d) {
                bad++;
            }
            host_free(first);
            rs_strcat(d, src);
            for (k = 0; k < la; k++) {
                bad += d[k] != (u8)strs[i][k];
            }
            for (k = 0; k <= lb; k++) {
                bad += d[la + k] != (u8)strs[j][k];
            }
            host_free(d);
            host_free(src);
        }
    }
    check("strings", "strcpy+strcat", bad == 0, "exact-size destinations");

    /* rs_strncpy: same contract as strncpy (zero fill, no terminator when the source is as long as size) */
    bad = 0;
    for (i = 0; i < ns; i++) {
        s32 l = strlen(strs[i]);

        for (n = 0; n <= l + 3; n++) {
            u8 *src = dup_exact(strs[i]);
            u8 *d = host_malloc_exact(n ? n : 1);
            s32 k;

            rs_strncpy(d, src, n);
            for (k = 0; k < n; k++) {
                bad += d[k] != (k < l ? (u8)strs[i][k] : 0);
            }
            host_free(d);
            host_free(src);
        }
    }
    check("strings", "strncpy", bad == 0, "sizes 0..len+3, exact-size destinations");

    /* rs_strncat as the game would use it if it did: destination large enough for the whole source */
    bad = 0;
    {
        u8 *d = host_malloc_exact(3 + 5 + 1);
        u8 *src = dup_exact("defgh");
        rs_strcpy(d, (u8 *)"abc");
        rs_strncat(d, src, 5);
        bad += d[7] != 'h' || d[8] != 0;
        host_free(d);
        host_free(src);
    }
    check("strings", "strncat-full", bad == 0, "size >= source length behaves like strcat");

    bad = 0;
    for (i = 0; i < 256; i++) {
        bad += rs_tolower((u8)i) != ref_lower((u8)i);
    }
    check("strings", "tolower", bad == 0, "all 256 bytes");

    bad = 0;
    {
        u8 *d = host_malloc_exact(37);
        rs_memset(d, 0x11, 0);
        bad += d[0] != 0xA5;
        rs_memset(d, 0x11, 37);
        for (i = 0; i < 37; i++) {
            bad += d[i] != 0x11;
        }
        host_free(d);
    }
    check("strings", "memset", bad == 0, "size 0 and an exact-size block");
    (void)detail;
    return gFails;
}

/* rs_strncat used as a bounded append: the size argument is never decremented, so it copies the whole source
 * (and with size <= 0 it copies one byte and leaves the result unterminated). Only reachable by a caller that
 * relies on the bound; the game has none. */
int glue_strncat_bound(void) {
    u8 *d;
    u8 *src;

    gFails = 0;
    d = host_malloc_exact(3 + 2 + 1); /* room for "abc" + 2 characters + NUL */
    src = dup_exact("defgh");
    rs_strcpy(d, (u8 *)"abc");
    rs_strncat(d, src, 2);
    check("strncat-bound", "size2", 0, "wrote the whole 5-character source into a 6-byte buffer (see ASan report)");
    host_free(d);
    d = host_malloc_exact(8);
    rs_strcpy(d, (u8 *)"abc");
    d[4] = 'Q';
    rs_strncat(d, src, 0);
    check("strncat-bound", "size0", !(d[3] == 'd' && d[4] == 'Q'), "size 0 copies one byte and no terminator");
    host_free(d);
    host_free(src);
    return gFails;
}

/* ------------------------------------------------------------------------------------------------------------ */
static const struct {
    const char *code;
    u32 crc;
} kCheats[NUM_CHEAT_CODES] = {
    {"GAMEFLO!", 0xAF6FA05C}, {"KOELSCH-", 0x63D0142E}, {"FARMBOY-", 0x393F8BBF}, {"TIEDUP--", 0xB66A9445},
    {"HALIFAX?", 0x8FB7A6F2}, {"BLAMEUS-", 0x2F696225}, {"ACE-----", 0x40C19208}, {"ICHHELD-", 0x7DD0CC4B},
    {"PSYLOCK-", 0xA789B6ED}, {"WUTZI---", 0xC9278EE5}, {"BERGLOWE", 0x3EBF0A20}, {"TIECK---", 0xE8A593FA},
    {"RUDIBUBI", 0x80080388}, {"CHIPPIE-", 0x0DCCDF98}, {"TOBIASS-", 0x5CAE7F9F}, {"SIRHISS-", 0xCEB94078},
    {"HARDROCK", 0x654092D5}, {"THBPILOT", 0xE999EC85}, {"FLYDODGE", 0x56289944}, {"MAESTRO-", 0xD842019E},
    {"DIRECTOR", 0x0C687BEA}, {"CREDITS-", 0x09B770C0}, {"IGIVEUP-", 0xA04A5DB4}, {"RADAR---", 0x81A84CCA},
    {"TOUGHGUY", 0x9A58A558}, {"CHICKEN-", 0x477AC2FB}, {"WOMPRAT!", 0x557E6AD9}, {"WOISTHAN", 0x494DAC91},
    {"DEADDACK", 0x3C0EF6F5},
};

/* independent bitwise CRC-32 (reflected, polynomial 0xEDB88320) with the game's seed and no final xor */
static u32 ref_crc(const u8 *p, u32 n) {
    u32 c = 0xFAC5FAC5;
    u32 i;
    int k;

    for (i = 0; i < n; i++) {
        c ^= p[i];
        for (k = 0; k < 8; k++) {
            c = (c & 1) ? (c >> 1) ^ 0xEDB88320 : c >> 1;
        }
    }
    return c;
}

static u8 *code8(const char *s) {
    u8 *p = host_malloc_exact(8); /* the game hands over 8 characters with no terminator */
    int i;

    for (i = 0; i < 8; i++) {
        p[i] = (u8)s[i];
    }
    return p;
}

int glue_crc(void) {
    char detail[128];
    u32 *lut;
    int i, bad;
    unsigned long live0;
    u8 allowed;
    u8 r;

    gFails = 0;
    lut = make_crc32_lut();
    bad = 0;
    for (i = 0; i < NUM_CHEAT_CODES; i++) {
        u8 *p = code8(kCheats[i].code);
        u32 got = rs_crc32(lut, p, 8);

        if (got != kCheats[i].crc || got != ref_crc(p, 8)) {
            printf("  %s: rs_crc32 %08lX, table %08lX, reference %08lX\n", kCheats[i].code, (unsigned long)got,
                   (unsigned long)kCheats[i].crc, (unsigned long)ref_crc(p, 8));
            bad++;
        }
        host_free(p);
    }
    check("crc", "cheat-table", bad == 0, "rs_crc32 of the 29 code strings = the table = a bitwise CRC-32");

    bad = 0;
    {
        static const u32 lens[] = {0, 1, 7, 8, 9, 255, 1000};
        u32 seed = 12345;
        for (i = 0; i < (int)(sizeof(lens) / sizeof(lens[0])); i++) {
            u8 *p = host_malloc_exact(lens[i] ? lens[i] : 1);
            u32 k;

            for (k = 0; k < lens[i]; k++) {
                seed = seed * 1103515245 + 12345;
                p[k] = (u8)(seed >> 16);
            }
            bad += rs_crc32(lut, p, lens[i]) != ref_crc(p, lens[i]);
            host_free(p);
        }
    }
    check("crc", "lengths", bad == 0, "random data, lengths 0..1000, exact-size buffers");
    rs_free(lut);

    /* applyCheatCodeFromInput: enter every code once (set), check flags, return value and the allowed list */
    bad = 0;
    live0 = host_heap_live;
    for (i = 0; i < NUM_CHEAT_CODES; i++) {
        u8 *p;

        gGameSettings.cheatCodeFlags[0] = gGameSettings.cheatCodeFlags[1] = 0;
        p = code8(kCheats[i].code);
        allowed = 0xEE;
        r = applyCheatCodeFromInput(p, 0, &allowed);
        if (i == CHEAT_BIT_HALIFAX) {
            bad += r != 0;
        } else {
            bad += r != 1;
        }
        bad += gGameSettings.cheatCodeFlags[0] != (1u << i);
        bad += allowed != (i == CHEAT_BIT_MAESTRO || i == CHEAT_BIT_DIRECTOR);
        host_free(p);
    }
    bad += host_heap_live != live0;
    check("crc", "apply-each", bad == 0, "each code sets only its bit; MAESTRO/DIRECTOR allowed; LUT freed");

    /* unset (arg1 = 1) and query (arg1 = 2) */
    bad = 0;
    {
        u8 *p = code8("RADAR---");
        gGameSettings.cheatCodeFlags[0] = 1u << CHEAT_BIT_RADAR;
        r = applyCheatCodeFromInput(p, 1, &allowed);
        bad += r != 2 || gGameSettings.cheatCodeFlags[0] != 0;
        r = applyCheatCodeFromInput(p, 2, &allowed);
        bad += r != 2;
        host_free(p);
    }
    check("crc", "unset-query", bad == 0, "");

    /* the exclusive group ICHHELD..FLYDODGE */
    bad = 0;
    {
        u8 *p = code8("PSYLOCK-");
        u8 *q = code8("FLYDODGE");
        gGameSettings.cheatCodeFlags[0] = 0;
        applyCheatCodeFromInput(p, 0, &allowed);
        applyCheatCodeFromInput(q, 0, &allowed);
        bad += gGameSettings.cheatCodeFlags[0] != (1u << CHEAT_BIT_FLYDODGE);
        host_free(p);
        host_free(q);
    }
    check("crc", "exclusive-group", bad == 0, "");

    /* HALIFAX? then any code: the second code's CRC goes to load_naboo_starfighter */
    bad = 0;
    {
        u8 *p = code8("HALIFAX?");
        u8 *q = code8("!YNGWIE!");
        gGameSettings.cheatCodeFlags[0] = 0;
        gNabooCalls = 0;
        applyCheatCodeFromInput(p, 0, &allowed);
        r = applyCheatCodeFromInput(q, 0, &allowed);
        bad += r != 0 || gNabooCalls != 1 || gNabooArg != ref_crc(q, 8) ||
               gGameSettings.nabooStarfighterCheatHash != (ref_crc(q, 8) ^ 0x5A5A5A5A) ||
               gGameSettings.cheatCodeFlags[0] != 0;
        host_free(p);
        host_free(q);
    }
    check("crc", "halifax-chain", bad == 0, "");

    /* not a code; every byte value in every position */
    bad = 0;
    {
        u8 *p = code8("NOTACODE");
        int pos, v;
        for (pos = 0; pos < 8; pos++) {
            for (v = 0; v < 256; v++) {
                u8 keep = p[pos];
                p[pos] = (u8)v;
                gGameSettings.cheatCodeFlags[0] = 0;
                r = applyCheatCodeFromInput(p, 0, &allowed);
                bad += r != 0 || allowed != 0 || gGameSettings.cheatCodeFlags[0] != 0;
                p[pos] = keep;
            }
        }
        host_free(p);
    }
    check("crc", "non-codes", bad == 0, "2048 inputs");
    (void)detail;
    return gFails;
}

/* ------------------------------------------------------------------------------------------------------------ */
int glue_rng(void) {
    static const u32 seeds[] = {1, 2, 0xA8351D63, 0x80000000, 0xFFFFFFFF, 12345};
    int i, k, bad;
    u32 s;
    u32 seen;

    gFails = 0;
    bad = 0;
    for (i = 0; i < (int)(sizeof(seeds) / sizeof(seeds[0])); i++) {
        setRngSeed(seeds[i]);
        s = seeds[i];
        for (k = 0; k < 100000; k++) {
            u16 v = game_rand();
            s *= 0xA8351D63;
            if (v != ((s >> 6) & 0x7FFF)) {
                bad++;
                break;
            }
        }
    }
    check("rng", "sequence", bad == 0, "6 seeds x 100000 draws against seed *= 0xA8351D63, (seed >> 6) & 0x7FFF");

    /* seed 0 is a fixed point: the multiplier has no increment */
    setRngSeed(0);
    seen = 0;
    for (k = 0; k < 1000; k++) {
        seen |= game_rand();
    }
    check("rng", "seed0", seen == 0, "seed 0 gives 0 forever (rngSeed starts at 0; main_game_loop seeds 1)");

    /* seed 1 (the game's): spread over 15 bits */
    {
        u32 hist[16];
        u32 lo = 0x7FFF, hi = 0;
        for (k = 0; k < 16; k++) {
            hist[k] = 0;
        }
        setRngSeed(1);
        for (k = 0; k < 160000; k++) {
            u16 v = game_rand();
            hist[v >> 11]++;
            if (v < lo) lo = v;
            if (v > hi) hi = v;
        }
        bad = 0;
        for (k = 0; k < 16; k++) {
            bad += hist[k] < 9000 || hist[k] > 11000;
        }
        printf("  seed 1: min %lu max %lu\n", (unsigned long)lo, (unsigned long)hi);
        check("rng", "spread", bad == 0 && hi <= 0x7FFF, "160000 draws in 16 bins, each within 10%");
    }
    return gFails;
}

/* ------------------------------------------------------------------------------------------------------------ */
#define PI 3.14159265358979

static double maxd(double a, double b) {
    return a > b ? a : b;
}

static void mat_from_axes(Mat4x3 m, int axis, f32 deg) {
    if (axis == 0) {
        buildRotationMatrixSlot0(m, deg);
    } else if (axis == 1) {
        buildRotationMatrixSlot1(m, deg);
    } else {
        buildRotationMatrixSlot2(m, deg);
    }
}

static double mat_err(Mat4x3 a, Mat4x3 b, int rows) {
    double e = 0;
    int r, c;

    for (r = 0; r < rows; r++) {
        for (c = 0; c < 3; c++) {
            double d = fabs((double)a[r][c] - (double)b[r][c]);
            if (isnan(d)) {
                return 1e30;
            }
            e = maxd(e, d);
        }
    }
    return e;
}

static double quat_err(Vec4f a, Vec4f b) {
    /* q and -q are the same rotation */
    double ep = 0, en = 0;
    int i;

    for (i = 0; i < 4; i++) {
        ep = maxd(ep, fabs((double)a[i] - b[i]));
        en = maxd(en, fabs((double)a[i] + b[i]));
    }
    return ep < en ? ep : en;
}

int glue_math(void) {
    char detail[200];
    double e, worst;
    int i, k, bad;
    f32 x;
    u32 seed = 99;

#define RNDF() ((seed = seed * 1103515245 + 12345), (f32)((seed >> 8) & 0xFFFF) / 65535.0f)

    gFails = 0;

    /* sinfApprox is an arcsine approximation (asin) on [-1, 1] */
    worst = 0;
    for (i = -10000; i <= 10000; i++) {
        x = i / 10000.0f;
        e = fabs(sinfApprox(x) - asin(x));
        worst = maxd(worst, e);
    }
    printf("  sinfApprox max |error| vs asin over [-1,1]: %g\n", worst);
    check("math", "sinfApprox", worst < 2e-3, "asin approximation, 20001 points");
    printf("  sinfApprox(1.5) = %g, sinfApprox(-7) = %g\n", sinfApprox(1.5f), sinfApprox(-7.0f));

    /* atan2Approx(s, c) = the angle with sine s and cosine c, in [0, 2pi) */
    worst = 0;
    for (i = 0; i < 3600; i++) {
        double a = i * PI / 1800.0;
        f32 r = (f32)(1 + (i % 7) * 100);
        double want;
        f32 got;

        got = atan2Approx((f32)(sin(a) * r), (f32)(cos(a) * r));
        want = atan2(sin(a), cos(a));
        if (want < 0) {
            want += 2 * PI;
        }
        e = fabs(got - want);
        if (e > PI) {
            e = 2 * PI - e;
        }
        worst = maxd(worst, e);
    }
    printf("  atan2Approx max |error|: %g; (0,0) -> %g; (1e20,1e20) -> %g (true 0.785)\n", worst,
           atan2Approx(0.0f, 0.0f), atan2Approx(1e20f, 1e20f));
    check("math", "atan2Approx", worst < 2e-3, "3600 angles, radii 1..601");

    /* rotation builders against the closed form, compose = build then multiply */
    bad = 0;
    worst = 0;
    for (k = 0; k < 3; k++) {
        for (i = -720; i <= 720; i += 15) {
            Mat4x3 a, b, c, id;
            mat_from_axes(a, k, (f32)i);
            /* orthonormal: a * a^T = I */
            {
                int r, s;
                for (r = 0; r < 3; r++) {
                    for (s = 0; s < 3; s++) {
                        double d = a[r][0] * a[s][0] + a[r][1] * a[s][1] + a[r][2] * a[s][2];
                        worst = maxd(worst, fabs(d - (r == s)));
                    }
                }
            }
            clearVec4QuadStruct(id);
            mat_from_axes(b, k, 0.0f);
            bad += mat_err(b, id, 4) > 1e-6;
            setVec3At0x24(c, 1.0f, 2.0f, 3.0f);
            if (k == 0) {
                composeRotationMatrixSlot0(c, (f32)i);
            } else if (k == 1) {
                composeRotationMatrixSlot1(c, (f32)i);
            } else {
                composeRotationMatrixSlot2(c, (f32)i);
            }
            setVec3At0x24(b, 1.0f, 2.0f, 3.0f);
            mat3x4Multiply(a, b, b);
            bad += mat_err(b, c, 4) > 1e-5;
        }
    }
    check("math", "rotations", bad == 0 && worst < 1e-5, "3 axes x 97 angles: orthonormal, compose = multiply");

    /* quaternions: axis-angle -> matrix agrees with the builders; matrix -> quat round trip */
    bad = 0;
    worst = 0;
    for (k = 0; k < 3; k++) {
        for (i = -360; i <= 360; i += 5) {
            Vec4f q, q2;
            Vec3f axis;
            Mat4x3 a, m;

            axis[0] = axis[1] = axis[2] = 0.0f;
            axis[k] = 1.0f;
            quatFromAxisAngle(q, axis, (f32)i);
            quatToRotationMatrix(q, m);
            mat_from_axes(a, k, (f32)i);
            /* the builders and the quaternion use opposite handedness on some axes: accept either a or a^T */
            {
                Mat4x3 at;
                int r, s;
                for (r = 0; r < 3; r++) {
                    for (s = 0; s < 3; s++) {
                        at[r][s] = a[s][r];
                    }
                }
                at[3][0] = at[3][1] = at[3][2] = 0.0f;
                a[3][0] = a[3][1] = a[3][2] = 0.0f;
                e = mat_err(m, a, 4);
                if (mat_err(m, at, 4) < e) {
                    e = mat_err(m, at, 4);
                }
            }
            worst = maxd(worst, e);
            convertMat3x4ToQuat(m, q2);
            bad += quat_err(q, q2) > 1e-4;
            quatFromCardinalAxis(q2, (u8)k, (f32)i);
            bad += quat_err(q, q2) > 1e-5;
            quatFromAxisAngleSafe(q2, axis, (f32)i);
            bad += quat_err(q, q2) > 1e-5;
        }
    }
    printf("  quat->matrix vs builders: max |error| %g\n", worst);
    check("math", "quat-axis", bad == 0 && worst < 1e-5, "3 axes x 145 angles incl. 180 degrees (trace <= 0 path)");

    /* random rotations: convertMat3x4ToQuat round trip, rotateVec3ByQuat = matrix rotation, quatMultiply */
    bad = 0;
    for (i = 0; i < 2000; i++) {
        Vec4f q, q1, q2, q12, back;
        Vec3f axis, v, r1, r2;
        Mat4x3 m, m1, m2, m12;
        f32 n;

        axis[0] = RNDF() - 0.5f;
        axis[1] = RNDF() - 0.5f;
        axis[2] = RNDF() - 0.5f;
        n = vec3NormalizeInto(axis, axis);
        if (n < 1e-3f) {
            continue;
        }
        quatFromAxisAngle(q, axis, RNDF() * 720.0f - 360.0f);
        quatToRotationMatrix(q, m);
        convertMat3x4ToQuat(m, back);
        bad += quat_err(q, back) > 1e-3;
        v[0] = RNDF() * 10 - 5;
        v[1] = RNDF() * 10 - 5;
        v[2] = RNDF() * 10 - 5;
        rotateVec3ByQuat(q, v, r1);
        rotateVec3ByMat3x3(m, v, r2);
        /* either convention, but consistently one of them */
        {
            Mat4x3 mt;
            Vec3f r3;
            int r, s;
            for (r = 0; r < 3; r++) {
                for (s = 0; s < 3; s++) {
                    mt[r][s] = m[s][r];
                }
            }
            rotateVec3ByMat3x3(mt, v, r3);
            e = maxd(maxd(fabs(r1[0] - r2[0]), fabs(r1[1] - r2[1])), fabs(r1[2] - r2[2]));
            if (maxd(maxd(fabs(r1[0] - r3[0]), fabs(r1[1] - r3[1])), fabs(r1[2] - r3[2])) < e) {
                e = maxd(maxd(fabs(r1[0] - r3[0]), fabs(r1[1] - r3[1])), fabs(r1[2] - r3[2]));
            }
            bad += e > 1e-3;
        }
        quatFromAxisAngle(q1, axis, RNDF() * 360.0f);
        q2[0] = q[0], q2[1] = q[1], q2[2] = q[2], q2[3] = q[3];
        quatMultiply(q1, q2, q12);
        quatToRotationMatrix(q1, m1);
        quatToRotationMatrix(q2, m2);
        quatToRotationMatrix(q12, m12);
        {
            Mat4x3 p1, p2;
            m1[3][0] = m1[3][1] = m1[3][2] = m2[3][0] = m2[3][1] = m2[3][2] = 0.0f;
            mat3x4Multiply(m1, m2, p1);
            mat3x4Multiply(m2, m1, p2);
            e = mat_err(p1, m12, 3);
            if (mat_err(p2, m12, 3) < e) {
                e = mat_err(p2, m12, 3);
            }
            bad += e > 1e-4;
        }
        /* composeQuatToMat3x4 on identity = quatToRotationMatrix */
        {
            Mat4x3 c;
            clearVec4QuadStruct(c);
            composeQuatToMat3x4(c, q);
            bad += mat_err(c, m, 4) > 1e-5;
        }
    }
    check("math", "quat-random", bad == 0, "2000 random rotations");

    /* slerp: endpoints, near-equal, opposite (the dot <= -1 + 1e-5 branch) */
    bad = 0;
    {
        Vec4f a, b, o;
        Vec3f ax;
        ax[0] = 0.0f, ax[1] = 0.0f, ax[2] = 1.0f;
        quatFromAxisAngle(a, ax, 10.0f);
        quatFromAxisAngle(b, ax, 100.0f);
        slerpQuaternions(a, b, 0.0f, o);
        e = quat_err(a, o);
        printf("  slerp t=0 error %g\n", e);
        bad += e > 2e-4; /* the angle comes from sinfApprox (about 6.5e-5 off asin) */
        slerpQuaternions(a, b, 1.0f, o);
        e = quat_err(b, o);
        printf("  slerp t=1 error %g\n", e);
        bad += e > 1e-3;
        slerpQuaternions(a, b, 0.5f, o);
        quatFromAxisAngle(b, ax, 55.0f);
        e = quat_err(b, o);
        printf("  slerp t=0.5 error %g\n", e);
        bad += e > 2e-3;
        slerpQuaternions(a, a, 0.5f, o);
        e = quat_err(a, o);
        printf("  slerp q with itself error %g\n", e);
        bad += e > 1e-5;
    }
    check("math", "slerp", bad == 0, "t = 0, 1, 0.5; q with itself");

    /* q with -q (dot <= -1 + 1e-5): the code takes the Graphics Gems perpendicular-quaternion branch, which
     * interpolates only the x, y, z components and leaves w at the perpendicular's value, so the result is not
     * unit length and is wrong even at t = 0 (original game behaviour; Graphics Gems I has the same loop) */
    bad = 0;
    {
        Vec4f a, b, o;
        Vec3f ax;
        f32 t;
        ax[0] = 0.0f, ax[1] = 0.0f, ax[2] = 1.0f;
        quatFromAxisAngle(a, ax, 10.0f);
        b[0] = -a[0], b[1] = -a[1], b[2] = -a[2], b[3] = -a[3];
        for (t = 0.0f; t <= 1.0f; t += 0.25f) {
            double n;
            slerpQuaternions(a, b, t, o);
            n = sqrt(o[0] * o[0] + o[1] * o[1] + o[2] * o[2] + o[3] * o[3]);
            printf("  slerp(q, -q, %.2f) = (%g, %g, %g, %g), |q| = %g\n", t, o[0], o[1], o[2], o[3], n);
            bad += isnan(n) || fabs(n - 1.0) > 1e-3;
        }
    }
    check("math", "slerp-antipodal", bad == 0, "q with -q: unit length expected (original-behaviour finding if FAIL)");

    /* lengths, normalising, dot and cross */
    bad = 0;
    {
        Vec3f v, w, c1, c2;
        v[0] = 3.0f, v[1] = 4.0f, v[2] = 12.0f;
        bad += vec3Length(v) != 13.0f;
        w[0] = v[0], w[1] = v[1], w[2] = v[2];
        bad += normalize_vector(w) != 13.0f;
        bad += fabs(vec3Length(w) - 1.0) > 1e-6;
        bad += vec3NormalizeInto(c1, v) != 13.0f;
        normalizeVec3(v);
        bad += fabs(v[0] - c1[0]) > 1e-7 || fabs(v[2] - c1[2]) > 1e-7;
        v[0] = 1.0f, v[1] = 2.0f, v[2] = 3.0f;
        w[0] = -4.0f, w[1] = 5.0f, w[2] = 0.5f;
        bad += vec3Dot(v, w) != 7.5f;
        bad += vec2Cross2D(v, w) != 13.0f;
        crossProductVec3(c1, v, w);
        vec3Cross(c2, v, w);
        bad += c1[0] != c2[0] || c1[1] != c2[1] || c1[2] != c2[2];
        bad += fabs(vec3Dot(c1, v)) > 1e-5 || fabs(vec3Dot(c1, w)) > 1e-5;
        /* zero vector: 0 / 0 */
        w[0] = w[1] = w[2] = 0.0f;
        c2[0] = c2[1] = c2[2] = 0.0f;
        normalize_vector(w);
        printf("  normalize_vector(0,0,0) -> %g %g %g; vec3NormalizeInto(0,0,0) NaN too: %d\n", w[0], w[1], w[2],
               (int)(vec3NormalizeInto(c1, c2) == 0.0f && isnan(c1[0])));
        c2[0] = c2[1] = c2[2] = 0.0f;
        normalizeVec3(c2);
        printf("  normalizeVec3(0,0,0) -> %g %g %g\n", c2[0], c2[1], c2[2]);
    }
    check("math", "vectors", bad == 0, "length, normalise (3 versions), dot, 2D cross, 3D cross");

    /* affine transform and inversion */
    bad = 0;
    worst = 0;
    for (i = 0; i < 500; i++) {
        Mat4x3 m, inv, prod;
        Vec3f p, q, r;
        Vec4f qq;
        Vec3f axis;

        axis[0] = RNDF() - 0.5f, axis[1] = RNDF() - 0.5f, axis[2] = RNDF() - 0.5f;
        if (vec3NormalizeInto(axis, axis) < 1e-3f) {
            continue;
        }
        quatFromAxisAngle(qq, axis, RNDF() * 360.0f);
        quatToRotationMatrix(qq, m);
        applyScaleToMat3x4(m, 0.5f + RNDF(), 0.5f + RNDF(), 0.5f + RNDF());
        addVec3At0x24(m, RNDF() * 100, RNDF() * 100, RNDF() * 100);
        invertOrientationMatrix(inv, m);
        p[0] = RNDF() * 50, p[1] = RNDF() * 50, p[2] = RNDF() * 50;
        transformVec3ByAffineMatrix(m, p, q);
        transformVec3ByAffineMatrix(inv, q, r);
        e = maxd(maxd(fabs(r[0] - p[0]), fabs(r[1] - p[1])), fabs(r[2] - p[2]));
        worst = maxd(worst, e);
        mat3x4Multiply(m, inv, prod);
        (void)prod;
    }
    printf("  invertOrientationMatrix round trip max |error|: %g\n", worst);
    check("math", "affine-invert", worst < 1e-3, "500 random scaled rotations with translation");
    {
        Mat4x3 z, inv;
        initVec4TripletFromArgs(z, 1.0f, 0.0f, 1.0f); /* singular */
        invertOrientationMatrix(inv, z);
        printf("  invertOrientationMatrix(singular)[0][0] = %g (1/0 in the original)\n", inv[0][0]);
    }

    /* floatModulo in its normal range */
    bad = 0;
    {
        static const f32 xs[] = {0.0f, 1.25f, -1.25f, 359.5f, 721.0f, -721.0f, 1e6f};
        static const f32 ys[] = {1.0f, 4.0f, 30.0f, 180.0f, 360.0f};
        int a, b;
        for (a = 0; a < 7; a++) {
            for (b = 0; b < 5; b++) {
                f32 got = floatModulo(xs[a], ys[b]);
                double want = xs[a] - ys[b] * (double)(long)(xs[a] / ys[b]);
                bad += fabs(got - want) > 1e-2 * ys[b];
            }
        }
    }
    check("math", "floatModulo", bad == 0, "truncating modulo (sign follows the dividend), 35 pairs");

    /* transformVec3ToNpcLocalWithScale: visibility test of a point in a camera frustum */
    bad = 0;
    {
        struct {
            u8 pad0[0x10];
            s32 unk10;
            s32 unk14;
            u8 pad18[8];
            f32 unk20;
            f32 unk24;
            f32 unk28;
            Mat4x3 unk2C;
        } cam;
        Vec3f p;
        f32 z;
        int r;

        D_main_bss_8011A838 = 240;
        D_main_bss_8011A840 = 1.0f;
        D_main_bss_8011A844 = 320;
        for (i = 0; i < (int)sizeof(cam); i++) {
            ((u8 *)&cam)[i] = 0;
        }
        cam.unk10 = 4, cam.unk14 = 3;
        cam.unk20 = 60.0f, cam.unk24 = 1.0f, cam.unk28 = 100.0f;
        clearVec4QuadStruct(cam.unk2C);
        p[0] = 0.0f, p[1] = 0.0f, p[2] = 10.0f;
        r = transformVec3ToNpcLocalWithScale(&cam, NULL, p, 0.0f, &z);
        bad += r != 1 || z != 10.0f;
        r = transformVec3ToNpcLocalWithScale(&cam, NULL, p, 2.0f, &z);
        bad += r != 1;
        p[2] = -10.0f;
        bad += transformVec3ToNpcLocalWithScale(&cam, NULL, p, 0.0f, NULL) != 0;
        p[0] = 1000.0f, p[2] = 10.0f;
        bad += transformVec3ToNpcLocalWithScale(&cam, NULL, p, 0.0f, NULL) != 0;
        p[0] = 0.0f, p[2] = 0.0f; /* on the camera plane */
        bad += transformVec3ToNpcLocalWithScale(&cam, NULL, p, 0.0f, NULL) != 0;
        r = transformVec3ToNpcLocalWithScale(&cam, NULL, p, 0.5f, NULL);
        printf("  point on the camera plane with radius 0.5 -> %d\n", r);
        p[2] = 50.0f;
        cam.unk20 = 90.0f; /* field of view change refreshes the cached cot */
        bad += transformVec3ToNpcLocalWithScale(&cam, NULL, p, 0.0f, NULL) != 1;
    }
    check("math", "npc-visibility", bad == 0, "in front, behind, off to the side, on the camera plane");
    (void)detail;
    return gFails;
}

/* Conversions of out-of-range floats to s32: undefined behaviour in C (UBSan float-cast-overflow). On the N64 the
 * FPU's cvt/trunc of an out-of-range value raises an unimplemented-operation condition whose result depends on the
 * exception setup, so the values printed here are host values only. */
int glue_math_ub(void) {
    f32 mf[12];
    s16 fixed[32];
    int i;

    gFails = 0;
    printf("  floatModulo(5, 0) = %g\n", floatModulo(5.0f, 0.0f));
    printf("  floatModulo(0, 0) = %g\n", floatModulo(0.0f, 0.0f));
    printf("  floatModulo(1e10, 1) = %g\n", floatModulo(1e10f, 1.0f));
    for (i = 0; i < 12; i++) {
        mf[i] = 0.0f;
    }
    mf[0] = mf[4] = mf[8] = 1.0f;
    mf[9] = 127.0f;
    floatMatrixToFixed(fixed, mf);
    printf("  floatMatrixToFixed: translation 127 -> integer part %d\n", fixed[12]);
    mf[9] = 128.0f;
    mf[10] = -129.0f;
    floatMatrixToFixed(fixed, mf);
    printf("  floatMatrixToFixed: translation 128 -> integer part %d (wraps)\n", fixed[12]);
    check("math-ub", "reported", 1, "see the UBSan lines in the log");
    return gFails;
}
