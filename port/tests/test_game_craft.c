#include "mission_overlay/player_craft_physics.c"

#include <stddef.h>
#include <stdio.h>

#include "mission_overlay/craft_animation_slots.h"

static int failures;
static s32 lastPakPort = -1;
static s32 terrainSamples;

static void check(int ok, const char *what) {
    if (!ok) {
        fprintf(stderr, "FAIL %s\n", what);
        failures++;
    }
}

struct player_struct gPlayers[4];
u32 gMissionMode;
u32 gMissionEventRequests;
u8 gDyingPlayerIndex;

void stopAllRumbleEffects(void) {
}

s32 clearControllerPakPresence(u8 port) {
    lastPakPort = port;
    return 0;
}

void orthonormalizeFrame(f32 (*m)[3]) {
}

f32 sampleTerrainHeightAtWorldXz(f32 x, f32 z, void *a, f32 *out) {
    terrainSamples++;
    out[1] = 100.0f;
    return 100.0f;
}

void rs64t_craft_anim_view(size_t *o);
void rs64t_craft_anim_request(u8 mode);
u8 rs64t_craft_glow_quads(s16 *center);
f32 rs64t_craft_glow_prev_speed(void);
void tickCraftAnimationSlot(u8 slot, f32 dt);

void *calloc(unsigned long n, unsigned long size);

void *rs_malloc(u32 size, u16 flags) {
    return calloc(1, size);
}

struct GlowModel {
    struct meshdef1 mesh;
    struct facegroup group;
    u32 face[6];
    s16 verts[4][4];
    struct {
        void *mesh;
        u8 name[8];
    } nodes[2];
};

static struct GlowModel glowModel;
static s32 trailCalls;
static u16 trailNpc;
static char *trailName;
static u8 *trailColor;

struct UnkModelChildNode *findModelChildNodeByName(struct MeshInstance *mesh, u8 *name) {
    return (struct UnkModelChildNode *)&glowModel.nodes[0];
}

u16 spawnAttachPointTrailNpc(u16 npc, f32 halfWidth, s32 lifetime, char *attachName, u8 attachIdx, void *color,
                             u8 directTarget) {
    trailCalls++;
    trailNpc = npc;
    trailName = attachName;
    trailColor = color;
    return 7;
}

enum Level gCurrentLevel = 1;

u8 areXwingSFoilsOpen(u8 player) {
    return 1;
}

void sendSlotActionTwelve(u16 npc) {
}

f32 vec3Dot(Vec3f a, Vec3f b) {
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
}

void vec3Cross(Vec3f out, Vec3f a, Vec3f b) {
    out[0] = 0.0f;
    out[1] = 0.0f;
    out[2] = 1.0f;
}

void quatFromAxisAngleSafe(Vec4f q, Vec3f axis, f32 angle) {
    q[0] = 0.0f;
    q[1] = 0.0f;
    q[2] = 0.0f;
    q[3] = 1.0f;
}

void rotateVec3ByQuat(Vec4f q, Vec3f in, Vec3f out) {
    out[0] = in[0];
    out[1] = in[1];
    out[2] = in[2];
}

static void glow_views_follow_the_mesh(void) {
    size_t o[5];
    rs64t_craft_anim_view(o);
    check(o[0] == offsetof(struct meshdef1, flags), "glow node flags");
    check(o[1] == offsetof(struct meshdef1, facegroup_pointer), "glow node face group");
    check(o[2] == offsetof(struct meshdef1, vertex_pointers), "glow node vertices");
    check(o[3] == offsetof(struct facegroup, face_offset), "glow mesh faces");
    check(o[4] == offsetof(struct facegroup, face_count), "glow mesh face count");
}

static CraftAnimEntry trailEntries[1] = { { "eng_a", 0, 0x11, { 0 }, 1.0f, 1.0f } };
static CraftAnimList trailList = { 1, { 0 }, trailEntries };

