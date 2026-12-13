// Fatal error halt: fatalErrorHalt formats a string, a number and a second string into osAppNMIBuffer (which
// survives a reset), then hangs. Nothing in the game calls it. Also getUsableRdramSize (4 MB when the boot config forces it, else osMemSize).
#include "common.h"
#include "game_config.h"
#include "PR/ultratypes.h"
#include "main/boot_threads.h"

#include "main/fatal_error_halt.h"
#include "main/string_utils.h"

s32 getAppNmiBufferRegion(s32 **start, s32 *size) {
    *start = osAppNMIBuffer;
    *size = 0x80000400 - (u32)osAppNMIBuffer;
    return 1;
}

// This string is funny because it has to contain the leftover linker junk
// If 100% matching isn't a concern, make "%s\n%d\n%s\n" a string literal
// in the `sprintf` call in `fatalErrorHalt`
const struct {
    char text[10];
    u8 pad[6];
} error_format = {
    "%s\n%d\n%s\n", { 0x32, 0x8C, 0x80, 0x00, 0x32, 0xB4 }
};

void fatalErrorHalt(char *text1, char* text2, s32 number) {
    s32 bufSize;
    s32 *buf;
    char text[0x200];
    u32 len;
    u32 unused UNUSED;
    u32 clearSize;

    len = sprintf(text, error_format.text, text1, (int)number, text2) + 1;
    getAppNmiBufferRegion(&buf, &bufSize);
    if ((u32)bufSize < len) {
        clearSize = bufSize;
    } else {
        clearSize = len;
    }
    rs_memset(buf, 0U, clearSize);
    rs_strncpy((char *)buf, text, len);
    while(1);
}

s32 getUsableRdramSize(void) {
    if (gBootConfigPtr->memoryConfig.flags & 0x2000) {
        return 0x400000;
    }
    return osMemSize;
}

INCLUDE_ASM("asm/nonmatchings/main/fatal_error_halt", fake_func_8000268C);
