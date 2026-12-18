#include "weapon_info_load.h"

void rs64_weapon_info_swap(void *info, u32 size) {
    u8 *p = info;
    u8 t;
    u32 i;
    for (i = 0; i + 1 < size; i += 2) {
        t = p[i];
        p[i] = p[i + 1];
        p[i + 1] = t;
    }
}
