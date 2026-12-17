#include "mission_overlay/npc_ground_troops.c"

int rs64t_troop_init(f32 *runSpeed) {
    static struct NpcContext npc;
    static FsNpc troop;
    static struct GtTemplate tmpl;
    __builtin_memset(&troop, 0xAA, sizeof(troop));
    tmpl.runSpeed = 3.0f;
    troop.tmpl = &tmpl;
    troop.obj = NULL;
    troop.anim = 1;
    npc.ctx = (void *)&troop;
    initGroundTroopObject(&npc);
    *runSpeed = troop.runSpeed;
    return troop.state == 0 && troop.aimTurnRate == 10.0f;
}
