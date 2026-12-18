#include "cinematic_overlay/cutscene_player.c"

#include <stddef.h>
#include <stdint.h>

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

int rs64t_cutscene_wing_fold(void) {
    static struct meshdef0_inner nodes[2];
    static struct meshdef0 defs[2];
    struct meshdef1 *canary = (struct meshdef1 *)&defs[0];

    if (offsetof(struct HmtNodeTransform, flags) != offsetof(struct meshdef0, flags)) {
        return 0;
    }
    nodes[0].meshdef1_pointer = canary;
    nodes[1].meshdef1_pointer = canary;
    rotateWingNodes((u8 *)&nodes[0], (u8 *)&nodes[1], (s32)(intptr_t)&defs[0], (s32)(intptr_t)&defs[1], 0.0f);
    return nodes[0].mtx[0][0] == 1.0f && nodes[1].mtx[2][2] == 1.0f && nodes[0].meshdef1_pointer == canary &&
           nodes[1].meshdef1_pointer == canary;
}

int rs64t_cutscene_cockpit_list(void) {
    return offsetof(struct YwingMesh, nodeNext) == offsetof(struct MeshInstance, meshdef0[0].next_meshdef0_pointer) &&
           offsetof(struct YwingMesh, nodePrev) == offsetof(struct MeshInstance, meshdef0[0].prev_meshdef0_pointer);
}

int rs64t_cutscene_cockpit_pose(void) {
    static struct MeshInstance inst;
    struct {
        struct MeshInstance *missile;
    } slot;
    Vec3f pos = {0.0f, 0.0f, 0.0f};
    Vec4f rot = {0.0f, 0.0f, 0.0f, 1.0f};
    u8 *saved = gCutsceneYwingCockpit;
    int ok;

    slot.missile = &inst;
    __builtin_memset(&inst, 0, sizeof(inst));
    gCutsceneYwingCockpit = (u8 *)&inst;
    placeYwingCockpit(pos, rot);
    gCutsceneYwingCockpit = saved;
    ok = (inst.meshdef0[0].mtx[0][0] > 0.09f || inst.meshdef0[0].mtx[0][0] < -0.09f) && inst.meshdef0[0].parent == NULL && inst.meshdef0[0].firstChild == NULL &&
         inst.meshdef0[0].meshdef1_pointer == NULL;
    ok = ok && (void *)MISSILE_HOB_MTX(&slot) == (void *)inst.meshdef0[0].mtx;
    ok = ok && (void *)MISSILE_HOB_NODE(&slot) == (void *)&inst.meshdef0[0];
    return ok;
}
