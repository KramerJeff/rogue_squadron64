#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>

#include "rs64_native.h"

#define FN_TAG 0xF0000000u
#define FN_MAX 256

static void *fns[FN_MAX];
static unsigned int count;

unsigned int rs64_fn_handle(void *fn) {
    unsigned int i;
    if (fn == NULL) {
        return 0;
    }
    for (i = 0; i < count; i++) {
        if (fns[i] == fn) {
            return FN_TAG | (i + 1);
        }
    }
    if (count == FN_MAX) {
        fprintf(stderr, "rs64: function handle table full\n");
        abort();
    }
    fns[count++] = fn;
    return FN_TAG | count;
}

void *rs64_fn_ptr(unsigned int handle) {
    unsigned int i = handle & ~FN_TAG;
    if ((handle & FN_TAG) != FN_TAG || i == 0 || i > count) {
        return NULL;
    }
    return fns[i - 1];
}
