#include "mission_overlay/scripted_actor_effects.c"

#include <stddef.h>

void rs64t_spline_view(size_t *o) {
    o[0] = offsetof(struct UnkType1Src, unk1C);
    o[1] = offsetof(struct UnkType1Src, unk20);
    o[2] = offsetof(struct UnkType1Src, length);
    o[3] = offsetof(struct UnkType1Src, eventCount);
    o[4] = offsetof(struct UnkType1Src, events);
    o[5] = offsetof(struct UnkType1Src, addCountIdx);
    o[6] = offsetof(struct UnkType1Src, unk50);
    o[7] = offsetof(struct UnkType1Src, cmdTableOffset);
}
