#include <errno.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "frame_stats.h"
#include "gles/gles.h"
#include "lifecycle.h"
#include "overlay.h"
#include "panel.h"
#include "png.h"
#include "present.h"
#include "rs64_native.h"
#include "settings.h"
#include "widescreen.h"

#ifdef RS64_HAVE_SDL2
#include <GLES3/gl3.h>
#include <SDL.h>
#endif

#define SLOTS 2
#define QUEUE 32
#define WINDOW_WIDTH 960
#define WINDOW_HEIGHT 720

enum { ITEM_DRAW, ITEM_SHOW, ITEM_SCREENSHOT };

typedef struct {
    int kind;
    int slot;
    const char *path;
} Item;

static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t changed = PTHREAD_COND_INITIALIZER;
static pthread_t thread;
static int running_mode = RS64_PRESENT_HEADLESS;
static int started;
static int start_result;
static int requested_mode;
static int fixed_width;
static int fixed_height;
static Rs64GfxFrame slots[SLOTS];
static int slot_busy[SLOTS];
static Item queue[QUEUE];
static int queue_head;
static int queue_count;
static u32 presented;
static const char *exit_screenshot;
static int exit_countdown = -1;
static int screenshot_done;
static int screenshot_result;
static int surface_lost;
static long long last_show_ns;
static long long render_ns;
static Rs64FrameStats stats;
static int have_stats;
static int overlay_dirty;

static long long now_ns(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (long long)t.tv_sec * 1000000000LL + t.tv_nsec;
}

#ifdef RS64_HAVE_SDL2
static SDL_Window *window;
static SDL_GLContext window_context;

#ifdef __ANDROID__
#define WINDOW_FLAGS (SDL_WINDOW_OPENGL | SDL_WINDOW_SHOWN | SDL_WINDOW_FULLSCREEN)
#else
#define WINDOW_FLAGS (SDL_WINDOW_OPENGL | SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE)
#endif

static int window_open(void) {
    SDL_SetHint(SDL_HINT_VIDEO_X11_FORCE_EGL, "1");
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        fprintf(stderr, "rs64: no window: %s\n", SDL_GetError());
        return 0;
    }
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
    window = SDL_CreateWindow("Rogue Squadron", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, WINDOW_WIDTH,
                              WINDOW_HEIGHT, WINDOW_FLAGS);
    window_context = window != NULL ? SDL_GL_CreateContext(window) : NULL;
    if (window_context == NULL || SDL_GL_MakeCurrent(window, window_context) != 0) {
        fprintf(stderr, "rs64: no window: %s\n", SDL_GetError());
        if (window != NULL) {
            SDL_DestroyWindow(window);
            window = NULL;
        }
        SDL_QuitSubSystem(SDL_INIT_VIDEO);
        return 0;
    }
    SDL_GL_SetSwapInterval(0);
    return 1;
}

static void overlay_draw(int w, int h, int tw, int th) {
    if (!rs64_overlay_on() || !have_stats) {
        return;
    }
    rs64_overlay_draw(&stats, overlay_dirty, w, h, tw, th);
    overlay_dirty = 0;
}

static void window_present(void) {
    int w;
    int h;
    int tw;
    int th;
    int x;
    int y;
    int vw;
    int vh;

    if (window == NULL || !rs64_present_surface_ok()) {
        return;
    }
    SDL_GL_GetDrawableSize(window, &w, &h);
    rs64_gles_size(&tw, &th);
    rs64_viewport_target(w, h, rs64_settings_get(RS64_SET_WIDESCREEN), tw, th, &x, &y, &vw, &vh);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, rs64_gles_framebuffer());
    rs64_gles_window_bind();
    glDisable(GL_SCISSOR_TEST);
    glClearColor(0, 0, 0, 1);
    glClear(GL_COLOR_BUFFER_BIT);
    glBlitFramebuffer(0, 0, tw, th, x, y, x + vw, y + vh, GL_COLOR_BUFFER_BIT, GL_NEAREST);
    overlay_draw(w, h, tw, th);
    rs64_panel_draw(w, h);
    SDL_GL_SwapWindow(window);
}

