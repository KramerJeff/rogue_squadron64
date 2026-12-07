/* downscaleImageHalfResBoxFilter harness.
 *
 *   downscale_harness <width> <height> <format word> [pixels.rgb]
 *
 * Runs the downscaler once on an image of width * height 3-byte pixels held in a heap block of exactly that size
 * (the game downscales the pixels in place inside the loaded HMT file). Without a pixel file the image is a
 * synthetic gradient. Prints
 *   RESULT downscale <tag> ran ret <r> size <w>x<h> -> <w'>x<h'> writes <n> of <cap> bytes
 * where <n> is the number of bytes the function's output loops store (3 * max(w/2, 2) * max(h/2, 2) when it
 * processes the image), so a store past the block shows up both here and as an AddressSanitizer report.
 *
 * The output pixel values are not compared: the function picks the low byte of each 16-bit sum with
 * ((u8 *)px)[1], a big-endian byte offset, so on this little-endian host it stores the high byte (0) instead.
 * That is a harness artefact (endianness), not a game bug. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "host_util.h"

long glue_downscale(unsigned char *data, unsigned short w, unsigned short h, unsigned short fmt,
                    unsigned short *new_w, unsigned short *new_h);

int main(int argc, char **argv) {
    unsigned long w, h, fmt, cap, n, len;
    unsigned short nw = 0, nh = 0;
    unsigned char *data;
    long r;
    unsigned long i;
    const char *tag;

    if (argc < 4) {
        fprintf(stderr, "usage: %s width height format [pixels.rgb]\n", argv[0]);
        return 2;
    }
    w = strtoul(argv[1], NULL, 0);
    h = strtoul(argv[2], NULL, 0);
    fmt = strtoul(argv[3], NULL, 0);
    cap = w * h * 3;
    data = malloc(cap ? cap : 1);
    if (argc >= 5) {
        unsigned char *f = host_read_file(argv[4], &len);
        if (len != cap) {
            printf("RESULT downscale %s BADINPUT %lu bytes, want %lu\n", argv[4], len, cap);
            return 0;
        }
        memcpy(data, f, cap);
        free(f);
        tag = argv[4];
    } else {
        for (i = 0; i < cap; i++) {
            data[i] = (unsigned char)((i / 3) * 7 + (i % 3) * 50);
        }
        tag = "synthetic";
    }
    {
        unsigned long w2 = w / 2, h2 = h / 2;
        int processes = (w >= 3 || h >= 3) && (fmt & 0xF) == 3 && !(fmt & 0x8000);

        n = processes ? 3 * (w2 > 2 ? w2 : 2) * (h2 > 2 ? h2 : 2) : 0;
    }
    r = glue_downscale(data, (unsigned short)w, (unsigned short)h, (unsigned short)fmt, &nw, &nh);
    {
        /* status: OVERRUN when the output loops store past the pixels; UNSETSIZE when the function returns 1
         * for a 0x8000 texture without downscaling it but stores its never-set w2/h2 as the new size (the known
         * original bug in image_downscale.c; the values printed are whatever the host left there) */
        const char *st = "ok";
        if (n > cap) {
            st = "OVERRUN";
        } else if (r == 1 && (fmt & 0x8000)) {
            st = "UNSETSIZE";
        }
        printf("RESULT downscale %s:%lux%lu:0x%04lX %s ret %ld size %lux%lu -> %ux%u writes %lu of %lu bytes\n",
               tag, w, h, fmt, st, r, w, h, nw, nh, n, cap);
    }
    free(data);
    return 0;
}
