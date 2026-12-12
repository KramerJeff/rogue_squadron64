// Per-frame controller input on top of the polled pads (gPolledControllerPads, filled by copyPolledControllerPads):
// buttons with the analog stick folded in as four extra direction bits, the newly-pressed edge per port
// (gNewButtonsPressed / gPreviousButtonsPressed) and the stick as a -1..1 fraction. Every read returns 0 while
// gGameSettings.noControllerAtBoot (no controller at boot) is set.
// Entry points: setNewAndPreviousButtonsPressed (once a frame), readControllerInputs, getControllerNewButtonsPressed.
#include "common.h"

#include "game_settings.h"

#include "PR/os.h"
#include "PR/ultratypes.h"
#include "main/main_game_loop.h"
#include "main/npc_spawn_groups.h"
#include "main/controller_input.h"
#include "main/dat_npc_setup.h"
#include "main/controller_si_polling.h"
#include "main/controller_input.h"

u32 gPreviousButtonsPressed[4];
u32 gNewButtonsPressed[4];

void setNewAndPreviousButtonsPressed(void) {
    u32 unused[2] UNUSED; // unused; keeps the 0x28 frame (maybe a compiled-out helper's local)
    u32 i;
    u32 buttons;
    u32 *prev;

    for (i = 0; i < 4; i++) {
        prev = &gPreviousButtonsPressed[i];
        // TODO(revisit): owner-approved dead-code trick (2026-12-03): a dead store behind a NULL check on prev.
        // flow deletes the store (buttons is reassigned below) and jump2 the empty branch, but the branch's use
        // of prev gives gPreviousButtonsPressed's pointer the extra weighted refs that win it s0.
        if (prev == NULL) {
            buttons = 0;
        }
        buttons = readControllerInputs(i);
        gNewButtonsPressed[i] = buttons;
        gNewButtonsPressed[i] &= ~*prev;
        *prev = buttons;
    }
}

/* The pad buttons plus stick directions past 0.53: 0x800000 left, 0x400000 right, 0x100000 down, 0x200000 up. */
u32 getControllerButtonAndStick(u8 port) {
    f32 stick;
    u32 buttons;

    buttons = 0;
    if (gPolledControllerPads[port].errno == 1) {
        buttons = gPolledControllerPads[port].button;
    }
    if (gGameSettings.noControllerAtBoot == 0) {
        stick = getControllerStickXPercentage(port);
    } else {
        stick = 0.0f;
    }
    if (stick < -0.53f) {
        buttons |= 0x800000;
    }
    if (gGameSettings.noControllerAtBoot == 0) {
        stick = getControllerStickXPercentage(port);
    } else {
        stick = 0.0f;
    }
    if (stick > 0.53f) {
        buttons |= 0x400000;
    }
    if (gGameSettings.noControllerAtBoot == 0) {
        stick = getControllerStickYPercentage(port);
    } else {
        stick = 0.0f;
    }
    if (stick < -0.53f) {
        buttons |= 0x100000;
    }
    if (gGameSettings.noControllerAtBoot == 0) {
        stick = getControllerStickYPercentage(port);
    } else {
        stick = 0.0f;
    }
    if (stick > 0.53f) {
        buttons |= 0x200000;
    }
    return buttons;
}

void initNewAndPreviousButtonsPressed(void) {
    u8 i;

    for (i = 0;  i < 4; i++) {
        gNewButtonsPressed[i] = 0;
        gPreviousButtonsPressed[i] = 0;
    }
}

s32 isControllerConnected(u8 port) {
    return gPolledControllerPads[port].errno == 1;
}

u32 readControllerInputs(u8 port) {
    if (gGameSettings.noControllerAtBoot == 0) {
        return getControllerButtonAndStick(port);
    } else {
        return 0;
    }
}

u32 getControllerNewButtonsPressed(u8 port) {
    return gNewButtonsPressed[port];
}

void waitForButtonsReleased(u8 port) {
    u16 buttons;

    while(1) {
        if (gGameSettings.noControllerAtBoot == 0) {
            buttons = getControllerButtonAndStick(port);
        } else {
            buttons = 0;
        }
        if (buttons == 0) break;
        copyPolledControllerPads();
    }
}

void unsetControllerNewButtonsPressed(u8 port, u32 mask) {
    gNewButtonsPressed[port] &= ~mask;
}

f32 getControllerStickXPercentageGated(u8 port) {
    if (gGameSettings.noControllerAtBoot == 0) {
        return getControllerStickXPercentage(port);
    } else {
        return 0.0f;
    }
}

f32 getControllerStickYPercentageGated(u8 port) {
    if (gGameSettings.noControllerAtBoot == 0) {
        return getControllerStickYPercentage(port);
    } else {
        return 0.0f;
    }
}

f32 getControllerStickXPercentage(u8 port) {
    return (f32)gPolledControllerPads[port].stick_x / 128.0;
}

f32 getControllerStickYPercentage(u8 port) {
    return (f32)gPolledControllerPads[port].stick_y / 128.0;
}

INCLUDE_ASM("asm/nonmatchings/main/controller_input", fake_func_8007A0E8);
