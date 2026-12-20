#include <string.h>

#include "os_internal.h"

static u32 rol(u32 x, int n) {
    return (x << n) | (x >> (32 - n));
}

static void block(u32 h[5], const u8 *p) {
    u32 w[80];
    u32 a, b, c, d, e, f, k, t;
    int i;
    for (i = 0; i < 16; i++) {
        w[i] = ((u32)p[i * 4] << 24) | ((u32)p[i * 4 + 1] << 16) | ((u32)p[i * 4 + 2] << 8) | p[i * 4 + 3];
    }
    for (i = 16; i < 80; i++) {
        w[i] = rol(w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16], 1);
    }
    a = h[0];
    b = h[1];
    c = h[2];
    d = h[3];
    e = h[4];
    for (i = 0; i < 80; i++) {
        if (i < 20) {
            f = (b & c) | (~b & d);
            k = 0x5A827999;
        } else if (i < 40) {
            f = b ^ c ^ d;
            k = 0x6ED9EBA1;
        } else if (i < 60) {
            f = (b & c) | (b & d) | (c & d);
            k = 0x8F1BBCDC;
        } else {
            f = b ^ c ^ d;
            k = 0xCA62C1D6;
        }
        t = rol(a, 5) + f + e + k + w[i];
        e = d;
        d = c;
        c = rol(b, 30);
        b = a;
        a = t;
    }
    h[0] += a;
    h[1] += b;
    h[2] += c;
    h[3] += d;
    h[4] += e;
}

void rs64_sha1(const void *data, size_t len, u8 out[20]) {
    u32 h[5] = {0x67452301, 0xEFCDAB89, 0x98BADCFE, 0x10325476, 0xC3D2E1F0};
    const u8 *p = data;
    u8 tail[128];
    size_t rest = len % 64;
    size_t full = len - rest;
    size_t tail_len = rest < 56 ? 64 : 128;
    unsigned long long bits = (unsigned long long)len * 8;
    size_t i;
    for (i = 0; i < full; i += 64) {
        block(h, p + i);
    }
    memset(tail, 0, sizeof(tail));
    memcpy(tail, p + full, rest);
    tail[rest] = 0x80;
    for (i = 0; i < 8; i++) {
        tail[tail_len - 1 - i] = (u8)(bits >> (i * 8));
    }
    for (i = 0; i < tail_len; i += 64) {
        block(h, tail + i);
    }
    for (i = 0; i < 20; i++) {
        out[i] = (u8)(h[i / 4] >> (24 - (i % 4) * 8));
    }
}
