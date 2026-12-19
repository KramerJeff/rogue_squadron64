#include <stdio.h>
#include <string.h>

#include "overlay.h"
#include "present.h"

#define GAP 16
#define BAR_SCALE_MAX 5
#define CORNER_SCALE_MAX 3

static const struct {
    char c;
    unsigned char rows[RS64_OVERLAY_GLYPH_H];
} glyphs[] = {
    {' ', {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}},
    {'0', {0x0E, 0x11, 0x13, 0x15, 0x19, 0x11, 0x0E}},
    {'1', {0x04, 0x0C, 0x04, 0x04, 0x04, 0x04, 0x0E}},
    {'2', {0x0E, 0x11, 0x01, 0x02, 0x04, 0x08, 0x1F}},
    {'3', {0x1F, 0x02, 0x04, 0x02, 0x01, 0x11, 0x0E}},
    {'4', {0x02, 0x06, 0x0A, 0x12, 0x1F, 0x02, 0x02}},
    {'5', {0x1F, 0x10, 0x1E, 0x01, 0x01, 0x11, 0x0E}},
    {'6', {0x06, 0x08, 0x10, 0x1E, 0x11, 0x11, 0x0E}},
    {'7', {0x1F, 0x01, 0x02, 0x04, 0x08, 0x08, 0x08}},
    {'8', {0x0E, 0x11, 0x11, 0x0E, 0x11, 0x11, 0x0E}},
    {'9', {0x0E, 0x11, 0x11, 0x0F, 0x01, 0x02, 0x0C}},
    {'.', {0x00, 0x00, 0x00, 0x00, 0x00, 0x0C, 0x0C}},
    {'A', {0x0E, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11}},
    {'D', {0x1C, 0x12, 0x11, 0x11, 0x11, 0x12, 0x1C}},
    {'F', {0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x10}},
    {'G', {0x0E, 0x11, 0x10, 0x17, 0x11, 0x11, 0x0F}},
    {'M', {0x11, 0x1B, 0x15, 0x15, 0x11, 0x11, 0x11}},
    {'P', {0x1E, 0x11, 0x11, 0x1E, 0x10, 0x10, 0x10}},
    {'R', {0x1E, 0x11, 0x11, 0x1E, 0x14, 0x12, 0x11}},
    {'S', {0x0F, 0x10, 0x10, 0x0E, 0x01, 0x01, 0x1E}},
    {'V', {0x11, 0x11, 0x11, 0x11, 0x11, 0x0A, 0x04}},
    {'W', {0x11, 0x11, 0x11, 0x15, 0x15, 0x15, 0x0A}},
    {'X', {0x11, 0x11, 0x0A, 0x04, 0x0A, 0x11, 0x11}},
};

static int shown;

void rs64_overlay_toggle(void) {
    __atomic_xor_fetch(&shown, 1, __ATOMIC_SEQ_CST);
}

void rs64_overlay_set(int on) {
    __atomic_store_n(&shown, on ? 1 : 0, __ATOMIC_SEQ_CST);
}

int rs64_overlay_on(void) {
    return __atomic_load_n(&shown, __ATOMIC_SEQ_CST);
}

static int clamp(int v, int lo, int hi) {
    return v < lo ? lo : v > hi ? hi : v;
}

void rs64_overlay_place(int w, int h, int *x, int *y, int *pw, int *ph) {
    int vx;
    int vy;
    int vw;
    int vh;
    int bar;
    int scale;

    rs64_viewport_4_3(w, h, &vx, &vy, &vw, &vh);
    bar = w - (vx + vw);
    scale = (bar - 2 * GAP) / RS64_OVERLAY_W;
    if (scale >= 1) {
        scale = clamp(scale, 1, BAR_SCALE_MAX);
        *pw = RS64_OVERLAY_W * scale;
        *ph = RS64_OVERLAY_H * scale;
        *x = vx + vw + (bar - *pw) / 2;
        *y = GAP;
        return;
    }
    scale = clamp((w < h ? w : h) / 360, 1, CORNER_SCALE_MAX);
    *pw = RS64_OVERLAY_W * scale;
    *ph = RS64_OVERLAY_H * scale;
    *x = w - *pw - GAP;
    *y = GAP;
    if (*x < 0) {
        *x = 0;
    }
    if (*y + *ph > h) {
        *y = 0;
    }
}

static double cap_ms(double v) {
    return v < 0 ? 0 : v > 999.9 ? 999.9 : v;
}

void rs64_overlay_lines(const Rs64FrameStats *s, char lines[RS64_OVERLAY_LINES][16]) {
    snprintf(lines[0], 16, "FPS %d", clamp(s->fps, 0, 999));
    snprintf(lines[1], 16, "AVG %.1f", cap_ms(s->avg_ms));
    snprintf(lines[2], 16, "MAX %.1f", cap_ms(s->worst_ms));
    snprintf(lines[3], 16, "DRAW %.1f", cap_ms(s->render_ms));
}

int rs64_overlay_glyph(char c, unsigned char rows[RS64_OVERLAY_GLYPH_H]) {
    size_t i;
    for (i = 0; i < sizeof(glyphs) / sizeof(glyphs[0]); i++) {
        if (glyphs[i].c == c) {
            memcpy(rows, glyphs[i].rows, RS64_OVERLAY_GLYPH_H);
            return 1;
        }
    }
    return 0;
}

void rs64_overlay_render(const Rs64FrameStats *s, unsigned char *rgba) {
    char lines[RS64_OVERLAY_LINES][16];
    int i;
    int l;

    for (i = 0; i < RS64_OVERLAY_W * RS64_OVERLAY_H; i++) {
        rgba[i * 4] = 0;
        rgba[i * 4 + 1] = 0;
        rgba[i * 4 + 2] = 0;
        rgba[i * 4 + 3] = 255;
    }
    rs64_overlay_lines(s, lines);
    for (l = 0; l < RS64_OVERLAY_LINES; l++) {
        int c;
        for (c = 0; c < RS64_OVERLAY_COLUMNS && lines[l][c] != '\0'; c++) {
            unsigned char rows[RS64_OVERLAY_GLYPH_H];
            int r;
            if (!rs64_overlay_glyph(lines[l][c], rows)) {
                continue;
            }
            for (r = 0; r < RS64_OVERLAY_GLYPH_H; r++) {
                int b;
                for (b = 0; b < RS64_OVERLAY_GLYPH_W; b++) {
                    int px = RS64_OVERLAY_MARGIN + c * (RS64_OVERLAY_GLYPH_W + 1) + b;
                    int py = RS64_OVERLAY_MARGIN + l * (RS64_OVERLAY_GLYPH_H + 2) + r;
                    unsigned char *p = rgba + (py * RS64_OVERLAY_W + px) * 4;
                    if (rows[r] & (0x10 >> b)) {
                        p[0] = 255;
                        p[1] = 224;
                        p[2] = 64;
                    }
                }
            }
        }
    }
}
