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

static void vertex(float x, float y, int c, int a) { points[used++] = (Point){x, y, c >> 16, c >> 8, c, a}; }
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

static void title(const FrameData *s) {
    float base = fminf(W / 1280, H / 720);
    float x = W * .092f, y = H * .345f - 110 * base;
    float u = 2.6f * base;
    wordmark(x, y, base * 4.85f);
    text(x + 2 * base, y + 252 * base, 1.55f * base, "6 SECTORS  //  DESTRUCTIBLE BOSSES  //  OPENGL 4.5", CYAN);
    launch(x - 10 * base, y + 286 * base, u, "LAUNCH", s->time);
    if (s->best > 0 || s->medals > 0) {
        char best[72];
        if (s->medals > 0)
            snprintf(best, sizeof best, "BEST  %07d     MEDALS  %d/6", s->best, s->medals);
        else
            snprintf(best, sizeof best, "BEST  %07d", s->best);
        text(x, y - 42 * base, 2.0f * base, best, AMBER);
    }
    // Separate Music & SFX volume + Difficulty panel directly on the Title menu.
    float py = y + 356 * base;
    float pw = 456 * base, ph = 110 * base;
    rect(x - 12 * base, py, pw, ph, 0x050A1C, 215);
    rect(x - 12 * base, py, pw, 2, 0x458CFF, 190);
    rect(x - 12 * base, py, 3, ph, CYAN, 220);
    float mu = 1.65f * base;
    const char *modes[] = {"ALL AUDIO", "SFX ONLY", "MUTED"};
    char status[96];
    snprintf(status, sizeof status, "AUDIO: %s [M]   VIEW: %s [V]", modes[SDL_clamp(s->sound, 0, 2)],
             view_label(screen.style));
    text(x + 4 * base, py + 11 * base, 1.32f * base, status, DIM);
    char dline[64];
    snprintf(dline, sizeof dline, "DIFFICULTY [TAB]:  %s", diff_label(s->difficulty));
    text(x + 4 * base, py + 31 * base, 1.48f * base, dline, diff_color(s->difficulty));
    mixer_bar(x + 4 * base, py + 56 * base, mu, "MUSIC", "1/2", s->music, CYAN, s->sound == 0);
    mixer_bar(x + 4 * base, py + 80 * base, mu, "SFX", "3/4", s->effects, AMBER, s->sound < 2);

    const char *names[] = {"MOVE", "BOMB", "DIFF", "MIX", "VIEW", "QUIT"};
    const char *keys[] = {"WASD", "SPACE", "TAB", "1-4", "V", "Q"};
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

static void hud(const FrameData *s, const char *sector, const char *wave, const char *notice,
                const Instance *objects, size_t count) {
    char buf[128];
    float h = header_height();
    float u = h / 27.f, mid = W * .48f;
    rect(0, 0, W, h, 0x060B20, 245);
    rect(0, h - 1, W, 1, 0x2C4068, 220);
    if (compact_hud()) {
        u = fmaxf(1, h / 37.f);
        snprintf(buf, sizeof buf, "%07d", s->score);
        text(5 * u, 4 * u, u * 1.36f, buf, WHITE);
        snprintf(buf, sizeof buf, "HP %d   S %d   G %d   B %d", s->lives, s->shield, s->gun, s->bombs);
        right(W - 5 * u, 5 * u, u, buf, AMBER);
        snprintf(buf, sizeof buf, "%02d  %s  /  %s", s->sector, sector, wave);
        center(.5f * W, 19 * u, u, buf, s->boss ? PINK : CYAN);
        rect(0, h - 2 * u, W * s->progress, 2 * u, s->boss ? PINK : CYAN, 255);
    } else {
        text(10 * u, 10 * u, u, "SCORE", CYAN);
        snprintf(buf, sizeof buf, "%07d", s->score);
        text(46 * u, 7 * u, 1.8f * u, buf, WHITE);
        if (s->combo > 1) {
            char chain[24];
            snprintf(chain, sizeof chain, "X%d", s->combo);
            float cx = 128 * u;
            rect(cx, 6 * u, 24 * u, 12 * u, 0x20183A, 235);
            rect(cx, 6 * u, 24 * u, u, s->combo >= 4 ? PINK : AMBER, 255);
            center(cx + 12 * u, 9 * u, 1.05f * u, chain, s->combo >= 4 ? PINK : AMBER);
        }
        snprintf(buf, sizeof buf, "%02d  %s", s->sector, sector);
        float s_room = fmaxf(48.f, (mid - 5 * u - 158 * u) / fmaxf(1.f, u));
        right(mid - 5 * u, 7 * u, fminf(1.0f, s_room / fmaxf(1.f, (float)strlen(buf) * 6.f)) * u, buf, CYAN);
        rect(mid, 7 * u, u, 7 * u, 0x54628D, 255);
        char wlabel[80];
        if (s->boss && s->boss_parts > 0)
            snprintf(wlabel, sizeof wlabel, "%s  [%d PODS]", wave, s->boss_parts);
        else
            snprintf(wlabel, sizeof wlabel, "%s", wave);
        float w_room = fmaxf(48.f, (W - 186 * u - (mid + 6 * u)) / fmaxf(1.f, u));
        float wu = fminf(1.0f, w_room / fmaxf(1.f, (float)strlen(wlabel) * 6.f)) * u;
        text(mid + 6 * u, 7 * u, wu, wlabel, s->boss ? PINK : WHITE);
        rect(mid - 84 * u, 18 * u, 168 * u, 2.2f * u, 0x263653, 255);
        rect(mid - 84 * u, 18 * u, 168 * u * SDL_clamp(s->progress, 0, 1), 2.2f * u, s->boss ? PINK : CYAN, 255);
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
        float h_pulse = .5f + .5f * sinf(s->time * 16.f);
        if (hull_flash || hull_crit) {
            rect(W - 180 * u, 3 * u, 42 * u, 19 * u, hull_flash ? PINK : 0x5A0A1A,
                 hull_flash ? (int)(160 * s->damage) : (int)(70 + 95 * h_pulse));
            if (hull_crit)
                rect(W - 180 * u, 21 * u, 42 * u, 1.5f * u, blend(PINK, AMBER, h_pulse), 240);
        }
        gauge(W - 176 * u, 6 * u, u, "HULL", s->lives, 5,
              hull_flash ? WHITE : (hull_crit ? blend(PINK, 0xFF2030, h_pulse) : PINK));
        if (shld_flash) {
            rect(W - 137 * u, 3 * u, 42 * u, 19 * u, CYAN, (int)(165 * (-s->damage)));
        }
        int shld_col = shld_flash ? WHITE : (shld_low ? blend(CYAN, AMBER, .5f + .5f * sinf(s->time * 24.f)) : CYAN);
        gauge(W - 133 * u, 6 * u, u, "SHLD", s->shield, 3, shld_col);
        if (s->shield == 0 && s->phase == 1)
            rect(W - 133 * u, 18 * u, 26 * u, 1.2f * u, 0x7A2438, 220);
        gauge(W - 90 * u, 6 * u, u, "GUN", s->gun, 4, 0x8EFF99);
        text(W - 47 * u, 6 * u, u, "BOMBS", DIM);
        snprintf(buf, sizeof buf, "%02d", SDL_min(s->bombs, 99));
        text(W - 47 * u, 15 * u, u, buf, AMBER);
    }
    if (screen.left > .5f) {
        // Retro neon arcade side rails + scrolling depth ticks (flashing crimson during Boss Alarm!).
        bool alarm = s->phase == 1 && s->boss == 2;
        float ap = alarm ? (.5f + .5f * sinf(s->time * 11.5f)) : 0.f;
        int rail_outer = alarm ? blend(0x2654A8, 0xC81028, ap) : 0x2654A8;
        int rail_inner = alarm ? blend(CYAN, PINK, ap) : CYAN;
        float lx = screen.left, rx = screen.left + screen.wide;
        rect(lx - 2, screen.top, 2, screen.tall, rail_outer, alarm ? 235 : 175);
        rect(lx, screen.top, 1, screen.tall, rail_inner, alarm ? 245 : 190);
        rect(rx - 1, screen.top, 1, screen.tall, rail_inner, alarm ? 245 : 190);
        rect(rx, screen.top, 2, screen.tall, rail_outer, alarm ? 235 : 175);
        float step_px = fmaxf(18.f, screen.unit * 2.5f);
        float scroll = fmodf(s->time * 95.f, step_px);
        for (float ty = screen.top + scroll; ty < screen.top + screen.tall - 2.f; ty += step_px) {
            rect(lx - 7, ty, 5, 1.5f, alarm ? blend(0x4E88D8, AMBER, ap) : 0x4E88D8, alarm ? 210 : 130);
            rect(rx + 2, ty, 5, 1.5f, alarm ? blend(0x4E88D8, AMBER, ap) : 0x4E88D8, alarm ? 210 : 130);
        }
    }
    if (s->phase == 1 && s->boss == 2) {
        // Classical arcade RED ALERT boss arrival warning banner across the vertical corridor!
        float pulse = .5f + .5f * sinf(s->time * 11.5f);
        float margin = fminf(8.f, screen.wide * .04f);
        float bx = screen.left + margin, bw = fmaxf(16.f, screen.wide - margin * 2.f);
        float cy = screen.top + screen.tall * .34f;
        const char *hdr = "WARNING  //  APPROACHING HUGE BATTLESHIP";
        float hu = fminf(1.38f * u, (bw - 24.f) / fmaxf(1.f, (float)strlen(hdr) * 6.f));
        const char *bname = notice[0] ? notice : wave;
        float bu = fminf(2.55f * u, (bw - 28.f) / fmaxf(1.f, (float)strlen(bname) * 6.f));
        float stripe_h = 2.2f * u;
        float bh = 7.f * hu + 7.f * bu + 18.f * u;
        float top_y = cy - bh * .5f;
        int red = blend(0xD81430, 0xFF3852, pulse);
        int warn_col = blend(AMBER, WHITE, pulse * .65f);
        rect(bx, top_y, bw, bh, 0x16030C, (int)(185 + 45 * pulse));
        // Classic scrolling hazard chevrons top & bottom.
        float stripe_w = fmaxf(18.f, 7.f * u);
        float shift = fmodf(s->time * 130.f, stripe_w * 2.f);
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
    } else if (s->phase == 1 && s->notice && notice[0] && strcmp(notice, wave)) {
        bool intro = notice[0] == '!' || !strcmp(notice, sector);
        float size = u * (intro ? 2.45f : 1.21f);
        float y = intro ? H * .35f : h + 8 * u;
        float w = span(notice, size) + 10 * size;
        int color = s->boss ? PINK : (intro ? WHITE : AMBER);
        rect(W * .5f - w * .5f, y - 3 * size, w, 13 * size, DARK, 207);
        rect(W * .5f - w * .5f, y - 3 * size, size, 13 * size, color, 255);
        rect(W * .5f + w * .5f - size, y - 3 * size, size, 13 * size, color, 255);
        center(W * .5f, y, size, notice, color);
    }
    for (size_t j = 0; j < count; j++) {
        const Instance *a = objects + j;
        if (a->mesh != 12)
            continue;
        float x = screen.left + a->x * screen.unit, y = screen.top + a->y * screen.unit;
        if (y < h + 5 * u)
            continue;
        const char *what = a->b > .6f ? "S" : a->r > .7f ? "B" : "G";
        rect(x - 4 * u, y - 5 * u, u * 8, u * 10, DARK, 224);
        center(x, y - 3.5f * u, u, what, WHITE);
    }
    if (s->phase == 4) {
        // Between-stage Ship Upgrade Hangar overlay: pick 1 of 3 permanent upgrades!
        float t = fminf(H / 720, W / 1100);
        float cw = 820 * t, ch = 410 * t;
        float cx = W * .5f - cw * .5f, cy = H * .5f - ch * .5f;
        int lv[3] = {s->upgrades & 15, (s->upgrades >> 4) & 15, (s->upgrades >> 8) & 15};
        int pick = (s->upgrades >> 12) & 3;
        rect(cx, cy, cw, ch, 0x050B20, 238);
        rect(cx, cy, cw, 3, CYAN, 245);
        rect(cx, cy + ch - 2, cw, 2, 0x2F5288, 220);
        rect(cx, cy, 2, ch, 0x2F5288, 220);
        rect(cx + cw - 2, cy, 2, ch, 0x2F5288, 220);
        center(W * .5f, cy + 24 * t, 3.8f * t, "STAGE CLEAR  //  SHIP UPGRADE", WHITE);
        snprintf(buf, sizeof buf, "NEXT: SECTOR %02d  %s  (%s)", s->sector, sector, diff_label(s->difficulty));
        center(W * .5f, cy + 66 * t, 1.75f * t, buf, CYAN);
        static const char *titles[3] = {"OVERDRIVE", "AEGIS HULL", "THRUSTERS"};
        static const char *keys[3] = {"[1]", "[2]", "[3]"};
        static const char *line1[3] = {"FASTER FIRE RATE", "+1 HULL REPAIR", "+14% SHIP SPEED"};
        static const char *line2[3] = {"+1 WEAPON POWER", "FULL MAX SHIELDS", "+2 NOVA BOMBS"};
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
            center(x0 + card_w * .5f, card_y + 140 * t, 1.5f * t, line1[i], WHITE);
            center(x0 + card_w * .5f, card_y + 168 * t, 1.5f * t, line2[i], WHITE);
        }
        center(W * .5f, cy + ch - 38 * t, 1.75f * t, "PRESS 1 / 2 / 3   OR   A/D + SPACE TO INSTALL", AMBER);
    } else if (s->phase >= 2) {
        bool pause = s->phase == 2;
        float t = fminf(H / 720, W / 1000);
        float cw = 640 * t, ch = pause ? 440 * t : 330 * t;
        float cx = W * .5f - cw * .5f, cy = H * .5f - ch * .5f;
        rect(cx, cy, cw, ch, 0x050A1E, 232);
        rect(cx, cy, cw, 3, pause ? CYAN : PINK, 240);
        rect(cx, cy + ch - 2, cw, 2, 0x2F5288, 210);
        rect(cx, cy, 2, ch, 0x2F5288, 210);
        rect(cx + cw - 2, cy, 2, ch, 0x2F5288, 210);
        center(W * .5f, cy + 32 * t, 6.2f * t, pause ? "PAUSED" : "GAME OVER", WHITE);
        if (pause) {
            const char *modes[] = {"ALL AUDIO", "SFX ONLY", "MUTED"};
            float mx = cx + 130 * t;
            float mu = 2.15f * t;
            mixer_bar(mx, cy + 122 * t, mu, "MUSIC", "1/2", s->music, CYAN, s->sound == 0);
            mixer_bar(mx, cy + 158 * t, mu, "SFX", "3/4", s->effects, AMBER, s->sound < 2);
            snprintf(buf, sizeof buf, "MODE [M]: %s     VIEW [V]: %s",
                     modes[SDL_clamp(s->sound, 0, 2)], view_label(screen.style));
            center(W * .5f, cy + 206 * t, t * 1.72f, buf, DIM);
            snprintf(buf, sizeof buf, "DETAIL [-/+]: %+d (%s)   FULLSCREEN [F]   FPS [F3]",
                     screen.density, detail_tag(screen.density));
            center(W * .5f, cy + 238 * t, t * 1.62f, buf, DIM);
            center(W * .5f, cy + 272 * t, t * 1.65f, "MOVE: WASD / MOUSE / STICK    BOMB: SPACE / A / RT", CYAN);
        } else {
            snprintf(buf, sizeof buf, "SCORE  %07d     BEST  %07d", s->score, s->best);
            center(W * .5f, cy + 114 * t, t * 2.4f, buf, AMBER);
            snprintf(buf, sizeof buf, "SECTOR %02d  %s     MEDALS  %d/6", s->sector, sector, s->medals);
            center(W * .5f, cy + 152 * t, t * 1.75f, buf, CYAN);
            snprintf(buf, sizeof buf, "DIFFICULTY [TAB]:  %s", diff_label(s->difficulty));
            center(W * .5f, cy + 184 * t, t * 1.55f, buf, diff_color(s->difficulty));
        }
        if (pause || s->ready)
            launch(W * .5f - 135 * t, cy + ch - 116 * t, t * 2.45f, pause ? "RESUME" : "RETRY", s->time);
        center(W * .5f, cy + ch - 34 * t, t * 1.7f, "M  AUDIO MODE       Q  QUIT", DIM);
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
        if (m->kind == 3) {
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
              const Instance *objects, size_t count, const Marker *marks, size_t total) {
    W = screen.w;
    H = screen.h;
    used = 0;
    if (s->phase == 1)
        markers(s, marks, total);
    if (s->phase == 0)
        title(s);
    else
        hud(s, sector, wave, notice, objects, count);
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
    if (screen.view_notice > 0) {
        screen.view_notice--;
        if (s->phase == 1) {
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
    }
    if (screen.info) {
        char stats[80];
        snprintf(stats, sizeof stats, "%.0f FPS   %d X %d   GL4.5", screen.fps, screen.w, screen.h);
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
