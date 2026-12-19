#include "mission_overlay/npc_at_st.c"

#include <stddef.h>

unsigned long rs64t_actor_at_st_slot(void) {
    return offsetof(struct AtStObj198, npcSlot);
}

int rs64t_actor_at_st_model(void) {
    return offsetof(struct AtStModel, animTree) == offsetof(struct MeshInstance, meshdef0[0].firstChild) &&
           offsetof(struct AtStModel, mtx) == offsetof(struct MeshInstance, meshdef0[0].mtx) &&
           offsetof(struct AtStModel, lodDistances) == offsetof(struct MeshInstance, lodDistances) &&
           offsetof(struct AtStModelHdr, size) == offsetof(struct object_entry, afloat) &&
           offsetof(struct AtStModelHdr, radius) == offsetof(struct object_entry, afloat_list[2]) &&
           offsetof(struct AtStHmtNode, mtx) == offsetof(struct meshdef0_inner, mtx);
}

void rs64t_heavy_tmpl_at_st(unsigned long *o) {
    o[0] = offsetof(struct AtStHeavyMechTmpl, velocity);
    o[1] = offsetof(struct AtStHeavyMechTmpl, verticalAccel);
    o[2] = offsetof(struct AtStHeavyMechTmpl, timer);
    o[3] = offsetof(struct AtStHeavyMechTmpl, bounceFactor);
    o[4] = offsetof(struct AtStHeavyMechTmpl, pivotOffsetX);
    o[5] = offsetof(struct AtStHeavyMechTmpl, spinRate);
}

int rs64t_at_st_material_is_a_mesh_node(void) {
    return offsetof(struct AtStPlayerMaterial, flags) == offsetof(struct meshdef0, flags) &&
           offsetof(struct AtStPlayerMaterial, pivotX) == offsetof(struct meshdef0, somevector0) &&
           offsetof(struct AtStPlayerMaterial, scaleX) == offsetof(struct meshdef0, somevector1) &&
           offsetof(struct AtStPlayerMaterial, quat) == offsetof(struct meshdef0, somequat0) &&
           offsetof(struct AtStPlayerMaterial, offsetX) == offsetof(struct meshdef0, somevector2);
}

int rs64t_at_st_camera_matrix(void) {
    struct CameraObject cam;
    return (void *)atStCameraMtx(&cam) == (void *)&cam.mtx;
}

int rs64t_at_st_render_path(void) {
    struct NpcRenderMsg msg;
    struct CraftNode *nodes[1];

    __builtin_memset(&msg, 0, sizeof(msg));
    msg.path = nodes;
    return atStRenderPath(&msg) == nodes;
}

int rs64t_at_st_camera_defs(void) {
    struct UnkEffectPieceDef *d = (struct UnkEffectPieceDef *)gAtStCameraDefs;

    return sizeof(gAtStCameraDefs) == 6 * sizeof(struct UnkEffectPieceDef) &&
           d[0].viewMode == 3 && d[0].motionMode == 1 && d[0].flags == 0 && d[0].speed == 1.0f &&
           d[1].viewMode == 2 && d[1].motionMode == 3 && d[1].speed == 8.0f && d[1].vel[2] == -30.0f && d[1].acc[0] == -10.0f &&
           d[2].viewMode == 1 && d[2].motionMode == 3 && d[2].flags == 4 && d[2].speed == 4.5f && d[2].pos[1] == -2.0f &&
           d[2].vel[1] == -22.0f && d[2].acc[2] == 11.0f &&
           d[3].flags == 6 && d[3].speed == 3.5f && d[3].vel[2] == -28.0f && d[3].acc[1] == -12.0f && d[3].acc[2] == 15.0f &&
           d[4].flags == 2 && d[4].speed == 1.75f && d[4].vel[2] == -45.0f && d[4].acc[2] == 20.0f &&
           d[5].viewMode == 0 && d[5].motionMode == 2 && d[5].flags == 0x40 && d[5].speed == 4.0f &&
           d[5].pos[0] == 2.0f && d[5].pos[1] == 2.0f && d[5].pos[2] == 5.0f;
}
