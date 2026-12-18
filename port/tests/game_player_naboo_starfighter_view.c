#include "mission_overlay/player_naboo_starfighter.c"

int rs64t_naboo_starfighter_render(struct NpcContext *self, void *msg) {
    return playerNabooStarfighterUpdate(self, 4, msg);
}
