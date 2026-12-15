#include <string.h>

#include "input.h"

#ifndef __ANDROID__
#include "script.h"
#endif

#ifdef RS64_HAVE_SDL2
#include <SDL.h>
#endif

#undef errno

#define DEAD_ZONE 8000
#define AXIS_MAX 32767
#define STICK_MAX 80
#define HALF 16384

static s8 scale_axis(int v) {
    int mag = v < 0 ? -v : v;
    int out;
    if (mag <= DEAD_ZONE) {
        return 0;
    }
    if (mag > AXIS_MAX) {
        mag = AXIS_MAX;
    }
    out = ((mag - DEAD_ZONE) * STICK_MAX + (AXIS_MAX - DEAD_ZONE) / 2) / (AXIS_MAX - DEAD_ZONE);
    return (s8)(v < 0 ? -out : out);
}

static int key_axis(u32 keys, u32 minus, u32 plus) {
    int v = 0;
    if (keys & minus) {
        v -= STICK_MAX;
    }
    if (keys & plus) {
        v += STICK_MAX;
    }
    return v;
}

void rs64_input_map(const RS64InputState *in, OSContPad *out) {
    u16 b = 0;
    u32 p = in->buttons;
    u32 k = in->keys;

    if (p & RS64_PAD_A) b |= A_BUTTON;
    if (p & RS64_PAD_B) b |= B_BUTTON;
    if (p & RS64_PAD_START) b |= START_BUTTON;
    if (p & RS64_PAD_DPAD_UP) b |= U_JPAD;
    if (p & RS64_PAD_DPAD_DOWN) b |= D_JPAD;
    if (p & RS64_PAD_DPAD_LEFT) b |= L_JPAD;
    if (p & RS64_PAD_DPAD_RIGHT) b |= R_JPAD;
    if (in->lt >= HALF) b |= Z_TRIG;
    if (in->rt >= HALF) b |= R_TRIG;
    if (in->ry <= -HALF) b |= U_CBUTTONS;
    if (in->ry >= HALF) b |= D_CBUTTONS;
    if (in->rx <= -HALF) b |= L_CBUTTONS;
    if (in->rx >= HALF) b |= R_CBUTTONS;
    if (k & RS64_KEY_X) b |= A_BUTTON;
    if (k & RS64_KEY_C) b |= B_BUTTON;
    if (k & RS64_KEY_A) b |= Z_TRIG;
    if (k & RS64_KEY_S) b |= R_TRIG;
    if (k & RS64_KEY_I) b |= U_CBUTTONS;
    if (k & RS64_KEY_J) b |= L_CBUTTONS;
    if (k & RS64_KEY_K) b |= D_CBUTTONS;
    if (k & RS64_KEY_L) b |= R_CBUTTONS;
    if (k & RS64_KEY_ENTER) b |= START_BUTTON;

    out->button = b;
    out->stick_x = scale_axis(in->lx);
    out->stick_y = scale_axis(-(int)in->ly);
    if (k & (RS64_KEY_LEFT | RS64_KEY_RIGHT)) {
        out->stick_x = (s8)key_axis(k, RS64_KEY_LEFT, RS64_KEY_RIGHT);
    }
    if (k & (RS64_KEY_UP | RS64_KEY_DOWN)) {
        out->stick_y = (s8)key_axis(k, RS64_KEY_DOWN, RS64_KEY_UP);
    }
    out->errno = 0;
}

#ifdef RS64_HAVE_SDL2
static SDL_GameController *controller;
static int sdl_started;

static void find_controller(void) {
    int i;
    if (controller != NULL && SDL_GameControllerGetAttached(controller)) {
        return;
    }
    if (controller != NULL) {
        SDL_GameControllerClose(controller);
        controller = NULL;
    }
    for (i = 0; i < SDL_NumJoysticks(); i++) {
        if (SDL_IsGameController(i)) {
            controller = SDL_GameControllerOpen(i);
            if (controller != NULL) {
                return;
            }
        }
    }
}

