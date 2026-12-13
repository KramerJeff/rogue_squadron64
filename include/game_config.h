#ifndef GAME_CONFIG_H
#define GAME_CONFIG_H

#include "PR/ultratypes.h"

// The video mode block (applyVideoConfig copies it with lwl/lwr + lh).
struct game_config_0x10 {
    u16 unk0; /* 0x0 */
    s16 width; /* 0x2 width */
    s16 height; /* 0x4 height */
    s16 depth; /* 0x6 */
    u8  minRetraces; /* 0x8 */
    u8  tripleBuffer; /* 0x9 */
}; // size 0xA

// The MusyX sound init arguments passed to sndInit / reinitMusyXSound: mixFrq the mixer output rate,
// voices the voice count, maxMusicVoices / maxSfxVoices the music / sfx voice limits, mixerParam a mixer
// parameter passed on to initN64RspMixer, initFlags the init flags tested in initAudioSubsystem.
struct game_config_0x1C {
    s32 mixFrq;         /* 0x00 */
    u8  voices;         /* 0x04 */
    u8  maxMusicVoices; /* 0x05 */
    u8  maxSfxVoices;   /* 0x06 */
    u8  pad07;
    u16 mixerParam;     /* 0x08 */
    u16 pad0A;
    s32 initFlags;      /* 0x0C */
}; // size 0x10

struct game_config_0x2C {
    u32 matrixBufferUnits; /* 0x00 */
    u32 dlPoolSize; /* 0x04 */
    u32 outBufSize; /* 0x08 */
    u32 textureArenaSize; /* 0x0C */
    u16 materialCount; /* 0x10 */
    u16 lutSize; /* 0x12 */
    u16 viTop; /* 0x14 */
    u16 viBottom; /* 0x16 */
    u32 flags; /* 0x18 0x400 no spare MiB, 0x2000 4 MB RDRAM only */
}; // size 0x1C

struct game_config  {
    u32 unk00;                     /* 0x00 nonzero makes the video thread skip reading the video mode */
    void (*bootWorkerEntry)(s32*); /* 0x04 */
    void (*periodicCallback)(void); /* 0x08 */
    s32 periodicCallbackMs;        /* 0x0C its period */
    struct game_config_0x10 videoMode; /* 0x10 */
    struct game_config_0x1C soundConfig; /* 0x1C */
    struct game_config_0x2C memoryConfig; /* 0x2C */
    u32 unk48;                     /* 0x48 */
    u32 unk4C;                     /* 0x4C */
}; // size 0x50

extern struct game_config gBootConfig;
extern struct game_config *gBootConfigPtr;

#endif
