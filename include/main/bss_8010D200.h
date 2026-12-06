#ifndef BSS_8010D200_H
#define BSS_8010D200_H

#include "PR/ultratypes.h"

struct game_config;

/* A base address and a size: one heap or framebuffer region (main/boot_threads.c). */
struct FramebufferPartition {
    s32 base;
    s32 size;
};

/* The heap region pair at the start of the main BSS (D_main_bss_8010D208 is the second one). */
extern struct FramebufferPartition D_main_bss_8010D200[];
/* The boot game config the game was started with (main/boot_threads.c sets it). */
extern struct game_config *D_main_bss_8010FCB0;

#endif
