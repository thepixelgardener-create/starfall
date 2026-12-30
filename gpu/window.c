#include "engine.h"

static SDL_Window *window;
static SDL_GLContext context;
static bool vsync;
static Uint64 deadline, interval, sample;
static unsigned frames;
Display screen = {.cat_hover = -1};
bool diagnostic;

// Hot-plugged SDL3 gamepads + multi-source steering (Rakt / Bones patterns, MIT).
enum { MAX_PADS = 4, QUEUE_CAP = 32 };
enum { SRC_LETTER = 1, SRC_ARROW = 2, SRC_PAD_DPAD = 4, SRC_PAD_STICK = 8 };
typedef struct {
    SDL_Gamepad *device;
    SDL_JoystickID id;
    bool rt_down, rt_suppressed;
} Pad;
static Pad pads[MAX_PADS];
static int active_pad = -1;
static uint8_t steer_held[4]; // per-direction physical source bits for a, d, w, s
static uint8_t steer_suppressed[4]; // held across a pause, ignored until released
static int scrub_slot = -1;
static Input queue[QUEUE_CAP];
static int q_head, q_tail;
static float prev_flash, prev_damage;
static const int steer_keys[4] = {'a', 'd', 'w', 's'};

static void queue_push(int key, int down) {
    int next = (q_tail + 1) % QUEUE_CAP;
    if (next == q_head)
        return;
    queue[q_tail] = (Input){.key = key, .down = down};
    q_tail = next;
}

static int queue_pop(Input *out) {
    if (q_head == q_tail) return 0;
    *out = queue[q_head];
    q_head = (q_head + 1) % QUEUE_CAP;
    return 1;
}

static void steer_set(int dir, uint8_t src, bool down) {
    if (dir < 0 || dir >= 4)
        return;
    if (down && (steer_suppressed[dir] & src))
        return;
    if (!down)
        steer_suppressed[dir] &= (uint8_t)~src;
    uint8_t prev = steer_held[dir];
    if (down)
        steer_held[dir] |= src;
    else
        steer_held[dir] &= (uint8_t)~src;
    bool was = prev != 0;
    bool now = steer_held[dir] != 0;
    if (now != was)
        queue_push(steer_keys[dir], now ? 1 : 0);
}

static void steer_clear_mask(uint8_t mask, bool emit) {
    for (int d = 0; d < 4; d++) {
        uint8_t prev = steer_held[d];
        steer_held[d] &= (uint8_t)~mask;
        steer_suppressed[d] &= (uint8_t)~mask;
        if (emit && prev != 0 && steer_held[d] == 0)
            queue_push(steer_keys[d], 0);
    }
}

static void suppress_steering(void) {
    for (int d = 0; d < 4; d++) {
        steer_suppressed[d] |= steer_held[d];
        steer_held[d] = 0;
    }
}

// Narrow test hooks so Blood tests can verify multi-source steering and struct field-order ABI directly.
int sf_test_steer(int op, int dir, int src, int down, Input *out) {
    if (op == 0) {
        steer_clear_mask(0xff, false);
        q_head = q_tail = 0;
        return 1;
    }
    if (op == 1) {
        steer_set(dir, (uint8_t)src, down != 0);
        return 1;
    }
    if (op == 2) {
        steer_clear_mask((uint8_t)src, down != 0);
        return 1;
    }
    if (op == 3 && out) return queue_pop(out);
    if (op == 4) {
        suppress_steering();
        return 1;
    }
    return 0;
}

