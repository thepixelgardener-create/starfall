#include "engine.h"

// Shader sources travel in the executable. No working directory or asset path.
static const char sky_source[] = {
#embed "sky.frag"
    , 0};
static const char mesh_vert[] = {
#embed "mesh.vert"
    , 0};
static const char mesh_frag[] = {
#embed "mesh.frag"
    , 0};
static const char fx_vert[] = {
#embed "fx.vert"
    , 0};
static const char fx_frag[] = {
#embed "fx.frag"
    , 0};
static const char cells_source[] = {
#embed "cells.frag"
    , 0};
static const char blur_source[] = {
#embed "blur.frag"
    , 0};
static const char finish_source[] = {
#embed "finish.frag"
    , 0};
static const char quad[] = "#version 330 core\n"
                           "out vec2 uv; void main(){ uv=vec2((gl_VertexID<<1)&2,gl_VertexID&2);"
                           "gl_Position=vec4(uv*2.-1.,0.,1.); }";

enum { SKY, MESH, FX, CELLS, BLUR, FINISH, PROGRAMS };
enum { IMAGE, GLOW, HALO, GRID, TARGETS };
enum { GRAIN = TARGETS, LETTERS, STROKES, TEXTURES };
enum { MODELS = 13 };
static GLuint prog[PROGRAMS], tex[TEXTURES], fbo[TARGETS], depth;
static GLuint meshes[MODELS], shape[MODELS], particles, effects, empty;
static GLsizei vertices[MODELS];
static int sw, sh, cols, rows;
static float view[4];

static GLuint shader(GLenum kind, const char *src) {
    GLuint id = glCreateShader(kind);
    glShaderSource(id, 1, &src, NULL);
    glCompileShader(id);
    GLint ok;
    glGetShaderiv(id, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char msg[2048];
        glGetShaderInfoLog(id, sizeof msg, NULL, msg);
        fprintf(stderr, "Shader compilation failed: %s\n", msg);
        glDeleteShader(id);
        return 0;
    }
    return id;
}
GLuint program(const char *vert, const char *frag) {
    GLuint v = shader(GL_VERTEX_SHADER, vert), f = shader(GL_FRAGMENT_SHADER, frag);
    if (!v || !f)
        return 0;
    GLuint id = glCreateProgram();
    glAttachShader(id, v);
    glAttachShader(id, f);
    glLinkProgram(id);
    glDeleteShader(v);
    glDeleteShader(f);
    GLint ok;
    glGetProgramiv(id, GL_LINK_STATUS, &ok);
    if (!ok) {
        char msg[2048];
        glGetProgramInfoLog(id, sizeof msg, NULL, msg);
        fprintf(stderr, "Shader link failed: %s\n", msg);
        glDeleteProgram(id);
        return 0;
    }
    return id;
}
static void filter(GLint how, GLint wrap) {
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, how);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, how);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wrap);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wrap);
}
static void sampler(int p, const char *name, int slot) {
    glUseProgram(prog[p]);
    glUniform1i(glGetUniformLocation(prog[p], name), slot);
}
static void bind(int slot, int id) {
    glActiveTexture(GL_TEXTURE0 + slot);
    glBindTexture(GL_TEXTURE_2D, tex[id]);
}
static void attribute(int index, int count, int stride, int offset, int divisor) {
    glEnableVertexAttribArray(index);
    glVertexAttribPointer(index, count, GL_FLOAT, GL_FALSE, stride * sizeof(float),
                          (void *)(uintptr_t)(offset * sizeof(float)));
    glVertexAttribDivisor(index, divisor);
}

