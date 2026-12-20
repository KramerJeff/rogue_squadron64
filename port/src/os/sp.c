#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>

#include "os_internal.h"
#include <PR/mbi.h>
#include <PR/os_rdp.h>

void (*rs64_gfx_task_hook)(OSTask *task);
void (*rs64_audio_task_hook)(OSTask *task);

static OSTask *loaded;
static pthread_mutex_t rcp_lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t rcp_changed = PTHREAD_COND_INITIALIZER;
static int rcp_started;
static int rcp_busy;
static int rcp_queued;
static OSTask rcp_task;
static void (*rcp_hook)(OSTask *task);

static void *rcp_main(void *unused) {
    for (;;) {
        OSTask task;
        void (*hook)(OSTask *task);
        pthread_mutex_lock(&rcp_lock);
        while (!rcp_queued) {
            pthread_cond_wait(&rcp_changed, &rcp_lock);
        }
        rcp_queued = 0;
        task = rcp_task;
        hook = rcp_hook;
        pthread_mutex_unlock(&rcp_lock);
        rs64_os_mark_progress();
        hook(&task);
        rs64_os_mark_progress();
        rs64_os_post_event(OS_EVENT_SP);
        rs64_os_post_event(OS_EVENT_DP);
        pthread_mutex_lock(&rcp_lock);
        rcp_busy = 0;
        pthread_cond_broadcast(&rcp_changed);
        pthread_mutex_unlock(&rcp_lock);
    }
    return NULL;
}

static void wait_rcp_idle_locked(void) {
    while (rcp_busy) {
        pthread_cond_wait(&rcp_changed, &rcp_lock);
    }
}

void rs64_sp_wait_idle(void) {
    pthread_mutex_lock(&rcp_lock);
    wait_rcp_idle_locked();
    pthread_mutex_unlock(&rcp_lock);
}

static void start_gfx(OSTask *tp) {
    pthread_mutex_lock(&rcp_lock);
    wait_rcp_idle_locked();
    if (!rcp_started) {
        pthread_t t;
        if (pthread_create(&t, NULL, rcp_main, NULL) != 0) {
            fprintf(stderr, "rs64: cannot start the render thread\n");
            abort();
        }
        pthread_detach(t);
        rcp_started = 1;
    }
    rcp_task = *tp;
    rcp_hook = rs64_gfx_task_hook;
    rcp_busy = 1;
    rcp_queued = 1;
    pthread_cond_broadcast(&rcp_changed);
    pthread_mutex_unlock(&rcp_lock);
}

void osSpTaskLoad(OSTask *tp) {
    loaded = tp;
}

void osSpTaskStartGo(OSTask *tp) {
    int gfx = tp->t.type == M_GFXTASK;
    if (gfx && rs64_gfx_task_hook != NULL) {
        start_gfx(tp);
        return;
    }
    pthread_mutex_lock(&rcp_lock);
    wait_rcp_idle_locked();
    pthread_mutex_unlock(&rcp_lock);
    if (tp->t.type == M_AUDTASK && rs64_audio_task_hook != NULL) {
        rs64_audio_task_hook(tp);
    }
    rs64_os_post_event(OS_EVENT_SP);
    if (gfx) {
        rs64_os_post_event(OS_EVENT_DP);
    }
}

void osSpTaskYield(void) {
}

OSYieldResult osSpTaskYielded(OSTask *tp) {
    return 0;
}

void osDpGetCounters(u32 *counters) {
    int i;
    for (i = 0; i < 4; i++) {
        counters[i] = 0;
    }
}

void osDpSetStatus(u32 data) {
}
