#include <stdlib.h>
#include <string.h>

#include "exit_at.h"

int rs64_exit_at_parse(struct Rs64ExitAt *e, const char *arg) {
    const char *hash = strchr(arg, '#');
    const char *plus = strchr(arg, '+');
    const char *end_name = arg + strlen(arg);
    char *end;
    unsigned long count;

    if (hash != NULL && (plus == NULL || hash < plus)) {
        end_name = hash;
    } else if (plus != NULL) {
        end_name = plus;
        hash = NULL;
    }
    e->name = arg;
    e->len = (size_t)(end_name - arg);
    e->count = 1;
    e->seen = 0;
    e->seconds = 0.0;
    if (hash != NULL) {
        if (hash[1] < '0' || hash[1] > '9') {
            return 0;
        }
        count = strtoul(hash + 1, &end, 10);
        if (count == 0 || count > 1000000 || (*end != '\0' && *end != '+')) {
            return 0;
        }
        e->count = (unsigned)count;
    }
    if (plus != NULL) {
        e->seconds = strtod(plus + 1, &end);
        if (plus[1] == '\0' || *end != '\0' || !(e->seconds > 0)) {
            return 0;
        }
    }
    return e->len != 0;
}

int rs64_exit_at_hit(struct Rs64ExitAt *e, const char *name) {
    if (e->name == NULL || strlen(name) != e->len || strncmp(e->name, name, e->len) != 0) {
        return 0;
    }
    e->seen++;
    return e->seen == e->count;
}
