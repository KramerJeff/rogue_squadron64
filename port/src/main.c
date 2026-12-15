#include <pthread.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#include <stdint.h>

#include "gfx/gfx.h"
#include "gfx/hd_pack.h"
#include "os/os_internal.h"
#include "os/si.h"
#include "input/input.h"
#ifndef __ANDROID__
#include "input/script.h"
#endif
#include "present.h"
#include "audio/sink.h"
#include "rdram.h"
#include "rom_symbols.h"

void rs_main(void);

static const char *exit_at;
static size_t exit_at_len;
static double exit_after;
static u32 frames_at_milestone;

static void usage(FILE *out) {
    fprintf(out,
            "usage: rs64 --rom <rogue_squadron.z64> [--save-dir <dir>] [--exit-at <milestone>[+<seconds>]] [--timeout <seconds>]\n"
            "            [--headless | --window] [--screenshot <file.png>] [--hd-pack <pack.zip|dir>] [--audio] [--audio-dump <file.wav>]\n");
#ifndef __ANDROID__
    fprintf(out, "            [--input <script>]\n");
#endif
}

#ifndef __ANDROID__
static void input_timed_out(void) {
    int line;
    const char *milestone = rs64_script_waiting(&line);
    if (milestone != NULL) {
        fprintf(stderr, "input: still waiting for %s (line %d)\n", milestone, line);
    }
}

static int load_input(const char *path) {
    FILE *f = fopen(path, "rb");
    char *text;
    long len;
    char err[256];
    int r;
    if (f == NULL || fseek(f, 0, SEEK_END) != 0 || (len = ftell(f)) < 0 || fseek(f, 0, SEEK_SET) != 0) {
        fprintf(stderr, "rs64: cannot read %s\n", path);
        if (f != NULL) {
            fclose(f);
        }
        return -1;
    }
    text = malloc((size_t)len + 1);
    if (text == NULL || fread(text, 1, (size_t)len, f) != (size_t)len) {
        fprintf(stderr, "rs64: cannot read %s\n", path);
        free(text);
        fclose(f);
        return -1;
    }
    fclose(f);
    text[len] = '\0';
    r = rs64_script_load(text, err, sizeof(err));
    free(text);
    if (r != 0) {
        fprintf(stderr, "rs64: %s: %s\n", path, err);
        return -1;
    }
    rs64_script_echo(stdout);
    rs64_os_timeout_hook = input_timed_out;
    return 0;
}
#endif

static void *exit_later(void *unused) {
    struct timespec wait;
    wait.tv_sec = (time_t)exit_after;
    wait.tv_nsec = (long)((exit_after - (double)wait.tv_sec) * 1e9);
    while (nanosleep(&wait, &wait) != 0) {
    }
    printf("frames: %u\n", rs64_vi_swap_count() - frames_at_milestone);
    if (!rs64_present_exit_after_frames(3)) {
        rs64_exit(0);
    }
    return NULL;
}

void rs64_milestone(const char *name) {
    pthread_t t;
    printf("milestone: %s\n", name);
    fflush(stdout);
#ifndef __ANDROID__
    rs64_script_milestone(name);
#endif
    if (exit_at == NULL || strlen(name) != exit_at_len || strncmp(exit_at, name, exit_at_len) != 0) {
        return;
    }
    if (exit_at[exit_at_len] == '+') {
        frames_at_milestone = rs64_vi_swap_count();
        exit_at = NULL;
        if (pthread_create(&t, NULL, exit_later, NULL) == 0) {
            pthread_detach(t);
        }
    } else if (!rs64_present_exit_after_frames(3)) {
        rs64_exit(0);
    }
}

static int parse_exit_at(const char *arg) {
    const char *plus = strchr(arg, '+');
    char *end;
    exit_at = arg;
    exit_at_len = plus != NULL ? (size_t)(plus - arg) : strlen(arg);
    if (plus == NULL) {
        return 1;
    }
    exit_after = strtod(plus + 1, &end);
    return plus[1] != '\0' && *end == '\0' && exit_after > 0;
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
    const char *hd_pack = NULL;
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
            if (!parse_exit_at(argv[++i])) {
                usage(stderr);
                return 1;
            }
        } else if (strcmp(argv[i], "--timeout") == 0 && i + 1 < argc) {
            timeout = atoi(argv[++i]);
        } else if (strcmp(argv[i], "--headless") == 0) {
            headless = 1;
        } else if (strcmp(argv[i], "--window") == 0) {
            window = 1;
        } else if (strcmp(argv[i], "--screenshot") == 0 && i + 1 < argc) {
            screenshot = argv[++i];
        } else if (strcmp(argv[i], "--hd-pack") == 0 && i + 1 < argc) {
            hd_pack = argv[++i];
        } else if (strcmp(argv[i], "--audio") == 0) {
            audio = 1;
        } else if (strcmp(argv[i], "--audio-dump") == 0 && i + 1 < argc) {
            audio_dump = argv[++i];
#ifndef __ANDROID__
        } else if (strcmp(argv[i], "--input") == 0 && i + 1 < argc) {
            if (load_input(argv[++i]) != 0) {
                return 1;
            }
#endif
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
    {
        const char *ext_dir = getenv("RS64_EXTERNAL_FILES_DIR");
        const char *packs_env = getenv("RS64_TEXTURE_PACKS_DIR");
        char packs_dir[1024];
        if (ext_dir == NULL || ext_dir[0] == '\0') {
            ext_dir = save_dir;
        }
        if (ext_dir != NULL && ext_dir[0] != '\0') {
            snprintf(packs_dir, sizeof(packs_dir), "%s/texture_packs", ext_dir);
            rs64_hd_pack_mount_dir(packs_dir);
        }
        if (packs_env != NULL && packs_env[0] != '\0') {
            rs64_hd_pack_mount_dir(packs_env);
        }
        if (hd_pack == NULL) {
            hd_pack = getenv("RS64_HD_PACK");
        }
        if (hd_pack != NULL && hd_pack[0] != '\0') {
            struct stat st;
            if (stat(hd_pack, &st) != 0) {
                fprintf(stderr, "rs64: failed to open HD texture pack %s\n", hd_pack);
            } else if (S_ISDIR(st.st_mode)) {
                rs64_hd_pack_mount_dir(hd_pack);
            } else if (!rs64_hd_pack_mount(hd_pack)) {
                fprintf(stderr, "rs64: failed to open HD texture pack %s\n", hd_pack);
            }
        }
        if (rs64_hd_pack_entry_count() > 0) {
            printf("hd_pack: mounted %u entries\n", rs64_hd_pack_entry_count());
        }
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
    if (mode == RS64_PRESENT_WINDOW) {
        rs64_input_start();
    }
    rs64_cont_read_hook = rs64_input_read;
    rs64_os_run(rs_main);
    return 0;
}
