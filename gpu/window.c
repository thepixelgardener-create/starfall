#include "engine.h"

static SDL_Window *window;
static SDL_GLContext context;
static bool vsync;
static Uint64 deadline, interval, sample;
static unsigned frames;
Display screen;
bool diagnostic;

// Hot-plugged SDL3 gamepads + haptic feedback (pattern borrowed from Bones, MIT).
enum { MAX_PADS = 4, QUEUE_CAP = 32 };
static SDL_Gamepad *pads[MAX_PADS];
static SDL_JoystickID pad_ids[MAX_PADS];
static int active_pad = -1;
static bool pad_dir[4]; // a, d, w, s
static bool pad_rt;
static Input queue[QUEUE_CAP];
static int q_head, q_tail;
static float prev_flash, prev_damage;

static void queue_push(int key, int down) {
    int next = (q_tail + 1) % QUEUE_CAP;
    if (next == q_head)
        return;
    queue[q_tail] = (Input){.key = key, .down = down};
    q_tail = next;
}

static void pad_open(SDL_JoystickID id) {
    for (int i = 0; i < MAX_PADS; i++)
        if (pads[i] && pad_ids[i] == id)
            return;
    SDL_Gamepad *g = SDL_OpenGamepad(id);
    if (!g)
        return;
    for (int i = 0; i < MAX_PADS; i++) {
        if (!pads[i]) {
            pads[i] = g;
            pad_ids[i] = id;
            if (active_pad < 0)
                active_pad = i;
            return;
        }
    }
    SDL_CloseGamepad(g);
}

static void pad_close_id(SDL_JoystickID id) {
    for (int i = 0; i < MAX_PADS; i++) {
        if (pads[i] && pad_ids[i] == id) {
            SDL_RumbleGamepad(pads[i], 0, 0, 0);
            SDL_CloseGamepad(pads[i]);
            pads[i] = NULL;
            pad_ids[i] = 0;
            if (active_pad == i) {
                active_pad = -1;
                for (int k = 0; k < MAX_PADS; k++)
                    if (pads[k]) {
                        active_pad = k;
                        break;
                    }
                static const int keys[4] = {'a', 'd', 'w', 's'};
                for (int d = 0; d < 4; d++) {
                    if (pad_dir[d]) {
                        pad_dir[d] = false;
                        queue_push(keys[d], 0);
                    }
                }
                pad_rt = false;
            }
            return;
        }
    }
}

static void pad_close_all(void) {
    for (int i = 0; i < MAX_PADS; i++) {
        if (pads[i]) {
            SDL_RumbleGamepad(pads[i], 0, 0, 0);
            SDL_CloseGamepad(pads[i]);
            pads[i] = NULL;
            pad_ids[i] = 0;
        }
    }
    active_pad = -1;
    memset(pad_dir, 0, sizeof pad_dir);
    pad_rt = false;
}

void pad_stop_rumble(void) {
    for (int i = 0; i < MAX_PADS; i++)
        if (pads[i])
            SDL_RumbleGamepad(pads[i], 0, 0, 0);
}

static void pad_rumble(Uint16 low, Uint16 high, Uint32 ms) {
    if (diagnostic)
        return;
    if (active_pad >= 0 && pads[active_pad]) {
        SDL_RumbleGamepad(pads[active_pad], low, high, ms);
        return;
    }
    for (int i = 0; i < MAX_PADS; i++)
        if (pads[i])
            SDL_RumbleGamepad(pads[i], low, high, ms);
}

