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

typedef struct { u8 pad[0xF4]; f32 unkF4; f32 unkF8; } CraftAnimCamera;
extern CraftAnimCamera D_mission_overlay_8010CF38;
void resetCraftAnimationStateForSlot(u8 index) {
    u8 *obj;

    despawnCraftAnimationSlotNpcs(index);
    obj = *(u8 **)D_mission_overlay_8010CF20[index].unk00;
    D_mission_overlay_8010CF20[index].unk10[0] = 0;
    D_mission_overlay_8010CF20[index].unk10[1] = 0;
    D_mission_overlay_8010CF20[index].unk12 = 0;
    D_mission_overlay_8010CF20[index].unk13 = 0;
    D_mission_overlay_8010CF38.unkF4 = *(f32 *)(obj + 0xE8);
    D_mission_overlay_8010CF38.unkF8 = 1.0f;
}

// leftover linker padding after this file's 1.0f literal
const u32 D_mission_overlay_800A954C = 0xB8480003;

void setCraftAnimationSlotParams(u8 slot, u8 flag, f32 value) {
    D_mission_overlay_8010CF20[slot].unk12 = flag;
    D_mission_overlay_8010CF20[slot].unk14 = value;
}

u8 getCraftAnimationSlotFlag(u8 arg0) {
    return D_mission_overlay_8010CF20[arg0].unk13;
}

f32 getCraftAnimationSlotValue(u8 arg0) {
    return D_mission_overlay_8010CF20[arg0].unk14;
}

