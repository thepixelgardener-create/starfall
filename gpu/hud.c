#include "engine.h"

// Original 5x7 pixel font. Each row is a five-bit mask. Also supplies the
// stroke atlas sampled by the screen-space ASCII pass.
static const unsigned char font[128][7] = {['A'] = {14, 17, 17, 31, 17, 17, 17},
                                           ['B'] = {30, 17, 17, 30, 17, 17, 30},
                                           ['C'] = {15, 16, 16, 16, 16, 16, 15},
                                           ['D'] = {30, 17, 17, 17, 17, 17, 30},
                                           ['E'] = {31, 16, 16, 30, 16, 16, 31},
                                           ['F'] = {31, 16, 16, 30, 16, 16, 16},
                                           ['G'] = {15, 16, 16, 23, 17, 17, 14},
                                           ['H'] = {17, 17, 17, 31, 17, 17, 17},
                                           ['I'] = {31, 4, 4, 4, 4, 4, 31},
                                           ['J'] = {7, 2, 2, 2, 2, 18, 12},
                                           ['K'] = {17, 18, 20, 24, 20, 18, 17},
                                           ['L'] = {16, 16, 16, 16, 16, 16, 31},
                                           ['M'] = {17, 27, 21, 21, 17, 17, 17},
                                           ['N'] = {17, 25, 25, 21, 19, 19, 17},
                                           ['O'] = {14, 17, 17, 17, 17, 17, 14},
                                           ['P'] = {30, 17, 17, 30, 16, 16, 16},
                                           ['Q'] = {14, 17, 17, 17, 21, 18, 13},
                                           ['R'] = {30, 17, 17, 30, 20, 18, 17},
                                           ['S'] = {15, 16, 16, 14, 1, 1, 30},
                                           ['T'] = {31, 4, 4, 4, 4, 4, 4},
                                           ['U'] = {17, 17, 17, 17, 17, 17, 14},
                                           ['V'] = {17, 17, 17, 17, 17, 10, 4},
                                           ['W'] = {17, 17, 17, 21, 21, 27, 17},
                                           ['X'] = {17, 17, 10, 4, 10, 17, 17},
                                           ['Y'] = {17, 17, 10, 4, 4, 4, 4},
                                           ['Z'] = {31, 1, 2, 4, 8, 16, 31},
                                           ['0'] = {14, 17, 19, 21, 25, 17, 14},
                                           ['1'] = {4, 12, 4, 4, 4, 4, 14},
                                           ['2'] = {30, 1, 1, 14, 16, 16, 31},
                                           ['3'] = {30, 1, 1, 14, 1, 1, 30},
                                           ['4'] = {18, 18, 18, 31, 2, 2, 2},
                                           ['5'] = {31, 16, 16, 30, 1, 1, 30},
                                           ['6'] = {14, 16, 16, 30, 17, 17, 14},
                                           ['7'] = {31, 1, 2, 4, 8, 8, 8},
                                           ['8'] = {14, 17, 17, 14, 17, 17, 14},
                                           ['9'] = {14, 17, 17, 15, 1, 1, 14},
                                           ['!'] = {4, 4, 4, 4, 4, 0, 4},
                                           ['"'] = {10, 10},
                                           ['#'] = {10, 10, 31, 10, 31, 10, 10},
                                           ['%'] = {25, 25, 2, 4, 8, 19, 19},
                                           ['\''] = {4, 4, 8},
                                           ['('] = {2, 4, 8, 8, 8, 4, 2},
                                           [')'] = {8, 4, 2, 2, 2, 4, 8},
                                           ['*'] = {0, 4, 21, 14, 21, 4, 0},
                                           ['+'] = {0, 4, 4, 31, 4, 4},
                                           [','] = {0, 0, 0, 0, 0, 4, 8},
                                           ['-'] = {0, 0, 0, 31},
                                           ['.'] = {0, 0, 0, 0, 0, 0, 4},
                                           ['/'] = {1, 1, 2, 4, 8, 16, 16},
                                           [':'] = {0, 0, 4, 0, 0, 4},
                                           [';'] = {0, 0, 4, 0, 0, 4, 8},
                                           ['<'] = {1, 2, 4, 8, 4, 2, 1},
                                           ['='] = {0, 0, 31, 0, 31},
                                           ['>'] = {16, 8, 4, 2, 4, 8, 16},
                                           ['@'] = {14, 17, 23, 21, 23, 16, 14},
                                           ['['] = {14, 8, 8, 8, 8, 8, 14},
                                           [']'] = {14, 2, 2, 2, 2, 2, 14},
                                           ['\\'] = {16, 16, 8, 4, 2, 1, 1},
                                           ['^'] = {4, 10, 17},
                                           ['_'] = {0, 0, 0, 0, 0, 0, 31},
                                           ['`'] = {8, 4},
                                           ['|'] = {4, 4, 4, 4, 4, 4, 4},
                                           ['~'] = {0, 0, 9, 22},
                                           ['o'] = {0, 0, 0, 14, 17, 17, 14},
                                           ['v'] = {0, 0, 17, 17, 17, 10, 4},
                                           ['x'] = {0, 0, 17, 10, 4, 10, 17}};
void build_letters(GLuint texture) {
    static uint8_t bits[9][128 * 6];
    for (int i = 0; i < 128; i++)
        for (int y = 0; y < 7; y++)
            for (int x = 0; x < 5; x++)
                bits[y + 1][i * 6 + x] = (font[i][y] & (16 >> x)) ? 255 : 0;
    glTextureStorage2D(texture, 1, GL_R8, 128 * 6, 9);
    glTextureSubImage2D(texture, 0, 0, 0, 128 * 6, 9, GL_RED, GL_UNSIGNED_BYTE, bits);
}

enum { HUD_CAPACITY = 65536, MAX_GLYPH_RUNS = 24 };
typedef struct {
    float x, y;
    uint8_t r, g, b, a;
} Point;
typedef struct {
    uint8_t row, x0, x1;
} GlyphRun;
static Point points[HUD_CAPACITY];
static GlyphRun glyph_runs[128][MAX_GLYPH_RUNS];
static uint8_t glyph_run_count[128];
static unsigned used;
static GLuint vao, vbo, ink;
static Point *vbo_map;
static float W, H;
enum {
    WHITE = 0xF5FAFF,
    DIM = 0xADBFE4,
    CYAN = 0x55E9FF,
    AMBER = 0xFFBB55,
    PINK = 0xFF5276,
    DARK = 0x090E23
};
bool hud_open(void) {
    for (int ch = 0; ch < 128; ch++) {
        uint8_t n = 0;
        for (int r = 0; r < 7; r++) {
            uint8_t bits = font[ch][r];
            for (int j = 0; j < 5; j++) {
                if (!(bits & (16 >> j)))
                    continue;
                int start = j;
                while (j < 4 && (bits & (8 >> j)))
                    j++;
                if (n < MAX_GLYPH_RUNS)
                    glyph_runs[ch][n++] = (GlyphRun){(uint8_t)r, (uint8_t)start, (uint8_t)(j + 1)};
            }
        }
        glyph_run_count[ch] = n;
    }
    ink = program("#version 450 core\n"
                  "layout(location=0) in vec2 xy;layout(location=1) in vec4 rgba;"
                  "layout(location=0) uniform vec2 screen_size;"
                  "out vec4 c;void main(){c=rgba;gl_Position=vec4((xy/screen_size*2.-1.)*vec2(1,-1),0,1);}",
                  "#version 450 core\nin vec4 c;out vec4 color;void main(){color=c;}");
    if (!ink)
        return false;
    GLbitfield flags = GL_MAP_WRITE_BIT | GL_MAP_PERSISTENT_BIT | GL_MAP_COHERENT_BIT;
    size_t ring_bytes = (size_t)RING_SLOTS * HUD_CAPACITY * sizeof(Point);
    glCreateBuffers(1, &vbo);
    glNamedBufferStorage(vbo, (GLsizeiptr)ring_bytes, NULL, flags);
    vbo_map = (Point *)glMapNamedBufferRange(vbo, 0, (GLsizeiptr)ring_bytes, flags);
    if (!vbo_map)
        return false;

    glCreateVertexArrays(1, &vao);
    glVertexArrayVertexBuffer(vao, 0, vbo, 0, sizeof(Point));
    glEnableVertexArrayAttrib(vao, 0);
    glVertexArrayAttribFormat(vao, 0, 2, GL_FLOAT, GL_FALSE, 0);
    glVertexArrayAttribBinding(vao, 0, 0);
    glEnableVertexArrayAttrib(vao, 1);
    glVertexArrayAttribFormat(vao, 1, 4, GL_UNSIGNED_BYTE, GL_TRUE, 8);
    glVertexArrayAttribBinding(vao, 1, 0);
    return true;
}
void hud_close(void) {
    glDeleteProgram(ink);
    glDeleteVertexArrays(1, &vao);
    glDeleteBuffers(1, &vbo);
    ink = vao = vbo = 0;
    vbo_map = NULL;
}

// All that is drawn is seen through this, so a panel can fade in as a whole.
static float fade = 1.f;
static void vertex(float x, float y, int c, int a) {
    points[used++] = (Point){x, y, c >> 16, c >> 8, c, (uint8_t)(a * fade)};
}
static void strip(float x, float y, float a, float b, float w, float h, int c, int d, int alpha) {
    if (used + 6 > SDL_arraysize(points))
        return;
    vertex(x, y, c, alpha);
    vertex(x + w, y, c, alpha);
    vertex(a, b, d, alpha);
    vertex(a, b, d, alpha);
    vertex(x + w, y, c, alpha);
    vertex(a + h, b, d, alpha);
}
static void rect(float x, float y, float w, float h, int c, int alpha) {
    strip(x, y, x, y + h, w, w, c, c, alpha);
}
static float span(const char *s, float u) { return (strlen(s) * 6.f - 1.f) * u; }
static void text(float x, float y, float u, const char *s, int c) {
    x = roundf(x);
    y = roundf(y);
    float ry[8];
    for (int r = 0; r < 8; r++)
        ry[r] = roundf(y + r * u);
    float adv = u * 6.f;
    for (; *s; s++, x += adv) {
        unsigned char ch = (unsigned char)*s & 127;
        if (ch >= 'a' && ch <= 'z')
            ch = (unsigned char)(ch - 32);
        uint8_t n = glyph_run_count[ch];
        if (!n)
            continue;
        float rx[6];
        for (int j = 0; j < 6; j++)
            rx[j] = roundf(x + j * u);
        const GlyphRun *runs = glyph_runs[ch];
        for (uint8_t k = 0; k < n; k++) {
            float x1 = rx[runs[k].x0], y1 = ry[runs[k].row];
            rect(x1, y1, rx[runs[k].x1] - x1, ry[runs[k].row + 1] - y1, c, 255);
        }
    }
}
static void center(float x, float y, float u, const char *s, int c) {
    text(x - span(s, u) * .5f, y, u, s, c);
}
static void right(float x, float y, float u, const char *s, int c) { text(x - span(s, u), y, u, s, c); }

// Wide, swept display lettering. Each strip spans two horizontal cuts in
// a 20-unit grid. Edges bevel from the sunlit face to the cool extrusion.
typedef struct {
    int y, b, l, r, L, R;
} Cut;
static const Cut S[] = {{0, 4, 4, 22, 0, 22},     {4, 8, 0, 6, 0, 6},     {8, 12, 0, 18, 4, 22},
                        {12, 16, 16, 22, 16, 22}, {16, 20, 0, 22, 0, 18}, {0}};
static const Cut T[] = {{0, 4, 0, 22, 0, 22}, {4, 20, 8, 14, 8, 14}, {0}};
static const Cut A[] = {
    {0, 4, 4, 18, 0, 22}, {4, 20, 0, 6, 0, 6}, {4, 20, 16, 22, 16, 22}, {10, 14, 6, 16, 6, 16}, {0}};
static const Cut R[] = {{0, 4, 0, 18, 0, 22},
                        {4, 10, 0, 6, 0, 6},
                        {4, 9, 16, 22, 16, 22},
                        {9, 13, 0, 22, 0, 18},
                        {13, 20, 0, 6, 0, 6},
                        {13, 20, 10, 17, 16, 23},
                        {0}};
static const Cut F[] = {{0, 4, 0, 22, 0, 22}, {4, 20, 0, 6, 0, 6}, {8, 12, 6, 19, 6, 16}, {0}};
static const Cut L[] = {{0, 16, 0, 6, 0, 6}, {16, 20, 0, 22, 0, 22}, {0}};
static int blend(int a, int b, float f) {
    int result = 0;
    for (int j = 0; j < 24; j += 8) {
        float v = ((a >> j) & 255) * (1.f - f) + ((b >> j) & 255) * f;
        result |= (int)v << j;
    }
    return result;
}
static void wordmark(float x, float y, float k) {
    const Cut *letters[] = {S, T, A, R, F, A, L, L};
    for (int layer = 5; layer >= 0; layer--) {
        for (int i = 0; i < 8; i++) {
            int top = i < 4 ? 0xffffff : 0xfff499, bottom = i < 4 ? 0x78cdff : 0xff6435;
            if (layer > 0)
                top = bottom = layer == 1  ? (i < 4 ? 0x348bff : 0xee3d26)
                               : layer < 4 ? (i < 4 ? 0x263e8b : 0x9b2552)
                                           : 0x080c21;
            float dx = x + (i % 4 * 24 - (i / 4) * 4 - layer * .15f) * k;
            float dy = y + (i / 4 * 24 + layer * .73f) * k;
            for (const Cut *p = letters[i]; p->b; p++) {
                float a = dx + (p->l + (20 - p->y) * .223f) * k, b = dx + (p->L + (20 - p->b) * .223f) * k;
                strip(a, dy + p->y * k, b, dy + p->b * k, (p->r - p->l) * k, (p->R - p->L) * k,
                      blend(top, bottom, p->y * .05f), blend(top, bottom, p->b * .05f), 255);
            }
        }
    }
    for (int row = 0; row < 2; row++) {
        float dy = y + row * 24 * k, dx = x - row * 4 * k;
        for (int i = 0; i < 3; i++) {
            float px = dx - (3 + i * 2) * k;
            strip(px, dy + (8 + i * 4) * k, px - .51 * k, dy + (10 + i * 4) * k, (4 + i) * k, (4 + i) * k,
                  row ? 0xff9637 : CYAN, row ? 0xff7458 : 0x599cff, 255);
        }
        for (int j = 1; j < 20; j += 2)
            rect(dx, dy + j * k, 98 * k, k * .19f, DARK, 36);
    }
}

static void chevron(float x, float y, float u, int c) {
    strip(x, y, x + 4 * u, y + 5 * u, 3 * u, 3 * u, c, c, 255);
    strip(x + 4 * u, y + 5 * u, x, y + 10 * u, 3 * u, 3 * u, c, c, 255);
}

static void launch(float x, float y, float u, const char *label, float t) {
    float w = (float)(54 + 6 * strlen(label)) * u;
    strip(x + 5 * u, y + u, x, y + 21 * u, w, w, 0x1261AB, 0x104087, 255);
    strip(x + 5 * u, y, x, y + 19 * u, w, w, 0xA7FFFF, 0x39D6FF, 255);
    rect(x + 9 * u, y + 4 * u, 31 * u, 11 * u, DARK, 255);
    center(x + 24.5f * u, y + 6.6f * u, u * .78f, "SPACE", WHITE);
    text(x + 45 * u, y + 6 * u, u, label, 0x061631);
    for (int i = 0; i < 3; i++) {
        float f = (sinf(t * 5 - i * 1.35f) + 1) * .5f;
        chevron(x + w + 7 * u + 8 * i * u, y + 4 * u, u, blend(0x1F5281, CYAN, f));
    }
}

static void mixer_bar(float x, float y, float u, const char *name, const char *keys, int level, int color,
                      bool active) {
    text(x, y, u, name, active ? WHITE : DIM);
    text(x + 36 * u, y, u, keys, CYAN);
    float bx = x + 64 * u;
    int clamped = SDL_clamp(level, 0, 10);
    for (int i = 0; i < 10; i++) {
        int col = i < clamped ? (active ? color : 0x4D6484) : 0x1D2B46;
        strip(bx + 1.5f * u, y, bx, y + 7 * u, 6.2f * u, 6.2f * u, col, col, 255);
        bx += 8.2f * u;
    }
    char pct[16];
    snprintf(pct, sizeof pct, "%3d%%", clamped * 10);
    text(bx + 4 * u, y, u, pct, active ? WHITE : DIM);
}

static const char *view_label(int style) {
    static const char *views[5] = {"SHADED ASCII", "CLEAN 3D", "ULTRA 3D", "DENSE ASCII", "RETRO LOW"};
    return views[SDL_clamp(style, 0, 4)];
}

static const char *detail_tag(int d) {
    if (d <= -5) return "ULTRA";
    if (d <= -3) return "FINE";
    if (d >= 6) return "LOW-RES";
    if (d >= 4) return "CHUNKY";
    return "STD";
}

static const char *diff_label(int d) {
    static const char *diffs[3] = {"EASY", "NORMAL", "HARD"};
    return diffs[SDL_clamp(d, 0, 2)];
}

static const char *ost_label(int ost) { return ost == 1 ? "CHILLWAVE" : "AMIGA CRUISE"; }

static int diff_color(int d) { return d == 0 ? 0x8EFF99 : d == 2 ? PINK : CYAN; }

static const char *faction_label(int f) {
    static const char *names[4] = {"ACT I: THE MACHINES (1-25)", "ACT II: SPACE ALIENS (26-50)",
                                   "ACT III: THE TAU (51-75)", "ACT IV: THE SPACE SI (76-100)"};
    return names[SDL_clamp(f, 0, 3)];
}

static const char *faction_short(int f) {
    static const char *names[4] = {"MACHINES", "ALIENS", "THE TAU", "SPACE SI"};
    return names[SDL_clamp(f, 0, 3)];
}

static const char *resonance_label(int f) {
    static const char *names[4] = {"ARMOR SHRED", "SWARM FEED", "PULSE AEGIS", "BULLET TIME"};
    return names[SDL_clamp(f, 0, 3)];
}

static int faction_color(int f) {
    static const int cols[4] = {AMBER, 0x8EFF99, CYAN, PINK};
    return cols[SDL_clamp(f, 0, 3)];
}

static bool hit_rect(HudRect r, float px, float py) {
    return px >= r.x && px <= r.x + r.w && py >= r.y && py <= r.y + r.h;
}

void sf_test_actions(int ready, int flags, int demo) {
    screen.ready = ready;
    screen.over_flags = flags;
    screen.demo = demo;
}

static HudRect title_rect(float w, float h, int slot) {
    float base = fminf(w / 1280.f, h / 720.f);
    float x = w * .092f, y = h * .345f - 110.f * base;
    return (HudRect){x + (slot == 1 ? 312.f : 492.f) * base, y + 286.f * base,
                     (slot == 1 ? 168.f : 216.f) * base, 52.f * base};
}

int sf_title_slot(int w, int h, float px, float py) {
    if (w <= 0 || h <= 0 || screen.demo)
        return 0;
    if (hit_rect(title_rect(w, h, 1), px, py)) return 1;
    return (screen.over_flags & 1) && hit_rect(title_rect(w, h, 2), px, py) ? 2 : 0;
}

static void title_link(int slot, float base, const char *key, const char *label, const char *detail, int color) {
    HudRect r = title_rect(W, H, slot);
    bool hi = screen.title_hover == slot;
    int edge = hi ? WHITE : color;
    rect(r.x, r.y, r.w, r.h, hi ? 0x132E5E : 0x081530, 236);
    rect(r.x, r.y, r.w, 2.f, edge, 255);
    rect(r.x, r.y + r.h - 2.f, r.w, 2.f, edge, 220);
    rect(r.x, r.y, 3.5f * base, r.h, color, 255);
    rect(r.x + r.w - 1.5f, r.y, 1.5f, r.h, edge, 200);
    rect(r.x + 11.f * base, r.y + 9.f * base, 21.f * base, 20.f * base, edge, 248);
    center(r.x + 21.5f * base, r.y + 13.f * base, fmaxf(1, 1.65f * base), key, DARK);
    text(r.x + 39.f * base, r.y + 12.f * base, fmaxf(1, 1.90f * base), label, hi ? color : WHITE);
    if (base >= .76f)
        text(r.x + 11.f * base, r.y + 35.f * base, fmaxf(1, base), detail, edge);
}

