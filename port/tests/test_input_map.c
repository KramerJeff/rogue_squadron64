#include "PR/ultratypes.h"
#include <PR/os_cont.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../src/input/input.h"
#include "../src/overlay.h"
#include "../src/os/os_internal.h"
#include "../src/os/si.h"

#undef errno

static int failures;

static void check(int ok, const char *what) {
    if (!ok) {
        fprintf(stderr, "FAIL: %s\n", what);
        failures++;
    }
}

static OSContPad map(const RS64InputState *in) {
    OSContPad out;
    memset(&out, 0x55, sizeof(out));
    rs64_input_map(in, &out);
    return out;
}

static void neutral_gives_nothing(void) {
    RS64InputState in;
    OSContPad out;
    memset(&in, 0, sizeof(in));
    out = map(&in);
    check(out.button == 0, "neutral: no buttons");
    check(out.stick_x == 0 && out.stick_y == 0, "neutral: stick centred");
}

static void pad_button(u32 bit, u16 expect, const char *what) {
    RS64InputState in;
    OSContPad out;
    memset(&in, 0, sizeof(in));
    in.buttons = bit;
    out = map(&in);
    if (out.button != expect) {
        fprintf(stderr, "FAIL: pad %s gives 0x%04x, want 0x%04x\n", what, out.button, expect);
        failures++;
    }
    check(out.stick_x == 0 && out.stick_y == 0, "pad button leaves the stick centred");
}

static void key(u32 bit, u16 expect, s8 x, s8 y, const char *what) {
    RS64InputState in;
    OSContPad out;
    memset(&in, 0, sizeof(in));
    in.keys = bit;
    out = map(&in);
    if (out.button != expect || out.stick_x != x || out.stick_y != y) {
        fprintf(stderr, "FAIL: key %s gives 0x%04x %d,%d, want 0x%04x %d,%d\n", what, out.button, out.stick_x,
                out.stick_y, expect, x, y);
        failures++;
    }
}

static void pad_buttons(void) {
    pad_button(RS64_PAD_A, A_BUTTON, "A");
    pad_button(RS64_PAD_B, B_BUTTON, "B");
    pad_button(RS64_PAD_START, START_BUTTON, "START");
}

static void test_dpad_maps_to_n64_dpad(void) {
    pad_button(RS64_PAD_DPAD_UP, U_JPAD, "dpad up");
    pad_button(RS64_PAD_DPAD_DOWN, D_JPAD, "dpad down");
    pad_button(RS64_PAD_DPAD_LEFT, L_JPAD, "dpad left");
    pad_button(RS64_PAD_DPAD_RIGHT, R_JPAD, "dpad right");
}

static void test_lb_maps_to_l(void) {
    pad_button(RS64_PAD_LB, L_TRIG, "LB");
}

static void test_unmapped_buttons_do_nothing(void) {
    pad_button(RS64_PAD_X | RS64_PAD_Y | RS64_PAD_RB | RS64_PAD_BACK, 0, "X, Y, RB and BACK");
}

static void toggle_step(u32 buttons, u32 keys, int expect_on, const char *what) {
    RS64InputState in;
    OSContPad out;
    memset(&in, 0, sizeof(in));
    in.buttons = buttons;
    in.keys = keys;
    out = map(&in);
    check(out.button == 0, "the display toggle sets no N64 button");
    check(rs64_overlay_on() == expect_on, what);
}

static void test_select_toggles_overlay(void) {
    int start;
    toggle_step(0, 0, rs64_overlay_on(), "release first");
    start = rs64_overlay_on();
    toggle_step(RS64_PAD_BACK, 0, !start, "pressing Select flips the display");
    toggle_step(RS64_PAD_BACK, 0, !start, "holding Select does not flip it again");
    toggle_step(0, 0, !start, "releasing Select changes nothing");
    toggle_step(RS64_PAD_BACK, 0, start, "pressing Select again flips it back");
    toggle_step(0, 0, start, "release");
}

