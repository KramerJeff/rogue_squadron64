#include "common.h"

#include "mission_overlay/100A00.h"
#include "main/02420.h"

INCLUDE_ASM("asm/nonmatchings/mission_overlay/100A00", resolveCraftAnimationNodeHandles);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/100A00", applyCraftAnimationKeyframePose);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/100A00", despawnCraftAnimationSlotNpcs);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/100A00", despawnCraftAnimationSlotNpcsAndMarkStopping);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/100A00", allocateCraftAnimationStateForSlot);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/100A00", tickCraftAnimationSlot);

struct UnkCraftAnimationSlot {
    u8 unk00[4];
    u8 *unk04;
    void *unk08;
    void *unk0C;
    u8 unk10[2];
    u8 unk12;
    u8 unk13;
    f32 unk14;
};

extern struct UnkCraftAnimationSlot D_mission_overlay_8010CF20[];

void freePlayerAuxBuffersIfActive(u8 arg0) {
    struct UnkCraftAnimationSlot *base = D_mission_overlay_8010CF20;
    struct UnkCraftAnimationSlot *slot = &base[arg0];

    if (*slot->unk04 != 0) {
        despawnCraftAnimationSlotNpcs(arg0);
        rs_free(slot->unk08);
        rs_free(slot->unk0C);
    }
}

INCLUDE_ASM("asm/nonmatchings/mission_overlay/100A00", resetCraftAnimationStateForSlot);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/100A00", setCraftAnimationSlotParams);

u8 getCraftAnimationSlotFlag(u8 arg0) {
    return D_mission_overlay_8010CF20[arg0].unk13;
}

f32 getCraftAnimationSlotValue(u8 arg0) {
    return D_mission_overlay_8010CF20[arg0].unk14;
}

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/100A00", D_mission_overlay_800A9548);
