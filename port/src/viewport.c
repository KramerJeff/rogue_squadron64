#include <stdlib.h>

#include "present.h"
#include "settings.h"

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

static void fit_ratio(int w, int h, int num, int den, int *vw, int *vh) {
    if ((long long)w * den >= (long long)h * num) {
        *vh = h;
        *vw = (int)((long long)h * num / den);
    } else {
        *vw = w;
        *vh = (int)((long long)w * den / num);
    }
}

static int fill_is_wide(int w, int h) {
    return w > 0 && h > 0 && (long long)w * 3 >= (long long)h * 4;
}

float rs64_widescreen_aspect(int wide, int drawable_w, int drawable_h) {
    if (wide == RS64_WIDE_16_9) {
        return 16.0f / 9.0f;
    }
    if (wide == RS64_WIDE_FILL && fill_is_wide(drawable_w, drawable_h)) {
        return (float)drawable_w / (float)drawable_h;
    }
    return 4.0f / 3.0f;
}

void rs64_viewport_aspect(int w, int h, int wide, int *x, int *y, int *vw, int *vh) {
    if (wide == RS64_WIDE_FILL && fill_is_wide(w, h)) {
        *x = 0;
        *y = 0;
        *vw = w;
        *vh = h;
        return;
    }
    if (wide != RS64_WIDE_16_9) {
        rs64_viewport_4_3(w, h, x, y, vw, vh);
        return;
    }
    fit_ratio(w, h, 16, 9, vw, vh);
    *x = (w - *vw) / 2;
    *y = (h - *vh) / 2;
}

void rs64_render_size_for(int setting_res, int wide, int fixed_w, int fixed_h, int windowed, int drawable_w, int drawable_h, int *w, int *h) {
    if (fixed_w > 0 && fixed_h > 0) {
        *w = fixed_w;
        *h = fixed_h;
        return;
    }
    if (setting_res == RS64_RES_N64) {
        *h = N64_HEIGHT;
        if (wide == RS64_WIDE_16_9) {
            *w = 426;
        } else if (wide == RS64_WIDE_FILL && windowed && fill_is_wide(drawable_w, drawable_h)) {
            *w = (int)(((long long)N64_HEIGHT * drawable_w * 2 + drawable_h) / (2LL * drawable_h));
        } else {
            *w = N64_WIDTH;
        }
        return;
    }
    if (!windowed) {
        *h = N64_HEIGHT;
        *w = wide == RS64_WIDE_16_9 ? 426 : N64_WIDTH;
        return;
    }
    if (wide == RS64_WIDE_FILL && fill_is_wide(drawable_w, drawable_h)) {
        *w = drawable_w;
        *h = drawable_h;
    } else if (wide == RS64_WIDE_16_9) {
        fit_ratio(drawable_w, drawable_h, 16, 9, w, h);
    } else {
        fit_ratio(drawable_w, drawable_h, 4, 3, w, h);
    }
    if (*w < N64_WIDTH || *h < N64_HEIGHT) {
        *w = N64_WIDTH;
        *h = N64_HEIGHT;
    }
}

void rs64_render_size(int fixed_w, int fixed_h, int windowed, int drawable_w, int drawable_h, int *w, int *h) {
    rs64_render_size_for(RS64_RES_FULL, RS64_WIDE_OFF, fixed_w, fixed_h, windowed, drawable_w, drawable_h, w, h);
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

void rs64_viewport_target(int w, int h, int wide, int tw, int th, int *x, int *y, int *vw, int *vh) {
    if (wide == RS64_WIDE_OFF || th <= 0 || (long long)tw * 3 <= (long long)th * 4) {
        rs64_viewport_4_3(w, h, x, y, vw, vh);
        return;
    }
    fit_ratio(w, h, tw, th, vw, vh);
    if ((long long)(w - *vw) * tw < w && (long long)(h - *vh) * th < h) {
        *vw = w;
        *vh = h;
    }
    *x = (w - *vw) / 2;
    *y = (h - *vh) / 2;
}
