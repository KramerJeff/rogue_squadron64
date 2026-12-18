#include "mission_overlay/npc_at_st.c"

#include <stddef.h>

unsigned long rs64t_actor_at_st_slot(void) {
    return offsetof(struct AtStObj198, npcSlot);
}

int rs64t_actor_at_st_model(void) {
    return offsetof(struct AtStModel, animTree) == offsetof(struct MeshInstance, meshdef0[0].firstChild) &&
           offsetof(struct AtStModel, mtx) == offsetof(struct MeshInstance, meshdef0[0].mtx) &&
           offsetof(struct AtStModel, lodDistances) == offsetof(struct MeshInstance, lodDistances) &&
           offsetof(struct AtStModelHdr, size) == offsetof(struct object_entry, afloat) &&
           offsetof(struct AtStModelHdr, radius) == offsetof(struct object_entry, afloat_list[2]) &&
           offsetof(struct AtStHmtNode, mtx) == offsetof(struct meshdef0_inner, mtx);
}
