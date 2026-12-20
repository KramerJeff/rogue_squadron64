#include <pthread.h>
#include <stdio.h>
#include <string.h>

#include "font.h"
#include "lifecycle.h"
#include "panel.h"

#define LINE_H (RS64_FONT_H + 2)
#define CHAR_W (RS64_FONT_W + 1)

enum {
    ACT_MENU = 1 << 0,
    ACT_CLOSE = 1 << 1,
    ACT_UP = 1 << 2,
    ACT_DOWN = 1 << 3,
    ACT_LEFT = 1 << 4,
    ACT_RIGHT = 1 << 5,
    ACT_ACCEPT = 1 << 6
};

static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static int is_open;
static int swallow;
static int selected;
static int owns_pause;
static int changed;
static unsigned held;
static int hidden[RS64_SET_COUNT];

static unsigned actions(const RS64InputState *in) {
    unsigned a = 0;
    u32 p = in->buttons;
    u32 k = in->keys;
    if ((p & RS64_PAD_BACK) || (k & RS64_KEY_F3)) a |= ACT_MENU;
    if ((p & RS64_PAD_B) || (k & RS64_KEY_C)) a |= ACT_CLOSE;
    if ((p & RS64_PAD_DPAD_UP) || (k & RS64_KEY_UP)) a |= ACT_UP;
    if ((p & RS64_PAD_DPAD_DOWN) || (k & RS64_KEY_DOWN)) a |= ACT_DOWN;
    if ((p & RS64_PAD_DPAD_LEFT) || (k & RS64_KEY_LEFT)) a |= ACT_LEFT;
    if ((p & RS64_PAD_DPAD_RIGHT) || (k & RS64_KEY_RIGHT)) a |= ACT_RIGHT;
    if ((p & RS64_PAD_A) || (k & RS64_KEY_X)) a |= ACT_ACCEPT;
    return a;
}

static int inside(int v) {
    return v >= -RS64_INPUT_DEAD_ZONE && v <= RS64_INPUT_DEAD_ZONE;
}

static int neutral(const RS64InputState *in) {
    return in->buttons == 0 && in->keys == 0 && inside(in->lx) && inside(in->ly) && inside(in->rx) &&
           inside(in->ry) && in->lt <= RS64_INPUT_DEAD_ZONE && in->rt <= RS64_INPUT_DEAD_ZONE;
}

static int visible_count(void) {
    int i;
    int n = 0;
    for (i = 0; i < RS64_SET_COUNT; i++) {
        if (!hidden[i]) {
            n++;
        }
    }
    return n;
}

static void step_selection(int dir) {
    int i;
    for (i = 0; i < RS64_SET_COUNT; i++) {
        selected = (selected + dir + RS64_SET_COUNT) % RS64_SET_COUNT;
        if (!hidden[selected]) {
            return;
        }
    }
}

static void fix_selection(void) {
    if (hidden[selected]) {
        step_selection(1);
    }
}

static void step_value(int dir) {
    Rs64Setting s = (Rs64Setting)selected;
    int n = rs64_settings_values(s);
    int v;
    if (n <= 0 || hidden[selected]) {
        return;
    }
    v = (rs64_settings_get(s) + dir + n) % n;
    if (v != rs64_settings_get(s)) {
        rs64_settings_set(s, v);
        changed = 1;
    }
}

enum { AFTER_PAUSE = 1 << 0, AFTER_RESUME = 1 << 1, AFTER_SAVE = 1 << 2 };

static unsigned open_panel(void) {
    owns_pause = !rs64_game_pause_requested();
    fix_selection();
    __atomic_store_n(&is_open, 1, __ATOMIC_SEQ_CST);
    __atomic_store_n(&swallow, 1, __ATOMIC_SEQ_CST);
    return AFTER_PAUSE;
}

static unsigned close_panel(void) {
    unsigned after = 0;
    __atomic_store_n(&is_open, 0, __ATOMIC_SEQ_CST);
    if (changed) {
        after |= AFTER_SAVE;
    }
    changed = 0;
    if (owns_pause) {
        after |= AFTER_RESUME;
    }
    owns_pause = 0;
    return after;
}

static void run_after(unsigned after) {
    const char *path = rs64_settings_path();
    if ((after & AFTER_SAVE) && path != NULL && !rs64_settings_save(path)) {
        fprintf(stderr, "settings: could not save %s\n", path);
    }
    if (after & AFTER_PAUSE) {
        rs64_game_request_pause(1);
    }
    if (after & AFTER_RESUME) {
        rs64_game_request_pause(0);
    }
}

void rs64_panel_input(const RS64InputState *in) {
    unsigned now;
    unsigned pressed;
    unsigned after = 0;

    pthread_mutex_lock(&lock);
    now = actions(in);
    pressed = now & ~held;
    held = now;
    if (!is_open) {
        if (pressed & ACT_MENU) {
            after = open_panel();
        } else if (swallow && neutral(in)) {
            __atomic_store_n(&swallow, 0, __ATOMIC_SEQ_CST);
        }
    } else if (pressed & (ACT_MENU | ACT_CLOSE)) {
        after = close_panel();
    } else {
        if (pressed & ACT_UP) {
            step_selection(-1);
        }
        if (pressed & ACT_DOWN) {
            step_selection(1);
        }
        if (pressed & (ACT_RIGHT | ACT_ACCEPT)) {
            step_value(1);
        }
        if (pressed & ACT_LEFT) {
            step_value(-1);
        }
    }
    pthread_mutex_unlock(&lock);
    run_after(after);
}

