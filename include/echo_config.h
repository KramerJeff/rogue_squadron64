#ifndef ECHO_CONFIG_H
#define ECHO_CONFIG_H

#include "PR/ultratypes.h"

/* Echo (delay line) config read by configureEchoDelayLine in main/8F970. */
struct EchoConfig {
    u16 ringBufferMs;
    u16 tapDelayMs[8];
    u8 tapGain[8];
    u8 tapCount;
    u8 feedback;
    u8 filterEnabled;
    u8 pad1D;
    u16 filterCoef[4];
}; // size 0x26

#endif
