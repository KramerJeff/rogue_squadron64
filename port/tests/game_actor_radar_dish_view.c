#include "mission_overlay/npc_radar_dish.c"

unsigned long rs64t_actor_radar_dish_audio(void) {
    return sizeof(((struct RadarDish *)0)->audio);
}

extern void *rs64t_last_identity;

int rs64t_actor_radar_dish_pose(void) {
    static struct RadarDish npc;
    static struct meshdef0_inner mat;
    static struct meshdef0 node;
    int ok;

    rs64t_last_identity = NULL;
    radarDishPoseTop(&npc, (u8 *)&mat, &node);
    ok = rs64t_last_identity == (void *)mat.mtx;
    rs64t_last_identity = NULL;
    radarDishPoseDish(&npc, (u8 *)&mat, &node);
    return ok && rs64t_last_identity == (void *)mat.mtx;
}

int rs64t_actor_radar_dish_init_view(void) {
    return offsetof(struct UnkMinimalNpcCtx, tmpl) == offsetof(struct RadarDish, tmpl) &&
           offsetof(struct UnkMinimalNpcCtx, obj) == offsetof(struct RadarDish, obj) &&
           offsetof(struct UnkMinimalNpcCtx, turnSpeed) == offsetof(struct RadarDish, turnSpeed) &&
           offsetof(struct UnkMinimalNpcCtx, state) == offsetof(struct RadarDish, state) &&
           offsetof(struct UnkMinimalNpcOwner, ctx) == offsetof(struct NpcContext, ctx);
}
