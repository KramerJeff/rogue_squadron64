#include "PR/ultratypes.h"
#include <stdio.h>
#include <string.h>

#include "rs64_native.h"

int main(void) {
    u8 words[8] = {0x12, 0x34, 0x56, 0x78, 0x9A, 0xBC, 0xDE, 0xF0};
    u8 halves[4] = {0x12, 0x34, 0x56, 0x78};
    u8 entry[0x20];
    u32 w[2];
    u16 h[2];
    memcpy(w, words, 8);
    rs64_swap32(w, 2);
    memcpy(h, halves, 4);
    rs64_swap16(h, 2);
    memset(entry, 0, sizeof(entry));
    entry[3] = 0x10;
    entry[0x0C] = 0x80;
    entry[0x0E] = 0x01;
    memcpy(entry + 0x10, "gamesave", 9);
    rs64_swap_manifest_entries(entry, 1);
    if (w[0] != 0x12345678 || w[1] != 0x9ABCDEF0 || h[0] != 0x1234 || h[1] != 0x5678) {
        fprintf(stderr, "word or half swap wrong\n");
        return 1;
    }
    if (*(u32 *)entry != 0x10 || entry[0x0C] != 0x80 || *(u16 *)(entry + 0x0E) != 0x100 ||
        strcmp((char *)entry + 0x10, "gamesave") != 0) {
        fprintf(stderr, "manifest entry swap wrong\n");
        return 1;
    }
    return 0;
}
