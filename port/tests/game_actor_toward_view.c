#include "mission_overlay/dat_item_helpers.c"

#include <stddef.h>

void rs64t_toward_actor(unsigned long *o) {
    o[0] = offsetof(struct UnkTowardActor, splineArg);
    o[1] = offsetof(struct UnkTowardActor, pathSpeed);
    o[2] = offsetof(struct UnkTowardActor, moveType);
}
