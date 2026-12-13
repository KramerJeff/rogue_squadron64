#include "os_internal.h"

s32 osTvType = 1;
s32 osResetType = 0;
s32 osAppNMIBuffer[16];
u32 osMemSize = 0x800000;

void osInitialize(void) {
}

void osInvalDCache(void *addr, s32 len) {
}

void osInvalICache(void *addr, s32 len) {
}

void osWritebackDCache(void *addr, s32 len) {
}

void osWritebackDCacheAll(void) {
}
