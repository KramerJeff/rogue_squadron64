#include "main/resource_tracking.c"

#include <stddef.h>

void rs64t_env_map_view(size_t *o) {
    o[0] = offsetof(struct OverlayMeshModel, flags);
    o[1] = offsetof(struct OverlayMeshModel, mesh);
    o[2] = offsetof(struct OverlayMeshModel, positions);
    o[3] = offsetof(struct OverlayMeshModel, normals);
    o[4] = offsetof(struct OverlayFaceMesh, faces);
    o[5] = offsetof(struct OverlayFaceMesh, faceCount);
}

static void *freed[4];
static int freedCount;

void rs_free(void *p) {
    if (freedCount < 4) {
        freed[freedCount] = p;
    }
    freedCount++;
}

int rs64t_env_map_frees_rest_positions(void) {
    static struct AnimTexState state;
    static struct NpcContext npc;
    static u8 restA[0x80];
    static u8 restB[0x80];
    __builtin_memset(&state, 0, sizeof(state));
    state.engineRestPositions[0] = (struct ListSpacingEntry *)restA;
    state.engineRestPositions[1] = (struct ListSpacingEntry *)restB;
    npc.ctx = (void *)&state;
    freedCount = 0;
    attachedMeshOverlayNpcHandler(&npc, 2, NULL);
    return freedCount == 2 && freed[0] == restA && freed[1] == restB;
}

#include <sys/mman.h>

s32 rs_strcmp(char *a, char *b) {
    while (*a != 0 && *a == *b) {
        a++;
        b++;
    }
    return (u8)*a - (u8)*b;
}

int rs64t_env_map_reads_a_high_model(void) {
    static struct AnimTexState state;
    u8 *page = mmap(NULL, 4096, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    struct MeshInstance *model = (struct MeshInstance *)page;
    struct object_entry *entry = (struct object_entry *)(page + 256);

    if (page == MAP_FAILED || (uintptr_t)page < 0x100000000ULL) {
        return -1;
    }
    __builtin_memcpy(entry->object_name, "probe", 6);
    model->object_entry = entry;
    state.craftType = 0;
    ((void (*)(void *, struct AnimTexState *, u16))setupCraftEnvMapAndEngineNodes)(model, &state, 0);
    munmap(page, 4096);
    return state.craftType == -1;
}

static u32 envFace[10];
static s16 envVerts[1][4];
static s16 envNormals[1][4] = { { 0, 100, 0, 0 } };

static void build_env_face(void) {
    __builtin_memset(envFace, 0, sizeof(envFace));
    envFace[0] = 4;
    envFace[1] = (40u << 22) | (12u << 16) | 0x140 | 7;
    envVerts[0][0] = envVerts[0][1] = envVerts[0][2] = 0;
}

static int env_uv_ok(u32 w, f32 scale) {
    u32 u = w >> 16;
    u32 v = w & 0xFFFF;
    return u > (u32)(scale * 0.55f * 4096.0f) && u < (u32)(scale * 0.56f * 4096.0f) && v > (u32)(scale * 0.10f * 4096.0f) &&
           v < (u32)(scale * 0.11f * 4096.0f);
}

int rs64t_env_map_uv_words(void) {
    static struct OverlayFaceMesh mesh;
    static struct OverlayMeshModel model;
    Mat4x3 mtx = { { 1, 0, 0 }, { 0, 1, 0 }, { 0, 0, 1 }, { 0, 0, 0 } };
    f32 eye[3] = { -0.5f, 0.0f, -1.0f };
    build_env_face();
    mesh.faces = envFace;
    mesh.faceCount = 1;
    model.mesh = &mesh;
    model.positions = envVerts;
    model.normals = envNormals;
    computeEnvMapUvs(&model, &mtx[0][0], eye);
    return env_uv_ok(envFace[7], 4.0f) && env_uv_ok(envFace[9], 4.0f);
}