static void read_controller(RS64InputState *s) {
    static const struct {
        SDL_GameControllerButton sdl;
        u32 bit;
    } buttons[] = {
        {SDL_CONTROLLER_BUTTON_A, RS64_PAD_A},
        {SDL_CONTROLLER_BUTTON_B, RS64_PAD_B},
        {SDL_CONTROLLER_BUTTON_X, RS64_PAD_X},
        {SDL_CONTROLLER_BUTTON_Y, RS64_PAD_Y},
        {SDL_CONTROLLER_BUTTON_START, RS64_PAD_START},
        {SDL_CONTROLLER_BUTTON_BACK, RS64_PAD_BACK},
        {SDL_CONTROLLER_BUTTON_LEFTSHOULDER, RS64_PAD_LB},
        {SDL_CONTROLLER_BUTTON_RIGHTSHOULDER, RS64_PAD_RB},
        {SDL_CONTROLLER_BUTTON_DPAD_UP, RS64_PAD_DPAD_UP},
        {SDL_CONTROLLER_BUTTON_DPAD_DOWN, RS64_PAD_DPAD_DOWN},
        {SDL_CONTROLLER_BUTTON_DPAD_LEFT, RS64_PAD_DPAD_LEFT},
        {SDL_CONTROLLER_BUTTON_DPAD_RIGHT, RS64_PAD_DPAD_RIGHT},
    };
    size_t i;
    int lt;
    int rt;

    find_controller();
    if (controller == NULL) {
        return;
    }
    for (i = 0; i < sizeof(buttons) / sizeof(buttons[0]); i++) {
        if (SDL_GameControllerGetButton(controller, buttons[i].sdl)) {
            s->buttons |= buttons[i].bit;
        }
    }
    s->lx = SDL_GameControllerGetAxis(controller, SDL_CONTROLLER_AXIS_LEFTX);
    s->ly = SDL_GameControllerGetAxis(controller, SDL_CONTROLLER_AXIS_LEFTY);
    s->rx = SDL_GameControllerGetAxis(controller, SDL_CONTROLLER_AXIS_RIGHTX);
    s->ry = SDL_GameControllerGetAxis(controller, SDL_CONTROLLER_AXIS_RIGHTY);
    lt = SDL_GameControllerGetAxis(controller, SDL_CONTROLLER_AXIS_TRIGGERLEFT);
    rt = SDL_GameControllerGetAxis(controller, SDL_CONTROLLER_AXIS_TRIGGERRIGHT);
    s->lt = (u16)(lt < 0 ? 0 : lt);
    s->rt = (u16)(rt < 0 ? 0 : rt);
}

static void read_keyboard(RS64InputState *s) {
    static const struct {
        SDL_Scancode sdl;
        u32 bit;
    } keys[] = {
        {SDL_SCANCODE_UP, RS64_KEY_UP},
        {SDL_SCANCODE_DOWN, RS64_KEY_DOWN},
        {SDL_SCANCODE_LEFT, RS64_KEY_LEFT},
        {SDL_SCANCODE_RIGHT, RS64_KEY_RIGHT},
        {SDL_SCANCODE_X, RS64_KEY_X},
        {SDL_SCANCODE_C, RS64_KEY_C},
        {SDL_SCANCODE_A, RS64_KEY_A},
        {SDL_SCANCODE_S, RS64_KEY_S},
        {SDL_SCANCODE_I, RS64_KEY_I},
        {SDL_SCANCODE_J, RS64_KEY_J},
        {SDL_SCANCODE_K, RS64_KEY_K},
        {SDL_SCANCODE_L, RS64_KEY_L},
        {SDL_SCANCODE_RETURN, RS64_KEY_ENTER},
        {SDL_SCANCODE_KP_ENTER, RS64_KEY_ENTER},
    };
    const Uint8 *state;
    size_t i;

    if (!SDL_WasInit(SDL_INIT_VIDEO)) {
        return;
    }
    state = SDL_GetKeyboardState(NULL);
    for (i = 0; i < sizeof(keys) / sizeof(keys[0]); i++) {
        if (state[keys[i].sdl]) {
            s->keys |= keys[i].bit;
        }
    }
}
#endif

void rs64_input_start(void) {
#ifdef RS64_HAVE_SDL2
    sdl_started = SDL_InitSubSystem(SDL_INIT_GAMECONTROLLER) == 0;
#endif
}

void rs64_input_poll(OSContPad *out) {
    RS64InputState s;
    memset(&s, 0, sizeof(s));
#ifdef RS64_HAVE_SDL2
    if (sdl_started) {
        read_controller(&s);
        read_keyboard(&s);
    }
#endif
    rs64_input_map(&s, out);
}

void rs64_input_read(OSContPad *out) {
#ifndef __ANDROID__
    if (rs64_script_poll(out)) {
        return;
    }
#endif
    rs64_input_poll(out);
}
