#include "include_asm.h"

#define UNUSED __attribute__((unused))

#ifdef AVOID_UB
#define UB_INIT(value) = value
#else
#define UB_INIT(value)
#endif
