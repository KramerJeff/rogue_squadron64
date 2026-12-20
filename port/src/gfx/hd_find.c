#include <dirent.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>

#include "hd_pack.h"

static int copy_out(const char *path, char *out, size_t n) {
    int len = snprintf(out, n, "%s", path);
    return len >= 0 && (size_t)len < n;
}

static int is_zip_name(const char *name) {
    size_t len = strlen(name);
    return len > 4 && strcasecmp(name + len - 4, ".zip") == 0;
}

int rs64_hd_find(const char *cli, const char *env, const char *save_dir, char *out, size_t n) {
    char dir_path[1024];
    char best[256];
    DIR *dir;
    struct dirent *e;
    int len;

    if (out == NULL || n == 0) {
        return 0;
    }
    if (cli != NULL && cli[0] != '\0') {
        return copy_out(cli, out, n);
    }
    if (env != NULL && env[0] != '\0') {
        return copy_out(env, out, n);
    }
    if (save_dir == NULL || save_dir[0] == '\0') {
        return 0;
    }
    len = snprintf(dir_path, sizeof(dir_path), "%s/texture_packs", save_dir);
    if (len < 0 || (size_t)len >= sizeof(dir_path)) {
        return 0;
    }
    dir = opendir(dir_path);
    if (dir == NULL) {
        return 0;
    }
    best[0] = '\0';
    while ((e = readdir(dir)) != NULL) {
        if (e->d_name[0] == '.' || !is_zip_name(e->d_name) || strlen(e->d_name) >= sizeof(best)) {
            continue;
        }
        if (best[0] == '\0' || strcmp(e->d_name, best) < 0) {
            snprintf(best, sizeof(best), "%s", e->d_name);
        }
    }
    closedir(dir);
    if (best[0] == '\0') {
        return 0;
    }
    len = snprintf(out, n, "%s/%s", dir_path, best);
    return len >= 0 && (size_t)len < n;
}
