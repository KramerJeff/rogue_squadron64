#include <math.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#include <GLES3/gl3.h>

#include "gles.h"
#include "../gfx/hd_pack.h"

#ifndef GL_TEXTURE_MAX_ANISOTROPY_EXT
#define GL_TEXTURE_MAX_ANISOTROPY_EXT 0x84FE
#endif
#ifndef GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT
#define GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT 0x84FF
#endif

#define TEXTURE_CACHE 1024
#define DEFAULT_WIDTH 320
#define DEFAULT_HEIGHT 240

typedef struct {
    u64 key;
    u16 width, height;
    GLuint name;
    u8 has_mips;
    u8 has_lod_state;
    u32 last_used;
} CachedTexture;

static CachedTexture textures[TEXTURE_CACHE];
static u32 frame_number;
static GLuint vao;
static GLuint vbo;
static GLuint white;
static GLuint *frame_textures;
static u8 *frame_texture_mips;
static u32 frame_texture_cap;
static int has_astc;
static float max_aniso = 1.0f;
static int widescreen_on;

void rs64_gles_set_widescreen(int on) {
    __atomic_store_n(&widescreen_on, on, __ATOMIC_RELAXED);
}

static u32 field(u32 w, int shift, int width) {
    return (w >> shift) & ((1u << width) - 1);
}

static void colour(int location, u32 rgba) {
    if (location >= 0) {
        glUniform4f(location, (rgba >> 24) / 255.0f, ((rgba >> 16) & 0xFF) / 255.0f, ((rgba >> 8) & 0xFF) / 255.0f,
                    (rgba & 0xFF) / 255.0f);
    }
}

static void setup(void) {
    static const u8 white_texel[4] = {255, 255, 255, 255};
    const char *exts;

    if (vao != 0) {
        return;
    }
    exts = (const char *)glGetString(GL_EXTENSIONS);
    if (exts != NULL) {
        has_astc = strstr(exts, "GL_KHR_texture_compression_astc_ldr") != NULL;
        rs64_hd_pack_set_astc_supported(has_astc);
        if (strstr(exts, "GL_EXT_texture_filter_anisotropic") != NULL) {
            glGetFloatv(GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT, &max_aniso);
            if (max_aniso > 8.0f) {
                max_aniso = 8.0f;
            }
        }
    }
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glEnableVertexAttribArray(0);
    glEnableVertexAttribArray(1);
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, sizeof(Rs64GfxVertex), (void *)offsetof(Rs64GfxVertex, x));
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(Rs64GfxVertex), (void *)offsetof(Rs64GfxVertex, s));
    glVertexAttribPointer(2, 4, GL_UNSIGNED_BYTE, GL_TRUE, sizeof(Rs64GfxVertex), (void *)offsetof(Rs64GfxVertex, r));
    glGenTextures(1, &white);
    glBindTexture(GL_TEXTURE_2D, white);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, white_texel);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
}

