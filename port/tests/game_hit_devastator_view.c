#include "main/world_devastator.c"

#include <stddef.h>

int rs64t_hit_devastator(void) {
    return offsetof(struct WdKillMsg, hit) == 8 && sizeof(((struct WdKillMsg *)0)->hit) == sizeof(void *);
}
