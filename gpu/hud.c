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

static void title(const FrameData *s, const char *news) {
    float base = fminf(W / 1280, H / 720);
    float x = W * .092f, y = H * .345f - 110 * base;
    float u = 2.6f * base;
    wordmark(x, y, base * 4.85f);
    text(x + 2 * base, y + 252 * base, 1.50f * base, "SKIM SHOTS WITH YOUR WINGS  //  IGNITE OVERDRIVE", CYAN);
    launch(x - 10 * base, y + 286 * base, u, "LAUNCH", s->clock);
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
    // Campaign Act, Difficulty, Motion & Audio panel directly on the Title menu.
    float py = y + 352 * base;
    float pw = 492 * base, ph = 132 * base;
    rect(x - 12 * base, py, pw, ph, 0x050A1C, 218);
    rect(x - 12 * base, py, pw, 2, 0x458CFF, 190);
    rect(x - 12 * base, py, 3, ph, faction_color(s->faction), 235);
    float mu = 1.60f * base;
    char fline[96];
    snprintf(fline, sizeof fline, "CAMPAIGN [C]: %s", faction_label(s->faction));
    text(x + 4 * base, py + 11 * base, 1.42f * base, fline, faction_color(s->faction));
    const char *modes[] = {"ALL AUDIO", "SFX ONLY", "MUTED"};
    char status[96];
    snprintf(status, sizeof status, "AUDIO: %s [M]   VIEW: %s [V]", modes[SDL_clamp(s->sound, 0, 2)],
             view_label(screen.style));
    text(x + 4 * base, py + 33 * base, 1.28f * base, status, DIM);
    char dline[96];
    snprintf(dline, sizeof dline, "DIFFICULTY [TAB]: %s   MOTION [R]: %s", diff_label(s->difficulty),
             s->reduced_motion ? "REDUCED" : "FULL");
    text(x + 4 * base, py + 53 * base, 1.34f * base, dline, diff_color(s->difficulty));
    mixer_bar(x + 4 * base, py + 78 * base, mu, "MUSIC", "1/2", s->music, CYAN, s->sound == 0);
    mixer_bar(x + 4 * base, py + 102 * base, mu, "SFX", "3/4", s->effects, AMBER, s->sound < 2);

    const char *names[] = {"MOVE", "BOMB", "ACT", "DIFF", "VIEW", "QUIT"};
    const char *keys[] = {"WASD", "SPACE", "C", "TAB", "V", "Q"};
    float key = fmaxf(1, 1.85f * base);
    float label = key;
    float pos = x - 14 * base;
    float line = H - 56 * base;
    rect(0, line - 26 * base, W, H - line + 26 * base, 0x030615, 198);
    rect(0, line - 26 * base, W, 1, 0x78BAFF, 84);
    for (int i = 0; i < 6; i++) {
        float w = span(keys[i], key) + 6 * key;
        if (i == 5)
            pos = W - x - w - span(names[i], label) - 5 * key;
        rect(pos, line - 2 * key, w, key * 11, 0x214268, 210);
        rect(pos, line + 9 * key, w, key, 0x4675A2, 210);
        text(pos + 3 * key, line, key, keys[i], CYAN);
        pos += w + 5 * key;
        text(pos, line, label, names[i], WHITE);
        pos += span(names[i], label) + (W < 600 ? 6 : 13) * key;
    }
}

