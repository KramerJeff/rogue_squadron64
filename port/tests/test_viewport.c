#include <stdio.h>

#include "../src/present.h"
#include "../src/settings.h"

static int failures;

static void expect(int w, int h, int x, int y, int vw, int vh) {
    int gx = -1;
    int gy = -1;
    int gw = -1;
    int gh = -1;

    rs64_viewport_4_3(w, h, &gx, &gy, &gw, &gh);
    if (gx != x || gy != y || gw != vw || gh != vh) {
        fprintf(stderr, "FAIL: %dx%d gives %d,%d %dx%d, want %d,%d %dx%d\n", w, h, gx, gy, gw, gh, x, y, vw, vh);
        failures++;
    }
}

static void test_wide_screens_get_side_bars(void) {
    expect(2400, 1080, 480, 0, 1440, 1080);
    expect(1920, 1080, 240, 0, 1440, 1080);
}

static void test_square_screen_gets_top_and_bottom_bars(void) {
    expect(1080, 1080, 0, 135, 1080, 810);
}

static void test_exact_4_3_fills_the_screen(void) {
    expect(960, 720, 0, 0, 960, 720);
}

static void test_empty_surface_gives_empty_viewport(void) {
    expect(0, 0, 0, 0, 0, 0);
}

static void expect_aspect(int w, int h, int wide, int x, int y, int vw, int vh) {
    int gx = -1;
    int gy = -1;
    int gw = -1;
    int gh = -1;

    rs64_viewport_aspect(w, h, wide, &gx, &gy, &gw, &gh);
    if (gx != x || gy != y || gw != vw || gh != vh) {
        fprintf(stderr, "FAIL: wide %d %dx%d gives %d,%d %dx%d, want %d,%d %dx%d\n", wide, w, h, gx, gy, gw, gh, x, y, vw, vh);
        failures++;
    }
}

static void test_viewport_16_9_on_thor(void) {
    expect_aspect(2400, 1080, RS64_WIDE_16_9, 240, 0, 1920, 1080);
}

static void test_viewport_fill_on_thor(void) {
    expect_aspect(2400, 1080, RS64_WIDE_FILL, 0, 0, 2400, 1080);
}

static void size_for(int res, int wide, int fw, int fh, int windowed, int dw, int dh, int w, int h);

static void test_fill_in_a_narrow_window_keeps_4_3(void) {
    expect_aspect(800, 1000, RS64_WIDE_FILL, 0, 200, 800, 600);
    size_for(RS64_RES_FULL, RS64_WIDE_FILL, 0, 0, 1, 800, 1000, 800, 600);
    size_for(RS64_RES_N64, RS64_WIDE_FILL, 0, 0, 1, 800, 1000, 320, 240);
}

static void test_viewport_off_matches_4_3(void) {
    static const int sizes[][2] = {{2400, 1080}, {1920, 1080}, {1080, 1080}, {960, 720}, {333, 251}, {0, 0}};
    unsigned i;

    for (i = 0; i < sizeof(sizes) / sizeof(sizes[0]); i++) {
        int x;
        int y;
        int vw;
        int vh;

        rs64_viewport_4_3(sizes[i][0], sizes[i][1], &x, &y, &vw, &vh);
        expect_aspect(sizes[i][0], sizes[i][1], RS64_WIDE_OFF, x, y, vw, vh);
    }
}

static void expect_target(int w, int h, int wide, int tw, int th, int x, int y, int vw, int vh) {
    int gx = -1;
    int gy = -1;
    int gw = -1;
    int gh = -1;

    rs64_viewport_target(w, h, wide, tw, th, &gx, &gy, &gw, &gh);
    if (gx != x || gy != y || gw != vw || gh != vh) {
        fprintf(stderr, "FAIL: target %dx%d wide %d in %dx%d gives %d,%d %dx%d, want %d,%d %dx%d\n", tw, th, wide, w, h, gx, gy,
                gw, gh, x, y, vw, vh);
        failures++;
    }
}

