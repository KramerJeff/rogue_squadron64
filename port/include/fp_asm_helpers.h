#ifndef FP_ASM_HELPERS_H
#define FP_ASM_HELPERS_H

#include "PR/ultratypes.h"

static inline f32 fabsfAsm(f32 x) {
    return __builtin_fabsf(x);
}

static inline f32 sqrtfAsm(f32 x) {
    return __builtin_sqrtf(x);
}

static inline f32 sqrtfAsmMovable(f32 x) {
    return __builtin_sqrtf(x);
}

#endif
