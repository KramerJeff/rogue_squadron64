#include <SDL.h>
#include <stdio.h>
#include <string.h>

#include "../src/input/input.h"
#include "../src/present.h"

#undef errno

static int failures;
static int requests;
static int last_request;

void rs64_game_request_pause(int pause) {
    requests++;
    last_request = pause;
}

int rs64_game_paused(void) {
    return 0;
}

int rs64_game_pause_requested(void) {
    return 0;
}

void rs64_input_state(RS64InputState *s) {
    memset(s, 0, sizeof(*s));
}

static void check(int ok, const char *what) {
    if (!ok) {
        fprintf(stderr, "FAIL %s\n", what);
        failures++;
    }
}

static void expect(int event, int pause, const char *what) {
    int before = requests;
    rs64_present_window_event(event);
    check(requests == before + 1 && last_request == pause, what);
    check(rs64_present_surface_ok() == !pause, what);
}

int main(void) {
    int before;
    expect(SDL_WINDOWEVENT_MINIMIZED, 1, "minimised pauses");
    expect(SDL_WINDOWEVENT_RESTORED, 0, "restored resumes");
    expect(SDL_WINDOWEVENT_HIDDEN, 1, "hidden pauses");
    expect(SDL_WINDOWEVENT_SHOWN, 0, "shown resumes");
    expect(SDL_WINDOWEVENT_MINIMIZED, 1, "minimised again pauses");
    expect(SDL_WINDOWEVENT_MAXIMIZED, 0, "maximised resumes");
    before = requests;
    rs64_present_window_event(SDL_WINDOWEVENT_MOVED);
    rs64_present_window_event(SDL_WINDOWEVENT_FOCUS_LOST);
    check(requests == before, "other window events request nothing");
    if (failures == 0) {
        printf("test_present_window: ok\n");
    }
    return failures != 0;
}
