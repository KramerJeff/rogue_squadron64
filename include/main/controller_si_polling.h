#ifndef MAIN_CONTROLLER_SI_POLLING_H
#define MAIN_CONTROLLER_SI_POLLING_H

#include "PR/os.h"
#include "common_types.h"

/* Rumble state of one controller port (gRumblePakSlots[4]). */
struct RumblePakSlot {
    OSPfs pfs;          /* 0x00 handle for osMotorInit/osMotorStart/osMotorStop on this port */
    u8 motorPresent;    /* 0x68 osMotorInit succeeded: a Rumble Pak is in the port */
    u8 motorProbed;     /* 0x69 osMotorInit has been tried since the pad was (re)connected */
    u8 motorOn;         /* 0x6A the motor is currently started */
    u8 active;          /* 0x6B an effect is playing */
    u8 flags;           /* 0x6C bit 0: (re)start the on phase now; bit 1: stop requested, or a motor call failed */
    // All 3 of these might be compiler padding
    // u8 unk6D; /* 0x6D */
    // u8 unk6E; /* 0x6E */
    // u8 unk6F; /* 0x6F */
    UNIDENTIFIED_TYPE *pattern; /* 0x70 a RumblePattern (see controller_si_polling.c) */
    f32 phaseTimer;     /* 0x74 time left in the current on or off phase */
    f32 onTime;         /* 0x78 length of the on phase, interpolated from the pattern */
    f32 offTime;        /* 0x7C length of the off phase, interpolated from the pattern */
    f32 elapsed;        /* 0x80 time since the effect started */
    u32 effectId;       /* 0x84 id returned by startRumbleEffect, -1 when idle */
}; // size 0x88

void updateRumbleMotors(void);
u32  startRumbleEffect(u8, UNIDENTIFIED_TYPE*);
s32  stopRumbleEffect(s32);
void disableRumbleAndStopMotors(void);
void stopAllRumbleEffects(void);
void startSiPollingThread(void);
s32  copyPolledControllerPads(void);
s32  bindControllerPadBuffer(u8 enable, OSContPad *pads);
u8   isRumbleSlotActive(u8 port);
s32  clearControllerPakPresence(u8 port);
s32  setRumbleSuspended(u8 suspend);
void wakeSerialThreadOnSi(void);
void waitForSerialIdle(void);
void releaseSerialLock(void);
void initSiQueue(void);

#endif
