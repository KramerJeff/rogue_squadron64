#include "mission_overlay/slot_action_dispatch.c"

#include <stddef.h>

int rs64t_hit_slot_action(void) {
    return offsetof(struct UnkSlotAction5Event, hit) == 8 && sizeof(((struct UnkSlotAction5Event *)0)->hit) == sizeof(void *);
}