static void test_target_4_3_with_16_9_setting_stays_4_3(void) {
    expect_target(2400, 1080, RS64_WIDE_16_9, 1440, 1080, 480, 0, 1440, 1080);
    expect_target(2400, 1080, RS64_WIDE_FILL, 1440, 1080, 480, 0, 1440, 1080);
    expect_target(2400, 1080, RS64_WIDE_16_9, 320, 240, 480, 0, 1440, 1080);
    expect_target(2400, 1080, RS64_WIDE_FILL, 640, 480, 480, 0, 1440, 1080);
}

static void test_target_wide_fits_its_own_shape(void) {
    expect_target(2400, 1080, RS64_WIDE_16_9, 1920, 1080, 240, 0, 1920, 1080);
    expect_target(2400, 1080, RS64_WIDE_FILL, 2400, 1080, 0, 0, 2400, 1080);
    expect_target(2400, 1080, RS64_WIDE_FILL, 533, 240, 0, 0, 2400, 1080);
    expect_target(2400, 1080, RS64_WIDE_FILL, 1920, 1080, 240, 0, 1920, 1080);
    expect_target(1920, 1080, RS64_WIDE_16_9, 426, 240, 0, 0, 1920, 1080);
}

static void test_target_off_matches_4_3(void) {
    static const int sizes[][2] = {{2400, 1080}, {1920, 1080}, {1080, 1080}, {960, 720}, {333, 251}, {0, 0}};
    static const int targets[][2] = {{1440, 1080}, {320, 240}, {1920, 1080}, {2400, 1080}, {0, 0}};
    unsigned i;
    unsigned j;

    for (i = 0; i < sizeof(sizes) / sizeof(sizes[0]); i++) {
        for (j = 0; j < sizeof(targets) / sizeof(targets[0]); j++) {
            int x;
            int y;
            int vw;
            int vh;

            rs64_viewport_4_3(sizes[i][0], sizes[i][1], &x, &y, &vw, &vh);
            expect_target(sizes[i][0], sizes[i][1], RS64_WIDE_OFF, targets[j][0], targets[j][1], x, y, vw, vh);
        }
    }
}

static void size(int fw, int fh, int windowed, int dw, int dh, int w, int h) {
    int gw = -1;
    int gh = -1;

    rs64_render_size(fw, fh, windowed, dw, dh, &gw, &gh);
    if (gw != w || gh != h) {
        fprintf(stderr, "FAIL: render size %dx%d %d %dx%d gives %dx%d, want %dx%d\n", fw, fh, windowed, dw, dh, gw, gh, w, h);
        failures++;
    }
}

static void test_render_size_follows_the_window(void) {
    size(0, 0, 1, 2400, 1080, 1440, 1080);
    size(0, 0, 1, 960, 720, 960, 720);
    size(0, 0, 1, 333, 251, 333, 249);
    size(0, 0, 1, 300, 200, 320, 240);
    size(0, 0, 1, 0, 0, 320, 240);
    size(0, 0, 1, 1080, 1080, 1080, 810);
}

static void test_render_size_offscreen_and_fixed(void) {
    size(0, 0, 0, 2400, 1080, 320, 240);
    size(640, 480, 1, 2400, 1080, 640, 480);
    size(640, 480, 0, 0, 0, 640, 480);
}

static void size_for(int res, int wide, int fw, int fh, int windowed, int dw, int dh, int w, int h) {
    int gw = -1;
    int gh = -1;

    rs64_render_size_for(res, wide, fw, fh, windowed, dw, dh, &gw, &gh);
    if (gw != w || gh != h) {
        fprintf(stderr, "FAIL: size_for res %d wide %d %dx%d gives %dx%d, want %dx%d\n", res, wide, dw, dh, gw, gh, w, h);
        failures++;
    }
}

static void test_full_thor_is_1440x1080(void) {
    size_for(RS64_RES_FULL, RS64_WIDE_OFF, 0, 0, 1, 2400, 1080, 1440, 1080);
}