bool renderer_open(void) {
    prog[SKY] = program(quad, sky_source);
    prog[MESH] = program(mesh_vert, mesh_frag);
    prog[FX] = program(fx_vert, fx_frag);
    prog[CELLS] = program(quad, cells_source);
    prog[BLUR] = program(quad, blur_source);
    prog[FINISH] = program(quad, finish_source);
    for (int j = 0; j < PROGRAMS; j++)
        if (!prog[j])
            return false;
    glGenTextures(TEXTURES, tex);
    glGenFramebuffers(TARGETS, fbo);
    glGenRenderbuffers(1, &depth);
    glGenVertexArrays(1, &empty);
    glGenBuffers(MODELS, meshes);
    glGenVertexArrays(MODELS, shape);
    glGenVertexArrays(1, &effects);
    glGenBuffers(1, &particles);
    glBindVertexArray(effects);
    glBindBuffer(GL_ARRAY_BUFFER, particles);
    for (int j = 0; j < 3; j++)
        attribute(j, 4, 12, 4 * j, 1);
    sampler(CELLS, "strokes", 1);
    sampler(FINISH, "cells", 1);
    sampler(FINISH, "letters", 2);
    sampler(FINISH, "halo", 3);
    static uint8_t noise[256 * 256 * 3];
    uint32_t n = 544117;
    for (size_t j = 0; j < sizeof noise; j++) {
        n = n * 1664525u + 1013904223u;
        noise[j] = (uint8_t)(n >> 24);
    }
    bind(0, GRAIN);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, 256, 256, 0, GL_RGB, GL_UNSIGNED_BYTE, noise);
    filter(GL_LINEAR, GL_REPEAT);
    bind(0, LETTERS);
    build_letters();
    filter(GL_NEAREST, GL_CLAMP_TO_EDGE);
    hud_open();
    return glGetError() == GL_NO_ERROR;
}

void renderer_close(void) {
    hud_close();
    for (int i = 0; i < PROGRAMS; i++)
        glDeleteProgram(prog[i]);
    glDeleteVertexArrays(MODELS, shape);
    glDeleteVertexArrays(1, &effects);
    glDeleteVertexArrays(1, &empty);
    glDeleteBuffers(MODELS, meshes);
    glDeleteBuffers(1, &particles);
    glDeleteFramebuffers(TARGETS, fbo);
    glDeleteRenderbuffers(1, &depth);
    glDeleteTextures(TEXTURES, tex);
}

void sf_strokes(const uint8_t *lookup, size_t n) {
    if (n != 65536)
        return;
    bind(0, STROKES);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_R8, 256, 256, 0, GL_RED, GL_UNSIGNED_BYTE, lookup);
    filter(GL_NEAREST, GL_CLAMP_TO_EDGE);
}

void sf_mesh(int id, const float *v, size_t n) {
    if (id < 0 || id >= MODELS || n % 30)
        return;
    glBindVertexArray(shape[id]);
    glBindBuffer(GL_ARRAY_BUFFER, meshes[id]);
    glBufferData(GL_ARRAY_BUFFER, n * sizeof(float), v, GL_STATIC_DRAW);
    attribute(0, 3, 10, 0, 0);
    attribute(1, 3, 10, 3, 0);
    attribute(2, 4, 10, 6, 0);
    vertices[id] = (GLsizei)(n / 10);
}

static bool target(int i, int w, int h) {
    glBindFramebuffer(GL_FRAMEBUFFER, fbo[i]);
    bind(0, i);
    glTexImage2D(GL_TEXTURE_2D, 0, i == GRID ? GL_RGBA8 : GL_R11F_G11F_B10F, w, h, 0, GL_RGBA, GL_FLOAT,
                 NULL);
    filter(i == GRID ? GL_NEAREST : GL_LINEAR, GL_CLAMP_TO_EDGE);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, tex[i], 0);
    if (i == IMAGE) {
        glBindRenderbuffer(GL_RENDERBUFFER, depth);
        glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, w, h);
        glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, depth);
    }
    return glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
}

