#include "main/grid_cell_mesh.c"

#include <stddef.h>

void rs64t_grid_mesh_view(size_t *o) {
    o[0] = offsetof(GridCell, lod);
    o[1] = offsetof(GridCell, heights);
    o[2] = offsetof(GridCell, colors);
    o[3] = offsetof(GridCell, litColors);
    o[4] = sizeof(GridCell);
    o[5] = offsetof(GridCell, flags);
}
