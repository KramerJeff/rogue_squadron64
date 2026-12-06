#ifndef MAIN_BOOT_THREADS_H
#define MAIN_BOOT_THREADS_H

#include "PR/ultratypes.h"

u8   isPreNmiPending(void);
s32  returnZeroStub(void);
void thread3_video_handle(void*);
void idle_thread_handle(void);

#endif
