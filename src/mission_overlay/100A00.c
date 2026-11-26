#include "common.h"

#include "mission_overlay/100A00.h"

INCLUDE_ASM("asm/nonmatchings/mission_overlay/100A00", resolveCraftAnimationNodeHandles);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/100A00", applyCraftAnimationKeyframePose);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/100A00", despawnCraftAnimationSlotNpcs);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/100A00", despawnCraftAnimationSlotNpcsAndMarkStopping);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/100A00", allocateCraftAnimationStateForSlot);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/100A00", tickCraftAnimationSlot);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/100A00", freePlayerAuxBuffersIfActive);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/100A00", resetCraftAnimationStateForSlot);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/100A00", setCraftAnimationSlotParams);

struct UnkCraftAnimationSlot {
    u8 unk00[0x12];
    u8 unk12;
    u8 unk13;
    f32 unk14;
};

extern struct UnkCraftAnimationSlot D_mission_overlay_8010CF20[];

u8 getCraftAnimationSlotFlag(u8 arg0) {
    return D_mission_overlay_8010CF20[arg0].unk13;
}

f32 getCraftAnimationSlotValue(u8 arg0) {
    return D_mission_overlay_8010CF20[arg0].unk14;
}

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/100A00", D_mission_overlay_800A9548);
