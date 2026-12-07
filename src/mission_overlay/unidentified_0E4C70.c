// Static-structure NPC handler: npcStaticStructureUpdate is the update function that dat_npc_setup.c spawns for
// DAT records 51/54/68/75/79. It builds the frame and HOB mesh (with glows) from the record, joins the collision
// list [14] and list 10 (6 for type 0x4F), frees itself 21 frames after leaving the active range, draws the mesh,
// and on a hit message (5) plays a sound and speech clip or, for type 0x4F, updates the objective counts.
// Local struct: StaticStructureNpc (mesh, frame pos/axes/vel, DAT record, cull radius, glow nodes at +0x40).
#include "common.h"
#include "main/streamed_voices_3d_audio.h"
#include "PR/ultratypes.h"
#include "main/npc_slots.h"
#include "main/dat_file_loading.h"
#include "main/bss_80139020.h"
#include "main/craft_npc_spawning.h"
#include "main/mesh_objects.h"
#include "main/explosion_effects.h"
#include "main/debris_npcs.h"
#include "main/speech_playback.h"
#include "main/dat_npc_setup.h"
#include "mission_overlay/unidentified_0E4C70.h"
#include "main/matrix_frame_math.h"

void setFrameFromEulerAngles(f32 (*)[3], f32, f32, f32);

typedef struct {
    u8 *mesh;
    f32 posX, posY;
    f32 posZ;
    u8 axes[0x18]; // frame rows 1-2 (fwd, up), written by setFrameFromEulerAngles
    f32 velX, velY, velZ;
    u8 *datRecord;
    f32 cullRadius;
    u8 outOfRangeFrames, speechPlayed, isObjectiveType, visible;
    u8 glows[1];
} StaticStructureNpc;

