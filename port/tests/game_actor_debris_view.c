#include "mission_overlay/npc_debris_field.c"

unsigned long rs64t_actor_debris_audio(void) {
    return sizeof(((struct NpcDebrisContext *)0)->audio);
}

int rs64t_actor_debris_template(void) {
    return offsetof(struct NpcDebrisTemplate, meshName) == 0x5C && offsetof(struct NpcDebrisTemplate, health) == 0x6C &&
           offsetof(struct NpcDebrisTemplate, nameOffset) == 0x8C &&
           offsetof(struct NpcDebrisTemplate, secondaryHitPoints) == 0xC8;
}

int rs64t_actor_debris_slot(void) {
    return offsetof(struct NpcDebrisSlot, ctx) == offsetof(struct NpcContext, ctx) &&
           offsetof(struct NpcDebrisSlot, flags) == offsetof(struct NpcContext, flags);
}
