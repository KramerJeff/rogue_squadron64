#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "rs64_native.h"

typedef struct {
    const char *name;
    uint8_t *f;
    uint32_t size;
    uint8_t *done;
    int failed;
} Swap;

static int begin(Swap *s, const char *name, void *file, unsigned int size) {
    s->name = name;
    s->f = file;
    s->size = size;
    s->failed = 0;
    s->done = calloc(size != 0 ? size : 1, 1);
    return s->done != NULL ? 0 : -1;
}

static int finish(Swap *s) {
    free(s->done);
    return s->failed ? -1 : 0;
}

static int fits(Swap *s, int64_t at, uint32_t len) {
    if (s->failed) {
        return 0;
    }
    if (at < 0 || at + len > s->size) {
        fprintf(stderr, "rs64: sound file %s runs past its buffer at 0x%llX (size 0x%X)\n", s->name,
                (unsigned long long)at, s->size);
        s->failed = 1;
        return 0;
    }
    return 1;
}

static uint16_t sw16(Swap *s, int64_t at) {
    uint8_t *p;
    if (!fits(s, at, 2)) {
        return 0xFFFF;
    }
    p = s->f + at;
    if (!s->done[at]) {
        uint8_t t = p[0];
        p[0] = p[1];
        p[1] = t;
        s->done[at] = 1;
    }
    return (uint16_t)(p[0] | (p[1] << 8));
}

static uint32_t sw32(Swap *s, int64_t at) {
    uint8_t *p;
    if (!fits(s, at, 4)) {
        return 0xFFFFFFFF;
    }
    p = s->f + at;
    if (!s->done[at]) {
        uint8_t t = p[0];
        p[0] = p[3];
        p[3] = t;
        t = p[1];
        p[1] = p[2];
        p[2] = t;
        s->done[at] = 1;
    }
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static void id_list(Swap *s, int64_t at) {
    while (!s->failed && sw16(s, at) != 0xFFFF) {
        at += 2;
    }
}

static void fx_table(Swap *s, int64_t at) {
    uint32_t n = sw16(s, at);
    uint32_t i;
    for (i = 0; i < n && !s->failed; i++) {
        sw16(s, at + 4 + i * 0xC);
        sw16(s, at + 4 + i * 0xC + 2);
    }
}

static void page(Swap *s, int64_t at) {
    while (fits(s, at, 8)) {
        int end = s->f[at + 5] == 0xFF;
        sw16(s, at);
        if (end) {
            break;
        }
        at += 8;
    }
}

static void midi_setups(Swap *s, int64_t at) {
    while (!s->failed && sw16(s, at) != 0xFFFF) {
        at += 0x84;
    }
}

int rs64_snd_convert_proj(void *file, unsigned int size) {
    Swap s;
    int64_t at = 0;
    int k;
    if (begin(&s, "proj_SND", file, size) != 0) {
        return -1;
    }
    while (!s.failed) {
        int32_t next = (int32_t)sw32(&s, at);
        uint16_t type;
        if (s.failed || next == -1) {
            break;
        }
        sw16(&s, at + 4);
        type = sw16(&s, at + 6);
        for (k = 0; k < 5; k++) {
            id_list(&s, at + 8 + (int32_t)sw32(&s, at + 8 + 4 * k));
        }
        if (type == 1) {
            fx_table(&s, at + 8 + (int32_t)sw32(&s, at + 0x1C));
        } else if (type == 0) {
            page(&s, at + 8 + (int32_t)sw32(&s, at + 0x1C));
            page(&s, at + 8 + (int32_t)sw32(&s, at + 0x20));
            midi_setups(&s, at + 8 + (int32_t)sw32(&s, at + 0x24));
        }
        if (next <= 0) {
            fits(&s, -1, 0);
            break;
        }
        at += next;
    }
    return finish(&s);
}

int rs64_snd_convert_pool(void *file, unsigned int size) {
    Swap s;
    int k;
    if (begin(&s, "pool_SND", file, size) != 0) {
        return -1;
    }
    for (k = 0; k < 4 && !s.failed; k++) {
        int64_t at = sw32(&s, 4 * k);
        while (!s.failed) {
            int32_t len = (int32_t)sw32(&s, at);
            int64_t p;
            if (s.failed || len == -1) {
                break;
            }
            if (len < 8 || !fits(&s, at, (uint32_t)len)) {
                fits(&s, -1, 0);
                break;
            }
            sw16(&s, at + 4);
            if (k == 0) {
                for (p = at + 8; p + 4 <= at + len; p += 4) {
                    sw32(&s, p);
                }
            } else if (k == 2) {
                for (p = at + 8; p + 8 <= at + len; p += 8) {
                    sw16(&s, p);
                    sw16(&s, p + 4);
                }
            } else if (k == 3) {
                uint32_t n = sw16(&s, at + 0xA);
                uint32_t i;
                for (i = 0; i < n && !s.failed; i++) {
                    p = at + 0xC + i * 0xC;
                    if (p + 0xC > at + len) {
                        fits(&s, -1, 0);
                        break;
                    }
                    sw16(&s, p);
                    sw16(&s, p + 6);
                }
            }
            at += len;
        }
    }
    return finish(&s);
}

int rs64_snd_convert_sdir(void *file, unsigned int size) {
    Swap s;
    int64_t at = 0;
    int k;
    if (begin(&s, "sdir_SND", file, size) != 0) {
        return -1;
    }
    while (!s.failed && sw16(&s, at) != 0xFFFF) {
        for (k = 1; k < 6; k++) {
            sw32(&s, at + 4 * k);
        }
        at += 0x18;
    }
    return finish(&s);
}

static void sng_pattern(Swap *s, int64_t at) {
    int64_t n;
    sw32(s, at);
    sw32(s, at + 4);
    sw32(s, at + 8);
    for (n = at + 0xC; fits(s, n, 8); n += 8) {
        sw32(s, n);
        sw16(s, n + 4);
        if (s->f[n + 6] == 0xFF && s->f[n + 7] == 0xFF) {
            break;
        }
    }
}

int rs64_snd_convert_sng(void *file, unsigned int size) {
    Swap s;
    uint32_t head[6];
    int64_t at;
    int32_t max_pattern = -1;
    int i;
    if (begin(&s, "SNG", file, size) != 0) {
        return -1;
    }
    for (i = 0; i < 6; i++) {
        head[i] = sw32(&s, 4 * i);
    }
    for (i = 0; i < 64 && !s.failed && head[0] != 0; i++) {
        uint32_t track = sw32(&s, head[0] + 4 * i);
        if (track == 0) {
            continue;
        }
        for (at = track; !s.failed; at += 0xC) {
            uint16_t pattern;
            sw32(&s, at);
            pattern = sw16(&s, at + 8);
            if (pattern == 0xFFFF) {
                break;
            }
            if (pattern == 0xFFFE) {
                sw16(&s, at + 0xA);
                break;
            }
            if (pattern > max_pattern) {
                max_pattern = pattern;
            }
        }
    }
    for (at = head[3]; head[3] != 0 && !s.failed; at += 8) {
        if (sw32(&s, at) == 0xFFFFFFFF) {
            break;
        }
        sw32(&s, at + 4);
    }
    for (i = 0; i <= max_pattern && head[1] != 0 && !s.failed; i++) {
        uint32_t pattern = sw32(&s, head[1] + 4 * (int64_t)i);
        if (pattern != 0) {
            sng_pattern(&s, pattern);
        }
    }
    return finish(&s);
}
