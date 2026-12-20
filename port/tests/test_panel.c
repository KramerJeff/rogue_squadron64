#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "../src/font.h"
#include "../src/input/input.h"
#include "../src/panel.h"
#include "../src/settings.h"

#undef errno

static int failures;
static int pause_calls;
static int pause_last;
static int pause_ones;
static int pause_zeros;
static int stub_paused;
static int stub_requested;

void rs64_game_request_pause(int pause) {
    stub_requested = pause != 0;
    pause_calls++;
    pause_last = pause;
    if (pause) {
        pause_ones++;
    } else {
        pause_zeros++;
    }
}

int rs64_game_paused(void) {
    return stub_paused;
}

int rs64_game_pause_requested(void) {
    return stub_requested;
}

static void check(int ok, const char *what) {
    if (!ok) {
        fprintf(stderr, "FAIL: %s\n", what);
        failures++;
    }
}

static void feed_state(u32 buttons, u32 keys, s16 lx) {
    RS64InputState s;
    memset(&s, 0, sizeof(s));
    s.buttons = buttons;
    s.keys = keys;
    s.lx = lx;
    rs64_panel_input(&s);
}

static void feed(u32 buttons, u32 keys) {
    feed_state(buttons, keys, 0);
}

static void tap(u32 buttons, u32 keys) {
    feed(buttons, keys);
    feed(0, 0);
}

static void clear_calls(void) {
    pause_calls = 0;
    pause_ones = 0;
    pause_zeros = 0;
    pause_last = -1;
}

static void start(void) {
    feed(0, 0);
    if (rs64_panel_open()) {
        tap(RS64_PAD_B, 0);
    }
    feed(0, 0);
    rs64_settings_set_path(NULL);
    rs64_settings_reset();
    stub_paused = 0;
    stub_requested = 0;
    clear_calls();
}

static void open_panel(void) {
    tap(RS64_PAD_BACK, 0);
}

static void go_to(Rs64Setting s) {
    int i;
    for (i = 0; i < RS64_SET_COUNT && rs64_panel_selected() != (int)s; i++) {
        tap(RS64_PAD_DPAD_DOWN, 0);
    }
}

static void select_opens_and_pauses(void) {
    start();
    feed(RS64_PAD_BACK, 0);
    feed(0, 0);
    check(rs64_panel_open() == 1, "Select opens the panel");
    check(pause_calls == 1 && pause_last == 1, "opening asks for one pause");
}

static void select_again_closes_and_resumes(void) {
    start();
    open_panel();
    clear_calls();
    tap(RS64_PAD_BACK, 0);
    check(rs64_panel_open() == 0, "Select again closes the panel");
    check(pause_calls == 1 && pause_last == 0, "closing resumes the game");
}

static void b_closes(void) {
    start();
    open_panel();
    tap(RS64_PAD_B, 0);
    check(rs64_panel_open() == 0, "B closes the panel");
    open_panel();
    tap(0, RS64_KEY_C);
    check(rs64_panel_open() == 0, "key C closes the panel");
    tap(0, RS64_KEY_F3);
    check(rs64_panel_open() == 1, "F3 opens the panel");
    tap(0, RS64_KEY_F3);
    check(rs64_panel_open() == 0, "F3 closes the panel");
}

static void panel_close_keeps_game_paused_if_it_was(void) {
    start();
    stub_paused = 1;
    stub_requested = 1;
    open_panel();
    check(rs64_panel_open() == 1, "opens while the game is paused");
    clear_calls();
    tap(RS64_PAD_BACK, 0);
    check(rs64_panel_open() == 0, "closes while the game is paused");
    check(pause_zeros == 0, "closing leaves an already paused game paused");
}

static void lagging_pause_still_resumes_on_close(void) {
    start();
    stub_paused = 1;
    open_panel();
    check(rs64_panel_open() == 1, "opens while a resume is still on its way");
    clear_calls();
    tap(RS64_PAD_BACK, 0);
    check(rs64_panel_open() == 0, "closes");
    check(pause_zeros == 1, "the panel resumes the pause it asked for even if the game had not resumed yet");
}

static void held_select_does_not_reopen(void) {
    start();
    feed(RS64_PAD_BACK, 0);
    feed(0, 0);
    check(rs64_panel_open() == 1, "first press opens");
    feed(RS64_PAD_BACK, 0);
    check(rs64_panel_open() == 0, "second press closes");
    feed(RS64_PAD_BACK, 0);
    check(rs64_panel_open() == 0, "holding Select does not reopen");
    check(pause_ones == 1 && pause_zeros == 1, "one pause and one resume");
}

