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
