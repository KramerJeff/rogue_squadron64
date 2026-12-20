#include <stdint.h>
#include <string.h>
#include "PR/ultratypes.h"

static s32 key_bits(const u32 *keys, s32 i) {
    return (s32)keys[i];
}

void evalCubicSplineAtTime(void *spline, f32 t, void *outv) {
    const u32 *hdr = spline;
    const f32 *pts = (const f32 *)(uintptr_t)hdr[1];
    const u32 *keys = (const u32 *)(uintptr_t)hdr[2];
    f32 *out = outv;
    const f32 *p;
    s32 tb, k0;
    u32 lo, hi, mid;
    f32 k1, num, den, u, u2, u3, a, b, c, d, w0, w1, w2, w3, x;
    int i;

    memcpy(&tb, &t, 4);
    lo = 1;
    hi = hdr[0] - 3;
    mid = lo + hi;
    for (;;) {
        mid >>= 1;
        k0 = key_bits(keys, mid - 1);
        if (k0 == tb) {
            goto found;
        }
        if (k0 < tb) {
            lo = mid + 1;
        } else {
            hi = mid - 1;
        }
        if (!((s32)lo < (s32)hi)) {
            break;
        }
        mid = lo + hi;
    }
    k0 = key_bits(keys, lo - 1);
    mid = lo;
    if ((s32)((u32)tb - (u32)k0) < 0) {
        mid = lo - 1;
        k0 = key_bits(keys, lo - 2);
    }
found:
    memcpy(&k1, &keys[mid], 4);
    memcpy(&a, &k0, 4);
    num = t - a;
    den = k1 - a;
    u = num / den;
    u2 = u * u;
    u3 = u2 * u;
    a = u * 0.5f;
    b = u3 * 0.5f;
    w0 = u2 - a;
    w0 = w0 - b;
    c = u2 * 0.5f;
    w3 = b - c;
    c = u2 * 2.0f;
    d = u3 * 1.5f;
    w2 = c + a;
    w2 = w2 - d;
    c = u2 * 2.5f;
    w1 = d + 1.0f;
    w1 = w1 - c;
    p = pts + (s32)mid * 3;
    for (i = 0; i < 3; i++) {
        x = p[i - 3] * w0;
        a = p[i] * w1;
        b = p[i + 3] * w2;
        x = x + a;
        c = p[i + 6] * w3;
        x = x + b;
        x = x + c;
        out[i] = x;
    }
}
