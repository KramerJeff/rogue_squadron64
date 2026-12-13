// Spawner NPC for a level DAT item: every interval it picks a name from the item's pipe-delimited list (in order
// or at random), looks that item up and spawns it with spawnDatStructureNpcByType, within the item's spawn limits
// and once the item's objective boolean/count gates are met. DatSpawnItem is the DAT record,
// DatSpawnCtx the NPC context. Entry point: datItemActorNpcHandler (the NPC message handler).
#include "common.h"

#include "PR/ultratypes.h"
#include "level_objectives.h"
#include "main/npc_slots.h"
#include "main/dat_file_loading.h"
#include "mission_overlay/npc_actor_helpers.h"
#include "main/dat_npc_setup.h"
#include "mission_overlay/slot_action_dispatch.h"
#include "common_types.h"
#include "hob.h"
#include "main/scene_slots.h"
#include "main/mesh_objects.h"
#include "main/npc_cues_emitters.h"
#include "main/random_effect_npcs.h"

typedef struct {
    u8 pad0[2];
    u8 type;
    u8 pad3[3];
    u16 npcSlot;
    u8 pad8[8];
    f32 x;
    f32 y;
    f32 z;
    u8 pad1C[0xC];
    s32 nameField;
    s32 spawned;
    s32 f30;
    s32 boolIdx;
    s32 countIdx;
    s32 countMin;
    u8 pad40[0x2C];
    s32 f6C;
    s32 maxSpawned;
    f32 interval;
    s32 namesOff;
    s32 randomName;
    s32 targetOff;
} DatSpawnItem;

typedef struct {
    DatSpawnItem *item;
    f32 pos[3];
    f32 f10;
    f32 f14;
    f32 f18;
    u8 pad1C[0xC];
    f32 f28;
    f32 f2C;
    f32 f30;
    f32 timer;
    s32 outOfRange;
} DatSpawnCtx;

typedef struct {
    char *name;
    DatSpawnItem *item;
    void *pos;
    void *target;
    s32 *f30;
    s32 *spawned;
} DatSpawnParams;

s32 datItemActorNpcHandler(struct NpcContext *npc, u16 action, void *arg) {
    char buf[0x100];
    DatSpawnParams params;
    DatSpawnCtx *ctx;
    DatSpawnItem *item;
    DatSpawnItem *found;
    f32 dt;
    char *names;

    ctx = (DatSpawnCtx *)npc->ctx;
    switch (action) {
    case 1:
        ctx->item = arg;
        ctx->pos[0] = ((DatSpawnItem *)arg)->x;
        ctx->pos[1] = ((DatSpawnItem *)arg)->y;
        ctx->pos[2] = ((DatSpawnItem *)arg)->z;
        ctx->f10 = ctx->f14 = ctx->f18 = 0.0f;
        ctx->f28 = ctx->f2C = ctx->f30 = 0.0f;
        npc->frame = (void *)ctx->pos;
        linkNpcIntoChain(gNpcCategoryHeads[10], npc);
        ctx->outOfRange = 0;
        ctx->timer = 0.0f;
        break;
    case 2:
        ctx->item->npcSlot = 0xFFFF;
        if (ctx->item->f30 < ctx->item->f6C || ctx->item->f6C <= 0) {
            insertDatItemIntoGrid(ctx->item, &ctx->item->x);
        }
        return 1;
    case 3:
        dt = *(f32 *)arg;
        if (ctx->item->boolIdx != 0 && gObjectiveBooleans[ctx->item->boolIdx - 1] == 0) {
            return 1;
        }
        if (ctx->item->countIdx != 0 && gObjectiveCounts[ctx->item->countIdx - 1] < ctx->item->countMin) {
            return 1;
        }
        if (ctx->item->f30 >= ctx->item->f6C && ctx->item->f6C > 0) {
        destroy:
            destroyNpcSlotByIndex(npc->slot);
            return 1;
        }
        item = ctx->item;
        if (item->spawned < item->maxSpawned && (item->spawned + item->f30 < item->f6C || item->f6C <= 0)) {
            if (ctx->timer <= 0.0f) {
                names = (char *)(item->namesOff + (s32)item);
                if (item->randomName != 0) {
                    copyRandomPipeDelimitedField(names, buf);
                } else {
                    ctx->item->nameField = copyPipeDelimitedField(names, item->nameField, buf);
                }
                found = getLevelDatItemByName(buf);
                /* the three identical case bodies are needed to match: merged labels compile to range checks */
                switch (found->type) {
                case 3:
                    params.item = found;
                    params.pos = &found->x;
                    break;
                case 6:
                    params.item = found;
                    params.pos = &found->x;
                    break;
                case 7:
                    params.item = found;
                    params.pos = &found->x;
                    break;
                default:
                    params.item = NULL;
                    break;
                }
                if (params.item != NULL && !isSphereVisibleInSceneView(params.pos, 2.0f)) {
                    params.name = buf;
                    params.target = getLevelDatItemByName((char *)(ctx->item->targetOff + (s32)ctx->item));
                    params.f30 = &ctx->item->f30;
                    params.spawned = &ctx->item->spawned;
                    ctx->item->spawned++;
                    spawnDatStructureNpcByType(&params);
                    ctx->timer = ctx->item->interval;
                }
            } else {
                ctx->timer = ctx->timer - dt;
            }
        }
        if (isNpcWithinActiveReferenceRange(ctx->pos)) {
            ctx->outOfRange = 0;
            break;
        }
        if (++ctx->outOfRange < 0x15) {
            break;
        }
        goto destroy;
    case 7:
        dispatchSlotAction5IfActive(npc, arg);
        break;
    default:
        break;
    }
    return 1;
}

INCLUDE_ASM("asm/nonmatchings/mission_overlay/npc_dat_item_actor", fake_func_800ED148);