int rs64_panel_open(void) {
    return __atomic_load_n(&is_open, __ATOMIC_SEQ_CST);
}

int rs64_panel_swallowing(void) {
    return __atomic_load_n(&swallow, __ATOMIC_SEQ_CST);
}

int rs64_panel_selected(void) {
    int s;
    pthread_mutex_lock(&lock);
    s = selected;
    pthread_mutex_unlock(&lock);
    return s;
}

void rs64_panel_set_hidden(Rs64Setting s, int hide) {
    if ((int)s < 0 || (int)s >= RS64_SET_COUNT) {
        return;
    }
    pthread_mutex_lock(&lock);
    hidden[s] = hide != 0;
    fix_selection();
    pthread_mutex_unlock(&lock);
}

static int lines_locked(char lines[RS64_PANEL_LINES][RS64_PANEL_COLUMNS + 1], int *sel_line) {
    int i;
    int n = 1;

    memset(lines, 0, sizeof(char) * RS64_PANEL_LINES * (RS64_PANEL_COLUMNS + 1));
    snprintf(lines[0], RS64_PANEL_COLUMNS + 1, "SETTINGS");
    *sel_line = -1;
    for (i = 0; i < RS64_SET_COUNT; i++) {
        Rs64Setting s = (Rs64Setting)i;
        char right[RS64_PANEL_COLUMNS + 1];
        int v;
        if (hidden[i]) {
            continue;
        }
        v = rs64_settings_get(s);
        snprintf(right, sizeof(right), "%s%s", rs64_settings_value_label(s, v),
                 s == RS64_SET_HD_TEXTURES && v != rs64_settings_startup(s) ? " RESTART" : "");
        snprintf(lines[n], RS64_PANEL_COLUMNS + 1, "%s%-*s%*s", i == selected ? "> " : "  ",
                 RS64_PANEL_COLUMNS - 2 - (int)strlen(right), rs64_settings_label(s), (int)strlen(right), right);
        if (i == selected) {
            *sel_line = n;
        }
        n++;
    }
    n++;
    snprintf(lines[n], RS64_PANEL_COLUMNS + 1, "SELECT OR B TO CLOSE");
    return n + 1;
}

void rs64_panel_lines(char lines[RS64_PANEL_LINES][RS64_PANEL_COLUMNS + 1]) {
    int sel_line;
    pthread_mutex_lock(&lock);
    lines_locked(lines, &sel_line);
    pthread_mutex_unlock(&lock);
}

static int height_for(int count) {
    return count * LINE_H - 2 + 2 * RS64_PANEL_MARGIN;
}

int rs64_panel_height(void) {
    int n;
    pthread_mutex_lock(&lock);
    n = visible_count() + 3;
    pthread_mutex_unlock(&lock);
    return height_for(n);
}

void rs64_panel_render(unsigned char *rgba) {
    char lines[RS64_PANEL_LINES][RS64_PANEL_COLUMNS + 1];
    int count;
    int sel_line;
    int box_h;
    int i;
    int l;

    pthread_mutex_lock(&lock);
    count = lines_locked(lines, &sel_line);
    pthread_mutex_unlock(&lock);
    box_h = height_for(count);
    for (i = 0; i < RS64_PANEL_W * RS64_PANEL_H; i++) {
        rgba[i * 4] = 0;
        rgba[i * 4 + 1] = 0;
        rgba[i * 4 + 2] = 0;
        rgba[i * 4 + 3] = i / RS64_PANEL_W < box_h ? 200 : 0;
    }
    for (l = 0; l < count; l++) {
        int c;
        int yellow = l == sel_line;
        for (c = 0; c < RS64_PANEL_COLUMNS && lines[l][c] != '\0'; c++) {
            unsigned char rows[RS64_FONT_H];
            int r;
            if (!rs64_font_glyph(lines[l][c], rows)) {
                continue;
            }
            for (r = 0; r < RS64_FONT_H; r++) {
                int b;
                for (b = 0; b < RS64_FONT_W; b++) {
                    int px = RS64_PANEL_MARGIN + c * CHAR_W + b;
                    int py = RS64_PANEL_MARGIN + l * LINE_H + r;
                    unsigned char *p = rgba + (py * RS64_PANEL_W + px) * 4;
                    if (rows[r] & (0x10 >> b)) {
                        p[0] = 255;
                        p[1] = yellow ? 224 : 255;
                        p[2] = yellow ? 64 : 255;
                        p[3] = 255;
                    }
                }
            }
        }
    }
}

void rs64_panel_place(int w, int h, int *x, int *y, int *pw, int *ph) {
    int box_h = rs64_panel_height();
    int fit = (w < h ? w : h) * 4 / 5;
    int big = RS64_PANEL_W > box_h ? RS64_PANEL_W : box_h;
    int scale = fit / big;

    if (scale < 1) {
        scale = 1;
    }
    *pw = RS64_PANEL_W * scale;
    *ph = box_h * scale;
    *x = (w - *pw) / 2;
    *y = (h - *ph) / 2;
    if (*x < 0) {
        *x = 0;
    }
    if (*y < 0) {
        *y = 0;
    }
}
