#ifndef MAIN_BOOT_THREADS_H
#define MAIN_BOOT_THREADS_H

#include "PR/ultratypes.h"

struct game_config;

/* A base address and a size: one heap or framebuffer region (main/boot_threads.c). */
struct FramebufferPartition {
    s32 base;
    s32 size;
};

/* The heap region pair at the start of the main BSS (gRebuildHeapFixedRegion is the second one). */
extern struct FramebufferPartition gBootHeapFixedRegion[];
/* The boot game config the game was started with (main/boot_threads.c sets it). */
extern struct game_config *gBootConfigPtr;

u8   isPreNmiPending(void);
s32  returnZeroStub(void);
void thread3_video_handle(void*);
void idle_thread_handle(void);

struct game_config_0x10;
struct game_config_0x2C;
struct game_config_0x1C;
s32  applyVideoConfig(struct game_config_0x10 *, struct game_config_0x2C *, struct game_config_0x1C *);

#endif
