// Pooled object allocator for mission objects (scripted actors, turrets, wingmen...): 0x6C0-byte PoolBlocks of four
// 0x1AC-byte PoolSlots, kept on two lists (gObjectPoolOpenBlocks, gObjectPoolFullBlocks). A pooled object is one or
// more consecutive slots; its payload starts at +0x1AC. Entry points: createAndInitObject (alloc + common init for an
// NPC), unlinkAndFreeChildNpcNode (free), resetObjectContextPool / freeAllObjectContextPoolNodes (per level),
// clearPendingAndDestroyChildNpc and destroyObjectOwnedNpcSlot (NPC destroy helpers).
#include "common.h"
#include "PR/ultratypes.h"
#include "main/npc_slots.h"
#include "mission_overlay/npc_ground_transport.h"
#include "mission_overlay/npc_at_pt.h"
#include "main/textured_effect_npcs.h"

#include "mission_overlay/object_context_pool.h"
#include "mission_overlay/npc_actor_helpers.h"

void *rs_malloc(u32, u16);
void rs_free(void *);


struct PoolBlock {
    u8 free;
    u8 slotFree[4];
    u8 pad5[3];
    struct PoolBlock *prev;
    struct PoolBlock *next;
};

struct PoolSlot {
    struct PoolBlock *block;
    u8 count;
    u8 index;
    u8 pad6[0x1AC - 6];
};

extern struct PoolBlock *gObjectPoolOpenBlocks; /* blocks with free slots */
extern struct PoolBlock *gObjectPoolFullBlocks; /* completely used blocks */

struct PoolSlot *allocObjectPoolNode(u32 size) {
    struct PoolBlock *blk;
    struct PoolBlock *last;
    struct PoolSlot *slot;
    s32 i;
    s32 j;
    s32 n;
    s32 end;
    s32 freeCount;
    s32 k;
    u8 one;
    u8 *p;

    if (gObjectPoolOpenBlocks == NULL) {
        gObjectPoolOpenBlocks = rs_malloc(0x6C0, 1);
        if (gObjectPoolOpenBlocks == NULL) {
            return NULL;
        }
        gObjectPoolOpenBlocks->prev = NULL;
        gObjectPoolOpenBlocks->next = NULL;
        gObjectPoolOpenBlocks->free = 4;
        for (n = 0; n < 4; n++) {
            gObjectPoolOpenBlocks->slotFree[n] = 1;
        }
    }
    n = (size + 0x1AB) / 0x1AC;
    blk = gObjectPoolOpenBlocks;
    last = NULL;
    while (blk != NULL) {
        if (blk->free < n) {
            last = blk;
        } else {
            // original game bug, kept to match: i < 4 - n skips the last start slot, so slot 3 is never used and a
            // block never fills (gObjectPoolFullBlocks stays empty)
            for (i = 0; i < 4 - n; i++) {
                if (blk->slotFree[i] != 0) {

                    for (j = i, freeCount = 0; j < i + n; j++) {
                        if (blk->slotFree[j] == 1) {
                            freeCount++;
                        }
                    }
                    if (freeCount == n) {
                        goto found;
                    }
                }
            }
            last = blk;
        }
        blk = blk->next;
    }
    // original game bug, kept to match: this rs_malloc is not checked, so a full heap writes through NULL
    blk = rs_malloc(0x6C0, 1);
    blk->free = 4;
    one = 1; /* matching trick: a named constant makes the 1 load come before the loop counter setup */
    k = 3;
    p = (u8 *)blk + k;
    for (; k >= 0; k--) {
        p[1] = one;
        p--;
    }
    blk->next = NULL;
    blk->prev = last;
    last->next = blk;
    i = 0;
found:
    end = i + n;
    for (j = i; j < end; j++) {
        blk->slotFree[j] = 0;
    }
    blk->free -= n;
    if (blk->free == 0) {
        if (blk->prev != NULL) {
            blk->prev->next = blk->next;
        }
        if (blk->next != NULL) {
            blk->next->prev = blk->prev;
        }
        if (blk == gObjectPoolOpenBlocks) {
            gObjectPoolOpenBlocks = blk->next;
        }
        blk->prev = NULL;
        if (gObjectPoolFullBlocks != NULL) {
            blk->next = gObjectPoolFullBlocks;
            gObjectPoolFullBlocks->prev = blk;
        } else {
            blk->next = NULL;
        }
        gObjectPoolFullBlocks = blk;
    }
    slot = &((struct PoolSlot *)((u8 *)blk + 0x10))[i];
    slot->block = blk;
    slot->count = n;
    slot->index = i;
    return slot;
}

