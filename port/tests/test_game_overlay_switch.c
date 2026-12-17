#include "PR/ultratypes.h"

#include <stdio.h>

#include "../src/overlay_state.h"

extern s32 gCurrentLoadedOverlay;
extern u8 gTextureContextCount;
extern u32 gBackdropRequestNextToken;
void loadOverlay(s32 overlay);

static int failures;

static void check(int ok, const char *what) {
    if (!ok) {
        fprintf(stderr, "FAIL %s\n", what);
        failures++;
    }
}

static void menu_session(void) {
    gTextureContextCount = 6;
    gBackdropRequestNextToken = 9;
}

static void same_overlay_keeps_the_menu_state(void) {
    loadOverlay(1);
    menu_session();
    loadOverlay(1);
    check(gTextureContextCount == 6, "same_overlay_keeps_the_menu_state: gTextureContextCount kept");
    check(gBackdropRequestNextToken == 9, "same_overlay_keeps_the_menu_state: gBackdropRequestNextToken kept");
}

static void switch_back_to_the_menu_restarts_it(void) {
    loadOverlay(1);
    menu_session();
    loadOverlay(2);
    check(gTextureContextCount == 6, "switch_back_to_the_menu_restarts_it: menu left alone by the cinematic load");
    loadOverlay(1);
    check(gCurrentLoadedOverlay == 1, "switch_back_to_the_menu_restarts_it: menu loaded");
    check(gTextureContextCount == 0, "switch_back_to_the_menu_restarts_it: gTextureContextCount back to 0");
    check(gBackdropRequestNextToken == 1, "switch_back_to_the_menu_restarts_it: gBackdropRequestNextToken back to 1");
}

int main(void) {
    rs64_overlay_snapshot();
    same_overlay_keeps_the_menu_state();
    switch_back_to_the_menu_restarts_it();
    if (failures != 0) {
        return 1;
    }
    printf("test_game_overlay_switch: ok\n");
    return 0;
}
