#include "mission_overlay/object_orientation_steering.c"

unsigned long rs64t_query_probe(void) {
    return sizeof(struct ProbeQueryMsg);
}