static void down_wraps(void) {
    start();
    open_panel();
    go_to(RS64_SET_FRAME_TIMES);
    check(rs64_panel_selected() == 6, "reached row 6");
    tap(RS64_PAD_DPAD_DOWN, 0);
    check(rs64_panel_selected() == 0, "down from row 6 wraps to row 0");
    tap(0, RS64_KEY_UP);
    check(rs64_panel_selected() == 6, "up from row 0 wraps to row 6");
    tap(0, RS64_KEY_DOWN);
    check(rs64_panel_selected() == 0, "key down moves the selection");
}

static void right_and_a_step_value_left_steps_back(void) {
    start();
    open_panel();
    go_to(RS64_SET_DRAW_DISTANCE);
    tap(RS64_PAD_DPAD_RIGHT, 0);
    check(rs64_settings_get(RS64_SET_DRAW_DISTANCE) == 1, "right steps to 1");
    tap(RS64_PAD_A, 0);
    check(rs64_settings_get(RS64_SET_DRAW_DISTANCE) == 2, "A steps to 2");
    tap(0, RS64_KEY_RIGHT);
    check(rs64_settings_get(RS64_SET_DRAW_DISTANCE) == 0, "key right wraps to 0");
    tap(RS64_PAD_DPAD_LEFT, 0);
    check(rs64_settings_get(RS64_SET_DRAW_DISTANCE) == 2, "left wraps back to 2");
    tap(0, RS64_KEY_X);
    check(rs64_settings_get(RS64_SET_DRAW_DISTANCE) == 0, "key X steps up");
    tap(0, RS64_KEY_LEFT);
    check(rs64_settings_get(RS64_SET_DRAW_DISTANCE) == 2, "key left steps down");
}

static void input_swallowed_until_release_after_close(void) {
    start();
    check(rs64_panel_swallowing() == 0, "closed and released: nothing swallowed");
    feed(RS64_PAD_BACK, 0);
    check(rs64_panel_swallowing() == 1, "swallowing while open");
    feed(0, 0);
    feed(RS64_PAD_B, 0);
    check(rs64_panel_open() == 0, "B closes");
    check(rs64_panel_swallowing() == 1, "still swallowing while B is held");
    feed(0, RS64_KEY_UP);
    check(rs64_panel_swallowing() == 1, "still swallowing while a key is held");
    feed_state(0, 0, 20000);
    check(rs64_panel_swallowing() == 1, "still swallowing while the stick is pushed");
    feed_state(0, 0, 3000);
    check(rs64_panel_swallowing() == 0, "released: input reaches the game again");
}

static void lines_show_values(void) {
    char lines[RS64_PANEL_LINES][RS64_PANEL_COLUMNS + 1];
    size_t n;
    start();
    open_panel();
    go_to(RS64_SET_RESOLUTION);
    tap(RS64_PAD_B, 0);
    rs64_settings_set(RS64_SET_WIDESCREEN, RS64_WIDE_16_9);
    rs64_panel_lines(lines);
    n = strlen(lines[3]);
    check(strcmp(lines[0], "SETTINGS") == 0, "row 0 is the title");
    check(strstr(lines[3], "WIDESCREEN") != NULL, "line 3 names widescreen");
    check(n == RS64_PANEL_COLUMNS && strcmp(lines[3] + n - 4, "16:9") == 0, "line 3 ends 16:9");
    check(strcmp(lines[RS64_PANEL_LINES - 1], "SELECT OR B TO CLOSE") == 0, "last row is the hint");
    check(strncmp(lines[1], "> ", 2) == 0 && strncmp(lines[2], "  ", 2) == 0, "the selected row has the marker");
}

static void restart_note_for_hd(void) {
    char lines[RS64_PANEL_LINES][RS64_PANEL_COLUMNS + 1];
    start();
    rs64_panel_lines(lines);
    check(strstr(lines[6], "RESTART") == NULL, "no restart note while HD matches startup");
    rs64_settings_set(RS64_SET_HD_TEXTURES, 1);
    rs64_panel_lines(lines);
    check(strstr(lines[6], "HD TEXTURES") != NULL, "line 6 is HD textures");
    check(strstr(lines[6], "RESTART") != NULL, "line 6 notes the restart");
}

