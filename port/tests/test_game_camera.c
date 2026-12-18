#include "main/terrain_grid_raster.c"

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

struct SceneViewSlot gSceneViewSlots[1];
enum Level gCurrentLevel;

void rs64t_camera_sky_view(size_t *o);
void rs64t_camera_cutscene_view(size_t *o);
void rs64t_camera_subtitle_view(size_t *o);
void rs64t_camera_mesh_view(size_t *o);
void rs64t_camera_mission_view(size_t *o);
int rs64t_sky_links_meshes(void);
int rs64t_named_child_node(void);
void rs64t_env_map_view(size_t *o);
int rs64t_env_map_frees_rest_positions(void);
int rs64t_env_map_reads_a_high_model(void);
int rs64t_cutscene_wing_fold(void);
int rs64t_cutscene_cockpit_list(void);
int rs64t_cutscene_cockpit_pose(void);
int rs64t_mesh_entry_scale(void);

#define CAM(f) offsetof(struct SceneViewCamera, f)

static void sky_reads_the_camera_by_name(void) {
    size_t o[7];
    rs64t_camera_sky_view(o);
    check(o[0] == CAM(width), "sky camera width");
    check(o[1] == CAM(height), "sky camera height");
    check(o[2] == CAM(centerY), "sky camera centre y");
    check(o[3] == CAM(fov), "sky camera fov");
    check(o[4] == CAM(farPlane), "sky camera far plane");
    check(o[5] == CAM(mtx), "sky camera matrix");
    check(o[6] == 5 * sizeof(void *), "sky clip list is the render message's sixth pointer");
}

static void cutscene_view_is_a_scene_camera(void) {
    size_t o[14];
    rs64t_camera_cutscene_view(o);
    check(o[0] == CAM(width), "cutscene view width");
    check(o[1] == CAM(height), "cutscene view height");
    check(o[2] == CAM(centerX), "cutscene view centre x");
    check(o[3] == CAM(centerY), "cutscene view centre y");
    check(o[4] == CAM(fov), "cutscene view fov");
    check(o[5] == CAM(nearPlane), "cutscene view near plane");
    check(o[6] == CAM(farPlane), "cutscene view far plane");
    check(o[7] == CAM(mtx), "cutscene view matrix");
    check(o[8] >= sizeof(struct SceneViewCamera), "cutscene loop context holds a whole camera");
    check(o[9] == CAM(width), "cutscene fade viewport width");
    check(o[10] == CAM(height), "cutscene fade viewport height");
    check(o[11] == CAM(nearPlane), "cutscene render near plane");
    check(o[12] == CAM(farPlane), "cutscene render far plane");
    check(o[13] == 5 * sizeof(void *), "cutscene clear rects are the render message's sixth pointer");
}

static void subtitles_link_into_the_late_list(void) {
    size_t o[3];
    rs64t_camera_subtitle_view(o);
    check(o[0] == CAM(lateList), "subtitle owner list is the camera late list");
    check(o[1] == CAM(width), "subtitle owner width");
    check(o[2] == CAM(height), "subtitle owner height");
}

static void cutscene_bars_set_the_camera_by_name(void) {
    size_t o[2];
    rs64t_camera_mission_view(o);
    check(o[0] == CAM(height), "mission cutscene view height");
    check(o[1] == CAM(fov), "mission cutscene view fov");
}

static void mesh_lod_reads_the_far_plane(void) {
    size_t o[1];
    rs64t_camera_mesh_view(o);
    check(o[0] == CAM(farPlane), "mesh visibility far distance is the camera far plane");
}

static void env_map_model_is_a_mesh_by_name(void) {
    size_t o[6];
    rs64t_env_map_view(o);
    check(o[0] == offsetof(struct meshdef1, flags), "env map model flags");
    check(o[1] == offsetof(struct meshdef1, facegroup_pointer), "env map model face group");
    check(o[2] == offsetof(struct meshdef1, vertex_pointers[0]), "env map model positions");
    check(o[3] == offsetof(struct meshdef1, vertex_pointers[1]), "env map model normals");
    check(o[4] == offsetof(struct facegroup, face_offset), "env map face list");
    check(o[5] == offsetof(struct facegroup, face_count), "env map face count");
    check(rs64t_env_map_frees_rest_positions(), "env map frees each engine's rest positions");
    check(rs64t_env_map_reads_a_high_model() == 1, "env map setup keeps the whole model pointer");
    check(rs64t_cutscene_wing_fold(), "cutscene wing fold poses the node matrices and leaves the node links alone");
    check(rs64t_cutscene_cockpit_list(), "cutscene cockpit draw list starts at the instance's first node");
    check(rs64t_cutscene_cockpit_pose(), "cutscene cockpit and missile pose the first node's matrix");
    check(rs64t_mesh_entry_scale(), "npc context scale reads the object entry's float by name");
}

static void named_child_node_is_found_in_the_object_table(void) {
    check(rs64t_named_child_node(), "named child node comes from the object entry's named mesh table");
}

static void sky_links_its_meshes_by_their_scene_nodes(void) {
    check(rs64t_sky_links_meshes(), "sky links the dome and its bodies by their scene nodes");
}

static void terrain_view_distance_sets_the_far_plane(void) {
    struct SceneViewCamera cam;
    struct CameraObject obj;

    __builtin_memset(&cam, 0, sizeof(cam));
    __builtin_memset(&obj, 0, sizeof(obj));
    cam.centerX = 160;
    cam.centerY = 120;
    gSceneViewSlots[0].camera = &obj;
    gCurrentLevel = 0;
    gTerrainViewDistUpper = 10.0f;
    gTerrainViewDistLower = 10.0f;
    gTerrainViewDistUpperY = -1.0f;
    gTerrainViewDistLowerY = 0.0f;
    updateTerrainViewDistance((u8 *)&cam);
    check(cam.farPlane == 2.0f * (10.0f - 2.5f + 1.0f), "far plane from the view distance");
    check(cam.centerX == 160 && cam.centerY == 120, "centre left alone");
}

int main(void) {
    sky_reads_the_camera_by_name();
    cutscene_view_is_a_scene_camera();
    subtitles_link_into_the_late_list();
    mesh_lod_reads_the_far_plane();
    cutscene_bars_set_the_camera_by_name();
    sky_links_its_meshes_by_their_scene_nodes();
    named_child_node_is_found_in_the_object_table();
    env_map_model_is_a_mesh_by_name();
    terrain_view_distance_sets_the_far_plane();
    if (failures != 0) {
        return 1;
    }
    printf("test_game_camera: ok\n");
    return 0;
}
