#include "main/grid_cell_cache.c"

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>

#include "main/level_config.h"
#include "game_config.h"
#include "main/npc_slots.h"

static int failures;

static void check(int ok, const char *what) {
    if (!ok) {
        fprintf(stderr, "FAIL %s\n", what);
        failures++;
    }
}

void *rs_malloc(u32 size, u16 flags) {
    return calloc(1, size + 16);
}

struct game_config gBootConfig;

u16 getScreenWidth(void);
u16 getScreenHeight(void);

static void normal_block_stack_starts_full(void) {
    allocAndInitGridCellArray(50);
    check(gGridNormalBlockCount == 100, "normal block count");
    check(gGridNormalBlockStackCount == 100, "normal block stack starts with every block");
}

static void texture_cache_tail_is_the_last_entry(void) {
    gTerrainTexCacheSize = 20;
    gTerrainTexCache = calloc(20, sizeof(struct TerrainTexCacheEntry));
    resetTerrainTextureCacheLists();
    check(gTerrainTexCache[4].prev == 19, "texture cache tail points at the last entry");
}

static void screen_size_is_the_video_mode_size(void) {
    gBootConfig.videoMode.width = 320;
    gBootConfig.videoMode.height = 240;
    check(getScreenWidth() == 320, "screen width");
    check(getScreenHeight() == 240, "screen height");
}

int main(void) {
    normal_block_stack_starts_full();
    texture_cache_tail_is_the_last_entry();
    screen_size_is_the_video_mode_size();
    if (failures != 0) {
        return 1;
    }
    printf("test_game_scene: ok\n");
    return 0;
}
