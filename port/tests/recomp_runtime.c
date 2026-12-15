#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "recomp_runtime.h"

#define RS64_RECOMP_RDRAM_SIZE 0x800000

static uint8_t rdram_bytes[RS64_RECOMP_RDRAM_SIZE];
uint8_t *rs64_recomp_rdram = rdram_bytes;
int32_t *section_addresses;

static uint32_t offset(uint32_t addr) {
    uint32_t off = addr - 0x80000000u;
    if (off >= RS64_RECOMP_RDRAM_SIZE) {
        fprintf(stderr, "recomp runtime: address 0x%08X is outside RDRAM\n", addr);
        abort();
    }
    return off;
}

void rs64_recomp_init(recomp_context *ctx) {
    memset(ctx, 0, sizeof(*ctx));
    ctx->r29 = rs64_recomp_addr(0x807F0000u);
    ctx->f_odd = &ctx->f0.u32h;
}

gpr rs64_recomp_addr(uint32_t addr) {
    return (gpr)(int64_t)(int32_t)addr;
}

void rs64_recomp_store32(uint32_t addr, uint32_t value) {
    memcpy(rs64_recomp_rdram + offset(addr), &value, 4);
}

uint32_t rs64_recomp_load32(uint32_t addr) {
    uint32_t value;
    memcpy(&value, rs64_recomp_rdram + offset(addr), 4);
    return value;
}

void rs64_recomp_store16(uint32_t addr, uint16_t value) {
    memcpy(rs64_recomp_rdram + offset(addr ^ 2), &value, 2);
}

uint16_t rs64_recomp_load16(uint32_t addr) {
    uint16_t value;
    memcpy(&value, rs64_recomp_rdram + offset(addr ^ 2), 2);
    return value;
}

void rs64_recomp_store8(uint32_t addr, uint8_t value) {
    rs64_recomp_rdram[offset(addr ^ 3)] = value;
}

uint8_t rs64_recomp_load8(uint32_t addr) {
    return rs64_recomp_rdram[offset(addr ^ 3)];
}

void rs64_recomp_storef(uint32_t addr, float value) {
    uint32_t bits;
    memcpy(&bits, &value, 4);
    rs64_recomp_store32(addr, bits);
}

float rs64_recomp_loadf(uint32_t addr) {
    uint32_t bits = rs64_recomp_load32(addr);
    float value;
    memcpy(&value, &bits, 4);
    return value;
}

int rs64_recomp_rom_words(uint32_t vram, uint32_t size, void *host) {
    uint8_t *bytes = malloc(size);
    FILE *f = fopen(RS64_TYLER_ROM, "rb");
    uint32_t i;
    int ok = bytes != NULL && f != NULL && fseek(f, (long)(vram - 0x7FFFF400u), SEEK_SET) == 0 &&
             fread(bytes, 1, size, f) == size;
    if (f != NULL) {
        fclose(f);
    }
    for (i = 0; ok && i + 4 <= size; i += 4) {
        uint32_t w = ((uint32_t)bytes[i] << 24) | ((uint32_t)bytes[i + 1] << 16) | ((uint32_t)bytes[i + 2] << 8) | bytes[i + 3];
        rs64_recomp_store32(vram + i, w);
        memcpy((uint8_t *)host + i, &w, 4);
    }
    free(bytes);
    return ok ? 0 : -1;
}

static void unexpected(const char *what) {
    fprintf(stderr, "recomp runtime: unexpected %s\n", what);
    abort();
}

void cop0_status_write(recomp_context *ctx, gpr value) {
    ctx->status_reg = (uint32_t)value;
    ctx->mips3_float_mode = (ctx->status_reg & 0x04000000u) != 0;
    ctx->f_odd = ctx->mips3_float_mode ? &ctx->f1.u32l : &ctx->f0.u32h;
}

gpr cop0_status_read(recomp_context *ctx) {
    return ctx->status_reg;
}

void switch_error(const char *func, uint32_t vram, uint32_t jtbl) {
    unexpected("jump table entry");
}

void do_break(uint32_t vram) {
    unexpected("break");
}

recomp_func_t *get_function(int32_t vram) {
    unexpected("indirect call");
    return NULL;
}

void recomp_syscall_handler(uint8_t *rdram, recomp_context *ctx, int32_t instruction_vram) {
    unexpected("syscall");
}

void pause_self(uint8_t *rdram) {
    unexpected("pause");
}
