#include "os_internal.h"

#define EVENT_COUNT 32

static struct {
    OSMesgQueue *mq;
    OSMesg msg;
} events[EVENT_COUNT];

static void put(OSMesgQueue *mq, OSMesg msg, int jam) {
    if (jam) {
        mq->first = (mq->first + mq->msgCount - 1) % mq->msgCount;
        mq->msg[mq->first] = msg;
    } else {
        mq->msg[(mq->first + mq->validCount) % mq->msgCount] = msg;
    }
    mq->validCount++;
}

void osCreateMesgQueue(OSMesgQueue *mq, OSMesg *msg, s32 count) {
    mq->mtqueue = NULL;
    mq->fullqueue = NULL;
    mq->validCount = 0;
    mq->first = 0;
    mq->msgCount = count;
    mq->msg = msg;
}

static s32 send(OSMesgQueue *mq, OSMesg msg, s32 flag, int jam) {
    rs64_sched_lock();
    rs64_sched_enter();
    while (mq->validCount >= mq->msgCount) {
        if (flag == OS_MESG_NOBLOCK || rs64_sched_self() == NULL) {
            rs64_sched_preempt_check();
            rs64_sched_unlock();
            return -1;
        }
        rs64_sched_block_on(mq, 1);
    }
    put(mq, msg, jam);
    rs64_sched_wake_one(mq, 0);
    rs64_sched_preempt_check();
    rs64_sched_unlock();
    return 0;
}

s32 osSendMesg(OSMesgQueue *mq, OSMesg msg, s32 flag) {
    return send(mq, msg, flag, 0);
}

s32 osJamMesg(OSMesgQueue *mq, OSMesg msg, s32 flag) {
    return send(mq, msg, flag, 1);
}

s32 osRecvMesg(OSMesgQueue *mq, OSMesg *msg, s32 flag) {
    rs64_sched_lock();
    rs64_sched_enter();
    while (mq->validCount == 0) {
        if (flag == OS_MESG_NOBLOCK) {
            rs64_sched_preempt_check();
            rs64_sched_unlock();
            return -1;
        }
        rs64_sched_block_on(mq, 0);
    }
    if (msg != NULL) {
        *msg = mq->msg[mq->first];
    }
    mq->first = (mq->first + 1) % mq->msgCount;
    mq->validCount--;
    rs64_sched_wake_one(mq, 1);
    rs64_sched_preempt_check();
    rs64_sched_unlock();
    return 0;
}

void osSetEventMesg(OSEvent e, OSMesgQueue *mq, OSMesg msg) {
    rs64_sched_lock();
    if (e < EVENT_COUNT) {
        events[e].mq = mq;
        events[e].msg = msg;
    }
    rs64_sched_unlock();
}

void rs64_os_post_mesg(OSMesgQueue *mq, OSMesg msg, int jam) {
    rs64_sched_lock();
    if (mq->validCount < mq->msgCount) {
        put(mq, msg, jam);
        rs64_sched_wake_one(mq, 0);
        rs64_sched_preempt_check();
    }
    rs64_sched_unlock();
}

void rs64_os_post_event(OSEvent e) {
    OSMesgQueue *mq = NULL;
    OSMesg msg = NULL;
    rs64_sched_lock();
    if (e < EVENT_COUNT) {
        mq = events[e].mq;
        msg = events[e].msg;
    }
    rs64_sched_unlock();
    if (mq != NULL) {
        rs64_os_post_mesg(mq, msg, 0);
    }
}

void rs64_os_post_retrace(OSMesgQueue *mq, OSMesg msg) {
    rs64_sched_lock();
    if (mq->validCount < mq->msgCount && rs64_sched_retrace_due(mq)) {
        put(mq, msg, 0);
        rs64_sched_wake_one(mq, 0);
        rs64_sched_preempt_check();
    }
    rs64_sched_unlock();
}
