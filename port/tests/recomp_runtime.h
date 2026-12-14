#ifndef RS64_RECOMP_RUNTIME_H
#define RS64_RECOMP_RUNTIME_H

#include "recomp.h"

extern uint8_t *rs64_recomp_rdram;

void rs64_recomp_init(recomp_context *ctx);
gpr rs64_recomp_addr(uint32_t addr);
void rs64_recomp_store32(uint32_t addr, uint32_t value);
uint32_t rs64_recomp_load32(uint32_t addr);
void rs64_recomp_store16(uint32_t addr, uint16_t value);
uint16_t rs64_recomp_load16(uint32_t addr);
void rs64_recomp_store8(uint32_t addr, uint8_t value);
uint8_t rs64_recomp_load8(uint32_t addr);
void rs64_recomp_storef(uint32_t addr, float value);
float rs64_recomp_loadf(uint32_t addr);
int rs64_recomp_rom_words(uint32_t vram, uint32_t size, void *host);

#endif
