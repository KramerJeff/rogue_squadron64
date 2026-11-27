#include "common.h"
#include "PR/ultratypes.h"

INCLUDE_ASM("asm/nonmatchings/menu_overlay/132FA0", tickMultiPartVoiceLine);

INCLUDE_ASM("asm/nonmatchings/menu_overlay/132FA0", mallocVoiceLineStruct);

void setVoiceLineLoopFlag(u8 *arg0) {
    arg0[0x1E] = 1;
}

INCLUDE_ASM("asm/nonmatchings/menu_overlay/132FA0", fake_func_800CC038);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/132FA0", D_menu_overlay_800A7BD4);
