#include "mission_overlay/npc_shuttle.c"

#include <stddef.h>

int rs64t_hit_shuttle(void) {
    return offsetof(struct ShuttleEvent, hitPosVel) == 8 && sizeof(((struct ShuttleEvent *)0)->hitPosVel) == sizeof(void *);
}
