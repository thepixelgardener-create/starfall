#include "engine.h"
#ifdef __x86_64__
#include <immintrin.h>
#endif

// Shader sources travel in the executable. No working directory or asset path.
static const char sky_source[] = {
#embed "shaders/sky.frag"
    , 0};
static const char mesh_vert[] = {
#embed "shaders/mesh.vert"
    , 0};
static const char mesh_frag[] = {
#embed "shaders/mesh.frag"
    , 0};
static const char fx_vert[] = {
#embed "shaders/fx.vert"
    , 0};
static const char fx_frag[] = {
#embed "shaders/fx.frag"
    , 0};
static const char cells_comp[] = {
#embed "shaders/cells.comp"
    , 0};
static const char blur_comp[] = {
#embed "shaders/blur.comp"
    , 0};
static const char finish_source[] = {
#embed "shaders/finish.frag"
    , 0};
static const char quad[] = "#version 450 core\n"
                           "out vec2 uv; void main(){ uv=vec2((gl_VertexID<<1)&2,gl_VertexID&2);"
                           "gl_Position=vec4(uv*2.-1.,0.,1.); }";

enum { SKY, MESH, FX, CELLS, BLUR, FINISH, PROGRAMS };
enum { IMAGE, GLOW, HALO, GRID, GRAIN, LETTERS, STROKES, WARP, TEXTURES };
enum { MODELS = 41 };
enum { MAX_INSTANCES = 1024, MAX_PARTICLES = 8192, MAX_LAMPS = 64, LAMP_RING_SLOTS = 256 };
enum { WARP_W = 64, WARP_H = 36 };

static GLuint prog[PROGRAMS], tex[TEXTURES], scene_fbo, depth, empty_vao;
static GLuint mesh_vao, mesh_vbo;
static GLint mesh_first[MODELS];
static GLsizei mesh_count[MODELS];
static float *mesh_stage[MODELS];
static size_t mesh_stage_floats[MODELS];
static bool meshes_baked;

// OpenGL 4.5 persistent coherent triple-buffered rings (pattern borrowed from b2d, MIT).
static GLuint inst_ssbo, fx_ssbo, lamp_ssbo;
static Instance *inst_map;
static Particle *fx_map;
static float *lamp_map;
static GLsync ring_fence[RING_SLOTS];
static GLuint gpu_query[RING_SLOTS];
static bool gpu_query_armed[RING_SLOTS];
static int ring_slot;
static size_t inst_used, lamp_used, lamp_stride = 8;

static int sw, sh, bw, bh, cols, rows;
static bool image_nearest;
static float view[4];

// Coupled spring-grid space warp (inspired by b2d's Swarm example, MIT).
typedef struct {
    float x, y, vx, vy;
} WarpKnot;
static WarpKnot warp_knots[WARP_W * WARP_H];
static float warp_upload[WARP_W * WARP_H * 2];
static bool warp_active;
static int warp_last_step = -1;
static int warp_last_phase = -1;
static float warp_last_flash = 0.f;

// Non-temporal AVX2 streaming copy into GPU-mapped ring memory (adapted from b2d/native/shim.c, MIT).
#ifdef __x86_64__
__attribute__((target("avx2"))) static void stream_avx2(char *dst, const char *src, size_t n) {
    for (size_t i = 0; i < n; i += 64) {
        _mm256_stream_si256((__m256i *)(dst + i), _mm256_loadu_si256((const __m256i *)(src + i)));
        _mm256_stream_si256((__m256i *)(dst + i + 32), _mm256_loadu_si256((const __m256i *)(src + i + 32)));
    }
    _mm_sfence();
}
void stream_copy(void *dst, const void *src, size_t bytes) {
    if (!bytes)
        return;
    static int has_avx2 = -1;
    if (has_avx2 < 0)
        has_avx2 = __builtin_cpu_supports("avx2") != 0;
    if (!has_avx2 || bytes < 128) {
        memcpy(dst, src, bytes);
        return;
    }
    char *d = (char *)dst;
    const char *s = (const char *)src;
    uintptr_t mis = (uintptr_t)d & 31u;
    if (mis) {
        size_t head = 32u - mis;
        memcpy(d, s, head);
        d += head;
        s += head;
        bytes -= head;
    }
    size_t whole = bytes & ~(size_t)63;
    if (whole)
        stream_avx2(d, s, whole);
    if (bytes > whole)
        memcpy(d + whole, s + whole, bytes - whole);
}
#else
void stream_copy(void *dst, const void *src, size_t bytes) {
    if (bytes)
        memcpy(dst, src, bytes);
}
#endif