static int upload_ktx2(const Rs64GfxTexture *t) {
    u8 *owned_ktx = NULL;
    u32 owned_size = 0;
    const u8 *ktx_data = t->ktx2;
    u32 ktx_size = t->ktx2_size;
    Rs64Ktx2Info kinfo;
    Rs64Ktx2Level levels[16];
    u32 lvl;
    int levels_ok = 0;

    if (ktx_data == NULL && rs64_hd_pack_load(t->hd_key, &owned_ktx, &owned_size, NULL, NULL)) {
        ktx_data = owned_ktx;
        ktx_size = owned_size;
    }
    if (ktx_data != NULL && rs64_ktx2_parse(ktx_data, ktx_size, &kinfo) && kinfo.level_count <= 16u &&
        (kinfo.vk_format == RS64_VK_FORMAT_R8G8B8A8_UNORM ||
         (kinfo.vk_format == RS64_VK_FORMAT_ASTC_4x4_UNORM_BLOCK && has_astc))) {
        levels_ok = 1;
        for (lvl = 0; lvl < kinfo.level_count; lvl++) {
            if (!rs64_ktx2_level(ktx_data, ktx_size, &kinfo, lvl, &levels[lvl])) {
                levels_ok = 0;
                break;
            }
        }
    }
    if (!levels_ok) {
        free(owned_ktx);
        return -1;
    }
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_BASE_LEVEL, 0);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, (GLint)(kinfo.level_count - 1));
    for (lvl = 0; lvl < kinfo.level_count; lvl++) {
        const Rs64Ktx2Level *ml = &levels[lvl];
        if (kinfo.vk_format == RS64_VK_FORMAT_ASTC_4x4_UNORM_BLOCK) {
            glCompressedTexImage2D(GL_TEXTURE_2D, (GLint)lvl, RS64_GL_COMPRESSED_RGBA_ASTC_4x4_KHR, (GLsizei)ml->width,
                                   (GLsizei)ml->height, 0, (GLsizei)ml->length, ktx_data + ml->offset);
        } else {
            glTexImage2D(GL_TEXTURE_2D, (GLint)lvl, GL_RGBA8, (GLsizei)ml->width, (GLsizei)ml->height, 0, GL_RGBA,
                         GL_UNSIGNED_BYTE, ktx_data + ml->offset);
        }
    }
    free(owned_ktx);
    return kinfo.level_count > 1 ? 1 : 0;
}

static GLuint upload(const Rs64GfxTexture *t, u8 *out_has_mips) {
    CachedTexture *slot = NULL;
    u32 i;

    for (i = 0; i < TEXTURE_CACHE; i++) {
        CachedTexture *c = &textures[i];
        if (c->name != 0 && c->key == t->key && c->width == t->width && c->height == t->height) {
            c->last_used = frame_number;
            *out_has_mips = c->has_mips;
            return c->name;
        }
        if (slot == NULL || c->name == 0 || (slot->name != 0 && c->last_used < slot->last_used)) {
            slot = c;
        }
    }
    if (slot->name == 0) {
        glGenTextures(1, &slot->name);
    }
    slot->key = t->key;
    slot->width = t->width;
    slot->height = t->height;
    slot->last_used = frame_number;
    glBindTexture(GL_TEXTURE_2D, slot->name);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    if (slot->has_lod_state) {
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, 1000);
        if (max_aniso > 1.0f) {
            glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAX_ANISOTROPY_EXT, 1.0f);
        }
        slot->has_lod_state = 0;
    }
    slot->has_mips = 0;
    if (t->ktx2 != NULL || t->hd_key[0] != '\0') {
        int mips = upload_ktx2(t);
        slot->has_lod_state = 1;
        if (mips >= 0) {
            slot->has_mips = (u8)mips;
            *out_has_mips = slot->has_mips;
            return slot->name;
        }
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, 0);
    }
    if (t->rgba != NULL) {
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, t->width, t->height, 0, GL_RGBA, GL_UNSIGNED_BYTE, t->rgba);
    } else {
        static const u8 fallback_white[4] = {255, 255, 255, 255};
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, fallback_white);
    }
    *out_has_mips = 0;
    return slot->name;
}

static void upload_frame_textures(const Rs64GfxFrame *f) {
    u32 i;

    if (f->texture_count > frame_texture_cap) {
        GLuint *grown = realloc(frame_textures, f->texture_count * sizeof(*grown));
        u8 *grown_mips;
        if (grown == NULL) {
            return;
        }
        frame_textures = grown;
        grown_mips = realloc(frame_texture_mips, f->texture_count * sizeof(*grown_mips));
        if (grown_mips == NULL) {
            return;
        }
        frame_texture_mips = grown_mips;
        frame_texture_cap = f->texture_count;
    }
    for (i = 0; i < f->texture_count; i++) {
        const Rs64GfxTexture *t = &f->textures[i];
        u8 mips = 0;
        if ((t->rgba != NULL || t->ktx2 != NULL || t->hd_key[0] != '\0') && t->width != 0 && t->height != 0) {
            frame_textures[i] = upload(t, &mips);
        } else {
            frame_textures[i] = white;
        }
        frame_texture_mips[i] = mips;
    }
}

