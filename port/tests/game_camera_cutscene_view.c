#include "cinematic_overlay/cutscene_player.c"

#include <stddef.h>

void rs64t_camera_cutscene_view(size_t *o) {
    o[0] = offsetof(struct CinematicViewSetup, width);
    o[1] = offsetof(struct CinematicViewSetup, height);
    o[2] = offsetof(struct CinematicViewSetup, centerX);
    o[3] = offsetof(struct CinematicViewSetup, centerY);
    o[4] = offsetof(struct CinematicViewSetup, fov);
    o[5] = offsetof(struct CinematicViewSetup, nearZ);
    o[6] = offsetof(struct CinematicViewSetup, farZ);
    o[7] = offsetof(struct CinematicViewSetup, mtx);
    o[8] = sizeof(struct CinematicLoopCtx);
    o[9] = offsetof(struct CinematicViewport, width);
    o[10] = offsetof(struct CinematicViewport, height);
    o[11] = offsetof(struct CinematicRenderCtx, nearZ);
    o[12] = offsetof(struct CinematicRenderCtx, farZ);
    o[13] = offsetof(struct CinematicDispatchCtx, clearRects);
}
