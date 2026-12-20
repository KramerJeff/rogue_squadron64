#include <math.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#include <GLES3/gl3.h>

#include "gles.h"

#define TEXTURE_CACHE 1024
#define DEFAULT_WIDTH 320
#define DEFAULT_HEIGHT 240

typedef struct {
    u64 key;
    u16 width, height;
    GLuint name;
    u32 last_used;
} CachedTexture;

typedef struct {
    CachedTexture textures[TEXTURE_CACHE];
    u32 frame_number;
    GLuint vao;
    GLuint vbo;
    GLuint white;
    GLuint *frame_textures;
    u32 frame_texture_cap;
} DrawCache;

struct Rs64GlesTarget {
    int width, height;
    GLuint fbo, colour, depth;
    unsigned int generation;
    DrawCache cache;
};

static DrawCache top;

static void cache_forget(DrawCache *c) {
    memset(c->textures, 0, sizeof(c->textures));
    c->vao = 0;
    c->vbo = 0;
    c->white = 0;
}

void rs64_gles_draw_forget(void) {
    cache_forget(&top);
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

static void setup(DrawCache *c) {
    static const u8 white_texel[4] = {255, 255, 255, 255};

    if (c->vao != 0) {
        return;
    }
    glGenVertexArrays(1, &c->vao);
    glGenBuffers(1, &c->vbo);
    glBindVertexArray(c->vao);
    glBindBuffer(GL_ARRAY_BUFFER, c->vbo);
    glEnableVertexAttribArray(0);
    glEnableVertexAttribArray(1);
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, sizeof(Rs64GfxVertex), (void *)offsetof(Rs64GfxVertex, x));
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(Rs64GfxVertex), (void *)offsetof(Rs64GfxVertex, s));
    glVertexAttribPointer(2, 4, GL_UNSIGNED_BYTE, GL_TRUE, sizeof(Rs64GfxVertex), (void *)offsetof(Rs64GfxVertex, r));
    glGenTextures(1, &c->white);
    glBindTexture(GL_TEXTURE_2D, c->white);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, white_texel);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
}

