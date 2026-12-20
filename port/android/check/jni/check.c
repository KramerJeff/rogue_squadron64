#define _GNU_SOURCE
#include <android/log.h>
#include <errno.h>
#include <link.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>

#include "SDL.h"

#define ARENA_ADDRESS 0x10000000ULL
#define ARENA_SIZE (32ULL * 1024 * 1024)
#define LOW_ADDRESS 0x0F000000ULL
#define LOW_SIZE (1024ULL * 1024)
#define LOW_END 0x100000000ULL

#define CHECK(...) __android_log_print(ANDROID_LOG_INFO, "CHECK", "CHECK: " __VA_ARGS__)

struct lib_range {
    uintptr_t self;
    unsigned long long lo;
    unsigned long long hi;
};

static int map_block(unsigned long long address, unsigned long long size) {
    void *p = mmap((void *)(uintptr_t)address, size, PROT_READ | PROT_WRITE,
                   MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0);
    if (p == MAP_FAILED) {
        return errno;
    }
    if ((uintptr_t)p != address) {
        munmap(p, size);
        return -1;
    }
    memset(p, 0xA5, 4096);
    return 0;
}

static void check_arena(void) {
    int err = map_block(ARENA_ADDRESS, ARENA_SIZE);
    if (err != 0) {
        CHECK("arena fail %d block 0x%llx", err, ARENA_ADDRESS);
        return;
    }
    err = map_block(LOW_ADDRESS, LOW_SIZE);
    if (err != 0) {
        CHECK("arena fail %d block 0x%llx", err, LOW_ADDRESS);
        return;
    }
    CHECK("arena ok");
}

static int find_self(struct dl_phdr_info *info, size_t size, void *data) {
    struct lib_range *r = data;
    unsigned long long lo = ~0ULL;
    unsigned long long hi = 0;
    int i;
    (void)size;
    for (i = 0; i < info->dlpi_phnum; i++) {
        const ElfW(Phdr) *ph = &info->dlpi_phdr[i];
        unsigned long long a, b;
        if (ph->p_type != PT_LOAD) {
            continue;
        }
        a = info->dlpi_addr + ph->p_vaddr;
        b = a + ph->p_memsz;
        if (a < lo) {
            lo = a;
        }
        if (b > hi) {
            hi = b;
        }
    }
    if (lo <= r->self && r->self < hi) {
        r->lo = lo;
        r->hi = hi;
        return 1;
    }
    return 0;
}

static int overlaps(unsigned long long a, unsigned long long b, unsigned long long c, unsigned long long d) {
    return a < d && c < b;
}

static int range_aliases(unsigned long long lo, unsigned long long hi) {
    unsigned long long cut, end;
    if (hi <= lo) {
        return 0;
    }
    if (hi - lo >= LOW_END) {
        return 1;
    }
    cut = lo & 0xFFFFFFFFULL;
    end = cut + (hi - lo);
    return overlaps(cut, end, ARENA_ADDRESS, ARENA_ADDRESS + ARENA_SIZE) ||
           overlaps(cut, end, ARENA_ADDRESS + LOW_END, ARENA_ADDRESS + ARENA_SIZE + LOW_END);
}

static void check_lib(void) {
    struct lib_range r;
    r.self = (uintptr_t)&check_lib;
    r.lo = 0;
    r.hi = 0;
    if (!dl_iterate_phdr(find_self, &r)) {
        CHECK("lib at unknown aliases arena unknown");
        return;
    }
    CHECK("lib at 0x%llx aliases arena %s", r.lo, range_aliases(r.lo, r.hi) ? "yes" : "no");
}

