// A 3D sound emitter that follows an NPC (spawned by each player craft and by wingmen). The player crafts
// and npc_wingman spawn attached3DSoundEmitterNpcHandler with Emitter3DSpawn {ownerSlot, descIdx}; it takes an NPC
// reference to the owner, adds a MusyX emitter (sndAddEmitter) with the fx, distances and volumes of
// attachedSoundEmitterDescs[descIdx], joins gNpcCategoryHeadSoundEmitters, and every tick (action 3) moves the
// emitter to the owner's frame and pitch-bends it by the owner's distance and frame value f10. Action 2 removes it.
#include "common.h"
#include "player.h"
#include "PR/ultratypes.h"

#include "main/npc_slots.h"
#include "main/craft_npc_spawning.h"
#include "main/musyx_synth.h"
#include "main/streamed_voices_3d_audio.h"
#include "mission_overlay/attached_sound_emitter.h"

typedef struct {
    u16 fxId;
    u8 minVol;
    u8 maxVol;
    f32 comp;
    f32 maxDis;
    f32 pitchMinDist;
    f32 pitchMaxDist;
    u16 pitchDistRange;
    u16 pitchScale;
} Emitter3DDesc;

typedef struct {
    u16 ownerSlot;
    u16 ownerRef;
    u16 descIdx;
    u8 b6;
    u8 pad7;
    u8 emitter[0x44];
    Emitter3DDesc *desc;
} Emitter3DCtx;


typedef struct {
    u8 pad0[0x10];
    f32 f10;
    u8 pad14[0x10];
    f32 x;
    f32 y;
    f32 z;
} Emitter3DTarget;

extern Emitter3DDesc attachedSoundEmitterDescs[];
extern u16 gNpcCategoryHeadSoundEmitters;
/* AUDIT: kept, the scalar s32 in main/bss_80130B10.h gives the load a different schedule: the header's type gives DIFF 9 in attached3DSoundEmitterNpcHandler */
extern s32 gGameSettingsCheatCodeFlags[];

static inline f32 sqrtfAsm(f32 x) { f32 r; __asm__ volatile("sqrt.s %0,%1" : "=f"(r) : "f"(x)); return r; }

s32 attached3DSoundEmitterNpcHandler(struct D_80130BB8_type *npc, u16 action, void *spawnp) {
    Emitter3DSpawn *spawn = spawnp;
    Emitter3DCtx *ctx;
    Emitter3DDesc *desc;
    Emitter3DTarget *frame;
    u16 fxId;
    u16 owner;
    s32 pitch;
    s32 clamped;
    f32 dist;
    ctx = (Emitter3DCtx *)npc->ctx;
    desc = ctx->desc;
    switch (action) {
    case 1:
        ctx->ownerSlot = spawn->ownerSlot;
        ctx->descIdx = spawn->descIdx;
        ctx->b6 = 0;
        desc = &attachedSoundEmitterDescs[ctx->descIdx];
        ctx->desc = desc;
        frame = getNpcFrame(ctx->ownerSlot);
        if (frame == NULL) {
        destroy:
            destroyNpcSlotByIndex(npc->slot);
            return 1;
        }
        ctx->ownerRef = createNpcReference(npc->slot, ctx->ownerSlot);
        if (!(gGameSettingsCheatCodeFlags[0] & 2) || ctx->descIdx != 3 || ctx->ownerSlot != (u16)getPlayerNpcSlot(0)) {
            fxId = desc->fxId;
        } else {
            fxId = 0x78;
        }
        sndAddEmitter((struct SndEmitter *)ctx->emitter, (struct SndFVector *)frame, (struct SndFVector *)&frame->x, desc->maxDis, desc->comp, 0xF, fxId, desc->maxVol, desc->minVol);
        linkNpcIntoChain(gNpcCategoryHeadSoundEmitters, npc);
        return 1;
    case 2:
        destroyNpcSlotChain(ctx->ownerRef);
        sndRemoveEmitter((struct factor5_list_node *)ctx->emitter);
        return 1;
    case 3:
        owner = getNextNpcIndexInChain(ctx->ownerRef);
        if (owner == 0xFFFF) {
            goto destroy;
        }
        frame = getNpcFrame(owner);
        if (frame == NULL) {
            goto destroy;
        }
        if (owner == (u16)getPlayerNpcSlot(0) && (gPlayer0FlagWord.flags & 0x100)) {
            sndUpdateEmitter(ctx->emitter, frame, &frame->x, 0);
            return 1;
        }
        sndUpdateEmitter(ctx->emitter, frame, &frame->x, desc->maxVol);
        pitch = (s32)(-frame->f10 * desc->pitchScale + 8192.0f);
        dist = sqrtfAsm(frame->x * frame->x + frame->y * frame->y + frame->z * frame->z);
        pitch = pitch + (dist + 0.5f - desc->pitchMinDist) / (desc->pitchMaxDist - desc->pitchMinDist) * desc->pitchDistRange;
        if (pitch >= 0) {
            clamped = 0x3FFF;
            if (pitch < 0x4000) {
                clamped = pitch;
            }
        } else {
            clamped = 0;
        }
        pitch = clamped;
        sndFXPitchBend(sndEmitterVoiceID((struct SndEmitterVoiceView *)ctx->emitter), pitch);
        return 1;
    }
    return 1;
}

INCLUDE_ASM("asm/nonmatchings/mission_overlay/attached_sound_emitter", fake_func_800BF784);

const u32 D_mission_overlay_800A6248[2] = { 0x03A0F021, 0x00801021 };
