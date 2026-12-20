#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "os_internal.h"

static const u8 expected_sha1[20] = {0xed, 0x42, 0xee, 0xd1, 0xee, 0x2d, 0xb6, 0x46, 0xff, 0x7e,
                                     0xf9, 0x4b, 0xa8, 0xc5, 0x42, 0x1d, 0x16, 0x4a, 0x4f, 0x0d};

static const u8 *rom;
static size_t rom_len;

const u8 *rs64_rom_data(size_t *len) {
    *len = rom_len;
    return rom;
}

void rs64_rom_set_for_test(const u8 *data, size_t len) {
    rom = data;
    rom_len = len;
}

static int reject(char *err, size_t errlen, const char *msg, u8 *buf) {
    snprintf(err, errlen, "%s", msg);
    free(buf);
    return -1;
}

int rs64_rom_load(const char *path, char *err, size_t errlen) {
    FILE *f = fopen(path, "rb");
    u8 *buf;
    long size;
    u8 digest[20];
    if (f == NULL) {
        snprintf(err, errlen, "cannot open %s: %s", path, strerror(errno));
        return -1;
    }
    fseek(f, 0, SEEK_END);
    size = ftell(f);
    fseek(f, 0, SEEK_SET);
    buf = malloc(size > 0 ? (size_t)size : 1);
    if (buf == NULL || (size > 0 && fread(buf, 1, (size_t)size, f) != (size_t)size)) {
        fclose(f);
        return reject(err, errlen, "cannot read the ROM file", buf);
    }
    fclose(f);
    if (size == 0) {
        return reject(err, errlen, "the ROM file is empty", buf);
    }
    if (size >= 4 && buf[0] == 0x37 && buf[1] == 0x80 && buf[2] == 0x40 && buf[3] == 0x12) {
        return reject(err, errlen, "this is a byte-swapped .v64 dump; convert it to .z64", buf);
    }
    if (size >= 4 && buf[0] == 0x40 && buf[1] == 0x12 && buf[2] == 0x37 && buf[3] == 0x80) {
        return reject(err, errlen, "this is a little-endian .n64 dump; convert it to .z64", buf);
    }
    if (size < 4 || buf[0] != 0x80 || buf[1] != 0x37 || buf[2] != 0x12 || buf[3] != 0x40) {
        return reject(err, errlen, "this is not an N64 ROM in .z64 format", buf);
    }
    rs64_sha1(buf, (size_t)size, digest);
    if (memcmp(digest, expected_sha1, 20) != 0) {
        return reject(err, errlen, "this ROM is not Star Wars: Rogue Squadron (USA) 1.0", buf);
    }
    rom = buf;
    rom_len = (size_t)size;
    return 0;
}
