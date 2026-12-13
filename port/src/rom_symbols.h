#ifndef RS64_ROM_SYMBOLS_H
#define RS64_ROM_SYMBOLS_H

#include <stddef.h>

typedef struct {
    void *dst;
    unsigned int offset;
    unsigned int size;
    unsigned int width;
} Rs64RomSymbol;

extern const Rs64RomSymbol rs64_rom_symbols[];
extern const unsigned int rs64_rom_symbol_count;

int rs64_rom_symbols_copy(const Rs64RomSymbol *table, unsigned int count, const unsigned char *rom, size_t len);
int rs64_rom_symbols_load(void);

#endif
