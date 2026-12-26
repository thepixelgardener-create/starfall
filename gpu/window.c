#include "engine.h"

static SDL_Window *window;
static SDL_GLContext context;
static bool vsync;
static Uint64 deadline, interval, sample;
static unsigned frames;
Display screen;
bool diagnostic;

void sf_close(void) {
    if (context) {
        renderer_close();
        SDL_GL_DestroyContext(context);
    }
    SDL_DestroyWindow(window);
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

static void pacing(void) {
    const SDL_DisplayMode *mode = SDL_GetCurrentDisplayMode(SDL_GetDisplayForWindow(window));
    float hz = mode && mode->refresh_rate > 0 ? mode->refresh_rate : 60.f;
    interval = (Uint64)(1.e9 / SDL_clamp(hz, 48.f, 144.f));
    deadline = 0;
}

int sf_open(int mode) {
    diagnostic = mode == 2;
    SDL_SetAppMetadata("Starfall", "0.2.0", "org.starfall.Arcade");
    if (!SDL_Init(SDL_INIT_VIDEO))
        goto fail;
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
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

// Return one event at a time so a release never overwrites a press.
int sf_poll(Input *i) {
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
            i->key = -1;
            return 1;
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
                if (i->down)
                    screen.style = (screen.style + 1) % 3;
                break;
            case SDLK_EQUALS:
            case SDLK_PLUS:
            case SDLK_KP_PLUS:
                if (i->down) {
                    screen.density = SDL_min(screen.density + 1, 4);
                    if (screen.style == 1)
                        screen.style = 0;
                }
                break;
            case SDLK_MINUS:
            case SDLK_KP_MINUS:
                if (i->down) {
                    screen.density = SDL_max(screen.density - 1, -3);
                    if (screen.style == 1)
                        screen.style = 0;
                }
                break;
            case SDLK_0:
                if (i->down)
                    screen.density = 0;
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
