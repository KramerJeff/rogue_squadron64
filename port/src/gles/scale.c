#include <math.h>

#include "gles.h"

#define N64_ROWS 240.0f

float rs64_gles_decal_factor(int out_h) {
    return -(float)out_h / N64_ROWS;
}

void rs64_gles_span(float a, float b, float scale, int *start, int *length) {
    int s = (int)floorf(a * scale);
    int e = (int)floorf(b * scale);

    *start = s;
    *length = e > s ? e - s : 0;
}

float rs64_gles_virtual_width(float fb_w, int out_w, int out_h, int wide) {
    if (!wide || out_h <= 0 || (long long)out_w * 3 <= (long long)out_h * 4) {
        return fb_w;
    }
    return fb_w * (float)out_w * 3.0f / ((float)out_h * 4.0f);
}
