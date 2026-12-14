#include <stdio.h>
#include <stdlib.h>

#include "wav.h"

struct Rs64Wav {
    FILE *f;
    unsigned rate;
    unsigned long data;
};

static void put32(unsigned char *p, unsigned long v) {
    p[0] = (unsigned char)v;
    p[1] = (unsigned char)(v >> 8);
    p[2] = (unsigned char)(v >> 16);
    p[3] = (unsigned char)(v >> 24);
}

static void put16(unsigned char *p, unsigned v) {
    p[0] = (unsigned char)v;
    p[1] = (unsigned char)(v >> 8);
}

static void write_header(Rs64Wav *w) {
    unsigned char h[44] = {'R', 'I', 'F', 'F', 0, 0, 0, 0, 'W', 'A', 'V', 'E', 'f', 'm', 't', ' '};
    put32(h + 4, 36 + w->data);
    put32(h + 16, 16);
    put16(h + 20, 1);
    put16(h + 22, 2);
    put32(h + 24, w->rate);
    put32(h + 28, (unsigned long)w->rate * 4);
    put16(h + 32, 4);
    put16(h + 34, 16);
    h[36] = 'd';
    h[37] = 'a';
    h[38] = 't';
    h[39] = 'a';
    put32(h + 40, w->data);
    fseek(w->f, 0, SEEK_SET);
    fwrite(h, 1, sizeof(h), w->f);
    fseek(w->f, 0, SEEK_END);
}

Rs64Wav *rs64_wav_open(const char *path, unsigned rate) {
    Rs64Wav *w = calloc(1, sizeof(*w));
    if (w == NULL) {
        return NULL;
    }
    w->f = fopen(path, "wb");
    if (w->f == NULL) {
        free(w);
        return NULL;
    }
    w->rate = rate;
    write_header(w);
    return w;
}

void rs64_wav_append_n64(Rs64Wav *w, const unsigned char *bytes, unsigned size) {
    unsigned char swapped[1024];
    unsigned done = 0;
    size &= ~1u;
    while (done < size) {
        unsigned n = size - done < sizeof(swapped) ? size - done : (unsigned)sizeof(swapped);
        unsigned i;
        for (i = 0; i < n; i += 2) {
            swapped[i] = bytes[done + i + 1];
            swapped[i + 1] = bytes[done + i];
        }
        fwrite(swapped, 1, n, w->f);
        done += n;
    }
    w->data += size;
    write_header(w);
    fflush(w->f);
}

void rs64_wav_close(Rs64Wav *w) {
    if (w == NULL) {
        return;
    }
    write_header(w);
    fclose(w->f);
    free(w);
}
