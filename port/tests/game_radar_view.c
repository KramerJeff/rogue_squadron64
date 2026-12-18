#include "mission_overlay/radar_display.c"

#include <stddef.h>

static u8 radarTarget[0x20];

void *getLevelDatItemByName(char *name) {
    if (name[0] == 'a' && name[1] == 't' && name[2] == '1' && name[3] == 0) {
        return radarTarget;
    }
    return NULL;
}

void rs64t_radar_marker_view(size_t *o) {
    o[0] = offsetof(struct UnkRegisteredObject, pos);
    o[1] = offsetof(struct UnkRegisteredObject, linkedItem);
    o[2] = offsetof(struct UnkRegisteredObject, reqBool);
    o[3] = offsetof(struct UnkRegisteredObject, maxCount);
}

void *rs64t_radar_register(u32 *item) {
    gRadarObjectiveMarkerCount = 0;
    registerRadarObjectiveMarker((struct UnkRegisteredObject *)item);
    return radarTarget;
}

u32 rs64t_radar_centre_st_word(void) {
    static struct Radar radar;
    f32 craft[3] = {0.5f, 0.0f, 0.0f};

    updateRadarMapTexCoords(&radar, craft, 1.0f, 0.0f, 1.0f);
    return *(u32 *)((u8 *)&((struct RadarFaceView *)radar.faces)[8] + offsetof(struct RadarFaceView, tc));
}
