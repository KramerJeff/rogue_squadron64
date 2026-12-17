#include "mission_overlay/craft_animation_slots.c"

#include <stddef.h>

void rs64t_craft_anim_view(size_t *o) {
    o[0] = offsetof(CraftGlowNode, flags);
    o[1] = offsetof(CraftGlowNode, mesh);
    o[2] = offsetof(CraftGlowNode, verts);
    o[3] = offsetof(CraftGlowMesh, faces);
    o[4] = offsetof(CraftGlowMesh, faceCount);
}

void rs64t_craft_anim_request(u8 mode) {
    gCraftAnimationSlots[0].requestedMode = mode;
}

u8 rs64t_craft_glow_quads(s16 *center) {
    center[0] = gPlayerEngineGlow.centers[0][0];
    center[1] = gPlayerEngineGlow.centers[0][1];
    center[2] = gPlayerEngineGlow.centers[0][2];
    return gPlayerEngineGlow.quadCount;
}

f32 rs64t_craft_glow_prev_speed(void) {
    return gPlayerEngineGlow.prevSpeed;
}