void rs64_present_window_event(int event) {
    if (event == SDL_WINDOWEVENT_MINIMIZED || event == SDL_WINDOWEVENT_HIDDEN) {
        rs64_present_surface_lost();
        rs64_game_request_pause(1);
    } else if (event == SDL_WINDOWEVENT_RESTORED || event == SDL_WINDOWEVENT_SHOWN ||
               event == SDL_WINDOWEVENT_MAXIMIZED) {
        rs64_present_surface_restored();
        rs64_game_request_pause(rs64_panel_open());
    }
}

static void window_events(void) {
#ifndef __ANDROID__
    SDL_Event e;

    if (window == NULL) {
        return;
    }
    while (SDL_PollEvent(&e)) {
        if (e.type == SDL_QUIT) {
            rs64_exit(0);
        } else if (e.type == SDL_WINDOWEVENT) {
            rs64_present_window_event(e.window.event);
        }
    }
#endif
}

static void panel_tick(void) {
    RS64InputState s;

    if (!rs64_panel_open()) {
        return;
    }
    rs64_input_state(&s);
    rs64_panel_input(&s);
    window_present();
}
#endif

static int has_display(void) {
#ifdef __ANDROID__
    return 1;
#else
    const char *x = getenv("DISPLAY");
    const char *wayland = getenv("WAYLAND_DISPLAY");
    return (x != NULL && x[0] != '\0') || (wayland != NULL && wayland[0] != '\0');
#endif
}

static void wanted_size(int *w, int *h) {
    int fw;
    int fh;
    int dw = 0;
    int dh = 0;
    int windowed = 0;

    pthread_mutex_lock(&lock);
    fw = fixed_width;
    fh = fixed_height;
    pthread_mutex_unlock(&lock);
#ifdef RS64_HAVE_SDL2
    if (window != NULL) {
        SDL_GL_GetDrawableSize(window, &dw, &dh);
        windowed = 1;
    }
#endif
    rs64_render_size_for(rs64_settings_get(RS64_SET_RESOLUTION), rs64_settings_get(RS64_SET_WIDESCREEN), fw, fh, windowed, dw, dh, w, h);
}

static void follow_anti_aliasing(void) {
    static int applied;
    static unsigned seen;
    unsigned generation = rs64_settings_generation();

    if (applied && generation == seen) {
        return;
    }
    applied = 1;
    seen = generation;
    rs64_gles_msaa_set(rs64_settings_get(RS64_SET_ANTI_ALIASING));
}

static void follow_aspect(void) {
    int w;
    int h;
    int wide = rs64_settings_get(RS64_SET_WIDESCREEN) != RS64_WIDE_OFF;

    rs64_gles_size(&w, &h);
    if (wide && h > 0 && (long long)w * 3 > (long long)h * 4) {
        rs64_widescreen_set_current((float)w / (float)h);
    } else {
        wide = 0;
        rs64_widescreen_set_current(4.0f / 3.0f);
    }
    rs64_gles_set_widescreen(wide);
}

static void follow_size(void) {
    int w;
    int h;
    int cw;
    int ch;

    if (!rs64_present_surface_ok()) {
        return;
    }
    wanted_size(&w, &h);
    rs64_gles_size(&cw, &ch);
    if (w != cw || h != ch) {
        rs64_gles_target_init(w, h);
    }
    follow_anti_aliasing();
    follow_aspect();
}

static int open_context(int mode) {
    int w;
    int h;

#ifdef RS64_HAVE_SDL2
    if (mode == RS64_PRESENT_WINDOW && window_open()) {
        wanted_size(&w, &h);
        return rs64_gles_target_init(w, h) == 0 ? RS64_PRESENT_WINDOW : RS64_PRESENT_HEADLESS;
    }
#endif
    wanted_size(&w, &h);
    return rs64_gles_offscreen_init(w, h) == 0 ? RS64_PRESENT_OFFSCREEN : RS64_PRESENT_HEADLESS;
}