static void engine_glow_and_trails_read_the_craft(void) {
    struct inner_player_struct *craft = &gPlayers[0].inner;
    s16 center[3];
    int i;
    static const s16 v[4][3] = { { 0, 0, 0 }, { 8, 0, 0 }, { 8, 4, 0 }, { 0, 4, 8 } };

    __builtin_memset(&glowModel, 0, sizeof(glowModel));
    glowModel.face[1] = (6u << 24) | (4u << 18);
    ((u16 *)&glowModel.face[4])[0] = 0;
    ((u16 *)&glowModel.face[4])[1] = 1;
    ((u16 *)&glowModel.face[5])[0] = 2;
    ((u16 *)&glowModel.face[5])[1] = 3;
    for (i = 0; i < 4; i++) {
        glowModel.verts[i][0] = v[i][0];
        glowModel.verts[i][1] = v[i][1];
        glowModel.verts[i][2] = v[i][2];
    }
    glowModel.group.face_offset = (struct face *)glowModel.face;
    glowModel.group.face_count = 1;
    glowModel.mesh.facegroup_pointer = &glowModel.group;
    glowModel.mesh.vertex_pointers[0] = (struct vertex *)glowModel.verts;
    glowModel.nodes[0].mesh = &glowModel.mesh;
    __builtin_memset(craft, 0, sizeof(*craft));
    craft->craftType = 0;
    craft->npcSlot = 0x42;
    craft->flightParams[7] = 3.5f;
    allocateCraftAnimationStateForSlot(craft, 0, &trailList);
    check(rs64t_craft_glow_quads(center) == 2, "an X-wing has two engine glow quads");
    check(center[0] == 4 && center[1] == 2 && center[2] == 2, "glow quad centre");
    check(rs64t_craft_glow_prev_speed() == 3.5f, "glow starts from the craft speed");
    trailCalls = 0;
    rs64t_craft_anim_request(1);
    tickCraftAnimationSlot(0, 0.0f);
    check(trailCalls == 1, "one thrust trail");
    check(trailNpc == 0x42, "the trail follows the craft's NPC slot");
    check(trailName == trailEntries[0].attachName, "the trail names the attach point");
    check(trailColor != NULL && trailColor[0] == 0xFF && trailColor[1] == 0x32 && trailColor[2] == 0x32 &&
              trailColor[3] == 0x55, "the thrust colour is red with alpha 0x55");
}

static void craft_matrices_are_the_players_craft_matrices(void) {
    int i;
    for (i = 0; i < 4; i++) {
        check((void *)&gPlayerCraftMatrices[i].mtx == (void *)&gPlayers[i].inner.craftMatrix,
              "gPlayerCraftMatrices[i] is gPlayers[i].inner.craftMatrix");
    }
}

static void state_flags_half_is_the_word_high_half(void) {
    union PlayerFlagWord w;
    w.word = 0;
    w.flags = 0x38;
    check(w.word == 0x380000, "stateFlags.flags is the high half of stateFlags.word");
}

static void crashed_craft_reads_its_own_flags(void) {
    struct inner_player_struct *craft = &gPlayers[1].inner;
    gMissionMode = 0;
    gDyingPlayerIndex = 0xFF;
    craft->playerIndex = 1;
    craft->stateTimer = 0.0f;
    craft->currentHealth = 5.0f;
    craft->stateFlags.word = 0;
    craft->stateFlags.flags = 0x20;
    terrainSamples = 0;
    updateCrashedCraft(craft, 0.1f);
    check(craft->currentHealth == 5.0f && terrainSamples == 0, "a crashed craft already burning stays as it is");

    craft->stateFlags.flags = 0;
    craft->stateTimer = 0.0f;
    gDyingPlayerIndex = 0xFF;
    updateCrashedCraft(craft, 0.1f);
    check(craft->currentHealth == 0.0f, "a crashed craft starts burning");
    check(gDyingPlayerIndex == 1, "the dying player is the craft's player index");
}

static void rumble_setup_names_the_player_port(void) {
    struct inner_player_struct *craft = &gPlayers[2].inner;
    craft->playerIndex = 2;
    lastPakPort = -1;
    initPlayerRumblePatterns(craft);
    check(lastPakPort == 2, "rumble setup clears the player's own port");
}

static void scene_objects_read_the_dat_header_by_name(void) {
    check(offsetof(struct SceneObjectList, items) == offsetof(struct dat_file_header, type0_ptrs), "scene objects are the type-0 list");
    check(sizeof(((struct SceneObjectList *)0)->items) == 4, "scene object list is a word");
}

int main(void) {
    craft_matrices_are_the_players_craft_matrices();
    scene_objects_read_the_dat_header_by_name();
    state_flags_half_is_the_word_high_half();
    crashed_craft_reads_its_own_flags();
    rumble_setup_names_the_player_port();
    glow_views_follow_the_mesh();
    engine_glow_and_trails_read_the_craft();
    if (failures != 0) {
        return 1;
    }
    printf("test_game_craft: ok\n");
    return 0;
}
