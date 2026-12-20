#include "mission_overlay/hud_and_pause_menu.c"

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "../src/lit_faces.h"
#include "dat.h"

static int failures;

static void check(int ok, const char *what) {
    if (!ok) {
        fprintf(stderr, "FAIL %s\n", what);
        failures++;
    }
}

static void pause_lights_read_as_scene_lights(void) {
    struct Rs64Light *first = (struct Rs64Light *)&gPauseMedalLights.first;
    struct Rs64Light *second = (struct Rs64Light *)&gPauseMedalLights.second;

    check(first->type == 1 && second->type == 1, "pause lights are directional");
    check(offsetof(struct PauseLightNode, dir) == offsetof(struct Rs64Light, dir), "pause lights: dir");
    check(offsetof(struct PauseLightNode, color) == offsetof(struct Rs64Light, color), "pause lights: colour");
    check(offsetof(struct PauseLightNode, range) == offsetof(struct Rs64Light, range), "pause lights: range");
    check(sizeof(struct PauseLightNode) >= sizeof(struct Rs64Light), "pause lights: size");
    check(first->next == second && second->prev == first, "pause lights are linked");
}

void rs64t_radar_marker_view(size_t *o);
void *rs64t_radar_register(u32 *item);

static void radar_marker_reads_dat_words(void) {
    size_t o[4];
    rs64t_radar_marker_view(o);
    check(o[0] == 0x10, "radar marker position");
    check(o[1] == 0x2C, "radar marker linked item word");
    check(o[2] == 0x30, "radar marker required boolean");
    check(o[3] == 0x44, "radar marker maximum count");
}

static void radar_marker_links_its_named_item(void) {
    static u32 item[0x18];
    void *target;
    item[0x2C / 4] = 0x50;
    item[0x50 / 4] = 0;
    __builtin_memcpy((u8 *)item + 0x50, "at1", 4);
    target = rs64t_radar_register(item);
    check(item[0x2C / 4] == (u32)(uintptr_t)target, "radar marker holds its linked item's address");
    check(item[0x30 / 4] == 0, "radar marker leaves the next word alone");
}

void rs64t_parse_triggers(u32 *list, s32 count);
extern struct UnkRegisteredObject *gRadarObjectiveMarkers[];
extern s16 gRadarObjectiveMarkerCount;

static void trigger_list_is_a_list_of_words(void) {
    static u32 first[0x18];
    static u32 second[0x18];
    static u32 list[2];
    ((u16 *)first)[0] = 0x3A;
    ((u16 *)second)[0] = 0x3A;
    list[0] = (u32)(uintptr_t)first;
    list[1] = (u32)(uintptr_t)second;
    rs64t_parse_triggers(list, 2);
    check(gRadarObjectiveMarkerCount == 2, "both radar markers registered");
    check((void *)gRadarObjectiveMarkers[0] == first && (void *)gRadarObjectiveMarkers[1] == second, "markers are the listed items");
}

void rs64t_spline_view(size_t *o);

static void spline_node_reads_dat_words(void) {
    static const size_t want[8] = {0x1C, 0x20, 0x24, 0x28, 0x2C, 0x40, 0x50, 0xD8};
    size_t o[8];
    int i;
    rs64t_spline_view(o);
    for (i = 0; i < 8; i++) {
        check(o[i] == want[i], "spline node field at its DAT offset");
    }
}

static void cockpit_part_takes_over_the_node_s_face_list(void) {
    static struct meshdef1 node;
    static struct facegroup group;
    static HudPt verts[4] = {{0, 0, 0, 0}, {10, 0, 0, 0}, {10, 10, 0, 0}, {0, 10, 0, 0}};
    static u8 part[0x48];
    u8 *nodePtr = (u8 *)&node;
    node.flags = 8;
    node.facegroup_pointer = &group;
    node.vertex_pointers[0] = (struct vertex *)verts;
    initCockpitPartFace(part, &nodePtr, 0);
    check(node.flags == 0x20000, "cockpit node flags: unhidden and marked");
    check((u8 *)group.face_offset == part + 0x20, "cockpit node draws the part's face");
    check(*(u16 *)(part + 0x2C) == 0 && *(u16 *)(part + 0x2E) == 1, "cockpit face corners from the node's vertices");
    check(*(u16 *)(part + 0x30) == 2 && *(u16 *)(part + 0x32) == 3, "cockpit face far corners from the node's vertices");
}

