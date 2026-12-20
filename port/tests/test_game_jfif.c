#include "menu_overlay/jfif_handling.c"

#include <stdio.h>

static int failures;
static s32 zero_tab[256];
static u8 identity[512];
static u8 luma[64];
static u8 chroma[64];
static JfifState state;

static void check(int ok, const char *what) {
    if (!ok) {
        fprintf(stderr, "FAIL %s\n", what);
        failures++;
    }
}

static void fill(void *p, u8 v, u32 n) {
    u32 i;
    for (i = 0; i < n; i++) {
        ((u8 *)p)[i] = v;
    }
}

static void setup(u32 mode, u16 flags) {
    int i;
    fill(&state, 0, sizeof(state));
    for (i = 0; i < 512; i++) {
        identity[i] = (u8)i;
    }
    fill(luma, 0, sizeof(luma));
    luma[0] = 1;
    luma[1] = 2;
    fill(chroma, 128, sizeof(chroma));
    state.mode = mode;
    state.flags = flags;
    state.width = 2;
    state.height = 1;
    state.tileWidth = 2;
    state.tileHeight = 1;
    state.srcTileWidth = 2;
    state.srcTileHeight = 1;
    state.rowsDecoded = 1;
    state.maxH = 1;
    state.maxV = 1;
    state.ncomps = 3;
    state.rangeLimit = identity;
    state.rangeLimit5 = identity;
    state.crRTab = zero_tab;
    state.cbBTab = zero_tab;
    state.crGTab = zero_tab;
    state.cbGTab = zero_tab;
    for (i = 0; i < 3; i++) {
        state.comp[i].h = 1;
        state.comp[i].v = 1;
        state.comp[i].width = 2;
        state.comp[i].buf = i == 0 ? luma : chroma;
    }
}

static void rgba5551_tile_in_n64_order(void) {
    u8 out[4];
    setup(2, 8);
    check(jfifReadTile(&state, out) == 1, "rgba5551_tile_in_n64_order: reads a tile");
    check(out[0] == 0x04 && out[1] == 0x21, "rgba5551_tile_in_n64_order: first pixel is 04 21");
    check(out[2] == 0x08 && out[3] == 0x42, "rgba5551_tile_in_n64_order: second pixel is 08 42");
}

static void rgb_bytes_unchanged(void) {
    u8 out[6];
    setup(3, 0);
    check(jfifReadTile(&state, out) == 1, "rgb_bytes_unchanged: reads a tile");
    check(out[0] == 1 && out[1] == 1 && out[2] == 1 && out[3] == 2 && out[4] == 2 && out[5] == 2,
          "rgb_bytes_unchanged: bytes stay in order");
}

int main(void) {
    rgba5551_tile_in_n64_order();
    rgb_bytes_unchanged();
    if (failures == 0) {
        printf("test_game_jfif: ok\n");
    }
    return failures != 0;
}
