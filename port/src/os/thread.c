#define _GNU_SOURCE
#include <dlfcn.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#include "os_internal.h"

#define MAX_THREADS 64
#define WATCHDOG_NS (5LL * 1000 * 1000 * 1000)

enum { ST_FREE, ST_STOPPED, ST_READY, ST_RUNNING, ST_WAITING, ST_IDLE, ST_DEAD };

struct Rs64Thread {
    OSThread *os;
    void (*entry)(void *);
    void (*main_entry)(void);
    void *arg;
    pthread_t pt;
    pthread_cond_t cv;
    int has_pthread;
    int state;
    long long seq;
    OSMesgQueue *wait_q;
    int wait_sending;
};

static pthread_mutex_t big = PTHREAD_MUTEX_INITIALIZER;
static Rs64Thread table[MAX_THREADS];
static Rs64Thread *current;
static __thread Rs64Thread *self_thread;
static long long back_seq;
static long long front_seq;
static long long last_os_entry;
static long long last_host_progress;
static OSThread main_os_thread;
static int trace = -1;

static const char *entry_name(Rs64Thread *t);

static long long now_ns(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (long long)ts.tv_sec * 1000000000LL + ts.tv_nsec;
}

static const char *state_name(int s) {
    static const char *names[] = {"free", "stopped", "ready", "running", "waiting", "idle", "dead"};
    return names[s];
}

static void set_os_state(Rs64Thread *t, int s) {
    t->state = s;
    switch (s) {
        case ST_STOPPED:
            t->os->state = OS_STATE_STOPPED;
            break;
        case ST_READY:
            t->os->state = OS_STATE_RUNNABLE;
            break;
        case ST_RUNNING:
            t->os->state = OS_STATE_RUNNING;
            break;
        case ST_WAITING:
        case ST_IDLE:
            t->os->state = OS_STATE_WAITING;
            break;
        default:
            break;
    }
}

static Rs64Thread *find(OSThread *os) {
    int i;
    for (i = 0; i < MAX_THREADS; i++) {
        if (table[i].state != ST_FREE && table[i].os == os) {
            return &table[i];
        }
    }
    return NULL;
}

static Rs64Thread *find_or_add(OSThread *os) {
    int i;
    Rs64Thread *t = find(os);
    if (t != NULL) {
        return t;
    }
    for (i = 0; i < MAX_THREADS; i++) {
        if (table[i].state == ST_FREE) {
            table[i].os = os;
            pthread_cond_init(&table[i].cv, NULL);
            return &table[i];
        }
    }
    fprintf(stderr, "rs64: more than %d threads\n", MAX_THREADS);
    abort();
}

static Rs64Thread *target_of(OSThread *os) {
    Rs64Thread *t = os == NULL ? self_thread : find(os);
    if (t == NULL) {
        fprintf(stderr, "rs64: unknown thread %p\n", (void *)os);
        abort();
    }
    return t;
}

static Rs64Thread *pick_ready(void) {
    Rs64Thread *best = NULL;
    int i;
    for (i = 0; i < MAX_THREADS; i++) {
        Rs64Thread *t = &table[i];
        if (t->state != ST_READY) {
            continue;
        }
        if (best == NULL || t->os->priority > best->os->priority ||
            (t->os->priority == best->os->priority && t->seq < best->seq)) {
            best = t;
        }
    }
    return best;
}

static void make_ready_back(Rs64Thread *t) {
    t->seq = ++back_seq;
    set_os_state(t, ST_READY);
}

static void make_ready_front(Rs64Thread *t) {
    t->seq = --front_seq;
    set_os_state(t, ST_READY);
}

static void run(Rs64Thread *t) {
    if (trace < 0) {
        const char *v = getenv("RS64_OS_TRACE");
        trace = v != NULL && v[0] == '1';
    }
    if (trace && t != current) {
        fprintf(stderr, "switch: %s\n", t != NULL ? entry_name(t) : "(none)");
    }
    current = t;
    if (t != NULL) {
        set_os_state(t, ST_RUNNING);
        pthread_cond_signal(&t->cv);
    }
}

