#include "mission_overlay/objective_tracking.c"

#include <stddef.h>

int rs64t_hit_objective(void) {
    return offsetof(struct DatItemDamage, hit) == 8 && sizeof(((struct DatItemDamage *)0)->hit) == sizeof(void *);
}
