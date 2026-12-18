#include "medal_info_load.h"

void rs64_medal_info_swap(void *info, u32 size) {
    u8 *p = info;
    u8 t;
    u32 r;
    u32 i;
    for (r = 0; r + 12 <= size; r += 12) {
        t = p[r];
        p[r] = p[r + 3];
        p[r + 3] = t;
        t = p[r + 1];
        p[r + 1] = p[r + 2];
        p[r + 2] = t;
        for (i = r + 4; i < r + 12; i += 2) {
            t = p[i];
            p[i] = p[i + 1];
            p[i + 1] = t;
        }
    }
}
