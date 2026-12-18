#include <stddef.h>

#include "rs64_native.h"

unsigned char (*rs64_smoke_ramp(int alt))[4] {
    static unsigned char (*ramps)[16][4];

    if (ramps == NULL) {
        ramps = rs64_low_alloc(2 * sizeof(*ramps));
    }
    return ramps[alt];
}
