#ifndef RS64_EXIT_AT_H
#define RS64_EXIT_AT_H

#include <stddef.h>

struct Rs64ExitAt {
    const char *name;
    size_t len;
    unsigned count;
    unsigned seen;
    double seconds;
};

int rs64_exit_at_parse(struct Rs64ExitAt *e, const char *arg);
int rs64_exit_at_hit(struct Rs64ExitAt *e, const char *name);

#endif
