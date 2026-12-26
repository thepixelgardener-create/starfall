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
void build_letters(void) {
    static uint8_t bits[9][128 * 6];
    for (int i = 0; i < 128; i++)
        for (int y = 0; y < 7; y++)
            for (int x = 0; x < 5; x++)
                bits[y + 1][i * 6 + x] = (font[i][y] & (16 >> x)) ? 255 : 0;
    glTexImage2D(GL_TEXTURE_2D, 0, GL_R8, 128 * 6, 9, 0, GL_RED, GL_UNSIGNED_BYTE, bits);
}

typedef struct {
    float x, y;
    uint8_t r, g, b, a;
} Point;
static Point points[65536];
static unsigned used;
static GLuint vao, vbo, ink;
static float W, H;
enum {
    WHITE = 0xF5FAFF,
    DIM = 0xADBFE4,
    CYAN = 0x55E9FF,
    AMBER = 0xFFBB55,
    PINK = 0xFF5276,
    DARK = 0x090E23
};
void hud_open(void) {
    ink = program("#version 330 core\n"
                  "layout(location=0) in vec2 xy;layout(location=1) in vec4 rgba;uniform vec2 screen;"
                  "out vec4 c;void main(){c=rgba;gl_Position=vec4((xy/screen*2.-1.)*vec2(1,-1),0,1);}",
                  "#version 330 core\nin vec4 c;out vec4 color;void main(){color=c;}");
    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);
    glGenBuffers(1, &vbo);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glEnableVertexAttribArray(0);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(Point), NULL);
    glVertexAttribPointer(1, 4, GL_UNSIGNED_BYTE, GL_TRUE, sizeof(Point), (void *)8);
}
void hud_close(void) {
    glDeleteProgram(ink);
    glDeleteVertexArrays(1, &vao);
    glDeleteBuffers(1, &vbo);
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
    for (; *s; s++, x += u * 6) {
        const uint8_t *g = font[(unsigned char)*s & 127];
        for (int r = 0; r < 7; r++) {
            for (int j = 0; j < 5; j++) {
                if (!(g[r] & (16 >> j)))
                    continue;
                int start = j;
                while (j < 4 && (g[r] & (8 >> j)))
                    j++;
                float x1 = roundf(x + start * u), y1 = roundf(y + r * u);
                rect(x1, y1, roundf(x + (j + 1) * u) - x1, roundf(y + (r + 1) * u) - y1, c, 255);
            }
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

static void title(const FrameData *s) {
    float base = fminf(W / 1280, H / 720);
    float x = W * .102f, y = H * .415f - 122 * base;
    float u = 2.8f * base;
    wordmark(x, y, base * 5.16f);
    launch(x - 10 * base, y + 304 * base, u, "LAUNCH", s->time);
    if (s->best > 0) {
        char best[48];
        snprintf(best, sizeof best, "BEST  %07d", s->best);
        text(x, y - 48 * base, 2.4f * base, best, AMBER);
    }
    const char *names[] = {"MOVE", "BOMB", "SOUND", "VIEW", "QUIT"};
    const char *keys[] = {"WASD", "SPACE", "M", "V", "Q"};
    float key = fmaxf(1, 2 * base);
    float label = key;
    float pos = x - 14 * base;
    float line = H - 62 * base;
    rect(0, line - 29 * base, W, H - line + 29 * base, 0x030615, 188);
    rect(0, line - 29 * base, W, 1, 0x78BAFF, 76);
    for (int i = 0; i < 5; i++) {
        float w = span(keys[i], key) + 6 * key;
        if (i == 4)
            pos = W - x - w - span(names[i], label) - 5 * key;
        rect(pos, line - 2 * key, w, key * 11, 0x214268, 210);
        rect(pos, line + 9 * key, w, key, 0x4675A2, 210);
        text(pos + 3 * key, line, key, keys[i], CYAN);
        pos += w + 5 * key;
        text(pos, line, label, names[i], WHITE);
        pos += span(names[i], label) + (W < 600 ? 7 : 19) * key;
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
        snprintf(buf, sizeof buf, "%02d  %s", s->sector, sector);
        right(mid - 5 * u, 7 * u, fminf(1.0f, 117.f / (strlen(buf) * 6)) * u, buf, CYAN);
        rect(mid, 7 * u, u, 7 * u, 0x54628D, 255);
        text(mid + 6 * u, 7 * u, u, wave, s->boss ? PINK : WHITE);
        rect(mid - 84 * u, 18 * u, 168 * u, 2 * u, 0x263653, 255);
        rect(mid - 84 * u, 18 * u, 168 * u * SDL_clamp(s->progress, 0, 1), 2 * u, s->boss ? PINK : CYAN, 255);
        gauge(W - 176 * u, 6 * u, u, "HULL", s->lives, 5, PINK);
        gauge(W - 133 * u, 6 * u, u, "SHLD", s->shield, 3, CYAN);
        gauge(W - 90 * u, 6 * u, u, "GUN", s->gun, 4, 0x8EFF99);
        text(W - 47 * u, 6 * u, u, "BOMBS", DIM);
        snprintf(buf, sizeof buf, "%02d", SDL_min(s->bombs, 99));
        text(W - 47 * u, 15 * u, u, buf, AMBER);
    }
    if (screen.left > .5f) {
        rect(screen.left, screen.top, 1, screen.tall, 0x638FFF, 120);
        rect(screen.left + screen.wide - 1, screen.top, 1, screen.tall, 0x638FFF, 120);
    }
    if (s->phase == 1 && s->notice && notice[0] && strcmp(notice, wave)) {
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
    if (s->phase >= 2) {
        bool pause = s->phase == 2;
        float t = fminf(H / 720, W / 1000);
        center(W * .5f, H * .285f, 7.3f * t, pause ? "PAUSED" : "GAME OVER", WHITE);
        if (pause) {
            center(W * .5f, H * .403f, t * 2, "WASD / MOUSE   MOVE      SPACE   BOMB", CYAN);
            center(W * .5f, H * .46f, t * 2, "V   VIEW     +/-   GLYPHS     F   FULLSCREEN", DIM);
            snprintf(buf, sizeof buf, "1/2   MUSIC %3d%%       3/4   FX %3d%%", s->music * 10,
                     s->effects * 10);
            center(W * .5f, H * .517f, t * 2, buf, AMBER);
        } else {
            snprintf(buf, sizeof buf, "SCORE  %07d     BEST  %07d", s->score, s->best);
            center(W * .5f, H * .46f, t * 2.7f, buf, AMBER);
        }
        if (pause || s->ready)
            launch(W * .5f - 135 * t, H * .60f, t * 2.65f, pause ? "RESUME" : "RETRY", s->time);
        center(W * .5f, H * .765f, t * 2, "M   SOUND       Q   QUIT", DIM);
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

void draw_hud(const FrameData *s, const char *sector, const char *wave, const char *notice,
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
    if (s->mix && s->phase != 2) {
        char levels[64];
        snprintf(levels, sizeof levels, "MUSIC %d%%   FX %d%%", s->music * 10, s->effects * 10);
        rect(W - 139 * u, H - 73 * u, 133 * u, 20 * u, DARK, 230);
        right(W - 12 * u, H - 67 * u, u, levels, CYAN);
    }
    if (s->sound_notice) {
        const char *modes[] = {"SOUND ON", "EFFECTS ONLY", "MUTED"};
        rect(W - 96 * u, H - 73 * u, 90 * u, 20 * u, DARK, 230);
        right(W - 12 * u, H - 67 * u, u, modes[s->sound], CYAN);
    }
    if (screen.info) {
        char stats[80];
        snprintf(stats, sizeof stats, "%.0f FPS   %d X %d", screen.fps, screen.w, screen.h);
        rect(0, H - 15 * u, span(stats, u) + 8 * u, 15 * u, DARK, 245);
        text(u * 4, H - 11 * u, u, stats, AMBER);
    }
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glUseProgram(ink);
    glUniform2f(glGetUniformLocation(ink, "screen"), W, H);
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, used * sizeof(Point), points, GL_STREAM_DRAW);
    glDrawArrays(GL_TRIANGLES, 0, (GLsizei)used);
    glDisable(GL_BLEND);
}
