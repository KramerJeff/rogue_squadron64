#include "PR/ultratypes.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "../src/os/os_internal.h"

static int failures;

static void check(int ok, const char *what) {
    if (!ok) {
        fprintf(stderr, "FAIL %s\n", what);
        failures++;
    }
}

static void hex(const u8 *d, char *out) {
    int i;
    for (i = 0; i < 20; i++) {
        sprintf(out + i * 2, "%02x", d[i]);
    }
}

static void sha1_vectors(void) {
    u8 d[20];
    char h[41];
    char *big;
    rs64_sha1("abc", 3, d);
    hex(d, h);
    check(strcmp(h, "a9993e364706816aba3e25717850c26c9cd0d89d") == 0, "sha1 abc");
    big = malloc(1000000);
    memset(big, 'a', 1000000);
    rs64_sha1(big, 1000000, d);
    hex(d, h);
    check(strcmp(h, "34aa973cd4c4daa4f61eeb2bdbad27316534016f") == 0, "sha1 million a");
    free(big);
}

static void rom_case(const u8 *bytes, size_t len, const char *needle, const char *what) {
    const char *dir = getenv("TMPDIR") != NULL ? getenv("TMPDIR") : "/tmp";
    char path[512];
    char err[256] = "";
    int fd;
    int r;
    snprintf(path, sizeof(path), "%s/rs64_rom_XXXXXX", dir);
    fd = mkstemp(path);
    if (len) {
        if (write(fd, bytes, len) != (ssize_t)len) {
            check(0, "write");
        }
    }
    close(fd);
    r = rs64_rom_load(path, err, sizeof(err));
    unlink(path);
    check(r == -1, what);
    if (strstr(err, needle) == NULL) {
        fprintf(stderr, "FAIL %s: message '%s' lacks '%s'\n", what, err, needle);
        failures++;
    }
}

static void rom_rejections(void) {
    static const u8 v64[] = {0x37, 0x80, 0x40, 0x12, 0, 0, 0, 0};
    static const u8 n64[] = {0x40, 0x12, 0x37, 0x80, 0, 0, 0, 0};
    static const u8 z64[] = {0x80, 0x37, 0x12, 0x40, 0, 0, 0, 0};
    char err[256] = "";
    rom_case(v64, sizeof(v64), "byte-swapped", "v64 rejected");
    rom_case(n64, sizeof(n64), "little-endian", "n64 rejected");
    rom_case(NULL, 0, "empty", "empty rejected");
    rom_case(z64, sizeof(z64), "not Star Wars: Rogue Squadron (USA) 1.0", "wrong sha1 rejected");
    check(rs64_rom_load("/nonexistent/rom.z64", err, sizeof(err)) == -1 && err[0] != '\0', "missing file");
}

int main(void) {
    sha1_vectors();
    rom_rejections();
    return failures != 0;
}
