#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "recomp_runtime.h"
#include "recomp_funcs.h"

#define BUF 0x80100000u
#define MAX_SIZE 4096

void decrypt_ns_hmt(uint8_t *buf, int32_t size, uint32_t key);

static uint32_t ror8(uint32_t k) {
    return (k >> 8) | (k << 24);
}

static void encrypt(uint8_t *buf, int32_t size, uint32_t key) {
    int32_t i;
    for (i = 0; i < size; i++) {
        uint8_t c = buf[i] ^ (uint8_t)key;
        buf[i] = c;
        key = ror8(key) + c;
    }
}

static int compare(int *checks) {
    static uint8_t plain[MAX_SIZE];
    static uint8_t native[MAX_SIZE];
    int bad = 0;
    int t;
    for (t = 0; t < 600; t++) {
        recomp_context ctx;
        int32_t size = t < 4 ? t + 1 : 1 + rand() % MAX_SIZE;
        uint32_t key = t % 3 == 0 ? 0 : t % 3 == 1 ? 0xFFFFFFFFu : ((uint32_t)rand() << 16) ^ (uint32_t)rand();
        int32_t i;
        if (t > 20) {
            key = ((uint32_t)rand() << 17) ^ ((uint32_t)rand() << 3) ^ (uint32_t)rand();
        }
        for (i = 0; i < size; i++) {
            plain[i] = (uint8_t)rand();
            rs64_recomp_store8(BUF + (uint32_t)i, plain[i]);
        }
        memcpy(native, plain, (size_t)size);
        decrypt_ns_hmt(native, size, key);
        rs64_recomp_init(&ctx);
        ctx.r4 = rs64_recomp_addr(BUF);
        ctx.r5 = (gpr)(int64_t)size;
        ctx.r6 = (gpr)(int64_t)(int32_t)key;
        recomp_decrypt_ns_hmt(rs64_recomp_rdram, &ctx);
        for (i = 0; i < size; i++) {
            if (rs64_recomp_load8(BUF + (uint32_t)i) != native[i]) {
                if (bad < 5) {
                    fprintf(stderr, "decrypt_ns_hmt size %d key %08X byte %d: original %02X, native %02X\n", size, key, i,
                            rs64_recomp_load8(BUF + (uint32_t)i), native[i]);
                }
                bad++;
                break;
            }
        }
        (*checks)++;
    }
    return bad;
}

static int empty_sizes(void) {
    uint8_t buf[64];
    int32_t sizes[] = { 0, -1, -4096 };
    unsigned s;
    int i;
    for (s = 0; s < sizeof(sizes) / sizeof(sizes[0]); s++) {
        memset(buf, 0xA5, sizeof(buf));
        decrypt_ns_hmt(buf + 16, sizes[s], 0x12345678u);
        for (i = 0; i < 64; i++) {
            if (buf[i] != 0xA5) {
                fprintf(stderr, "FAIL decrypt_ns_hmt size %d wrote byte %d\n", sizes[s], i - 16);
                return 1;
            }
        }
    }
    return 0;
}

static int round_trip(void) {
    static uint8_t plain[MAX_SIZE];
    static uint8_t buf[MAX_SIZE];
    int t;
    for (t = 0; t < 200; t++) {
        int32_t size = 1 + rand() % MAX_SIZE;
        uint32_t key = ((uint32_t)rand() << 16) ^ (uint32_t)rand();
        int32_t i;
        for (i = 0; i < size; i++) {
            plain[i] = (uint8_t)rand();
        }
        memcpy(buf, plain, (size_t)size);
        encrypt(buf, size, key);
        decrypt_ns_hmt(buf, size, key);
        if (memcmp(buf, plain, (size_t)size) != 0) {
            fprintf(stderr, "FAIL decrypt_ns_hmt does not undo encrypt (size %d key %08X)\n", size, key);
            return 1;
        }
    }
    return 0;
}

int main(void) {
    int checks = 0;
    int bad;
    srand(1999);
    if (empty_sizes() != 0 || round_trip() != 0) {
        return 1;
    }
    bad = compare(&checks);
    if (bad != 0) {
        fprintf(stderr, "FAIL decrypt_ns_hmt: %d of %d buffers differ from the original\n", bad, checks);
        return 1;
    }
    printf("difftest_decrypt_ns_hmt: ok (%d buffers)\n", checks);
    return 0;
}
