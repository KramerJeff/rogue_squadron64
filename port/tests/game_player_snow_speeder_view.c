#include "mission_overlay/player_snow_speeder.c"

int rs64t_snow_speeder_player_views(void) {
    return SPEEDER_PLAYER_ADDR(1) == (uintptr_t)&gPlayers[1].inner && SPEEDER_PLAYER_FLAGS(1) == 0x1234 &&
           (void *)SPEEDER_PLAYER_MTX(1) == (void *)&gPlayers[1].inner.craftMatrix;
}

void rs64t_snow_speeder_pose(void *obj, struct meshdef0 *node) {
    poseSpeederFlap(obj, node, 1.0f);
}
