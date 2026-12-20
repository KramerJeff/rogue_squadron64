#include "mission_overlay/player_vwing.c"

int rs64t_vwing_render(struct NpcContext *self, void *msg) {
    return playerVwingUpdate(self, 4, msg);
}

int rs64t_vwing_spawn(struct NpcContext *self, void *arg) {
    return playerVwingUpdate(self, 1, arg);
}

unsigned long rs64t_vwing_state_size(void) {
    return sizeof(struct VwingState);
}

int rs64t_vwing_spawned(void *ctx, void *node) {
    struct VwingState *st = ctx;

    return (void *)st->obj[0] == node && (void *)st->obj[1] == node && (void *)st->node[0] == node &&
           (void *)st->node[1] == node && st->lockTarget == 0xFFFF && st->heat == 0.0f;
}

void rs64t_vwing_pose(void *obj, struct meshdef0 *node) {
    poseVwingNode(obj, node, 1.0f);
}
