#include "main/math_vec_trig.c"
#include "main/model_projection_helpers.c"

#include <stddef.h>
#include <stdio.h>

#include "main/scene_slot_types.h"

static int failures;

static void check(int ok, const char *what) {
    if (!ok) {
        fprintf(stderr, "FAIL %s\n", what);
        failures++;
    }
}

int main(void) {
    check(offsetof(ViewCullCamera, width) == offsetof(struct SceneViewCamera, width), "cull view width");
    check(offsetof(ViewCullCamera, fov) == offsetof(struct SceneViewCamera, fov), "cull view fov");
    check(offsetof(ViewCullCamera, nearPlane) == offsetof(struct SceneViewCamera, nearPlane), "cull view near");
    check(offsetof(ViewCullCamera, viewMtx) == offsetof(struct SceneViewCamera, mtx), "cull view matrix");
    check(offsetof(BoundsView, nearZ) == offsetof(struct SceneViewCamera, nearPlane), "bounds view near");
    if (failures != 0) {
        return 1;
    }
    printf("test_game_view_layouts: ok\n");
    return 0;
}
