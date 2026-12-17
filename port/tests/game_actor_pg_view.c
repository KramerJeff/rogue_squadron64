#include "main/explosion_effects.c"

#include <stddef.h>

unsigned long rs64t_actor_pg_hit_part(void) {
    return offsetof(struct PgHitSrc, part);
}
