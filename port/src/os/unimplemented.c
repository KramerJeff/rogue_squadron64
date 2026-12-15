#include <stdio.h>
#include <stdlib.h>

#include "os_internal.h"
#include "rs64_native.h"

void rs64_unimplemented(const char *name) {
    fprintf(stderr, "unimplemented: %s\n", name);
    fflush(stderr);
    rs64_exit(3);
}
