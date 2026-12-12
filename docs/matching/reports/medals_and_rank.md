# menu_overlay/medals_and_rank

## Data and bss

`menu_overlay/1346B0.data` (0x10) links right after this file's `.data`, the last in the menu overlay, so this file
owns it (`tools/data_owners.txt`: `asm/data/menu_overlay/1346B0.data.o 0x0 0x10 src/menu_overlay/medals_and_rank.c`).
Defined `char *gCreditsTextPtr = creditsString;` and the non-zero pad `u32 D_menu_overlay_800CD514[3]`. The yaml
line is now `.data` under this file's name. `creditsString` stays in `10EDA0.rodata`, declared `extern char
creditsString[]` in `include/menu_overlay/medals_and_rank.h`, with `extern char *gCreditsTextPtr`; menu_screens's
local `extern s32 gCreditsTextPtr` is gone and `allocCreditsState` casts it to `s32`. check_func: OBJECT MATCH.
