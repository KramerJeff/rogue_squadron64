#include "demo_load.h"

void rs64_demo_swap(void *inputs, u32 count) {
    u8 *p = inputs;
    u8 t;
    u32 i;
    for (i = 0; i < count; i++, p += 8) {
        t = p[0];
        p[0] = p[3];
        p[3] = t;
        t = p[1];
        p[1] = p[2];
        p[2] = t;
        t = p[4];
        p[4] = p[5];
        p[5] = t;
    }
}
