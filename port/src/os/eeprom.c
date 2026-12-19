#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include "os_internal.h"
#include <PR/os_eeprom.h>

#define EEPROM_BYTES 512

static u8 store[EEPROM_BYTES];
static char save_path[1024];
int (*rs64_eeprom_rename)(const char *from, const char *to) = rename;

void rs64_eeprom_set_path(const char *path) {
    FILE *f;
    snprintf(save_path, sizeof(save_path), "%s", path);
    f = fopen(save_path, "rb");
    if (f != NULL) {
        if (fread(store, 1, EEPROM_BYTES, f) != EEPROM_BYTES) {
            memset(store, 0, EEPROM_BYTES);
        }
        fclose(f);
    }
}

s32 osEepromProbe(OSMesgQueue *mq) {
    return EEPROM_TYPE_4K;
}

static int in_range(u8 address, int nbytes) {
    return nbytes >= 0 && (int)address * 8 + nbytes <= EEPROM_BYTES;
}

s32 osEepromLongRead(OSMesgQueue *mq, u8 address, u8 *buffer, int nbytes) {
    if (!in_range(address, nbytes)) {
        return -1;
    }
    memcpy(buffer, store + address * 8, (size_t)nbytes);
    return 0;
}

static void save(void) {
    char tmp[sizeof(save_path) + 4];
    FILE *f;
    int ok;
    snprintf(tmp, sizeof(tmp), "%s.tmp", save_path);
    f = fopen(tmp, "wb");
    if (f == NULL) {
        return;
    }
    ok = fwrite(store, 1, EEPROM_BYTES, f) == EEPROM_BYTES;
    ok = fflush(f) == 0 && ok;
    ok = fsync(fileno(f)) == 0 && ok;
    ok = fclose(f) == 0 && ok;
    if (!ok || rs64_eeprom_rename(tmp, save_path) != 0) {
        unlink(tmp);
    }
}

s32 osEepromLongWrite(OSMesgQueue *mq, u8 address, u8 *buffer, int nbytes) {
    if (!in_range(address, nbytes)) {
        return -1;
    }
    memcpy(store + address * 8, buffer, (size_t)nbytes);
    if (save_path[0] != '\0') {
        save();
    }
    return 0;
}
