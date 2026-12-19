#include "present.h"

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
