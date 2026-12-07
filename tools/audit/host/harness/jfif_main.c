/* JFIF harness: runs the game's JPEG decoder (src/menu_overlay/jfif_handling.c) on one backdrop image from the ROM
 * with one tile configuration, and writes the assembled image as a PNM for jpeg_compare.py.
 *
 *   jfif_harness <image.jpg> <out.pnm> <tile_w> <tile_h> <flags> <mode> [scaleDivW scaleDivH]
 *
 * flags/mode are the JfifState fields buildFormatMessageGlyphBuffer sets: flags 0x50 (the game's default),
 * 0xD0 (scaled), mode 2 (RGBA16), 3 (RGB), 4 (I4), 5 (I8).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "host_util.h"

long glue_jfif_run(unsigned char *data, unsigned long len, unsigned long tw, unsigned long th, unsigned long flags,
                   unsigned long mode, unsigned long sdw, unsigned long sdh, unsigned char *img,
                   unsigned long img_cap, unsigned long *img_w, unsigned long *img_h, unsigned long *tiles_total,
                   unsigned long *tiles_done, unsigned long *jpeg_w, unsigned long *jpeg_h);

int main(int argc, char **argv) {
    unsigned char *data;
    unsigned long len;
    unsigned long tw, th, flags, mode, sdw = 0, sdh = 0;
    unsigned long w = 0, h = 0, tt = 0, td = 0, jw = 0, jh = 0;
    unsigned long cap = 4096UL * 4096UL * 3UL;
    unsigned long chans;
    unsigned char *img;
    long err;
    FILE *f;

    if (argc < 7) {
        fprintf(stderr, "usage: %s image.jpg out.pnm tile_w tile_h flags mode [sdw sdh]\n", argv[0]);
        return 2;
    }
    data = host_read_file(argv[1], &len);
    tw = strtoul(argv[3], NULL, 0);
    th = strtoul(argv[4], NULL, 0);
    flags = strtoul(argv[5], NULL, 0);
    mode = strtoul(argv[6], NULL, 0);
    if (argc >= 9) {
        sdw = strtoul(argv[7], NULL, 0);
        sdh = strtoul(argv[8], NULL, 0);
    }
    img = calloc(cap, 1);
    err = glue_jfif_run(data, len, tw, th, flags, mode, sdw, sdh, img, cap, &w, &h, &tt, &td, &jw, &jh);
    if (err != 0) {
        printf("RESULT jfif %s LOADERR %ld tile=%lux%lu flags=0x%lx mode=%lu\n", argv[1], err, tw, th, flags, mode);
        return 0;
    }
    chans = (mode == 2 || mode == 3) ? 3 : 1;
    f = fopen(argv[2], "wb");
    if (f == NULL) {
        return 2;
    }
    fprintf(f, "P%c\n%lu %lu\n255\n", chans == 3 ? '6' : '5', w, h);
    fwrite(img, 1, w * h * chans, f);
    fclose(f);
    printf("RESULT jfif %s %s jpeg=%lux%lu out=%lux%lu tile=%lux%lu flags=0x%lx mode=%lu tiles=%lu/%lu\n", argv[1],
           td == tt ? "decoded" : "SHORT", jw, jh, w, h, tw, th, flags, mode, td, tt);
    free(img);
    free(data);
    return 0;
}
