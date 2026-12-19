#include "mission_overlay/player_snow_speeder.c"

int rs64t_snow_speeder_player_views(void) {
    return SPEEDER_PLAYER_ADDR(1) == (uintptr_t)&gPlayers[1].inner && SPEEDER_PLAYER_FLAGS(1) == 0x1234 &&
           (void *)SPEEDER_PLAYER_MTX(1) == (void *)&gPlayers[1].inner.craftMatrix;
}

void rs64t_snow_speeder_pose(void *obj, struct meshdef0 *node) {
    poseSpeederFlap(obj, node, 1.0f);
}

static u16 rs64t_speeder_event_slot = 0xFFFF;
static u8 rs64t_speeder_event_type;

enum PlayerCraft getPlayerVehicleId(s32 player) {
    (void)player;
    return 4;
}

s32 slotDispatcherIter(u16 slot, s32 msg, UNIDENTIFIED_TYPE *arg) {
    u8 *event = (u8 *)arg;
    if (msg == 9) {
        rs64t_speeder_event_slot = slot;
        rs64t_speeder_event_type = event[0x18];
    }
    return 0;
}

int rs64t_snow_speeder_releases_its_cable(void) {
    static struct SnowSpeederState st;

    __builtin_memset(&st, 0, sizeof(st));
    st.towing = 1;
    st.cableAttached = 1;
    st.targetAtAt = 0x33;
    gSnowSpeederState = (void *)&st;
    releaseSnowSpeederTowCable();
    return rs64t_speeder_event_slot == 0x33 && rs64t_speeder_event_type == 0xD;
}