s32 npcStaticStructureUpdate(struct D_80130BB8_type *self, u16 action, void *arg) {
    u8 *data = arg;
    StaticStructureNpc *npc = (StaticStructureNpc *)self->ctx;
    u8 *framePtr;
    u32 chainHead;

    switch (action) {
    case 1:
        framePtr = (u8 *)npc + 4;
        self->frame = (void *)framePtr;
        setFrameFromEulerAngles((f32 (*)[3])framePtr, *(f32 *)(data + 0x1C), *(f32 *)(data + 0x20), *(f32 *)(data + 0x24));
        npc->posX = *(f32 *)(data + 0x10);
        npc->posY = *(f32 *)(data + 0x14);
        { /* matching artifact: these two locals fix the order of the load and the stores */
            f32 zf = 0.0f;
            f32 t = *(f32 *)(data + 0x18);
            npc->outOfRangeFrames = 0;
            npc->datRecord = data;
            npc->velZ = zf;
            npc->velY = zf;
            npc->velX = zf;
            npc->posZ = t;
        }
        {
            u8 *mesh = (u8 *)instantiateHobObjectByName(*(char **)(data + 0x5C));
            *(u8 **)npc = mesh;
            *(u16 *)(mesh + 8) |= 0x20;
        }
        buildMat34FromFrameScaled3((f32 (*)[3])(npc->mesh + 0x28), (f32 (*)[3])framePtr, (f32 *)(data + 0x28));
        self->mesh = (u32)npc->mesh;
        {
            f32 v;
            if (*(f32 *)(npc->datRecord + 0x2C) > *(f32 *)(npc->datRecord + 0x28)) {
                if (*(f32 *)(npc->datRecord + 0x30) < *(f32 *)(npc->datRecord + 0x2C)) {
                    *(u16 *)(npc->mesh + 8) |= 0x400;
                    v = *(f32 *)(npc->datRecord + 0x2C);
                } else {
                    *(u16 *)(npc->mesh + 8) |= 0x800;
                    v = *(f32 *)(npc->datRecord + 0x30);
                }
            } else if (*(f32 *)(npc->datRecord + 0x28) < *(f32 *)(npc->datRecord + 0x30)) {
                *(u16 *)(npc->mesh + 8) |= 0x800;
                v = *(f32 *)(npc->datRecord + 0x30);
            } else {
                v = *(f32 *)(npc->datRecord + 0x28);
            }
            npc->cullRadius = *(f32 *)(*(u8 **)npc->mesh + 0x44) * v;
        }
        linkNpcIntoChain(gNpcCategoryHeads[0xE], self);
        if (*(u16 *)data != 0x4F) {
            self->flags |= 0x100;
            npc->isObjectiveType = 0;
            if (*(s32 *)(data + 0x70) == 0) {
                linkNpcIntoChain(gNpcCategoryHeads[0x15], self);
            }
            chainHead = gNpcCategoryHeads[0xA];
        } else {
            npc->isObjectiveType = 1;
            if (*(s32 *)(data + 0x70) == 0) {
                linkNpcIntoChain(gNpcCategoryHeads[0x13], self);
            }
            chainHead = gNpcCategoryHeads[6];
        }
        linkNpcIntoChain(chainHead, self);
        createMeshGlows((u8 *)npc + 0x40, npc->mesh);
        npc->visible = 1;
        npc->speechPlayed = 0;
        break;
    case 2:
        *(u16 *)(npc->datRecord + 6) = 0xFFFF;
        insertDatItemIntoGrid(npc->datRecord, (u8 *)npc + 4);
        releaseMeshGlows((u8 *)npc + 0x40, npc->mesh);
        releaseMeshInstance(npc->mesh);
        return 1;
    case 3:
        if (isNpcWithinActiveReferenceRange((f32 *)((u8 *)npc + 4)) != 0) {
            npc->outOfRangeFrames = 0;
        } else {
            npc->outOfRangeFrames++;
            if (npc->outOfRangeFrames >= 0x15) {
                destroyNpcSlotByIndex(self->slot);
                break;
            }
        }
        if (npc->visible != 0) {
            if (npc->glows[0] != 0xFF) {
                advanceMeshGlowBlink((u8 *)npc + 0x40, npc->mesh, *(f32 *)data);
                return 1;
            }
            return 1;
        }
        break;
    case 4:
        npc->visible = submitMeshInstanceIfVisible(((struct NpcRenderMsg *)data)->ctx, npc->mesh, (u8 *)npc + 4, npc->cullRadius);
        if (npc->visible != 0 && npc->glows[0] != 0xFF) {
            queueMeshGlowsForDraw((u8 *)npc + 0x40, npc->mesh, data);
            return 1;
        }
        break;
    case 5: {
        u8 *msg = data;

        if (*(u16 *)(msg + 4) != 7) {
            if (*(u16 *)(msg + 4) == 0xD && npc->isObjectiveType == 1) {
                u8 *rec = npc->datRecord;
                datItemSetObjectiveBooleanCount(*(s32 *)(rec + 0x7C), *(s32 *)(rec + 0x80), *(s32 *)(rec + 0x74), *(s32 *)(rec + 0x78), *(s32 *)(rec + 0x84), *(s32 *)(rec + 0x88));
            } else {
                extrapolateNpcPositionForCurrentMode(msg);
                play3DSoundEvent(0, (struct Unk3DVecCopy *)((u8 *)npc + 4), (struct Unk3DVecCopy *)((u8 *)npc + 0x28), 24.0f, 0.8f, 0, 0xC, 0x7F, 0x50);
                if (*(u16 *)npc->datRecord == 0x33 && *(u16 *)(msg + 2) == (u16)getPlayerNpcSlot(0) && npc->speechPlayed == 0) {
                    npc->speechPlayed = 1;
                    playSpeechClip(0x15B, 0x73, 0, 8);
                }
            }
        }
        if (*(u16 *)msg != 0xFFFF) {
            destroyNpcSlotByIndex(*(u16 *)msg);
        }
        break;
    }
    }
    return 1;
}

INCLUDE_ASM("asm/nonmatchings/mission_overlay/unidentified_0E4C70", fake_func_800E447C);

const u32 D_mission_overlay_800A8288[2] = { 0x8FC2001C, 0x8FC3001C };
