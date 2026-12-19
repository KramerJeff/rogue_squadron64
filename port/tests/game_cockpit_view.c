#include "mission_overlay/cockpit_model.c"

#include <stddef.h>

void rs64t_cockpit_view(size_t *o) {
    o[0] = offsetof(struct CockpitModel, mtx);
    o[1] = offsetof(struct CockpitMesh, node);
    o[2] = offsetof(struct CockpitLightState, elements);
    o[3] = offsetof(struct CockpitNpc, timer) + sizeof(f32);
    o[4] = sizeof(struct CockpitNpc);
    o[5] = sizeof(struct CockpitLightState);
    o[6] = offsetof(struct CockpitMsg, head);
}

struct player_struct gPlayers[1];

static struct NpcContext cockpitNpc;

struct NpcContext *getNpcContextByIndex(u16 slot) {
    (void)slot;
    return &cockpitNpc;
}

int rs64t_cockpit_nudge(f32 *sway) {
    static struct CockpitNpc cockpit;
    f32 dir[3] = {0.0f, 1.0f, 1.0f};
    __builtin_memset(&cockpit, 0, sizeof(cockpit));
    cockpit.player = 0x11;
    cockpitNpc.ctx = (void *)&cockpit;
    gPlayers[0].inner.frame.v.fwd[2] = 1.0f;
    gPlayers[0].inner.frame.v.up[1] = 1.0f;
    nudgeCockpitSway(&gPlayers[0].inner, dir, 0.0f);
    sway[0] = cockpit.swayX;
    sway[1] = cockpit.swayY;
    return cockpit.player == 0x11;
}

void rs64t_cockpit_accumulate(f32 *out) {
    f32 local[3] = {0.0f, 2.0f, 3.0f};
    __builtin_memset(&gPlayers[0].inner, 0, sizeof(gPlayers[0].inner));
    gPlayers[0].inner.frame.v.pos[2] = 100.0f;
    gPlayers[0].inner.frame.v.fwd[2] = 1.0f;
    gPlayers[0].inner.frame.v.up[1] = 1.0f;
    out[0] = out[1] = out[2] = 0.0f;
    accumulateVectorInObjectFrame(out, local, &gPlayers[0].inner);
}

int rs64t_cockpit_timer_setter(void) {
    struct CockpitNpc c;

    __builtin_memset(&c, 0, sizeof(c));
    setCockpitNpcTimer(&c, 2.0f);
    return c.timer == 2.0f && c.swayZ == 0.0f;
}