static void title(const FrameData *s, const char *news) {
    float base = fminf(W / 1280, H / 720);
    float x = W * .092f, y = H * .345f - 110 * base;
    float u = 2.6f * base;
    wordmark(x, y, base * 4.85f);
    text(x + 2 * base, y + 252 * base, 1.50f * base, "SKIM SHOTS WITH YOUR WINGS  //  IGNITE OVERDRIVE", CYAN);
    launch(x - 10 * base, y + 286 * base, u, "LAUNCH", s->clock);
    title_link(1, base, "K", "CATALOG", "SHIP  FOES  SFX  OST", CYAN);
    if (s->over_flags & 1)
        title_link(2, base, "L", base < .45f ? "REPLAY" : "WATCH REPLAY", "LAST FLIGHT  //  THEATER", AMBER);
    if (s->best > 0 || s->medals > 0) {
        char best[96];
        int n = snprintf(best, sizeof best, "BEST  %07d", s->best);
        if (s->best_sector > 0)
            n += snprintf(best + n, sizeof best - (size_t)n, "     LEVEL  %02d/100", s->best_sector);
        snprintf(best + n, sizeof best - (size_t)n, "     MEDALS  %d/10", s->medals);
        text(x, y - 42 * base, 1.95f * base, best, AMBER);
    }
    // The next medal to go for.
    text(x, y - 64 * base, 1.4f * base, news, DIM);
    // Campaign Act, OST, Difficulty, Motion & Audio panel directly on the Title menu.
    float py = y + 348 * base;
    float pw = 492 * base, ph = 124 * base;
    rect(x - 12 * base, py, pw, ph, 0x050A1C, 218);
    rect(x - 12 * base, py, pw, 2, 0x458CFF, 190);
    rect(x - 12 * base, py, 3, ph, faction_color(s->faction), 235);
    float mu = 1.56f * base;
    char fline[96];
    snprintf(fline, sizeof fline, "CAMPAIGN [C]: %s", faction_label(s->faction));
    text(x + 4 * base, py + 9 * base, 1.38f * base, fline, faction_color(s->faction));
    const char *modes[] = {"ALL AUDIO", "SFX ONLY", "MUTED"};
    char status[96];
    snprintf(status, sizeof status, "OST [O]: %s   AUDIO [M]: %s", ost_label(s->soundtrack),
             modes[SDL_clamp(s->sound, 0, 2)]);
    text(x + 4 * base, py + 29 * base, fminf(1.28f * base, (pw - 24.f * base) / fmaxf(1.f, span(status, 1.f))),
         status, AMBER);
    char dline[112];
    snprintf(dline, sizeof dline, "DIFF [TAB]: %s   VIEW [V]: %s   MOTION [R]: %s", diff_label(s->difficulty),
             view_label(screen.style), s->reduced_motion ? "REDUCED" : "FULL");
    text(x + 4 * base, py + 48 * base, fminf(1.26f * base, (pw - 24.f * base) / fmaxf(1.f, span(dline, 1.f))),
         dline, diff_color(s->difficulty));
    mixer_bar(x + 4 * base, py + 72 * base, mu, "MUSIC", "1/2", s->music, CYAN, s->sound == 0);
    mixer_bar(x + 4 * base, py + 96 * base, mu, "SFX", "3/4", s->effects, AMBER, s->sound < 2);

    const char *names[] = {"MOVE", "BOMB", "ACT", "DIFF", "CATALOG", "VIEW", "QUIT"};
    const char *keys[] = {"WASD", "SPACE", "C", "TAB", "K", "V", "Q"};
    float key = fmaxf(1, 1.72f * base);
    float label = key;
    float pos = x - 14 * base;
    float line = H - 56 * base;
    rect(0, line - 26 * base, W, H - line + 26 * base, 0x030615, 198);
    rect(0, line - 26 * base, W, 1, 0x78BAFF, 84);
    for (int i = 0; i < 7; i++) {
        float w = span(keys[i], key) + 6 * key;
        if (i == 6)
            pos = W - x - w - span(names[i], label) - 5 * key;
        rect(pos, line - 2 * key, w, key * 11, i == 4 ? 0x1D4C6E : 0x214268, 215);
        rect(pos, line + 9 * key, w, key, i == 4 ? CYAN : 0x4675A2, 215);
        text(pos + 3 * key, line, key, keys[i], i == 4 ? AMBER : CYAN);
        pos += w + 5 * key;
        text(pos, line, label, names[i], i == 4 ? CYAN : WHITE);
        pos += span(names[i], label) + (W < 600 ? 5 : 11) * key;
    }
}

static void gauge(float x, float y, float u, const char *name, int value, int max, int color) {
    text(x, y, u, name, DIM);
    y += 10 * u;
    if (max <= 0) {
        text(x, y - 2.f * u, .76f * u, "LOCKED", 0x526486);
        rect(x, y + 4.5f * u, 28 * u, 1.8f * u, 0x1A253D, 220);
        return;
    }
    for (int i = 0; i < max; i++) {
        float len = 30 * u / max;
        strip(x + 2 * u, y, x, y + 5 * u, len - 1.6f * u, len - 1.6f * u, i < value ? color : 0x263552,
              i < value ? color : 0x263552, 255);
        x += len;
    }
}

static void gun_gauge(float x, float y, float u, int live_gun, int base_gun, int max_gun, int base_col, int boost_col, bool boosted) {
    text(x, y, u, boosted ? "GUN+" : "GUN", boosted ? boost_col : DIM);
    y += 10 * u;
    int cap = SDL_clamp(max_gun, 1, 5);
    for (int i = 0; i < cap; i++) {
        float len = 30 * u / cap;
        int col = i < base_gun ? base_col : (i < live_gun ? boost_col : 0x263552);
        strip(x + 2 * u, y, x, y + 5 * u, len - 1.6f * u, len - 1.6f * u, col, col, 255);
        x += len;
    }
}

// Active temporary Gun Power-Up countdown bar on the left wing (clear of the playfield).
static void gun_boost_meter(const FrameData *s, float u) {
    if (s->phase != 1 || s->gun_boost <= 0)
        return;
    float fill = SDL_clamp((float)s->gun_boost / 300.f, 0.f, 1.f);
    float pulse = s->reduced_motion ? .5f : (.5f + .5f * sinf(s->clock * 12.f));
    int accent = blend(0x8EFF99, AMBER, .35f * pulse);
    int tenths = (s->gun_boost + 5) / 6;
    char rem[16];
    snprintf(rem, sizeof rem, "%d.%dS", tenths / 10, tenths % 10);
    float w = 104 * u, x = screen.left - 14 * u - w;
    float y = screen.top + screen.tall * .6f + (s->chain >= 2 ? 50 * u : 0.f);
    if (x < 4 * u) {
        // Stack below Overdrive. Leave the right side free for the full pickup description.
        float bw = 46 * u, bx = 4 * u, by = header_height() + 17 * u;
        rect(bx, by, bw, 11 * u, 0x061420, 225);
        rect(bx + 2 * u, by + 7.5f * u, bw - 4 * u, 1.8f * u, 0x1D2942, 240);
        rect(bx + 2 * u, by + 7.5f * u, (bw - 4 * u) * fill, 1.8f * u, accent, 255);
        center(bx + bw * .5f, by + 1.2f * u, .72f * u, "GUN BOOST", accent);
        return;
    }
    float h = 26 * u;
    rect(x, y, w, h, 0x061622, 225);
    rect(x + w - 1.5f * u, y, 1.5f * u, h, accent, 255);
    text(x + 6 * u, y + 5 * u, .86f * u, "GUN BOOST", accent);
    right(x + w - 6 * u, y + 5 * u, .86f * u, rem, WHITE);
    rect(x + 6 * u, y + 17 * u, w - 12 * u, 3.8f * u, 0x1D2942, 245);
    rect(x + 6 * u, y + 17 * u, (w - 12 * u) * fill, 3.8f * u, accent, 255);
}

// Slipstream Overdrive core meter + Graze readout on the left side wing (above the Chain meter).
static void overdrive_meter(const FrameData *s, float u) {
    if (s->phase != 1)
        return;
    bool active = s->overdrive_left > 0;
    float fill = active ? SDL_clamp((float)s->overdrive_left / 360.f, 0.f, 1.f)
                        : SDL_clamp((float)s->overdrive / 100.f, 0.f, 1.f);
    float pulse = s->reduced_motion ? .5f : (.5f + .5f * sinf(s->clock * 14.f));
    int accent = active ? blend(AMBER, WHITE, pulse * .65f)
                        : (s->overdrive >= 75 ? AMBER : faction_color(s->faction));
    float w = 104 * u, x = screen.left - 14 * u - w, y = screen.top + screen.tall * .36f;
    if (x < 4 * u) {
        // Compact strip on the left side of the header bottom edge.
        float bw = 46 * u, bx = 4 * u, by = header_height() + 3 * u;
        rect(bx, by, bw, 12 * u, 0x060B20, 225);
        rect(bx + 2 * u, by + 8.5f * u, (bw - 4 * u), 1.8f * u, 0x1D2942, 240);
        rect(bx + 2 * u, by + 8.5f * u, (bw - 4 * u) * fill, 1.8f * u, accent, 255);
        center(bx + bw * .5f, by + 1.2f * u, .75f * u, active ? "OVERDRIVE!" : "OVERDRIVE", accent);
        return;
    }
    float h = 44 * u;
    rect(x, y, w, h, active ? 0x1C1406 : 0x060B20, 215);
    rect(x + w - 1.5f * u, y, 1.5f * u, h, accent, 255);
    if (active) {
        rect(x, y, w, 1.2f * u, accent, 230);
        int tenths = (s->overdrive_left + 5) / 6;
        char remaining[16];
        snprintf(remaining, sizeof remaining, "%d.%dS", tenths / 10, tenths % 10);
        text(x + 6 * u, y + 5 * u, .95f * u, "OVERDRIVE", accent);
        right(x + w - 6 * u, y + 5 * u, .95f * u, remaining, WHITE);
        text(x + 6 * u, y + 18 * u, .86f * u, resonance_label(s->faction), WHITE);
        right(x + w - 6 * u, y + 17 * u, 1.1f * u, "X2", accent);
    } else {
        text(x + 6 * u, y + 5 * u, .92f * u, "OVERDRIVE", DIM);
        char pct[16];
        snprintf(pct, sizeof pct, "%d%%", s->overdrive);
        right(x + w - 6 * u, y + 5 * u, 1.0f * u, pct, accent);
        char gbuf[24];
        snprintf(gbuf, sizeof gbuf, "GRAZE  %d", s->grazes);
        text(x + 6 * u, y + 18 * u, .92f * u, gbuf, s->grazes > 0 ? CYAN : DIM);
    }
    rect(x + 6 * u, y + 32 * u, w - 12 * u, 4.5f * u, 0x1D2942, 245);
    rect(x + 6 * u, y + 32 * u, (w - 12 * u) * fill, 4.5f * u, accent, 255);
    if (active) {
        for (int i = 1; i < 6; i++)
            rect(x + 6 * u + (w - 12 * u) * i / 6.f, y + 32 * u, u, 4.5f * u, DARK, 220);
    }
}

// The running chain: how many kills, what each pays, and how long is left for the next. It stands
// beside the playfield, or small in the header, at `hx` and `hy`, where there is no room for that.
static void chain_meter(const FrameData *s, float u, float hx, float hy) {
    static int last;
    static float bumped;
    if (s->chain > last)
        bumped = s->clock;
    last = s->chain;
    if (s->chain < 2 || s->phase != 1)
        return;
    int color = s->combo >= 4 ? PINK : s->combo == 3 ? AMBER : s->combo == 2 ? CYAN : DIM;
    float left = SDL_clamp(s->chain_left, 0.f, 1.f);
    int bar = (!s->reduced_motion && left < .3f && fmodf(s->clock * 9.f, 1.f) < .5f) ? WHITE : color;
    char pays[16], kills[16];
    snprintf(pays, sizeof pays, "X%d", s->combo);
    snprintf(kills, sizeof kills, "%d", s->chain);
    float w = 68 * u, x = screen.left - 15 * u - w, y = screen.top + screen.tall * .6f;
    if (x < 4 * u) {
        rect(hx, hy, 24 * u, 12 * u, 0x20183A, 235);
        rect(hx, hy + 11 * u, 24 * u, 1.4f * u, 0x263653, 255);
        rect(hx, hy + 11 * u, 24 * u * left, 1.4f * u, bar, 255);
        center(hx + 12 * u, hy + 2.2f * u, 1.05f * u, pays, color);
        return;
    }
    // Each kill makes the number jump.
    float pop = SDL_clamp(1.f - (s->clock - bumped) * 6.f, 0.f, 1.f);
    float size = (s->chain < 100 ? 2.9f : 1.9f) * u * (1.f + .24f * pop);
    rect(x, y, w, 45 * u, 0x060B20, 205);
    rect(x + w - 1.4f * u, y, 1.4f * u, 45 * u, color, 255);
    text(x + 6 * u, y + 5 * u, u, "CHAIN", DIM);
    if (s->chain >= 6)
        right(x + w - 6 * u, y + 5 * u, .82f * u, "GUN+1", 0x8EFF99);
    text(x + 6 * u, y + 26 * u - 3.5f * size, size, kills, blend(WHITE, color, pop));
    right(x + w - 7 * u, y + 24 * u, 1.7f * u, pays, color);
    rect(x + 6 * u, y + 39 * u, w - 13 * u, 2.2f * u, 0x263653, 255);
    rect(x + 6 * u, y + 39 * u, (w - 13 * u) * left, 2.2f * u, bar, 255);
}

// A medal slides in beside the playfield, or under the header where there is no room for that.
static void medal(const FrameData *s, const char *name, float u) {
    static int last_seq = -1;
    static float since;
    if (!name[0] || s->phase != 1 || s->demo) {
        if (s->toast_seq == 0)
            last_seq = -1;
        return;
    }
    if (s->toast_seq != last_seq) {
        since = s->clock;
        last_seq = s->toast_seq;
    }
    float in = s->reduced_motion ? 1.f : (1.f - SDL_clamp((s->clock - since) * 4.f, 0.f, 1.f));
    in = s->reduced_motion ? 1.f : (1.f - in * in);
    float x = screen.left + screen.wide + 15 * u, y = screen.top + screen.tall * .14f;
    float size = 1.3f * u, room = (W - x - 38 * u) / span(name, 1.f);
    bool beside = room >= .85f * u;
    if (beside)
        size = fminf(size, room);
    float w = fmaxf(span(name, size), span("MEDAL WON", u)) + 34 * u, h = 27 * u;
    if (!beside) {
        x = (W - w) * .5f;
        y = header_height() + 24 * u;
    }
    x += (1.f - in) * 30 * u;
    fade = in;
    rect(x, y, w, h, 0x0A1030, 236);
    rect(x, y, 1.4f * u, h, AMBER, 255);
    rect(x, y, w, u * .7f, AMBER, 170);
    float shine = s->reduced_motion ? .5f : (.5f + .5f * sinf(s->clock * 7.f));
    strip(x + 15 * u, y + 6 * u, x + 8 * u, y + 13.5f * u, 0, 14 * u, WHITE, blend(AMBER, WHITE, shine), 255);
    strip(x + 8 * u, y + 13.5f * u, x + 15 * u, y + 21 * u, 14 * u, 0, blend(AMBER, WHITE, shine), 0xB05A20, 255);
    text(x + 28 * u, y + 5 * u, u, "MEDAL WON", AMBER);
    text(x + 28 * u, y + 18.5f * u - 3.5f * size, size, name, WHITE);
    fade = 1.f;
}

// Per-part boss health bars beside the playfield (or compact along the top edge on narrow screens).
static bool boss_targets(const FrameData *s, float u) {
    if (s->phase != 1 || !s->boss)
        return false;
    int packed[4] = {s->part0, s->part1, s->part2, s->part3};
    int count = 0;
    for (int i = 0; i < 4; i++)
        if (packed[i] != 0)
            count++;
    if (!count)
        return false;
    static const char *names[5] = {"", "L-GUN", "R-GUN", "SHIELD", "PLASMA"};
    float rx = screen.left + screen.wide + 10 * u;
    float wing = W - rx - 4 * u;
    if (wing >= 54 * u) {
        float pw = fminf(86 * u, wing);
        float row_h = 14 * u;
        float ph = 15 * u + count * row_h;
        float py = screen.top + screen.tall * .46f;
        float tu = fminf(.92f * u, pw / 92.f);
        rect(rx, py, pw, ph, 0x060B20, 210);
        rect(rx, py, 1.4f * u, ph, PINK, 255);
        text(rx + 5 * u, py + 4 * u, fminf(u, pw / 78.f), "BOSS PARTS", DIM);
        int slot = 0;
        for (int i = 0; i < 4; i++) {
            int p = packed[i];
            if (!p)
                continue;
            int kind = p & 7;
            bool alive = (p & 8) != 0;
            bool hurt = (p & 16) != 0;
            float pct = SDL_clamp((float)((p >> 8) & 255) / 100.f, 0.f, 1.f);
            float y = py + 14 * u + slot * row_h;
            int col = !alive ? 0x45506A : (hurt ? WHITE : (kind == 3 ? CYAN : kind == 4 ? PINK : AMBER));
            text(rx + 5 * u, y, tu, names[SDL_clamp(kind, 1, 4)], alive ? WHITE : 0x5A6684);
            float bx = rx + 5 * u + 39 * tu, bw = fmaxf(12 * u, rx + pw - 5 * u - bx);
            rect(bx, y + 1.5f * u, bw, 4.2f * u, 0x1D2942, 240);
            if (alive)
                rect(bx, y + 1.5f * u, bw * pct, 4.2f * u, col, 255);
            else
                center(bx + bw * .5f, y, .8f * tu, "DOWN", 0x6A7694);
            slot++;
        }
        return false;
    }
    // Ultra-narrow fallback: compact horizontal strip along the bottom edge, never covering the boss.
    float gap = 4 * u, cell_w = fminf(52 * u, (W - 12 * u - (count - 1) * gap) / (float)count);
    float total_w = count * cell_w + (count - 1) * gap;
    float x0 = (W - total_w) * .5f, y0 = H - 12.5f * u;
    int slot = 0;
    for (int i = 0; i < 4; i++) {
        int p = packed[i];
        if (!p)
            continue;
        int kind = p & 7;
        bool alive = (p & 8) != 0;
        bool hurt = (p & 16) != 0;
        float pct = SDL_clamp((float)((p >> 8) & 255) / 100.f, 0.f, 1.f);
        float x = x0 + slot * (cell_w + gap);
        int col = !alive ? 0x45506A : (hurt ? WHITE : (kind == 3 ? CYAN : kind == 4 ? PINK : AMBER));
        rect(x, y0, cell_w, 10.5f * u, 0x060B20, 225);
        center(x + cell_w * .5f, y0 + 1.5f * u, .78f * u, names[SDL_clamp(kind, 1, 4)], alive ? col : 0x5A6684);
        rect(x + 2 * u, y0 + 7.5f * u, cell_w - 4 * u, 1.8f * u, 0x1D2942, 240);
        if (alive)
            rect(x + 2 * u, y0 + 7.5f * u, (cell_w - 4 * u) * pct, 1.8f * u, col, 255);
        slot++;
    }
    return false;
}