void rs64t_cockpit_view(size_t *o);
int rs64t_cockpit_timer_setter(void);

static void cockpit_views_its_mesh_and_messages_by_name(void) {
    size_t o[7];
    rs64t_cockpit_view(o);
    check(rs64t_cockpit_timer_setter(), "cockpit timer is set by name");
    check(o[0] == offsetof(struct MeshInstance, meshdef0[0].mtx), "cockpit model matrix is the mesh's first node matrix");
    check(o[1] == offsetof(struct MeshInstance, meshdef0), "cockpit draw node is the mesh's first node");
    check(o[2] >= o[3], "cockpit lights start after the cockpit's own fields");
    check(o[4] >= o[5], "cockpit context holds its lights");
    check(o[6] == 3 * sizeof(void *), "cockpit draw list is the fourth render list");
}

int rs64t_cockpit_nudge(f32 *sway);

static void cockpit_nudge_moves_the_sway(void) {
    f32 sway[2];
    int kept = rs64t_cockpit_nudge(sway);
    check(kept, "cockpit nudge leaves the player index alone");
    check(sway[0] == -0.005f && sway[1] == 0.005f, "cockpit nudge moves the sway");
}

void rs64t_trigger_list_view(size_t *o);

static void trigger_zones_read_the_dat_header_by_name(void) {
    size_t o[2];
    rs64t_trigger_list_view(o);
    check(o[0] == offsetof(struct dat_file_header, type7_ptrs) && o[1] == 4, "trigger zones are the type-7 list word");
}

struct MissionState gMissionState;
struct GameSettings gGameSettings;

static void hud_views_share_one_layout(void) {
    check(offsetof(struct PauseScreenHud, barTexId) == offsetof(struct HudState, barTexIds), "pause hud: bar texture");
    check(offsetof(struct PauseScreenHud, player) == offsetof(struct HudState, player), "pause hud: player");
    check(offsetof(struct PauseScreenHud, medal) == offsetof(struct HudState, medal), "pause hud: medal");
    check(offsetof(struct PauseScreenHud, medalModel) == offsetof(struct HudState, medalModel), "pause hud: medal model");
    check(offsetof(struct PauseScreenHud, dimState) == offsetof(struct HudState, dimState), "pause hud: dim state");
    check(offsetof(struct PauseScreenHud, objective_highlight_countdown) + sizeof(f32) <= offsetof(struct HudState, cockpit),
          "pause hud ends before the cockpit parts");
    check(sizeof(struct HudState) <= 0x4000, "hud fits its npc data block");
}

static void secondary_weapon_info_lands_in_the_hud(void) {
    static struct HudState hud;
    __builtin_memset(&hud, 0, sizeof(hud));
    gMissionState.secondaryWeapon = SECONDARY_WEAPON_BOMBS;
    setHudSecondaryWeaponInfo((struct HudContext *)&hud);
    check(hud.secondaryWeaponType == SECONDARY_WEAPON_TYPE_BOMB, "secondary weapon type in the hud");
}

static void health_indicator_writes_the_hud_colours(void) {
    static struct HudState hud;
    __builtin_memset(&hud, 0, sizeof(hud));
    hud.player = 0;
    hud.playerHealthPercentage = 1.0f;
    gPlayers[0].inner.currentHealth = 1.0f;
    gPlayers[0].inner.maxHealth = 1.0f;
    gPlayers[0].inner.advancedShieldTimer = 0.0f;
    updateHudHealthIndicator((struct HudContext *)&hud, 0.0f);
    check(hud.colors[2].a == 0xB9 && hud.colors[3].a == 0x5C, "health indicator colours in the hud");
    check(hud.playerHealthPercentage == 1.0f && hud.damageFlashTimer == 0.0f, "health indicator state in the hud");
}

