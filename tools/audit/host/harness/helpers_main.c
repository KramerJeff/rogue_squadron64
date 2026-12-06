/* Helper checks: string_utils.c, cheat_codes_crc.c, random_numbers.c, math_vec_trig.c, vec3_matrix_utils.c.
 *
 *   helpers_harness <suite>
 *
 * suites: strings, crc, rng, math, strncat-bound, math-ub (see harness/helpers_glue.c). Prints RESULT lines and
 * a final "RESULT helpers <suite> done <n> failed". */
#include <stdio.h>
#include <string.h>

#include "host_util.h"

int glue_strings(void);
int glue_strncat_bound(void);
int glue_crc(void);
int glue_rng(void);
int glue_math(void);
int glue_math_ub(void);

int main(int argc, char **argv) {
    static const struct {
        const char *name;
        int (*fn)(void);
    } suites[] = {
        {"strings", glue_strings}, {"strncat-bound", glue_strncat_bound}, {"crc", glue_crc},
        {"rng", glue_rng},         {"math", glue_math},                   {"math-ub", glue_math_ub},
    };
    unsigned i;

    if (argc < 2) {
        fprintf(stderr, "usage: %s suite\n", argv[0]);
        return 2;
    }
    for (i = 0; i < sizeof(suites) / sizeof(suites[0]); i++) {
        if (strcmp(argv[1], suites[i].name) == 0) {
            int n = suites[i].fn();

            printf("RESULT helpers %s done %d failed\n", argv[1], n);
            return 0;
        }
    }
    fprintf(stderr, "unknown suite %s\n", argv[1]);
    return 2;
}