static GLuint compile_shader(GLenum kind, const char *src) {
    GLuint id = glCreateShader(kind);
    glShaderSource(id, 1, &src, NULL);
    glCompileShader(id);
    GLint ok = 0;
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
    GLuint v = compile_shader(GL_VERTEX_SHADER, vert), f = compile_shader(GL_FRAGMENT_SHADER, frag);
    if (!v || !f) {
        glDeleteShader(v);
        glDeleteShader(f);
        return 0;
    }
    GLuint id = glCreateProgram();
    glAttachShader(id, v);
    glAttachShader(id, f);
    glLinkProgram(id);
    glDeleteShader(v);
    glDeleteShader(f);
    GLint ok = 0;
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

GLuint compute_program(const char *src) {
    GLuint c = compile_shader(GL_COMPUTE_SHADER, src);
    if (!c)
        return 0;
    GLuint id = glCreateProgram();
    glAttachShader(id, c);
    glLinkProgram(id);
    glDeleteShader(c);
    GLint ok = 0;
    glGetProgramiv(id, GL_LINK_STATUS, &ok);
    if (!ok) {
        char msg[2048];
        glGetProgramInfoLog(id, sizeof msg, NULL, msg);
        fprintf(stderr, "Compute shader link failed: %s\n", msg);
        glDeleteProgram(id);
        return 0;
    }
    return id;
}

static void tex_filter(GLuint t, GLint how, GLint wrap) {
    glTextureParameteri(t, GL_TEXTURE_MIN_FILTER, how);
    glTextureParameteri(t, GL_TEXTURE_MAG_FILTER, how);
    glTextureParameteri(t, GL_TEXTURE_WRAP_S, wrap);
    glTextureParameteri(t, GL_TEXTURE_WRAP_T, wrap);
}

static void *ring_create(GLuint *buf, size_t bytes) {
    GLbitfield flags = GL_MAP_WRITE_BIT | GL_MAP_PERSISTENT_BIT | GL_MAP_COHERENT_BIT;
    glCreateBuffers(1, buf);
    glNamedBufferStorage(*buf, (GLsizeiptr)bytes, NULL, flags);
    return glMapNamedBufferRange(*buf, 0, (GLsizeiptr)bytes, flags);
}

static void warp_reset(void) {
    memset(warp_knots, 0, sizeof warp_knots);
    memset(warp_upload, 0, sizeof warp_upload);
    warp_active = false;
    if (tex[WARP])
        glTextureSubImage2D(tex[WARP], 0, 0, 0, WARP_W, WARP_H, GL_RG, GL_FLOAT, warp_upload);
}

static void warp_push(float u, float v, float radius_u, float power) {
    float cx = u * (WARP_W - 1);
    float cy = v * (WARP_H - 1);
    float rx = radius_u * WARP_W;
    float ry = radius_u * WARP_H * (screen.w / fmaxf(1.f, (float)screen.h));
    float inv_rx = 1.f / fmaxf(0.001f, rx);
    float inv_ry = 1.f / fmaxf(0.001f, ry);
    int x0 = SDL_max(0, (int)floorf(cx - rx));
    int x1 = SDL_min(WARP_W - 1, (int)ceilf(cx + rx));
    int y0 = SDL_max(0, (int)floorf(cy - ry));
    int y1 = SDL_min(WARP_H - 1, (int)ceilf(cy + ry));
    for (int j = y0; j <= y1; j++) {
        float dy = (j - cy) * inv_ry;
        float dy2 = dy * dy;
        for (int i = x0; i <= x1; i++) {
            float dx = (i - cx) * inv_rx;
            float d2 = dx * dx + dy2;
            if (d2 < 0.9604f) {
                float d = sqrtf(d2) + 0.02f;
                float p = power * (1.f - d) / d;
                WarpKnot *k = &warp_knots[j * WARP_W + i];
                k->vx += dx * p;
                k->vy += dy * p;
                warp_active = true;
            }
        }
    }
}

static void warp_step(const FrameData *s, const Particle *fx, size_t count) {
    if (s->phase != 1 || s->reduced_motion) {
        if (warp_active)
            warp_reset();
        warp_last_phase = s->phase;
        warp_last_step = s->step;
        warp_last_flash = s->flash;
        return;
    }
    int dstep = (warp_last_phase == 1 && s->step >= warp_last_step) ? SDL_min(s->step - warp_last_step, 4) : 1;
    if (warp_last_phase != 1 && warp_active)
        warp_reset();
    warp_last_phase = s->phase;
    warp_last_step = s->step;
    if (dstep == 0)
        return;

    if (s->flash > warp_last_flash + 0.35f) {
        // Brief, crisp radial pulse on bomb detonation.
        warp_push(0.5f, 0.5f, 0.42f, 0.11f);
    }
    warp_last_flash = s->flash;

    for (size_t i = 0; i < count; i++) {
        int kind = (int)fx[i].kind;
        if (kind == 6 && fx[i].age < 0.16f) {
            float u = view[0] + fx[i].x * view[2];
            float v = view[1] + fx[i].y * view[3];
            float rad = SDL_clamp(fx[i].w * view[2] * 1.8f, 0.04f, 0.16f);
            warp_push(u, v, rad, 0.022f * fminf(fx[i].power, 2.0f));
        } else if (kind == 5 && fx[i].power > 0.7f) {
            float u = view[0] + fx[i].x * view[2];
            float v = view[1] + fx[i].y * view[3];
            float rad = SDL_clamp(fx[i].w * view[2] * 1.6f, 0.05f, 0.18f);
            warp_push(u, v, rad, 0.026f * fminf(fx[i].power, 1.8f));
        }
    }

    // Skip simulation and GPU texture upload completely when the grid is at rest.
    if (!warp_active)
        return;

    // Near-critically damped spring grid: crisp ~0.35s snap without lingering wobble.
    const float dt = 1.f / 60.f;
    const float slow = 1.f / (1.f + 14.5f * dt);
    bool live = false;
    for (int iter = 0; iter < dstep; iter++) {
        live = false;
        for (int j = 0; j < WARP_H; j++) {
            bool edge_y = (j == 0 || j == WARP_H - 1);
            int row = j * WARP_W;
            for (int i = 0; i < WARP_W; i++) {
                int at = row + i;
                WarpKnot k = warp_knots[at];
                float avg_x, avg_y;
                if (!edge_y && i > 0 && i + 1 < WARP_W) {
                    avg_x = (warp_knots[at - 1].x + warp_knots[at + 1].x +
                             warp_knots[at - WARP_W].x + warp_knots[at + WARP_W].x) * 0.25f;
                    avg_y = (warp_knots[at - 1].y + warp_knots[at + 1].y +
                             warp_knots[at - WARP_W].y + warp_knots[at + WARP_W].y) * 0.25f;
                } else {
                    float sx = 0.f, sy = 0.f, n = 0.f;
                    if (i > 0) { sx += warp_knots[at - 1].x; sy += warp_knots[at - 1].y; n += 1.f; }
                    if (i + 1 < WARP_W) { sx += warp_knots[at + 1].x; sy += warp_knots[at + 1].y; n += 1.f; }
                    if (j > 0) { sx += warp_knots[at - WARP_W].x; sy += warp_knots[at - WARP_W].y; n += 1.f; }
                    if (j + 1 < WARP_H) { sx += warp_knots[at + WARP_W].x; sy += warp_knots[at + WARP_W].y; n += 1.f; }
                    float inv_n = 1.f / n;
                    avg_x = sx * inv_n;
                    avg_y = sy * inv_n;
                }
                k.vx = (k.vx + ((avg_x - k.x) * 160.f - k.x * 95.f) * dt) * slow;
                k.vy = (k.vy + ((avg_y - k.y) * 160.f - k.y * 95.f) * dt) * slow;
                k.x = SDL_clamp(k.x + k.vx * dt, -0.014f, 0.014f);
                k.y = SDL_clamp(k.y + k.vy * dt, -0.014f, 0.014f);
                if (fabsf(k.x) < 0.00015f && fabsf(k.vx) < 0.001f) { k.x = 0.f; k.vx = 0.f; }
                if (fabsf(k.y) < 0.00015f && fabsf(k.vy) < 0.001f) { k.y = 0.f; k.vy = 0.f; }
                if (k.x != 0.f || k.y != 0.f || k.vx != 0.f || k.vy != 0.f)
                    live = true;
                warp_knots[at] = k;
            }
        }
    }
    for (int i = 0; i < WARP_W * WARP_H; i++) {
        warp_upload[i * 2] = warp_knots[i].x;
        warp_upload[i * 2 + 1] = warp_knots[i].y;
    }
    glTextureSubImage2D(tex[WARP], 0, 0, 0, WARP_W, WARP_H, GL_RG, GL_FLOAT, warp_upload);
    warp_active = live;
}

bool renderer_open(void) {
    prog[SKY] = program(quad, sky_source);
    prog[MESH] = program(mesh_vert, mesh_frag);
    prog[FX] = program(fx_vert, fx_frag);
    prog[CELLS] = compute_program(cells_comp);
    prog[BLUR] = compute_program(blur_comp);
    prog[FINISH] = program(quad, finish_source);
    for (int j = 0; j < PROGRAMS; j++)
        if (!prog[j])
            return false;

    glCreateFramebuffers(1, &scene_fbo);
    glCreateRenderbuffers(1, &depth);
    glCreateVertexArrays(1, &empty_vao);

    GLint ssbo_align = 256;
    glGetIntegerv(GL_SHADER_STORAGE_BUFFER_OFFSET_ALIGNMENT, &ssbo_align);
    size_t align_bytes = (size_t)SDL_max(ssbo_align, 32);
    lamp_stride = (align_bytes + 31u) / 32u;

    inst_map = (Instance *)ring_create(&inst_ssbo, (size_t)RING_SLOTS * MAX_INSTANCES * sizeof(Instance));
    fx_map = (Particle *)ring_create(&fx_ssbo, (size_t)RING_SLOTS * MAX_PARTICLES * sizeof(Particle));
    lamp_map = (float *)ring_create(&lamp_ssbo, (size_t)RING_SLOTS * LAMP_RING_SLOTS * 8 * sizeof(float));
    if (!inst_map || !fx_map || !lamp_map)
        return false;
    glGenQueries(RING_SLOTS, gpu_query);
    memset(gpu_query_armed, 0, sizeof gpu_query_armed);

    static uint8_t noise[256 * 256 * 3];
    uint32_t n = 544117;
    for (size_t j = 0; j < sizeof noise; j++) {
        n = n * 1664525u + 1013904223u;
        noise[j] = (uint8_t)(n >> 24);
    }
    glCreateTextures(GL_TEXTURE_2D, 1, &tex[GRAIN]);
    glTextureStorage2D(tex[GRAIN], 1, GL_RGB8, 256, 256);
    glTextureSubImage2D(tex[GRAIN], 0, 0, 0, 256, 256, GL_RGB, GL_UNSIGNED_BYTE, noise);
    tex_filter(tex[GRAIN], GL_LINEAR, GL_REPEAT);

    glCreateTextures(GL_TEXTURE_2D, 1, &tex[LETTERS]);
    build_letters(tex[LETTERS]);
    tex_filter(tex[LETTERS], GL_NEAREST, GL_CLAMP_TO_EDGE);

    glCreateTextures(GL_TEXTURE_2D, 1, &tex[WARP]);
    glTextureStorage2D(tex[WARP], 1, GL_RG32F, WARP_W, WARP_H);
    tex_filter(tex[WARP], GL_LINEAR, GL_CLAMP_TO_EDGE);
    warp_reset();

    if (!hud_open())
        return false;
    return glGetError() == GL_NO_ERROR;
}

void renderer_close(void) {
    for (int i = 0; i < RING_SLOTS; i++) {
        if (ring_fence[i]) {
            glDeleteSync(ring_fence[i]);
            ring_fence[i] = NULL;
        }
        gpu_query_armed[i] = false;
    }
    glDeleteQueries(RING_SLOTS, gpu_query);
    memset(gpu_query, 0, sizeof gpu_query);
    ring_slot = 0;
    warp_active = false;
    warp_last_step = -1;
    warp_last_phase = -1;
    warp_last_flash = 0.f;
    image_nearest = false;
    hud_close();
    for (int i = 0; i < MODELS; i++) {
        free(mesh_stage[i]);
        mesh_stage[i] = NULL;
        mesh_stage_floats[i] = 0;
        mesh_first[i] = 0;
        mesh_count[i] = 0;
    }
    meshes_baked = false;
    for (int i = 0; i < PROGRAMS; i++) {
        glDeleteProgram(prog[i]);
        prog[i] = 0;
    }
    glDeleteVertexArrays(1, &mesh_vao);
    glDeleteVertexArrays(1, &empty_vao);
    glDeleteBuffers(1, &mesh_vbo);
    glDeleteBuffers(1, &inst_ssbo);
    glDeleteBuffers(1, &fx_ssbo);
    glDeleteBuffers(1, &lamp_ssbo);
    glDeleteFramebuffers(1, &scene_fbo);
    glDeleteRenderbuffers(1, &depth);
    glDeleteTextures(TEXTURES, tex);
    memset(tex, 0, sizeof tex);
    mesh_vao = empty_vao = mesh_vbo = inst_ssbo = fx_ssbo = lamp_ssbo = scene_fbo = depth = 0;
    inst_map = NULL;
    fx_map = NULL;
    lamp_map = NULL;
    sw = sh = bw = bh = cols = rows = 0;
}

void sf_strokes(const uint8_t *lookup, size_t n) {
    if (n != 65536)
        return;
    if (!tex[STROKES]) {
        glCreateTextures(GL_TEXTURE_2D, 1, &tex[STROKES]);
        glTextureStorage2D(tex[STROKES], 1, GL_R8, 256, 256);
        tex_filter(tex[STROKES], GL_NEAREST, GL_CLAMP_TO_EDGE);
    }
    glTextureSubImage2D(tex[STROKES], 0, 0, 0, 256, 256, GL_RED, GL_UNSIGNED_BYTE, lookup);
}

void sf_mesh(int id, const float *v, size_t n) {
    if (id < 0 || id >= MODELS || !n || n % 30)
        return;
    free(mesh_stage[id]);
    mesh_stage[id] = (float *)malloc(n * sizeof(float));
    if (!mesh_stage[id])
        return;
    memcpy(mesh_stage[id], v, n * sizeof(float));
    mesh_stage_floats[id] = n;
    meshes_baked = false;
}

static bool bake_meshes(void) {
    if (meshes_baked)
        return true;
    size_t total_floats = 0;
    for (int i = 0; i < MODELS; i++)
        total_floats += mesh_stage_floats[i];
    if (!total_floats)
        return true;
    float *all = (float *)malloc(total_floats * sizeof(float));
    if (!all)
        return false;
    size_t offset = 0;
    for (int i = 0; i < MODELS; i++) {
        mesh_first[i] = (GLint)(offset / 10);
        mesh_count[i] = (GLsizei)(mesh_stage_floats[i] / 10);
        if (mesh_stage[i] && mesh_stage_floats[i]) {
            memcpy(all + offset, mesh_stage[i], mesh_stage_floats[i] * sizeof(float));
            offset += mesh_stage_floats[i];
        }
    }
    if (mesh_vbo)
        glDeleteBuffers(1, &mesh_vbo);
    if (mesh_vao)
        glDeleteVertexArrays(1, &mesh_vao);
    glCreateBuffers(1, &mesh_vbo);
    glNamedBufferStorage(mesh_vbo, (GLsizeiptr)(total_floats * sizeof(float)), all, 0);
    free(all);

    glCreateVertexArrays(1, &mesh_vao);
    glVertexArrayVertexBuffer(mesh_vao, 0, mesh_vbo, 0, 10 * sizeof(float));
    glEnableVertexArrayAttrib(mesh_vao, 0);
    glVertexArrayAttribFormat(mesh_vao, 0, 3, GL_FLOAT, GL_FALSE, 0);
    glVertexArrayAttribBinding(mesh_vao, 0, 0);
    glEnableVertexArrayAttrib(mesh_vao, 1);
    glVertexArrayAttribFormat(mesh_vao, 1, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float));
    glVertexArrayAttribBinding(mesh_vao, 1, 0);
    glEnableVertexArrayAttrib(mesh_vao, 2);
    glVertexArrayAttribFormat(mesh_vao, 2, 4, GL_FLOAT, GL_FALSE, 6 * sizeof(float));
    glVertexArrayAttribBinding(mesh_vao, 2, 0);
    meshes_baked = true;
    return true;
}

