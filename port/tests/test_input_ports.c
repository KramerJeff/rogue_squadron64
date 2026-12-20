#include <stdio.h>
#include <string.h>

#include "../src/input/input.h"

static int failures;

static void check(int ok, const char *what) {
    if (!ok) {
        fprintf(stderr, "FAIL: %s\n", what);
        failures++;
    }
}

static Rs64PadId pad(const char *name, int vendor, int product) {
    Rs64PadId p;
    memset(&p, 0, sizeof(p));
    snprintf(p.name, sizeof(p.name), "%s", name);
    p.vendor = vendor;
    p.product = product;
    return p;
}

static void test_builtin_controls_win_port0(void) {
    int builtin[2] = {0, 1};
    check(rs64_input_pick_port0(builtin, 2) == 1, "built-in at index 1 beats a Bluetooth pad at 0");
}

static void test_first_pad_when_no_builtin(void) {
    int builtin[2] = {0, 0};
    check(rs64_input_pick_port0(builtin, 2) == 0, "no built-in controls: the first pad");
}

static void test_no_pads_gives_none(void) {
    check(rs64_input_pick_port0(NULL, 0) == -1, "no pads: no port 0");
}

static void test_builtin_alone(void) {
    int builtin[1] = {1};
    check(rs64_input_pick_port0(builtin, 1) == 0, "built-in controls alone are port 0");
}

static void test_match_by_vendor_and_product(void) {
    Rs64PadId internal[1];
    Rs64PadId p = pad("Some Other Name", 0x1234, 0x5678);
    internal[0] = pad("Thor Controller", 0x1234, 0x5678);
    check(rs64_input_is_builtin(&p, internal, 1), "same vendor and product is built-in");
}

static void test_match_by_name(void) {
    Rs64PadId internal[1];
    Rs64PadId p = pad("Thor Controller", 0, 0);
    internal[0] = pad("Thor Controller", 0, 0);
    check(rs64_input_is_builtin(&p, internal, 1), "same name is built-in");
}

static void test_external_pad_does_not_match(void) {
    Rs64PadId internal[1];
    Rs64PadId p = pad("Xbox Wireless Controller", 0x045e, 0x0b13);
    internal[0] = pad("Thor Controller", 0x1234, 0x5678);
    check(!rs64_input_is_builtin(&p, internal, 1), "a different pad is not built-in");
    check(!rs64_input_is_builtin(&p, internal, 0), "with no internal devices nothing is built-in");
}

static void test_zero_ids_and_empty_names_never_match(void) {
    Rs64PadId internal[1];
    Rs64PadId p = pad("", 0, 0);
    internal[0] = pad("", 0, 0);
    check(!rs64_input_is_builtin(&p, internal, 1), "zero ids and empty names prove nothing");
}

int main(void) {
    test_builtin_controls_win_port0();
    test_first_pad_when_no_builtin();
    test_no_pads_gives_none();
    test_builtin_alone();
    test_match_by_vendor_and_product();
    test_match_by_name();
    test_external_pad_does_not_match();
    test_zero_ids_and_empty_names_never_match();
    if (failures != 0) {
        return 1;
    }
    printf("test_input_ports: ok\n");
    return 0;
}