static void gauge(float x, float y, float u, const char *name, int value, int max, int color) {
    text(x, y, u, name, DIM);
    y += 10 * u;
    for (int i = 0; i < max; i++) {
        float len = 30 * u / max;
        strip(x + 2 * u, y, x, y + 5 * u, len - 1.6f * u, len - 1.6f * u, i < value ? color : 0x263552,
              i < value ? color : 0x263552, 255);
        x += len;
    }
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
// across the sky, and everything else small under the header.
static void message(const FrameData *s, const char *sector, const char *wave, const char *notice, float u,
                    bool parts_below_header) {
    bool alarm = notice[0] == '!', cheer = notice[0] == '*', arrival = !strcmp(notice, sector);
    // The banner of an approaching boss says its alarm already.
    bool banner = s->boss == 2;
    if (s->phase != 1 || !s->notice || !notice[0] || !strcmp(notice, wave) || (banner && alarm))
        return;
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
            return;
        }
        rect(W * .5f - w * .5f, y - 3 * size, w, 13 * size, DARK, 207);
        rect(W * .5f - w * .5f, y - 3 * size, size, 13 * size, color, 255);
        rect(W * .5f + w * .5f - size, y - 3 * size, size, 13 * size, color, 255);
        center(W * .5f, y, size, line, color);
        fade = 1.f;
        return;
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

// The run report stays on screen until the player chooses a retry or the next loop.
// The goal and medal text come from the same rules as the terminal display.
static void results(const FrameData *s, const char *sector, const char *next, const char *goal, const char *news) {
    bool won = s->phase == 5;
    bool keep_flying = won && s->lives > 0;
    const int accent = won ? AMBER : PINK;
    float t = fminf(H / 660, W / 750);
    float mid = W * .5f, x = mid - 348 * t, y = (H + header_height()) * .5f - 240 * t;
    float w = 696 * t, h = 480 * t;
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
    const char *heading = won ? "THE ARCHITECT FALLS" : "GAME OVER";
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
    if (keep_flying)
        snprintf(buf, sizeof buf, "KEEP YOUR SHIP, UPGRADES AND SCORE  //  %s", diff_label(s->difficulty));
    else
        snprintf(buf, sizeof buf, "RETRY ACT [C]  %s     DIFFICULTY [TAB]  %s",
                 faction_short(s->start_faction), diff_label(s->difficulty));
    center(mid, y + 329 * t, t * 1.94f, buf, diff_color(s->difficulty));
    const char *action = keep_flying ? next : "RETRY";
    float size = t * 2.65f;
    if (s->ready)
        launch(mid - (42 + 3 * strlen(action)) * size, y + 364 * t, size, action, s->reduced_motion ? 0.f : s->clock);
    center(mid, y + 445 * t, t * 1.9f, "M  AUDIO MODE      T  TITLE      Q  QUIT", DIM);
    fade = 1.f;
}

static void hud(const FrameData *s, const char *sector, const char *wave, const char *notice, const char *news,
                const Instance *objects, size_t count) {
    char buf[128];
    const char *next = wave;
    if (s->phase == 5) wave = "VICTORY";
    float h = header_height();
    float u = h / 27.f, mid = W * .48f;
    rect(0, 0, W, h, 0x060B20, 245);
    rect(0, h - 1, W, 1, 0x2C4068, 220);
    if (compact_hud()) {
        u = fmaxf(1, h / 37.f);
        snprintf(buf, sizeof buf, "%07d", s->score);
        text(5 * u, 4 * u, u * 1.36f, buf, WHITE);
        chain_meter(s, u, 68 * u, 3 * u);
        snprintf(buf, sizeof buf, "HP %d   S %d   G %d   B %d", s->lives, s->shield, s->gun, s->bombs);
        right(W - 5 * u, 5 * u, u, buf, AMBER);
        int color = s->boss == 3 ? AMBER : s->boss ? PINK : faction_color(s->faction);
        snprintf(buf, sizeof buf, "LV %02d/100  %s  /  %s", s->sector, sector, s->boss == 3 ? "CORE EXPOSED 2X" : wave);
        center(.5f * W, 19 * u, fminf(u, (W - 8 * u) / (strlen(buf) * 6.f)), buf, color);
        rect(0, h - 2 * u, W * s->progress, 2 * u, color, 255);
    } else {
        text(10 * u, 10 * u, u, "SCORE", CYAN);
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
        if (s->boss && s->boss_parts > 0)
            snprintf(wlabel, sizeof wlabel, "%s  [%d PARTS]", wave, s->boss_parts);
        else
            snprintf(wlabel, sizeof wlabel, "%s", wave);
        float w_room = fmaxf(48.f, (W - 186 * u - (mid + 6 * u)) / fmaxf(1.f, u));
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
        // Visibly highlight Hull & Shield gauges on damage or critical/low status!
        bool hull_flash = s->damage > 0.08f;
        bool hull_crit = s->phase == 1 && s->lives == 1;
        bool shld_flash = s->damage < -0.08f;
        bool shld_low = s->phase == 1 && s->shield == 1;
        float h_pulse = s->reduced_motion ? .5f : (.5f + .5f * sinf(s->clock * 16.f));
        if (hull_flash || hull_crit) {
            rect(W - 180 * u, 3 * u, 42 * u, 19 * u, hull_flash ? PINK : 0x5A0A1A,
                 hull_flash ? (int)((s->reduced_motion ? 95 : 160) * s->damage) : (int)(70 + 95 * h_pulse));
            if (hull_crit)
                rect(W - 180 * u, 21 * u, 42 * u, 1.5f * u, blend(PINK, AMBER, h_pulse), 240);
        }
        gauge(W - 176 * u, 6 * u, u, "HULL", s->lives, 5,
              hull_flash ? WHITE : (hull_crit ? blend(PINK, 0xFF2030, h_pulse) : PINK));
        if (shld_flash) {
            rect(W - 137 * u, 3 * u, 42 * u, 19 * u, CYAN,
                 (int)((s->reduced_motion ? 95 : 165) * (-s->damage)));
        }
        float shld_pulse = s->reduced_motion ? .5f : (.5f + .5f * sinf(s->clock * 24.f));
        int shld_col = shld_flash ? WHITE : (shld_low ? blend(CYAN, AMBER, shld_pulse) : CYAN);
        gauge(W - 133 * u, 6 * u, u, "SHLD", s->shield, 3, shld_col);
        if (s->shield == 0 && s->phase == 1)
            rect(W - 133 * u, 18 * u, 26 * u, 1.2f * u, 0x7A2438, 220);
        gauge(W - 90 * u, 6 * u, u, "GUN", s->gun, 4, 0x8EFF99);
        text(W - 47 * u, 6 * u, u, "BOMBS", DIM);
        snprintf(buf, sizeof buf, "%02d", SDL_min(s->bombs, 99));
        text(W - 47 * u, 15 * u, u, buf, AMBER);
    }
    if (screen.left > .5f) {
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
    overdrive_meter(s, u);
    bool parts_below = boss_targets(s, u);
    message(s, sector, wave, notice, u, parts_below);
    medal(s, news, u);
    if (s->demo)
        demo(s, u);
    for (size_t j = 0; j < count; j++) {
        const Instance *a = objects + j;
        int mid = (int)(a->mesh + .5f);
        if (mid != 12 && mid != 24 && mid != 25)
            continue;
        float x = screen.left + a->x * screen.unit, y = screen.top + a->y * screen.unit;
        if (y < h + 6 * u)
            continue;
        // Open neon corner reticle + subtle bottom micro-tag so the spinning 3D weapon/shield/warhead shines through!
        int col = mid == 24 ? CYAN : mid == 25 ? AMBER : 0x72FF78;
        const char *tag = mid == 24 ? "SHLD" : mid == 25 ? "BOMB" : "GUN";
        float pulse = s->reduced_motion ? .5f : (.5f + .5f * sinf(s->clock * 11.f + x * .05f));
        float r = (10.5f + pulse * 1.4f) * u;
        float arm = 3.8f * u, th = fmaxf(1.2f, 1.15f * u);
        int edge = blend(col, WHITE, pulse * .35f);
        // 4 sleek open targeting corners around the 3D capsule
        rect(x - r, y - r, arm, th, edge, 225);
        rect(x - r, y - r, th, arm, edge, 225);
        rect(x + r - arm, y - r, arm, th, edge, 225);
        rect(x + r - th, y - r, th, arm, edge, 225);
        rect(x - r, y + r - th, arm, th, edge, 225);
        rect(x - r, y + r - arm, th, arm, edge, 225);
        rect(x + r - arm, y + r - th, arm, th, edge, 225);
        rect(x + r - th, y + r - arm, th, arm, edge, 225);
        // Crisp compact tag pill tucked cleanly below the capsule (never covering the 3D model)
        float tu = .72f * u;
        float tw = span(tag, tu) + 4.f * u;
        float ty = y + r + 1.8f * u;
        rect(x - tw * .5f, ty, tw, 6.8f * u, 0x050A1C, 195);
        center(x, ty + 1.1f * u, tu, tag, edge);
    }
    if (s->phase == 4) {
        // Between-stage Ship Upgrade Hangar overlay: pick 1 of 3 permanent upgrades!
        float t = fminf(H / 720, W / 860);
        float cw = 820 * t, ch = 410 * t;
        float cx = W * .5f - cw * .5f, cy = H * .5f - ch * .5f;
        int lv[3] = {s->upgrades & 15, (s->upgrades >> 4) & 15, (s->upgrades >> 8) & 15};
        int pick = (s->upgrades >> 12) & 3;
        fade = SDL_clamp(s->panel, 0.f, 1.f);
        rect(cx, cy, cw, ch, 0x050B20, 238);
        rect(cx, cy, cw, 3, CYAN, 245);
        rect(cx, cy + ch - 2, cw, 2, 0x2F5288, 220);
        rect(cx, cy, 2, ch, 0x2F5288, 220);
        rect(cx + cw - 2, cy, 2, ch, 0x2F5288, 220);
        center(W * .5f, cy + 24 * t, 3.8f * t, "STAGE CLEAR  //  SHIP UPGRADE", WHITE);
        snprintf(buf, sizeof buf, "NEXT: LEVEL %02d/100  %s  (%s)", s->sector, sector, diff_label(s->difficulty));
        center(W * .5f, cy + 66 * t, 1.75f * t, buf, CYAN);
        static const char *titles[3] = {"RAPID FIRE", "AEGIS HULL", "THRUSTERS"};
        static const char *keys[3] = {"[1]", "[2]", "[3]"};
        // What the ship would really get, as it is now.
        const char *line1[3] = {lv[0] < 3 ? "FASTER FIRE RATE" : lv[0] == 3 ? "5-WAY AT FULL GUN" : "TOP FIRE RATE",
                                s->lives < 5 ? "+1 HULL REPAIR" : "HULL IS WHOLE",
                                lv[2] < 4 ? "+14% SHIP SPEED" : "TOP SHIP SPEED"};
        const char *line2[3] = {s->gun < 4 ? "+1 WEAPON POWER" : lv[0] < 4 ? "WEAPON AT FULL" : "+1000 POINTS",
                                s->shield < 3 || s->lives < 5 || lv[1] < 4 ? "FULL SHIELDS" : "+1000 POINTS",
                                "+2 NOVA BOMBS"};
        const char *line3[3] = {"", lv[1] < 4 ? "SAFE LONGER WHEN HIT" : "", ""};
        static const int cols[3] = {0x8EFF99, CYAN, AMBER};
        float card_w = 242 * t, card_h = 220 * t, gap = 20 * t;
        float start_x = W * .5f - (card_w * 3.f + gap * 2.f) * .5f;
        float card_y = cy + 106 * t;
        for (int i = 0; i < 3; i++) {
            float x0 = start_x + i * (card_w + gap);
            bool sel = (i == pick);
            int accent = cols[i];
            rect(x0, card_y, card_w, card_h, sel ? 0x101E42 : 0x09112A, 235);
            rect(x0, card_y, card_w, sel ? 4 : 2, accent, sel ? 255 : 170);
            rect(x0, card_y + card_h - 2, card_w, 2, sel ? accent : 0x28406E, 220);
            rect(x0, card_y, 2, card_h, sel ? accent : 0x28406E, 220);
            rect(x0 + card_w - 2, card_y, 2, card_h, sel ? accent : 0x28406E, 220);
            center(x0 + card_w * .5f, card_y + 18 * t, 2.2f * t, keys[i], sel ? WHITE : accent);
            center(x0 + card_w * .5f, card_y + 52 * t, 2.0f * t, titles[i], accent);
            // Upgrade level pips (0..4)
            float pip_w = 34 * t, pip_gap = 6 * t;
            float px0 = x0 + card_w * .5f - (pip_w * 4.f + pip_gap * 3.f) * .5f;
            for (int k = 0; k < 4; k++) {
                rect(px0 + k * (pip_w + pip_gap), card_y + 84 * t, pip_w, 8 * t,
                     k < lv[i] ? accent : 0x233352, 240);
            }
            if (lv[i] >= 4) {
                center(x0 + card_w * .5f, card_y + 104 * t, 1.35f * t, "MAXED (4 / 4)", AMBER);
            } else {
                snprintf(buf, sizeof buf, "LEVEL %d / 4", lv[i]);
                center(x0 + card_w * .5f, card_y + 104 * t, 1.35f * t, buf, DIM);
            }
            center(x0 + card_w * .5f, card_y + 134 * t, 1.5f * t, line1[i], WHITE);
            center(x0 + card_w * .5f, card_y + 160 * t, 1.5f * t, line2[i], WHITE);
            center(x0 + card_w * .5f, card_y + 186 * t, 1.35f * t, line3[i], DIM);
        }
        // Dim until it takes a choice.
        center(W * .5f, cy + ch - 38 * t, 1.75f * t, "PRESS 1 / 2 / 3   OR   A/D + SPACE TO INSTALL",
               s->ready ? AMBER : 0x4A5878);
        fade = 1.f;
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
        mixer_bar(mx, cy + 122 * t, mu, "MUSIC", "1/2", s->music, CYAN, s->sound == 0);
        mixer_bar(mx, cy + 158 * t, mu, "SFX", "3/4", s->effects, AMBER, s->sound < 2);
        snprintf(buf, sizeof buf, "MODE [M]: %s     VIEW [V]: %s",
                 modes[SDL_clamp(s->sound, 0, 2)], view_label(screen.style));
        center(W * .5f, cy + 206 * t, t * 1.72f, buf, DIM);
        snprintf(buf, sizeof buf, "DETAIL [-/+]: %+d (%s)   MOTION [R]: %s   FPS [F3]",
                 screen.density, detail_tag(screen.density), s->reduced_motion ? "REDUCED" : "FULL");
        center(W * .5f, cy + 238 * t, t * 1.54f, buf, DIM);
        center(W * .5f, cy + 272 * t, t * 1.65f, "MOVE: WASD / MOUSE / STICK    BOMB: SPACE / A / RT", CYAN);
        launch(W * .5f - 135 * t, cy + ch - 116 * t, t * 2.45f, "RESUME", s->clock);
        center(W * .5f, cy + ch - 34 * t, t * 1.7f, "M  AUDIO MODE      T  TITLE      Q  QUIT", DIM);
        fade = 1.f;
    }
}

static void markers(const FrameData *s, const Marker *list, size_t n) {
    float pitch = screen.unit, u = fmaxf(1, pitch * .124f);
    float pulse = .5f + .5f * sinf(s->time * 19.f);
    float bottom = screen.top + screen.tall;
    char buf[32];
    for (size_t j = 0; j < n; j++) {
        const Marker *m = list + j;
        float x = screen.left + m->x * pitch, y = screen.top + m->y * pitch;
        if (m->kind == 6) {
            // Keep the payout beside the hull, away from the pilot's line of fire.
            if (m->value)
                snprintf(buf, sizeof buf, "GRAZE +%d%%", m->value);
            else
                snprintf(buf, sizeof buf, "GRAZE");
            float k = fmaxf(1.f, pitch * .245f), width = span(buf, k) + 10 * k;
            bool left = x >= W * .5f;
            float px = left ? x - 5 * pitch - width : x + 5 * pitch;
            float py = SDL_min(y - 6 * k, bottom - 14 * k);
            // During a barrage, keep the flight path clear of readouts.
            if (s->boss && screen.left >= width + 5 * pitch) {
                px = screen.left - width - 4 * pitch;
                py = screen.top + screen.tall * .53f;
                left = true;
            }
            rect(px, py, width, 13 * k, 0x031826, 216);
            rect(left ? px + width - 1.5f * k : px, py, 1.5f * k, 13 * k, CYAN, 255);
            text(px + 5 * k, py + 3 * k, k, buf, CYAN);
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
            if (m->value) {
                rect(x - 1.5f * pitch, y, 3 * pitch, bottom - y, PINK, 17);
                for (float a = y; a < bottom - pitch; a += 2.7f * pitch)
                    rect(x, a, u, pitch, PINK, 136);
            }
            rect(x - 7 * u, y - 10 * u, 14 * u, 20 * u, DARK, 218);
            center(x, y - 7 * u, 2 * u, "!", blend(AMBER, PINK, pulse));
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
              const char *news, const Instance *objects, size_t count, const Marker *marks, size_t total) {
    W = screen.w;
    H = screen.h;
    used = 0;
    fade = 1.f;
    if (s->phase == 1)
        markers(s, marks, total);
    if (s->phase == 0)
        title(s, news);
    else
        hud(s, sector, wave, notice, news, objects, count);
    float u = fminf(W / 640, H / 360);
    if (s->mix && s->phase == 1) {
        float mw = 198 * u, mh = 34 * u;
        float mx = W - mw - 8 * u, my = H - mh - 46 * u;
        rect(mx, my, mw, mh, 0x050A1E, 232);
        rect(mx, my, mw, 1, CYAN, 190);
        mixer_bar(mx + 6 * u, my + 6 * u, u * .92f, "MUSIC", "1/2", s->music, CYAN, s->sound == 0);
        mixer_bar(mx + 6 * u, my + 20 * u, u * .92f, "SFX", "3/4", s->effects, AMBER, s->sound < 2);
    }
    if (s->sound_notice) {
        const char *modes[] = {"SOUND ON", "EFFECTS ONLY", "MUTED"};
        rect(W - 96 * u, H - 73 * u, 90 * u, 20 * u, DARK, 230);
        right(W - 12 * u, H - 67 * u, u, modes[SDL_clamp(s->sound, 0, 2)], CYAN);
    }
    if (s->motion_notice) {
        const char *label = s->reduced_motion ? "MOTION: REDUCED" : "MOTION: FULL";
        float mw = span(label, u) + 14 * u;
        float my = s->sound_notice ? H - 96 * u : H - 73 * u;
        rect(W - mw - 6 * u, my, mw, 20 * u, DARK, 230);
        right(W - 12 * u, my + 6 * u, u, label, s->reduced_motion ? AMBER : CYAN);
    }
    if (s->phase == 1 && SDL_GetTicks() < screen.view_until) {
        char vbuf[80];
        if (screen.style == 1 || screen.style == 2)
            snprintf(vbuf, sizeof vbuf, "VIEW: %s", view_label(screen.style));
        else
            snprintf(vbuf, sizeof vbuf, "%s  |  DETAIL %+d (%s)", view_label(screen.style),
                     screen.density, detail_tag(screen.density));
        float vw = span(vbuf, u) + 14 * u;
        rect(W - vw - 6 * u, H - 26 * u, vw, 19 * u, 0x050A1E, 232);
        rect(W - vw - 6 * u, H - 26 * u, vw, 1, CYAN, 200);
        right(W - 13 * u, H - 20 * u, u, vbuf, screen.style == 2 ? AMBER : CYAN);
    }
    if (screen.info) {
        char stats[96];
        snprintf(stats, sizeof stats, "%.0f FPS   %.2f MS GPU   %d X %d   GL4.5", screen.fps, screen.gpu_ms, screen.w,
                 screen.h);
        rect(0, H - 15 * u, span(stats, u) + 8 * u, 15 * u, DARK, 245);
        text(u * 4, H - 11 * u, u, stats, AMBER);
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