static void close_saves_only_when_changed(void) {
    char dir[512];
    char path[600];
    const char *base = getenv("TMPDIR");
    FILE *f;
    if (base == NULL) {
        base = "/tmp";
    }
    snprintf(dir, sizeof(dir), "%s/rs64_panel_XXXXXX", base);
    if (mkdtemp(dir) == NULL) {
        fprintf(stderr, "cannot make a temp dir\n");
        exit(1);
    }
    snprintf(path, sizeof(path), "%s/settings.ini", dir);
    start();
    rs64_settings_set_path(path);
    open_panel();
    tap(RS64_PAD_B, 0);
    f = fopen(path, "rb");
    check(f == NULL, "no file after closing without a change");
    if (f != NULL) {
        fclose(f);
    }
    open_panel();
    go_to(RS64_SET_FRAME_TIMES);
    tap(RS64_PAD_A, 0);
    tap(RS64_PAD_B, 0);
    f = fopen(path, "rb");
    check(f != NULL, "a file after closing with a change");
    if (f != NULL) {
        fclose(f);
    }
    remove(path);
    rmdir(dir);
    rs64_settings_set_path(NULL);
}

static void place_case(int w, int h) {
    int x;
    int y;
    int pw;
    int ph;
    rs64_panel_place(w, h, &x, &y, &pw, &ph);
    check(x >= 0 && y >= 0 && x + pw <= w && y + ph <= h, "the box is inside the surface");
    check(pw >= RS64_PANEL_W && ph >= RS64_PANEL_H, "the scale is at least 1");
    check(pw % RS64_PANEL_W == 0 && pw / RS64_PANEL_W == ph / RS64_PANEL_H, "the scale is a whole number");
    check(abs((x + pw / 2) - w / 2) <= 1 && abs((y + ph / 2) - h / 2) <= 1, "the box is centred");
}

static void panel_place_follows_size(void) {
    int x;
    int y;
    int pw;
    int big;
    int ph;
    start();
    place_case(2400, 1080);
    place_case(320, 240);
    rs64_panel_place(2400, 1080, &x, &y, &pw, &ph);
    big = pw;
    rs64_panel_place(320, 240, &x, &y, &pw, &ph);
    check(big > pw, "a bigger surface gets a bigger box");
}

static void font_has_every_label_char(void) {
    unsigned char rows[7];
    const char *extra = "SETTINGS SELECT OR B TO CLOSE RESTART > 0123456789.:-";
    int i;
    int v;
    const char *p;
    for (p = extra; *p; p++) {
        check(rs64_font_glyph(*p, rows), "fixed text has glyphs");
    }
    for (i = 0; i < RS64_SET_COUNT; i++) {
        for (p = rs64_settings_label((Rs64Setting)i); *p; p++) {
            check(rs64_font_glyph(*p, rows), "label has glyphs");
        }
        for (v = 0; v < rs64_settings_values((Rs64Setting)i); v++) {
            for (p = rs64_settings_value_label((Rs64Setting)i, v); *p; p++) {
                check(rs64_font_glyph(*p, rows), "value has glyphs");
            }
        }
    }
    check(!rs64_font_glyph('a', rows), "lower case has no glyph");
}

static void hidden_option_is_skipped(void) {
    char lines[RS64_PANEL_LINES][RS64_PANEL_COLUMNS + 1];
    int x;
    int y;
    int pw;
    int ph;
    int full_ph;
    start();
    rs64_panel_place(320, 240, &x, &y, &pw, &full_ph);
    rs64_panel_set_hidden(RS64_SET_ANTI_ALIASING, 1);
    open_panel();
    go_to(RS64_SET_RESOLUTION);
    tap(RS64_PAD_DPAD_DOWN, 0);
    check(rs64_panel_selected() == RS64_SET_WIDESCREEN, "the hidden option is skipped");
    rs64_panel_lines(lines);
    check(strstr(lines[2], "WIDESCREEN") != NULL, "the hidden option is left out of the lines");
    check(strcmp(lines[RS64_PANEL_LINES - 2], "SELECT OR B TO CLOSE") == 0, "the hint moves up a row");
    rs64_panel_place(320, 240, &x, &y, &pw, &ph);
    check(ph < full_ph, "the box shrinks");
    rs64_panel_set_hidden(RS64_SET_ANTI_ALIASING, 0);
    tap(RS64_PAD_B, 0);
}

int main(void) {
    select_opens_and_pauses();
    select_again_closes_and_resumes();
    b_closes();
    panel_close_keeps_game_paused_if_it_was();
    lagging_pause_still_resumes_on_close();
    held_select_does_not_reopen();
    down_wraps();
    right_and_a_step_value_left_steps_back();
    input_swallowed_until_release_after_close();
    lines_show_values();
    restart_note_for_hd();
    close_saves_only_when_changed();
    panel_place_follows_size();
    font_has_every_label_char();
    hidden_option_is_skipped();
    if (failures) {
        fprintf(stderr, "%d failure(s)\n", failures);
        return 1;
    }
    printf("test_panel: ok\n");
    return 0;
}
