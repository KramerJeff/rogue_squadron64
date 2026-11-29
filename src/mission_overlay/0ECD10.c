#include "common.h"
#include "PR/ultratypes.h"
#include "main/3F160.h"
#include "mission_overlay/0DDED0.h"
#include "mission_overlay/0EA6E0.h"
#include "main/7CEA0.h"

#include "mission_overlay/0ECD10.h"
#include "mission_overlay/0F09E0.h"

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

struct UnkPooledObject {
    u8 pad000[0x110];
    s16 unk110;
    u8 unk112;
    u8 pad113[0x15];
    s32 unk128;
    u8 unk12C;
    u8 unk12D;
    u8 pad12E[2];
    s16 unk130;
    u8 pad132[2];
    u8 unk134;
    u8 unk135;
    u8 pad136[0x1A];
    s32 unk150;
    u8 pad154[0x28];
    s32 unk17C;
    u8 pad180[0x18];
    u16 unk198;
    s16 unk19A;
    s32 unk19C;
    s32 unk1A0;
    u8 unk1A4;
    u8 unk1A5;
    u8 unk1A6;
    u8 unk1A7;
    void *unk1A8;
    u8 data[1]; /* 0x1AC */
};

struct UnkObjectSpawnData {
    u8 pad00[0x10];
    s32 unk10;
    s32 unk14;
};

void *allocObjectPoolNode(s32);

s32 createAndInitObject(struct UnkPooledObject **out, s32 extra, struct D_80130BB8_type *npc,
                        void (*init)(struct D_80130BB8_type *, void *, struct UnkObjectSpawnData *),
                        struct UnkObjectSpawnData *spawn) {
    struct UnkPooledObject *obj = allocObjectPoolNode(extra + 0x1AC);

    if (obj != NULL) {
        *out = obj;
        obj->unk198 = npc->unk16;
        obj->unk1A4 = 0;
        obj->unk1A6 = 0;
        obj->unk1A5 = 0;
        obj->unk19A = 3;
        if (spawn == NULL) {
            obj->unk1A7 = 0;
        } else {
            obj->unk1A7 = 1;
            obj->unk19C = spawn->unk14;
            obj->unk1A0 = spawn->unk10;
        }
        obj->unk112 = 0;
        obj->unk110 = 0;
        obj->unk134 = 0;
        obj->unk135 = 0;
        obj->unk128 = 0;
        obj->unk12C = 6;
        obj->unk12D = 6;
        obj->unk130 = allocateNpcSlot(npc);
        obj->unk150 = 0;
        obj->unk17C = 0;
        npc->unk10 = (u32)obj;
        obj->unk1A8 = obj->data;
        if (init != NULL) {
            init(npc, obj->data, spawn);
        }
        return 1;
    }
    return 0;
}

void unlinkAndFreeChildNpcNode(void *);

s32 clearPendingAndDestroyChildNpc(void **arg0) {
    clearPendingChildNpc(*arg0);
    unlinkAndFreeChildNpcNode(*arg0);
    return 1;
}

struct UnkOwnedNpcObject {
    u8 pad000[0x198];
    u16 unk198;
    u8 pad19A[0xA];
    u8 unk1A4;
};

void destroyObjectOwnedNpcSlot(struct UnkOwnedNpcObject *arg0) {
    if (arg0->unk1A4 != 0) {
        destroyNpcSlotByIndex(arg0->unk198);
    }
}

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0ECD10", fake_func_800EC6EC);
