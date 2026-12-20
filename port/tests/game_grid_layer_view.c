#include "main/grid_layer.c"

#include <stddef.h>

void rs64t_grid_layer_view(size_t *o) {
    o[0] = offsetof(GridVariantSrc, lod);
    o[1] = offsetof(GridVariantSrc, heights);
    o[2] = offsetof(GridVariantSrc, colors);
    o[3] = offsetof(GridVariantSrc, flags);
    o[4] = offsetof(LblCell, colors);
    o[5] = offsetof(LblCell, flags);
}