static void test_n64_is_320x240(void) {
    size_for(RS64_RES_N64, RS64_WIDE_OFF, 0, 0, 1, 2400, 1080, 320, 240);
}

static void test_n64_wide_is_426x240(void) {
    size_for(RS64_RES_N64, RS64_WIDE_16_9, 0, 0, 1, 2400, 1080, 426, 240);
}

static void test_full_16_9_thor_is_1920x1080(void) {
    size_for(RS64_RES_FULL, RS64_WIDE_16_9, 0, 0, 1, 2400, 1080, 1920, 1080);
}

static void test_full_fill_thor_is_2400x1080(void) {
    size_for(RS64_RES_FULL, RS64_WIDE_FILL, 0, 0, 1, 2400, 1080, 2400, 1080);
}

static void test_n64_fill_thor_is_533x240(void) {
    size_for(RS64_RES_N64, RS64_WIDE_FILL, 0, 0, 1, 2400, 1080, 533, 240);
}

static void test_fixed_size_wins(void) {
    size_for(RS64_RES_N64, RS64_WIDE_FILL, 640, 480, 1, 2400, 1080, 640, 480);
}

static void parse(const char *s, int ok, int w, int h) {
    int gw = -1;
    int gh = -1;
    int r = rs64_render_size_parse(s, &gw, &gh);

    if (r != ok || (ok && (gw != w || gh != h))) {
        fprintf(stderr, "FAIL: parse \"%s\" gives %d %dx%d\n", s, r, gw, gh);
        failures++;
    }
}

static void test_render_size_parse(void) {
    parse("1440x1080", 1, 1440, 1080);
    parse("320x240", 1, 320, 240);
    parse("0x0", 0, 0, 0);
    parse("x240", 0, 0, 0);
    parse("320x", 0, 0, 0);
    parse("319x240", 0, 0, 0);
    parse("8193x240", 0, 0, 0);
    parse("abc", 0, 0, 0);
    parse("320x240junk", 0, 0, 0);
    parse("99999999999x240", 0, 0, 0);
}

static void fit(int w, int h, int x, int y, int vw, int vh) {
    int gx = -1;
    int gy = -1;
    int gw = -1;
    int gh = -1;

    rs64_viewport_fit(w, h, 1240, 1080, &gx, &gy, &gw, &gh);
    if (gx != x || gy != y || gw != vw || gh != vh) {
        fprintf(stderr, "FAIL: fit %dx%d gives %d,%d %dx%d, want %d,%d %dx%d\n", w, h, gx, gy, gw, gh, x, y, vw, vh);
        failures++;
    }
}

static void test_bottom_window_letterboxes_at_1240_1080(void) {
    fit(620, 540, 0, 0, 620, 540);
    fit(1240, 1080, 0, 0, 1240, 1080);
    fit(1000, 540, 190, 0, 620, 540);
    fit(620, 800, 0, 130, 620, 540);
    fit(0, 0, 0, 0, 0, 0);
}

int main(void) {
    test_bottom_window_letterboxes_at_1240_1080();
    test_render_size_follows_the_window();
    test_render_size_offscreen_and_fixed();
    test_render_size_parse();
    test_full_thor_is_1440x1080();
    test_n64_is_320x240();
    test_n64_wide_is_426x240();
    test_full_16_9_thor_is_1920x1080();
    test_full_fill_thor_is_2400x1080();
    test_n64_fill_thor_is_533x240();
    test_fixed_size_wins();
    test_wide_screens_get_side_bars();
    test_square_screen_gets_top_and_bottom_bars();
    test_exact_4_3_fills_the_screen();
    test_empty_surface_gives_empty_viewport();
    test_viewport_16_9_on_thor();
    test_viewport_fill_on_thor();
    test_viewport_off_matches_4_3();
    test_fill_in_a_narrow_window_keeps_4_3();
    test_target_4_3_with_16_9_setting_stays_4_3();
    test_target_wide_fits_its_own_shape();
    test_target_off_matches_4_3();
    if (failures != 0) {
        return 1;
    }
    printf("test_viewport: ok\n");
    return 0;
}