static void test_f3_toggles_overlay(void) {
    int start;
    toggle_step(0, 0, rs64_overlay_on(), "release first");
    start = rs64_overlay_on();
    toggle_step(0, RS64_KEY_F3, !start, "pressing F3 flips the display");
    toggle_step(0, RS64_KEY_F3, !start, "holding F3 does not flip it again");
    toggle_step(RS64_PAD_BACK, RS64_KEY_F3, !start, "Select while F3 is held does not flip it");
    toggle_step(0, 0, !start, "release");
    toggle_step(0, RS64_KEY_F3, start, "pressing F3 again flips it back");
    toggle_step(0, 0, start, "release");
}

static void triggers(void) {
    RS64InputState in;
    OSContPad out;
    memset(&in, 0, sizeof(in));
    in.lt = 32767;
    out = map(&in);
    check(out.button == Z_TRIG, "left trigger gives Z");
    in.lt = 0;
    in.rt = 32767;
    out = map(&in);
    check(out.button == R_TRIG, "right trigger gives R");
    in.rt = 16000;
    out = map(&in);
    check(out.button == 0, "right trigger under half travel gives nothing");
    in.rt = 0;
    in.lt = 17000;
    out = map(&in);
    check(out.button == Z_TRIG, "left trigger past half travel gives Z");
}

static void right_stick(void) {
    RS64InputState in;
    OSContPad out;
    memset(&in, 0, sizeof(in));
    in.ry = -32768;
    out = map(&in);
    check(out.button == U_CBUTTONS, "right stick up gives C up");
    in.ry = 32767;
    out = map(&in);
    check(out.button == D_CBUTTONS, "right stick down gives C down");
    in.ry = 0;
    in.rx = -32768;
    out = map(&in);
    check(out.button == L_CBUTTONS, "right stick left gives C left");
    in.rx = 32767;
    out = map(&in);
    check(out.button == R_CBUTTONS, "right stick right gives C right");
    in.rx = 15000;
    out = map(&in);
    check(out.button == 0, "right stick under half deflection gives nothing");
    check(out.stick_x == 0 && out.stick_y == 0, "right stick leaves the N64 stick centred");
}

static void left_stick(void) {
    RS64InputState in;
    OSContPad out;
    memset(&in, 0, sizeof(in));
    in.lx = 32767;
    out = map(&in);
    check(out.stick_x == 80 && out.stick_y == 0, "full right gives stick_x 80");
    in.lx = -32768;
    out = map(&in);
    check(out.stick_x == -80, "full left gives stick_x -80");
    in.lx = 0;
    in.ly = -32768;
    out = map(&in);
    check(out.stick_y == 80 && out.stick_x == 0, "full up gives stick_y 80");
    in.ly = 32767;
    out = map(&in);
    check(out.stick_y == -80, "full down gives stick_y -80");
    in.lx = -32768;
    in.ly = -32768;
    out = map(&in);
    check(out.stick_x >= -80 && out.stick_x <= 80 && out.stick_y >= -80 && out.stick_y <= 80,
          "full square diagonal stays within 80");
    check(out.stick_x < 0 && out.stick_y > 0, "up-left diagonal points up and left");
    in.lx = 23170;
    in.ly = 23170;
    out = map(&in);
    check(out.stick_x > 0 && out.stick_x <= 80 && out.stick_y < 0 && out.stick_y >= -80,
          "round-gate diagonal stays within 80");
    check(out.button == 0, "left stick gives no buttons");
}

static void dead_zone(void) {
    RS64InputState in;
    OSContPad out;
    memset(&in, 0, sizeof(in));
    in.lx = 8000;
    in.ly = -8000;
    out = map(&in);
    check(out.stick_x == 0 && out.stick_y == 0, "stick at the dead zone edge gives 0");
    in.lx = -7999;
    in.ly = 3000;
    out = map(&in);
    check(out.stick_x == 0 && out.stick_y == 0, "stick inside the dead zone gives 0");
    in.lx = 9000;
    in.ly = 0;
    out = map(&in);
    check(out.stick_x > 0 && out.stick_x < 10, "stick just past the dead zone gives a small value");
}

