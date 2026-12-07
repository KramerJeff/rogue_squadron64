// Resets the player structs at mission start: identity craft matrix (gPlayers[i].inner.craftMatrix, aliased by
// gPlayerCraftMatrices), cleared flags, player 0 marked present, and a set of mission-state bytes cleared.
// Entry point: initPlayerStructs.
#include "common.h"

#include "main/player_struct_init.h"
#include "player.h"
#include "main/math_vec_trig.h"

extern u8 D_main_bss_80137CF4;
extern u8 D_main_bss_80138890;
extern u8 D_main_bss_80138925;
extern u8 D_main_bss_80138838;
extern u8 D_main_bss_80138839;
extern u8 D_main_bss_80138927;
extern u8 D_main_bss_80138924;

void initPlayerStructs(void) {
    s32 i;

    for (i = 0; i < 1; i++) {
        setMat34Identity((void *)((u8 *)&gPlayers[i] + 0x254));
        gPlayers[i].isPresent = 0;
        gPlayers[i].inner.unk294 = 0;
        gPlayers[i].inner.unk298 = 0;
    }
    gPlayers[0].isPresent = 1;
    D_main_bss_80137CF4 = 0;
    D_main_bss_80138890 = 0;
    D_main_bss_80138925 = 0;
    D_main_bss_80138838 = 0;
    D_main_bss_80138839 = 0;
    D_main_bss_80138927 = 0;
    D_main_bss_80138924 = 0;
}

INCLUDE_ASM("asm/nonmatchings/main/player_struct_init", fake_func_80055698);
