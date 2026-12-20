int bcmp(const void *a, const void *b, int n) {
    const unsigned char *x = a;
    const unsigned char *y = b;
    int i;
    for (i = 0; i < n; i++) {
        if (x[i] != y[i]) {
            return 1;
        }
    }
    return 0;
}

void bzero(void *p, int n) {
    unsigned char *q = p;
    int i;
    for (i = 0; i < n; i++) {
        q[i] = 0;
    }
}
