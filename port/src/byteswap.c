#include "rs64_native.h"

void rs64_swap32(void *p, unsigned long nwords) {
    unsigned char *b = p;
    unsigned long i;
    for (i = 0; i < nwords; i++, b += 4) {
        unsigned char t0 = b[0], t1 = b[1];
        b[0] = b[3];
        b[1] = b[2];
        b[2] = t1;
        b[3] = t0;
    }
}

void rs64_swap16(void *p, unsigned long nhalves) {
    unsigned char *b = p;
    unsigned long i;
    for (i = 0; i < nhalves; i++, b += 2) {
        unsigned char t = b[0];
        b[0] = b[1];
        b[1] = t;
    }
}

void rs64_swap_manifest_entries(void *entries, unsigned long count) {
    unsigned char *e = entries;
    unsigned long i;
    for (i = 0; i < count; i++, e += 0x20) {
        rs64_swap32(e, 3);
        rs64_swap16(e + 0x0E, 1);
    }
}
