#include <stdio.h>

#include "os/os_internal.h"
#include "rom_symbols.h"

int rs64_rom_symbols_copy(const Rs64RomSymbol *table, unsigned int count, const unsigned char *rom, size_t len) {
    unsigned int i, j, k;
    for (i = 0; i < count; i++) {
        const Rs64RomSymbol *s = &table[i];
        unsigned char *dst = s->dst;
        if ((size_t)s->offset + s->size > len || s->width == 0 || s->size % s->width != 0) {
            fprintf(stderr, "rs64: bad ROM symbol at offset 0x%X\n", s->offset);
            return -1;
        }
        for (j = 0; j < s->size; j += s->width) {
            for (k = 0; k < s->width; k++) {
                dst[j + k] = rom[s->offset + j + s->width - 1 - k];
            }
        }
    }
    return 0;
}

int rs64_rom_symbols_load(void) {
    size_t len;
    const u8 *rom = rs64_rom_data(&len);
    return rs64_rom_symbols_copy(rs64_rom_symbols, rs64_rom_symbol_count, rom, len);
}
