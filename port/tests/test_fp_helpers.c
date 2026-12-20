#include "PR/ultratypes.h"
#include "fp_asm_helpers.h"

int main(void) {
    if (fabsfAsm(-2.5f) != 2.5f) {
        return 1;
    }
    if (sqrtfAsm(9.0f) != 3.0f) {
        return 1;
    }
    if (sqrtfAsmMovable(16.0f) != 4.0f) {
        return 1;
    }
    return 0;
}
