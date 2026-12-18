#include "mission_overlay/scripted_actor_effects.c"

#include <stddef.h>

int rs64t_hit_anchored(void) {
    return offsetof(struct UnkSlotEvent5, hit) == 8 && sizeof(((struct UnkSlotEvent5 *)0)->hit) == sizeof(void *);
}
