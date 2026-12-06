/* Game-side glue for the JFIF harness: stands in for the asset service calls loadJfifAsset makes, then decodes an
 * image tile by tile the way tickFormatMessageWorker / rasterizeFormatMessageGlyphs (format_text_elements.c) do.
 * Compiled with the game headers; no libc headers here. */
#include "common.h"
#include "PR/os.h"

struct D_80111100_type;
void *loadJfifAsset(char *name, void *params, u8 *err, OSId dmaCtx);
s32 buildDebrisMeshFromCells(void *s, u8 *dst);
void freeJfifDecodeState(void *s);
void *host_malloc_exact(u32 n);
void host_free(void *p);

/* The first 0x30 bytes of JfifState, as buildFormatMessageGlyphBuffer fills them (JfifLoadParams). */
struct JfifParamsView {
    u16 widthAlign;  /* 0x00 tile width */
    u16 heightAlign; /* 0x02 tile height */
    u16 flags;       /* 0x04 */
    u16 pad06;
    u32 mode;        /* 0x08 2 RGBA16, 3 RGB888, 4 I4, 5 I8 */
    u32 unkC;        /* 0x0C heap flags, 0 or 4 */
    s16 adjust[3];   /* 0x10 */
    u16 pad16;
    f32 coef[4];     /* 0x18 */
    u16 scaleDivW;   /* 0x28 */
    u16 scaleDivH;   /* 0x2A */
    u8 pad2C[4];
}; /* size 0x30 */

s32 D_main_bss_80137CFC;

static u8 *gAssetData;
static u32 gAssetLen;

s32 get_asset_size_extra(s32 seg, char *name) {
    return gAssetLen; /* a raw (uncompressed) asset: decompressed_size, no extra */
}

s32 findAssetAcrossSegments(OSId id, struct D_80111100_type *msg, s32 seg, char *name, u16 flags) {
    return 1;
}

u8 setupAssetDma(OSId id, struct D_80111100_type *msg, void *h, u32 offset, u32 size, void *dst) {
    u8 *d = dst;
    u32 i;

    for (i = 0; i < size; i++) {
        d[i] = gAssetData[offset + i];
    }
    return 0;
}

s32 teardownAssetDma(OSId id, void *h) {
    return 0;
}

static u32 tileBytes(u32 mode, u32 tw, u32 th) {
    u32 unk04; /* bits per pixel x 2, as buildFormatMessageGlyphBuffer sets it */

    switch (mode) {
        case 2: unk04 = 4; break;
        case 3: unk04 = 8; break;
        case 4: unk04 = 1; break;
        case 5: unk04 = 2; break;
        default: unk04 = 8; break;
    }
    return (tw * th * unk04) / 2;
}

/* Decode one image. out_bpp: bytes per pixel stored in img (mode 2: 2, mode 3: 3, mode 5: 1, mode 4: 1 nibble
 * expanded). Returns the error byte from loadJfifAsset (0 = loaded). */
s32 glue_jfif_run(u8 *data, u32 len, u32 tw, u32 th, u32 flags, u32 mode, u32 sdw, u32 sdh, u8 *img, u32 img_cap,
                  u32 *img_w, u32 *img_h, u32 *tiles_total, u32 *tiles_done, u32 *jpeg_w, u32 *jpeg_h) {
    struct JfifParamsView params;
    u8 err = 0xEE;
    u8 *s;
    u8 *tile;
    u32 ow;
    u32 oh;
    u32 tx;
    u32 ty;
    u32 n;
    u32 i;
    u32 bytes;

    gAssetData = data;
    gAssetLen = len;
    {
        u8 *p = (u8 *)&params;
        for (i = 0; i < sizeof(params); i++) {
            p[i] = 0;
        }
    }
    params.widthAlign = tw;
    params.heightAlign = th;
    params.flags = flags;
    params.mode = mode;
    params.unkC = 0;
    params.scaleDivW = sdw;
    params.scaleDivH = sdh;

    s = loadJfifAsset("backdrop/harness", &params, &err, 0);
    *tiles_done = 0;
    *tiles_total = 0;
    if (s == NULL) {
        return err;
    }
    *jpeg_w = *(u16 *)(s + 0x3C);
    *jpeg_h = *(u16 *)(s + 0x3E);
    ow = (flags & 0x80) ? sdw : *jpeg_w;
    oh = (flags & 0x80) ? sdh : *jpeg_h;
    *img_w = ow;
    *img_h = oh;
    tx = (ow + tw - 1) / tw;
    ty = (oh + th - 1) / th;
    n = tx * ty; /* the tile count buildFormatMessageGlyphBuffer computes (unk08) */
    *tiles_total = n;
    bytes = tileBytes(mode, tw, th);
    tile = host_malloc_exact(bytes); /* rs_malloc(pix) in the game, exactly this size before its rounding */
    for (i = 0; i < n; i++) {
        u32 x0 = (i % tx) * tw;
        u32 y0 = (i / tx) * th;
        u32 r;
        u32 c;

        if (buildDebrisMeshFromCells(s, tile) == 0) {
            break;
        }
        (*tiles_done)++;
        for (r = 0; r < th; r++) {
            for (c = 0; c < tw; c++) {
                u32 X = x0 + c;
                u32 Y = y0 + r;
                u32 k = r * tw + c;

                if (X >= ow || Y >= oh) {
                    continue;
                }
                if (mode == 3) {
                    if ((Y * ow + X) * 3 + 2 < img_cap) {
                        img[(Y * ow + X) * 3 + 0] = tile[k * 3 + 0];
                        img[(Y * ow + X) * 3 + 1] = tile[k * 3 + 1];
                        img[(Y * ow + X) * 3 + 2] = tile[k * 3 + 2];
                    }
                } else if (mode == 2) {
                    u16 v = ((u16 *)tile)[k];

                    if ((Y * ow + X) * 3 + 2 < img_cap) { /* expanded to 8-bit RGB for comparison */
                        img[(Y * ow + X) * 3 + 0] = ((v >> 10) & 0x1F) << 3;
                        img[(Y * ow + X) * 3 + 1] = ((v >> 5) & 0x1F) << 3;
                        img[(Y * ow + X) * 3 + 2] = (v & 0x1F) << 3;
                    }
                } else if (mode == 5) {
                    if (Y * ow + X < img_cap) {
                        img[Y * ow + X] = tile[k];
                    }
                } else if (mode == 4) {
                    u8 b = tile[k >> 1];

                    if (Y * ow + X < img_cap) { /* even column in the low nibble, odd in the high nibble */
                        img[Y * ow + X] = (c & 1) ? (b & 0xF0) : ((b & 0x0F) << 4);
                    }
                }
            }
        }
    }
    host_free(tile);
    freeJfifDecodeState(s);
    return 0;
}