static int write_screenshot(const char *path) {
    int w;
    int h;
    u8 *rgba;
    int r;

    rs64_gles_size(&w, &h);
    rgba = malloc((size_t)w * h * 4);

    if (rgba == NULL) {
        return -1;
    }
    rs64_gles_read_rgba(rgba);
    r = rs64_png_write(path, rgba, w, h);
    free(rgba);
    return r;
}

static void count_frame(void) {
    long long now = now_ns();

    if (last_show_ns != 0) {
        rs64_frame_stats_add(now - last_show_ns, render_ns);
    }
    last_show_ns = now;
    render_ns = 0;
    if (!rs64_frame_stats_take(now, &stats)) {
        return;
    }
    have_stats = 1;
    overlay_dirty = 1;
    if (rs64_overlay_on()) {
        fprintf(stderr, "frames: %d fps avg %.1f ms worst %.1f ms render %.1f ms\n", stats.fps, stats.avg_ms,
                stats.worst_ms, stats.render_ms);
    }
}

static void shown(void) {
    const char *path = NULL;

    count_frame();

#ifdef RS64_HAVE_SDL2
    window_present();
#endif
    pthread_mutex_lock(&lock);
    presented++;
    if (exit_countdown > 0) {
        exit_countdown--;
    }
    if (exit_countdown == 0) {
        path = exit_screenshot;
    }
    pthread_mutex_unlock(&lock);
    if (path != NULL) {
        if (write_screenshot(path) != 0) {
            fprintf(stderr, "rs64: could not write %s\n", path);
            rs64_exit(1);
        }
        printf("screenshot: %s\n", path);
        fflush(stdout);
        rs64_exit(0);
    }
}

static void *present_main(void *unused) {
    int mode = open_context(requested_mode);

    pthread_mutex_lock(&lock);
    start_result = mode;
    started = 1;
    pthread_cond_broadcast(&changed);
    pthread_mutex_unlock(&lock);
    if (mode == RS64_PRESENT_HEADLESS) {
        return NULL;
    }
    for (;;) {
        Item item;
        struct timespec until;

        pthread_mutex_lock(&lock);
        clock_gettime(CLOCK_REALTIME, &until);
        until.tv_nsec += 16 * 1000 * 1000;
        if (until.tv_nsec >= 1000000000L) {
            until.tv_sec++;
            until.tv_nsec -= 1000000000L;
        }
        while (queue_count == 0) {
            if (pthread_cond_timedwait(&changed, &lock, &until) == ETIMEDOUT) {
                break;
            }
        }
        if (queue_count == 0) {
            pthread_mutex_unlock(&lock);
#ifdef RS64_HAVE_SDL2
            window_events();
            panel_tick();
#endif
            continue;
        }
        item = queue[queue_head];
        queue_head = (queue_head + 1) % QUEUE;
        queue_count--;
        pthread_cond_broadcast(&changed);
        pthread_mutex_unlock(&lock);

        if (item.kind == ITEM_DRAW) {
            long long draw_start;
            follow_size();
            draw_start = now_ns();
            rs64_gles_draw_frame(&slots[item.slot]);
            render_ns += now_ns() - draw_start;
            pthread_mutex_lock(&lock);
            slot_busy[item.slot] = 0;
            pthread_cond_broadcast(&changed);
            pthread_mutex_unlock(&lock);
        } else if (item.kind == ITEM_SHOW) {
            shown();
        } else {
            int r = write_screenshot(item.path);
            pthread_mutex_lock(&lock);
            screenshot_result = r;
            screenshot_done = 1;
            pthread_cond_broadcast(&changed);
            pthread_mutex_unlock(&lock);
        }
#ifdef RS64_HAVE_SDL2
        window_events();
#endif
    }
    return NULL;
}

