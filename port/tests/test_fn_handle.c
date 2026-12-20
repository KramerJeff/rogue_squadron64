#include <stdint.h>
#include <stdio.h>

#include "rs64_native.h"

static int failures;

static void check(int ok, const char *what) {
    if (!ok) {
        fprintf(stderr, "FAIL %s\n", what);
        failures++;
    }
}

static int alpha(void) {
    return 1;
}

static int beta(void) {
    return 2;
}

int main(void) {
    unsigned int a = rs64_fn_handle((void *)alpha);
    unsigned int b = rs64_fn_handle((void *)beta);
    check(a != 0 && b != 0 && a != b, "distinct non-zero handles");
    check(rs64_fn_handle((void *)alpha) == a, "same function gives same handle");
    check(rs64_fn_ptr(a) == (void *)alpha && rs64_fn_ptr(b) == (void *)beta, "handles map back");
    check(rs64_fn_handle(NULL) == 0 && rs64_fn_ptr(0) == NULL, "null maps to zero");
    check(rs64_fn_ptr(0x12345) == NULL, "unknown handle maps to null");
    return failures != 0;
}
