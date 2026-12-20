#include <GLES3/gl3.h>
#include <stdio.h>

#include "panel.h"

static const char *vertex_source = "#version 300 es\n"
                                   "uniform vec2 extent;\n"
                                   "out vec2 uv;\n"
                                   "void main() {\n"
                                   "    vec2 p = vec2(float(gl_VertexID & 1), float(gl_VertexID >> 1));\n"
                                   "    uv = vec2(p.x, 1.0 - p.y) * extent;\n"
                                   "    gl_Position = vec4(p * 2.0 - 1.0, 0.0, 1.0);\n"
                                   "}\n";

static const char *fragment_source = "#version 300 es\n"
                                     "precision mediump float;\n"
                                     "uniform sampler2D image;\n"
                                     "in vec2 uv;\n"
                                     "out vec4 colour;\n"
                                     "void main() {\n"
                                     "    colour = texture(image, uv);\n"
                                     "}\n";

static GLuint texture;
static GLuint program;
static GLuint vao;
static GLint extent_at;
static GLint image_at;
static int failed;
static unsigned char pixels[RS64_PANEL_W * RS64_PANEL_H * 4];

static GLuint compile(GLenum kind, const char *source) {
    GLuint s = glCreateShader(kind);
    GLint ok = 0;
    glShaderSource(s, 1, &source, NULL);
    glCompileShader(s);
    glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[512];
        glGetShaderInfoLog(s, sizeof(log), NULL, log);
        fprintf(stderr, "rs64: panel shader: %s\n", log);
        glDeleteShader(s);
        return 0;
    }
    return s;
}

static int setup(void) {
    GLuint vs;
    GLuint fs;
    GLint ok = 0;
    GLint bound;

    vs = compile(GL_VERTEX_SHADER, vertex_source);
    fs = compile(GL_FRAGMENT_SHADER, fragment_source);
    if (vs == 0 || fs == 0) {
        return 0;
    }
    program = glCreateProgram();
    glAttachShader(program, vs);
    glAttachShader(program, fs);
    glLinkProgram(program);
    glDeleteShader(vs);
    glDeleteShader(fs);
    glGetProgramiv(program, GL_LINK_STATUS, &ok);
    if (!ok) {
        fprintf(stderr, "rs64: panel shader did not link\n");
        glDeleteProgram(program);
        program = 0;
        return 0;
    }
    extent_at = glGetUniformLocation(program, "extent");
    image_at = glGetUniformLocation(program, "image");
    glGenVertexArrays(1, &vao);
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &bound);
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, RS64_PANEL_W, RS64_PANEL_H, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glBindTexture(GL_TEXTURE_2D, (GLuint)bound);
    return 1;
}

void rs64_panel_draw(int w, int h) {
    GLint old_program;
    GLint old_vao;
    GLint old_active;
    GLint old_texture;
    GLint old_sampler;
    GLint old_viewport[4];
    GLint alignment;
    GLint row_length;
    GLboolean blend;
    GLboolean depth;
    GLboolean cull;
    GLboolean scissor;
    int x;
    int y;
    int pw;
    int ph;

    if (!rs64_panel_open() || failed) {
        return;
    }
    if (program == 0 && !setup()) {
        failed = 1;
        return;
    }
    rs64_panel_render(pixels);
    rs64_panel_place(w, h, &x, &y, &pw, &ph);

    glGetIntegerv(GL_CURRENT_PROGRAM, &old_program);
    glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &old_vao);
    glGetIntegerv(GL_ACTIVE_TEXTURE, &old_active);
    glGetIntegerv(GL_VIEWPORT, old_viewport);
    glGetIntegerv(GL_UNPACK_ALIGNMENT, &alignment);
    glGetIntegerv(GL_UNPACK_ROW_LENGTH, &row_length);
    blend = glIsEnabled(GL_BLEND);
    depth = glIsEnabled(GL_DEPTH_TEST);
    cull = glIsEnabled(GL_CULL_FACE);
    scissor = glIsEnabled(GL_SCISSOR_TEST);
    glActiveTexture(GL_TEXTURE0);
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &old_texture);
    glGetIntegerv(GL_SAMPLER_BINDING, &old_sampler);

    glBindTexture(GL_TEXTURE_2D, texture);
    glBindSampler(0, 0);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, RS64_PANEL_W, RS64_PANEL_H, GL_RGBA, GL_UNSIGNED_BYTE, pixels);

    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glDisable(GL_SCISSOR_TEST);
    glEnable(GL_BLEND);
    glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ZERO, GL_ONE);
    glViewport(x, h - y - ph, pw, ph);
    glUseProgram(program);
    glUniform1i(image_at, 0);
    glUniform2f(extent_at, 1.0f, (float)rs64_panel_height() / RS64_PANEL_H);
    glBindVertexArray(vao);
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);

    glBindVertexArray((GLuint)old_vao);
    glUseProgram((GLuint)old_program);
    glViewport(old_viewport[0], old_viewport[1], old_viewport[2], old_viewport[3]);
    glBindSampler(0, (GLuint)old_sampler);
    glBindTexture(GL_TEXTURE_2D, (GLuint)old_texture);
    glActiveTexture((GLenum)old_active);
    glPixelStorei(GL_UNPACK_ALIGNMENT, alignment);
    glPixelStorei(GL_UNPACK_ROW_LENGTH, row_length);
    if (!blend) {
        glDisable(GL_BLEND);
    }
    if (depth) {
        glEnable(GL_DEPTH_TEST);
    }
    if (cull) {
        glEnable(GL_CULL_FACE);
    }
    if (scissor) {
        glEnable(GL_SCISSOR_TEST);
    }
}
