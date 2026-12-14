#ifndef RS64_GFX_H
#define RS64_GFX_H

#include <PR/ultratypes.h>
#include <PR/sptask.h>
#include <PR/mbi.h>

typedef struct {
    float x, y, z, w;
    float s, t;
    u8 r, g, b, a;
} Rs64GfxVertex;

typedef struct {
    u8 fmt, siz;
    u16 line, tmem;
    u8 palette;
    u8 cms, cmt;
    u8 masks, maskt;
    u8 shifts, shiftt;
    u16 uls, ult, lrs, lrt;
} Rs64GfxTile;

typedef struct {
    u32 width, height;
    u8 *rgba;
} Rs64GfxTexture;

typedef struct Rs64GfxDraw {
    u32 othermode_h, othermode_l;
    u32 combine_hi, combine_lo;
    u32 geometry_mode;
    u32 prim_color, env_color, fog_color, blend_color, fill_color;
    u8 prim_lod_min, prim_lod_frac;
    u16 prim_z, prim_dz;
    u16 scissor[4];
    u8 scissor_mode;
    float viewport_scale[4], viewport_trans[4];
    int texture_count;
    int texture[2];
    Rs64GfxTile tile[2];
    int screen_space;
    u32 first_vertex, vertex_count;
} Rs64GfxDraw;

typedef struct Rs64GfxFrame {
    Rs64GfxVertex *vertices;
    u32 vertex_count, vertex_cap;
    Rs64GfxDraw *draws;
    u32 draw_count, draw_cap;
    Rs64GfxTexture *textures;
    u32 texture_count, texture_cap;
    u32 cimg;
    u32 width, height;
    u32 commands;
    u32 unknown;
    u32 errors;
    u32 lit_reported;
} Rs64GfxFrame;

typedef struct {
    Rs64GfxDraw draw;
    u16 texture_scale_s, texture_scale_t;
    u8 texture_level, texture_tile, texture_on;
    u32 cimg;
    u16 cimg_width;
    u8 cimg_fmt, cimg_siz;
    u32 zimg;
} Rs64GfxState;

void rs64_gfx_run_task(OSTask *task);
void rs64_gfx_frame_reset(Rs64GfxFrame *f);
Rs64GfxVertex *rs64_gfx_frame_add_vertices(Rs64GfxFrame *f, u32 count);
Rs64GfxDraw *rs64_gfx_frame_add_draw(Rs64GfxFrame *f);
void rs64_gfx_error(Rs64GfxFrame *f, const char *what, u32 op, u32 addr);
int rs64_gfx_geometry(Rs64GfxFrame *f, Rs64GfxState *s, const Gfx *cmd);
void rs64_gfx_interpret(u32 list, Rs64GfxFrame *f);
const Rs64GfxState *rs64_gfx_debug_state(void);
void rs64_gfx_segment_set(int segment, u32 base);
void rs64_gfx_segments_reset(void);
void *rs64_gfx_resolve(u32 addr);
void *rs64_gfx_resolve_range(u32 addr, u32 size);
int rs64_gfx_image_window_ok(void);

#endif
