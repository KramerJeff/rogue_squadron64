#include "mission_overlay/mission_flow.c"

#include <stddef.h>

void rs64t_camera_mission_view(size_t *o) {
    o[0] = offsetof(struct PrimaryViewSetupView, height);
    o[1] = offsetof(struct PrimaryViewSetupView, fov);
}