static GLint wrap(int clamp, int mirror) {
    return clamp ? GL_CLAMP_TO_EDGE : mirror ? GL_MIRRORED_REPEAT : GL_REPEAT;
}

static float shift_scale(u8 shift) {
    if (shift == 0) {
        return 1.0f;
    }
    return shift <= 10 ? 1.0f / (float)(1 << shift) : (float)(1 << (16 - shift));
}

static int point_filtered(const Rs64GfxDraw *d) {
    return field(d->othermode_h, G_MDSFT_TEXTFILT, 2) == (G_TF_POINT >> G_MDSFT_TEXTFILT);
}

static void bind_textures(const Rs64GfxFrame *f, const Rs64GfxDraw *d, const Rs64GlesProgram *p, int sharp) {
    GLint filter = point_filtered(d) ? GL_NEAREST : GL_LINEAR;
    GLint sampling = sharp ? GL_LINEAR : filter;
    int i;

    for (i = 0; i < 2; i++) {
        int index = i < d->texture_count ? d->texture[i] : -1;
        const Rs64GfxTexture *t = index >= 0 && (u32)index < f->texture_count && (u32)index < frame_texture_cap
                                      ? &f->textures[index]
                                      : NULL;
        const Rs64GfxTile *tile = &d->tile[i];
        float to_texel_s = d->st_in_texels ? 1.0f : d->texture_scale_s / 65536.0f / 32.0f;
        float to_texel_t = d->st_in_texels ? 1.0f : d->texture_scale_t / 65536.0f / 32.0f;
        float w = t != NULL ? (t->n64_width != 0 ? t->n64_width : t->width) : 1.0f;
        float h = t != NULL ? (t->n64_height != 0 ? t->n64_height : t->height) : 1.0f;
        u8 mips = t != NULL ? frame_texture_mips[index] : 0;

        glActiveTexture(GL_TEXTURE0 + i);
        glBindTexture(GL_TEXTURE_2D, t != NULL ? frame_textures[index] : white);
        if (t != NULL) {
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wrap(t->clamp_s, t->mirror_s));
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wrap(t->clamp_t, t->mirror_t));
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER,
                            sampling == GL_LINEAR && mips ? GL_LINEAR_MIPMAP_LINEAR : sampling);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, sampling);
            if (mips && max_aniso > 1.0f) {
                glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAX_ANISOTROPY_EXT, max_aniso);
            }
        }
        if (p->tc[i] >= 0) {
            float ms = to_texel_s * shift_scale(tile->shifts);
            float mt = to_texel_t * shift_scale(tile->shiftt);
            float centre = filter == GL_LINEAR && !d->screen_space ? 0.5f : 0.0f;
            glUniform4f(p->tc[i], ms / w, mt / h, (centre - tile->uls / 4.0f) / w, (centre - tile->ult / 4.0f) / h);
        }
    }
    glActiveTexture(GL_TEXTURE0);
}

static void blend_state(const Rs64GfxDraw *d, u32 cycle) {
    u32 l = d->othermode_l;
    u32 a = field(l, 24, 2);
    u32 m = field(l, 20, 2);
    u32 b = field(l, 16, 2);

    if (cycle == G_CYC_FILL || cycle == G_CYC_COPY || !(l & FORCE_BL) || m != G_BL_CLR_MEM) {
        glDisable(GL_BLEND);
        return;
    }
    if (b == G_BL_1MA) {
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    } else if (b == G_BL_1) {
        glEnable(GL_BLEND);
        glBlendFunc(a == G_BL_A_IN ? GL_SRC_ALPHA : GL_ONE, GL_ONE);
    } else {
        glDisable(GL_BLEND);
    }
}

static void depth_state(const Rs64GfxDraw *d, u32 cycle, int out_h) {
    u32 l = d->othermode_l;
    int compare = (l & Z_CMP) != 0;
    int update = (l & Z_UPD) != 0;

    if (d->screen_space || cycle == G_CYC_FILL || cycle == G_CYC_COPY || (!compare && !update)) {
        glDisable(GL_DEPTH_TEST);
        glDisable(GL_POLYGON_OFFSET_FILL);
        return;
    }
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(compare ? GL_LEQUAL : GL_ALWAYS);
    glDepthMask(update ? GL_TRUE : GL_FALSE);
    if ((l & ZMODE_DEC) == ZMODE_DEC) {
        glEnable(GL_POLYGON_OFFSET_FILL);
        glPolygonOffset(rs64_gles_decal_factor(out_h), -1.0f);
    } else {
        glDisable(GL_POLYGON_OFFSET_FILL);
    }
}