static GLuint upload(DrawCache *cache, const Rs64GfxTexture *t) {
    CachedTexture *slot = NULL;
    u32 i;

    for (i = 0; i < TEXTURE_CACHE; i++) {
        CachedTexture *c = &cache->textures[i];
        if (c->name != 0 && c->key == t->key && c->width == t->width && c->height == t->height) {
            c->last_used = cache->frame_number;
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
    slot->last_used = cache->frame_number;
    glBindTexture(GL_TEXTURE_2D, slot->name);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, t->width, t->height, 0, GL_RGBA, GL_UNSIGNED_BYTE, t->rgba);
    return slot->name;
}

static void upload_frame_textures(DrawCache *c, const Rs64GfxFrame *f) {
    u32 i;

    if (f->texture_count > c->frame_texture_cap) {
        GLuint *grown = realloc(c->frame_textures, f->texture_count * sizeof(*grown));
        if (grown == NULL) {
            return;
        }
        c->frame_textures = grown;
        c->frame_texture_cap = f->texture_count;
    }
    for (i = 0; i < f->texture_count; i++) {
        const Rs64GfxTexture *t = &f->textures[i];
        c->frame_textures[i] = t->rgba != NULL && t->width != 0 && t->height != 0 ? upload(c, t) : c->white;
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

static void bind_textures(const DrawCache *c, const Rs64GfxFrame *f, const Rs64GfxDraw *d, const Rs64GlesProgram *p,
                          int sharp) {
    int i;

    for (i = 0; i < 2; i++) {
        int index = i < d->texture_count ? d->texture[i] : -1;
        const Rs64GfxTexture *t = index >= 0 && (u32)index < f->texture_count ? &f->textures[index] : NULL;
        int nearest = t != NULL && t->nearest;
        GLint filter = point_filtered(d) || nearest ? GL_NEAREST : GL_LINEAR;
        GLint sampling = nearest ? GL_NEAREST : sharp ? GL_LINEAR : filter;
        const Rs64GfxTile *tile = &d->tile[i];
        float to_texel_s = d->st_in_texels ? 1.0f : d->texture_scale_s / 65536.0f / 32.0f;
        float to_texel_t = d->st_in_texels ? 1.0f : d->texture_scale_t / 65536.0f / 32.0f;
        float w = t != NULL ? t->width : 1.0f;
        float h = t != NULL ? t->height : 1.0f;

        glActiveTexture(GL_TEXTURE0 + i);
        glBindTexture(GL_TEXTURE_2D, t != NULL ? c->frame_textures[index] : c->white);
        if (t != NULL) {
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wrap(t->clamp_s, t->mirror_s));
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wrap(t->clamp_t, t->mirror_t));
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, sampling);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, sampling);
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
    rs64_gles_span(x0, x1, pl->sx, &x, &w);
    glEnable(GL_SCISSOR_TEST);
    glScissor(x, (GLint)pl->out_h - b, w, b - t);
}

static void scissor(const Rs64GfxDraw *d, const Placement *pl, float fb_w) {
    if (d->scissor[2] <= d->scissor[0] || d->scissor[3] <= d->scissor[1]) {
        clip_rows(pl, 0, fb_w, pl->y.top, pl->y.bottom);
        return;
    }
    clip_rows(pl, d->scissor[0] / 4.0f, d->scissor[2] / 4.0f, pl->y.offset + d->scissor[1] / 4.0f * pl->y.scale,
              pl->y.offset + d->scissor[3] / 4.0f * pl->y.scale);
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

static void draw_into(DrawCache *c, const Rs64GfxFrame *f, GLuint fbo, int out_w, int out_h, int clear) {
    float fb_w = f->width != 0 ? (float)f->width : DEFAULT_WIDTH;
    float fb_h = f->height != 0 ? (float)f->height : DEFAULT_HEIGHT;
    Placement pl;
    u32 i;

    setup(c);
    c->frame_number++;
    pl.sx = out_w / fb_w;
    pl.out_h = (float)out_h;
    if (f->vi.valid) {
        rs64_vi_place_output(&f->vi, out_h, &pl.y);
    } else {
        pl.y.offset = 0;
        pl.y.scale = out_h / fb_h;
        pl.y.top = 0;
        pl.y.bottom = (float)out_h;
    }
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glViewport(0, 0, out_w, out_h);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    if (clear) {
        glDisable(GL_SCISSOR_TEST);
        glClearColor(0, 0, 0, 1);
        glClearDepthf(1.0f);
        glDepthMask(GL_TRUE);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    }
    black_bands(&pl, out_w);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_FALSE);
    glBindVertexArray(c->vao);
    glBindBuffer(GL_ARRAY_BUFFER, c->vbo);
    glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)(f->vertex_count * sizeof(Rs64GfxVertex)), f->vertices, GL_STREAM_DRAW);
    upload_frame_textures(c, f);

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
            glUniform2f(p->fb, fb_w, fb_h);
        }
        if (p->ymap >= 0) {
            glUniform2f(p->ymap, pl.y.scale / out_h, pl.y.offset / out_h);
        }
        bind_textures(c, f, d, p, sharp);
        blend_state(d, cycle);
        depth_state(d, cycle, out_h);
        scissor(d, &pl, fb_w);
        glDrawArrays(GL_TRIANGLES, (GLint)d->first_vertex, (GLsizei)d->vertex_count);
    }
    glDisable(GL_SCISSOR_TEST);
}

void rs64_gles_draw_frame(const Rs64GfxFrame *f) {
    int out_w;
    int out_h;

    rs64_gles_size(&out_w, &out_h);
    draw_into(&top, f, rs64_gles_framebuffer(), out_w, out_h, 0);
}

typedef struct {
    GLint read, draw;
} Bindings;

static Bindings save_bindings(void) {
    Bindings b = {0, 0};
    glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &b.read);
    glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &b.draw);
    return b;
}

static void restore_bindings(Bindings b) {
    glBindFramebuffer(GL_READ_FRAMEBUFFER, (GLuint)b.read);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, (GLuint)b.draw);
}

