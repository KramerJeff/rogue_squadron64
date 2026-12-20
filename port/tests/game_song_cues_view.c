#include "mission_overlay/song_slots_cues.c"

#include <stddef.h>

void rs64t_song_cues_view(size_t *o) {
    o[0] = offsetof(struct SceneDat, count);
    o[1] = offsetof(struct SceneDat, items);
    o[2] = sizeof(((struct SceneDat *)0)->items);
}