void pad_update_rumble(const FrameData *s) {
    if (diagnostic)
        return;
    if (s->phase != 1 || s->demo) {
        if (prev_flash > 0.f || fabsf(prev_damage) > 0.01f)
            pad_stop_rumble();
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

static void pad_sync_axes(SDL_Gamepad *g) {
    if (!g)
        return;
    float lx = SDL_GetGamepadAxis(g, SDL_GAMEPAD_AXIS_LEFTX) / 32767.f;
    float ly = SDL_GetGamepadAxis(g, SDL_GAMEPAD_AXIS_LEFTY) / 32767.f;
    float mag = hypotf(lx, ly);
    if (mag < 0.22f) {
        lx = 0.f;
        ly = 0.f;
    }
    bool want[4] = {
        lx < -0.22f || SDL_GetGamepadButton(g, SDL_GAMEPAD_BUTTON_DPAD_LEFT),
        lx > 0.22f || SDL_GetGamepadButton(g, SDL_GAMEPAD_BUTTON_DPAD_RIGHT),
        ly < -0.22f || SDL_GetGamepadButton(g, SDL_GAMEPAD_BUTTON_DPAD_UP),
        ly > 0.22f || SDL_GetGamepadButton(g, SDL_GAMEPAD_BUTTON_DPAD_DOWN),
    };
    static const int keys[4] = {'a', 'd', 'w', 's'};
    for (int d = 0; d < 4; d++) {
        if (want[d] != pad_dir[d]) {
            pad_dir[d] = want[d];
            queue_push(keys[d], want[d] ? 1 : 0);
        }
    }
    float rt = SDL_GetGamepadAxis(g, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) / 32767.f;
    bool fired = pad_rt ? (rt > 0.30f) : (rt > 0.45f);
    if (fired != pad_rt) {
        pad_rt = fired;
        queue_push(' ', fired ? 1 : 0);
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
void viewport_fit(int width, int height) {
    size();
    float header = header_height();
    screen.unit = fminf(screen.w / (float)width, (screen.h - header) / (height * 2.f));
    screen.wide = width * screen.unit;
    screen.tall = height * 2 * screen.unit;
    screen.left = (screen.w - screen.wide) * .5f;
    screen.top = header + (screen.h - header - screen.tall) * .5f;
}

int sf_width(void) {
    size();
    return SDL_clamp((int)lroundf(60 * screen.w / (screen.h - header_height())), 54, 150);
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
    screen = (Display){0};
    vsync = false;
    deadline = interval = sample = 0;
    frames = 0;
    q_head = q_tail = 0;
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
    SDL_HideCursor();
    viewport_fit(sf_width(), 30);
    return 1;
fail:
    fprintf(stderr, "Starfall video: %s\n", SDL_GetError());
    sf_close();
    return 0;
}

static void pointer(Input *i, float x, float y) {
    int w, h;
    SDL_GetWindowSize(window, &w, &h);
    float px = x * screen.w / SDL_max(1, w), py = y * screen.h / SDL_max(1, h);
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
int sf_poll(Input *i) {
    if (q_head != q_tail) {
        *i = queue[q_head];
        q_head = (q_head + 1) % QUEUE_CAP;
        return 1;
    }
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
            pad_stop_rumble();
            // The game lets go of everything as it pauses, so a stick that is still pushed when
            // the window comes back has to press again.
            memset(pad_dir, 0, sizeof pad_dir);
            pad_rt = false;
            i->key = -1;
            return 1;
        case SDL_EVENT_GAMEPAD_ADDED:
            pad_open(e.gdevice.which);
            break;
        case SDL_EVENT_GAMEPAD_REMOVED:
            pad_close_id(e.gdevice.which);
            break;
        case SDL_EVENT_GAMEPAD_AXIS_MOTION:
            for (int k = 0; k < MAX_PADS; k++) {
                if (pads[k] && pad_ids[k] == e.gaxis.which) {
                    active_pad = k;
                    pad_sync_axes(pads[k]);
                    break;
                }
            }
            if (q_head != q_tail) {
                *i = queue[q_head];
                q_head = (q_head + 1) % QUEUE_CAP;
                return 1;
            }
            break;
        case SDL_EVENT_GAMEPAD_BUTTON_DOWN:
        case SDL_EVENT_GAMEPAD_BUTTON_UP: {
            bool down = e.gbutton.down;
            for (int k = 0; k < MAX_PADS; k++) {
                if (pads[k] && pad_ids[k] == e.gbutton.which) {
                    active_pad = k;
                    break;
                }
            }
            switch (e.gbutton.button) {
            case SDL_GAMEPAD_BUTTON_DPAD_LEFT:
            case SDL_GAMEPAD_BUTTON_DPAD_RIGHT:
            case SDL_GAMEPAD_BUTTON_DPAD_UP:
            case SDL_GAMEPAD_BUTTON_DPAD_DOWN:
                if (active_pad >= 0)
                    pad_sync_axes(pads[active_pad]);
                if (q_head != q_tail) {
                    *i = queue[q_head];
                    q_head = (q_head + 1) % QUEUE_CAP;
                    return 1;
                }
                break;
            case SDL_GAMEPAD_BUTTON_SOUTH:
            case SDL_GAMEPAD_BUTTON_EAST:
            case SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER:
                i->key = ' ';
                i->down = down;
                return 1;
            case SDL_GAMEPAD_BUTTON_START:
                // Starts from the title and after a game, where Escape would leave.
                i->key = screen.phase == 0 || screen.phase == 3 ? ' ' : 27;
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
                    screen.density = (screen.density >= 7) ? -5 : screen.density + 1;
                    if (screen.style == 1 || screen.style == 2)
                        screen.style = 0;
                    view_changed();
                }
                break;
            case SDL_GAMEPAD_BUTTON_BACK:
                if (down) {
                    if (screen.phase == 0 || screen.phase == 3 || screen.phase == 2) {
                        // Difficulty, or from a pause back to the title.
                        i->key = screen.phase == 2 ? 't' : 9;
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
            pointer(i, e.motion.x, e.motion.y);
            i->key = -2;
            return 1;
        case SDL_EVENT_MOUSE_BUTTON_DOWN:
            if (e.button.button != SDL_BUTTON_LEFT)
                break;
            pointer(i, e.button.x, e.button.y);
            i->key = -2;
            i->down = 1;
            return 1;
        case SDL_EVENT_KEY_UP:
        case SDL_EVENT_KEY_DOWN:
            if (e.key.repeat)
                break;
            i->down = e.key.down;
            switch (e.key.key) {
            case SDLK_LEFT:
                i->key = 'a';
                break;
            case SDLK_RIGHT:
                i->key = 'd';
                break;
            case SDLK_UP:
                i->key = 'w';
                break;
            case SDLK_DOWN:
                i->key = 's';
                break;
            case SDLK_RETURN:
            case SDLK_KP_ENTER:
                i->key = ' ';
                break;
            case SDLK_ESCAPE:
                i->key = 27;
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