static int make_target_objects(Rs64GlesTarget *t) {
    Bindings bound = save_bindings();
    GLenum status;

    memset(&t->cache.textures, 0, sizeof(t->cache.textures));
    t->cache.vao = 0;
    t->cache.vbo = 0;
    t->cache.white = 0;
    glGenFramebuffers(1, &t->fbo);
    glGenRenderbuffers(1, &t->colour);
    glGenRenderbuffers(1, &t->depth);
    glBindRenderbuffer(GL_RENDERBUFFER, t->colour);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_RGBA8, t->width, t->height);
    glBindRenderbuffer(GL_RENDERBUFFER, t->depth);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, t->width, t->height);
    glBindFramebuffer(GL_FRAMEBUFFER, t->fbo);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, t->colour);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, t->depth);
    status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
    restore_bindings(bound);
    if (status != GL_FRAMEBUFFER_COMPLETE) {
        glDeleteFramebuffers(1, &t->fbo);
        glDeleteRenderbuffers(1, &t->colour);
        glDeleteRenderbuffers(1, &t->depth);
        t->fbo = 0;
        t->colour = 0;
        t->depth = 0;
        return 0;
    }
    t->generation = rs64_gles_generation();
    return 1;
}

static void delete_target_objects(Rs64GlesTarget *t) {
    u32 i;

    if (t->generation != rs64_gles_generation()) {
        return;
    }
    for (i = 0; i < TEXTURE_CACHE; i++) {
        if (t->cache.textures[i].name != 0) {
            glDeleteTextures(1, &t->cache.textures[i].name);
        }
    }
    if (t->cache.white != 0) {
        glDeleteTextures(1, &t->cache.white);
    }
    if (t->cache.vbo != 0) {
        glDeleteBuffers(1, &t->cache.vbo);
    }
    if (t->cache.vao != 0) {
        glDeleteVertexArrays(1, &t->cache.vao);
    }
    glDeleteFramebuffers(1, &t->fbo);
    glDeleteRenderbuffers(1, &t->colour);
    glDeleteRenderbuffers(1, &t->depth);
}

Rs64GlesTarget *rs64_gles_target_create(int width, int height) {
    Rs64GlesTarget *t;

    if (width <= 0 || height <= 0) {
        return NULL;
    }
    t = calloc(1, sizeof(*t));
    if (t == NULL) {
        return NULL;
    }
    t->width = width;
    t->height = height;
    if (!make_target_objects(t)) {
        rs64_gles_target_destroy(t);
        return NULL;
    }
    return t;
}

void rs64_gles_target_destroy(Rs64GlesTarget *t) {
    if (t == NULL) {
        return;
    }
    delete_target_objects(t);
    free(t->cache.frame_textures);
    free(t);
}

void rs64_gles_draw_frame_to(Rs64GlesTarget *t, const Rs64GfxFrame *f) {
    Bindings fbo;
    GLint vao = 0, buffer = 0, program = 0;
    GLint viewport[4];

    if (t == NULL) {
        return;
    }
    if (t->generation != rs64_gles_generation() && !make_target_objects(t)) {
        return;
    }
    fbo = save_bindings();
    glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &vao);
    glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &buffer);
    glGetIntegerv(GL_CURRENT_PROGRAM, &program);
    glGetIntegerv(GL_VIEWPORT, viewport);
    draw_into(&t->cache, f, t->fbo, t->width, t->height, 1);
    restore_bindings(fbo);
    glBindVertexArray((GLuint)vao);
    glBindBuffer(GL_ARRAY_BUFFER, (GLuint)buffer);
    glUseProgram((GLuint)program);
    glViewport(viewport[0], viewport[1], viewport[2], viewport[3]);
}

void rs64_gles_target_read_rgba(Rs64GlesTarget *t, u8 *out) {
    size_t row = (size_t)t->width * 4;
    u8 *flipped = malloc(row * t->height);
    Bindings fbo;
    int y;

    if (flipped == NULL) {
        return;
    }
    fbo = save_bindings();
    glBindFramebuffer(GL_FRAMEBUFFER, t->fbo);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, t->width, t->height, GL_RGBA, GL_UNSIGNED_BYTE, flipped);
    restore_bindings(fbo);
    for (y = 0; y < t->height; y++) {
        memcpy(out + (size_t)y * row, flipped + (size_t)(t->height - 1 - y) * row, row);
    }
    free(flipped);
}

unsigned int rs64_gles_target_framebuffer(const Rs64GlesTarget *t) {
    return t != NULL ? t->fbo : 0;
}
