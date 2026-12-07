#ifndef MISSION_ATTACHED_SOUND_EMITTER_H
#define MISSION_ATTACHED_SOUND_EMITTER_H

#include "PR/ultratypes.h"

struct D_80130BB8_type;

typedef struct Emitter3DSpawn {
    u16 ownerSlot; /* NPC slot the emitter follows */
    u16 descIdx;   /* index into attachedSoundEmitterDescs: player craft type, wingman type + 9 */
} Emitter3DSpawn;

s32 attached3DSoundEmitterNpcHandler(struct D_80130BB8_type *npc, u16 action, void *spawn);

#endif