static const char *window_event_name(Uint8 e) {
    switch (e) {
    case SDL_WINDOWEVENT_SHOWN: return "shown";
    case SDL_WINDOWEVENT_HIDDEN: return "hidden";
    case SDL_WINDOWEVENT_EXPOSED: return "exposed";
    case SDL_WINDOWEVENT_MOVED: return "moved";
    case SDL_WINDOWEVENT_RESIZED: return "resized";
    case SDL_WINDOWEVENT_SIZE_CHANGED: return "size_changed";
    case SDL_WINDOWEVENT_MINIMIZED: return "minimized";
    case SDL_WINDOWEVENT_MAXIMIZED: return "maximized";
    case SDL_WINDOWEVENT_RESTORED: return "restored";
    case SDL_WINDOWEVENT_ENTER: return "enter";
    case SDL_WINDOWEVENT_LEAVE: return "leave";
    case SDL_WINDOWEVENT_FOCUS_GAINED: return "focus_gained";
    case SDL_WINDOWEVENT_FOCUS_LOST: return "focus_lost";
    case SDL_WINDOWEVENT_CLOSE: return "close";
    case SDL_WINDOWEVENT_TAKE_FOCUS: return "take_focus";
    case SDL_WINDOWEVENT_HIT_TEST: return "hit_test";
    case SDL_WINDOWEVENT_ICCPROF_CHANGED: return "iccprof_changed";
    case SDL_WINDOWEVENT_DISPLAY_CHANGED: return "display_changed";
    default: return "other";
    }
}

static const char *event_name(Uint32 type) {
    switch (type) {
    case SDL_QUIT: return "SDL_QUIT";
    case SDL_APP_TERMINATING: return "SDL_APP_TERMINATING";
    case SDL_APP_LOWMEMORY: return "SDL_APP_LOWMEMORY";
    case SDL_APP_WILLENTERBACKGROUND: return "SDL_APP_WILLENTERBACKGROUND";
    case SDL_APP_DIDENTERBACKGROUND: return "SDL_APP_DIDENTERBACKGROUND";
    case SDL_APP_WILLENTERFOREGROUND: return "SDL_APP_WILLENTERFOREGROUND";
    case SDL_APP_DIDENTERFOREGROUND: return "SDL_APP_DIDENTERFOREGROUND";
    case SDL_LOCALECHANGED: return "SDL_LOCALECHANGED";
    case SDL_DISPLAYEVENT: return "SDL_DISPLAYEVENT";
    case SDL_WINDOWEVENT: return "SDL_WINDOWEVENT";
    case SDL_SYSWMEVENT: return "SDL_SYSWMEVENT";
    case SDL_KEYDOWN: return "SDL_KEYDOWN";
    case SDL_KEYUP: return "SDL_KEYUP";
    case SDL_TEXTEDITING: return "SDL_TEXTEDITING";
    case SDL_TEXTINPUT: return "SDL_TEXTINPUT";
    case SDL_KEYMAPCHANGED: return "SDL_KEYMAPCHANGED";
    case SDL_MOUSEMOTION: return "SDL_MOUSEMOTION";
    case SDL_MOUSEBUTTONDOWN: return "SDL_MOUSEBUTTONDOWN";
    case SDL_MOUSEBUTTONUP: return "SDL_MOUSEBUTTONUP";
    case SDL_MOUSEWHEEL: return "SDL_MOUSEWHEEL";
    case SDL_JOYAXISMOTION: return "SDL_JOYAXISMOTION";
    case SDL_JOYBALLMOTION: return "SDL_JOYBALLMOTION";
    case SDL_JOYHATMOTION: return "SDL_JOYHATMOTION";
    case SDL_JOYBUTTONDOWN: return "SDL_JOYBUTTONDOWN";
    case SDL_JOYBUTTONUP: return "SDL_JOYBUTTONUP";
    case SDL_JOYDEVICEADDED: return "SDL_JOYDEVICEADDED";
    case SDL_JOYDEVICEREMOVED: return "SDL_JOYDEVICEREMOVED";
    case SDL_JOYBATTERYUPDATED: return "SDL_JOYBATTERYUPDATED";
    case SDL_CONTROLLERAXISMOTION: return "SDL_CONTROLLERAXISMOTION";
    case SDL_CONTROLLERBUTTONDOWN: return "SDL_CONTROLLERBUTTONDOWN";
    case SDL_CONTROLLERBUTTONUP: return "SDL_CONTROLLERBUTTONUP";
    case SDL_CONTROLLERDEVICEADDED: return "SDL_CONTROLLERDEVICEADDED";
    case SDL_CONTROLLERDEVICEREMOVED: return "SDL_CONTROLLERDEVICEREMOVED";
    case SDL_CONTROLLERDEVICEREMAPPED: return "SDL_CONTROLLERDEVICEREMAPPED";
    case SDL_CONTROLLERTOUCHPADDOWN: return "SDL_CONTROLLERTOUCHPADDOWN";
    case SDL_CONTROLLERTOUCHPADMOTION: return "SDL_CONTROLLERTOUCHPADMOTION";
    case SDL_CONTROLLERTOUCHPADUP: return "SDL_CONTROLLERTOUCHPADUP";
    case SDL_CONTROLLERSENSORUPDATE: return "SDL_CONTROLLERSENSORUPDATE";
    case SDL_FINGERDOWN: return "SDL_FINGERDOWN";
    case SDL_FINGERUP: return "SDL_FINGERUP";
    case SDL_FINGERMOTION: return "SDL_FINGERMOTION";
    case SDL_DOLLARGESTURE: return "SDL_DOLLARGESTURE";
    case SDL_DOLLARRECORD: return "SDL_DOLLARRECORD";
    case SDL_MULTIGESTURE: return "SDL_MULTIGESTURE";
    case SDL_CLIPBOARDUPDATE: return "SDL_CLIPBOARDUPDATE";
    case SDL_DROPFILE: return "SDL_DROPFILE";
    case SDL_DROPTEXT: return "SDL_DROPTEXT";
    case SDL_DROPBEGIN: return "SDL_DROPBEGIN";
    case SDL_DROPCOMPLETE: return "SDL_DROPCOMPLETE";
    case SDL_AUDIODEVICEADDED: return "SDL_AUDIODEVICEADDED";
    case SDL_AUDIODEVICEREMOVED: return "SDL_AUDIODEVICEREMOVED";
    case SDL_SENSORUPDATE: return "SDL_SENSORUPDATE";
    case SDL_RENDER_TARGETS_RESET: return "SDL_RENDER_TARGETS_RESET";
    case SDL_RENDER_DEVICE_RESET: return "SDL_RENDER_DEVICE_RESET";
    default: return NULL;
    }
}

