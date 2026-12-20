#include "mission_overlay/player_xwing.c"

int rs64t_xwing_spawn(struct NpcContext *self, void *arg) {
    return playerXwingUpdate(self, 1, arg);
}
