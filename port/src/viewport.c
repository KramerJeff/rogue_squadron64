#include <stdlib.h>

#include "present.h"

#define N64_WIDTH 320
#define N64_HEIGHT 240
#define MAX_SIDE 8192

void rs64_viewport_4_3(int w, int h, int *x, int *y, int *vw, int *vh) {
    if ((long long)w * 3 >= (long long)h * 4) {
        *vh = h;
        *vw = (int)((long long)h * 4 / 3);
    } else {
        *vw = w;
        *vh = (int)((long long)w * 3 / 4);
    }
    *x = (w - *vw) / 2;
    *y = (h - *vh) / 2;
}

void rs64_viewport_fit(int w, int h, int aspect_w, int aspect_h, int *x, int *y, int *vw, int *vh) {
    if ((long long)w * aspect_h >= (long long)h * aspect_w) {
        *vh = h;
        *vw = (int)((long long)h * aspect_w / aspect_h);
    } else {
        *vw = w;
        *vh = (int)((long long)w * aspect_h / aspect_w);
    }
    *x = (w - *vw) / 2;
    *y = (h - *vh) / 2;
}

void rs64_render_size(int fixed_w, int fixed_h, int windowed, int drawable_w, int drawable_h, int *w, int *h) {
    int x;
    int y;

    if (fixed_w > 0 && fixed_h > 0) {
        *w = fixed_w;
        *h = fixed_h;
        return;
    }
    if (!windowed) {
        *w = N64_WIDTH;
        *h = N64_HEIGHT;
        return;
    }
    rs64_viewport_4_3(drawable_w, drawable_h, &x, &y, w, h);
    if (*w < N64_WIDTH || *h < N64_HEIGHT) {
        *w = N64_WIDTH;
        *h = N64_HEIGHT;
    }
}

static int side(const char *s, char **end) {
    long v;

    if (*s < '0' || *s > '9') {
        return 0;
    }
    v = strtol(s, end, 10);
    return v >= 1 && v <= MAX_SIDE ? (int)v : 0;
}

int rs64_render_size_parse(const char *s, int *w, int *h) {
    char *end;
    int pw = side(s, &end);
    int ph;

    if (pw < N64_WIDTH || *end != 'x') {
        return 0;
    }
    ph = side(end + 1, &end);
    if (ph < N64_HEIGHT || *end != '\0') {
        return 0;
    }
    *w = pw;
    *h = ph;
    return 1;
}
