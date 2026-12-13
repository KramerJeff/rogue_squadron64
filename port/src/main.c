#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "os/os_internal.h"
#include "rdram.h"
#include "rom_symbols.h"

void rs_main(void);

static const char *exit_at;

static void usage(FILE *out) {
    fprintf(out,
            "usage: rs64 --rom <rogue_squadron.z64> [--save-dir <dir>] [--exit-at <milestone>] [--timeout <seconds>]\n");
}

void rs64_milestone(const char *name) {
    printf("milestone: %s\n", name);
    fflush(stdout);
    if (exit_at != NULL && strcmp(exit_at, name) == 0) {
        exit(0);
    }
}

static void on_timeout(int sig) {
    static const char msg[] = "rs64: timed out\n";
    if (write(2, msg, sizeof(msg) - 1) < 0) {
    }
    rs64_os_dump();
    _exit(4);
}

int main(int argc, char **argv) {
    const char *rom = NULL;
    const char *save_dir = NULL;
    int timeout = 0;
    char err[256];
    int i;
    rs64_guard_low_memory();
    rs64_install_crash_handler();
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
        } else {
            usage(stderr);
            return 1;
        }
    }
    if (rom == NULL) {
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
        signal(SIGALRM, on_timeout);
        alarm((unsigned)timeout);
    }
    rs64_os_run(rs_main);
    return 0;
}