static void keys(void) {
    key(RS64_KEY_X, A_BUTTON, 0, 0, "X");
    key(RS64_KEY_C, B_BUTTON, 0, 0, "C");
    key(RS64_KEY_A, Z_TRIG, 0, 0, "A");
    key(RS64_KEY_S, R_TRIG, 0, 0, "S");
    key(RS64_KEY_I, U_CBUTTONS, 0, 0, "I");
    key(RS64_KEY_J, L_CBUTTONS, 0, 0, "J");
    key(RS64_KEY_K, D_CBUTTONS, 0, 0, "K");
    key(RS64_KEY_L, R_CBUTTONS, 0, 0, "L");
    key(RS64_KEY_ENTER, START_BUTTON, 0, 0, "Enter");
    key(RS64_KEY_UP, 0, 0, 80, "up");
    key(RS64_KEY_DOWN, 0, 0, -80, "down");
    key(RS64_KEY_LEFT, 0, -80, 0, "left");
    key(RS64_KEY_RIGHT, 0, 80, 0, "right");
    key(RS64_KEY_LEFT | RS64_KEY_RIGHT, 0, 0, 0, "left and right");
    key(RS64_KEY_UP | RS64_KEY_RIGHT, 0, 80, 80, "up and right");
}

static void keys_and_pad_combine(void) {
    RS64InputState in;
    OSContPad out;
    memset(&in, 0, sizeof(in));
    in.buttons = RS64_PAD_A;
    in.keys = RS64_KEY_C | RS64_KEY_UP;
    in.lx = 32767;
    out = map(&in);
    check(out.button == (A_BUTTON | B_BUTTON), "keyboard buttons are added to the pad's");
    check(out.stick_x == 80 && out.stick_y == 80, "arrows set their axis, the pad keeps the other");
}

static void poll_without_device_is_connected_and_neutral(void) {
    OSContPad out;
    memset(&out, 0x55, sizeof(out));
    rs64_input_poll(&out);
    check(out.button == 0 && out.stick_x == 0 && out.stick_y == 0, "poll with no device is neutral");
    check(out.errno == 0, "poll with no device keeps the pad connected");
}

static void pressing_a(OSContPad *out) {
    out->button = A_BUTTON;
    out->stick_x = 12;
    out->stick_y = -34;
    out->errno = CONT_NO_RESPONSE_ERROR;
}

static void read_data_fills_port_0_from_the_hook(void) {
    OSContPad pads[MAXCONTROLLERS];
    int i;
    rs64_cont_read_hook = pressing_a;
    memset(pads, 0x55, sizeof(pads));
    osContGetReadData(pads);
    check(pads[0].button == A_BUTTON && pads[0].stick_x == 12 && pads[0].stick_y == -34, "port 0 comes from the hook");
    check(pads[0].errno == 0, "port 0 stays connected whatever the hook says");
    for (i = 1; i < MAXCONTROLLERS; i++) {
        check(pads[i].errno == CONT_NO_RESPONSE_ERROR && pads[i].button == 0, "ports 1-3 do not respond");
    }
    rs64_cont_read_hook = NULL;
    memset(pads, 0x55, sizeof(pads));
    osContGetReadData(pads);
    check(pads[0].errno == 0 && pads[0].button == 0 && pads[0].stick_x == 0, "no hook: port 0 connected and neutral");
}

int main(void) {
    neutral_gives_nothing();
    pad_buttons();
    test_dpad_maps_to_n64_dpad();
    test_lb_maps_to_l();
    test_unmapped_buttons_do_nothing();
    test_select_toggles_overlay();
    test_f3_toggles_overlay();
    triggers();
    right_stick();
    left_stick();
    dead_zone();
    keys();
    keys_and_pad_combine();
    poll_without_device_is_connected_and_neutral();
    read_data_fills_port_0_from_the_hook();
    if (failures != 0) {
        return 1;
    }
    printf("test_input_map: ok\n");
    return 0;
}