int sf_test_abi(const FrameData *f, const Instance *o, const Particle *p, const Marker *m, const Input *in) {
    if (!f || !o || !p || !m || !in)
        return 1;
    if (f->width != 101 || f->height != 102 || f->phase != 103 || f->sector != 104 || f->score != 105 ||
        f->best != 106 || f->lives != 107 || f->shield != 108 || f->gun != 109 || f->bombs != 110 ||
        f->sound != 111 || f->sound_notice != 112 || f->notice != 113 || f->boss != 114 || f->step != 115 ||
        f->ready != 116 || f->music != 117 || f->effects != 118 || f->mix != 119 || f->combo != 120 ||
        f->boss_armor != 121 || f->boss_parts != 122 || f->medals != 123 || f->best_sector != 124 ||
        f->difficulty != 125 || f->upgrades != 126 || f->demo != 127 || f->record != 128 || f->bosses != 129 ||
        f->chain != 130 || f->best_chain != 131 || f->reduced_motion != 132 || f->motion_notice != 133 ||
        f->toast_seq != 134 || f->part0 != 135 || f->part1 != 136 || f->part2 != 137 || f->part3 != 138 ||
        f->faction != 139 || f->sky_theme != 140 || f->overdrive != 141 || f->overdrive_left != 142 ||
        f->grazes != 143 || f->start_faction != 144 || f->max_lives != 145 || f->max_shield != 146 ||
        f->max_gun != 147 || f->max_bombs != 148 || f->credits != 149 || f->bomb_cd != 150 ||
        f->bomb_radius != 151 || f->upgrades2 != 152 || f->upg_afford != 153 || f->change_stat != 154 ||
        f->change_left != 155 || f->sector_event != 156 || f->soundtrack != 157 || f->ost_notice != 158 ||
        f->gun_boost != 159 || f->hangar_used != 160 || f->run_mode != 161 || f->over_flags != 162 ||
        f->replay_total != 163 || f->replay_meta != 164)
        return 2;
    if (f->time != 1.5f || f->progress != 2.5f || f->warp != 3.5f || f->flash != 4.5f || f->shake != 5.5f ||
        f->pan != 6.5f || f->damage != 7.5f || f->clock != 8.5f || f->panel != 9.5f || f->chain_left != 10.5f ||
        f->dust_offset != 11.5f)
        return 3;
    if (o->x != 1.f || o->y != 2.f || o->scale != 3.f || o->yaw != 4.f || o->pitch != 5.f || o->roll != 6.f ||
        o->hit != 7.f || o->mesh != 8.f || o->r != 9.f || o->g != 10.f || o->b != 11.f || o->glow != 12.f)
        return 4;
    if (p->x != 21.f || p->y != 22.f || p->w != 23.f || p->h != 24.f || p->r != 25.f || p->g != 26.f ||
        p->b != 27.f || p->power != 28.f || p->kind != 29.f || p->angle != 30.f || p->age != 31.f || p->seed != 32.f)
        return 5;
    if (m->x != 41.f || m->y != 42.f || m->kind != 43 || m->value != 44)
        return 6;
    if (in->key != 51 || in->down != 52 || in->x != 53 || in->y != 54)
        return 7;
    return 0;
}

static void pad_open(SDL_JoystickID id) {
    for (int i = 0; i < MAX_PADS; i++)
        if (pads[i].device && pads[i].id == id)
            return;
    SDL_Gamepad *g = SDL_OpenGamepad(id);
    if (!g)
        return;
    for (int i = 0; i < MAX_PADS; i++) {
        if (!pads[i].device) {
            pads[i] = (Pad){.device = g, .id = id};
            if (active_pad < 0)
                active_pad = i;
            return;
        }
    }
    SDL_CloseGamepad(g);
}

static void pad_release(int phase) {
    steer_clear_mask(SRC_PAD_DPAD | SRC_PAD_STICK, true);
    if (phase == 1)
        queue_push(-1, 0);
}

static void pad_select(int pad) {
    if (pad == active_pad) return;
    // Steering follows the active pad. Each trigger stays latched until its own release.
    pad_release(0);
    active_pad = pad;
}

static void pad_close(Pad *pad) {
    if (pad->device) {
        SDL_RumbleGamepad(pad->device, 0, 0, 0);
        SDL_CloseGamepad(pad->device);
    }
    *pad = (Pad){0};
}

static void pad_close_id(SDL_JoystickID id) {
    for (int i = 0; i < MAX_PADS; i++) {
        if (pads[i].device && pads[i].id == id) {
            pad_close(&pads[i]);
            if (active_pad == i) {
                pad_release(screen.phase);
                active_pad = -1;
                for (int k = 0; k < MAX_PADS; k++)
                    if (pads[k].device) {
                        active_pad = k;
                        break;
                    }
            }
            return;
        }
    }
}

