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
