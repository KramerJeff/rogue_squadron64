#include "mission_overlay/npc_at_at.c"

#include <stddef.h>

unsigned long rs64t_actor_at_at_slot(void) {
    return offsetof(struct AtAtObject, npcSlot);
}

unsigned long rs64t_actor_at_at_hit_part(void) {
    return offsetof(struct AtAtHitPart, name) + 0x100 * sizeof(((struct AtAtHitPart *)0)->name);
}
