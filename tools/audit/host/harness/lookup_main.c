/* Manifest lookup harness: find_manifest_entry (src/main/asset_dma_manifest.c) through get_asset_size_simple,
 * get_asset_size_extra and get_manifest_entry_type, on the ROM's real manifests.
 *
 *   lookup_harness <inputs dir> <mode>
 *
 * modes:
 *   files     every file of both segments by its full path; sizes must equal the manifest's
 *   variants  the texture-variant probe of mesh_objects.c / hud_and_pause_menu.c: the first character of the
 *             last path component replaced by '1'..'4'; the type must be 1 exactly when that file exists
 *   missing   names that are not in the manifest, including the empty name
 *   dir       paths that name a directory rather than a file (not something the game is known to ask for)
 *   longcomponent  23- and 30-character path components (the 0x18-byte component buffer); not a game input
 *   longpath       a 300-character path (the 0x100-byte path buffer); not a game input
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "host_util.h"

void glue_install_manifest(long seg, unsigned char *raw, unsigned long len);
long glue_size_simple(long seg, char *name);
long glue_size_extra(long seg, char *name);
long glue_entry_type(long seg, char *name);

#define MAXE 4096
static struct {
    int seg;
    int dir;
    char path[256];
    unsigned long dsize;
    unsigned long csize;
    unsigned flags;
} idx[MAXE];
static int nidx;

static int exists_file(int seg, const char *p) {
    int i;

    for (i = 0; i < nidx; i++) {
        if (idx[i].seg == seg && !idx[i].dir && strcmp(idx[i].path, p) == 0) {
            return 1;
        }
    }
    return 0;
}

int main(int argc, char **argv) {
    char path[512];
    char line[1024];
    const char *mode;
    unsigned long len;
    unsigned char *raw;
    FILE *f;
    int seg;
    int i;
    int bad = 0;
    int n = 0;

    if (argc < 3) {
        fprintf(stderr, "usage: %s inputs-dir mode\n", argv[0]);
        return 2;
    }
    mode = argv[2];
    for (seg = 0; seg < 2; seg++) {
        snprintf(path, sizeof(path), "%s/manifest_%d.bin", argv[1], seg);
        raw = host_read_file(path, &len);
        glue_install_manifest(seg, raw, len);
        free(raw);
    }
    snprintf(path, sizeof(path), "%s/lookup_index.tsv", argv[1]);
    f = fopen(path, "r");
    if (f == NULL) {
        return 2;
    }
    while (fgets(line, sizeof(line), f) != NULL && nidx < MAXE) {
        char kind[8];

        if (sscanf(line, "%d\t%7s\t%255s\t%lu\t%lu\t%u", &idx[nidx].seg, kind, idx[nidx].path, &idx[nidx].dsize,
                   &idx[nidx].csize, &idx[nidx].flags) == 6) {
            idx[nidx].dir = strcmp(kind, "dir") == 0;
            nidx++;
        }
    }
    fclose(f);

    if (strcmp(mode, "files") == 0) {
        for (i = 0; i < nidx; i++) {
            char name[256];
            long s;
            long t;

            if (idx[i].dir) {
                continue;
            }
            strcpy(name, idx[i].path);
            s = glue_size_simple(idx[i].seg, name);
            t = glue_entry_type(idx[i].seg, name);
            n++;
            if ((unsigned long)s != idx[i].dsize || t != 1) {
                printf("RESULT lookup %d:%s MISMATCH size %ld want %lu type %ld\n", idx[i].seg, name, s,
                       idx[i].dsize, t);
                bad++;
            }
        }
        printf("RESULT lookup files %s %d lookups, %d wrong\n", bad ? "MISMATCH" : "ok", n, bad);
    } else if (strcmp(mode, "variants") == 0) {
        for (i = 0; i < nidx; i++) {
            char name[256];
            char *last;
            char d;

            if (idx[i].dir) {
                continue;
            }
            for (d = '1'; d <= '4'; d++) {
                long t;
                int want;

                strcpy(name, idx[i].path);
                last = strrchr(name, '/');
                last = last ? last + 1 : name;
                *last = d;
                want = exists_file(idx[i].seg, name);
                t = glue_entry_type(idx[i].seg, name);
                n++;
                if ((t == 1) != want) {
                    printf("RESULT lookup %d:%s MISMATCH type %ld, file %s\n", idx[i].seg, name, t,
                           want ? "exists" : "absent");
                    bad++;
                }
            }
        }
        printf("RESULT lookup variants %s %d lookups, %d wrong\n", bad ? "MISMATCH" : "ok", n, bad);
    } else if (strcmp(mode, "missing") == 0) {
        static const char *names[] = {"nosuchfile", "backdrop/nosuch", "nosuchdir/title", "", "backdrop/",
                                      "/backdrop/title", "backdrop//title", "BACKDROP/TITLE"};
        for (i = 0; i < (int)(sizeof(names) / sizeof(names[0])); i++) {
            char name[64];
            long s;

            strcpy(name, names[i]);
            s = glue_size_simple(0, name);
            printf("RESULT lookup-missing \"%s\" ok size %ld type %ld\n", names[i], s, glue_entry_type(0, name));
        }
    } else if (strcmp(mode, "dir") == 0) {
        for (i = 0; i < nidx; i++) {
            char name[256];

            if (!idx[i].dir || idx[i].seg != 0) {
                continue;
            }
            strcpy(name, idx[i].path);
            printf("RESULT lookup-dir %s ok type %ld\n", name, glue_entry_type(0, name));
            fflush(stdout);
        }
    } else if (strcmp(mode, "longcomponent") == 0) {
        char name[400];

        /* 16 characters is the longest name a manifest entry holds; 23 still fits the 0x18-byte component
         * buffer, 30 does not */
        memset(name, 'a', 23);
        strcpy(name + 23, "/title");
        printf("RESULT lookup-long component23 ok type %ld\n", glue_entry_type(0, name));
        memset(name, 'a', 30);
        strcpy(name + 30, "/title");
        printf("RESULT lookup-long component30 ok type %ld\n", glue_entry_type(0, name));
    } else if (strcmp(mode, "longpath") == 0) {
        char name[400];

        memset(name, 0, sizeof(name));
        for (i = 0; i < 300; i += 10) {
            memcpy(name + i, "abcdefghi/", 10);
        }
        name[299] = 0;
        printf("RESULT lookup-long path300 ok type %ld\n", glue_entry_type(0, name));
    } else {
        fprintf(stderr, "unknown mode %s\n", mode);
        return 2;
    }
    return 0;
}
