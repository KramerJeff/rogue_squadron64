#include "mission_overlay/npc_phased_destruction.c"

int rs64t_phased_spawn(u32 *item, f32 *got, void **ctx, void **frame, u32 *mesh, u32 *object) {
    static struct NpcContext npc;
    static u8 block[0x200];
    struct PhasedCraft *o = (struct PhasedCraft *)block;
    struct MeshInstance *inst;
    npc.ctx = (void *)block;
    npc.object = 0x1234;
    npcPhasedCraftUpdate((PhasedNpc *)&npc, 1, item);
    inst = o->mesh.inst;
    got[0] = o->radius;
    got[1] = inst->meshdef0[0].mtx[3][0];
    got[2] = inst->meshdef0[0].mtx[3][1];
    got[3] = inst->meshdef0[0].mtx[3][2];
    *ctx = (void *)npc.ctx;
    *frame = (void *)npc.frame;
    *mesh = npc.mesh;
    *object = npc.object;
    return o->variant;
}

int rs64t_phased_init(u32 *item, f32 *pathSpeed) {
    static struct NpcContext npc;
    static struct PhasedCraft craft;
    __builtin_memset(&craft, 0xAA, sizeof(craft));
    craft.item = (struct PhasedDatItem *)item;
    craft.actor = NULL;
    npc.ctx = (void *)&craft;
    initPhasedCraftObject(&npc, NULL, NULL);
    *pathSpeed = craft.pathSpeed;
    return craft.state == 0;
}
