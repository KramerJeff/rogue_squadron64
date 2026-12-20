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

static inline s32 truncWS(f32 x) {
    if (!(x < 2147483648.0f && x >= -2147483648.0f)) {
        return 0x7FFFFFFF;
    }
    return (s32)x;
}

static inline u32 f32ToU32TruncWS(f32 x) {
    if (x >= 2147483648.0f) {
        return (u32)truncWS(x - 2147483648.0f) | 0x80000000u;
    }
    return (u32)truncWS(x);
}

#endif
