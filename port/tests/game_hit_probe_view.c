#include "mission_overlay/npc_probe_droid.c"

#include <stddef.h>

int rs64t_hit_probe(void) {
    return offsetof(SlotMsg, e) == 8 && sizeof(((SlotMsg *)0)->e) == sizeof(void *);
}