// What just happened. Alarms (`!`), good news (`*`) and the name of a new sector are written large
// across the sky, and everything else small under the header. Return the bottom
// of the under-header banner so the pickup badge can clear it.
static float message(const FrameData *s, const char *sector, const char *wave, const char *notice, float u,
                     bool parts_below_header) {
    bool alarm = notice[0] == '!', cheer = notice[0] == '*', arrival = !strcmp(notice, sector);
    // The banner of an approaching boss says its alarm already.
    bool banner = s->boss == 2;
    if (s->phase != 1 || !s->notice || !notice[0] || !strcmp(notice, wave) || (banner && alarm))
        return 0.f;
    char line[64];
    size_t n = strlen(notice);
    if (cheer && n > 4)
        snprintf(line, sizeof line, "%.*s", (int)(n - 4), notice + 2);
    else
        snprintf(line, sizeof line, "%s", notice);
    fade = SDL_min(s->notice / 14.f, 1.f);
    if (banner || (alarm && s->boss) || !(alarm || cheer || arrival)) {
        float size = 1.21f * u, w = span(line, size) + 10 * size;
        bool exposed = s->boss == 3 && !compact_hud();
        float y = header_height() + (parts_below_header || exposed ? 19 * u : 8 * u);
        bool hint = !strcmp(line, "SKIM SHOTS WITH WINGS") || !strcmp(line, "FOLLOW THE GAP");
        bool hit = !strcmp(line, "SHIELD HIT") || !strcmp(line, "SHIP LOST");
        bool cleared = !strncmp(line, "BREAK / ", 8);
        bool drive = cleared || !strncmp(line, "OVERDRIVE: ", 11);
        int color = hint ? CYAN : drive ? AMBER : hit || s->boss ? PINK : AMBER;
        // Put boss calls alongside the action whenever there is room. A
        // full-width warning across the hull can conceal incoming shots.
        bool charge = !strncmp(line, "CHARGE / ", 9);
        if (!s->demo && (charge || drive || (s->boss && alarm)) && screen.left >= 122 * u) {
            float x = screen.left - 118 * u, top = screen.top + .19f * screen.tall;
            const char *tag = charge ? "INCOMING" : drive ? "SLIPSTREAM" : "WARNING";
            const char *body = charge ? line + 9 : cleared ? line + 8 : drive ? "DOUBLE SCORE" : line;
            float k = fminf(1.13f * u, 92 * u / fmaxf(span(body, 1), 1.f));
            rect(x, top, 104 * u, 35 * u, DARK, 233);
            rect(x, top, 104 * u, 1.3f * u, color, 255);
            text(x + 6 * u, top + 6 * u, .9f * u, tag, color);
            text(x + 6 * u, top + 19 * u, k, body, WHITE);
            fade = 1.f;
            return 0.f;
        }
        rect(W * .5f - w * .5f, y - 3 * size, w, 13 * size, DARK, 207);
        rect(W * .5f - w * .5f, y - 3 * size, size, 13 * size, color, 255);
        rect(W * .5f + w * .5f - size, y - 3 * size, size, 13 * size, color, 255);
        center(W * .5f, y, size, line, color);
        fade = 1.f;
        return y + 10 * size;
    }
    float room = fmaxf(screen.wide * .94f, W * .5f);
    float size = fminf(2.45f * u, room / (strlen(line) * 6.f + 9.f));
    float w = span(line, size) + 10 * size, y = H * .35f;
    float pulse = s->reduced_motion ? .5f : (.5f + .5f * sinf(s->clock * 9.f));
    int color = alarm ? PINK : cheer ? blend(AMBER, WHITE, pulse) : WHITE;
    int edge = alarm ? PINK : cheer ? AMBER : CYAN;
    rect(W * .5f - w * .5f, y - 3 * size, w, 13 * size, DARK, 207);
    rect(W * .5f - w * .5f, y - 3 * size, w, .7f * size, edge, 200);
    rect(W * .5f - w * .5f, y + 9.3f * size, w, .7f * size, edge, 200);
    center(W * .5f, y, size, line, color);
    if (arrival) {
        char number[24];
        snprintf(number, sizeof number, "LEVEL %02d", s->sector);
        float k = .55f * size, tag = span(number, k) + 8 * k;
        rect(W * .5f - tag * .5f, y - 3 * size - 11 * k, tag, 11 * k, CYAN, 235);
        center(W * .5f, y - 3 * size - 9 * k, k, number, DARK);
    }
    fade = 1.f;
    return 0.f;
}

// The pilot flies on its own: say so, and how to take over.
static void demo(const FrameData *s, float u) {
    float mid = screen.left + screen.wide * .5f;
    if (fmodf(s->clock, 1.1f) < .72f)
        center(mid, screen.top + screen.tall * .68f - 22 * u, 2.2f * u, "DEMO", WHITE);
    float k = fminf(u, screen.wide / 150.f);
    launch(mid - 57 * k, screen.top + screen.tall * .68f, k, "LAUNCH", s->clock);
    // The name of the game, in the empty sky beside the playfield.
    float room = screen.left - 24 * u;
    if (room > 60 * u)
        wordmark(12 * u + room * .06f, screen.top + screen.tall * .08f, room * .9f / 106.f);
}

// Gold star trails around the final report. They sit behind the panel and
// use only the presentation clock, so a long victory pause costs no sim steps.
static void victory_sky(const FrameData *s, float t) {
    float time = s->reduced_motion ? 0.f : s->clock;
    float horizon = header_height(), height = H - horizon;
    for (int i = 0; i < 80; i++) {
        float speed = .04f + .015f * (i % 5);
        float age = fmodf(time * speed + i * .618034f, 1.f);
        float x = W * fmodf(i * .317117f + .06f, 1.f);
        float y = H - age * height;
        float core = t * (1.4f + .55f * (i % 4));
        int a = (int)(205.f * sinf(age * 3.14159f));
        int tint = i % 4 == 0 ? CYAN : AMBER;
        rect(x, y, core, core, WHITE, a);
        rect(x, y + core, core, core * 4.f, tint, a / 3);
        if (i % 3 == 0) {
            rect(x - core * 2.f, y, core * 5.f, core, tint, a / 2);
            rect(x, y - core * 2.f, core, core * 5.f, tint, a / 2);
        }
    }
}

static HudRect results_rect(float w, float h) {
    float t = fminf(h / 660, w / 750);
    return (HudRect){w * .5f - 348 * t, (h + header_for(w, h)) * .5f - 240 * t, 696 * t, 480 * t};
}

// Pack the visible buttons while keeping their original action indices.
static void over_actions(HudRect report, int flags, HudRect buttons[4]) {
    static const int required[] = {1, 2, 4, 1};
    int count = 0;
    for (int i = 0; i < 4; i++)
        if (flags & required[i]) count++;
    float t = report.w / 696.f, width = 156 * t, gap = 8 * t;
    float x = report.x + .5f * (report.w - count * width - (count - 1) * gap);
    for (int i = 0; i < 4; i++) {
        buttons[i] = (HudRect){0};
        if (!(flags & required[i])) continue;
        buttons[i] = (HudRect){x, report.y + 312 * t, width, 38 * t};
        x += width + gap;
    }
}

int sf_over_slot(int w, int h, float px, float py) {
    if (w <= 0 || h <= 0 || !screen.ready) return -1;
    HudRect buttons[4];
    over_actions(results_rect(w, h), screen.over_flags, buttons);
    for (int i = 0; i < 4; i++)
        if (buttons[i].w > 0 && hit_rect(buttons[i], px, py))
            return i;
    return -1;
}

static void action_button(HudRect r, float u, const char *label, int accent, bool primary) {
    float k = fminf(u, (r.w - 6.f) / span(label, 1));
    rect(r.x, r.y, r.w, r.h, primary ? accent : 0x112748, 252);
    rect(r.x, r.y + r.h - 2, r.w, 2, accent, 245);
    center(r.x + .5f * r.w, r.y + .5f * (r.h - 7 * k), k, label, primary ? DARK : accent);
}

// The run report stays on screen until the player chooses a retry or the next loop.
// The goal and medal text come from the same rules as the terminal display.
static void results(const FrameData *s, const char *sector, const char *next, const char *goal, const char *news) {
    bool won = s->phase == 5;
    bool keep_flying = won && s->lives > 0;
    bool cleared = s->over_flags & 16;
    const int accent = won || cleared ? AMBER : PINK;
    HudRect report = results_rect(W, H);
    float t = report.w / 696.f;
    float mid = W * .5f, x = report.x, y = report.y;
    float w = report.w, h = report.h;
    float pulse = s->reduced_motion ? .5f : .5f + .5f * sinf(s->clock * 4.f);
    char buf[128];
    fade = SDL_clamp(s->panel, 0.f, 1.f);
    rect(0, header_height(), W, H - header_height(), DARK, 100);
    if (won) victory_sky(s, t);
    rect(x, y, w, h, 0x050B20, 245);
    if (won) {
        strip(x, y, x, y + 145 * t, w, w, 0x4A2A14, 0x050B20, 190);
        // The four Act colors meet above the final score.
        for (int i = 0; i < 4; i++) {
            float cx = mid + (i - 1.5f) * 22.f * t, cy = y + 101 * t;
            float r = t * 5.5f;
            int color = faction_color(i);
            strip(cx, cy - r, cx - r, cy, 0, 2 * r, WHITE, color, 255);
            strip(cx - r, cy, cx, cy + r, 2 * r, 0, color, 0x6E4525, 255);
        }
    }
    rect(x, y, w, 4 * t, accent, 245);
    rect(x, y + h - 2 * t, w, 2 * t, 0x3E659F, 220);
    for (int i = 0; i < 2; i++) {
        float edge = x + i * (w - 2 * t);
        rect(edge, y, 2 * t, h, 0x3E659F, 230);
        rect(edge, y, 2 * t, 52 * t, accent, 245);
    }
    snprintf(buf, sizeof buf, "LEVEL %02d/100  //  %s  [%s]", s->sector, sector, faction_short(s->faction));
    center(mid, y + 24 * t, 1.94f * t, buf, won ? AMBER : faction_color(s->faction));
    const char *heading = cleared ? "PRACTICE CLEAR!" : won ? "THE ARCHITECT FALLS" : "GAME OVER";
    float title_size = (won ? 4.9f : 5.9f) * t;
    center(mid + 2 * t, y + 54 * t, title_size, heading, blend(DARK, accent, .55f));
    center(mid, y + 51 * t, title_size, heading, WHITE);
    if (s->record) {
        if (s->best > 0) snprintf(buf, sizeof buf, "NEW BEST  %07d   +%d", s->score, s->score - s->best);
        else snprintf(buf, sizeof buf, "NEW BEST  %07d", s->score);
    } else {
        snprintf(buf, sizeof buf, "SCORE  %07d    BEST  %07d", s->score, s->best);
    }
    center(mid, y + 116 * t, fminf(2.9f * t, (w - 30 * t) / span(buf, 1.f)), buf,
           s->record ? blend(AMBER, WHITE, pulse * .65f) : AMBER);

    const char *labels[4] = {"BOSSES", "GRAZES", "BEST CHAIN", "MEDALS"};
    int values[4] = {s->bosses, s->grazes, s->best_chain, s->medals};
    rect(x + 24 * t, y + 159 * t, w - 48 * t, 76 * t, 0x102043, 210);
    for (int i = 0; i < 4; i++) {
        float left = x + (24 + 162 * i) * t;
        if (i) rect(left, y + 173 * t, t, 48 * t, 0x345385, 230);
        center(left + 81 * t, y + 173 * t, 1.9f * t, labels[i], CYAN);
        snprintf(buf, sizeof buf, "%d%s", values[i], i == 3 ? "/10" : "");
        center(left + 81 * t, y + 198 * t, fminf(3.f * t, 148.f * t / span(buf, 1.f)), buf, WHITE);
    }
    if (!news[0]) news = won ? "VICTORY" : "FLIGHT REPORT";
    center(mid, y + 255 * t, fminf(t * 1.9f, (w - 48 * t) / span(news, 1.f)), news, AMBER);
    center(mid, y + 283 * t, fminf(t * 2.15f, (w - 48 * t) / span(goal, 1.f)), goal, WHITE);
    if (!keep_flying && s->ready) {
        const char *actions[] = {"[L] WATCH REPLAY", "[B] PRACTICE BOSS", "[E] RETRY SEED",
                                 s->over_flags & 8 ? "SAVED .SFR" : "[X] SAVE .SFR"};
        HudRect buttons[4];
        over_actions(report, s->over_flags, buttons);
        for (int i = 0; i < 4; i++) {
            if (buttons[i].w <= 0) continue;
            action_button(buttons[i], fmaxf(1, 1.4f * t), actions[i], i == 3 ? AMBER : CYAN, false);
        }
    }
    if (keep_flying)
        snprintf(buf, sizeof buf, "KEEP YOUR SHIP, UPGRADES AND SCORE  //  %s", diff_label(s->difficulty));
    else if (s->run_mode)
        snprintf(buf, sizeof buf, "%s  //  UNRANKED", s->run_mode == 2 ? "BOSS PRACTICE" : "SEEDED RETRY");
    else
        snprintf(buf, sizeof buf, "RETRY ACT [C]  %s     DIFFICULTY [TAB]  %s",
                 faction_short(s->start_faction), diff_label(s->difficulty));
    center(mid, y + (keep_flying ? 329 : 363) * t, t * 1.88f, buf, diff_color(s->difficulty));
    const char *action = keep_flying ? next : s->run_mode == 2 ? "REMATCH" : "RETRY";
    float size = t * (keep_flying ? 2.65f : 2.2f);
    if (s->ready)
        launch(mid - (42 + 3 * strlen(action)) * size, y + (keep_flying ? 364 : 390) * t, size, action, s->reduced_motion ? 0.f : s->clock);
    center(mid, y + 451 * t, t * 1.9f, "M  AUDIO MODE      T  TITLE      Q  QUIT", DIM);
    fade = 1.f;
}

typedef struct {
    bool portrait;
    float t;
    HudRect bay, panel, cards[6], part_box[6], cancel, launch;
} HangarLayout;

// Crisp BackOut easing curve (adapted from fletch/pkg/fletch/tween.blood, MIT/Apache-2.0).
static float ease_back_out(float x) {
    float t = SDL_clamp(x, 0.f, 1.f);
    float u = t - 1.f;
    float c1 = 1.70158f;
    float c3 = c1 + 1.f;
    return 1.f + c3 * u * u * u + c1 * u * u;
}

static void rect_around(HudRect outer, HudRect hole, int c, int alpha) {
    if (hole.w <= 0.f || hole.h <= 0.f) {
        rect(outer.x, outer.y, outer.w, outer.h, c, alpha);
        return;
    }
    float ox0 = outer.x, oy0 = outer.y, ox1 = outer.x + outer.w, oy1 = outer.y + outer.h;
    float hx0 = SDL_clamp(hole.x, ox0, ox1), hy0 = SDL_clamp(hole.y, oy0, oy1);
    float hx1 = SDL_clamp(hole.x + hole.w, ox0, ox1), hy1 = SDL_clamp(hole.y + hole.h, oy0, oy1);
    if (hy0 > oy0) rect(ox0, oy0, ox1 - ox0, hy0 - oy0, c, alpha);
    if (oy1 > hy1) rect(ox0, hy1, ox1 - ox0, oy1 - hy1, c, alpha);
    if (hx0 > ox0 && hy1 > hy0) rect(ox0, hy0, hx0 - ox0, hy1 - hy0, c, alpha);
    if (ox1 > hx1 && hy1 > hy0) rect(hx1, hy0, ox1 - hx1, hy1 - hy0, c, alpha);
}

int sf_hangar_is_portrait(int w, int h) { return w < h * 1.15f; }

static void hangar_layout(float w, float h, HangarLayout *L) {
    L->portrait = sf_hangar_is_portrait(w, h);
    float top = header_for(w, h);
    float avail_h = fmaxf(120.f, h - top);
    if (L->portrait) {
        float t = fminf(avail_h / 780.f, w / 560.f);
        L->t = t;
        float pad = 16.f * t;
        float bay_h = avail_h * 0.34f;
        L->bay = (HudRect){pad, top + pad * .6f, w - pad * 2.f, bay_h - pad * .8f};
        float py = top + bay_h + 4.f * t;
        float ph = h - py - pad;
        L->panel = (HudRect){pad, py, w - pad * 2.f, ph};
        float gx = 12.f * t, gy = 10.f * t;
        float inner_x = L->panel.x + 14.f * t;
        float inner_w = L->panel.w - 28.f * t;
        float card_w = (inner_w - gx) * .5f;
        float launch_h = 46.f * t;
        float head_h = 54.f * t;
        float grid_y = L->panel.y + head_h;
        float grid_h = fmaxf(90.f * t, L->panel.h - head_h - launch_h - 36.f * t);
        float card_h = (grid_h - gy * 2.f) / 3.f;
        for (int i = 0; i < 6; i++) {
            int col = i & 1, row = i >> 1;
            HudRect c = {inner_x + col * (card_w + gx), grid_y + row * (card_h + gy), card_w, card_h};
            L->cards[i] = c;
            float pbh = c.h - 39.f * t;
            float pbw = fminf(c.w * 0.32f, pbh * 1.12f);
            if (pbw >= 22.f * t && pbh >= 22.f * t)
                L->part_box[i] = (HudRect){c.x + c.w - pbw - 8.f * t, c.y + 31.f * t, pbw, pbh};
            else
                L->part_box[i] = (HudRect){0.f, 0.f, 0.f, 0.f};
        }
        float act_y = L->panel.y + L->panel.h - launch_h - 24.f * t;
        float gap = 10.f * t;
        float cancel_w = (inner_w - gap) * 0.34f;
        L->cancel = (HudRect){inner_x, act_y, cancel_w, launch_h};
        L->launch = (HudRect){inner_x + cancel_w + gap, act_y, inner_w - cancel_w - gap, launch_h};
    } else {
        float t = fminf(avail_h / 660.f, w / 1180.f);
        L->t = t;
        float pad = 26.f * t;
        float bay_w = (w - pad * 3.f) * 0.43f;
        float pan_w = (w - pad * 3.f) * 0.57f;
        float box_h = fminf(avail_h - pad * 2.f, 610.f * t);
        float box_y = top + (avail_h - box_h) * .5f;
        L->bay = (HudRect){pad, box_y, bay_w, box_h};
        L->panel = (HudRect){pad * 2.f + bay_w, box_y, pan_w, box_h};
        float gx = 14.f * t, gy = 12.f * t;
        float inner_x = L->panel.x + 20.f * t;
        float inner_w = L->panel.w - 40.f * t;
        float card_w = (inner_w - gx) * .5f;
        float head_h = 74.f * t;
        float launch_h = 54.f * t;
        float grid_y = L->panel.y + head_h;
        float grid_h = fmaxf(120.f * t, L->panel.h - head_h - launch_h - 36.f * t);
        float card_h = (grid_h - gy * 2.f) / 3.f;
        for (int i = 0; i < 6; i++) {
            int col = i & 1, row = i >> 1;
            HudRect c = {inner_x + col * (card_w + gx), grid_y + row * (card_h + gy), card_w, card_h};
            L->cards[i] = c;
            float pbh = c.h - 42.f * t;
            float pbw = fminf(c.w * 0.34f, pbh * 1.12f);
            if (pbw >= 26.f * t && pbh >= 26.f * t)
                L->part_box[i] = (HudRect){c.x + c.w - pbw - 8.f * t, c.y + 33.f * t, pbw, pbh};
            else
                L->part_box[i] = (HudRect){0.f, 0.f, 0.f, 0.f};
        }
        float act_y = L->panel.y + L->panel.h - launch_h - 22.f * t;
        float gap = 12.f * t;
        float cancel_w = (inner_w - gap) * 0.33f;
        L->cancel = (HudRect){inner_x, act_y, cancel_w, launch_h};
        L->launch = (HudRect){inner_x + cancel_w + gap, act_y, inner_w - cancel_w - gap, launch_h};
    }
    // Narrow cards need the full last row for the cancel action below the part.
    for (int i = 0; i < 6; i++)
        if (L->cards[i].w < 190.f)
            L->part_box[i].h = fmaxf(0, L->part_box[i].h - 10);
}

void sf_hangar_part_boxes(int w, int h, HudRect boxes[6]) {
    if (w <= 0 || h <= 0) {
        memset(boxes, 0, sizeof(HudRect) * 6);
        return;
    }
    HangarLayout L;
    hangar_layout((float)w, (float)h, &L);
    for (int i = 0; i < 6; i++)
        boxes[i] = L.part_box[i];
}

int sf_test_part_box(int w, int h, int slot, Input *out) {
    if (!out || slot < 0 || slot >= 6) return 0;
    HudRect boxes[6];
    sf_hangar_part_boxes(w, h, boxes);
    HudRect b = boxes[slot];
    *out = (Input){.x = (int)lroundf(b.x + .5f * b.w), .y = (int)lroundf(b.y + .5f * b.h)};
    return b.w > 0 && b.h > 0;
}

int sf_hangar_slot(int w, int h, float px, float py) {
    if (w <= 0 || h <= 0)
        return -1;
    HangarLayout L;
    hangar_layout((float)w, (float)h, &L);
    for (int i = 0; i < 6; i++) {
        if (hit_rect(L.cards[i], px, py))
            return i;
    }
    if (hit_rect(L.launch, px, py))
        return 6;
    if (hit_rect(L.cancel, px, py))
        return 7;
    return -1;
}