static bool fit(const FrameData *s) {
    viewport_fit(s->width, s->height);
    float w = screen.w, h = screen.h;
    // Bound the lighting cost on HiDPI screens. Final glyphs and overlay
    // are always sampled at the real pixel resolution of the display.
    float scale = fminf(1.f, fminf(1536.f / w, 960.f / h));
    int x = SDL_max(8, (int)lroundf(w * scale)), y = SDL_max(8, (int)lroundf(h * scale));
    if (x != sw || y != sh) {
        sw = x;
        sh = y;
        if (!target(IMAGE, x, y) || !target(GLOW, x / 4, y / 4) || !target(HALO, x / 4, y / 4))
            return false;
    }
    float size = fmaxf(3.f, roundf(fmaxf(4.f, fminf(h / 200.f, w / 296.f)) * powf(1.22f, screen.density)));
    x = SDL_max(1, (int)roundf(w / size));
    y = SDL_max(1, (int)roundf(h / (size * 1.66f)));
    if (x != cols || y != rows) {
        cols = x;
        rows = y;
        if (!target(GRID, cols, rows))
            return false;
    }
    view[0] = (screen.left + s->shake * sinf(s->step * 1.758f) * screen.unit) / w;
    view[1] = (screen.top + s->shake * cosf(s->step * 2.351f) * screen.unit) / h;
    view[2] = screen.unit / w;
    view[3] = screen.unit / h;
    return true;
}

static void triangle(void) {
    glBindVertexArray(empty);
    glDrawArrays(GL_TRIANGLES, 0, 3);
}

static void batch(const Particle *fx, size_t count, float time) {
    if (!count)
        return;
    GLuint p = prog[FX];
    glUseProgram(p);
    bind(0, GRAIN);
    glUniform4fv(glGetUniformLocation(p, "view"), 1, view);
    glUniform1f(glGetUniformLocation(p, "time"), time);
    glEnable(GL_BLEND);
    glBlendFunc(GL_ONE, GL_ONE);
    glBindVertexArray(effects);
    glBindBuffer(GL_ARRAY_BUFFER, particles);
    glBufferData(GL_ARRAY_BUFFER, sizeof(Particle) * count, fx, GL_STREAM_DRAW);
    glDrawArraysInstanced(GL_TRIANGLE_STRIP, 0, 4, (GLsizei)count);
    glDisable(GL_BLEND);
}

static void models(const Instance *objects, size_t count, const Particle *fx, size_t n) {
    GLuint p = prog[MESH];
    glUseProgram(p);
    glEnable(GL_DEPTH_TEST);
    glUniform4fv(glGetUniformLocation(p, "view"), 1, view);
    float lights[8][4];
    int num = 0;
    for (size_t i = 0; i < n && num < 8; i++) {
        if (fx[i].kind != 6 && fx[i].kind != 2 && fx[i].kind != 3)
            continue;
        float *l = lights[num++];
        l[0] = fx[i].x;
        l[1] = fx[i].y;
        l[2] = fx[i].kind == 6 ? .06f : .45f;
        l[3] = fx[i].power * (fx[i].r > .6f ? .79f : -.39f);
    }
    glUniform1i(glGetUniformLocation(p, "count"), num);
    if (num)
        glUniform4fv(glGetUniformLocation(p, "lamps"), num, lights[0]);
    GLint pose = glGetUniformLocation(p, "pose"), angles = glGetUniformLocation(p, "angles"),
          tint = glGetUniformLocation(p, "tint");
    for (size_t j = 0; j < count; j++) {
        const Instance *o = objects + j;
        unsigned id = (unsigned)o->mesh;
        if (id >= MODELS)
            continue;
        glUniform4fv(pose, 1, &o->x);
        glUniform4fv(angles, 1, &o->pitch);
        glUniform4fv(tint, 1, &o->r);
        glBindVertexArray(shape[id]);
        glDrawArrays(GL_TRIANGLES, 0, vertices[id]);
    }
    glDisable(GL_DEPTH_TEST);
}

