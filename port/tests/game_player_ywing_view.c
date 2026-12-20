#include "mission_overlay/player_ywing.c"

int rs64t_ywing_render(struct NpcContext *self, void *msg) {
    return playerYwingUpdate(self, 4, msg);
}

void rs64t_ywing_pose(void *obj, struct meshdef0 *node) {
    poseYwingNode(obj, node, 1.0f, 1.0f);
}
