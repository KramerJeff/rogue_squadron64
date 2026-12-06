#ifndef MISSION_ATTACHED_SOUND_EMITTER_H
#define MISSION_ATTACHED_SOUND_EMITTER_H

#include "PR/ultratypes.h"

struct D_80130BB8_type;

typedef struct Emitter3DSpawn {
    u16 type;
    u16 descIdx;
} Emitter3DSpawn;

s32 attached3DSoundEmitterNpcHandler(struct D_80130BB8_type *npc, u16 action, Emitter3DSpawn *spawn);

#endif