static void pad_close_all(void) {
    for (int i = 0; i < MAX_PADS; i++)
        pad_close(&pads[i]);
    active_pad = -1;
    steer_clear_mask(SRC_PAD_DPAD | SRC_PAD_STICK, false);
}

void sf_reset_rumble(void) {
    prev_flash = prev_damage = 0.f;
    for (int i = 0; i < MAX_PADS; i++)
        if (pads[i].device)
            SDL_RumbleGamepad(pads[i].device, 0, 0, 0);
}

static void pad_rumble(Uint16 low, Uint16 high, Uint32 ms) {
    if (diagnostic)
        return;
    if (active_pad >= 0 && pads[active_pad].device) {
        SDL_RumbleGamepad(pads[active_pad].device, low, high, ms);
        return;
    }
    for (int i = 0; i < MAX_PADS; i++)
        if (pads[i].device)
            SDL_RumbleGamepad(pads[i].device, low, high, ms);
}

void pad_update_rumble(const FrameData *s) {
    if (diagnostic)
        return;
    if (s->phase != 1 || s->demo) {
        if (prev_flash > 0.f || fabsf(prev_damage) > 0.01f)
            sf_reset_rumble();
        prev_flash = 0.f;
        prev_damage = 0.f;
        return;
    }
    if (s->flash > prev_flash + 0.35f)
        pad_rumble(0xE000, 0xB000, 260);
    else if (s->damage > 0.85f && prev_damage <= 0.85f)
        pad_rumble(0xFFFF, 0x9000, 220);
    else if (s->damage < -0.85f && prev_damage >= -0.85f)
        pad_rumble(0x5000, 0xD000, 130);
    prev_flash = s->flash;
    prev_damage = s->damage;
}

static bool pad_axis_engaged(int axis, float value) {
    if (axis == SDL_GAMEPAD_AXIS_RIGHT_TRIGGER)
        return value > .45f;
    return (axis == SDL_GAMEPAD_AXIS_LEFTX || axis == SDL_GAMEPAD_AXIS_LEFTY) && fabsf(value) > .24f;
}

static void pad_trigger(int index, float rt, bool lost_focus) {
    Pad *pad = &pads[index];
    if (lost_focus) {
        pad->rt_suppressed = rt > .30f;
        pad->rt_down = false;
        return;
    }
    if (pad->rt_suppressed) {
        if (rt <= .30f) pad->rt_suppressed = false;
        return;
    }
    bool fired = pad->rt_down ? rt > .30f : pad_axis_engaged(SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, rt);
    if (fired != pad->rt_down) {
        pad->rt_down = fired;
        if (fired) pad_select(index);
        queue_push(' ', fired);
    }
}

static int pad_back_key(int phase) {
    if (phase == 0 || phase == 3) return 9;
    if (phase == 2 || phase == 5 || phase == 6 || phase == 7) return 't';
    return 0;
}

// Exercise the real edge detectors without opening an SDL device. Drain with sf_test_steer.
int sf_test_pad_guard(int op, float value) {
    switch (op) {
    case 0:
        for (int i = 0; i < MAX_PADS; i++)
            pads[i].rt_down = pads[i].rt_suppressed = false;
        active_pad = -1;
        return sf_test_steer(0, 0, 0, 0, NULL);
    case 1: case 2:
        pad_trigger(0, value, op == 2);
        return 1;
    case 3: return pad_axis_engaged(SDL_GAMEPAD_AXIS_LEFTX, value);
    case 4: return pad_axis_engaged(SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, value);
    case 5: pad_release((int)value); return 1;
    case 6: pad_select(value == 0.f ? 0 : 1); return 1;
    case 7: pad_trigger(1, value, false); return 1;
    case 8: return pad_back_key((int)value);
    default: return 0;
    }
}

