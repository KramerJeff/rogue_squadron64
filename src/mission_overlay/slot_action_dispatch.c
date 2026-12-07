#include "common.h"
#include "PR/ultratypes.h"
#include "main/npc_slots.h"

struct UnkSlotAction5Event {
    u16 unk0;
    u8 pad2[2];
    s16 unk4;
    u16 unk6;
    s32 unk8;
    u8 padC[4];
};

struct UnkSlotAction5Source {
    u8 pad0[2];
    u16 unk2;
    s32 unk4;
    u16 *unk8;
};

s32 dispatchSlotAction5IfActive(void *arg0, struct UnkSlotAction5Source *arg1) {
    struct UnkSlotAction5Event event;
    u16 *src;

    if (arg1->unk4 != 1) {
        return 0;
    }
    src = arg1->unk8;
    event.unk0 = 0xFFFF;
    event.unk4 = 7;
    event.unk6 = src[0];
    event.unk8 = 0;
    slotDispatcherIter(arg1->unk2, 5, (UNIDENTIFIED_TYPE *)&event);
    return 1;
}

INCLUDE_ASM("asm/nonmatchings/mission_overlay/slot_action_dispatch", fake_func_800EFDDC);
