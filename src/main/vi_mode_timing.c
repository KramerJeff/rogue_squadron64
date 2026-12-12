// VI mode type and frame timing helpers: the TV type (NTSC 0, PAL 1, MPAL 2) taken from osTvType, the
// frame period in milliseconds for it, and a millisecond timer between calls.
// Entry points: setViModeType, getViModeType, getViModePeriod, computeElapsedMillis, getOsResetType.
#include "common.h"

#include "PR/os.h"

#include "main/vi_mode_timing.h"
#include "main/080E0.h"

u8 rsViModeType;

u32 gElapsedMillisPrevTime = 0;
u32 data_pad_03290[] = {
    0x156AFFF5,
    0x3C020001,
    0x10C00030,
};

u32 computeElapsedMillis(void) {
    u32 elapsed;
    u32 prevTime;
    u32 now;
    u64 nanos;

    prevTime = gElapsedMillisPrevTime;
    now = osGetTime();
    elapsed = now - prevTime;
    gElapsedMillisPrevTime = now;
    nanos = __udivdi3((u64)elapsed * 1000000000, osClockRate);
    return __udivdi3(nanos, 1000);
}

f32 getViModePeriod(void) {
    f32 periodMs;

    if (rsViModeType == 1) {
        periodMs = 20.0f;
    } else {
        periodMs = 16.666666f;
    }
    return periodMs;
}

// DO NOT DELETE ME I'M REQUIRED FOR MATCHING
const u32 rodata_pad_03290[] = {
    0x800032D4,
    0x800032F8,
};

u8 getViModeType(void) {
    return rsViModeType;
}

void setViModeType(void) {
    u32 unused UNUSED;

    switch (osTvType) {
        case OS_TV_PAL:
            rsViModeType = 1;
            break;
        case OS_TV_NTSC:
            rsViModeType = 0;
            break;
        case OS_TV_MPAL:
            rsViModeType = 2;
            break;
        default:
            return;
    }
}

u8 getOsResetType(void) {
    return osResetType;
}

INCLUDE_ASM("asm/nonmatchings/main/vi_mode_timing", fake_func_800027B8);