static const char *event_label(int ev) {
    switch (ev) {
    case 1: return "METEOR DRIFT";
    case 2: return "BOUNTY HUNT";
    case 3: return "ION SURGE";
    case 4: return "HEAVY SIEGE";
    case 5: return "SWARM RUSH";
    default: return "";
    }
}

static int change_color(int stat) {
    switch (stat) {
    case 1: return 0x8EFF99;
    case 2: return CYAN;
    case 3: return PINK;
    case 4: case 5: case 7: return AMBER;
    case 6: return 0x90D8FF;
    default: return WHITE;
    }
}

// At fractional scales below one pixel the glyph grid loses entire strokes.
// Wrap long hardware and stat lines within the available rows.
static void card_caption(float x, float y, float width, float height, float scale, const char *label, int color) {
    float fit;
    for (;;) {
        if (!label || !label[0] || width <= 0.f) return;
        fit = width / span(label, 1.f);
        if (fit >= 1.f || height < 16.f) break;
        char line[64];
        int cut = SDL_min((int)((width + 1.f) / 6.f), (int)sizeof line - 1);
        cut = SDL_min(cut, (int)strlen(label));
        while (cut > 0 && label[cut] != ' ' && label[cut - 1] != '-') cut--;
        if (cut <= 0) break;
        memcpy(line, label, (size_t)cut);
        line[cut] = 0;
        text(x, y, 1.f, line, color);
        y += 9;
        height -= 9;
        label += cut;
        while (*label == ' ') label++;
    }
    text(x, y, fminf(fmaxf(1, scale), fit), label, color);
}

