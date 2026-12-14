#include "gfx.h"

void rs64_gfx_frame_reset(Rs64GfxFrame *f) {
    f->vertex_count = 0;
    f->draw_count = 0;
    f->texture_count = 0;
    f->cimg = 0;
    f->width = 0;
    f->height = 0;
    f->commands = 0;
    f->unknown = 0;
    f->errors = 0;
}
