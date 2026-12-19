#include "main/random_effect_npcs.c"

extern u8 rs64t_spawn_copy[0x40];

int rs64t_colored_effect_takes_a_position(void) {
    f32 pos[3] = { 1.0f, 2.0f, 3.0f };
    ColorFxParams *p = (ColorFxParams *)rs64t_spawn_copy;

    ((void (*)(f32 *, f32))spawnRandomScaleColoredEffectAltVariant)(pos, 0.5f);
    return p->pos == pos && p->color == NULL && p->scale == 0.5f * 0.4f && p->finalScale == 0.5f * 0.85f &&
           p->variant == 0;
}