typedef struct {
    float sx;
    float ox;
    float out_w;
    int wide;
    float out_h;
    Rs64ViOutput y;
} Placement;

static void clip_rows(const Placement *pl, float x0, float x1, float top, float bottom) {
    GLint t;
    GLint b;
    int x;
    int w;

    top = top > pl->y.top ? top : pl->y.top;
    bottom = bottom < pl->y.bottom ? bottom : pl->y.bottom;
    t = (GLint)lroundf(top);
    b = (GLint)lroundf(bottom);
    if (b < t) {
        b = t;
    }
    rs64_gles_span(x0 + pl->ox, x1 + pl->ox, pl->sx, &x, &w);
    glEnable(GL_SCISSOR_TEST);
    glScissor(x, (GLint)pl->out_h - b, w, b - t);
}

static void scissor(const Rs64GfxDraw *d, const Placement *pl, float fb_w) {
    float x0 = d->scissor[0] / 4.0f;
    float x1 = d->scissor[2] / 4.0f;
    int full = d->scissor[2] <= d->scissor[0] || d->scissor[3] <= d->scissor[1];

    if (pl->wide && d->wide && (full || (x0 <= 1.0f && x1 >= fb_w - 1.0f))) {
        x0 = -pl->ox;
        x1 = fb_w + pl->ox;
    } else if (full) {
        x0 = 0;
        x1 = fb_w;
    }
    if (full) {
        clip_rows(pl, x0, x1, pl->y.top, pl->y.bottom);
        return;
    }
    clip_rows(pl, x0, x1, pl->y.offset + d->scissor[1] / 4.0f * pl->y.scale,
              pl->y.offset + d->scissor[3] / 4.0f * pl->y.scale);
}

static void black_sides(const Placement *pl, float fb_w) {
    int x;
    int w;
    GLint out_w = (GLint)pl->out_w;
    GLint h = (GLint)pl->out_h;

    if (!pl->wide) {
        return;
    }
    rs64_gles_span(pl->ox, fb_w + pl->ox, pl->sx, &x, &w);
    glEnable(GL_SCISSOR_TEST);
    glClearColor(0, 0, 0, 1);
    if (x > 0) {
        glScissor(0, 0, x, h);
        glClear(GL_COLOR_BUFFER_BIT);
    }
    if (x + w < out_w) {
        glScissor(x + w, 0, out_w - (x + w), h);
        glClear(GL_COLOR_BUFFER_BIT);
    }
    glDisable(GL_SCISSOR_TEST);
}

static void black_bands(const Placement *pl, int out_w) {
    GLint t = (GLint)lroundf(pl->y.top);
    GLint b = (GLint)lroundf(pl->y.bottom);
    GLint h = (GLint)pl->out_h;

    glEnable(GL_SCISSOR_TEST);
    glClearColor(0, 0, 0, 1);
    if (t > 0) {
        glScissor(0, h - t, out_w, t);
        glClear(GL_COLOR_BUFFER_BIT);
    }
    if (b < h) {
        glScissor(0, 0, out_w, h - b);
        glClear(GL_COLOR_BUFFER_BIT);
    }
    glDisable(GL_SCISSOR_TEST);
}

static int is_depth_fill(const Rs64GfxDraw *d) {
    return d->screen_space && d->texture_count == 0 && d->zimg != 0 && d->cimg == d->zimg;
}

