#include "common.h"
#include "PR/ultratypes.h"
#include "mission_overlay/0DDED0.h"
#include "mission_overlay/0EA6E0.h"
#include "main/7CEA0.h"

#include "mission_overlay/0ECD10.h"

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0ECD10", allocObjectPoolNode);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0ECD10", unlinkAndFreeChildNpcNode);

extern s32 D_mission_overlay_8010C0D0;
extern s32 D_mission_overlay_8010C0D4;

void resetObjectContextPool(void) {
    D_mission_overlay_8010C0D0 = 0;
    D_mission_overlay_8010C0D4 = 0;
    D_mission_overlay_8010C0D0 = 0;
    resetCraftSubsystemGlobal();
    resetObjectPoolListHead();
    clearObjectPoolStateFlag();
}

struct UnkObjectContextNode {
    u8 pad0[0xC];
    struct UnkObjectContextNode *next;
};

void rs_free(void *);

void freeAllObjectContextPoolNodes(void) {
    struct UnkObjectContextNode *node;

    while (D_mission_overlay_8010C0D0 != 0) {
        node = (struct UnkObjectContextNode *)D_mission_overlay_8010C0D0;
        D_mission_overlay_8010C0D0 = (s32)node->next;
        rs_free(node);
    }
    while (D_mission_overlay_8010C0D4 != 0) {
        node = (struct UnkObjectContextNode *)D_mission_overlay_8010C0D4;
        D_mission_overlay_8010C0D4 = (s32)node->next;
        rs_free(node);
    }
}

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0ECD10", createAndInitObject);

void clearPendingChildNpc(void *);
void unlinkAndFreeChildNpcNode(void *);

s32 clearPendingAndDestroyChildNpc(void **arg0) {
    clearPendingChildNpc(*arg0);
    unlinkAndFreeChildNpcNode(*arg0);
    return 1;
}

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0ECD10", destroyObjectOwnedNpcSlot);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0ECD10", fake_func_800EC6EC);
