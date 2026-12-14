#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <stdint.h>

#include "gfx/gfx.h"
#include "os/os_internal.h"
#include "present.h"
#include "audio/sink.h"
#include "rdram.h"
#include "rom_symbols.h"

void rs_main(void);

static const char *exit_at;

static void usage(FILE *out) {
    fprintf(out,
            "usage: rs64 --rom <rogue_squadron.z64> [--save-dir <dir>] [--exit-at <milestone>] [--timeout <seconds>]\n"
            "            [--headless | --window] [--screenshot <file.png>] [--audio] [--audio-dump <file.wav>]\n");
}

void rs64_milestone(const char *name) {
    printf("milestone: %s\n", name);
    fflush(stdout);
    if (exit_at != NULL && strcmp(exit_at, name) == 0 && !rs64_present_exit_after_frames(3)) {
        rs64_exit(0);
    }
}

static void swapped(void *frame_buffer) {
    rs64_present_show((u32)(uintptr_t)frame_buffer);
}

int main(int argc, char **argv) {
    const char *rom = NULL;
    const char *save_dir = NULL;
    int timeout = 0;
    int headless = 0;
    int window = 0;
    int audio = 0;
    const char *audio_dump = NULL;
    const char *screenshot = NULL;
    int mode;
    char err[256];
    int i;
    rs64_guard_low_memory();
    rs64_install_crash_handler();
    if (!rs64_gfx_image_window_ok()) {
        fprintf(stderr, "rs64: the program image crosses a 4 GiB boundary, so display lists in it cannot be addressed\n");
        return 2;
    }
    for (i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--help") == 0) {
            usage(stdout);
            return 0;
        } else if (strcmp(argv[i], "--rom") == 0 && i + 1 < argc) {
            rom = argv[++i];
        } else if (strcmp(argv[i], "--save-dir") == 0 && i + 1 < argc) {
            save_dir = argv[++i];
        } else if (strcmp(argv[i], "--exit-at") == 0 && i + 1 < argc) {
            exit_at = argv[++i];
        } else if (strcmp(argv[i], "--timeout") == 0 && i + 1 < argc) {
            timeout = atoi(argv[++i]);
        } else if (strcmp(argv[i], "--headless") == 0) {
            headless = 1;
        } else if (strcmp(argv[i], "--window") == 0) {
            window = 1;
        } else if (strcmp(argv[i], "--screenshot") == 0 && i + 1 < argc) {
            screenshot = argv[++i];
        } else if (strcmp(argv[i], "--audio") == 0) {
            audio = 1;
        } else if (strcmp(argv[i], "--audio-dump") == 0 && i + 1 < argc) {
            audio_dump = argv[++i];
        } else {
            usage(stderr);
            return 1;
        }
    }
    if (rom == NULL || (headless && (window || screenshot != NULL))) {
        usage(stderr);
        return 1;
    }
    if (rs64_rom_load(rom, err, sizeof(err)) != 0) {
        fprintf(stderr, "rs64: %s\n", err);
        return 2;
    }
    if (rs64_rom_symbols_load() != 0) {
        return 2;
    }
    if (save_dir != NULL) {
        char path[1024];
        snprintf(path, sizeof(path), "%s/eeprom.bin", save_dir);
        rs64_eeprom_set_path(path);
    }
    if (timeout > 0) {
        rs64_os_set_timeout_ms((long long)timeout * 1000);
    }
    mode = headless ? RS64_PRESENT_HEADLESS : screenshot != NULL && !window ? RS64_PRESENT_OFFSCREEN : RS64_PRESENT_WINDOW;
    mode = rs64_present_start(mode, 320, 240);
    if (screenshot != NULL) {
        if (mode == RS64_PRESENT_HEADLESS) {
            fprintf(stderr, "rs64: no EGL display, so no screenshot can be taken\n");
            return 77;
        }
        rs64_present_screenshot_at_exit(screenshot);
    }
    rs64_audio_sink_open(audio || mode == RS64_PRESENT_WINDOW ? RS64_SINK_SDL : RS64_SINK_NULL, audio_dump);
    rs64_vi_swap_hook = swapped;
    rs64_gfx_task_hook = rs64_gfx_run_task;
    rs64_os_run(rs_main);
    return 0;
}
