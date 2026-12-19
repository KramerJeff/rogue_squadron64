#include "mission_overlay/tow_cable.c"

int rs64t_tow_segment_matrix(void) {
    static struct TowCableSegment seg;
    return (void *)towSegmentMeshMtx(&seg) == (void *)seg.mesh.meshdef0[0].mtx;
}
