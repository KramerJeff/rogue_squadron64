/* zlib harness: runs the game's inflate (the files in src/zlib/) and the game's asset loader (processAssetLoadStep) on one
 * compressed asset from the ROM and compares the output with Python's zlib.decompress of the same bytes.
 *
 *   zlib_harness <mode> <asset.zz> <asset.ref> [seed count]
 *
 * modes:
 *   direct      inflate API, the whole input and an output buffer of exactly the reference size
 *   pieces      inflate API, input and output handed over in pieces of 1..61 bytes (every resume point)
 *   loader      processAssetLoadStep, whole asset (offset 0, size = decompressed size), 4 KiB DMA steps
 *   loader-odd  as loader with 0x300-byte DMA steps, so slot transfers split inside a chunk
 *   loader-tail processAssetLoadStep for the second half of the asset (offset > 0, read to the end)
 *   loader-mid  processAssetLoadStep for a range that ends before the end of the asset
 *   fuzz        <seed> <count> mutated copies (bit flips, byte runs, truncation) through direct and pieces;
 *               nothing to compare, only sanitizer reports and output bounds count
 *
 * Prints one "RESULT ..." line per run. Exit status 0 unless the harness itself fails.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "host_util.h"

long glue_loader_run(unsigned char *src, unsigned long csize, unsigned long dsize, unsigned char *dest,
                     unsigned long offset, unsigned long size, unsigned long dma_step, long max_steps,
                     unsigned long *total_in, unsigned long *total_out);
long glue_inflate_api(unsigned char *in, unsigned long in_len, unsigned char *out, unsigned long out_cap,
                      unsigned long piece, unsigned long *produced, long *calls);

static int compare(const char *mode, const char *path, const unsigned char *got, unsigned long got_len,
                   const unsigned char *want, unsigned long want_len) {
    unsigned long i;

    if (got_len != want_len) {
        printf("RESULT %s %s MISMATCH length %lu want %lu\n", mode, path, got_len, want_len);
        return 1;
    }
    for (i = 0; i < want_len; i++) {
        if (got[i] != want[i]) {
            printf("RESULT %s %s MISMATCH at byte %lu\n", mode, path, i);
            return 1;
        }
    }
    printf("RESULT %s %s ok %lu bytes\n", mode, path, want_len);
    return 0;
}

static void run_api(const char *mode, const char *path, unsigned char *in, unsigned long in_len,
                    const unsigned char *ref, unsigned long ref_len, unsigned long piece, int check) {
    /* exactly ref_len bytes (at least 1), so a write past the expected output is an ASan report */
    unsigned char *out = malloc(ref_len ? ref_len : 1);
    unsigned long produced = 0;
    long calls = 0;
    long r;

    r = glue_inflate_api(in, in_len, out, ref_len, piece, &produced, &calls);
    if (check) {
        if (r != 1) {
            printf("RESULT %s %s BADRET inflate returned %ld after %ld calls, %lu bytes\n", mode, path, r, calls,
                   produced);
        } else {
            compare(mode, path, out, produced, ref, ref_len);
        }
    } else {
        printf("RESULT %s %s fuzzrun ret %ld produced %lu calls %ld\n", mode, path, r, produced, calls);
    }
    free(out);
}

static void run_loader(const char *mode, const char *path, const unsigned char *zz, unsigned long csize,
                       const unsigned char *ref, unsigned long dsize, unsigned long offset, unsigned long size,
                       unsigned long dma_step, int expect_finish) {
    /* The loader DMAs the compressed size rounded up to even (the cartridge bus moves halfwords), so the source
     * holds one extra byte for odd sizes, as the ROM does. */
    unsigned long src_len = (csize + 1) & ~1UL;
    unsigned char *src = calloc(src_len ? src_len : 1, 1);
    unsigned char *dest = malloc(size ? size : 1);
    unsigned long tin = 0;
    unsigned long tout = 0;
    long steps;
    long max_steps = 20 * (long)(csize / 0x100 + dsize / 0x100) + 2000;

    memcpy(src, zz, csize);
    memset(dest, 0xA5, size ? size : 1);
    steps = glue_loader_run(src, csize, dsize, dest, offset, size, dma_step, max_steps, &tin, &tout);
    if (steps < 0) {
        printf("RESULT %s %s %s no completion after %ld steps (total_in %lu of %lu, total_out %lu, range 0x%lx+0x%lx"
               " of 0x%lx)\n",
               mode, path, expect_finish ? "HANG" : "nofinish", max_steps, tin, csize, tout, offset, size, dsize);
    } else {
        compare(mode, path, dest, size, ref + offset, size);
    }
    free(src);
    free(dest);
}