static void log_event(const SDL_Event *e) {
    const char *name = event_name(e->type);
    if (name == NULL) {
        CHECK("event 0x%x", e->type);
    } else if (e->type == SDL_WINDOWEVENT) {
        CHECK("event %s %s", name, window_event_name(e->window.event));
    } else if (e->type == SDL_DISPLAYEVENT) {
        CHECK("event %s display %u kind %u", name, e->display.display, e->display.event);
    } else {
        CHECK("event %s", name);
    }
}

int SDL_main(int argc, char *argv[]) {
    SDL_Window *window;
    SDL_Renderer *renderer;
    int running = 1;
    int frame = 0;
    (void)argc;
    (void)argv;

    check_arena();
    check_lib();

    SDL_SetHint(SDL_HINT_ACCELEROMETER_AS_JOYSTICK, "0");
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS | SDL_INIT_GAMECONTROLLER) != 0) {
        CHECK("sdl init fail %s", SDL_GetError());
        return 1;
    }
    window = SDL_CreateWindow("rs64 check", SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED, 0, 0,
                              SDL_WINDOW_FULLSCREEN | SDL_WINDOW_SHOWN);
    renderer = window != NULL ? SDL_CreateRenderer(window, -1, SDL_RENDERER_PRESENTVSYNC) : NULL;
    if (renderer == NULL) {
        CHECK("sdl window fail %s", SDL_GetError());
    }
    CHECK("running");

    while (running) {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            log_event(&e);
            if (e.type == SDL_QUIT) {
                running = 0;
            }
        }
        if (renderer != NULL) {
            int t = frame++ % 120;
            SDL_SetRenderDrawColor(renderer, 0, (Uint8)(t * 2), 64, 255);
            SDL_RenderClear(renderer);
            SDL_RenderPresent(renderer);
        } else {
            SDL_Delay(16);
        }
    }
    CHECK("quit");
    if (renderer != NULL) {
        SDL_DestroyRenderer(renderer);
    }
    if (window != NULL) {
        SDL_DestroyWindow(window);
    }
    SDL_Quit();
    return 0;
}
