#include <math.h>
#include <stdio.h>

#include "../src/present.h"
#include "../src/settings.h"
#include "../src/widescreen.h"

static int failures;

static void check(int ok, const char *what) {
    if (!ok) {
        fprintf(stderr, "FAIL: %s\n", what);
        failures++;
    }
}

static int near(float a, float b) {
    return fabsf(a - b) < 1e-5f;
}

static void hud(int x, float aspect, int want, const char *what) {
    int got = rs64_widescreen_hud_x(x, aspect);

    if (got != want) {
        fprintf(stderr, "FAIL: %s: x %d at %f gives %d, want %d\n", what, x, aspect, got, want);
        failures++;
    }
}

static void test_aspect_values(void) {
    check(near(rs64_widescreen_aspect(RS64_WIDE_OFF, 2400, 1080), 4.0f / 3.0f), "off is 4:3");
    check(near(rs64_widescreen_aspect(RS64_WIDE_16_9, 2400, 1080), 16.0f / 9.0f), "16:9 is 16:9");
    check(near(rs64_widescreen_aspect(RS64_WIDE_FILL, 2400, 1080), 2400.0f / 1080.0f), "fill follows the screen");
}

static void test_x_scale_values(void) {
    check(near(rs64_widescreen_x_scale(4.0f / 3.0f), 1.0f), "4:3 x scale is 1");
    check(near(rs64_widescreen_x_scale(16.0f / 9.0f), 0.75f), "16:9 x scale is 0.75");
}

static void test_hud_left_item_moves_left(void) {
    hud(10, 16.0f / 9.0f, -43, "left item at 16:9");
}

static void test_hud_right_item_moves_right(void) {
    hud(300, 16.0f / 9.0f, 353, "right item at 16:9");
}

static void test_hud_fill_thor_shift(void) {
    hud(10, 2400.0f / 1080.0f, -97, "left item at Thor fill");
}

static void test_hud_centre_item_stays(void) {
    hud(160, 16.0f / 9.0f, 160, "centre item at 16:9");
    hud(160, 2400.0f / 1080.0f, 160, "centre item at Thor fill");
}

static void test_off_changes_nothing(void) {
    int x;

    for (x = 0; x < 320; x++) {
        if (rs64_widescreen_hud_x(x, 4.0f / 3.0f) != x) {
            fprintf(stderr, "FAIL: off moves x %d\n", x);
            failures++;
        }
    }
    check(rs64_widescreen_x_scale(rs64_widescreen_aspect(RS64_WIDE_OFF, 2400, 1080)) == 1.0f, "off x scale is exactly 1");
}

int main(void) {
    test_aspect_values();
    test_x_scale_values();
    test_hud_left_item_moves_left();
    test_hud_right_item_moves_right();
    test_hud_fill_thor_shift();
    test_hud_centre_item_stays();
    test_off_changes_nothing();
    if (failures != 0) {
        return 1;
    }
    printf("test_widescreen: ok\n");
    return 0;
}