static void pad_sync_steering(SDL_Gamepad *g) {
    if (!g)
        return;
    float lx = SDL_GetGamepadAxis(g, SDL_GAMEPAD_AXIS_LEFTX) / 32767.f;
    float ly = SDL_GetGamepadAxis(g, SDL_GAMEPAD_AXIS_LEFTY) / 32767.f;
    float mag = hypotf(lx, ly);
    // Radial deadzone with hysteresis so neutral stick jitter never chatters.
    bool stick_active = (steer_held[0] | steer_held[1] | steer_held[2] | steer_held[3]) & SRC_PAD_STICK;
    float dead = stick_active ? 0.18f : 0.24f;
    if (mag < dead) {
        lx = 0.f;
        ly = 0.f;
    }
    bool stick[4] = {
        lx < -((steer_held[0] & SRC_PAD_STICK) ? 0.18f : 0.24f),
        lx > ((steer_held[1] & SRC_PAD_STICK) ? 0.18f : 0.24f),
        ly < -((steer_held[2] & SRC_PAD_STICK) ? 0.18f : 0.24f),
        ly > ((steer_held[3] & SRC_PAD_STICK) ? 0.18f : 0.24f),
    };
    bool dpad[4] = {
        SDL_GetGamepadButton(g, SDL_GAMEPAD_BUTTON_DPAD_LEFT),
        SDL_GetGamepadButton(g, SDL_GAMEPAD_BUTTON_DPAD_RIGHT),
        SDL_GetGamepadButton(g, SDL_GAMEPAD_BUTTON_DPAD_UP),
        SDL_GetGamepadButton(g, SDL_GAMEPAD_BUTTON_DPAD_DOWN),
    };
    for (int d = 0; d < 4; d++) {
        steer_set(d, SRC_PAD_STICK, stick[d]);
        steer_set(d, SRC_PAD_DPAD, dpad[d]);
    }
}

void sf_close(void) {
    pad_close_all();
    if (context) {
        renderer_close();
        SDL_GL_DestroyContext(context);
        context = NULL;
    }
    SDL_DestroyWindow(window);
    window = NULL;
    SDL_Quit();
}

static void size(void) {
    SDL_GetWindowSizeInPixels(window, &screen.w, &screen.h);
    screen.w = SDL_max(screen.w, 1);
    screen.h = SDL_max(screen.h, 1);
}

// A small reserved strip keeps gauges clear of approaching enemies. Fit the
// whole arena even mid-run, without moving a single collision boundary.
void viewport_fit(int width, int height, bool replay) {
    size();
    float header = header_height();
    float available = screen.h - header - (replay ? replay_footer(screen.w, screen.h) : 0.f);
    screen.unit = fminf(screen.w / (float)width, available / (height * 2.f));
    screen.wide = width * screen.unit;
    screen.tall = height * 2 * screen.unit;
    screen.left = (screen.w - screen.wide) * .5f;
    screen.top = header + (available - screen.tall) * .5f;
}

// The showcase fills the drawable below the header, even on a narrow phone-shaped window.
int sf_bay_size(int *w, int *h) {
    size();
    *w = screen.w;
    *h = screen.h;
    int width = (int)lroundf(60 * screen.w / (screen.h - header_height()));
    return SDL_max(1, width);
}

int sf_width(void) {
    int w, h;
    int width = sf_bay_size(&w, &h);
    return SDL_clamp(width, 54, 150);
}

// Vertical arcade corridor ("longer than wide"): 46 rows = 92 units tall, max 76 units wide (0.83 ratio).
int sf_play_width(void) {
    size();
    int fit = (int)lroundf(92 * screen.w / fmaxf(1.f, screen.h - header_height()));
    return SDL_clamp(fit, 54, 76);
}

void sf_set_display(int style, int density) {
    screen.style = SDL_clamp(style, 0, 4);
    screen.density = SDL_clamp(density, -5, 7);
}

void sf_get_display(int *style, int *density) {
    if (style)
        *style = screen.style;
    if (density)
        *density = screen.density;
}

static void pacing(void) {
    const SDL_DisplayMode *mode = SDL_GetCurrentDisplayMode(SDL_GetDisplayForWindow(window));
    float hz = mode && mode->refresh_rate > 0 ? mode->refresh_rate : 60.f;
    interval = (Uint64)(1.e9 / SDL_clamp(hz, 48.f, 144.f));
    deadline = 0;
}

