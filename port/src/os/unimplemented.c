#include <stdio.h>
#include <stdlib.h>

#include "os_internal.h"

void rs64_unimplemented(const char *name) {
    fprintf(stderr, "unimplemented: %s\n", name);
    fflush(stderr);
    exit(3);
}
