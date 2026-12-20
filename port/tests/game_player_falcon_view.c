#include "mission_overlay/player_falcon.c"

int rs64t_falcon_render(struct NpcContext *self, void *msg) {
    return playerFalconUpdate(self, 4, msg);
}

int rs64t_falcon_spawn(struct NpcContext *self, void *arg) {
    return playerFalconUpdate(self, 1, arg);
}

unsigned long rs64t_falcon_state_size(void) {
    return sizeof(FalconState);
}