static void finish(const FrameData *s) {
    GLuint p = prog[BLUR];
    glUseProgram(p);
    glViewport(0, 0, sw / 4, sh / 4);
    for (int j = 0; j < 2; j++) {
        glBindFramebuffer(GL_FRAMEBUFFER, fbo[j ? HALO : GLOW]);
        glUniform2f(glGetUniformLocation(p, "axis"), j ? 0 : 4.f / sw, j ? 4.f / sh : 0);
        glUniform1i(glGetUniformLocation(p, "first"), !j);
        bind(0, j ? GLOW : IMAGE);
        triangle();
    }
    bind(0, IMAGE);
    if (screen.style != 1) {
        p = prog[CELLS];
        glUseProgram(p);
        glBindFramebuffer(GL_FRAMEBUFFER, fbo[GRID]);
        glViewport(0, 0, cols, rows);
        bind(1, STROKES);
        glUniform2f(glGetUniformLocation(p, "grid"), cols, rows);
        triangle();
    }
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, screen.w, screen.h);
    p = prog[FINISH];
    glUseProgram(p);
    bind(1, GRID);
    bind(2, LETTERS);
    bind(3, HALO);
    glUniform2f(glGetUniformLocation(p, "grid"), cols, rows);
    glUniform1f(glGetUniformLocation(p, "style"), screen.style);
    glUniform1f(glGetUniformLocation(p, "damage"), s->damage);
    glUniform1f(glGetUniformLocation(p, "dimmer"), s->phase >= 2 ? .4f : 1.f);
    glUniform1f(glGetUniformLocation(p, "flash"), s->flash);
    if (s->phase == 0)
        glUniform4f(glGetUniformLocation(p, "box"), 0, 0, 1, 1);
    else
        glUniform4f(glGetUniformLocation(p, "box"), screen.left / screen.w, screen.top / screen.h,
                    (screen.left + screen.wide) / screen.w, (screen.top + screen.tall) / screen.h);
    triangle();
}

static void label(char *to, const uint8_t *src, size_t n) {
    n = SDL_min(n, 63u);
    if (n)
        memcpy(to, src, n);
    to[n] = 0;
}
int sf_frame(const FrameData *s, const Instance *objects, size_t n, const Particle *fx, size_t count,
             size_t behind, const Marker *marks, size_t total, const uint8_t *name, size_t n1,
             const uint8_t *wave, size_t n2, const uint8_t *text, size_t n3) {
    if (!fit(s) || behind > count)
        return 0;
    glBindFramebuffer(GL_FRAMEBUFFER, fbo[IMAGE]);
    glViewport(0, 0, sw, sh);
    glClear(GL_DEPTH_BUFFER_BIT);
    GLuint p = prog[SKY];
    glUseProgram(p);
    bind(0, GRAIN);
    glUniform4f(glGetUniformLocation(p, "scene"), s->time, screen.w / (float)screen.h, (s->sector - 1) % 3,
                s->phase == 0);
    glUniform1f(glGetUniformLocation(p, "course"), s->boss ? 1.f : s->progress);
    glUniform2f(glGetUniformLocation(p, "flight"), s->warp, s->pan);
    triangle();
    if (s->phase != 0) {
        glEnable(GL_SCISSOR_TEST);
        glScissor((int)(screen.left * sw / screen.w), (int)(screen.top * sh / screen.h),
                  (int)ceilf(screen.wide * sw / screen.w), (int)ceilf(screen.tall * sh / screen.h));
    }
    batch(fx, behind, s->time);
    models(objects, n, fx, count);
    if (count > behind)
        batch(fx + behind, count - behind, s->time);
    glDisable(GL_SCISSOR_TEST);
    finish(s);
    char a[64], b[64], c[64];
    label(a, name, n1);
    label(b, wave, n2);
    label(c, text, n3);
    draw_hud(s, a, b, c, objects, n, marks, total);
    present();
    return 1;
}

// Only the offline diagnostic reads back a framebuffer.
int sf_capture(void) {
    if (!diagnostic)
        return 0;
    const char *path = SDL_getenv("STARFALL_CAPTURE");
    if (!path)
        return 1;
    int w = screen.w, h = screen.h;
    SDL_Surface *pic = SDL_CreateSurface(w, h, SDL_PIXELFORMAT_RGBA32);
    if (!pic)
        return 0;
    glReadPixels(0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, pic->pixels);
    bool ok = SDL_FlipSurface(pic, SDL_FLIP_VERTICAL) && SDL_SavePNG(pic, path);
    SDL_DestroySurface(pic);
    return ok && glGetError() == GL_NO_ERROR;
}