void unlinkAndFreeChildNpcNode(struct PoolSlot *slot) {
    struct PoolBlock *blk = slot->block;
    s32 i;
    u8 wasFull;
    struct PoolBlock **list;

    if (blk->free + slot->count == 4) {
        if (blk->free == 0) {
            list = &gObjectPoolFullBlocks;
        } else {
            list = &gObjectPoolOpenBlocks;
        }
        if (blk->prev != NULL) {
            blk->prev->next = blk->next;
        }
        if (blk->next != NULL) {
            blk->next->prev = blk->prev;
        }
        if (blk == *list) {
            *list = blk->next;
        }
        rs_free(blk);
    } else {
        wasFull = (blk->free == 0);
        for (i = 0; i < slot->count; i++) {
            blk->slotFree[slot->index + i] = 1;
        }
        blk->free += slot->count;
        if (wasFull == 1) {
            if (blk->prev != NULL) {
                blk->prev->next = blk->next;
            }
            if (blk->next != NULL) {
                blk->next->prev = blk->prev;
            }
            if (blk == gObjectPoolFullBlocks) {
                gObjectPoolFullBlocks = blk->next;
            }
            blk->prev = NULL;
            if (gObjectPoolOpenBlocks != NULL) {
                blk->next = gObjectPoolOpenBlocks;
                gObjectPoolOpenBlocks->prev = blk;
                gObjectPoolOpenBlocks = blk;
            } else {
                gObjectPoolOpenBlocks = blk;
                blk->next = NULL;
            }
        }
    }
}

void resetObjectContextPool(void) {
    gObjectPoolOpenBlocks = 0;
    gObjectPoolFullBlocks = 0;
    gObjectPoolOpenBlocks = 0;
    resetGroundTransportSpeechTimer();
    resetAtPtHitSpeechCooldown();
    resetVacuumTextureAnimsRegistered();
}


void freeAllObjectContextPoolNodes(void) {
    struct PoolBlock *node;

    while (gObjectPoolOpenBlocks != 0) {
        node = gObjectPoolOpenBlocks;
        gObjectPoolOpenBlocks = node->next;
        rs_free(node);
    }
    while (gObjectPoolFullBlocks != 0) {
        node = gObjectPoolFullBlocks;
        gObjectPoolFullBlocks = node->next;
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
    u16 npcSlot;
    s16 unk19A;
    s32 unk19C;
    s32 unk1A0;
    u8 finished;
    u8 unk1A5;
    u8 unk1A6;
    u8 hasSpawnData;
    void *payload;
    u8 data[1]; /* 0x1AC */
};

struct UnkObjectSpawnData {
    u8 pad00[0x10];
    s32 unk10;
    s32 unk14;
};


s32 createAndInitObject(struct UnkPooledObject **out, s32 extra, struct D_80130BB8_type *npc,
                        void (*init)(struct D_80130BB8_type *, void *, struct UnkObjectSpawnData *),
                        struct UnkObjectSpawnData *spawn) {
    struct UnkPooledObject *obj = allocObjectPoolNode(extra + 0x1AC);

    if (obj != NULL) {
        *out = obj;
        obj->npcSlot = npc->slot;
        obj->finished = 0;
        obj->unk1A6 = 0;
        obj->unk1A5 = 0;
        obj->unk19A = 3;
        if (spawn == NULL) {
            obj->hasSpawnData = 0;
        } else {
            obj->hasSpawnData = 1;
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
        npc->object = (u32)obj;
        obj->payload = obj->data;
        if (init != NULL) {
            init(npc, obj->data, spawn);
        }
        return 1;
    }
    return 0;
}


s32 clearPendingAndDestroyChildNpc(void **nodePtr) {
    clearPendingChildNpc(*nodePtr);
    unlinkAndFreeChildNpcNode(*nodePtr);
    return 1;
}

struct UnkOwnedNpcObject {
    u8 pad000[0x198];
    u16 npcSlot;
    u8 pad19A[0xA];
    u8 finished;
};

void destroyObjectOwnedNpcSlot(struct UnkOwnedNpcObject *obj) {
    if (obj->finished != 0) {
        destroyNpcSlotByIndex(obj->npcSlot);
    }
}

INCLUDE_ASM("asm/nonmatchings/mission_overlay/object_context_pool", fake_func_800EC6EC);
