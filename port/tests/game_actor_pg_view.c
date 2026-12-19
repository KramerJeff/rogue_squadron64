#include "main/explosion_effects.c"

#include <stddef.h>

unsigned long rs64t_actor_pg_hit_part(void) {
    return offsetof(struct PgHitSrc, part);
}

void rs64t_heavy_tmpl_pg(unsigned long *o) {
    o[0] = offsetof(struct PgHeavyTmpl, velocity);
    o[1] = offsetof(struct PgHeavyTmpl, gravity);
    o[2] = offsetof(struct PgHeavyTmpl, lifetime);
    o[3] = offsetof(struct PgHeavyTmpl, bounce);
    o[4] = offsetof(struct PgHeavyTmpl, pivotX);
    o[5] = offsetof(struct PgHeavyTmpl, spinRate);
}