int sf_open(int mode, const uint8_t *name, size_t n) {
    char version[16] = "";
    memcpy(version, name, SDL_min(n, sizeof version - 1));
    diagnostic = mode == 2;
    screen = (Display){.cat_hover = -1};
    vsync = false;
    deadline = interval = sample = 0;
    frames = 0;
    q_head = q_tail = 0;
    scrub_slot = -1;
    steer_clear_mask(0xff, false);
    prev_flash = prev_damage = 0.f;
    SDL_SetAppMetadata("Starfall", version, "org.starfall.Arcade");
    if (!SDL_Init(diagnostic ? SDL_INIT_VIDEO : (SDL_INIT_VIDEO | SDL_INIT_GAMEPAD))) {
        if (diagnostic || !SDL_Init(SDL_INIT_VIDEO))
            goto fail;
    }
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 4);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 5);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_WindowFlags flags = SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY;
    if (!mode)
        flags |= SDL_WINDOW_FULLSCREEN;
    if (diagnostic)
        flags |= SDL_WINDOW_HIDDEN;
    int width = 1280, height = 720;
    const char *resolution = SDL_getenv("STARFALL_SIZE");
    if (diagnostic && resolution) {
        int x, y;
        if (sscanf(resolution, "%dx%d", &x, &y) == 2 && x >= 320 && x <= 7680 && y >= 240 && y <= 4320) {
            width = x;
            height = y;
        }
    }
    window = SDL_CreateWindow("Starfall", width, height, flags);
    if (!window)
        goto fail;
    SDL_SetWindowMinimumSize(window, 480, 320);
    context = SDL_GL_CreateContext(window);
    if (!context)
        goto fail;
    // Wayland presents at vblank itself. Waiting for an additional EGL
    // callback can halve the delivered refresh rate on nested compositors.
    bool pace = diagnostic || !strcmp(SDL_GetCurrentVideoDriver(), "wayland");
    vsync = SDL_GL_SetSwapInterval(pace ? 0 : 1) && !pace;
    pacing();
    if (diagnostic || SDL_getenv("STARFALL_STATS")) {
        fprintf(stderr, "Starfall | %s | %s | %s\n", glGetString(GL_RENDERER), glGetString(GL_VERSION),
                diagnostic ? "unpaced" : (vsync ? "vsync" : "timer"));
        screen.info = !diagnostic;
    }
    if (diagnostic) {
        const char *st = SDL_getenv("STARFALL_STYLE");
        const char *dn = SDL_getenv("STARFALL_DENSITY");
        if (st)
            screen.style = SDL_clamp(atoi(st), 0, 4);
        if (dn)
            screen.density = SDL_clamp(atoi(dn), -5, 7);
    }
    if (!renderer_open())
        goto fail;
    if (!diagnostic) SDL_ShowCursor();
    viewport_fit(sf_width(), 30, false);
    return 1;
fail:
    fprintf(stderr, "Starfall video: %s\n", SDL_GetError());
    sf_close();
    return 0;
}

static void pointer_pixels(float x, float y, float *px, float *py) {
    int w, h;
    SDL_GetWindowSize(window, &w, &h);
    *px = x * screen.w / SDL_max(1, w);
    *py = y * screen.h / SDL_max(1, h);
}

static void pointer(Input *i, float x, float y) {
    float px, py;
    pointer_pixels(x, y, &px, &py);
    i->x = (int)lroundf((px - screen.left) * 120.f / screen.unit);
    i->y = (int)lroundf((py - screen.top) * 60.f / screen.unit);
}

// Outside the menus, a change of the view is told in a corner for a while. It is nothing to the game,
// but a sign that somebody is there.
static bool stirred;
static void view_changed(void) {
    screen.view_until = SDL_GetTicks() + 1800;
    stirred = true;
}

