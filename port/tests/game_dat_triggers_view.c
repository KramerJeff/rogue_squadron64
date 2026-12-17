#include "mission_overlay/dat_event_triggers.c"

#include <stddef.h>

static u16 triggerPlayerZones[0x40];

u16 *getPlayerRecordTargetBuffer(s32 player) {
    return triggerPlayerZones;
}

void rs64t_parse_triggers(u32 *list, s32 count) {
    parseDatEventTriggers(list, count);
}

void rs64t_trigger_list_view(size_t *o) {
    o[0] = offsetof(DatObjectList, objs);
    o[1] = sizeof(((DatObjectList *)0)->objs);
}