static void wait_turn(Rs64Thread *self) {
    while (current != self) {
        pthread_cond_wait(&self->cv, &big);
    }
}

static void switch_away(Rs64Thread *self) {
    run(pick_ready());
    wait_turn(self);
}

void rs64_sched_lock(void) {
    pthread_mutex_lock(&big);
}

void rs64_sched_unlock(void) {
    pthread_mutex_unlock(&big);
}

Rs64Thread *rs64_sched_self(void) {
    return self_thread;
}

void rs64_sched_enter(void) {
    last_os_entry = now_ns();
}

void rs64_sched_preempt_check(void) {
    Rs64Thread *self = self_thread;
    Rs64Thread *best;
    if (self == NULL) {
        if (current == NULL) {
            run(pick_ready());
        }
        return;
    }
    best = pick_ready();
    if (best != NULL && best->os->priority > self->os->priority) {
        make_ready_front(self);
        run(best);
        wait_turn(self);
    }
}

void rs64_sched_block_on(OSMesgQueue *mq, int sending) {
    Rs64Thread *self = self_thread;
    self->wait_q = mq;
    self->wait_sending = sending;
    set_os_state(self, ST_WAITING);
    switch_away(self);
}

void rs64_sched_wake_one(OSMesgQueue *mq, int sending) {
    Rs64Thread *best = NULL;
    int i;
    for (i = 0; i < MAX_THREADS; i++) {
        Rs64Thread *t = &table[i];
        if (t->state != ST_WAITING || t->wait_q != mq || t->wait_sending != sending) {
            continue;
        }
        if (best == NULL || t->os->priority > best->os->priority ||
            (t->os->priority == best->os->priority && t->seq < best->seq)) {
            best = t;
        }
    }
    if (best != NULL) {
        best->wait_q = NULL;
        make_ready_back(best);
        if (self_thread == NULL) {
            last_host_progress = now_ns();
        }
    }
}

void rs64_sched_host_progress(void) {
    if (current == NULL) {
        run(pick_ready());
    }
}

static void thread_exit(Rs64Thread *self) {
    set_os_state(self, ST_DEAD);
    self->os->state = OS_STATE_STOPPED;
    run(pick_ready());
    pthread_mutex_unlock(&big);
    pthread_exit(NULL);
}

static void *thread_main(void *p) {
    Rs64Thread *self = p;
    pthread_mutex_lock(&big);
    self_thread = self;
    wait_turn(self);
    pthread_mutex_unlock(&big);
    self->entry(self->arg);
    pthread_mutex_lock(&big);
    thread_exit(self);
    return NULL;
}

void osCreateThread(OSThread *os, OSId id, void (*entry)(void *), void *arg, void *sp, OSPri pri) {
    Rs64Thread *t;
    pthread_mutex_lock(&big);
    rs64_sched_enter();
    t = find_or_add(os);
    os->id = id;
    os->priority = pri;
    t->entry = entry;
    t->arg = arg;
    t->has_pthread = 0;
    t->wait_q = NULL;
    set_os_state(t, ST_STOPPED);
    pthread_mutex_unlock(&big);
}

void osStartThread(OSThread *os) {
    Rs64Thread *t;
    pthread_mutex_lock(&big);
    rs64_sched_enter();
    t = target_of(os);
    if (t->state == ST_STOPPED) {
        if (!t->has_pthread) {
            pthread_attr_t attr;
            t->has_pthread = 1;
            pthread_attr_init(&attr);
            pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED);
            if (pthread_create(&t->pt, &attr, thread_main, t) != 0) {
                fprintf(stderr, "rs64: pthread_create failed\n");
                abort();
            }
            pthread_attr_destroy(&attr);
        }
        make_ready_back(t);
    }
    rs64_sched_preempt_check();
    pthread_mutex_unlock(&big);
}

void osStopThread(OSThread *os) {
    Rs64Thread *t;
    pthread_mutex_lock(&big);
    rs64_sched_enter();
    t = target_of(os);
    t->wait_q = NULL;
    if (t == self_thread) {
        set_os_state(t, ST_STOPPED);
        switch_away(t);
    } else if (t->state == ST_READY || t->state == ST_WAITING || t->state == ST_IDLE) {
        set_os_state(t, ST_STOPPED);
    }
    pthread_mutex_unlock(&big);
}

