/* Host-side helpers shared by the harness programs. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "host_util.h"

/* Line-buffer stdout: ASan and LSan end the process with _exit, which would drop buffered RESULT lines. */
__attribute__((constructor)) static void host_init(void) {
    setvbuf(stdout, NULL, _IOLBF, 0);
}

void host_fatal(const char *what) {
    fflush(stdout);
    fprintf(stderr, "HARNESS-FATAL: %s\n", what);
    fprintf(stdout, "RESULT fatal %s\n", what);
    fflush(stdout);
    exit(4);
}

void host_stub_called(const char *name) {
    fflush(stdout);
    fprintf(stderr, "HARNESS-STUB: the harnessed code called %s, which has no host implementation\n", name);
    fprintf(stdout, "RESULT stub %s\n", name);
    fflush(stdout);
    exit(5);
}

void host_note(const char *what, unsigned long a, unsigned long b) {
    fprintf(stderr, "note: %s 0x%lx 0x%lx\n", what, a, b);
}

unsigned char *host_read_file(const char *path, unsigned long *len) {
    FILE *f = fopen(path, "rb");
    unsigned char *buf;
    long n;

    if (f == NULL) {
        fprintf(stderr, "cannot open %s\n", path);
        exit(2);
    }
    fseek(f, 0, SEEK_END);
    n = ftell(f);
    fseek(f, 0, SEEK_SET);
    buf = malloc(n > 0 ? (size_t)n : 1);
    if (n > 0 && fread(buf, 1, (size_t)n, f) != (size_t)n) {
        fprintf(stderr, "short read %s\n", path);
        exit(2);
    }
    fclose(f);
    *len = (unsigned long)n;
    return buf;
}

void host_write_file(const char *path, const void *data, unsigned long len) {
    FILE *f = fopen(path, "wb");

    if (f == NULL) {
        fprintf(stderr, "cannot write %s\n", path);
        exit(2);
    }
    fwrite(data, 1, len, f);
    fclose(f);
}

/* xorshift32, so fuzz runs are reproducible from the seed alone */
unsigned long host_rng(unsigned long *state) {
    unsigned long x = *state;

    x ^= x << 13;
    x &= 0xFFFFFFFFUL;
    x ^= x >> 17;
    x ^= x << 5;
    x &= 0xFFFFFFFFUL;
    *state = x ? x : 0x9E3779B9UL;
    return *state;
}
