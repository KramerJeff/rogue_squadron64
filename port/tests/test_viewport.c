#include <stdio.h>

#include "../src/present.h"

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

int main(void) {
    test_wide_screens_get_side_bars();
    test_square_screen_gets_top_and_bottom_bars();
    test_exact_4_3_fills_the_screen();
    test_empty_surface_gives_empty_viewport();
    if (failures != 0) {
        return 1;
    }
    printf("test_viewport: ok\n");
    return 0;
}