u32 rs64t_radar_centre_st_word(void);

static void radar_map_st_pairs_read_as_words(void) {
    check(rs64t_radar_centre_st_word() == ((0x1020u << 16) | 0x1000u), "radar map s/t pair is one word, s high");
}

static void hud_render_payload_is_the_camera_pointer_list(void) {
    check(offsetof(struct PauseRenderCtx, meshList) == 3 * sizeof(void *), "hud payload: mesh list is the fourth pointer");
    check(offsetof(struct PauseRenderCtx, overlayList) == 4 * sizeof(void *), "hud payload: overlay list is the fifth pointer");
}

void rs64t_cockpit_accumulate(f32 *out);

static void cockpit_offsets_follow_the_craft_frame(void) {
    f32 out[3];
    rs64t_cockpit_accumulate(out);
    check(out[0] == 0.0f && out[1] == 2.0f && out[2] == 3.0f, "cockpit offsets turn with the craft's up and forward axes");
}

void rs64t_hud_cam_view(size_t *o);

static void hud_frame_reads_the_scene_camera(void) {
    size_t o[6];
    rs64t_hud_cam_view(o);
    check(o[0] == offsetof(struct SceneViewCamera, lateList), "HUD camera late list");
    check(o[1] == offsetof(struct SceneViewCamera, width), "HUD camera width");
    check(o[2] == offsetof(struct SceneViewCamera, height), "HUD camera height");
    check(o[3] == offsetof(struct SceneViewCamera, fov), "HUD camera fov");
    check(o[4] == offsetof(struct SceneViewCamera, farPlane), "HUD camera far plane");
    check(o[5] == offsetof(struct SceneViewCamera, mtx), "HUD camera matrix");
}

static void pause_menu_views_name_their_fields(void) {
    check(offsetof(struct PauseRenderTarget, unk04) == offsetof(struct SceneViewCamera, lights), "pause target lights");
    check(offsetof(struct PauseRenderTarget, uiHead) == offsetof(struct SceneViewCamera, lateList), "pause target late list");
    check(offsetof(struct PauseRenderTarget, width) == offsetof(struct SceneViewCamera, width), "pause target width");
    check(offsetof(struct PauseRenderTarget, height) == offsetof(struct SceneViewCamera, height), "pause target height");
    check(offsetof(struct PauseRenderTarget, depth) == offsetof(struct SceneViewCamera, nearPlane), "pause target depth is the near plane");
    check(offsetof(struct PauseMedalObj, mesh) == offsetof(struct MeshInstance, meshdef0), "pause medal node");
    check(offsetof(struct PauseMedalModel, light) == offsetof(struct meshdef1, unk10), "pause medal lights");
}

int rs64t_type1_waits(void);
size_t rs64t_script_cursor_kind(void);

static void scripted_actor_waits_and_name_message_by_name(void) {
    check(rs64t_type1_waits(), "an actor waits on its boolean or count index, not on the value byte");
    check(rs64t_script_cursor_kind() == 0x18, "the type-4 name message kind is at 0x18 as the wingman reads it");
}

int main(void) {
    scripted_actor_waits_and_name_message_by_name();
    pause_menu_views_name_their_fields();
    cockpit_offsets_follow_the_craft_frame();
    hud_frame_reads_the_scene_camera();
    hud_render_payload_is_the_camera_pointer_list();
    radar_map_st_pairs_read_as_words();
    pause_lights_read_as_scene_lights();
    radar_marker_reads_dat_words();
    radar_marker_links_its_named_item();
    trigger_list_is_a_list_of_words();
    spline_node_reads_dat_words();
    cockpit_part_takes_over_the_node_s_face_list();
    cockpit_views_its_mesh_and_messages_by_name();
    cockpit_nudge_moves_the_sway();
    trigger_zones_read_the_dat_header_by_name();
    hud_views_share_one_layout();
    secondary_weapon_info_lands_in_the_hud();
    health_indicator_writes_the_hud_colours();
    if (failures != 0) {
        return 1;
    }
    printf("test_game_hud: ok\n");
    return 0;
}
