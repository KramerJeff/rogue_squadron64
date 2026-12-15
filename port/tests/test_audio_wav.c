#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "../src/audio/wav.h"

static int failures;

static void check(int ok, const char *what) {
    if (!ok) {
        fprintf(stderr, "FAIL %s\n", what);
        failures++;
    }
}

static unsigned le32(const unsigned char *p) {
    return p[0] | (p[1] << 8) | (p[2] << 16) | ((unsigned)p[3] << 24);
}

static unsigned le16(const unsigned char *p) {
    return p[0] | (p[1] << 8);
}

int main(void) {
    char path[512];
    unsigned char n64[8] = {0x12, 0x34, 0xFF, 0xFE, 0x00, 0x01, 0x80, 0x00};
    unsigned char back[64];
    Rs64Wav *w;
    FILE *f;
    size_t n;
    int fd;

    snprintf(path, sizeof(path), "%s/rs64_wav_XXXXXX", getenv("TMPDIR") != NULL ? getenv("TMPDIR") : "/tmp");
    fd = mkstemp(path);
    if (fd < 0) {
        return 1;
    }
    close(fd);

    w = rs64_wav_open(path, 22050);
    check(w != NULL, "open");
    if (w == NULL) {
        return 1;
    }
    rs64_wav_append_n64(w, n64, sizeof(n64));
    rs64_wav_append_n64(w, n64, sizeof(n64));
    rs64_wav_close(w);

    f = fopen(path, "rb");
    n = f != NULL ? fread(back, 1, sizeof(back), f) : 0;
    if (f != NULL) {
        fclose(f);
    }
    remove(path);

    check(n == 44 + 16, "header and two buffers");
    check(memcmp(back, "RIFF", 4) == 0 && memcmp(back + 8, "WAVEfmt ", 8) == 0, "riff wave");
    check(le32(back + 4) == 36 + 16, "riff size");
    check(le16(back + 20) == 1 && le16(back + 22) == 2, "pcm stereo");
    check(le32(back + 24) == 22050 && le32(back + 28) == 22050 * 4, "rate and byte rate");
    check(le16(back + 32) == 4 && le16(back + 34) == 16, "block align and bits");
    check(memcmp(back + 36, "data", 4) == 0 && le32(back + 40) == 16, "data size");
    check(back[44] == 0x34 && back[45] == 0x12 && back[46] == 0xFE && back[47] == 0xFF, "samples swapped to little endian");
    check(back[50] == 0x00 && back[51] == 0x80, "negative sample");
    return failures != 0;
}