static void draw_ship_upgrade_bay(const FrameData *s, const char *sector, const char *change, const Marker *marks,
                                  size_t total) {
    char buf[128];
    HangarLayout L;
    hangar_layout(W, H, &L);
    float t = L.t;
    fade = SDL_clamp(s->panel, 0.f, 1.f);
    int ranks[6] = {
        s->upgrades & 15,
        s->upgrades2 & 15,
        (s->upgrades >> 4) & 15,
        (s->upgrades2 >> 4) & 15,
        (s->upgrades2 >> 8) & 15,
        (s->upgrades >> 8) & 15,
    };
    int total_ranks = ranks[0] + ranks[1] + ranks[2] + ranks[3] + ranks[4] + ranks[5];
    int pick = (s->upgrades2 >> 12) & 15;
    if (pick > 7) pick = 6;
    int bought_slot = (s->hangar_used > 0 && s->hangar_used <= 6) ? (s->hangar_used - 1) : -1;
    bool can_cancel = bought_slot >= 0;
    static const char *names[6] = {"WEAPONS", "SHIELD", "HULL", "NOVA STOCK", "NOVA BLAST", "THRUSTERS"};
    static const char *mounts[6] = {"WING PYLONS", "SIDE RAILS", "NOSE / TAIL", "WING BAYS", "DORSAL", "NOZZLES"};
    static const char *keys[6] = {"1", "2", "3", "4", "5", "6"};
    static const int cols[6] = {0x8EFF99, CYAN, PINK, AMBER, 0xFF8840, 0x70C8FF};
    static const int costs[4] = {75, 160, 280, 440};

    // 1. Orbital Dry-Dock 3D Showcase Viewport (left in landscape, top in portrait).
    HudRect b = L.bay;
    float corner = 18.f * t, ct = fmaxf(2.f, 2.2f * t);
    int focus_col = (pick < 6) ? cols[pick]
                  : (pick == 7 && can_cancel) ? AMBER
                  : (bought_slot >= 0 ? cols[bought_slot] : CYAN);
    // Crisp architectural outer hairline + glowing corner brackets framing the live 3D starfighter.
    rect(b.x, b.y, b.w, 1.f, 0x264476, 175);
    rect(b.x, b.y + b.h - 1.f, b.w, 1.f, 0x264476, 175);
    rect(b.x, b.y, 1.f, b.h, 0x264476, 175);
    rect(b.x + b.w - 1.f, b.y, 1.f, b.h, 0x264476, 175);
    rect(b.x, b.y, b.w, 34.f * t, 0x050B20, 208);
    rect(b.x, b.y, b.w, 2.f, focus_col, 240);
    rect(b.x, b.y, corner, ct, focus_col, 255);
    rect(b.x, b.y, ct, corner, focus_col, 255);
    rect(b.x + b.w - corner, b.y, corner, ct, focus_col, 255);
    rect(b.x + b.w - ct, b.y, ct, corner, focus_col, 255);
    rect(b.x, b.y + b.h - ct, corner, ct, focus_col, 240);
    rect(b.x, b.y + b.h - corner, ct, corner, focus_col, 240);
    rect(b.x + b.w - corner, b.y + b.h - ct, corner, ct, focus_col, 240);
    rect(b.x + b.w - ct, b.y + b.h - corner, ct, corner, focus_col, 240);

    const char *mk = total_ranks == 0 ? "STOCK MK.I"
                   : total_ranks <= 3 ? "STRIKER MK.II"
                   : total_ranks <= 7 ? "VANGUARD MK.III"
                   : total_ranks <= 11 ? "ACE MK.IV" : "APEX MK.V";
    text(b.x + 12.f * t, b.y + 10.f * t, fmaxf(1, 1.65f * t),
         b.w < 275 ? "VALKYRIE-IX" : "VALKYRIE-IX  //  DRY DOCK", WHITE);
    right(b.x + b.w - 12.f * t, b.y + 11.f * t, fmaxf(1, 1.32f * t), mk, focus_col);

    // Compact live Ship Telemetry Strip docked cleanly at the bottom of the 3D bay.
    float spec_h = L.portrait ? 34.f * t : 92.f * t;
    float sy = b.y + b.h - spec_h;

    // Projected 3D Hardpoint Blueprint Callout Pin (Marker kind 7) anchored directly to the hovered/installed part!
    for (size_t j = 0; j < total; j++) {
        if (marks[j].kind != 7) continue;
        int slot = marks[j].value & 15;
        int stage = (marks[j].value >> 4) & 15;
        bool installed_focus = (marks[j].value & 256) != 0;
        if (slot < 0 || slot >= 6) continue;
        int ccol = installed_focus ? AMBER : cols[slot];
        float hx = SDL_clamp(screen.left + marks[j].x * screen.unit, b.x + 16.f * t, b.x + b.w - 16.f * t);
        float hy = SDL_clamp(screen.top + marks[j].y * screen.unit, b.y + 42.f * t, sy - 18.f * t);
        const char *part_name = "";
        switch (slot) {
        case 0: part_name = stage == 0 ? "TWIN RAIL-CANNONS" : stage == 1 ? "QUAD BLASTERS + LANCE" : stage == 2 ? "PLASMA COIL BARRELS" : stage == 3 ? "5-WAY NOSE SUPERCHARGER" : "APEX WEAPONS MAXED"; break;
        case 1: part_name = stage == 0 ? "AEGIS EMITTER FINS" : stage == 1 ? "AEGIS PROJECTOR RAILS" : stage == 2 ? "WINGTIP AEGIS ARCS" : stage == 3 ? "DORSAL AEGIS CROWN" : "AEGIS MATRIX MAXED"; break;
        case 2: part_name = stage == 0 ? "STEALTH CANARDS + ARMOR" : stage == 1 ? "TWIN ACE V-TAILS" : stage == 2 ? "ACE V-TAIL BEACONS" : stage == 3 ? "APEX WINGLET TRIM" : "APEX AIRFRAME MAXED"; break;
        case 3: part_name = stage == 0 ? "WING NOVA PODS" : stage == 1 ? "DUAL WARHEAD RACKS" : stage == 2 ? "QUAD ORDNANCE ARRAY" : stage == 3 ? "RAPID SALVO HARNESS" : "NOVA BAY MAXED"; break;
        case 4: part_name = stage == 0 ? "DORSAL SUPERNOVA CORE" : stage == 1 ? "PLASMA CONTAINMENT RING" : stage == 2 ? "TWIN FUSION RINGS" : stage == 3 ? "SOLAR NOVA CROWN" : "SUPERNOVA MAXED"; break;
        default: part_name = stage == 0 ? "AFTERBURNER SHROUDS" : stage == 1 ? "OUTBOARD MACH BOOSTERS" : stage == 2 ? "MACH SHOCK CONES" : stage == 3 ? "5-NOZZLE OVERDRIVE" : "APEX THRUSTERS MAXED"; break;
        }
        const char *tag = installed_focus ? "INSTALLED // [X] TO CANCEL"
                        : stage == 0 ? "HOLO PREVIEW // LV1"
                        : stage == 1 ? "HOLO PREVIEW // LV2"
                        : stage == 2 ? "OVERCLOCK PREVIEW // LV3"
                        : stage == 3 ? "APEX PREVIEW // LV4"
                                     : "MAXED // BOLTED ON";
        float r = 5.5f * t;
        // Target diamond reticle right on the 3D hardpoint.
        strip(hx, hy - r, hx - r, hy, 0, 2.f * r, WHITE, ccol, 240);
        strip(hx - r, hy, hx, hy + r, 2.f * r, 0, ccol, 0x0A1A36, 240);
        if (!L.portrait) {
            float pu = fmaxf(1, 1.18f * t), tu = fmaxf(1, 0.96f * t);
            float bw = fmaxf(span(part_name, pu), span(tag, tu)) + 20.f * t;
            float bh = fmaxf(23, 35.f * t);
            bool on_right = (hx >= b.x + b.w * .48f);
            float bx = on_right ? (b.x + b.w - bw - 12.f * t) : (b.x + 12.f * t);
            float bay_mid_y = (b.y + 40.f * t + sy) * .5f;
            float by = (hy < bay_mid_y) ? (b.y + 46.f * t) : (sy - bh - 38.f * t);
            float lx1 = on_right ? bx : (bx + bw);
            float ly1 = by + bh * .5f;
            // Clean 2-segment crisp leader line from hardpoint diamond to corner callout card.
            float elbow_x = (hx + lx1) * .5f;
            float dx_a = elbow_x - hx, dy_a = ly1 - hy;
            if (fabsf(dx_a) > 1.f || fabsf(dy_a) > 1.f) {
                float len_a = sqrtf(dx_a * dx_a + dy_a * dy_a);
                float nx = -dy_a / len_a * 1.1f * t;
                strip(hx - nx, hy, elbow_x - nx, ly1, 2.2f * t, 2.2f * t, ccol, ccol, 225);
            }
            float h_x0 = fminf(elbow_x, lx1), h_w = fabsf(lx1 - elbow_x);
            if (h_w > 1.f) rect(h_x0, ly1 - 0.9f * t, h_w, 1.8f * t, ccol, 230);
            rect(bx, by, bw, bh, 0x051024, 238);
            rect(bx, by, 3.5f * t, bh, ccol, 255);
            rect(bx, by, bw, 1.f, ccol, 185);
            rect(bx, by + bh - 1.f, bw, 1.f, ccol, 155);
            text(bx + 9.f * t, by + .16f * bh, pu, part_name, WHITE);
            text(bx + 9.f * t, by + .56f * bh, tu, tag, (installed_focus || stage < 4) ? ccol : DIM);
        } else {
            float pu = fmaxf(1.0f, 1.04f * t), tu = fmaxf(1.0f, 1.00f * t);
            float bw = fminf(b.w * 0.48f, fmaxf(span(part_name, pu), span(tag, tu)) + 16.f * t);
            float bh = 30.f * t;
            float bx = b.x + b.w - bw - 8.f * t;
            float by = b.y + 39.f * t;
            rect(bx, by, bw, bh, 0x051024, 232);
            rect(bx, by, 3.f * t, bh, ccol, 255);
            rect(bx, by, bw, 1.f, ccol, 170);
            text(bx + 7.f * t, by + 4.f * t, fminf(pu, (bw - 12.f * t) / fmaxf(1.f, span(part_name, 1.f))), part_name, WHITE);
            text(bx + 7.f * t, by + 17.f * t, fminf(tu, (bw - 12.f * t) / fmaxf(1.f, span(tag, 1.f))), tag,
                 (installed_focus || stage < 4) ? ccol : DIM);
        }
    }

    rect(b.x, sy, b.w, spec_h, 0x050B20, 224);
    rect(b.x, sy, b.w, 1.5f, 0x2B4878, 225);
    int base_gun = SDL_clamp(ranks[0] + 1, 1, 5);
    if (L.portrait || t < .75f) {
        char shield[24] = "--", nova[32] = "--";
        if (s->max_shield) snprintf(shield, sizeof shield, "%d/%d", s->shield, s->max_shield);
        if (s->max_bombs) snprintf(nova, sizeof nova, "%d/%d", s->bombs, s->max_bombs);
        snprintf(buf, sizeof buf, b.w < 235 ? "HP%d/%d SHD%s GUN%d/%d NOVA%s" : "HP %d/%d  SHD %s  GUN %d/%d  NOVA %s",
                 s->lives, s->max_lives, shield, base_gun, s->max_gun, nova);
        float su = fminf(fmaxf(1, 1.32f * t), (b.w - 16.f * t) / span(buf, 1.f));
        center(b.x + b.w * .5f, sy + (spec_h - 7 * su) * .5f, su, buf, WHITE);
    } else {
        float col_w = (b.w - 28.f * t) / 3.f;
        float sx = b.x + 14.f * t;
        int cd_s = 8 - SDL_min(ranks[3], 4);
        const char *spec_lbl[6] = {"HULL", "SHIELD", "WEAPONS", "NOVA", "BLAST", "THRUST"};
        char spec_val[6][24];
        snprintf(spec_val[0], sizeof spec_val[0], "%d/%d", s->lives, s->max_lives);
        if (s->max_shield > 0) snprintf(spec_val[1], sizeof spec_val[1], "%d/%d", s->shield, s->max_shield);
        else snprintf(spec_val[1], sizeof spec_val[1], "NONE");
        snprintf(spec_val[2], sizeof spec_val[2], "LV%d/5", base_gun);
        if (s->max_bombs > 0) snprintf(spec_val[3], sizeof spec_val[3], "%d/%d %dS", s->bombs, s->max_bombs, cd_s);
        else snprintf(spec_val[3], sizeof spec_val[3], "NONE");
        snprintf(spec_val[4], sizeof spec_val[4], ranks[3] == 0 ? "LOCKED" : (ranks[4] >= 4 ? "FULL" : "%dC"), s->bomb_radius);
        snprintf(spec_val[5], sizeof spec_val[5], "+%d%%", ranks[5] * 12);
        int cur_pips[6] = {s->lives, s->shield, base_gun, s->bombs, ranks[4], ranks[5]};
        int cap_pips[6] = {s->max_lives, s->max_shield, 5, s->max_bombs, 4, 4};
        int max_pips[6] = {5, 4, 5, 4, 4, 4};
        int spec_col[6] = {PINK, CYAN, 0x8EFF99, AMBER, 0xFF8840, 0x70C8FF};
        static const int stat_map[6] = {3, 2, 1, 4, 5, 6};
        for (int k = 0; k < 6; k++) {
            float rx = sx + (k % 3) * col_w;
            float ry = sy + 12.f * t + (k / 3) * 39.f * t;
            bool hi = (s->change_left > 0 && s->change_stat == stat_map[k]);
            if (hi) rect(rx - 4.f * t, ry - 3.f * t, col_w - 6.f * t, 33.f * t, spec_col[k], 55);
            text(rx, ry, 1.08f * t, spec_lbl[k], hi ? WHITE : DIM);
            right(rx + col_w - 14.f * t, ry, 1.15f * t, spec_val[k], hi ? WHITE : spec_col[k]);
            float bar_w = col_w - 14.f * t;
            float gap = 3.f * t;
            float seg_w = (bar_w - gap * (max_pips[k] - 1)) / (float)max_pips[k];
            for (int p_i = 0; p_i < max_pips[k]; p_i++) {
                int pcol = p_i < cur_pips[k] ? spec_col[k]
                         : p_i < cap_pips[k] ? 0x2B4468
                                             : 0x121C32;
                rect(rx + p_i * (seg_w + gap), ry + 14.f * t, seg_w, 6.5f * t, pcol, 245);
            }
        }
    }
    if (s->change_left > 0 && change[0]) {
        float c_env = s->reduced_motion ? 1.f : ease_back_out((110.f - (float)s->change_left) / 14.f);
        float c_alpha = SDL_clamp((float)s->change_left / 22.f, 0.f, 1.f);
        float prev_fade = fade;
        fade = prev_fade * c_alpha;
        int ccol = change_color(s->change_stat);
        if (L.portrait) {
            float cu_p = fmaxf(1.0f, 1.04f * t);
            float cw = fminf(b.w * 0.47f, span(change, cu_p) + 18.f * t);
            float cx = b.x + 8.f * t;
            float cy = b.y + 39.f * t;
            rect(cx, cy, cw, 22.f * t, 0x061428, 236);
            rect(cx, cy, 3.f * t, 22.f * t, ccol, 255);
            text(cx + 8.f * t, cy + 7.f * t, fminf(cu_p, (cw - 14.f * t) / fmaxf(1.f, span(change, 1.f))), change, ccol);
        } else {
            float cu = fmaxf(1, 1.32f * t);
            float cw = fminf(b.w - 16.f * t, span(change, cu) + 26.f * t);
            float cx = b.x + (b.w - cw) * .5f;
            float cy = sy - 30.f * t - (1.f - c_env) * 8.f * t;
            rect(cx, cy, cw, 24.f * t, 0x061428, 236);
            rect(cx, cy, 3.f * t, 24.f * t, ccol, 255);
            center(b.x + b.w * .5f, cy + 5.f * t, fminf(cu, (cw - 14.f * t) / span(change, 1.f)), change, ccol);
        }
        fade = prev_fade;
    }

    // 2. Right/Lower Upgrade Console Panel — painted around the 6 card slots so live 3D part boxes stay transparent!
    HudRect p = L.panel;
    float gx0 = L.cards[0].x, gx1 = L.cards[1].x + L.cards[1].w;
    float gy0 = L.cards[0].y, gy1 = L.cards[5].y + L.cards[5].h;
    float col_gx0 = L.cards[0].x + L.cards[0].w, col_gx1 = L.cards[1].x;
    rect(p.x, p.y, p.w, gy0 - p.y, 0x050B20, 240);
    rect(p.x, gy1, p.w, p.y + p.h - gy1, 0x050B20, 240);
    rect(p.x, gy0, gx0 - p.x, gy1 - gy0, 0x050B20, 240);
    rect(gx1, gy0, p.x + p.w - gx1, gy1 - gy0, 0x050B20, 240);
    for (int row = 0; row < 3; row++) {
        HudRect rc = L.cards[row * 2];
        rect(col_gx0, rc.y, col_gx1 - col_gx0, rc.h, 0x050B20, 240);
        if (row < 2) {
            float ry0 = rc.y + rc.h;
            float ry1 = L.cards[(row + 1) * 2].y;
            rect(gx0, ry0, gx1 - gx0, ry1 - ry0, 0x050B20, 240);
        }
    }
    rect(p.x, p.y, p.w, 3.f, CYAN, 245);
    rect(p.x, p.y + p.h - 2.f, p.w, 2.f, 0x2F5288, 220);
    rect(p.x, p.y, 2.f, p.h, 0x2F5288, 220);
    rect(p.x + p.w - 2.f, p.y, 2.f, p.h, 0x2F5288, 220);

    float tx = p.x + (L.portrait ? 14.f : 20.f) * t;
    float ty = p.y + (L.portrait ? 11.f : 16.f) * t;
    text(tx, ty, (L.portrait ? 2.15f : 2.55f) * t, "SHIP UPGRADE BAY", WHITE);
    if (p.w < 500)
        snprintf(buf, sizeof buf, "NEXT: LV %02d  //  %s", s->sector, sector);
    else
        snprintf(buf, sizeof buf, "NEXT: LV %02d/100  %s  //  %s", s->sector, sector,
                 can_cancel ? "INSTALLED (CANCELABLE)" : (s->hangar_used ? "DOCK UPGRADE USED" : "1 UPGRADE / DOCK"));
    float sub_u = fminf(fmaxf(1, (L.portrait ? 1.05f : 1.22f) * t),
                        (p.w - 150.f * t) / fmaxf(1.f, span(buf, 1.f)));
    text(tx, ty + (L.portrait ? 22.f : 28.f) * t, sub_u, buf, s->hangar_used ? AMBER : CYAN);

    // Prominent Earned Credits Wallet Pill on top-right of the console.
    snprintf(buf, sizeof buf, "%d CR", s->credits);
    float cu = (L.portrait ? 1.85f : 2.25f) * t;
    float cw_pill = span(buf, cu) + 22.f * t;
    float px_pill = p.x + p.w - cw_pill - (L.portrait ? 14.f : 20.f) * t;
    float py_pill = ty - 2.f * t;
    float ch_pill = (L.portrait ? 30.f : 38.f) * t;
    rect(px_pill, py_pill, cw_pill, ch_pill, 0x1A1405, 242);
    rect(px_pill, py_pill, 3.5f * t, ch_pill, AMBER, 255);
    rect(px_pill, py_pill, cw_pill, 1.5f, AMBER, 175);
    rect(px_pill, py_pill + ch_pill - 1.5f, cw_pill, 1.5f, AMBER, 175);
    center(px_pill + cw_pill * .5f + 2.f * t, py_pill + (ch_pill - 7.f * cu) * .5f, cu, buf, AMBER);

    // 6 Sleek Clickable Upgrade Modules (2x3 grid): Name + Cost + Rank Pips + Hardware Module + Live 3D Part Preview!
    float card_pulse = s->reduced_motion ? .5f : (.5f + .5f * sinf(s->clock * 7.f));
    for (int i = 0; i < 6; i++) {
        HudRect c = L.cards[i];
        HudRect pb = L.part_box[i];
        int lv = ranks[i];
        bool sel = (pick == i);
        bool is_inst = (bought_slot == i);
        bool afford = ((s->upg_afford >> i) & 1) != 0;
        bool service = !is_inst && ((s->upg_afford >> (i + 6)) & 1) != 0;
        int accent = cols[i];
        int bg = is_inst ? (sel ? 0x182848 : 0x11203B) : (sel ? 0x11234D : (afford ? 0x091430 : 0x070D1F));
        int border = is_inst ? AMBER : (sel ? accent : (afford ? 0x35588E : 0x1D2B46));
        rect_around(c, pb, bg, 242);
        rect(c.x, c.y, (sel || is_inst) ? 4.5f * t : 3.f * t, c.h,
             is_inst ? AMBER : ((lv >= 4 && !service) ? 0x4A5E82 : accent),
             (sel || is_inst) ? 255 : (afford ? 225 : 100));
        rect(c.x, c.y, c.w, (sel || is_inst) ? 2.f : 1.f, border, (sel || is_inst) ? 255 : 185);
        rect(c.x, c.y + c.h - ((sel || is_inst) ? 2.f : 1.f), c.w, (sel || is_inst) ? 2.f : 1.f, border, (sel || is_inst) ? 255 : 185);
        rect(c.x + c.w - ((sel || is_inst) ? 2.f : 1.f), c.y, (sel || is_inst) ? 2.f : 1.f, c.h, border, (sel || is_inst) ? 255 : 185);

        float ix = c.x + 12.f * t;
        float iy = c.y + 9.f * t;
        rect(ix, iy, 17.f * t, 17.f * t, is_inst ? AMBER : (sel ? accent : 0x162444), 245);
        float key_u = fmaxf(1, 1.35f * t);
        center(ix + 8.5f * t, iy + 8.5f * t - 3.5f * key_u, key_u, keys[i], (sel || is_inst) ? DARK : WHITE);
        static const char *short_names[] = {"GUNS", "SHIELD", "HULL", "NOVA", "BLAST", "THRUST"};
        text(ix + 23.f * t, iy + 2.5f * t, fmaxf(1, (L.portrait ? 1.40f : 1.68f) * t),
             c.w < 150 ? short_names[i] : names[i], (sel || is_inst) ? WHITE : accent);

        int cost = 0;
        if (lv < 4) cost = costs[lv];
        else if (service) cost = (i == 1) ? 60 : (i == 2) ? 100 : 75;
        bool locked_blast = (i == 4 && ranks[3] == 0);
        bool used_dock = (s->hangar_used != 0 && lv < 4 && !service);
        if (is_inst) {
            float cpu = fmaxf(1, (L.portrait ? 1.02f : 1.15f) * t);
            float pill_w = span("INSTALLED", cpu) + 10.f * t;
            float pill_x = c.x + c.w - pill_w - 8.f * t;
            rect(pill_x, iy + 0.5f * t, pill_w, 16.f * t, 0x261C06, 242);
            center(pill_x + pill_w * .5f, iy + 4.f * t, cpu, "INSTALLED", AMBER);
        } else if (locked_blast) {
            right(c.x + c.w - 10.f * t, iy + 3.5f * t, fmaxf(1, (L.portrait ? 1.08f : 1.20f) * t), "LOCKED", 0xB07888);
        } else if (used_dock) {
            right(c.x + c.w - 10.f * t, iy + 3.5f * t, fmaxf(1, (L.portrait ? 1.02f : 1.12f) * t), "NEXT DOCK", 0x829FC5);
        } else if (cost > 0) {
            snprintf(buf, sizeof buf, "%d CR", cost);
            float cpu = fmaxf(1, (L.portrait ? 1.18f : 1.32f) * t);
            float pill_w = span(buf, cpu) + 10.f * t;
            float pill_x = c.x + c.w - pill_w - 8.f * t;
            rect(pill_x, iy + 0.5f * t, pill_w, 16.f * t, afford ? 0x221A07 : 0x1C1018, 235);
            center(pill_x + pill_w * .5f, iy + 3.5f * t, cpu, buf, afford ? AMBER : 0x8A5262);
        } else {
            right(c.x + c.w - 10.f * t, iy + 3.5f * t, fmaxf(1, (L.portrait ? 1.18f : 1.32f) * t), "MAX", 0x6280A8);
        }

        // Frame the recessed live 3D Hardware Part Viewport on the right side of the card!
        float text_w = (pb.w > 0.f) ? fmaxf(60.f * t, pb.x - ix - 8.f * t) : (c.w - 22.f * t);
        if (pb.w > 0.f && pb.h > 0.f) {
            int pb_col = is_inst ? AMBER : (sel ? accent : (locked_blast ? 0x42384C : 0x35588E));
            float brk = fminf(8.f * t, pb.w * 0.22f);
            float bt = fmaxf(1.5f, 1.6f * t);
            rect(pb.x, pb.y, pb.w, 1.f, pb_col, 165);
            rect(pb.x, pb.y + pb.h - 1.f, pb.w, 1.f, pb_col, 165);
            rect(pb.x, pb.y, 1.f, pb.h, pb_col, 165);
            rect(pb.x + pb.w - 1.f, pb.y, 1.f, pb.h, pb_col, 165);
            rect(pb.x, pb.y, brk, bt, pb_col, 250);
            rect(pb.x, pb.y, bt, brk, pb_col, 250);
            rect(pb.x + pb.w - brk, pb.y, brk, bt, pb_col, 250);
            rect(pb.x + pb.w - bt, pb.y, bt, brk, pb_col, 250);
            rect(pb.x, pb.y + pb.h - bt, brk, bt, pb_col, 240);
            rect(pb.x, pb.y + pb.h - brk, bt, brk, pb_col, 240);
            rect(pb.x + pb.w - brk, pb.y + pb.h - bt, brk, bt, pb_col, 240);
            rect(pb.x + pb.w - bt, pb.y + pb.h - brk, bt, brk, pb_col, 240);
            const char *ptag = is_inst ? "BOLTED" : locked_blast ? "LOCKED" : lv >= 4 ? "MAX" : pb.w < 46 ? "PART" : "3D PART";
            float tag_h = fmaxf(10, 13.f * t);
            rect(pb.x + 1.f, pb.y + pb.h - tag_h, pb.w - 2.f, tag_h - 1.f, 0x050C1C, 215);
            float ptu = fminf(fmaxf(1.0f, 1.02f * t), (pb.w - 8.f * t) / fmaxf(1.f, span(ptag, 1.f)));
            center(pb.x + pb.w * .5f, pb.y + pb.h - tag_h + (tag_h - 7.f * ptu) * .5f, ptu, ptag, is_inst ? AMBER : (sel ? accent : 0x8EB0D8));
        }

        // 4 Thick Slotted Rank Pips constrained to the left text column (never touching 3D part viewport).
        float pip_y = iy + 24.f * t;
        float pip_gap = 4.f * t;
        float pip_w = (text_w - pip_gap * 3.f) * .25f;
        float pip_h = (L.portrait ? 5.5f : 7.5f) * t;
        for (int k = 0; k < 4; k++) {
            int pcol = k < lv ? (is_inst && k == lv - 1 ? blend(AMBER, WHITE, .25f * card_pulse) : accent)
                     : (k == lv && afford) ? blend(0x22365A, accent, .30f + .35f * card_pulse)
                                           : 0x1A2740;
            rect(ix + k * (pip_w + pip_gap), pip_y, pip_w, pip_h, pcol, 248);
        }

        // Visual Hardware Module line (what physically bolts onto the ship!).
        int show_lv = (is_inst && lv > 0) ? (lv - 1) : lv;
        const char *hw = "";
        switch (i) {
        case 0: hw = show_lv == 0 ? "+ TWIN RAIL-CANNONS" : show_lv == 1 ? "+ QUAD BLASTERS + LANCE" : show_lv == 2 ? "+ PLASMA COIL BARRELS" : show_lv == 3 ? "+ 5-WAY SUPERCHARGER" : "WEAPONS MAXED"; break;
        case 1: hw = show_lv == 0 ? "+ AEGIS EMITTER FINS" : show_lv == 1 ? "+ AEGIS PROJECTOR RAILS" : show_lv == 2 ? "+ WINGTIP AEGIS ARCS" : show_lv == 3 ? "+ DORSAL AEGIS CROWN" : service ? "FIELD RECHARGE READY" : "SHIELD BAY MAXED"; break;
        case 2: hw = show_lv == 0 ? "+ STEALTH CANARDS + ARMOR" : show_lv == 1 ? "+ TWIN ACE V-TAILS" : show_lv == 2 ? "+ ACE V-TAIL BEACONS" : show_lv == 3 ? "+ APEX WINGLET TRIM" : service ? "HULL REPAIR READY" : "HULL FRAME MAXED"; break;
        case 3: hw = show_lv == 0 ? "+ WING NOVA PODS" : show_lv == 1 ? "+ DUAL WARHEAD RACKS" : show_lv == 2 ? "+ QUAD ORDNANCE ARRAY" : show_lv == 3 ? "+ RAPID SALVO HARNESS" : service ? "ORDNANCE RELOAD READY" : "NOVA BAY MAXED"; break;
        case 4: hw = locked_blast ? "INSTALL NOVA STOCK FIRST" : show_lv == 0 ? "+ DORSAL SUPERNOVA CORE" : show_lv == 1 ? "+ PLASMA CONTAINMENT RING" : show_lv == 2 ? "+ TWIN FUSION RINGS" : show_lv == 3 ? "+ SOLAR NOVA CROWN" : "SUPERNOVA MAXED"; break;
        default: hw = show_lv == 0 ? "+ AFTERBURNER SHROUDS" : show_lv == 1 ? "+ OUTBOARD MACH BOOSTERS" : show_lv == 2 ? "+ MACH SHOCK CONES" : show_lv == 3 ? "+ 5-NOZZLE OVERDRIVE" : "ENGINES MAXED"; break;
        }
        // Concrete Stat Delta line matching world.blood!
        const char *delta = "";
        switch (i) {
        case 0:
            delta = show_lv == 0 ? "RAPID SINGLE  + CADENCE" : show_lv == 1 ? "TWIN SHOT  + WING BARRELS"
                  : show_lv == 2 ? "TRI-SHOT SPREAD  + COILS" : show_lv == 3 ? "UNLOCK 5-WAY BARRAGE" : "5-WAY + MAX CADENCE";
            break;
        case 1:
            delta = show_lv == 0 ? "UNLOCK SHIELD 0->1 (COLLECT)" : show_lv == 1 ? "SHIELD CAP 1->2  (COLLECT)"
                  : show_lv == 2 ? "SHIELD CAP 2->3  (COLLECT)" : show_lv == 3 ? "CAP 3->4 + CLEAR AUTO-CHG"
                  : service ? "RESTORE FULL SHIELD" : "AUTO-RECHARGE ACTIVE";
            break;
        case 2:
            delta = show_lv == 0 ? "MAX HULL +1  + REPAIR" : show_lv == 1 ? "MAX HULL +1  + REPAIR"
                  : show_lv == 2 ? "MAX HULL +1  + RESPAWN SHD"
                  : show_lv == 3 ? (s->difficulty != 0 ? "MAX HULL +1  + AUTO-REPAIR" : "BOSS AUTO-REPAIR + REPAIR")
                  : service ? "REPAIR +1 HULL" : "BOSS AUTO-REPAIR ACTIVE";
            break;
        case 3:
            delta = show_lv == 0 ? "UNLOCK NOVA 0->1 (COLLECT)" : show_lv == 1 ? "NOVA CAP 1->2  / CD 6S"
                  : show_lv == 2 ? "NOVA CAP 2->3  / CD 5S" : show_lv == 3 ? "NOVA CAP 3->4  / CD 4S"
                  : service ? "LOAD +1 NOVA BOMB" : "4 BOMBS / 4S COOLDOWN";
            break;
        case 4:
            delta = locked_blast ? "REQUIRES NOVA STOCK LV1"
                  : show_lv == 0 ? "RADIUS 16->24C  / DMG 16" : show_lv == 1 ? "RADIUS 24->34C  / DMG 20"
                  : show_lv == 2 ? "RADIUS 34->46C  / DMG 24" : show_lv == 3 ? "FULL-SCREEN NOVA / DMG 28" : "FULL-SCREEN / DMG 28";
            break;
        default:
            delta = show_lv < 4 ? "+12% SPEED  /  +15% DRIVE" : "+48% SPEED / +60% DRIVE";
            break;
        }
        float desc_y = pip_y + pip_h + (L.portrait ? 8.f : 10.f) * t;
        float row_h = (c.y + c.h - fmaxf(10, 18 * t) - desc_y) * .5f;
        int hw_col = is_inst ? WHITE : (lv >= 4 && !service) ? 0x829FC5
                   : afford ? blend(accent, WHITE, .22f) : blend(accent, 0x3A4A68, .44f);
        bool tight = row_h < 17.f || text_w < 100;
        if (text_w < 100 && strncmp(delta, "UNLOCK ", 7) == 0) delta += 7;
        if (!tight)
            card_caption(ix, desc_y, text_w, row_h, (L.portrait ? 1.06f : 1.18f) * t, hw, hw_col);
        float delta_y = desc_y + (tight ? 0 : fminf(row_h, fmaxf(19.f, 17.f * t)));
        card_caption(ix, delta_y, text_w, tight ? row_h * 2 : row_h, (L.portrait ? 1.f : 1.08f) * t, delta,
                     (afford || is_inst) ? WHITE : 0x97ACCA);
        if (c.h >= 84.f * t) {
            if (is_inst) {
                const char *undo_hint = "CLICK / [X] CANCEL";
                float room = c.w < 190 ? c.w - 18 * t : text_w;
                float uhu = fminf(fmaxf(1.0f, 1.05f * t), room / span(undo_hint, 1.f));
                text(ix, c.y + c.h - fmaxf(10, (L.portrait ? 15.f : 17.f) * t), uhu, undo_hint, AMBER);
            } else {
                snprintf(buf, sizeof buf, "MOUNT: %s", mounts[i]);
                float room = c.w < 190 ? c.w - 18 * t : text_w;
                float mhu = fminf(fmaxf(1.0f, 1.02f * t), room / span(buf, 1.f));
                text(ix, c.y + c.h - fmaxf(10, (L.portrait ? 15.f : 17.f) * t), mhu, buf, sel ? CYAN : 0x6E8CB6);
            }
        }
    }

    // Bottom Action Row: Clickable CANCEL Button (slot 7) + LAUNCH Button (slot 6) + unified control footer!
    float pulse = s->reduced_motion ? .5f : (.5f + .5f * sinf(s->clock * 8.f));
    HudRect cb = L.cancel;
    bool csel = (pick == 7 && can_cancel);
    int cfill = can_cancel ? (csel ? blend(AMBER, WHITE, .22f * pulse) : 0x261708) : 0x0B1122;
    int cedge = can_cancel ? (csel ? WHITE : AMBER) : 0x253552;
    rect(cb.x, cb.y, cb.w, cb.h, cfill, 245);
    rect(cb.x, cb.y, cb.w, csel ? 3.f : 2.f, cedge, can_cancel ? 255 : 175);
    rect(cb.x, cb.y + cb.h - 2.f, cb.w, 2.f, cedge, can_cancel ? 225 : 150);
    const char *clbl = can_cancel ? "[X] CANCEL" : (s->hangar_used < 0 ? "LOCKED" : "NO INSTALL");
    float clu = fminf(fmaxf(1, (L.portrait ? 1.38f : 1.62f) * t), (cb.w - 14.f * t) / span(clbl, 1.f));
    center(cb.x + cb.w * .5f, cb.y + (cb.h - 7.f * clu) * .5f, clu, clbl,
           can_cancel ? (csel ? DARK : AMBER) : 0x4E6282);

    HudRect lb = L.launch;
    bool lsel = (pick == 6);
    int lfill = s->ready ? (lsel ? blend(CYAN, WHITE, .22f * pulse) : 0x10284E) : 0x121A2C;
    rect(lb.x, lb.y, lb.w, lb.h, lfill, 245);
    rect(lb.x, lb.y, lb.w, lsel ? 3.f : 2.f, s->ready ? CYAN : 0x3C4B68, 255);
    rect(lb.x, lb.y + lb.h - 2.f, lb.w, 2.f, s->ready ? CYAN : 0x3C4B68, 225);
    snprintf(buf, sizeof buf, "LAUNCH SECTOR %02d  >>>", s->sector);
    float lu = fminf(fmaxf(1, (L.portrait ? 1.62f : 1.98f) * t), (lb.w - 16.f * t) / span(buf, 1.f));
    center(lb.x + lb.w * .5f, lb.y + (lb.h - 7.f * lu) * .5f, lu, buf,
           s->ready ? (lsel ? DARK : WHITE) : 0x586888);
    const char *footer = p.w < 400 ? "[SPACE] BUY/CONFIRM   [L] LAUNCH"
                                    : "[1-6] INSTALL   [SPACE] BUY/CONFIRM   [X] CANCEL   [L] LAUNCH";
    float fu = fminf(fmaxf(1, 1.16f * t), (p.w - 28.f * t) / span(footer, 1.f));
    center(p.x + p.w * .5f, p.y + p.h - fmaxf(9, (L.portrait ? 15.f : 14.f) * t), fu, footer, 0x93B4DE);
    fade = 1.f;
}

typedef struct {
    bool portrait;
    float t;
    HudRect bay, panel, tabs[4], up, down, rows[8], action, back;
} CatalogLayout;

