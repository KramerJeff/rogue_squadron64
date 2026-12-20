#include "PR/ultratypes.h"
#include <stdio.h>
#include <string.h>

#include "../src/rom_symbols.h"

const Rs64RomSymbol rs64_rom_symbols[1];
const unsigned int rs64_rom_symbol_count = 0;

int main(void) {
    static const u8 rom[] = {'h', 'i', '!', 0, 0x12, 0x34, 0x3F, 0x80, 0x00, 0x00,
                             0x3F, 0xF0, 0, 0, 0, 0, 0, 0};
    u8 text[4];
    u16 half;
    f32 one;
    f64 one_d;
    Rs64RomSymbol table[4];
    table[0].dst = text;
    table[0].offset = 0;
    table[0].size = 4;
    table[0].width = 1;
    table[1].dst = &half;
    table[1].offset = 4;
    table[1].size = 2;
    table[1].width = 2;
    table[2].dst = &one;
    table[2].offset = 6;
    table[2].size = 4;
    table[2].width = 4;
    table[3].dst = &one_d;
    table[3].offset = 10;
    table[3].size = 8;
    table[3].width = 8;
    if (rs64_rom_symbols_copy(table, 4, rom, sizeof(rom)) != 0) {
        fprintf(stderr, "copy failed\n");
        return 1;
    }
    if (strcmp((char *)text, "hi!") != 0 || half != 0x1234 || one != 1.0f || one_d != 1.0) {
        fprintf(stderr, "values wrong\n");
        return 1;
    }
    table[0].offset = sizeof(rom) - 2;
    return rs64_rom_symbols_copy(table, 1, rom, sizeof(rom)) == -1 ? 0 : 1;
}
