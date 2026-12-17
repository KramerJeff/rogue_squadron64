#include "mission_overlay/npc_at_st.c"

#include <stddef.h>

unsigned long rs64t_actor_at_st_slot(void) {
    return offsetof(struct AtStObj198, npcSlot);
}
