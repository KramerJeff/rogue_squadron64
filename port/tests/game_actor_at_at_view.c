#include <setjmp.h>
#include <stddef.h>

#define isMeshSphereVisible rs64t_at_at_visible
#define raycastTerrain rs64t_at_at_raycast
#include "mission_overlay/npc_at_at.c"

static jmp_buf atAtJump;
static f32 atAtRayFrom[3];

s32 rs64t_at_at_visible(void *render, s32 mesh, void *ctx, f32 radius) {
    (void)render;
    (void)mesh;
    (void)ctx;
    (void)radius;
    return 1;
}

s32 rs64t_at_at_raycast(f32 *pos, f32 *dir, void *ignored, f32 *out) {
    (void)dir;
    (void)ignored;
    (void)out;
    atAtRayFrom[0] = pos[0];
    atAtRayFrom[1] = pos[1];
    atAtRayFrom[2] = pos[2];
    longjmp(atAtJump, 1);
}

unsigned long rs64t_actor_at_at_slot(void) {
    return offsetof(struct AtAtObject, npcSlot);
}

unsigned long rs64t_actor_at_at_hit_part(void) {
    return offsetof(struct AtAtHitPart, name) + 0x100 * sizeof(((struct AtAtHitPart *)0)->name);
}

int rs64t_actor_at_at_model(void) {
    return offsetof(struct AtAtModel, animTree) == offsetof(struct MeshInstance, meshdef0[0].firstChild) &&
           offsetof(struct AtAtModel, mtx) == offsetof(struct MeshInstance, meshdef0[0].mtx) &&
           offsetof(struct AtAtModel, flags) == offsetof(struct MeshInstance, flags) &&
           offsetof(struct AtAtModel, lodDistances) == offsetof(struct MeshInstance, lodDistances) &&
           offsetof(struct AtAtModelHdr, scale) == offsetof(struct object_entry, afloat) &&
           offsetof(struct AtAtModelHdr, radius) == offsetof(struct object_entry, afloat_list[2]);
}

int rs64t_actor_at_at_node(void) {
    return offsetof(struct AtAtHmtNode, mtx) == offsetof(struct meshdef0_inner, mtx);
}

void rs64t_heavy_tmpl_at_at(unsigned long *o) {
    o[0] = offsetof(struct AtAtHeavyMechTmpl, velocity);
    o[1] = offsetof(struct AtAtHeavyMechTmpl, accelY);
    o[2] = offsetof(struct AtAtHeavyMechTmpl, timer);
    o[3] = offsetof(struct AtAtHeavyMechTmpl, bounce);
    o[4] = offsetof(struct AtAtHeavyMechTmpl, pivotX);
    o[5] = offsetof(struct AtAtHeavyMechTmpl, spinRate);
}

int rs64t_at_at_material_is_a_mesh_node(void) {
    return offsetof(struct AtAtMaterial, flags) == offsetof(struct meshdef0, flags) &&
           offsetof(struct AtAtMaterial, pivotX) == offsetof(struct meshdef0, somevector0) &&
           offsetof(struct AtAtMaterial, scaleX) == offsetof(struct meshdef0, somevector1) &&
           offsetof(struct AtAtMaterial, rotation) == offsetof(struct meshdef0, somequat0) &&
           offsetof(struct AtAtMaterial, offsetX) == offsetof(struct meshdef0, somevector2);
}

int rs64t_at_at_init_sets_state(void) {
    static struct AtAtActor actor;
    static struct AtAtActorTemplate tmpl;
    struct NpcContext self;

    __builtin_memset(&actor, 0, sizeof(actor));
    __builtin_memset(&tmpl, 0, sizeof(tmpl));
    __builtin_memset(&self, 0, sizeof(self));
    tmpl.headTurnSpeed[0] = 2.0f;
    actor.tmpl = (void *)&tmpl;
    actor.state = 9;
    self.ctx = (void *)&actor;
    initActorFromSpawnTemplate((void *)&self);
    return actor.state == 0 && actor.headTurnSpeed == 6.0f;
}

int rs64t_at_at_camera_matrix(void) {
    static struct AtAtActor actor;
    static struct CameraObject cam;
    struct AtAtDrawMsg draw;
    struct NpcContext self;

    __builtin_memset(&actor, 0, sizeof(actor));
    __builtin_memset(&cam, 0, sizeof(cam));
    __builtin_memset(&draw, 0, sizeof(draw));
    __builtin_memset(&self, 0, sizeof(self));
    cam.pos.f[0] = 1.0f;
    cam.pos.f[1] = 2.0f;
    cam.pos.f[2] = 3.0f;
    cam.mtx.m[3][0] = 11.0f;
    cam.mtx.m[3][1] = 12.0f;
    cam.mtx.m[3][2] = 13.0f;
    gSceneViewSlots[0].camera = &cam;
    self.ctx = (void *)&actor;
    atAtRayFrom[0] = atAtRayFrom[1] = atAtRayFrom[2] = 0.0f;
    if (setjmp(atAtJump) == 0) {
        npcAtAtUpdate(&self, 4, &draw);
        return 0;
    }
    return atAtRayFrom[0] == 11.0f && atAtRayFrom[1] == 12.0f && atAtRayFrom[2] == 13.0f;
}
