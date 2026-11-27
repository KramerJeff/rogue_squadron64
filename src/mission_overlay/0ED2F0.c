#include "common.h"
#include "PR/ultratypes.h"
#include "main/3F160.h"

#include "mission_overlay/0ED2F0.h"

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0ED2F0", tickCraftMountedAnimationEffect);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0ED2F0", craftMountedAnimationNpcHandler);

extern u16 D_main_bss_8013959C;

void dispatchSlotActionTwelveByGlobalId(void) {
    slotDispatcherIter(D_main_bss_8013959C, 12, NULL);
}

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0ED2F0", fake_func_800ECE04);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0ED2F0", D_mission_overlay_800A8920);
