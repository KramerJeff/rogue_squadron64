#ifndef ASM_HELPERS_H
#define ASM_HELPERS_H

#include "PR/ultratypes.h"

static inline f32 fabsfAsm(f32 x) { f32 r; __asm__ volatile("abs.s %0,%1" : "=f"(r) : "f"(x)); return r; }
static inline f32 sqrtfAsm(f32 x) { f32 r; __asm__ volatile("sqrt.s %0,%1" : "=f"(r) : "f"(x)); return r; }
static inline f32 sqrtfAsmMovable(f32 x) { f32 r; __asm__("sqrt.s %0,%1" : "=f"(r) : "f"(x)); return r; }

#endif
