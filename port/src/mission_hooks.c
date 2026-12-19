#include "mission_hooks.h"

static int complete_at;

int rs64_complete_mission_parse(const char *arg) {
    int n = 0;
    const char *p;
    if (arg[0] == '\0') {
        return 0;
    }
    for (p = arg; *p != '\0'; p++) {
        if (*p < '0' || *p > '9') {
            return 0;
        }
        n = n * 10 + (*p - '0');
        if (n > 1000000) {
            return 0;
        }
    }
    if (n < 1) {
        return 0;
    }
    complete_at = n;
    return 1;
}

int rs64_complete_mission_due(int frame) {
    if (complete_at == 0 || frame < complete_at) {
        return 0;
    }
    complete_at = 0;
    return 1;
}

static int fixed_step;

void rs64_fixed_step_set(int on) {
    fixed_step = on != 0;
}

int rs64_fixed_step(void) {
    return fixed_step;
}
