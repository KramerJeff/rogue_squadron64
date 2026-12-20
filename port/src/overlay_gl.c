#include <GLES3/gl3.h>

#include "gles/gles.h"
#include "overlay.h"

static GLuint texture;
static GLuint framebuffer;
static unsigned int generation;
static unsigned char pixels[RS64_OVERLAY_W * RS64_OVERLAY_H * 4];

static void upload(const Rs64FrameStats *s) {
    GLint bound;
    GLint alignment;
    GLint row_length;

    glGetIntegerv(GL_TEXTURE_BINDING_2D, &bound);
    glGetIntegerv(GL_UNPACK_ALIGNMENT, &alignment);
    glGetIntegerv(GL_UNPACK_ROW_LENGTH, &row_length);
    if (texture == 0) {
        glGenTextures(1, &texture);
        glBindTexture(GL_TEXTURE_2D, texture);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, RS64_OVERLAY_W, RS64_OVERLAY_H, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glGenFramebuffers(1, &framebuffer);
        glBindFramebuffer(GL_READ_FRAMEBUFFER, framebuffer);
        glFramebufferTexture2D(GL_READ_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, texture, 0);
    }
    rs64_overlay_render(s, pixels);
    glBindTexture(GL_TEXTURE_2D, texture);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, RS64_OVERLAY_W, RS64_OVERLAY_H, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
    glPixelStorei(GL_UNPACK_ALIGNMENT, alignment);
    glPixelStorei(GL_UNPACK_ROW_LENGTH, row_length);
    glBindTexture(GL_TEXTURE_2D, (GLuint)bound);
}

void rs64_overlay_draw(const Rs64FrameStats *s, int changed, int w, int h, int tw, int th) {
    int x;
    int y;
    int pw;
    int ph;

    if (generation != rs64_gles_generation()) {
        generation = rs64_gles_generation();
        texture = 0;
        framebuffer = 0;
    }
    if (texture == 0 || changed) {
        upload(s);
    }
    rs64_overlay_place(w, h, tw, th, &x, &y, &pw, &ph);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, framebuffer);
    glBlitFramebuffer(0, 0, RS64_OVERLAY_W, RS64_OVERLAY_H, x, h - y, x + pw, h - y - ph, GL_COLOR_BUFFER_BIT,
                      GL_NEAREST);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, rs64_gles_framebuffer());
}
