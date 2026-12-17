#include "main/world_devastator.c"

#include <stddef.h>

unsigned long rs64t_actor_wd_slot(void) {
    return offsetof(struct WdActorObject, ownerSlot);
}

unsigned long rs64t_actor_wd_move(void) {
    return offsetof(struct WdActorMoveView, moveType);
}

unsigned long rs64t_actor_wd_hit_part(void) {
    return offsetof(struct WdHitSrc, part);
}
