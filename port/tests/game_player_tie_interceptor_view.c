#include "mission_overlay/player_tie_interceptor.c"

int rs64t_tie_interceptor_render(struct NpcContext *self, void *msg) {
    return playerTieInterceptorUpdate(self, 4, msg);
}

int rs64t_tie_interceptor_spawn(struct NpcContext *self, void *arg) {
    return playerTieInterceptorUpdate(self, 1, arg);
}

unsigned long rs64t_tie_interceptor_state_size(void) {
    return sizeof(TieState);
}

unsigned long rs64t_tie_interceptor_fire_size(void) {
    return sizeof(TieFire);
}
