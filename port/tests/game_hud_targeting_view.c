#include "mission_overlay/hud_targeting.c"

#include <stddef.h>

void rs64t_hud_cam_view(size_t *o) {
    o[0] = offsetof(struct HudCam, tail);
    o[1] = offsetof(struct HudCam, width);
    o[2] = offsetof(struct HudCam, height);
    o[3] = offsetof(struct HudCam, fov);
    o[4] = offsetof(struct HudCam, farZ);
    o[5] = offsetof(struct HudCam, mtx);
}
