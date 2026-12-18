#include "mission_overlay/npc_shuttle.c"

#include <stddef.h>

unsigned long rs64t_actor_shuttle_slot(void) {
    return offsetof(struct ShuttleObject, ownerSlot);
}

unsigned long rs64t_actor_shuttle_audio(void) {
    return sizeof(((struct ShuttleCtx *)0)->audio);
}