static void depth_fill(const Rs64GfxFrame *f, const Rs64GfxDraw *d, const Placement *pl) {
    float x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f;
    u32 i;

    for (i = d->first_vertex; i < d->first_vertex + d->vertex_count; i++) {
        const Rs64GfxVertex *v = &f->vertices[i];
        x0 = v->x < x0 ? v->x : x0;
        y0 = v->y < y0 ? v->y : y0;
        x1 = v->x > x1 ? v->x : x1;
        y1 = v->y > y1 ? v->y : y1;
    }
    if (x1 <= x0 || y1 <= y0) {
        return;
    }
    clip_rows(pl, x0, x1, pl->y.offset + y0 * pl->y.scale, pl->y.offset + y1 * pl->y.scale);
    glDepthMask(GL_TRUE);
    glClearDepthf(1.0f);
    glClear(GL_DEPTH_BUFFER_BIT);
}

void rs64_gles_draw_frame(const Rs64GfxFrame *f) {
    int out_w;
    int out_h;
    float fb_w = f->width != 0 ? (float)f->width : DEFAULT_WIDTH;
    float fb_h = f->height != 0 ? (float)f->height : DEFAULT_HEIGHT;
    Placement pl;
    float view_w;
    u32 i;

    setup();
    frame_number++;
    rs64_gles_size(&out_w, &out_h);
    view_w = rs64_gles_virtual_width(fb_w, out_w, out_h, __atomic_load_n(&widescreen_on, __ATOMIC_RELAXED));
    pl.wide = view_w > fb_w;
    pl.ox = (view_w - fb_w) / 2.0f;
    pl.sx = out_w / view_w;
    pl.out_w = (float)out_w;
    pl.out_h = (float)out_h;
    if (f->vi.valid) {
        rs64_vi_place_output(&f->vi, out_h, &pl.y);
    } else {
        pl.y.offset = 0;
        pl.y.scale = out_h / fb_h;
        pl.y.top = 0;
        pl.y.bottom = (float)out_h;
    }
    glBindFramebuffer(GL_FRAMEBUFFER, rs64_gles_draw_framebuffer());
    glViewport(0, 0, out_w, out_h);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    black_bands(&pl, out_w);
    black_sides(&pl, fb_w);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_FALSE);
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)(f->vertex_count * sizeof(Rs64GfxVertex)), f->vertices, GL_STREAM_DRAW);
    upload_frame_textures(f);

    for (i = 0; i < f->draw_count; i++) {
        const Rs64GfxDraw *d = &f->draws[i];
        u32 cycle = d->othermode_h & (3u << G_MDSFT_CYCLETYPE);
        const Rs64GlesProgram *p;
        int sharp;

        if (d->vertex_count == 0) {
            continue;
        }
        if (is_depth_fill(d)) {
            depth_fill(f, d, &pl);
            continue;
        }
        sharp = d->screen_space && point_filtered(d) && pl.sx > 1.0f;
        p = rs64_gles_program(d, sharp);
        glUseProgram(p->program);
        colour(p->prim, d->prim_color);
        colour(p->env, d->env_color);
        colour(p->fog, d->fog_color);
        colour(p->blend, d->blend_color);
        if (p->lod >= 0) {
            glUniform1f(p->lod, d->prim_lod_frac / 255.0f);
        }
        if (p->screen >= 0) {
            glUniform1i(p->screen, d->screen_space ? 1 : 0);
        }
        if (p->vp_scale >= 0) {
            glUniform4fv(p->vp_scale, 1, d->viewport_scale);
        }
        if (p->vp_trans >= 0) {
            glUniform4fv(p->vp_trans, 1, d->viewport_trans);
        }
        if (p->fb >= 0) {
            glUniform2f(p->fb, view_w, fb_h);
        }
        if (p->xoff >= 0) {
            glUniform1f(p->xoff, pl.ox + d->x_shift);
        }
        if (p->ymap >= 0) {
            glUniform2f(p->ymap, pl.y.scale / out_h, pl.y.offset / out_h);
        }
        bind_textures(f, d, p, sharp);
        blend_state(d, cycle);
        depth_state(d, cycle, out_h);
        scissor(d, &pl, fb_w);
        glDrawArrays(GL_TRIANGLES, (GLint)d->first_vertex, (GLsizei)d->vertex_count);
    }
    glDisable(GL_SCISSOR_TEST);
    rs64_gles_msaa_resolve();
}
