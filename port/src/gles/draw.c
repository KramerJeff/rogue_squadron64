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
    slot->has_mips = 0;
    slot->last_used = frame_number;
    glBindTexture(GL_TEXTURE_2D, slot->name);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    if (t->ktx2 != NULL || t->hd_key[0] != '\0') {
        u8 *owned_ktx = NULL;
        u32 owned_size = 0;
        const u8 *ktx_data = t->ktx2;
        u32 ktx_size = t->ktx2_size;
        Rs64Ktx2Info kinfo;

        if (ktx_data == NULL && rs64_hd_pack_load(t->hd_key, &owned_ktx, &owned_size, NULL, NULL)) {
            ktx_data = owned_ktx;
            ktx_size = owned_size;
        }
        if (ktx_data != NULL && rs64_ktx2_parse(ktx_data, ktx_size, &kinfo) &&
            kinfo.level_count <= 16u &&
            (kinfo.vk_format == RS64_VK_FORMAT_R8G8B8A8_UNORM ||
             (kinfo.vk_format == RS64_VK_FORMAT_ASTC_4x4_UNORM_BLOCK && has_astc))) {
            Rs64Ktx2Level levels[16];
            u32 lvl;
            int all_ok = 1;
            for (lvl = 0; lvl < kinfo.level_count; lvl++) {
                if (!rs64_ktx2_level(ktx_data, ktx_size, &kinfo, lvl, &levels[lvl])) {
                    all_ok = 0;
                    break;
                }
            }
            if (all_ok) {
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_BASE_LEVEL, 0);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, (GLint)(kinfo.level_count - 1));
                for (lvl = 0; lvl < kinfo.level_count; lvl++) {
                    const Rs64Ktx2Level *ml = &levels[lvl];
                    if (kinfo.vk_format == RS64_VK_FORMAT_ASTC_4x4_UNORM_BLOCK) {
                        glCompressedTexImage2D(GL_TEXTURE_2D, (GLint)lvl, RS64_GL_COMPRESSED_RGBA_ASTC_4x4_KHR,
                                               (GLsizei)ml->width, (GLsizei)ml->height, 0, (GLsizei)ml->length,
                                               ktx_data + ml->offset);
                    } else {
                        glTexImage2D(GL_TEXTURE_2D, (GLint)lvl, GL_RGBA8, (GLsizei)ml->width, (GLsizei)ml->height, 0,
                                     GL_RGBA, GL_UNSIGNED_BYTE, ktx_data + ml->offset);
                    }
                }
                free(owned_ktx);
                slot->has_mips = kinfo.level_count > 1 ? 1 : 0;
                *out_has_mips = slot->has_mips;
                return slot->name;
            }
        }
        free(owned_ktx);
    }
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_BASE_LEVEL, 0);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, 0);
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
            frame_texture_mips[i] = mips;
        } else {
            frame_textures[i] = white;
            frame_texture_mips[i] = 0;
        }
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

static void bind_textures(const Rs64GfxFrame *f, const Rs64GfxDraw *d, const Rs64GlesProgram *p) {
    GLint filter = field(d->othermode_h, G_MDSFT_TEXTFILT, 2) == (G_TF_POINT >> G_MDSFT_TEXTFILT) ? GL_NEAREST : GL_LINEAR;
    int i;

    for (i = 0; i < 2; i++) {
        int index = i < d->texture_count ? d->texture[i] : -1;
        const Rs64GfxTexture *t = index >= 0 && (u32)index < f->texture_count && (u32)index < frame_texture_cap
                                      ? &f->textures[index]
                                      : NULL;
        const Rs64GfxTile *tile = &d->tile[i];
        float to_texel_s = d->st_in_texels ? 1.0f : d->texture_scale_s / 65536.0f / 32.0f;
        float to_texel_t = d->st_in_texels ? 1.0f : d->texture_scale_t / 65536.0f / 32.0f;
        float w = (t != NULL && t->n64_width != 0) ? t->n64_width : (t != NULL ? t->width : 1.0f);
        float h = (t != NULL && t->n64_height != 0) ? t->n64_height : (t != NULL ? t->height : 1.0f);
        u8 mips = (t != NULL && index >= 0) ? frame_texture_mips[index] : 0;

        glActiveTexture(GL_TEXTURE0 + i);
        glBindTexture(GL_TEXTURE_2D, t != NULL ? frame_textures[index] : white);
        if (t != NULL) {
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wrap(t->clamp_s, t->mirror_s));
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wrap(t->clamp_t, t->mirror_t));
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER,
                            filter == GL_LINEAR && mips ? GL_LINEAR_MIPMAP_LINEAR : filter);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, filter);
            if (mips && max_aniso > 1.0f) {
                glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAX_ANISOTROPY_EXT, max_aniso);
            }
        }
        if (p->tc[i] >= 0) {
            float ms = to_texel_s * shift_scale(tile->shifts);
            float mt = to_texel_t * shift_scale(tile->shiftt);
            glUniform4f(p->tc[i], ms / w, mt / h, -(tile->uls / 4.0f) / w, -(tile->ult / 4.0f) / h);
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

static void depth_state(const Rs64GfxDraw *d, u32 cycle) {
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
        glPolygonOffset(-1.0f, -1.0f);
    } else {
        glDisable(GL_POLYGON_OFFSET_FILL);
    }
}

