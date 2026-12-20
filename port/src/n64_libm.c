#include <stdint.h>
#include <string.h>

static double from_words(uint32_t hi, uint32_t lo) {
    uint64_t b = ((uint64_t)hi << 32) | lo;
    double d;
    memcpy(&d, &b, 8);
    return d;
}

static int exponent_key(float x) {
    int32_t ix;
    memcpy(&ix, &x, 4);
    return (ix >> 22) & 0x1FF;
}

static int round_half_away(double d) {
    return (int)(d >= 0.0 ? d + 0.5 : d - 0.5);
}

static float qnan(void) {
    uint32_t b = 0x7F810000u;
    float f;
    memcpy(&f, &b, 4);
    return f;
}

static double poly(double dx) {
    double p1 = from_words(0xBFC55554u, 0xBC83656Du);
    double p2 = from_words(0x3F8110EDu, 0x3804C2A0u);
    double p3 = from_words(0xBF29F6FFu, 0xEEA56814u);
    double p4 = from_words(0x3EC5DBDFu, 0x0E314BFEu);
    double xsq = dx * dx;
    double p = ((p4 * xsq + p3) * xsq + p2) * xsq + p1;
    return dx + (dx * xsq) * p;
}

#define RPI from_words(0x3FD45F30u, 0x6DC9C883u)
#define PIHI from_words(0x400921FBu, 0x50000000u)
#define PILO from_words(0x3E6110B4u, 0x611A6263u)

float sinf(float x) {
    int xpt = exponent_key(x);
    double dx;
    double dn;
    double result;
    int n;
    if (xpt < 0xFF) {
        if (xpt >= 0xE6) {
            return (float)poly((double)x);
        }
        return x;
    }
    if (xpt < 0x136) {
        dx = x;
        n = round_half_away(dx * RPI);
        dn = n;
        dx = dx - dn * PIHI;
        dx = dx - dn * PILO;
        result = poly(dx);
        if ((n & 1) == 0) {
            return (float)result;
        }
        return -(float)result;
    }
    if (x != x) {
        return qnan();
    }
    return 0.0f;
}

float cosf(float x) {
    int xpt = exponent_key(x);
    float absx;
    double dx;
    double dn;
    double result;
    int n;
    if (xpt < 0x136) {
        absx = x > 0 ? x : -x;
        dx = absx;
        dn = dx * RPI + 0.5;
        n = round_half_away(dn);
        dn = n;
        dn -= 0.5;
        dx = dx - dn * PIHI;
        dx = dx - dn * PILO;
        result = poly(dx);
        if ((n & 1) == 0) {
            return (float)result;
        }
        return -(float)result;
    }
    if (x != x) {
        return qnan();
    }
    return 0.0f;
}