int main(int argc, char **argv) {
    const char *mode;
    const char *path;
    unsigned char *zz;
    unsigned char *ref;
    unsigned long csize;
    unsigned long dsize;

    if (argc < 4) {
        fprintf(stderr, "usage: %s mode asset.zz asset.ref [seed count]\n", argv[0]);
        return 2;
    }
    mode = argv[1];
    path = argv[2];
    zz = host_read_file(argv[2], &csize);
    ref = host_read_file(argv[3], &dsize);

    if (strcmp(mode, "direct") == 0) {
        run_api(mode, path, zz, csize, ref, dsize, 0, 1);
    } else if (strcmp(mode, "pieces") == 0) {
        run_api(mode, path, zz, csize, ref, dsize, 61, 1);
    } else if (strcmp(mode, "loader") == 0) {
        run_loader(mode, path, zz, csize, ref, dsize, 0, dsize, 0x1000, 1);
    } else if (strcmp(mode, "loader-odd") == 0) {
        run_loader(mode, path, zz, csize, ref, dsize, 0, dsize, 0x300, 1);
    } else if (strcmp(mode, "loader-tail") == 0) {
        unsigned long off = dsize / 2;

        if (dsize < 2) {
            printf("RESULT %s %s skipped (too small)\n", mode, path);
        } else {
            run_loader(mode, path, zz, csize, ref, dsize, off, dsize - off, 0x1000, 1);
        }
    } else if (strcmp(mode, "loader-mid") == 0) {
        unsigned long off = dsize / 4;
        unsigned long size = dsize / 4;

        if (size == 0) {
            printf("RESULT %s %s skipped (too small)\n", mode, path);
        } else {
            run_loader(mode, path, zz, csize, ref, dsize, off, size, 0x1000, 0);
        }
    } else if (strcmp(mode, "fuzz") == 0 && argc >= 6) {
        unsigned long state = strtoul(argv[4], NULL, 0) ^ (csize * 2654435761UL);
        long count = strtol(argv[5], NULL, 0);
        long i;
        unsigned char *m = malloc(csize ? csize : 1);
        char tag[64];

        for (i = 0; i < count; i++) {
            unsigned long len = csize;
            unsigned long kind = host_rng(&state) % 4;
            unsigned long j;
            unsigned long n;

            memcpy(m, zz, csize);
            if (csize == 0) {
                break;
            }
            if (kind == 0) { /* 1-4 bit flips */
                n = 1 + host_rng(&state) % 4;
                for (j = 0; j < n; j++) {
                    m[host_rng(&state) % csize] ^= (unsigned char)(1u << (host_rng(&state) % 8));
                }
            } else if (kind == 1) { /* a run of random bytes */
                unsigned long at = host_rng(&state) % csize;
                n = 1 + host_rng(&state) % 16;
                for (j = 0; j < n && at + j < csize; j++) {
                    m[at + j] = (unsigned char)host_rng(&state);
                }
            } else if (kind == 2) { /* truncation */
                len = host_rng(&state) % csize;
            } else { /* flip inside the first 64 bytes, where the block headers and code tables are */
                unsigned long lim = csize < 64 ? csize : 64;
                m[host_rng(&state) % lim] ^= (unsigned char)(1u << (host_rng(&state) % 8));
            }
            snprintf(tag, sizeof(tag), "fuzz#%ld/k%lu", i, kind);
            run_api(tag, path, m, len, ref, dsize, 0, 0);
            snprintf(tag, sizeof(tag), "fuzzpieces#%ld/k%lu", i, kind);
            run_api(tag, path, m, len, ref, dsize, 29, 0);
        }
        free(m);
    } else {
        fprintf(stderr, "unknown mode %s\n", mode);
        return 2;
    }
    free(zz);
    free(ref);
    return 0;
}
