#include "main/npc_cues_emitters.c"

#include <stddef.h>

int rs64t_hit_radius(void) {
    return offsetof(struct NpcEffectMsg, hit) == 8 && sizeof(((struct NpcEffectMsg *)0)->hit) == sizeof(void *);
}

unsigned long rs64t_query_cue(void) {
    return sizeof(struct CueTypeQuery);
}
