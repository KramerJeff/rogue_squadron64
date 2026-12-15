#include "PR/ultratypes.h"
#include <stdio.h>

int bcmp(const void *a, const void *b, int n);
void bzero(void *p, int n);

int main(void) {
    unsigned char a[8] = {1, 2, 3, 4, 5, 6, 7, 8};
    unsigned char b[8] = {1, 2, 3, 4, 5, 6, 7, 9};
    int failures = 0;
    if (bcmp(a, b, 7) != 0) {
        fprintf(stderr, "FAIL equal prefix\n");
        failures++;
    }
    if (bcmp(a, b, 8) == 0) {
        fprintf(stderr, "FAIL differing byte\n");
        failures++;
    }
    bzero(a + 2, 4);
    if (a[1] != 2 || a[2] != 0 || a[5] != 0 || a[6] != 7) {
        fprintf(stderr, "FAIL bzero range\n");
        failures++;
    }
    return failures != 0;
}
