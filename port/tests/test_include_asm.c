#include "common.h"

INCLUDE_ASM("asm/nonmatchings/main/sky", fake_func_80000000);

INCLUDE_RODATA("asm/nonmatchings/main/sky", D_80000000);

int main(void) {
    return 0;
}