static void catalog_layout(float w, float h, CatalogLayout *L) {
    L->portrait = sf_hangar_is_portrait(w, h);
    if (L->portrait) {
        float t = fminf(h / 920.f, w / 580.f);
        L->t = t;
        float pad = 16.f * t;
        float bay_h = h * 0.36f;
        L->bay = (HudRect){pad, pad, w - pad * 2.f, bay_h - pad};
        float py = bay_h + 6.f * t;
        float ph = h - py - pad;
        L->panel = (HudRect){pad, py, w - pad * 2.f, ph};
        float ix = L->panel.x + 14.f * t;
        float iw = L->panel.w - 28.f * t;
        float tg = 8.f * t;
        float tw = (iw - tg * 3.f) * .25f;
        float tab_h = 34.f * t;
        for (int i = 0; i < 4; i++)
            L->tabs[i] = (HudRect){ix + i * (tw + tg), L->panel.y + 12.f * t, tw, tab_h};
        float hdr_y = L->panel.y + 54.f * t;
        float nav_w = 34.f * t, nav_h = 24.f * t;
        L->down = (HudRect){ix + iw - nav_w, hdr_y, nav_w, nav_h};
        L->up = (HudRect){ix + iw - nav_w * 2.f - 6.f * t, hdr_y, nav_w, nav_h};
        float list_y = hdr_y + 30.f * t;
        float bot_h = 44.f * t;
        float list_h = fmaxf(120.f * t, L->panel.y + L->panel.h - list_y - bot_h - 32.f * t);
        float rg = 5.f * t;
        float rh = (list_h - rg * 7.f) / 8.f;
        for (int i = 0; i < 8; i++)
            L->rows[i] = (HudRect){ix, list_y + i * (rh + rg), iw, rh};
        float by = L->panel.y + L->panel.h - bot_h - 22.f * t;
        float bw = (iw - 10.f * t) * 0.62f;
        L->action = (HudRect){ix, by, bw, bot_h};
        L->back = (HudRect){ix + bw + 10.f * t, by, iw - bw - 10.f * t, bot_h};
    } else {
        float t = fminf(h / 700.f, w / 1220.f);
        L->t = t;
        float pad = 26.f * t;
        float bay_w = (w - pad * 3.f) * 0.44f;
        float pan_w = (w - pad * 3.f) * 0.56f;
        float box_h = fminf(h - pad * 2.f, 646.f * t);
        float box_y = (h - box_h) * .5f;
        L->bay = (HudRect){pad, box_y, bay_w, box_h};
        L->panel = (HudRect){pad * 2.f + bay_w, box_y, pan_w, box_h};
        float ix = L->panel.x + 20.f * t;
        float iw = L->panel.w - 40.f * t;
        float tg = 10.f * t;
        float tw = (iw - tg * 3.f) * .25f;
        float tab_h = 38.f * t;
        for (int i = 0; i < 4; i++)
            L->tabs[i] = (HudRect){ix + i * (tw + tg), L->panel.y + 16.f * t, tw, tab_h};
        float hdr_y = L->panel.y + 66.f * t;
        float nav_w = 38.f * t, nav_h = 26.f * t;
        L->down = (HudRect){ix + iw - nav_w, hdr_y, nav_w, nav_h};
        L->up = (HudRect){ix + iw - nav_w * 2.f - 8.f * t, hdr_y, nav_w, nav_h};
        float list_y = hdr_y + 34.f * t;
        float bot_h = 48.f * t;
        float list_h = fmaxf(160.f * t, L->panel.y + L->panel.h - list_y - bot_h - 40.f * t);
        float rg = 6.f * t;
        float rh = (list_h - rg * 7.f) / 8.f;
        for (int i = 0; i < 8; i++)
            L->rows[i] = (HudRect){ix, list_y + i * (rh + rg), iw, rh};
        float by = L->panel.y + L->panel.h - bot_h - 26.f * t;
        float bw = (iw - 12.f * t) * 0.64f;
        L->action = (HudRect){ix, by, bw, bot_h};
        L->back = (HudRect){ix + bw + 12.f * t, by, iw - bw - 12.f * t, bot_h};
    }
}

int sf_catalog_slot(int w, int h, float px, float py) {
    if (w <= 0 || h <= 0)
        return -1;
    CatalogLayout L;
    catalog_layout((float)w, (float)h, &L);
    for (int i = 0; i < 4; i++)
        if (hit_rect(L.tabs[i], px, py))
            return i;
    for (int i = 0; i < 8; i++)
        if (hit_rect(L.rows[i], px, py))
            return 10 + i;
    if (hit_rect(L.up, px, py))
        return 20;
    if (hit_rect(L.down, px, py))
        return 21;
    if (hit_rect(L.action, px, py))
        return 30;
    if (hit_rect(L.back, px, py))
        return 31;
    return -1;
}

static const char *catalog_list_label(int tab, int idx) {
    static const char *ship_names[15] = {
        "VALKYRIE-IX STOCK MK.I",      "WEAPONS LV1: RAPID SINGLE",  "WEAPONS LV2: TWIN SHOT",
        "WEAPONS LV4: 5-WAY APEX",     "SHIELD LV1: AEGIS FINS",     "SHIELD LV4: AEGIS MATRIX",
        "HULL LV1: STEALTH CANARDS",   "HULL LV4: ACE DREADNOUGHT",  "NOVA STOCK: WING PODS",
        "NOVA BLAST: SUPERNOVA CORE",  "THRUSTERS LV1: SHROUDS",     "THRUSTERS LV4: 5-NOZZLE MACH",
        "VALKYRIE-IX APEX MK.V",       "PICKUP: TEMP GUN BOOST",     "PICKUP: SHIELD + NOVA PODS",
    };
    static const char *enemy_names[23] = {
        "SCOUT",                  "WEAVER",                   "DART",
        "VIPER",                  "STRIKER",                  "GUNNER",
        "CRUISER",                "BOMBER",                   "BULWARK",
        "ROCKET GUNSHIP",         "CANYON TURRET",            "ASTEROID OUTPOST",
        "ROCKET SILO",            "HOMING MISSILE",           "ASTEROID + CRYSTAL ORE",
        "BOSS: IRON WARDEN",      "BOSS: VOID HIVE",          "BOSS: DREADNOUGHT",
        "BOSS: FOUNDRY LORD",     "BOSS: MANTA CARRIER",      "BOSS: THE ARCHITECT",
        "BOSS WING TURRET",       "BOSS SHIELD / PLASMA POD",
    };
    static const char *sound_names[24] = {
        "PLAYER GUN",      "ARMOR HIT",       "SMALL BLAST",    "MEDIUM BLAST",
        "LARGE BLAST",     "BOSS HIT",        "BOSS BREAKUP",   "NOVA BOMB",
        "SHIELD ABSORB",   "HULL DAMAGE",     "SHIP LOST",      "GUN UPGRADE",
        "SHIELD UPGRADE",  "BOMB UPGRADE",    "EXTRA / MEDAL",  "ENEMY FIRE",
        "BOSS WARNING",    "SECTOR CLEAR",    "GAME OVER",      "LAUNCH",
        "WINGTIP GRAZE",   "OVERDRIVE BREAK", "BOSS CHARGE",    "BOSS MEGA BEAM",
    };
    static const char *track_names[10] = {
        "AMIGA CRUISE // TITLE",        "AMIGA CRUISE // CRUISE SECTOR",
        "AMIGA CRUISE // FOUNDRY DRIVE","AMIGA CRUISE // CRYO DRIFT",
        "AMIGA CRUISE // HIGH INTENSITY","AMIGA CRUISE // BOSS RED ALERT",
        "CHILLWAVE // TITLE",           "CHILLWAVE // NEBULA FLIGHT",
        "CHILLWAVE // OVERDRIVE PULSE", "CHILLWAVE // BOSS RED ALERT",
    };
    if (tab == 0) return ship_names[SDL_clamp(idx, 0, 14)];
    if (tab == 1) return enemy_names[SDL_clamp(idx, 0, 22)];
    if (tab == 2) return sound_names[SDL_clamp(idx, 0, 23)];
    return track_names[SDL_clamp(idx, 0, 9)];
}

static void draw_asset_catalog(const FrameData *s, const char *item_title, const char *item_sub,
                               const char *spec1, const char *spec2, const char *action_hint) {
    char buf[128];
    CatalogLayout L;
    catalog_layout(W, H, &L);
    float t = L.t;
    int tab = SDL_clamp(s->sector, 0, 3);
    int sel = SDL_max(s->step, 0);
    int count = SDL_max(s->best_sector, 1);
    if (sel >= count) sel = count - 1;
    static const char *tab_names[4] = {"SHIP", "ENEMIES", "SOUNDS", "SOUNDTRACK"};
    static const char *tab_short[4] = {"1 SHIP", "2 ENEMIES", "3 SOUNDS", "4 OST"};
    static const int tab_cols[4] = {CYAN, PINK, 0x8EFF99, AMBER};
    int accent = tab_cols[tab];
    if (tab == 3 && s->boss) accent = 0xFF4252;

    // 1. Left/Top 3D Asset Showcase Bay.
    HudRect b = L.bay;
    float corner = 18.f * t, ct = fmaxf(2.f, 2.2f * t);
    rect(b.x, b.y, b.w, 1.f, 0x264476, 175);
    rect(b.x, b.y + b.h - 1.f, b.w, 1.f, 0x264476, 175);
    rect(b.x, b.y, 1.f, b.h, 0x264476, 175);
    rect(b.x + b.w - 1.f, b.y, 1.f, b.h, 0x264476, 175);
    rect(b.x, b.y, b.w, 34.f * t, 0x050B20, 212);
    rect(b.x, b.y, b.w, 2.f, accent, 245);
    rect(b.x, b.y, corner, ct, accent, 255);
    rect(b.x, b.y, ct, corner, accent, 255);
    rect(b.x + b.w - corner, b.y, corner, ct, accent, 255);
    rect(b.x + b.w - ct, b.y, ct, corner, accent, 255);
    rect(b.x, b.y + b.h - ct, corner, ct, accent, 240);
    rect(b.x, b.y + b.h - corner, ct, corner, accent, 240);
    rect(b.x + b.w - corner, b.y + b.h - ct, corner, ct, accent, 240);
    rect(b.x + b.w - ct, b.y + b.h - corner, ct, corner, accent, 240);
    text(b.x + 12.f * t, b.y + 10.f * t, 1.58f * t, "STARFALL  //  ASSET CATALOG", WHITE);
    right(b.x + b.w - 12.f * t, b.y + 11.f * t, 1.32f * t, tab_names[tab], accent);

    // Dossier box cleanly docked at bottom of Showcase Bay.
    float doc_h = L.portrait ? 74.f * t : 114.f * t;
    float dy = b.y + b.h - doc_h;

    // Live audio visualizer bars above dossier on SOUNDS (tab 2) and SOUNDTRACK (tab 3)!
    if ((tab == 2 || tab == 3) && !L.portrait) {
        int bars = tab == 2 ? 24 : 18;
        float vx = b.x + 28.f * t, vw = b.w - 56.f * t;
        float gap = 4.f * t;
        float bw = (vw - gap * (bars - 1)) / (float)bars;
        float max_h = 46.f * t;
        float base_y = dy - 14.f * t;
        float pf = SDL_clamp((float)s->change_left / 42.f, 0.f, 1.f);
        float beat = s->reduced_motion ? 0.35f : powf(1.f - fmodf(s->clock * (125.f / 60.f), 1.f), 2.4f);
        for (int k = 0; k < bars; k++) {
            float pos = (float)k / (float)(bars - 1);
            float env = 1.f - fabsf(pos * 2.f - 1.f) * 0.55f;
            float mag = 0.12f;
            if (tab == 2) {
                float wave = 0.5f + 0.5f * sinf(s->clock * 24.f + k * 0.9f + sel * 1.3f);
                mag = 0.08f + pf * env * (0.35f + 0.65f * wave);
            } else {
                float w1 = 0.5f + 0.5f * sinf(s->clock * (s->boss ? 11.f : 6.5f) + k * 0.75f);
                float w2 = 0.5f + 0.5f * cosf(s->clock * 4.2f - k * 1.15f);
                float low = (k < 4) ? (0.45f * beat) : 0.f;
                mag = SDL_clamp(0.16f + env * (0.32f * w1 + 0.24f * w2 + 0.28f * beat + low), 0.10f, 1.f);
            }
            float bh = max_h * mag;
            int col = (tab == 3 && s->boss) ? blend(AMBER, PINK, mag)
                    : (tab == 3 && s->faction == 0) ? blend(CYAN, AMBER, pos)
                    : blend(accent, WHITE, mag * 0.45f);
            rect(vx + k * (bw + gap), base_y - bh, bw, bh, col, 225);
        }
    }

    rect(b.x, dy, b.w, doc_h, 0x050B20, 232);
    rect(b.x, dy, b.w, 1.5f, accent, 225);
    float dx = b.x + 14.f * t;
    float dw = b.w - 28.f * t;
    float tu = fminf((L.portrait ? 1.48f : 1.78f) * t, dw / fmaxf(1.f, span(item_title, 1.f)));
    text(dx, dy + (L.portrait ? 8.f : 12.f) * t, tu, item_title, WHITE);
    float su = fminf((L.portrait ? 1.02f : 1.18f) * t, dw / fmaxf(1.f, span(item_sub, 1.f)));
    text(dx, dy + (L.portrait ? 25.f : 35.f) * t, su, item_sub, accent);
    float s1u = fminf((L.portrait ? 0.98f : 1.14f) * t, dw / fmaxf(1.f, span(spec1, 1.f)));
    text(dx, dy + (L.portrait ? 41.f : 58.f) * t, s1u, spec1, 0xDCEBFF);
    float s2u = fminf((L.portrait ? 0.94f : 1.08f) * t, dw / fmaxf(1.f, span(spec2, 1.f)));
    text(dx, dy + (L.portrait ? 56.f : 80.f) * t, s2u, spec2, 0x8BA8CE);

    // 2. Right/Lower Console Panel.
    HudRect p = L.panel;
    rect(p.x, p.y, p.w, p.h, 0x050B20, 242);
    rect(p.x, p.y, p.w, 3.f, accent, 245);
    rect(p.x, p.y + p.h - 2.f, p.w, 2.f, 0x2F5288, 220);
    rect(p.x, p.y, 2.f, p.h, 0x2F5288, 220);
    rect(p.x + p.w - 2.f, p.y, 2.f, p.h, 0x2F5288, 220);

    // 4 Clickable Category Tabs.
    for (int i = 0; i < 4; i++) {
        HudRect tb = L.tabs[i];
        bool active = (i == tab);
        bool hov = (screen.cat_hover == i);
        int tc = tab_cols[i];
        int fill = active ? 0x132852 : (hov ? 0x0E1D3D : 0x081024);
        rect(tb.x, tb.y, tb.w, tb.h, fill, 245);
        rect(tb.x, tb.y, tb.w, active ? 3.f : 1.5f, active ? tc : (hov ? tc : 0x294470), 255);
        rect(tb.x, tb.y + tb.h - 1.5f, tb.w, 1.5f, active ? tc : 0x1E3254, 220);
        float tbu = fminf((L.portrait ? 1.18f : 1.38f) * t, (tb.w - 10.f * t) / fmaxf(1.f, span(tab_short[i], 1.f)));
        center(tb.x + tb.w * .5f, tb.y + (tb.h - 7.f * tbu) * .5f, tbu, tab_short[i], active ? WHITE : (hov ? tc : 0x8AA6CC));
    }

    // List Header + Up/Down Scroll Buttons.
    float ix = L.rows[0].x;
    snprintf(buf, sizeof buf, "%s CATALOG  //  %02d / %02d", tab_names[tab], sel + 1, count);
    text(ix, L.up.y + 6.f * t, (L.portrait ? 1.18f : 1.35f) * t, buf, accent);
    bool up_hov = screen.cat_hover == 20;
    bool dn_hov = screen.cat_hover == 21;
    rect(L.up.x, L.up.y, L.up.w, L.up.h, up_hov ? 0x173466 : 0x0C1A38, 240);
    rect(L.up.x, L.up.y, L.up.w, 1.5f, up_hov ? WHITE : 0x3A6098, 240);
    center(L.up.x + L.up.w * .5f, L.up.y + 7.f * t, 1.35f * t, "^", up_hov ? WHITE : CYAN);
    rect(L.down.x, L.down.y, L.down.w, L.down.h, dn_hov ? 0x173466 : 0x0C1A38, 240);
    rect(L.down.x, L.down.y, L.down.w, 1.5f, dn_hov ? WHITE : 0x3A6098, 240);
    center(L.down.x + L.down.w * .5f, L.down.y + 7.f * t, 1.35f * t, "v", dn_hov ? WHITE : CYAN);

    // 8 Scrollable Clickable Asset Rows.
    int win = count <= 8 ? 0 : SDL_clamp(sel - 4, 0, count - 8);
    for (int r = 0; r < 8; r++) {
        int idx = win + r;
        HudRect rw = L.rows[r];
        if (idx >= count) {
            rect(rw.x, rw.y, rw.w, rw.h, 0x060B1C, 120);
            continue;
        }
        bool is_sel = (idx == sel);
        bool hov = (screen.cat_hover == 10 + r);
        int bg = is_sel ? 0x132752 : (hov ? 0x0D1C3E : 0x081128);
        int edge = is_sel ? accent : (hov ? 0x456DA6 : 0x1B2B48);
        rect(rw.x, rw.y, rw.w, rw.h, bg, 242);
        rect(rw.x, rw.y, is_sel ? 4.5f * t : 2.f * t, rw.h, is_sel ? accent : (hov ? CYAN : 0x283D64), 255);
        rect(rw.x, rw.y, rw.w, is_sel ? 1.5f : 1.f, edge, is_sel ? 255 : 175);
        rect(rw.x, rw.y + rw.h - 1.f, rw.w, 1.f, edge, is_sel ? 220 : 150);

        snprintf(buf, sizeof buf, "%02d", idx + 1);
        float nu = (L.portrait ? 1.05f : 1.22f) * t;
        text(rw.x + 12.f * t, rw.y + (rw.h - 7.f * nu) * .5f, nu, buf, is_sel ? accent : 0x587298);

        const char *lbl = catalog_list_label(tab, idx);
        const char *badge = tab == 2 ? (is_sel ? "PLAY >" : "SFX")
                          : tab == 3 ? (is_sel ? "LIVE >" : (idx <= 5 ? "AMIGA" : "WAVE"))
                          : tab == 0 ? (idx >= 13 ? "PICKUP" : "3D")
                                     : (idx >= 15 && idx <= 20 ? "BOSS" : "3D");
        float bu = (L.portrait ? 0.92f : 1.05f) * t;
        float badge_w = span(badge, bu) + 12.f * t;
        float lu_max = (rw.w - 58.f * t - badge_w) / fmaxf(1.f, span(lbl, 1.f));
        float lu = fminf((L.portrait ? 1.18f : 1.38f) * t, lu_max);
        text(rw.x + 38.f * t, rw.y + (rw.h - 7.f * lu) * .5f, lu, lbl, is_sel ? WHITE : (hov ? 0xE0EEFF : 0xA8C0E0));

        float bx = rw.x + rw.w - badge_w - 8.f * t;
        float bh = fminf(rw.h - 8.f * t, 18.f * t);
        float by = rw.y + (rw.h - bh) * .5f;
        int bcol = is_sel ? accent : (tab == 3 && (idx == 5 || idx == 9) ? PINK : 0x5E7BA4);
        rect(bx, by, badge_w, bh, is_sel ? 0x07142C : 0x0B152C, 235);
        center(bx + badge_w * .5f, by + (bh - 7.f * bu) * .5f, bu, badge, bcol);
    }

    // Bottom Primary Action Button + Back-to-Title Button.
    bool act_hov = screen.cat_hover == 30;
    bool bck_hov = screen.cat_hover == 31;
    rect(L.action.x, L.action.y, L.action.w, L.action.h, act_hov ? blend(accent, 0x10284E, 0.72f) : 0x0F264A, 245);
    rect(L.action.x, L.action.y, L.action.w, 2.5f, act_hov ? WHITE : accent, 255);
    rect(L.action.x, L.action.y + L.action.h - 2.f, L.action.w, 2.f, accent, 210);
    float au = fminf((L.portrait ? 1.18f : 1.38f) * t, (L.action.w - 16.f * t) / fmaxf(1.f, span(action_hint, 1.f)));
    center(L.action.x + L.action.w * .5f, L.action.y + (L.action.h - 7.f * au) * .5f, au, action_hint, act_hov ? WHITE : accent);

    rect(L.back.x, L.back.y, L.back.w, L.back.h, bck_hov ? 0x1C2E52 : 0x0B142C, 245);
    rect(L.back.x, L.back.y, L.back.w, 2.f, bck_hov ? WHITE : 0x4D72A8, 245);
    rect(L.back.x, L.back.y + L.back.h - 2.f, L.back.w, 2.f, 0x304C78, 210);
    float bku = fminf((L.portrait ? 1.24f : 1.45f) * t, (L.back.w - 14.f * t) / fmaxf(1.f, span("[ESC] TITLE", 1.f)));
    center(L.back.x + L.back.w * .5f, L.back.y + (L.back.h - 7.f * bku) * .5f, bku, "[ESC] TITLE", bck_hov ? WHITE : CYAN);

    // Unified Footer.
    snprintf(buf, sizeof buf, "[1-4] TAB   [UP/DN / WHEEL] BROWSE   [SPACE] PREVIEW   [O] OST: %s   [ESC] BACK",
             ost_label(s->soundtrack));
    float fu = fminf((L.portrait ? 0.90f : 1.00f) * t, (p.w - 24.f * t) / fmaxf(1.f, span(buf, 1.f)));
    center(p.x + p.w * .5f, p.y + p.h - 13.f * t, fu, buf, 0x6F8FB8);
    fade = 1.f;
}

