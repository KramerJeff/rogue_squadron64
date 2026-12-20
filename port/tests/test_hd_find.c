#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include "../src/gfx/hd_pack.h"

static int failures;

static void check(int ok, const char *what) {
    if (!ok) {
        fprintf(stderr, "FAIL: %s\n", what);
        failures++;
    }
}

static void make_dir(char *dir, size_t size) {
    const char *base = getenv("TMPDIR");
    if (base == NULL) {
        base = "/tmp";
    }
    snprintf(dir, size, "%s/rs64_hd_find_XXXXXX", base);
    if (mkdtemp(dir) == NULL) {
        fprintf(stderr, "cannot make a temp dir\n");
        exit(1);
    }
}

static void touch(const char *dir, const char *name) {
    char path[1024];
    FILE *f;
    snprintf(path, sizeof(path), "%s/%s", dir, name);
    f = fopen(path, "wb");
    if (f == NULL) {
        fprintf(stderr, "cannot write %s\n", path);
        exit(1);
    }
    fclose(f);
}

static void make_packs(char *save, size_t size, char *packs, size_t packs_size) {
    make_dir(save, size);
    snprintf(packs, packs_size, "%s/texture_packs", save);
    if (mkdir(packs, 0755) != 0) {
        fprintf(stderr, "cannot make %s\n", packs);
        exit(1);
    }
}

static void cli_wins(void) {
    char save[512];
    char packs[600];
    char out[1024];
    make_packs(save, sizeof(save), packs, sizeof(packs));
    touch(packs, "a.zip");
    check(rs64_hd_find("/x/cli.zip", "/x/env.zip", save, out, sizeof(out)) == 1, "cli_wins: found");
    check(strcmp(out, "/x/cli.zip") == 0, "cli_wins: path is the cli one");
}

static void env_beats_folder(void) {
    char save[512];
    char packs[600];
    char out[1024];
    make_packs(save, sizeof(save), packs, sizeof(packs));
    touch(packs, "a.zip");
    check(rs64_hd_find(NULL, "/x/env.zip", save, out, sizeof(out)) == 1, "env_beats_folder: found");
    check(strcmp(out, "/x/env.zip") == 0, "env_beats_folder: path is the env one");
    check(rs64_hd_find("", "/x/env.zip", save, out, sizeof(out)) == 1, "env_beats_folder: empty cli skipped");
    check(strcmp(out, "/x/env.zip") == 0, "env_beats_folder: empty cli gives env");
}

static void folder_first_zip_by_name(void) {
    char save[512];
    char packs[600];
    char want[1024];
    char out[1024];
    make_packs(save, sizeof(save), packs, sizeof(packs));
    touch(packs, "b.zip");
    touch(packs, "a.zip");
    snprintf(want, sizeof(want), "%s/a.zip", packs);
    check(rs64_hd_find(NULL, "", save, out, sizeof(out)) == 1, "folder_first_zip_by_name: found");
    check(strcmp(out, want) == 0, "folder_first_zip_by_name: picks a.zip");
}

static void none_returns_0(void) {
    char save[512];
    char packs[600];
    char out[1024];
    make_packs(save, sizeof(save), packs, sizeof(packs));
    check(rs64_hd_find(NULL, NULL, save, out, sizeof(out)) == 0, "none_returns_0: empty folder");
    check(rs64_hd_find(NULL, NULL, NULL, out, sizeof(out)) == 0, "none_returns_0: no save dir");
    check(rs64_hd_find(NULL, NULL, "/nonexistent/rs64_hd_find", out, sizeof(out)) == 0, "none_returns_0: missing dir");
}

static void ignores_non_zip(void) {
    char save[512];
    char packs[600];
    char want[1024];
    char out[1024];
    make_packs(save, sizeof(save), packs, sizeof(packs));
    touch(packs, "0readme.txt");
    touch(packs, "a.zip.bak");
    check(rs64_hd_find(NULL, NULL, save, out, sizeof(out)) == 0, "ignores_non_zip: no zip found");
    touch(packs, "c.zip");
    snprintf(want, sizeof(want), "%s/c.zip", packs);
    check(rs64_hd_find(NULL, NULL, save, out, sizeof(out)) == 1, "ignores_non_zip: zip found");
    check(strcmp(out, want) == 0, "ignores_non_zip: picks the zip");
}

int main(void) {
    cli_wins();
    env_beats_folder();
    folder_first_zip_by_name();
    none_returns_0();
    ignores_non_zip();
    return failures != 0;
}
