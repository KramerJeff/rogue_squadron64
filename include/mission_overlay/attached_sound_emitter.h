#ifndef MISSION_ATTACHED_SOUND_EMITTER_H
#define MISSION_ATTACHED_SOUND_EMITTER_H

#include "PR/ultratypes.h"

struct NpcContext;

typedef struct Emitter3DSpawn {
    u16 ownerSlot; /* NPC slot the emitter follows */
    u16 descIdx;   /* index into attachedSoundEmitterDescs: player craft type, wingman type + 9 */
} Emitter3DSpawn;

s32 attached3DSoundEmitterNpcHandler(struct NpcContext *npc, u16 action, void *spawn);

#endif
