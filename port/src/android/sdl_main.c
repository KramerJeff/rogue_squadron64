#include <SDL.h>

#include "../app_start.h"
#include "jni_bridge.h"
#include "rs64_native.h"

static const Rs64AppHooks hooks = {rs64_android_request_relaunch, rs64_android_fatal, rs64_android_rom_rejected};

static void pump(void) {
    SDL_Event e;

    if (!SDL_WaitEventTimeout(&e, 100)) {
        return;
    }
    do {
        if (e.type == SDL_QUIT) {
            rs64_exit(0);
        }
    } while (SDL_PollEvent(&e));
}

int SDL_main(int argc, char **argv) {
    rs64_app_hooks_set(&hooks);
    if (SDL_Init(SDL_INIT_EVENTS) != 0) {
        rs64_android_fatal(SDL_GetError());
        return 2;
    }
    return rs64_app_run_beside(rs64_main, argc, argv, pump);
}