static void mode_badge(int mode, float x, float y, float u) {
    const char *label = mode == 2 ? "PRACTICE" : "SEEDED";
    int accent = mode == 2 ? AMBER : CYAN;
    rect(x, y, 55 * u, 13 * u, accent, 245);
    center(x + 27.5f * u, y + 3 * u, u, label, DARK);
}

static void hud(const FrameData *s, const char *sector, const char *wave, const char *notice, const char *news,
                const char *change, const Instance *objects, size_t count, const Marker *marks, size_t total) {
    (void)objects;
    (void)count;
    char buf[128];
    const char *next = wave;
    if (s->phase == 5) wave = "VICTORY";
    float h = header_height();
    float u = h / 27.f, mid = W * .48f;
    rect(0, 0, W, h, 0x060B20, 245);
    rect(0, h - 1, W, 1, 0x2C4068, 220);
    bool c_gun = s->change_left > 0 && s->change_stat == 1;
    bool c_shd = s->change_left > 0 && s->change_stat == 2;
    bool c_hul = s->change_left > 0 && s->change_stat == 3;
    bool c_bmb = s->change_left > 0 && (s->change_stat == 4 || s->change_stat == 5);
    float cf = s->change_left > 0 ? SDL_clamp((float)s->change_left / 40.f, 0.f, 1.f) : 0.f;
    bool unranked = s->phase == 1 && s->run_mode && !s->demo;
    bool boosted = s->gun_boost > 0 || s->gun > (s->upgrades & 15) + 1;
    if (compact_hud()) {
        u = fmaxf(1, h / 37.f);
        snprintf(buf, sizeof buf, "%07d", s->score);
        text(5 * u, 4 * u, u * 1.36f, buf, WHITE);
        chain_meter(s, u, 68 * u, 3 * u);
        char shield[24] = "--", nova[24] = "--";
        if (s->max_shield) snprintf(shield, sizeof shield, "%d/%d", s->shield, s->max_shield);
        if (s->max_bombs) snprintf(nova, sizeof nova, "%d/%d", s->bombs, s->max_bombs);
        snprintf(buf, sizeof buf, "HP %d/%d SHD %s %s %d NOVA %s %dCR",
                 s->lives, s->max_lives, shield, boosted ? "GUN+" : "GUN", s->gun, nova, s->credits);
        right(W - 5 * u, 5 * u, fminf(u, (W - 105 * u) / fmaxf(1.f, span(buf, 1.f))), buf, AMBER);
        int color = s->boss == 3 ? AMBER : s->boss ? PINK : faction_color(s->faction);
        snprintf(buf, sizeof buf, "LV %02d/100  %s  /  %s", s->sector, sector, s->boss == 3 ? "CORE EXPOSED 2X" : wave);
        float shift = unranked ? 60 * u : 0.f;
        if (unranked) mode_badge(s->run_mode, 5 * u, 16 * u, u);
        center(.5f * (W + shift), 19 * u, fminf(u, (W - shift - 8 * u) / span(buf, 1)), buf, color);
        rect(0, h - 2 * u, W * s->progress, 2 * u, color, 255);
        if (s->bomb_cd > 0 && s->phase == 1) {
            float ready_f = 1.f - SDL_clamp(s->bomb_cd / 1000.f, 0.f, 1.f);
            rect(W - 46 * u, 13 * u, 41 * u, 2.2f * u, 0x222638, 220);
            rect(W - 46 * u, 13 * u, 41 * u * ready_f, 2.2f * u, AMBER, 240);
        }
    } else {
        if (unranked) mode_badge(s->run_mode, 4 * u, 9 * u, .70f * u);
        else text(10 * u, 10 * u, u, "SCORE", CYAN);
        snprintf(buf, sizeof buf, "%07d", s->score);
        text(46 * u, 7 * u, 1.8f * u, buf, WHITE);
        chain_meter(s, u, 128 * u, 6 * u);
        snprintf(buf, sizeof buf, "LV %02d/100  %s  [%s]", s->sector, sector, faction_short(s->faction));
        float s_room = fmaxf(48.f, (mid - 5 * u - 158 * u) / fmaxf(1.f, u));
        if (s_room * u < strlen(buf) * 7.5f)
            snprintf(buf, sizeof buf, "LV %02d/100  %s", s->sector, sector);
        right(mid - 5 * u, 7 * u, fminf(1.0f, s_room / fmaxf(1.f, (float)strlen(buf) * 6.f)) * u, buf,
              faction_color(s->faction));
        rect(mid, 7 * u, u, 7 * u, 0x54628D, 255);
        char wlabel[80];
        const char *ev_tag = event_label(s->sector_event);
        if (s->boss && s->boss_parts > 0)
            snprintf(wlabel, sizeof wlabel, "%s  [%d PARTS]", wave, s->boss_parts);
        else if (ev_tag[0] && s->phase == 1)
            snprintf(wlabel, sizeof wlabel, "%s  /  %s", wave, ev_tag);
        else
            snprintf(wlabel, sizeof wlabel, "%s", wave);
        float w_room = fmaxf(48.f, (W - 204 * u - (mid + 6 * u)) / fmaxf(1.f, u));
        if (w_room * u < strlen(wlabel) * 7.5f)
            snprintf(wlabel, sizeof wlabel, "%s", wave);
        float wu = fminf(1.0f, w_room / fmaxf(1.f, (float)strlen(wlabel) * 6.f)) * u;
        text(mid + 6 * u, 7 * u, wu, wlabel, s->boss ? PINK : WHITE);
        rect(mid - 84 * u, 18 * u, 168 * u, 2.2f * u, 0x263653, 255);
        int bar_col = (s->boss == 3)
                          ? blend(AMBER, WHITE, s->reduced_motion ? .5f : (.5f + .5f * sinf(s->clock * 22.f)))
                          : (s->boss ? PINK : CYAN);
        rect(mid - 84 * u, 18 * u, 168 * u * SDL_clamp(s->progress, 0, 1), 2.2f * u, bar_col, 255);
        if (s->boss == 3 && s->phase == 1) {
            float ep = s->reduced_motion ? .5f : (.5f + .5f * sinf(s->clock * 18.f));
            int ecol = blend(AMBER, CYAN, ep);
            const char *et = "CORE EXPOSED  //  2X DMG";
            float ew = span(et, .95f * u) + 12 * u;
            rect(mid - ew * .5f, h + 2 * u, ew, 11 * u, 0x161204, 225);
            rect(mid - ew * .5f, h + 2 * u, ew, 1.2f * u, ecol, 255);
            center(mid, h + 4.5f * u, .95f * u, et, ecol);
        }
        if (s->boss && s->boss_armor > 0) {
            float af = SDL_clamp(s->boss_armor / 1000.f, 0.f, 1.f);
            rect(mid - 84 * u, 21.5f * u, 168 * u, 1.6f * u, 0x201812, 235);
            rect(mid - 84 * u, 21.5f * u, 168 * u * af, 1.6f * u, AMBER, 255);
        }
        // Visibly highlight Hull, Shield, Gun & Bomb gauges on damage OR post-pickup/upgrade stat change!
        bool hull_flash = s->damage > 0.08f;
        bool hull_crit = s->phase == 1 && s->lives == 1 && s->max_lives > 1;
        bool shld_flash = s->damage < -0.08f;
        bool shld_low = s->phase == 1 && s->shield == 1 && s->max_shield > 1;
        float h_pulse = s->reduced_motion ? .5f : (.5f + .5f * sinf(s->clock * 16.f));
        if (hull_flash || hull_crit || c_hul) {
            rect(W - 194 * u, 3 * u, 42 * u, 20 * u, c_hul ? PINK : (hull_flash ? PINK : 0x5A0A1A),
                 c_hul ? (int)(54 * cf) : (hull_flash ? (int)((s->reduced_motion ? 95 : 160) * s->damage) : (int)(70 + 95 * h_pulse)));
            if (c_hul) {
                rect(W - 194 * u, 3 * u, 42 * u, 1.5f * u, PINK, (int)(240 * cf));
                rect(W - 194 * u, 21.5f * u, 42 * u, 1.5f * u, PINK, (int)(240 * cf));
            }
            if (hull_crit)
                rect(W - 194 * u, 22 * u, 42 * u, 1.5f * u, blend(PINK, AMBER, h_pulse), 240);
        }
        gauge(W - 190 * u, 6 * u, u, "HULL", s->lives, SDL_clamp(s->max_lives, 1, 5),
              (hull_flash || c_hul) ? WHITE : (hull_crit ? blend(PINK, 0xFF2030, h_pulse) : PINK));
        if (shld_flash || c_shd) {
            rect(W - 150 * u, 3 * u, 42 * u, 20 * u, CYAN,
                 c_shd ? (int)(54 * cf) : (int)((s->reduced_motion ? 95 : 165) * (-s->damage)));
            if (c_shd) {
                rect(W - 150 * u, 3 * u, 42 * u, 1.5f * u, CYAN, (int)(240 * cf));
                rect(W - 150 * u, 21.5f * u, 42 * u, 1.5f * u, CYAN, (int)(240 * cf));
            }
        }
        float shld_pulse = s->reduced_motion ? .5f : (.5f + .5f * sinf(s->clock * 24.f));
        int shld_col = (shld_flash || c_shd) ? WHITE : (shld_low ? blend(CYAN, AMBER, shld_pulse) : CYAN);
        gauge(W - 146 * u, 6 * u, u, "SHLD", s->shield, SDL_clamp(s->max_shield, 0, 4), shld_col);
        if (s->max_shield > 0 && s->shield == 0 && s->phase == 1)
            rect(W - 146 * u, 18 * u, 26 * u, 1.2f * u, 0x7A2438, 220);
        if (c_gun) {
            rect(W - 106 * u, 3 * u, 42 * u, 20 * u, 0x8EFF99, (int)(54 * cf));
            rect(W - 106 * u, 3 * u, 42 * u, 1.5f * u, 0x8EFF99, (int)(240 * cf));
            rect(W - 106 * u, 21.5f * u, 42 * u, 1.5f * u, 0x8EFF99, (int)(240 * cf));
        }
        int base_gun = SDL_clamp((s->upgrades & 15) + 1, 1, 5);
        int boost_col = s->reduced_motion ? AMBER : blend(AMBER, WHITE, .35f * shld_pulse);
        gun_gauge(W - 102 * u, 6 * u, u, s->gun, base_gun, SDL_clamp(s->max_gun, 1, 5), c_gun ? WHITE : 0x8EFF99, boost_col, boosted);
        if (c_bmb) {
            rect(W - 60 * u, 3 * u, 54 * u, 20 * u, AMBER, (int)(54 * cf));
            rect(W - 60 * u, 3 * u, 54 * u, 1.5f * u, AMBER, (int)(240 * cf));
            rect(W - 60 * u, 21.5f * u, 54 * u, 1.5f * u, AMBER, (int)(240 * cf));
        }
        text(W - 56 * u, 5 * u, u, "NOVA", s->max_bombs == 0 ? 0x526486 : (s->bomb_cd > 0 ? 0x8E7A50 : DIM));
        if (s->max_bombs <= 0) {
            text(W - 56 * u, 13.5f * u, u * .78f, "LOCKED", 0x526486);
            rect(W - 56 * u, 20.5f * u, 44 * u, 2.2f * u, 0x1A253D, 220);
        } else {
            snprintf(buf, sizeof buf, "%d/%d", s->bombs, s->max_bombs);
            text(W - 56 * u, 12.5f * u, u * .92f, buf, c_bmb ? WHITE : (s->bomb_cd > 0 ? 0x9E8448 : AMBER));
            // Live Nova Bomb cooldown bar (fills to full amber when ready).
            float cd_fill = s->bomb_cd > 0 ? (1.f - SDL_clamp(s->bomb_cd / 1000.f, 0.f, 1.f)) : 1.f;
            rect(W - 56 * u, 20.5f * u, 44 * u, 2.6f * u, 0x1E263A, 235);
            rect(W - 56 * u, 20.5f * u, 44 * u * cd_fill, 2.6f * u, s->bomb_cd > 0 ? 0xD88228 : AMBER, 255);
        }
    }
    if (screen.left > .5f && s->phase != 4) {
        // Retro neon arcade side rails + scrolling depth ticks (steady crimson under reduced motion).
        bool alarm = s->phase == 1 && s->boss == 2;
        float ap = alarm ? (s->reduced_motion ? .55f : (.5f + .5f * sinf(s->time * 11.5f))) : 0.f;
        int rail_outer = alarm ? blend(0x2654A8, 0xC81028, ap) : 0x2654A8;
        int rail_inner = alarm ? blend(CYAN, PINK, ap) : CYAN;
        float lx = screen.left, rx = screen.left + screen.wide;
        rect(lx - 2, screen.top, 2, screen.tall, rail_outer, alarm ? 235 : 175);
        rect(lx, screen.top, 1, screen.tall, rail_inner, alarm ? 245 : 190);
        rect(rx - 1, screen.top, 1, screen.tall, rail_inner, alarm ? 245 : 190);
        rect(rx, screen.top, 2, screen.tall, rail_outer, alarm ? 235 : 175);
        float step_px = fmaxf(18.f, screen.unit * 2.5f);
        float scroll = s->reduced_motion ? 0.f : fmodf(s->time * 95.f, step_px);
        for (float ty = screen.top + scroll; ty < screen.top + screen.tall - 2.f; ty += step_px) {
            rect(lx - 7, ty, 5, 1.5f, alarm ? blend(0x4E88D8, AMBER, ap) : 0x4E88D8, alarm ? 210 : 130);
            rect(rx + 2, ty, 5, 1.5f, alarm ? blend(0x4E88D8, AMBER, ap) : 0x4E88D8, alarm ? 210 : 130);
        }
    }
    if (s->phase == 1 && s->boss == 2) {
        // Classical arcade RED ALERT boss arrival warning banner across the vertical corridor!
        float pulse = s->reduced_motion ? .45f : (.5f + .5f * sinf(s->time * 11.5f));
        float margin = fminf(8.f, screen.wide * .04f);
        float bx = screen.left + margin, bw = fmaxf(16.f, screen.wide - margin * 2.f);
        float cy = screen.top + screen.tall * .34f;
        const char *hdr = "WARNING  //  APPROACHING HUGE BATTLESHIP";
        float hu = fminf(1.38f * u, (bw - 24.f) / fmaxf(1.f, (float)strlen(hdr) * 6.f));
        // Its name, even while another message is up: from "!! WARDEN !!", or else from "WARDEN 1/3".
        char bname[64];
        const char *cut = strrchr(wave, ' ');
        if (notice[0] == '!')
            snprintf(bname, sizeof bname, "%s", notice);
        else
            snprintf(bname, sizeof bname, "!! %.*s !!", cut ? (int)(cut - wave) : (int)strlen(wave), wave);
        float bu = fminf(2.55f * u, (bw - 28.f) / fmaxf(1.f, (float)strlen(bname) * 6.f));
        float stripe_h = 2.2f * u;
        float bh = 7.f * hu + 7.f * bu + 18.f * u;
        float top_y = cy - bh * .5f;
        int red = blend(0xD81430, 0xFF3852, pulse);
        int warn_col = blend(AMBER, WHITE, pulse * .65f);
        rect(bx, top_y, bw, bh, 0x16030C, (int)(185 + 45 * pulse));
        // Classic scrolling hazard chevrons top & bottom (steady in reduced motion).
        float stripe_w = fmaxf(18.f, 7.f * u);
        float shift = s->reduced_motion ? 0.f : fmodf(s->time * 130.f, stripe_w * 2.f);
        for (float sx = bx - stripe_w * 2.f + shift; sx < bx + bw; sx += stripe_w * 2.f) {
            float x0 = fmaxf(bx, sx), x1 = fminf(bx + bw, sx + stripe_w);
            if (x1 > x0) {
                rect(x0, top_y, x1 - x0, stripe_h, red, 240);
                rect(x0, top_y + bh - stripe_h, x1 - x0, stripe_h, red, 240);
            }
        }
        rect(bx, top_y, 1.4f * u, bh, red, 255);
        rect(bx + bw - 1.4f * u, top_y, 1.4f * u, bh, red, 255);
        center(bx + bw * .5f, top_y + 6.5f * u, hu, hdr, warn_col);
        center(bx + bw * .5f, top_y + 11.f * u + 7.f * hu, bu, bname, blend(PINK, WHITE, pulse * .35f));
    }
    if (s->phase != 4) {
        overdrive_meter(s, u);
        gun_boost_meter(s, u);
        // Earned Credits readout docked cleanly at top of the left wing (clear of Slipstream & Overdrive cards).
        if (s->phase == 1 && !s->demo && screen.left >= 122 * u) {
            float cr_w = fminf(104 * u, screen.left - 22 * u);
            float cr_x = screen.left - cr_w - 14 * u;
            float cr_y = screen.top + 14 * u;
            bool cr_hi = s->change_left > 0 && s->change_stat == 7;
            rect(cr_x, cr_y, cr_w, 20 * u, 0x060D24, 215);
            rect(cr_x + cr_w - 2.f, cr_y, 2.f, 20 * u, cr_hi ? WHITE : AMBER, 245);
            text(cr_x + 6 * u, cr_y + 6 * u, .95f * u, "CREDITS", DIM);
            snprintf(buf, sizeof buf, "%d", s->credits);
            right(cr_x + cr_w - 8 * u, cr_y + 6 * u, 1.15f * u, buf, cr_hi ? WHITE : AMBER);
        }
        bool parts_below = boss_targets(s, u);
        float notice_bottom = message(s, sector, wave, notice, u, parts_below);
        medal(s, news, u);
        // Post-pickup / stat-change confirmation badge (tucked off playfield on right wing or top-right).
        if (s->phase == 1 && !s->demo && s->change_left > 0 && change[0]) {
            float slide = s->reduced_motion ? 1.f : ease_back_out((110.f - (float)s->change_left) / 14.f);
            float alpha = SDL_clamp((float)s->change_left / 20.f, 0.f, 1.f);
            float prev_fade = fade;
            fade = prev_fade * alpha;
            int ccol = change_color(s->change_stat);
            float rwing = W - (screen.left + screen.wide);
            float cu = .95f * u;
            float cw = span(change, cu) + 18 * u;
            float cx, cy;
            if (rwing >= cw + 20 * u) {
                cx = screen.left + screen.wide + 14 * u + (1.f - slide) * 16 * u;
                cy = screen.top + 14 * u;
            } else {
                cu = fminf(.9f * u, (W - 76 * u) / fmaxf(1.f, span(change, 1.f)));
                cw = span(change, cu) + 14 * u;
                cx = W - cw - 6 * u;
                cy = fmaxf(h, notice_bottom) + 4 * u + (1.f - slide) * 8 * u;
            }
            rect(cx, cy, cw, 18 * u, 0x061024, 232);
            rect(cx, cy, 2.5f * u, 18 * u, ccol, 255);
            text(cx + 9 * u, cy + 5.5f * u, cu, change, ccol);
            fade = prev_fade;
        }
        if (s->demo)
            demo(s, u);
    }
    if (s->phase == 4) {
        draw_ship_upgrade_bay(s, sector, change, marks, total);
    } else if ((s->phase == 3 || s->phase == 5) && s->panel > 0.f) {
        results(s, sector, next, notice, news);
    } else if (s->phase == 2 && s->panel > 0.f) {
        float t = fminf(H / 720, W / 680);
        float cw = 640 * t, ch = 440 * t;
        float cx = W * .5f - cw * .5f, cy = H * .5f - ch * .5f;
        fade = SDL_clamp(s->panel, 0.f, 1.f);
        rect(cx, cy, cw, ch, 0x050A1E, 232);
        rect(cx, cy, cw, 3, CYAN, 240);
        rect(cx, cy + ch - 2, cw, 2, 0x2F5288, 210);
        rect(cx, cy, 2, ch, 0x2F5288, 210);
        rect(cx + cw - 2, cy, 2, ch, 0x2F5288, 210);
        center(W * .5f, cy + 32 * t, 6.2f * t, "PAUSED", WHITE);
        const char *modes[] = {"ALL AUDIO", "SFX ONLY", "MUTED"};
        float mx = cx + 130 * t;
        float mu = 2.15f * t;
        mixer_bar(mx, cy + 116 * t, mu, "MUSIC", "1/2", s->music, CYAN, s->sound == 0);
        mixer_bar(mx, cy + 150 * t, mu, "SFX", "3/4", s->effects, AMBER, s->sound < 2);
        snprintf(buf, sizeof buf, "OST [O]: %s   MODE [M]: %s", ost_label(s->soundtrack),
                 modes[SDL_clamp(s->sound, 0, 2)]);
        center(W * .5f, cy + 194 * t, fminf(t * 1.72f, (cw - 44 * t) / fmaxf(1.f, span(buf, 1.f))), buf, AMBER);
        snprintf(buf, sizeof buf, "VIEW [V]: %s   DETAIL [-/+]: %+d (%s)", view_label(screen.style),
                 screen.density, detail_tag(screen.density));
        center(W * .5f, cy + 224 * t, fminf(t * 1.54f, (cw - 44 * t) / fmaxf(1.f, span(buf, 1.f))), buf, DIM);
        snprintf(buf, sizeof buf, "MOTION [R]: %s   FPS [F3]", s->reduced_motion ? "REDUCED" : "FULL");
        center(W * .5f, cy + 250 * t, t * 1.50f, buf, DIM);
        center(W * .5f, cy + 280 * t, t * 1.62f, "MOVE: WASD / MOUSE / STICK    BOMB: SPACE / A / RT", CYAN);
        launch(W * .5f - 135 * t, cy + ch - 114 * t, t * 2.45f, "RESUME", s->clock);
        center(W * .5f, cy + ch - 34 * t, t * 1.7f, "O  OST      M  AUDIO      T  TITLE      Q  QUIT", DIM);
        fade = 1.f;
    }
}

