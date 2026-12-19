#include "PR/ultratypes.h"
#include <PR/os_eeprom.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "../src/os/os_internal.h"

#define BYTES 512

static char dir[256];
static char path[512];
static char tmp[520];
static int hook_saw_new;
static int failures;

static void check(int ok, const char *what) {
    if (!ok) {
        fprintf(stderr, "FAIL %s\n", what);
        failures++;
    }
}

static int file_is(const char *p, u8 first, u8 rest) {
    u8 data[BYTES + 1];
    size_t n;
    int i;
    FILE *f = fopen(p, "rb");
    if (f == NULL) {
        return 0;
    }
    n = fread(data, 1, sizeof(data), f);
    fclose(f);
    if (n != BYTES) {
        return 0;
    }
    for (i = 0; i < BYTES; i++) {
        if (data[i] != (i < 8 ? first : rest)) {
            return 0;
        }
    }
    return 1;
}

static void write_old_save(void) {
    u8 data[BYTES];
    FILE *f = fopen(path, "wb");
    memset(data, 0xAA, sizeof(data));
    fwrite(data, 1, sizeof(data), f);
    fclose(f);
}

static int crash_before_rename(const char *from, const char *to) {
    hook_saw_new = strcmp(from, tmp) == 0 && strcmp(to, path) == 0 && file_is(from, 0x55, 0xAA);
    return -1;
}

static void test_eeprom_write_is_atomic(void) {
    u8 block[8];
    u8 back[8];
    write_old_save();
    rs64_eeprom_set_path(path);
    memset(block, 0x55, sizeof(block));
    rs64_eeprom_rename = crash_before_rename;
    check(osEepromLongWrite(NULL, 0, block, 8) == 0, "write reports success");
    check(hook_saw_new, "the new save went to <path>.tmp before the rename");
    check(file_is(path, 0xAA, 0xAA), "the old save is intact after a crash before the rename");
    rs64_eeprom_rename = rename;
    rs64_eeprom_set_path(path);
    osEepromLongRead(NULL, 0, back, 8);
    check(back[0] == 0xAA && back[7] == 0xAA, "the old save reads back after a crash before the rename");
    check(osEepromLongWrite(NULL, 0, block, 8) == 0, "second write reports success");
    check(file_is(path, 0x55, 0xAA), "the new save is in place after the rename");
    check(access(tmp, F_OK) != 0, "no temporary file is left behind");
}

static void test_unwritable_temp_keeps_old_save(void) {
    u8 block[8];
    unlink(tmp);
    write_old_save();
    rs64_eeprom_set_path(path);
    mkdir(tmp, 0700);
    memset(block, 0x55, sizeof(block));
    osEepromLongWrite(NULL, 0, block, 8);
    check(file_is(path, 0xAA, 0xAA), "the old save is intact when the temporary file cannot be written");
    rmdir(tmp);
}

int main(void) {
    snprintf(dir, sizeof(dir), "/tmp/rs64_eeprom_atomic_XXXXXX");
    if (mkdtemp(dir) == NULL) {
        return 1;
    }
    snprintf(path, sizeof(path), "%s/eeprom.bin", dir);
    snprintf(tmp, sizeof(tmp), "%s.tmp", path);
    test_eeprom_write_is_atomic();
    test_unwritable_temp_keeps_old_save();
    unlink(tmp);
    unlink(path);
    rmdir(dir);
    if (failures == 0) {
        printf("test_eeprom_atomic: ok\n");
    }
    return failures != 0;
}
