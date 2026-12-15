#include "PR/ultratypes.h"
#include "PR/os.h"

int main(void) {
    if (sizeof(u32) != 4 || sizeof(s32) != 4 || sizeof(u16) != 2 || sizeof(s64) != 8) {
        return 1;
    }
    if ((s32)0xFFFFFFFF != -1) {
        return 1;
    }
    return 0;
}
