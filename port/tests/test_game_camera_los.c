#include "main/effect_objects.c"

#include <stdio.h>

static int failures;
static struct NpcContext occluder;
static f32 occluderFrame[12];
static Mat4x3 target;

static void check(int ok, const char *what) {
    if (!ok) {
        fprintf(stderr, "FAIL %s\n", what);
        failures++;
    }
}

u32 gMissionMode;
u16 gNpcCategoryHeads[0x20];
struct player_struct gPlayers[1];
struct CameraObject gPlayerViewCameras[1][6];
struct SceneViewSlot gSceneViewSlots[1];
s32 gUseActiveViewSlot;
struct SceneViewSlot *gActiveViewSlot;

void transformVec3ByMat34(Mat4x3 m, Vec3f in, Vec3f out) {
    out[0] = in[0];
    out[1] = in[1];
    out[2] = in[2];
}

s32 raycastTerrain(f32 *pos, f32 *dir, void *ignored, f32 *out) {
    return 0;
}

u16 findActiveNpcInSlotChain(u16 chain, struct findActiveNpcInSlotChain_arg1 *it) {
    return 1;
}

u16 revalidateNpcSlotIterator(struct findActiveNpcInSlotChain_arg1 *it) {
    return 0xFFFF;
}

struct NpcContext *getNpcContextByIndex(u16 idx) {
    occluder.mesh = 1;
    return &occluder;
}

s32 findSegmentObjectSphereHit(struct MeshInstance *obj, struct Struct3f *start, f32 *dir, struct SegmentSphereHit *out) {
    __builtin_memset(out, 0x5A, sizeof(*out));
    return 1;
}

void *getNpcFrame(u16 idx) {
    return occluderFrame;
}

static void line_of_sight_takes_a_whole_segment_hit(void) {
    static struct CameraObject cam;

    gMissionMode = 0;
    gPlayers[0].npcSlot = 0xFFFF;
    cam.targetMtx = target;
    cam.playerIndex = 0;
    cam.occludedTime = 0.0f;
    updateCameraLineOfSight(&cam, 0.1f);
    check(cam.occludedTime > 0.05f, "an npc in the way counts as occluding");
}

static void view_cameras_follow_the_craft_matrix(void) {
    s32 i;
    s32 anchored = 0;
    struct CameraObject *cam;

    gPlayers[0].inner.craftType = 0;
    gPlayers[0].inner.craftMatrix.m[0][0] = 1.0f;
    gPlayers[0].inner.craftMatrix.m[1][1] = 1.0f;
    gPlayers[0].inner.craftMatrix.m[2][2] = 1.0f;
    setupPlayerViewCameras(gAWingCameraDefs, 0, NULL, 1.0f, 0);
    for (i = 0; i < 6; i++) {
        cam = &gPlayerViewCameras[0][i];
        if (cam->motionMode >= 1 && cam->motionMode <= 3) {
            anchored++;
            check(cam->anchorMtx == (void *)&gPlayers[0].inner.craftMatrix, "view camera anchors on the craft matrix");
            check(cam->anglesSource == NULL || cam->anglesSource == (void *)&gPlayers[0].inner.craftAngles,
                  "view camera reads the craft angles");
        }
    }
    check(anchored > 0, "some view camera follows the craft");
}

static void view_matrix_lands_in_the_camera_matrix(void) {
    static struct CameraObject cam;
    struct SceneViewSlot *slot = &gSceneViewSlots[0];
    s32 i;

    __builtin_memset(slot, 0, sizeof(*slot));
    slot->cam.width = 512;
    slot->cam.height = 448;
    slot->cam.centerX = 256;
    slot->cam.centerY = 224;
    slot->cam.fov = 65.0f;
    slot->cam.nearPlane = 0.1171875f;
    slot->cam.farPlane = 93.75f;
    slot->active = 1;
    slot->camera = &cam;
    cam.playerIndex = 0;
    cam.mtx.m[0][1] = 1.0f;
    cam.mtx.m[1][0] = -1.0f;
    cam.mtx.m[2][2] = 1.0f;
    for (i = 0; i < 2; i++) {
        gUseActiveViewSlot = i;
        gActiveViewSlot = slot;
        slot->cam.mtx.m[0][1] = 0.0f;
        setViewCameraAndInvertRotation((u8 *)&slot->cam.scene, (struct UnkSceneRegistrant *)&cam);
        check(slot->cam.centerX == 256 && slot->cam.centerY == 224, "view matrix leaves the viewport centre alone");
        check(slot->cam.fov == 65.0f && slot->cam.nearPlane == 0.1171875f && slot->cam.farPlane == 93.75f,
              "view matrix leaves the field of view and clip planes alone");
        check(slot->cam.mtx.m[0][1] == -1.0f && slot->cam.mtx.m[1][0] == 1.0f && slot->cam.mtx.m[2][2] == 1.0f,
              "view matrix is the camera rotation's inverse");
    }
}

int main(void) {
    view_matrix_lands_in_the_camera_matrix();
    line_of_sight_takes_a_whole_segment_hit();
    view_cameras_follow_the_craft_matrix();
    if (failures != 0) {
        return 1;
    }
    printf("test_game_camera_los: ok\n");
    return 0;
}
