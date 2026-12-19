#include <stdio.h>

#include "../src/mission_hooks.h"

static int failures;

static void check(int ok, const char *what) {
    if (!ok) {
        fprintf(stderr, "FAIL %s\n", what);
        failures++;
    }
}

int main(void) {
    int i;
    int fired = 0;
    check(!rs64_fixed_step(), "fixed step off by default");
    rs64_fixed_step_set(1);
    check(rs64_fixed_step(), "fixed step on after set");
    rs64_fixed_step_set(0);
    check(!rs64_fixed_step(), "fixed step off again");
    for (i = 0; i < 2000; i += 7) {
        fired |= rs64_complete_mission_due(i);
    }
    check(!fired, "unset never fires");
    check(!rs64_complete_mission_parse("0"), "0 rejected");
    check(!rs64_complete_mission_parse("-1"), "negative rejected");
    check(!rs64_complete_mission_parse("x"), "non-number rejected");
    check(!rs64_complete_mission_parse(""), "empty rejected");
    check(!rs64_complete_mission_parse("3x"), "trailing text rejected");
    check(!rs64_complete_mission_parse("1000001"), "too large rejected");
    check(!rs64_complete_mission_parse("99999999999999999999"), "overflow rejected");
    check(!rs64_complete_mission_due(1000000), "rejected values change nothing");
    check(rs64_complete_mission_parse("300"), "300 parses");
    check(!rs64_complete_mission_due(299), "not due before the frame");
    check(rs64_complete_mission_due(300), "due at the frame");
    check(!rs64_complete_mission_due(301), "fires once");
    check(!rs64_complete_mission_due(5000), "stays fired");
    check(rs64_complete_mission_parse("300"), "300 parses again");
    check(!rs64_complete_mission_due(240), "not due at 240");
    check(rs64_complete_mission_due(360), "a jump past the frame fires");
    check(!rs64_complete_mission_due(420), "the jump fires once");
    check(rs64_complete_mission_parse("1000000"), "1000000 parses");
    check(rs64_complete_mission_parse("1"), "1 parses");
    check(rs64_complete_mission_due(1), "due at 1");
    if (failures != 0) {
        return 1;
    }
    printf("test_mission_hooks: ok\n");
    return 0;
}
