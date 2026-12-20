#include "mission_overlay/npc_wingman.c"

#include <stddef.h>

int rs64t_hit_wingman(void) {
    return offsetof(TvMsg, unk08) == 8 && sizeof(((TvMsg *)0)->unk08) == sizeof(void *);
}