// Return one event at a time so a release never overwrites a press.
int sf_poll(Input *i, int paused) {
    // Use the live game phase even when pause and resume arrive in one frame.
    if (paused)
        suppress_steering();
    if (queue_pop(i)) return 1;
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
        *i = (Input){0};
        switch (e.type) {
        case SDL_EVENT_QUIT:
        case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
            i->key = 'q';
            i->down = 1;
            return 1;
        case SDL_EVENT_WINDOW_DISPLAY_CHANGED:
            pacing();
            break;
        case SDL_EVENT_WINDOW_FOCUS_LOST:
            sf_reset_rumble();
            scrub_slot = -1;
            // The game lets go of everything as it pauses, so a key or stick still held when
            // the window comes back has to press again.
            steer_clear_mask(0xFF, false);
            for (int k = 0; k < MAX_PADS; k++)
                if (pads[k].device)
                    pad_trigger(k, SDL_GetGamepadAxis(pads[k].device, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) / 32767.f, true);
            i->key = -1;
            return 1;
        case SDL_EVENT_GAMEPAD_ADDED:
            pad_open(e.gdevice.which);
            break;
        case SDL_EVENT_GAMEPAD_REMOVED:
            pad_close_id(e.gdevice.which);
            if (queue_pop(i)) return 1;
            break;
        case SDL_EVENT_GAMEPAD_AXIS_MOTION:
            for (int k = 0; k < MAX_PADS; k++) {
                if (pads[k].device && pads[k].id == e.gaxis.which) {
                    float value = e.gaxis.value / 32767.f;
                    // Process each trigger edge in order, even a release from an inactive pad.
                    if (e.gaxis.axis == SDL_GAMEPAD_AXIS_RIGHT_TRIGGER)
                        pad_trigger(k, value, false);
                    else if (pad_axis_engaged(e.gaxis.axis, value))
                        pad_select(k);
                    if (k == active_pad) pad_sync_steering(pads[k].device);
                    break;
                }
            }
            if (queue_pop(i)) return 1;
            break;
        case SDL_EVENT_GAMEPAD_BUTTON_DOWN:
        case SDL_EVENT_GAMEPAD_BUTTON_UP: {
            bool down = e.gbutton.down;
            for (int k = 0; k < MAX_PADS; k++) {
                if (pads[k].device && pads[k].id == e.gbutton.which) {
                    if (down) pad_select(k);
                    break;
                }
            }
            switch (e.gbutton.button) {
            case SDL_GAMEPAD_BUTTON_DPAD_LEFT:
            case SDL_GAMEPAD_BUTTON_DPAD_RIGHT:
            case SDL_GAMEPAD_BUTTON_DPAD_UP:
            case SDL_GAMEPAD_BUTTON_DPAD_DOWN:
                if (active_pad >= 0)
                    pad_sync_steering(pads[active_pad].device);
                if (queue_pop(i)) return 1;
                break;
            case SDL_GAMEPAD_BUTTON_SOUTH:
            case SDL_GAMEPAD_BUTTON_EAST:
            case SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER:
                i->key = ' ';
                i->down = down;
                return 1;
            case SDL_GAMEPAD_BUTTON_START:
                // Starts from the title and after a game, where Escape would leave.
                i->key = screen.phase == 0 || screen.phase == 3 || screen.phase == 5 ? ' ' : 27;
                i->down = down;
                return 1;
            case SDL_GAMEPAD_BUTTON_WEST:
                i->key = 'm';
                i->down = down;
                return 1;
            case SDL_GAMEPAD_BUTTON_NORTH:
                if (down) {
                    screen.style = (screen.style + 1) % 5;
                    view_changed();
                }
                break;
            case SDL_GAMEPAD_BUTTON_LEFT_SHOULDER:
                if (down) {
                    if (screen.phase == 0 || screen.phase == 3) {
                        i->key = 'c';
                        i->down = 1;
                        return 1;
                    }
                    screen.density = (screen.density >= 7) ? -5 : screen.density + 1;
                    if (screen.style == 1 || screen.style == 2)
                        screen.style = 0;
                    view_changed();
                }
                break;
            case SDL_GAMEPAD_BUTTON_BACK:
                if (down) {
                    i->key = pad_back_key(screen.phase);
                    if (i->key) {
                        i->down = 1;
                        return 1;
                    }
                    screen.density = 0;
                    view_changed();
                }
                break;
            }
            break;
        }
        case SDL_EVENT_MOUSE_MOTION:
            if (e.motion.xrel == 0 && e.motion.yrel == 0)
                break;
            if (screen.phase == 7) {
                if (scrub_slot >= 100 && (e.motion.state & SDL_BUTTON_LMASK)) {
                    float px, py;
                    pointer_pixels(e.motion.x, e.motion.y, &px, &py);
                    int slot = sf_replay_scrub(screen.w, screen.h, px);
                    if (slot != scrub_slot) {
                        scrub_slot = slot;
                        *i = (Input){.key = -6, .down = 1, .x = slot};
                        return 1;
                    }
                }
                break;
            }
            if (screen.phase == 0) {
                float px, py;
                pointer_pixels(e.motion.x, e.motion.y, &px, &py);
                screen.title_hover = sf_title_slot(screen.w, screen.h, px, py);
            }
            if (screen.phase == 4) {
                float px, py;
                pointer_pixels(e.motion.x, e.motion.y, &px, &py);
                i->key = -4;
                i->down = 0;
                i->x = sf_hangar_slot(screen.w, screen.h, px, py);
                return 1;
            }
            if (screen.phase == 6) {
                float px, py;
                pointer_pixels(e.motion.x, e.motion.y, &px, &py);
                int slot = sf_catalog_slot(screen.w, screen.h, px, py);
                screen.cat_hover = slot;
                i->key = -5;
                i->down = 0;
                i->x = slot;
                return 1;
            }
            pointer(i, e.motion.x, e.motion.y);
            i->key = -2;
            return 1;
        case SDL_EVENT_MOUSE_WHEEL:
            if (screen.phase == 6 && e.wheel.y != 0.f) {
                i->key = -5;
                i->down = 2;
                i->x = e.wheel.y > 0.f ? 22 : 23;
                return 1;
            }
            break;
        case SDL_EVENT_MOUSE_BUTTON_UP:
            if (e.button.button == SDL_BUTTON_LEFT) scrub_slot = -1;
            break;
        case SDL_EVENT_MOUSE_BUTTON_DOWN:
            if (e.button.button == SDL_BUTTON_RIGHT && screen.phase == 4) {
                i->key = -4;
                i->down = 1;
                i->x = 7;
                return 1;
            }
            if (e.button.button != SDL_BUTTON_LEFT)
                break;
            scrub_slot = -1;
            if (screen.phase == 7) {
                float px, py;
                pointer_pixels(e.button.x, e.button.y, &px, &py);
                int slot = sf_replay_slot(screen.w, screen.h, px, py);
                if (slot < 0) break;
                if (slot >= 100) scrub_slot = slot;
                *i = (Input){.key = -6, .down = 1, .x = slot};
                return 1;
            }
            if (screen.phase == 3) {
                static const int keys[] = {'l', 'b', 'e', 'x'};
                float px, py;
                pointer_pixels(e.button.x, e.button.y, &px, &py);
                int slot = sf_over_slot(screen.w, screen.h, px, py);
                if (slot >= 0) {
                    *i = (Input){.key = keys[slot], .down = 1};
                    return 1;
                }
            }
            if (screen.phase == 0) {
                float px, py;
                pointer_pixels(e.button.x, e.button.y, &px, &py);
                int slot = sf_title_slot(screen.w, screen.h, px, py);
                if (slot) {
                    i->key = slot == 1 ? 'k' : 'l';
                    i->down = 1;
                    return 1;
                }
            }
            if (screen.phase == 4) {
                float px, py;
                pointer_pixels(e.button.x, e.button.y, &px, &py);
                i->key = -4;
                i->down = 1;
                i->x = sf_hangar_slot(screen.w, screen.h, px, py);
                return 1;
            }
            if (screen.phase == 6) {
                float px, py;
                pointer_pixels(e.button.x, e.button.y, &px, &py);
                int slot = sf_catalog_slot(screen.w, screen.h, px, py);
                screen.cat_hover = slot;
                i->key = -5;
                i->down = 1;
                i->x = slot;
                return 1;
            }
            pointer(i, e.button.x, e.button.y);
            i->key = -3;
            i->down = 1;
            return 1;
        case SDL_EVENT_KEY_UP:
        case SDL_EVENT_KEY_DOWN:
            if (e.key.repeat)
                break;
            i->down = e.key.down;
            switch (e.key.key) {
            case SDLK_A:
                steer_set(0, SRC_LETTER, e.key.down);
                break;
            case SDLK_D:
                steer_set(1, SRC_LETTER, e.key.down);
                break;
            case SDLK_W:
                steer_set(2, SRC_LETTER, e.key.down);
                break;
            case SDLK_S:
                steer_set(3, SRC_LETTER, e.key.down);
                break;
            case SDLK_LEFT:
                steer_set(0, SRC_ARROW, e.key.down);
                break;
            case SDLK_RIGHT:
                steer_set(1, SRC_ARROW, e.key.down);
                break;
            case SDLK_UP:
                steer_set(2, SRC_ARROW, e.key.down);
                break;
            case SDLK_DOWN:
                steer_set(3, SRC_ARROW, e.key.down);
                break;
            case SDLK_RETURN:
            case SDLK_KP_ENTER:
                i->key = ' ';
                break;
            case SDLK_ESCAPE:
                i->key = 27;
                break;
            case SDLK_BACKSPACE:
                i->key = 8;
                break;
            case SDLK_TAB:
                i->key = 9;
                break;
            case SDLK_KP_1:
                i->key = '1';
                break;
            case SDLK_KP_2:
                i->key = '2';
                break;
            case SDLK_KP_3:
                i->key = '3';
                break;
            case SDLK_KP_4:
                i->key = '4';
                break;
            case SDLK_KP_5:
                i->key = '5';
                break;
            case SDLK_KP_6:
                i->key = '6';
                break;
            case SDLK_F11:
            case SDLK_F:
                if (i->down)
                    SDL_SetWindowFullscreen(window, !(SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN));
                break;
            case SDLK_F3:
                if (i->down)
                    screen.info = !screen.info;
                break;
            case SDLK_V:
                if (i->down) {
                    screen.style = (screen.style + 1) % 5;
                    view_changed();
                }
                break;
            case SDLK_EQUALS:
            case SDLK_PLUS:
            case SDLK_KP_PLUS:
                if (i->down) {
                    screen.density = SDL_min(screen.density + 1, 7);
                    if (screen.style == 1 || screen.style == 2)
                        screen.style = 0;
                    view_changed();
                }
                break;
            case SDLK_MINUS:
            case SDLK_KP_MINUS:
                if (i->down) {
                    screen.density = SDL_max(screen.density - 1, -5);
                    if (screen.style == 1 || screen.style == 2)
                        screen.style = 0;
                    view_changed();
                }
                break;
            case SDLK_0:
                if (i->down) {
                    screen.density = 0;
                    view_changed();
                }
                break;
            default:
                if (e.key.key > 0 && e.key.key < 128)
                    i->key = (int)e.key.key;
            }
            if (queue_pop(i)) return 1;
            if (i->key)
                return 1;
            break;
        }
    }
    if (stirred) {
        stirred = false;
        *i = (Input){.key = -3};
        return 1;
    }
    return 0;
}

void present(void) {
    if (diagnostic) {
        glFinish();
        return;
    }
    SDL_GL_SwapWindow(window);
    Uint64 now = SDL_GetTicksNS();
    // Some compositors accept a swap interval but allow uncapped submission.
    if (!deadline || now > deadline + interval)
        deadline = now;
    if (!vsync || now + interval / 3 < deadline) {
        if (deadline > now)
            SDL_DelayNS(deadline - now);
        now = SDL_GetTicksNS();
    }
    deadline += interval;
    if (!sample)
        sample = now;
    frames++;
    if (now - sample >= 1000000000) {
        screen.fps = (float)(frames * 1.e9 / (now - sample));
        if (SDL_getenv("STARFALL_STATS"))
            fprintf(stderr, "%dx%d %.1f fps\n", screen.w, screen.h, screen.fps);
        frames = 0;
        sample = now;
    }
}
