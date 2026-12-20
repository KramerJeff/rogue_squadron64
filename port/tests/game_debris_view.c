#include "main/craft_npc_spawning.c"

#include <stddef.h>

void rs64t_debris_view(size_t *o) {
    o[0] = offsetof(struct DebrisParams, u6C);
    o[1] = offsetof(struct DebrisParams, detailLevel);
    o[2] = offsetof(struct DebrisParams, variant);
    o[3] = offsetof(struct DebrisParams, noSecondSlot);
    o[4] = sizeof(((struct DebrisParams *)0)->name);
}
