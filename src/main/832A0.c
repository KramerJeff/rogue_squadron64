#include "common.h"

#include "main/832A0.h"

INCLUDE_ASM("asm/nonmatchings/main/832A0", findModelAnimKeyframeByPhase);

struct UnkModelAnimSlot {
    s32 unk00;
    s32 unk04;
    s32 unk08;
    u8 pad0C[4];
    u8 unk10;
    u8 pad11[3];
};

extern struct UnkModelAnimSlot gActiveModelAnimSlots[];

s32 resetModelAnimSlotTable(void) {
    u16 i;

    for (i = 0; i < 32; i++) {
        gActiveModelAnimSlots[i].unk00 = 0;
        gActiveModelAnimSlots[i].unk04 = 0;
        gActiveModelAnimSlots[i].unk08 = 0;
        gActiveModelAnimSlots[i].unk10 = 0;
    }
    return 1;
}

INCLUDE_ASM("asm/nonmatchings/main/832A0", allocateModelAnimSlot);

struct UnkAnimHandleNode {
    struct UnkAnimHandleNode *unk00;
    u8 pad04[8];
    struct UnkAnimHandleNode *unk0C;
    u8 pad10[0xC];
    u8 unk1C[4];
};

extern u8 **D_main_bss_8013AC10;

void appendAnimHandleAndDescendantsToBuffer(struct UnkAnimHandleNode *arg0) {
    *D_main_bss_8013AC10++ = arg0->unk1C;
    if (arg0->unk0C != NULL) {
        appendAnimHandleAndDescendantsToBuffer(arg0->unk0C);
    }
    if (arg0->unk00 != NULL) {
        appendAnimHandleAndDescendantsToBuffer(arg0->unk00);
    }
}

INCLUDE_ASM("asm/nonmatchings/main/832A0", flattenAnimTreeAndAllocateSlot);

INCLUDE_ASM("asm/nonmatchings/main/832A0", model_animation_offset_convert);

INCLUDE_ASM("asm/nonmatchings/main/832A0", releaseModelAnimSlot);

INCLUDE_ASM("asm/nonmatchings/main/832A0", markModelAnimChannelEntryActive);

INCLUDE_ASM("asm/nonmatchings/main/832A0", clearModelAnimChannelEntry);

INCLUDE_ASM("asm/nonmatchings/main/832A0", seekModelAnimChannelToTime);

INCLUDE_ASM("asm/nonmatchings/main/832A0", seekAllModelAnimChannelsInSlotToTime);

INCLUDE_ASM("asm/nonmatchings/main/832A0", setModelAnimChannelEntryDuration);

INCLUDE_ASM("asm/nonmatchings/main/832A0", getModelAnimChannelEntryDuration);

INCLUDE_ASM("asm/nonmatchings/main/832A0", setModelAnimSlotCycleDuration);

INCLUDE_ASM("asm/nonmatchings/main/832A0", sampleModelAnimKeyframeVec3);

INCLUDE_ASM("asm/nonmatchings/main/832A0", parseModelAnimType2Entry);

INCLUDE_ASM("asm/nonmatchings/main/832A0", fake_func_80083C28);