enum { TRANSPORT_COUNT = 11 };
typedef struct {
    float top, unit;
    HudRect scrub, button[TRANSPORT_COUNT];
} ReplayLayout;

// Reserve this strip outside the fitted playfield so even a hit at the tail stays visible.
float replay_footer(float w, float h) {
    return fminf(h * .22f, fmaxf(60.f, fminf(w / 10.f, h / 8.f)));
}

static ReplayLayout replay_layout(float w, float h) {
    float footer = replay_footer(w, h), u = footer / 84.f, top = h - footer;
    float pad = .03f * w, gap = 5 * u, width = w - 2 * pad;
    ReplayLayout l = {.top = top, .unit = u, .scrub = {pad, top + 5 * u, width, 28 * u}};
    float pitch = (width + gap) / TRANSPORT_COUNT;
    for (int i = 0; i < TRANSPORT_COUNT; i++)
        l.button[i] = (HudRect){pad + pitch * i, top + 37 * u, pitch - gap, 38 * u};
    return l;
}

static int scrub_at(HudRect scrub, float px) {
    float position = SDL_clamp((px - scrub.x) / scrub.w, 0.f, 1.f);
    return 100 + (int)lroundf(1000 * position);
}

int sf_replay_scrub(int w, int h, float px) {
    if (w <= 0 || h <= 0) return 100;
    return scrub_at(replay_layout(w, h).scrub, px);
}

int sf_replay_slot(int w, int h, float px, float py) {
    if (w <= 0 || h <= 0) return -1;
    ReplayLayout l = replay_layout(w, h);
    if (hit_rect(l.scrub, px, py))
        return scrub_at(l.scrub, px);
    for (int i = 0; i < TRANSPORT_COUNT; i++)
        if (hit_rect(l.button[i], px, py)) return i;
    return -1;
}

static void replay_hud(const FrameData *s, const Marker *marks, size_t count) {
    static const char *speeds[] = {"0.25X", "0.5X", "1X", "2X", "4X"};
    static const char *kinds[] = {"START", "BOSS", "BREAK", "HIT", "KILL", "END"};
    static const int colors[] = {CYAN, 0xC594FF, AMBER, PINK, 0x8EFF99, WHITE};
    const char *speed = speeds[SDL_clamp(s->replay_meta & 15, 0, 4)];
    bool done = s->replay_meta & 32, paused = s->replay_meta & 16;
    int kind = SDL_clamp((s->replay_meta >> 24) & 15, 0, 5);
    char step[48], mark[48];
    snprintf(step, sizeof step, "STEP %d / %d", s->step, s->replay_total);
    snprintf(mark, sizeof mark, "MARK %d/%d %s", (s->replay_meta >> 8) & 255,
             (s->replay_meta >> 16) & 255, kinds[kind]);
    float h = header_height();
    bool two = compact_hud();
    float k = two ? fminf(W / 224.f, h / 32.f) : fminf(W / 398.f, h / 19.f);
    float y = (two ? h * .27f : h * .5f) - 3.5f * k;
    float y2 = two ? h * .73f - 3.5f * k : y;
    float edge = W * .03f;
    rect(0, 0, W, h, 0x060B20, 250);
    rect(0, h - 2, W, 2, CYAN, 150);
    rect(edge, y - 3 * k, 46 * k, 13 * k, CYAN, 255);
    center(edge + 23 * k, y, k, "REPLAY", DARK);
    text(edge + 55 * k, y, k, step, WHITE);
    float state_x = two ? edge : W * .52f;
    text(state_x, y2, k, speed, CYAN);
    text(state_x + 38 * k, y2, k, done ? "END" : paused ? "PAUSED" : "PLAY", paused || done ? AMBER : 0x8EFF99);
    right(W - edge, y2, k, mark, colors[kind]);

    ReplayLayout l = replay_layout(W, H);
    float u = l.unit, cy = l.scrub.y + l.scrub.h * .5f;
    float pos = s->replay_total > 0 ? SDL_clamp((float)s->step / s->replay_total, 0.f, 1.f) : 0.f;
    rect(0, l.top, W, H - l.top, 0x050B20, 250);
    rect(0, l.top, W, 1, 0x3E659F, 230);
    rect(l.scrub.x, cy - 2 * u, l.scrub.w, 4 * u, 0x354B77, 255);
    rect(l.scrub.x, cy - 2 * u, l.scrub.w * pos, 4 * u, CYAN, 255);
    for (size_t j = 0; j < count; j++) {
        if (marks[j].kind != 9) continue;
        int id = SDL_clamp((int)marks[j].y, 0, 5);
        float x = l.scrub.x + marks[j].x * .001f * l.scrub.w;
        rect(x - 2 * u, cy - 10 * u, 4 * u, 20 * u, colors[id], 255);
    }
    float head = l.scrub.x + pos * l.scrub.w;
    strip(head - 6 * u, cy - 13 * u, head, cy - 4 * u, 12 * u, 0, WHITE, WHITE, 255);
    rect(head - u, cy - 6 * u, 2 * u, 18 * u, WHITE, 255);
    const char *labels[TRANSPORT_COUNT] = {"|<", "<<", "-5S", "-15", paused || done ? "PLAY" : "PAUSE",
                                           "+1", "+5S", ">>", speed, s->over_flags & 8 ? "SAVED" : "SAVE", "EXIT"};
    for (int i = 0; i < TRANSPORT_COUNT; i++) {
        int accent = i == 10 ? PINK : i == 9 ? AMBER : i == 4 || i == 8 ? CYAN : WHITE;
        action_button(l.button[i], fmaxf(1, 1.94f * u), labels[i], accent, i == 4);
    }
}

static void impact_target(float x, float y, float pitch, const FrameData *s) {
    float u = fmaxf(1.f, pitch * .21f);
    float pulse = s->reduced_motion ? .5f : .5f + .5f * sinf(s->clock * 8.f);
    float r = (12 + pulse * 2) * u;
    int color = blend(PINK, AMBER, pulse);
    for (int i = -1; i <= 1; i += 2) {
        float start = i < 0 ? -r - 5 * u : 4 * u;
        rect(x + start, y - 2 * u, r + u, 4 * u, DARK, 245);
        rect(x - 2 * u, y + start, 4 * u, r + u, DARK, 245);
        rect(x + start, y - u, r + u, 2 * u, WHITE, 255);
        rect(x - u, y + start, 2 * u, r + u, WHITE, 255);
        for (int j = -1; j <= 1; j += 2) {
            float cx = x + i * r, cy = y + j * r;
            rect(cx - (i > 0 ? 6 : 1) * u, cy - u, 7 * u, 2 * u, color, 255);
            rect(cx - u, cy - (j > 0 ? 6 : 1) * u, 2 * u, 7 * u, color, 255);
        }
    }
    rect(x - 1.5f * u, y - 1.5f * u, 3 * u, 3 * u, color, 255);
}

static void markers(const FrameData *s, const Marker *list, size_t n) {
    float pitch = screen.unit, u = fmaxf(1, pitch * .124f);
    float pulse = .5f + .5f * sinf(s->time * 19.f);
    float bottom = screen.top + screen.tall;
    char buf[32];
    for (size_t j = 0; j < n; j++) {
        const Marker *m = list + j;
        float x = screen.left + m->x * pitch, y = screen.top + m->y * pitch;
        if (m->kind == 9) continue;
        if (m->kind == 8) {
            impact_target(x, y, pitch, s);
        } else if (m->kind == 6) {
            // Keep confirmed graze feedback off the playfield so it never hides incoming shots.
            if (m->value)
                snprintf(buf, sizeof buf, "GRAZE +%d%%", m->value);
            else
                snprintf(buf, sizeof buf, "GRAZE");
            float hu = compact_hud() ? fmaxf(1.f, header_height() / 37.f) : header_height() / 27.f;
            float k = fmaxf(1.f, pitch * .245f), width = span(buf, k) + 10 * k;
            float px, py;
            bool left_wing = screen.left >= width + 18 * hu;
            if (left_wing) {
                px = screen.left - 14 * hu - width;
                py = screen.top + screen.tall * .36f + 47 * hu;
            } else {
                k = fmaxf(1.f, .85f * hu);
                width = span(buf, k) + 8 * k;
                px = 4 * hu;
                py = header_height() + (s->gun_boost > 0 ? 30 : 17) * hu;
            }
            rect(px, py, width, 13 * k, 0x031826, 216);
            rect(left_wing ? px + width - 1.5f * k : px, py, 1.5f * k, 13 * k, CYAN, 255);
            text(px + (left_wing ? 5 * k : 4 * k), py + 3 * k, k, buf, CYAN);
        } else if (m->kind == 5) {
            // Both fins point toward the safe center of the practice pair.
            float k = fmaxf(1.f, pitch * .29f);
            float cx = x + m->value * 2.45f * pitch;
            if (y < screen.top + 6 * k || y > bottom - 6 * k) continue;
            const char *fin = m->value < 0 ? ">" : "<";
            center(cx + k, y - 2 * k, k, fin, DARK);
            center(cx, y - 3 * k, k, fin, CYAN);
        } else if (m->kind == 4) {
            // Boss railgun / siege beam telegraph sightline (value > 0 = charging lock, 0 = firing mega-beam).
            int bcol = faction_color(s->faction);
            if (m->value > 0) {
                float frac = SDL_clamp((float)m->value / 48.f, 0.f, 1.f);
                bool locked = m->value <= 22;
                float half_w = (0.45f + frac * 1.45f) * pitch;
                int edge = locked ? blend(bcol, WHITE, s->reduced_motion ? .4f : pulse) : bcol;
                rect(x - half_w, y, half_w * 2.f, bottom - y, bcol, locked ? 52 : 24);
                rect(x - u * .8f, y, u * 1.6f, bottom - y, edge, locked ? 235 : 145);
                for (float q = y; q < bottom - 2 * pitch; q += 2.4f * pitch) {
                    rect(x - half_w, q, u, pitch * .9f, edge, locked ? 200 : 120);
                    rect(x + half_w - u, q, u, pitch * .9f, edge, locked ? 200 : 120);
                }
                center(x, y + 3 * u, .95f * u, locked ? "LOCK" : "BEAM", edge);
            } else {
                float hw = 1.15f * pitch;
                rect(x - hw, y, hw * 2.f, bottom - y, bcol, 68);
                rect(x - hw * .34f, y, hw * .68f, bottom - y, blend(bcol, WHITE, .65f), 175);
            }
        } else if (m->kind == 3) {
            // Delimit the entire safe corridor so it remains visible at
            // either end of the playfield, even after the barrage starts.
            float a = x - 4.5f * pitch, b = x + 4.5f * pitch;
            int green = 0x5DFFBF;
            rect(a, y, b - a, bottom - y, green, 22);
            for (float q = y; q < bottom - 2 * pitch; q += 2.2f * pitch) {
                rect(a, q, u, pitch, green, 180);
                rect(b - u, q, u, pitch, green, 180);
            }
            center(x, bottom - 14 * u, u, "GAP", green);
        } else if (m->kind == 1) {
            int col = blend(AMBER, PINK, s->reduced_motion ? .5f : pulse);
            if (m->value == 1) {
                rect(x - 1.5f * pitch, y, 3 * pitch, bottom - y, PINK, 17);
                for (float a = y; a < bottom - pitch; a += 2.7f * pitch)
                    rect(x, a, u, pitch, PINK, 136);
            } else if (m->value == 2 || m->value == 3) {
                // Side entry telegraph: rail-aligned badge (`>!` / `!<`) + inward dashed approach guide.
                bool from_left = m->value == 2;
                float k = 1.65f * u;
                float bw = 27 * u, bh = 19 * u, bar = 2.2f * u;
                float bx = from_left ? (screen.left + 2.f) : (screen.left + screen.wide - bw - 2.f);
                float by = y - bh * .5f;
                float guide_start = from_left ? (bx + bw) : (bx - 7.5f * pitch);
                rect(guide_start, y - 1.3f * pitch, 7.5f * pitch, 2.6f * pitch, AMBER, 18);
                for (float d = 0.8f * pitch; d < 7.2f * pitch; d += 2.0f * pitch) {
                    float dx = from_left ? (bx + bw + d) : (bx - d - pitch);
                    rect(dx, y - 0.5f * u, pitch, u, AMBER, 155);
                }
                rect(bx, by, bw, bh, DARK, 232);
                rect(from_left ? bx : (bx + bw - bar), by, bar, bh, col, 255);
                float tx = from_left ? (bx + bar + (bw - bar) * .5f) : (bx + (bw - bar) * .5f);
                center(tx, y - 3.5f * k, k, from_left ? ">!" : "!<", col);
                continue;
            } else if (m->value == 4) {
                // Rear-side flank telegraph: vertical lane strictly on the outer flank + upward chevron at bottom edge!
                float lane_top = screen.top + screen.tall * .26f;
                float lx0 = fmaxf(screen.left, x - 2.4f * pitch);
                float lx1 = fminf(screen.left + screen.wide, x + 2.4f * pitch);
                float k = 1.65f * u;
                float bw = 27 * u, bh = 19 * u, bar = 2.2f * u;
                float bx = SDL_clamp(x - bw * .5f, screen.left + 2.f, screen.left + screen.wide - bw - 2.f);
                float by = bottom - bh - 2.f;
                rect(lx0, lane_top, fmaxf(0.f, lx1 - lx0), bottom - lane_top, PINK, 22);
                for (float a = by - 1.4f * pitch; a > lane_top; a -= 2.4f * pitch)
                    rect(x - 0.5f * u, a, u, pitch, col, 165);
                rect(bx, by, bw, bh, DARK, 235);
                rect(bx, by + bh - bar, bw, bar, col, 255);
                center(bx + bw * .5f, by + (bh - bar) * .5f - 3.5f * k, k, "^!", col);
                continue;
            }
            rect(x - 7 * u, y - 10 * u, 14 * u, 20 * u, DARK, 218);
            center(x, y - 7 * u, 2 * u, "!", col);
        } else if (y >= screen.top + 10 * u && y < bottom - 4 * u) {
            if (m->kind == 2) {
                strip(x - pitch, y - 5 * u, x, y + u, pitch * 2, 0, AMBER, AMBER, 225);
            } else {
                snprintf(buf, sizeof buf, "+%d", m->value);
                center(x + u, y + u, u, buf, DARK);
                center(x, y, u, buf, m->value > 99 ? AMBER : WHITE);
            }
        }
    }
}

void draw_hud(int ring_slot, const FrameData *s, const char *sector, const char *wave, const char *notice,
              const char *news, const char *change, const Instance *objects, size_t count, const Marker *marks,
              size_t total) {
    W = screen.w;
    H = screen.h;
    used = 0;
    fade = 1.f;
    bool in_flight = s->phase == 1 || s->phase == 7;
    if (in_flight)
        markers(s, marks, total);
    if (s->phase == 0)
        title(s, news);
    else if (s->phase == 6)
        draw_asset_catalog(s, sector, wave, notice, news, change);
    else if (s->phase == 7)
        replay_hud(s, marks, total);
    else
        hud(s, sector, wave, notice, news, change, objects, count, marks, total);
    float u = fminf(W / 640, H / 360);
    float bottom = H - (s->phase == 7 ? replay_footer(W, H) : 0.f);
    float toast_y = bottom - 73 * u;
    if (s->mix && in_flight) {
        float mw = 198 * u, mh = 34 * u;
        float mx = W - mw - 8 * u, my = bottom - mh - 46 * u;
        rect(mx, my, mw, mh, 0x050A1E, 232);
        rect(mx, my, mw, 1, CYAN, 190);
        mixer_bar(mx + 6 * u, my + 6 * u, u * .92f, "MUSIC", "1/2", s->music, CYAN, s->sound == 0);
        mixer_bar(mx + 6 * u, my + 20 * u, u * .92f, "SFX", "3/4", s->effects, AMBER, s->sound < 2);
        toast_y = my - 23 * u;
    }
    if (s->sound_notice) {
        const char *modes[] = {"SOUND ON", "EFFECTS ONLY", "MUTED"};
        rect(W - 96 * u, toast_y, 90 * u, 20 * u, DARK, 230);
        right(W - 12 * u, toast_y + 6 * u, u, modes[SDL_clamp(s->sound, 0, 2)], CYAN);
        toast_y -= 23 * u;
    }
    if (s->motion_notice) {
        const char *label = s->reduced_motion ? "MOTION: REDUCED" : "MOTION: FULL";
        float mw = span(label, u) + 14 * u;
        rect(W - mw - 6 * u, toast_y, mw, 20 * u, DARK, 230);
        right(W - 12 * u, toast_y + 6 * u, u, label, s->reduced_motion ? AMBER : CYAN);
        toast_y -= 23 * u;
    }
    if (s->ost_notice) {
        char obuf[48];
        snprintf(obuf, sizeof obuf, "OST: %s", ost_label(s->soundtrack));
        float ow = span(obuf, u) + 16 * u;
        rect(W - ow - 6 * u, toast_y, ow, 20 * u, 0x050A1E, 236);
        rect(W - ow - 6 * u, toast_y, ow, 1.5f, AMBER, 220);
        right(W - 12 * u, toast_y + 6 * u, u, obuf, AMBER);
    }
    if (in_flight && SDL_GetTicks() < screen.view_until) {
        char vbuf[80];
        if (screen.style == 1 || screen.style == 2)
            snprintf(vbuf, sizeof vbuf, "VIEW: %s", view_label(screen.style));
        else
            snprintf(vbuf, sizeof vbuf, "%s  |  DETAIL %+d (%s)", view_label(screen.style),
                     screen.density, detail_tag(screen.density));
        float vw = span(vbuf, u) + 14 * u;
        rect(W - vw - 6 * u, bottom - 26 * u, vw, 19 * u, 0x050A1E, 232);
        rect(W - vw - 6 * u, bottom - 26 * u, vw, 1, CYAN, 200);
        right(W - 13 * u, bottom - 20 * u, u, vbuf, screen.style == 2 ? AMBER : CYAN);
    }
    if (screen.info) {
        char stats[96];
        snprintf(stats, sizeof stats, "%.0f FPS   %.2f MS GPU   %d X %d   GL4.5", screen.fps, screen.gpu_ms, screen.w,
                 screen.h);
        rect(0, bottom - 15 * u, span(stats, u) + 8 * u, 15 * u, DARK, 245);
        text(u * 4, bottom - 11 * u, u, stats, AMBER);
    }
    if (!used || !vbo_map)
        return;
    size_t base = (size_t)ring_slot * HUD_CAPACITY;
    stream_copy(vbo_map + base, points, (size_t)used * sizeof(Point));
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glUseProgram(ink);
    glUniform2f(0, W, H);
    glBindVertexArray(vao);
    glDrawArrays(GL_TRIANGLES, (GLint)base, (GLsizei)used);
    glDisable(GL_BLEND);
}
