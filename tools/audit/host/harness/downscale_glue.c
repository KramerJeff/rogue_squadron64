/* Game-side glue for downscaleImageHalfResBoxFilter (src/main/image_downscale.c). The function takes a texture
 * entry (struct texture_entry, include/textures.h); image_downscale.c reads it through its own HalfImg view, and
 * this struct repeats that view (pixel pointer at 0, width 0x28, height 0x2A, format word 0x2E). */
#include "common.h"
#include "PR/ultratypes.h"

typedef struct {
    u8 *data;
    u8 pad4[0x24];
    u16 w;
    u16 h;
    u8 pad2C[2];
    u16 fmt;
    u8 pad30[4];
} GlueTexEntry; /* size 0x34, as struct texture_entry */

s32 downscaleImageHalfResBoxFilter(GlueTexEntry *img);

long glue_downscale(unsigned char *data, unsigned short w, unsigned short h, unsigned short fmt,
                    unsigned short *new_w, unsigned short *new_h) {
    GlueTexEntry e;
    s32 r;
    s32 i;

    for (i = 0; i < (s32)sizeof(e); i++) {
        ((u8 *)&e)[i] = 0;
    }
    e.data = data;
    e.w = w;
    e.h = h;
    e.fmt = fmt;
    r = downscaleImageHalfResBoxFilter(&e);
    *new_w = e.w;
    *new_h = e.h;
    return r;
}
