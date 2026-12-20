#include <GLES3/gl3.h>

#include "../settings.h"
#include "gles.h"

static GLuint msaa_fbo;
static GLuint msaa_colour;
static GLuint msaa_depth;
static int msaa_samples;
static int msaa_width;
static int msaa_height;

int rs64_msaa_samples(int setting, int gl_max_samples) {
    int wanted = setting == RS64_AA_4X ? 4 : setting == RS64_AA_2X ? 2 : 0;

    if (wanted > gl_max_samples) {
        wanted = gl_max_samples;
    }
    return wanted > 1 ? wanted : 0;
}

static void release(void) {
    if (msaa_fbo != 0) {
        glDeleteFramebuffers(1, &msaa_fbo);
        glDeleteRenderbuffers(1, &msaa_colour);
        glDeleteRenderbuffers(1, &msaa_depth);
    }
    msaa_fbo = 0;
    msaa_colour = 0;
    msaa_depth = 0;
    msaa_width = 0;
    msaa_height = 0;
}

static int build(int width, int height) {
    if (msaa_fbo == 0) {
        glGenFramebuffers(1, &msaa_fbo);
        glGenRenderbuffers(1, &msaa_colour);
        glGenRenderbuffers(1, &msaa_depth);
    }
    glBindRenderbuffer(GL_RENDERBUFFER, msaa_colour);
    glRenderbufferStorageMultisample(GL_RENDERBUFFER, msaa_samples, GL_RGBA8, width, height);
    glBindRenderbuffer(GL_RENDERBUFFER, msaa_depth);
    glRenderbufferStorageMultisample(GL_RENDERBUFFER, msaa_samples, GL_DEPTH_COMPONENT24, width, height);
    glBindFramebuffer(GL_FRAMEBUFFER, msaa_fbo);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, msaa_colour);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, msaa_depth);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        release();
        msaa_samples = 0;
        glBindFramebuffer(GL_FRAMEBUFFER, rs64_gles_framebuffer());
        return 0;
    }
    msaa_width = width;
    msaa_height = height;
    glDisable(GL_SCISSOR_TEST);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glViewport(0, 0, width, height);
    glClearColor(0, 0, 0, 1);
    glClearDepthf(1);
    glDepthMask(GL_TRUE);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glBindFramebuffer(GL_FRAMEBUFFER, rs64_gles_framebuffer());
    return 1;
}

void rs64_gles_msaa_resize(int width, int height) {
    if (msaa_samples == 0 || (width == msaa_width && height == msaa_height)) {
        return;
    }
    build(width, height);
}

int rs64_gles_msaa_set(int setting) {
    GLint max_samples = 0;
    int samples;
    int width;
    int height;

    glGetIntegerv(GL_MAX_SAMPLES, &max_samples);
    samples = rs64_msaa_samples(setting, max_samples);
    if (samples == msaa_samples) {
        return msaa_samples;
    }
    msaa_samples = samples;
    if (samples == 0) {
        release();
        return 0;
    }
    rs64_gles_size(&width, &height);
    build(width, height);
    return msaa_samples;
}

unsigned int rs64_gles_draw_framebuffer(void) {
    return msaa_samples != 0 ? msaa_fbo : rs64_gles_framebuffer();
}

void rs64_gles_msaa_resolve(void) {
    if (msaa_samples == 0) {
        return;
    }
    glDisable(GL_SCISSOR_TEST);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, msaa_fbo);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, rs64_gles_framebuffer());
    glBlitFramebuffer(0, 0, msaa_width, msaa_height, 0, 0, msaa_width, msaa_height, GL_COLOR_BUFFER_BIT, GL_NEAREST);
    glBindFramebuffer(GL_FRAMEBUFFER, rs64_gles_framebuffer());
}
