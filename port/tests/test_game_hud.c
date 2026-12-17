#include "mission_overlay/hud_and_pause_menu.c"

#include <stddef.h>
#include <stdio.h>

#include "../src/lit_faces.h"

static int failures;

static void check(int ok, const char *what) {
    if (!ok) {
        fprintf(stderr, "FAIL %s\n", what);
        failures++;
    }
}

static void pause_lights_read_as_scene_lights(void) {
    struct Rs64Light *first = (struct Rs64Light *)&gPauseMedalLights.first;
    struct Rs64Light *second = (struct Rs64Light *)&gPauseMedalLights.second;

    check(first->type == 1 && second->type == 1, "pause lights are directional");
    check(offsetof(struct PauseLightNode, dir) == offsetof(struct Rs64Light, dir), "pause lights: dir");
    check(offsetof(struct PauseLightNode, color) == offsetof(struct Rs64Light, color), "pause lights: colour");
    check(offsetof(struct PauseLightNode, range) == offsetof(struct Rs64Light, range), "pause lights: range");
    check(sizeof(struct PauseLightNode) >= sizeof(struct Rs64Light), "pause lights: size");
    check(first->next == second && second->prev == first, "pause lights are linked");
}

int main(void) {
    pause_lights_read_as_scene_lights();
    if (failures != 0) {
        return 1;
    }
    printf("test_game_hud: ok\n");
    return 0;
}