static void scissor(const Rs64GfxDraw *d, float sx, float sy, int out_h) {
    if (d->scissor[2] <= d->scissor[0] || d->scissor[3] <= d->scissor[1]) {
        glDisable(GL_SCISSOR_TEST);
        return;
    }
    glEnable(GL_SCISSOR_TEST);
    glScissor((GLint)(d->scissor[0] / 4.0f * sx), (GLint)(out_h - d->scissor[3] / 4.0f * sy),
              (GLsizei)((d->scissor[2] - d->scissor[0]) / 4.0f * sx), (GLsizei)((d->scissor[3] - d->scissor[1]) / 4.0f * sy));
}

static int is_depth_fill(const Rs64GfxDraw *d) {
    return d->screen_space && d->texture_count == 0 && d->zimg != 0 && d->cimg == d->zimg;
}

static void depth_fill(const Rs64GfxFrame *f, const Rs64GfxDraw *d, float sx, float sy, int out_h) {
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
    glEnable(GL_SCISSOR_TEST);
    glScissor((GLint)(x0 * sx), (GLint)(out_h - y1 * sy), (GLsizei)((x1 - x0) * sx), (GLsizei)((y1 - y0) * sy));
    glDepthMask(GL_TRUE);
    glClearDepthf(1.0f);
    glClear(GL_DEPTH_BUFFER_BIT);
}

void rs64_gles_draw_frame(const Rs64GfxFrame *f) {
    int out_w;
    int out_h;
    float fb_w = f->width != 0 ? (float)f->width : DEFAULT_WIDTH;
    float fb_h = f->height != 0 ? (float)f->height : DEFAULT_HEIGHT;
    float sx;
    float sy;
    u32 i;

    setup();
    frame_number++;
    rs64_gles_size(&out_w, &out_h);
    sx = out_w / fb_w;
    sy = out_h / fb_h;
    glBindFramebuffer(GL_FRAMEBUFFER, rs64_gles_framebuffer());
    glViewport(0, 0, out_w, out_h);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_FALSE);
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)(f->vertex_count * sizeof(Rs64GfxVertex)), f->vertices, GL_STREAM_DRAW);
    upload_frame_textures(f);

    for (i = 0; i < f->draw_count; i++) {
        const Rs64GfxDraw *d = &f->draws[i];
        u32 cycle = d->othermode_h & (3u << G_MDSFT_CYCLETYPE);
        const Rs64GlesProgram *p;

        if (d->vertex_count == 0) {
            continue;
        }
        if (is_depth_fill(d)) {
            depth_fill(f, d, sx, sy, out_h);
            continue;
        }
        p = rs64_gles_program(d);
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
        bind_textures(f, d, p);
        blend_state(d, cycle);
        depth_state(d, cycle);
        scissor(d, sx, sy, out_h);
        glDrawArrays(GL_TRIANGLES, (GLint)d->first_vertex, (GLsizei)d->vertex_count);
    }
    glDisable(GL_SCISSOR_TEST);
}