int rs64_present_start(int mode, int width, int height) {
    if (running_mode != RS64_PRESENT_HEADLESS) {
        return running_mode;
    }
    if (mode == RS64_PRESENT_WINDOW) {
#ifdef RS64_HAVE_SDL2
        if (!has_display()) {
            fprintf(stderr, "rs64: no display, running headless\n");
            return RS64_PRESENT_HEADLESS;
        }
#else
        fprintf(stderr, "rs64: no display, running headless\n");
        return RS64_PRESENT_HEADLESS;
#endif
    }
    if (mode == RS64_PRESENT_HEADLESS) {
        return RS64_PRESENT_HEADLESS;
    }
    fixed_width = width;
    fixed_height = height;
    requested_mode = mode;
    started = 0;
    if (pthread_create(&thread, NULL, present_main, NULL) != 0) {
        return RS64_PRESENT_HEADLESS;
    }
    pthread_mutex_lock(&lock);
    while (!started) {
        pthread_cond_wait(&changed, &lock);
    }
    running_mode = start_result;
    pthread_mutex_unlock(&lock);
    if (running_mode == RS64_PRESENT_HEADLESS) {
        pthread_join(thread, NULL);
    } else {
        pthread_detach(thread);
    }
    return running_mode;
}

void rs64_present_set_render_size(int width, int height) {
    pthread_mutex_lock(&lock);
    fixed_width = width;
    fixed_height = height;
    pthread_mutex_unlock(&lock);
}

static void enqueue_locked(Item item) {
    while (queue_count == QUEUE) {
        pthread_cond_wait(&changed, &lock);
    }
    queue[(queue_head + queue_count) % QUEUE] = item;
    queue_count++;
    pthread_cond_broadcast(&changed);
}

void rs64_present_submit(Rs64GfxFrame *f) {
    Rs64GfxFrame swap;
    Item item;
    int slot;

    if (running_mode == RS64_PRESENT_HEADLESS) {
        return;
    }
    pthread_mutex_lock(&lock);
    while (slot_busy[0] && slot_busy[1]) {
        pthread_cond_wait(&changed, &lock);
    }
    slot = slot_busy[0] ? 1 : 0;
    slot_busy[slot] = 1;
    swap = slots[slot];
    slots[slot] = *f;
    *f = swap;
    item.kind = ITEM_DRAW;
    item.slot = slot;
    item.path = NULL;
    enqueue_locked(item);
    pthread_mutex_unlock(&lock);
}

void rs64_present_show(u32 colour_image) {
    Item item = {ITEM_SHOW, 0, NULL};

    if (running_mode == RS64_PRESENT_HEADLESS) {
        return;
    }
    pthread_mutex_lock(&lock);
    enqueue_locked(item);
    pthread_mutex_unlock(&lock);
}

void rs64_present_screenshot_at_exit(const char *path) {
    pthread_mutex_lock(&lock);
    exit_screenshot = path;
    pthread_mutex_unlock(&lock);
}

int rs64_present_exit_after_frames(int frames) {
    int armed;

    pthread_mutex_lock(&lock);
    armed = running_mode != RS64_PRESENT_HEADLESS && exit_screenshot != NULL;
    if (armed && exit_countdown < 0) {
        exit_countdown = frames;
    }
    pthread_mutex_unlock(&lock);
    return armed;
}

int rs64_present_write_screenshot(const char *path) {
    Item item = {ITEM_SCREENSHOT, 0, NULL};
    int r;

    if (running_mode == RS64_PRESENT_HEADLESS) {
        return -1;
    }
    item.path = path;
    pthread_mutex_lock(&lock);
    screenshot_done = 0;
    enqueue_locked(item);
    while (!screenshot_done) {
        pthread_cond_wait(&changed, &lock);
    }
    r = screenshot_result;
    pthread_mutex_unlock(&lock);
    return r;
}

void rs64_present_surface_lost(void) {
    __atomic_store_n(&surface_lost, 1, __ATOMIC_SEQ_CST);
}

void rs64_present_surface_restored(void) {
    __atomic_store_n(&surface_lost, 0, __ATOMIC_SEQ_CST);
}

int rs64_present_surface_ok(void) {
    return !__atomic_load_n(&surface_lost, __ATOMIC_SEQ_CST);
}

u32 rs64_present_presented(void) {
    u32 n;
    pthread_mutex_lock(&lock);
    n = presented;
    pthread_mutex_unlock(&lock);
    return n;
}
