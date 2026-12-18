#include "mission_overlay/player_awing.c"

int rs64t_awing_render(struct NpcContext *self, void *msg) {
    return playerAwingUpdate(self, 4, msg);
}

int rs64t_awing_spawn(struct NpcContext *self, void *arg) {
    return playerAwingUpdate(self, 1, arg);
}

unsigned long rs64t_awing_state_size(void) {
    return sizeof(AwingState);
}

int rs64t_awing_spawned(void *ctx, void *node) {
    AwingState *st = ctx;

    return st->fTrnsL == node && st->fTrnsR == node && (void *)st->fTrnsNodeL == node && (void *)st->rotNodeA == node &&
           st->rotA == node && st->gunR == node && (void *)st->gunNodeR == node && st->lockTarget == 0xFFFF &&
           st->gunPitch == 0.0f && st->targetGunPitch == 0.0f;
}

void rs64t_awing_pose(void *obj, struct meshdef0 *node) {
    poseAwingYawNode(obj, node, 1.0f);
}
