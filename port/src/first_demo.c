#include "first_demo.h"

static int first = -1;

int rs64_first_demo(int current) {
    int pick = first;
    first = -1;
    return pick < 0 ? current : pick;
}

int rs64_first_demo_parse(const char *arg) {
    if (arg[0] < '0' || arg[0] > '5' || arg[1] != '\0') {
        return 0;
    }
    first = arg[0] - '0';
    return 1;
}
