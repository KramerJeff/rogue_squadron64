#ifndef RS64_OS_INTERNAL_H
#define RS64_OS_INTERNAL_H

#include "PR/ultratypes.h"
#include <PR/os_thread.h>
#include <PR/os_message.h>

void rs64_os_run(void (*entry)(void));
void rs64_os_post_mesg(OSMesgQueue *mq, OSMesg msg, int jam);
void rs64_os_post_event(OSEvent e);
void rs64_os_idle(void);

typedef struct Rs64Thread Rs64Thread;

void rs64_sched_lock(void);
void rs64_sched_unlock(void);
Rs64Thread *rs64_sched_self(void);
void rs64_sched_enter(void);
void rs64_sched_block_on(OSMesgQueue *mq, int sending);
void rs64_sched_wake_one(OSMesgQueue *mq, int sending);
void rs64_sched_preempt_check(void);
void rs64_sched_host_progress(void);

#endif