static bool alloc_tex(int id, GLenum format, int w, int h, GLint filter_mode) {
    if (tex[id]) {
        glDeleteTextures(1, &tex[id]);
        tex[id] = 0;
    }
    glCreateTextures(GL_TEXTURE_2D, 1, &tex[id]);
    glTextureStorage2D(tex[id], 1, format, w, h);
    tex_filter(tex[id], filter_mode, GL_CLAMP_TO_EDGE);
    return tex[id] != 0;
}

static bool fit(const FrameData *s) {
    viewport_fit(s->width, s->height, s->phase == 7);
    float w = screen.w, h = screen.h;
    // Dynamic internal 3D scene resolution by quality/detail tier:
    // - ULTRA 3D (style 2) or detail -5: crisp QHD (2560x1440, locked 60fps on 4K Radeon)
    // - detail -4: up to 1440p (2560x1440); CLEAN 3D (style 1): up to 1080p
    // - SHADED/DENSE ASCII: balanced 1536x960; detail +5..+7 & RETRO LOW (style 4): low-res retro
    float cap_w = 1536.f, cap_h = 960.f;
    bool crisp_low = (screen.style == 4);
    if (screen.style == 2) {
        cap_w = 2560.f;
        cap_h = 1440.f;
    } else if (screen.style == 1) {
        cap_w = 1920.f;
        cap_h = 1080.f;
    } else if (screen.style == 4) {
        cap_w = 480.f;
        cap_h = 270.f;
    } else if (screen.density <= -4) {
        cap_w = 2560.f;
        cap_h = 1440.f;
    } else if (screen.density >= 7) {
        cap_w = 480.f;
        cap_h = 270.f;
        crisp_low = true;
    } else if (screen.density == 6) {
        cap_w = 640.f;
        cap_h = 360.f;
        crisp_low = true;
    } else if (screen.density == 5) {
        cap_w = 960.f;
        cap_h = 540.f;
    }
    float scale = fminf(1.f, fminf(cap_w / w, cap_h / h));
    int x = SDL_max(8, (int)lroundf(w * scale)), y = SDL_max(8, (int)lroundf(h * scale));
    // Keep bloom crisp and bounded even at native 4K. A texel of it is never more than the four
    // pixels across that the first pass can see.
    int target_bw = SDL_clamp(x / (screen.style == 2 ? 3 : 4), 1, 640);
    int target_bh = SDL_clamp(y / (screen.style == 2 ? 3 : 4), 1, 360);
    if (x != sw || y != sh || target_bw != bw || target_bh != bh) {
        sw = x;
        sh = y;
        bw = target_bw;
        bh = target_bh;
        image_nearest = crisp_low;
        if (!alloc_tex(IMAGE, GL_R11F_G11F_B10F, sw, sh, crisp_low ? GL_NEAREST : GL_LINEAR) ||
            !alloc_tex(GLOW, GL_R11F_G11F_B10F, bw, bh, GL_LINEAR) ||
            !alloc_tex(HALO, GL_R11F_G11F_B10F, bw, bh, GL_LINEAR))
            return false;
        glNamedFramebufferTexture(scene_fbo, GL_COLOR_ATTACHMENT0, tex[IMAGE], 0);
        glNamedRenderbufferStorage(depth, GL_DEPTH_COMPONENT24, sw, sh);
        glNamedFramebufferRenderbuffer(scene_fbo, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, depth);
        if (glCheckNamedFramebufferStatus(scene_fbo, GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
            return false;
    } else if (tex[IMAGE] && crisp_low != image_nearest) {
        image_nearest = crisp_low;
        tex_filter(tex[IMAGE], crisp_low ? GL_NEAREST : GL_LINEAR, GL_CLAMP_TO_EDGE);
    }
    float base_cell = fmaxf(4.f, fminf(h / 200.f, w / 296.f));
    float style_mult = (screen.style == 4) ? 1.55f : 1.f;
    float size = fmaxf(2.f, roundf(base_cell * powf(1.22f, screen.density) * style_mult));
    // Keep fine hardware visible in the small preview windows even on the coarsest grid.
    if (s->phase == 4) size = fminf(size, fmaxf(2.f, roundf(fminf(w, h) / 280.f)));
    x = SDL_max(1, (int)roundf(w / size));
    y = SDL_max(1, (int)roundf(h / (size * 1.66f)));
    if (x != cols || y != rows) {
        cols = x;
        rows = y;
        if (!alloc_tex(GRID, GL_RGBA8, cols, rows, GL_NEAREST))
            return false;
    }
    float shake = (s->reduced_motion || s->phase == 4 || s->phase == 6 || s->phase == 7) ? 0.f : s->shake;
    view[0] = (screen.left + shake * sinf(s->step * 1.758f) * screen.unit) / w;
    view[1] = (screen.top + shake * cosf(s->step * 2.351f) * screen.unit) / h;
    view[2] = screen.unit / w;
    view[3] = screen.unit / h;
    return true;
}

static void triangle(void) {
    glBindVertexArray(empty_vao);
    glDrawArrays(GL_TRIANGLES, 0, 3);
}

static void draw_fx(int offset, int count, float time) {
    if (count <= 0)
        return;
    GLuint p = prog[FX];
    glUseProgram(p);
    glBindTextureUnit(0, tex[GRAIN]);
    glBindBufferRange(GL_SHADER_STORAGE_BUFFER, 0, fx_ssbo,
                      (GLintptr)((size_t)ring_slot * MAX_PARTICLES * sizeof(Particle)),
                      (GLsizeiptr)(MAX_PARTICLES * sizeof(Particle)));
    glUniform4fv(0, 1, view);
    glUniform1i(1, offset);
    glUniform1f(2, time);
    glEnable(GL_BLEND);
    // Emissive particles have zero opacity. The projectile matte alone
    // attenuates the destination before its luminous core is added.
    glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
    glBindVertexArray(empty_vao);
    glDrawArraysInstanced(GL_TRIANGLE_STRIP, 0, 4, count);
    glDisable(GL_BLEND);
}

static void models(const Instance *objects, size_t count, const Particle *fx, size_t n) {
    if (!count || !mesh_vao || inst_used >= (size_t)MAX_INSTANCES)
        return;
    size_t avail_inst = (size_t)MAX_INSTANCES - inst_used;
    size_t clamped = SDL_min(count, avail_inst);
    int buckets[MODELS] = {0};
    for (size_t j = 0; j < clamped; j++) {
        unsigned id = (unsigned)objects[j].mesh;
        if (id < MODELS)
            buckets[id]++;
    }
    int starts[MODELS], cursor[MODELS], total = 0;
    for (int id = 0; id < MODELS; id++) {
        starts[id] = total;
        cursor[id] = total;
        total += buckets[id];
    }
    if (!total)
        return;

    // Bucket-sort instances by mesh ID in L1 cache, compute world AABB for light culling,
    // then stream once into persistent SSBO at the frame's sub-allocated offset.
    static Instance sorted[MAX_INSTANCES];
    float min_x = 1e9f, max_x = -1e9f, min_y = 1e9f, max_y = -1e9f;
    for (size_t j = 0; j < clamped; j++) {
        unsigned id = (unsigned)objects[j].mesh;
        if (id < MODELS) {
            const Instance *o = &objects[j];
            sorted[cursor[id]++] = *o;
            float pad = ((id >= 9 && id <= 11) || id == 16 || id == 20 || id == 21) ? 16.f : fmaxf(4.f, o->scale * 3.5f);
            min_x = fminf(min_x, o->x - pad);
            max_x = fmaxf(max_x, o->x + pad);
            min_y = fminf(min_y, o->y - pad);
            max_y = fmaxf(max_y, o->y + pad);
        }
    }
    size_t inst_base = inst_used;
    stream_copy(inst_map + (size_t)ring_slot * MAX_INSTANCES + inst_base, sorted, (size_t)total * sizeof(Instance));
    inst_used += (size_t)total;

    // Collect up to 64 nearby full-spectrum RGB dynamic lights (explosions & shockwaves prioritized first;
    // skip dim background star streaks and lights far outside the mesh bounding box).
    float lights[MAX_LAMPS * 8];
    int num = 0;
    size_t lamp_base = lamp_used;
    int max_lamps = (lamp_base < (size_t)LAMP_RING_SLOTS)
                        ? (int)SDL_min((size_t)MAX_LAMPS, (size_t)LAMP_RING_SLOTS - lamp_base)
                        : 0;
    for (int pass = 0; pass < 2 && num < max_lamps; pass++) {
        float reach = pass == 0 ? 28.f : 15.f;
        for (size_t i = 0; i < n && num < max_lamps; i++) {
            int k = (int)fx[i].kind;
            bool major = (k == 6 || k == 5);
            bool minor = (k == 3 || k == 4 || k == 8) || (k == 2 && fx[i].power >= 0.45f);
            if ((pass == 0 && !major) || (pass == 1 && !minor))
                continue;
            float lx = fx[i].x, ly = fx[i].y;
            if (lx < min_x - reach || lx > max_x + reach || ly < min_y - reach || ly > max_y + reach)
                continue;
            float *l = lights + num * 8;
            l[0] = lx;
            l[1] = ly;
            l[2] = major ? .06f : .42f;
            l[3] = fx[i].power * (major ? .82f : .54f);
            l[4] = fx[i].r;
            l[5] = fx[i].g;
            l[6] = fx[i].b;
            l[7] = 0.f;
            num++;
        }
    }
    size_t lamp_bind_base = 0;
    if (num > 0) {
        lamp_bind_base = lamp_base;
        stream_copy(lamp_map + ((size_t)ring_slot * LAMP_RING_SLOTS + lamp_base) * 8, lights,
                    (size_t)num * 8 * sizeof(float));
        size_t step = ((size_t)num + lamp_stride - 1u) / lamp_stride * lamp_stride;
        lamp_used = SDL_min((size_t)LAMP_RING_SLOTS, lamp_base + step);
    }

    GLuint p = prog[MESH];
    glUseProgram(p);
    glEnable(GL_DEPTH_TEST);
    glUniform4fv(0, 1, view);
    glUniform1i(2, num);
    glBindBufferRange(GL_SHADER_STORAGE_BUFFER, 0, inst_ssbo,
                      (GLintptr)((size_t)ring_slot * MAX_INSTANCES * sizeof(Instance)),
                      (GLsizeiptr)(MAX_INSTANCES * sizeof(Instance)));
    glBindBufferRange(GL_SHADER_STORAGE_BUFFER, 1, lamp_ssbo,
                      (GLintptr)(((size_t)ring_slot * LAMP_RING_SLOTS + lamp_bind_base) * 8 * sizeof(float)),
                      (GLsizeiptr)(((size_t)LAMP_RING_SLOTS - lamp_bind_base) * 8 * sizeof(float)));
    glBindVertexArray(mesh_vao);
    for (int id = 0; id < MODELS; id++) {
        if (!buckets[id] || !mesh_count[id])
            continue;
        glUniform1i(1, (GLint)inst_base + starts[id]);
        glDrawArraysInstanced(GL_TRIANGLES, mesh_first[id], mesh_count[id], buckets[id]);
    }
    glDisable(GL_DEPTH_TEST);
}

// A Gaussian of 17 texels in 9 bilinear taps: the middle, then four pairs either side of it.
static void gaussian(float sigma) {
    float at[9], sum = 1.f;
    for (int i = 0; i < 9; i++) {
        at[i] = expf(-(float)(i * i) / (2.f * sigma * sigma));
        sum += i ? 2.f * at[i] : 0.f;
    }
    float reach[4], weight[4];
    for (int i = 0; i < 4; i++) {
        float near = at[2 * i + 1], far = at[2 * i + 2], both = near + far;
        reach[i] = 2 * i + 1 + (both > 0.f ? far / both : 0.f);
        weight[i] = both / sum;
    }
    glUniform1f(3, 1.f / sum);
    glUniform4fv(4, 1, reach);
    glUniform4fv(5, 1, weight);
}

static void finish(const FrameData *s) {
    // Pass 1 to 3: HDR bloom, as wide on screen at every resolution (picture -> halo -> glow -> halo).
    glUseProgram(prog[BLUR]);
    glUniform2i(2, bw, bh);
    for (int j = 0; j < 3; j++) {
        static const int from[3] = {IMAGE, HALO, GLOW}, to[3] = {HALO, GLOW, HALO};
        glBindTextureUnit(0, tex[from[j]]);
        glBindImageTexture(0, tex[to[j]], 0, GL_FALSE, 0, GL_WRITE_ONLY, GL_R11F_G11F_B10F);
        glUniform1i(1, !j);
        glUniform2f(0, j == 1 ? 1.f / bw : 0.f, j == 2 ? 1.f / bh : 0.f);
        if (j)
            gaussian(j == 1 ? bw / 210.f : bh / 118.f);
        glDispatchCompute((GLuint)((bw + 15) / 16), (GLuint)((bh + 7) / 8), 1);
        // The last pass writes what the second has read, so it has to wait for more than the writes.
        glMemoryBarrier(GL_TEXTURE_FETCH_BARRIER_BIT | GL_SHADER_IMAGE_ACCESS_BARRIER_BIT);
    }

    // Pass 4: screen-space ASCII glyph matching via OpenGL 4.5 compute shader.
    if (screen.style != 1 && screen.style != 2) {
        glUseProgram(prog[CELLS]);
        glBindTextureUnit(0, tex[IMAGE]);
        glBindTextureUnit(1, tex[STROKES]);
        glBindImageTexture(0, tex[GRID], 0, GL_FALSE, 0, GL_WRITE_ONLY, GL_RGBA8);
        glUniform2i(0, cols, rows);
        glDispatchCompute((GLuint)((cols + 15) / 16), (GLuint)((rows + 7) / 8), 1);
        glMemoryBarrier(GL_TEXTURE_FETCH_BARRIER_BIT);
    }

    // Pass 5: final composite to default framebuffer at native pixel resolution.
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, screen.w, screen.h);
    glUseProgram(prog[FINISH]);
    glBindTextureUnit(0, tex[IMAGE]);
    glBindTextureUnit(1, tex[GRID]);
    glBindTextureUnit(2, tex[LETTERS]);
    glBindTextureUnit(3, tex[HALO]);
    glUniform2f(0, (float)cols, (float)rows);
    if (s->phase == 0 || s->phase == 4 || s->phase == 6)
        glUniform4f(1, 0.f, 0.f, 1.f, 1.f);
    else
        glUniform4f(1, screen.left / screen.w, screen.top / screen.h,
                    (screen.left + screen.wide) / screen.w, (screen.top + screen.tall) / screen.h);
    float v_flash = s->reduced_motion ? s->flash * 0.25f : s->flash;
    float v_damage = s->reduced_motion ? s->damage * 0.40f : s->damage;
    float dim = (s->phase == 4 || s->phase == 6) ? 1.f : (1.f - .6f * SDL_clamp(s->panel, 0.f, 1.f));
    glUniform4f(2, (float)screen.style, v_flash, dim, v_damage);
    float alarm_pulse = (s->phase == 1 && s->boss == 2)
                            ? (s->reduced_motion ? 0.45f : (.5f + .5f * sinf(s->time * 11.5f)))
                            : 0.f;
    float low_hull = (s->phase == 1 && s->lives == 1 && s->max_lives > 1)
                         ? (s->reduced_motion ? 0.35f : (.5f + .5f * sinf(s->time * 7.5f)))
                         : 0.f;
    glUniform2f(3, alarm_pulse, low_hull);
    glUniform2f(4, 1.f / (float)sw, 1.f / (float)sh);
    glUniform1f(5, s->reduced_motion ? 1.f : 0.f);
    triangle();
}

static void label(char *to, const uint8_t *src, size_t n) {
    n = SDL_min(n, 63u);
    if (n)
        memcpy(to, src, n);
    to[n] = 0;
}

static void ring_wait(void) {
    if (ring_fence[ring_slot]) {
        GLenum res = GL_TIMEOUT_EXPIRED;
        for (int tries = 0; tries < 5 && res == GL_TIMEOUT_EXPIRED; tries++)
            res = glClientWaitSync(ring_fence[ring_slot], GL_SYNC_FLUSH_COMMANDS_BIT, 1000000000ULL);
        glDeleteSync(ring_fence[ring_slot]);
        ring_fence[ring_slot] = NULL;
    }
}

static void ring_mark(void) {
    if (ring_fence[ring_slot])
        glDeleteSync(ring_fence[ring_slot]);
    ring_fence[ring_slot] = glFenceSync(GL_SYNC_GPU_COMMANDS_COMPLETE, 0);
    ring_slot = (ring_slot + 1) % RING_SLOTS;
}

// Renders a live rotating 3D preview of each Hangar upgrade's actual hardware mesh inside its card viewport.
static void hangar_card_parts(const FrameData *s) {
    HudRect boxes[6];
    sf_hangar_part_boxes(screen.w, screen.h, boxes);
    int ranks[6] = {
        s->upgrades & 15,
        s->upgrades2 & 15,
        (s->upgrades >> 4) & 15,
        (s->upgrades2 >> 4) & 15,
        (s->upgrades2 >> 8) & 15,
        (s->upgrades >> 8) & 15,
    };
    int pick = (s->upgrades2 >> 12) & 15;
    int bought_slot = s->hangar_used > 0 ? (s->hangar_used - 1) : -1;
    // Local bounding centers (cy, cz) and half-extents for upgrade meshes 26..35 (valkyrie_ship.blend).
    static const float part_cy[10] = {-0.32f, -0.69f, 0.08f, 0.74f, -0.88f, 0.17f, 0.39f, 1.05f, 2.05f, 2.14f};
    static const float part_cz[10] = {0.02f, -0.02f, 0.40f, 0.47f, 0.12f, 0.47f, 0.24f, 0.49f, 0.20f, 0.01f};
    static const float part_rad[10] = {2.00f, 2.82f, 1.38f, 3.08f, 2.34f, 3.06f, 1.62f, 2.40f, 1.48f, 2.40f};
    static const float accent_rgb[6][3] = {
        {0.55f, 1.55f, 0.85f}, {0.35f, 1.45f, 1.65f}, {1.55f, 0.45f, 0.75f},
        {1.65f, 1.25f, 0.38f}, {1.65f, 0.78f, 0.32f}, {0.48f, 1.15f, 1.65f},
    };
    float pf = SDL_clamp(s->panel, 0.f, 1.f);
    if (pf < 0.02f)
        return;
    float t = s->reduced_motion ? 0.f : s->clock;

    glEnable(GL_SCISSOR_TEST);
    for (int i = 0; i < 6; i++) {
        HudRect b = boxes[i];
        if (b.w < 12.f || b.h < 12.f)
            continue;
        int sx = SDL_clamp((int)floorf(b.x * sw / screen.w), 0, sw);
        int sy = SDL_clamp((int)floorf(b.y * sh / screen.h), 0, sh);
        int sx1 = SDL_clamp((int)ceilf((b.x + b.w) * sw / screen.w), 0, sw);
        int sy1 = SDL_clamp((int)ceilf((b.y + b.h) * sh / screen.h), 0, sh);
        if (sx1 <= sx || sy1 <= sy)
            continue;

        bool is_sel = (pick == i);
        bool is_inst = (bought_slot == i);
        bool locked = (i == 4 && ranks[3] == 0);
        int lv = ranks[i];
        int show_lv = (is_inst && lv > 0) ? (lv - 1) : lv;

        // Pick the exact 3D mesh IDs (26..35) representing this upgrade slot's hardware!
        int m0 = 26, m1 = -1;
        switch (i) {
        case 0: m0 = show_lv == 0 ? 26 : 27; if (show_lv >= 2) { m0 = 26; m1 = 27; } break;
        case 1: m0 = show_lv == 0 ? 28 : 29; if (show_lv >= 2) { m0 = 28; m1 = 29; } break;
        case 2: m0 = show_lv == 0 ? 30 : 31; if (show_lv >= 2) { m0 = 30; m1 = 31; } break;
        case 3: m0 = 32; break;
        case 4: m0 = 33; break;
        default: m0 = show_lv == 0 ? 34 : 35; if (show_lv >= 2) { m0 = 34; m1 = 35; } break;
        }
        int idx0 = SDL_clamp(m0 - 26, 0, 9);
        int idx1 = m1 >= 26 ? SDL_clamp(m1 - 26, 0, 9) : idx0;
        float cy = m1 >= 0 ? (part_cy[idx0] + part_cy[idx1]) * 0.5f : part_cy[idx0];
        float cz = m1 >= 0 ? (part_cz[idx0] + part_cz[idx1]) * 0.5f : part_cz[idx0];
        float rad = m1 >= 0 ? fmaxf(part_rad[idx0], part_rad[idx1]) * 1.05f : part_rad[idx0];

        float tag_pad = fminf(b.h * 0.22f, 16.f);
        float cx_px = b.x + b.w * 0.5f;
        float cy_px = b.y + (b.h - tag_pad) * 0.5f;
        float wx = (cx_px - screen.left) / fmaxf(1.f, screen.unit);
        float wy = (cy_px - screen.top) / fmaxf(1.f, screen.unit);
        float fit_units = fminf(b.w, b.h - tag_pad) / fmaxf(1.f, screen.unit);
        float scale = fit_units * ((is_sel || is_inst) ? 0.48f : 0.45f) / fmaxf(rad, 1.f);

        float yaw = (is_sel || is_inst) ? (0.35f + t * 0.95f) : (0.42f + 0.30f * sinf(t * 0.65f + i * 1.15f));
        float pitch = (is_sel || is_inst) ? (-0.42f + 0.14f * sinf(t * 1.15f)) : -0.38f;
        float roll = (is_sel || is_inst) ? (0.24f * cosf(t * 0.85f)) : -0.18f;

        // Exact same column-major rotation + depth perspective as mesh.vert so every part rotates dead-center!
        float cx = cosf(pitch), sx_a = sinf(pitch);
        float cy_a = cosf(roll), sy_a = sinf(roll);
        float cz_a = cosf(yaw), sz_a = sinf(yaw);
        float p1x = sy_a * cz;
        float p1y = cy;
        float p1z = cy_a * cz;
        float p2x = p1x;
        float p2y = cx * p1y - sx_a * p1z;
        float p2z = sx_a * p1y + cx * p1z;
        float inv_p = 1.f / fmaxf(0.5f, 1.f - 0.045f * p2z);
        float ox = (cz_a * p2x - sz_a * p2y) * scale * inv_p;
        float oy = (sz_a * p2x + cz_a * p2y) * scale * inv_p;

        float tr = (locked ? 0.56f : (is_sel || is_inst) ? 1.28f : 1.12f) * pf;
        float tg = (locked ? 0.70f : (is_sel || is_inst) ? 1.34f : 1.18f) * pf;
        float tb = (locked ? 1.02f : (is_sel || is_inst) ? 1.44f : 1.26f) * pf;
        float glow = (locked ? 0.90f : (is_sel || is_inst) ? 2.05f : 1.55f) * pf;
        float hit = locked ? -0.78f
                  : is_inst ? (0.14f + 0.08f * sinf(t * 7.f))
                  : (is_sel ? 0.07f : 0.0f);

        glScissor(sx, sy, sx1 - sx, sy1 - sy);
        if (is_sel || is_inst)
            glClearColor(0.024f * pf, 0.056f * pf, 0.120f * pf, 1.f);
        else
            glClearColor(0.014f * pf, 0.032f * pf, 0.072f * pf, 1.f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        Particle lamp = {
            .x = wx - fit_units * 0.25f, .y = wy - fit_units * 0.25f,
            .w = fit_units * 0.9f, .h = fit_units * 0.9f,
            .r = accent_rgb[i][0], .g = accent_rgb[i][1], .b = accent_rgb[i][2],
            .power = ((is_sel || is_inst) ? 2.15f : 1.45f) * pf, .kind = 4.f,
        };
        Instance parts[2];
        size_t pcount = 0;
        parts[pcount++] = (Instance){
            .x = wx - ox, .y = wy - oy, .scale = scale, .yaw = yaw, .pitch = pitch, .roll = roll,
            .hit = hit, .mesh = (float)m0 + 0.045f, .r = tr, .g = tg, .b = tb, .glow = glow,
        };
        if (m1 >= 0) {
            parts[pcount++] = (Instance){
                .x = wx - ox, .y = wy - oy, .scale = scale, .yaw = yaw, .pitch = pitch, .roll = roll,
                .hit = hit, .mesh = (float)m1 + 0.045f, .r = tr, .g = tg, .b = tb, .glow = glow,
            };
        }
        models(parts, pcount, &lamp, 1);
    }
    glDisable(GL_SCISSOR_TEST);
    glClearColor(0.f, 0.f, 0.f, 1.f);
}

int sf_frame(const FrameData *s, const Instance *objects, size_t n, const Particle *fx, size_t count,
             size_t behind, const Marker *marks, size_t total, const uint8_t *name, size_t n1,
             const uint8_t *wave, size_t n2, const uint8_t *text, size_t n3, const uint8_t *news, size_t n4,
             const uint8_t *change, size_t n5) {
    if (!bake_meshes() || !fit(s) || behind > count)
        return 0;

    // A demo accepts title controls, but hides the title links.
    int phase = s->demo ? 0 : s->phase;
    // A final-shot victory with no ships left offers the usual retry controls.
    if (phase == 5 && s->lives == 0) phase = 3;
    if (!diagnostic && screen.phase != phase) {
        if (phase == 1) SDL_HideCursor();
        else SDL_ShowCursor();
    }
    screen.phase = phase;
    screen.demo = s->demo;
    screen.ready = s->ready && s->panel > 0.f;
    screen.over_flags = s->over_flags;
    if (screen.phase != 0 || screen.demo) screen.title_hover = 0;
    if (screen.phase != 6) screen.cat_hover = -1;
    ring_wait();
    inst_used = 0;
    lamp_used = 0;
    if (gpu_query[ring_slot] && gpu_query_armed[ring_slot]) {
        GLuint avail = 0;
        glGetQueryObjectuiv(gpu_query[ring_slot], GL_QUERY_RESULT_AVAILABLE, &avail);
        if (avail) {
            GLuint64 ns = 0;
            glGetQueryObjectui64v(gpu_query[ring_slot], GL_QUERY_RESULT, &ns);
            float ms = (float)ns * 1e-6f;
            screen.gpu_ms = screen.gpu_ms > 0.f ? screen.gpu_ms * 0.85f + ms * 0.15f : ms;
        }
        gpu_query_armed[ring_slot] = false;
    }
    pad_update_rumble(s);

    if (gpu_query[ring_slot]) {
        glBeginQuery(GL_TIME_ELAPSED, gpu_query[ring_slot]);
        gpu_query_armed[ring_slot] = true;
    }

    size_t fx_total = SDL_min(count, (size_t)MAX_PARTICLES);
    size_t fx_behind = SDL_min(behind, fx_total);
    if (fx_total)
        stream_copy(fx_map + (size_t)ring_slot * MAX_PARTICLES, fx, fx_total * sizeof(Particle));

    warp_step(s, fx, fx_total);

    // 125 BPM synthwave beat envelope (matches music.blood tempo).
    float beat = 0.f;
    if (s->phase == 1) {
        float phase = fmodf(s->time * (125.f / 60.f), 1.f);
        beat = powf(1.f - phase, 3.2f);
    }

    glBindFramebuffer(GL_FRAMEBUFFER, scene_fbo);
    glViewport(0, 0, sw, sh);
    glClear(GL_DEPTH_BUFFER_BIT);
    glUseProgram(prog[SKY]);
    glBindTextureUnit(0, tex[GRAIN]);
    glBindTextureUnit(1, tex[WARP]);
    glUniform4f(0, s->time, screen.w / (float)screen.h, (float)(s->sky_theme % 6),
                (s->phase == 4 || s->phase == 6) ? 2.f : (s->phase == 0 ? 1.f : 0.f));
    glUniform1f(1, s->boss ? 1.f : s->progress);
    glUniform3f(2, s->warp, s->reduced_motion ? s->pan * 0.35f : s->pan, s->dust_offset);
    glUniform2f(3, beat, warp_active ? 1.f : 0.f);
    glUniform1f(4, (float)s->faction);
    triangle();

    if (s->phase != 0 && s->phase != 4 && s->phase != 6) {
        int sx = (int)floorf(screen.left * sw / screen.w);
        int sy = (int)floorf(screen.top * sh / screen.h);
        int sx1 = (int)ceilf((screen.left + screen.wide) * sw / screen.w);
        int sy1 = (int)ceilf((screen.top + screen.tall) * sh / screen.h);
        glEnable(GL_SCISSOR_TEST);
        glScissor(sx, sy, SDL_max(1, sx1 - sx), SDL_max(1, sy1 - sy));
    }
    draw_fx(0, (int)fx_behind, s->time);
    models(objects, n, fx, fx_total);
    if (fx_total > fx_behind)
        draw_fx((int)fx_behind, (int)(fx_total - fx_behind), s->time);
    glDisable(GL_SCISSOR_TEST);
    if (s->phase == 4)
        hangar_card_parts(s);

    finish(s);

    char a[64], b[64], c[64], d[64], e[64];
    label(a, name, n1);
    label(b, wave, n2);
    label(c, text, n3);
    label(d, news, n4);
    label(e, change, n5);
    draw_hud(ring_slot, s, a, b, c, d, e, objects, n, marks, total);

    if (gpu_query[ring_slot] && gpu_query_armed[ring_slot])
        glEndQuery(GL_TIME_ELAPSED);

    ring_mark();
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
