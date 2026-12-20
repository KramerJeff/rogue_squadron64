#include "main/terrain_grid_raster.c"

#include <stddef.h>

void rs64t_grid_raster_view(size_t *o) {
    o[0] = offsetof(struct GridMesh, face) + offsetof(struct GridFace, posX);
    o[1] = offsetof(struct GridMesh, face) + offsetof(struct GridFace, lod);
    o[2] = offsetof(struct GridMesh, face) + offsetof(struct GridFace, blend);
    o[3] = offsetof(struct GridMesh, flags);
}
