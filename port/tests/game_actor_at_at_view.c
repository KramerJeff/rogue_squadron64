#include "mission_overlay/npc_at_at.c"

#include <stddef.h>

unsigned long rs64t_actor_at_at_slot(void) {
    return offsetof(struct AtAtObject, npcSlot);
}

unsigned long rs64t_actor_at_at_hit_part(void) {
    return offsetof(struct AtAtHitPart, name) + 0x100 * sizeof(((struct AtAtHitPart *)0)->name);
}

int rs64t_actor_at_at_model(void) {
    return offsetof(struct AtAtModel, animTree) == offsetof(struct MeshInstance, meshdef0[0].firstChild) &&
           offsetof(struct AtAtModel, mtx) == offsetof(struct MeshInstance, meshdef0[0].mtx) &&
           offsetof(struct AtAtModel, flags) == offsetof(struct MeshInstance, flags) &&
           offsetof(struct AtAtModel, lodDistances) == offsetof(struct MeshInstance, lodDistances) &&
           offsetof(struct AtAtModelHdr, scale) == offsetof(struct object_entry, afloat) &&
           offsetof(struct AtAtModelHdr, radius) == offsetof(struct object_entry, afloat_list[2]);
}

int rs64t_actor_at_at_node(void) {
    return offsetof(struct AtAtHmtNode, mtx) == offsetof(struct meshdef0_inner, mtx);
}