void osDestroyThread(OSThread *os) {
    Rs64Thread *t;
    pthread_mutex_lock(&big);
    rs64_sched_enter();
    t = target_of(os);
    if (t == self_thread) {
        thread_exit(t);
    }
    set_os_state(t, ST_DEAD);
    pthread_mutex_unlock(&big);
}

void osYieldThread(void) {
    Rs64Thread *self;
    pthread_mutex_lock(&big);
    rs64_sched_enter();
    self = self_thread;
    make_ready_back(self);
    switch_away(self);
    pthread_mutex_unlock(&big);
}

void osSetThreadPri(OSThread *os, OSPri pri) {
    Rs64Thread *t;
    pthread_mutex_lock(&big);
    rs64_sched_enter();
    t = target_of(os);
    t->os->priority = pri;
    rs64_sched_preempt_check();
    pthread_mutex_unlock(&big);
}

OSPri osGetThreadPri(OSThread *os) {
    OSPri pri;
    pthread_mutex_lock(&big);
    pri = target_of(os)->os->priority;
    pthread_mutex_unlock(&big);
    return pri;
}

OSId osGetThreadId(OSThread *os) {
    OSId id;
    pthread_mutex_lock(&big);
    id = target_of(os)->os->id;
    pthread_mutex_unlock(&big);
    return id;
}

void rs64_os_idle(void) {
    Rs64Thread *self;
    pthread_mutex_lock(&big);
    rs64_sched_enter();
    self = self_thread;
    set_os_state(self, ST_IDLE);
    switch_away(self);
    pthread_mutex_unlock(&big);
}

static const char *entry_name(Rs64Thread *t) {
    Dl_info info;
    void *addr = t->main_entry != NULL ? (void *)t->main_entry : (void *)t->entry;
    if (addr != NULL && dladdr(addr, &info) && info.dli_sname != NULL) {
        return info.dli_sname;
    }
    return "?";
}

void rs64_os_dump(void) {
    int i;
    for (i = 0; i < MAX_THREADS; i++) {
        Rs64Thread *t = &table[i];
        if (t->state == ST_FREE) {
            continue;
        }
        fprintf(stderr, "  thread %d %s pri %d %s\n", (int)t->os->id, entry_name(t), (int)t->os->priority,
                state_name(t->state));
    }
    fflush(stderr);
}

static void dump_and_abort(const char *why) {
    fprintf(stderr, "rs64 watchdog: %s\n", why);
    rs64_os_dump();
    abort();
}

static void *watchdog_main(void *p) {
    struct timespec tick = {0, 200 * 1000 * 1000};
    for (;;) {
        long long now;
        nanosleep(&tick, NULL);
        pthread_mutex_lock(&big);
        now = now_ns();
        if (current != NULL && pick_ready() != NULL && now - last_os_entry > WATCHDOG_NS) {
            dump_and_abort("a thread ran 5 s without an OS call while another was ready");
        }
        if (current == NULL && pick_ready() == NULL && now - last_os_entry > WATCHDOG_NS &&
            now - last_host_progress > WATCHDOG_NS) {
            dump_and_abort("no thread can run and nothing woke one for 5 s");
        }
        pthread_mutex_unlock(&big);
    }
    return NULL;
}

void rs64_os_run(void (*entry)(void)) {
    Rs64Thread *t;
    pthread_t wd;
    pthread_mutex_lock(&big);
    t = find_or_add(&main_os_thread);
    main_os_thread.id = 0;
    main_os_thread.priority = OS_PRIORITY_APPMAX;
    t->main_entry = entry;
    t->has_pthread = 1;
    t->pt = pthread_self();
    self_thread = t;
    last_os_entry = last_host_progress = now_ns();
    run(t);
    pthread_mutex_unlock(&big);
    pthread_create(&wd, NULL, watchdog_main, NULL);
    pthread_detach(wd);
    entry();
    pthread_mutex_lock(&big);
    thread_exit(t);
}
