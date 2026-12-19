#include "PR/ultratypes.h"
#include <PR/os_thread.h>
#include <PR/os_message.h>
#include <PR/os_time.h>
#include <PR/mbi.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#include "../src/audio/sink.h"
#include "../src/lifecycle.h"
#include "../src/os/os_internal.h"

static OSMesgQueue vi_queue;
static OSMesg vi_buf[1];
static OSMesgQueue sp;
static OSMesg sp_buf[8];
static OSMesgQueue never;
static OSMesg never_buf[1];
static OSMesgQueue wake_queue;
static OSMesg wake_buf[1];
static OSThread waker;
static int retraces;
static int woke;
static int hook_done;
static int got_sp;

static void fail(const char *what) {
    fprintf(stderr, "%s\n", what);
    exit(1);
}

static void sleep_ms(long ms) {
    struct timespec ts;
    ts.tv_sec = ms / 1000;
    ts.tv_nsec = (ms % 1000) * 1000000L;
    nanosleep(&ts, NULL);
}

static int load(int *p) {
    return __atomic_load_n(p, __ATOMIC_SEQ_CST);
}

static void start_controller(void *(*controller)(void *)) {
    pthread_t t;
    if (pthread_create(&t, NULL, controller, NULL) != 0) {
        fail("no controller thread");
    }
    pthread_detach(t);
}

static void case_clock_frozen_while_paused(void) {
    OSTime t0;
    OSTime t1;
    OSTime t2;
    t0 = osGetTime();
    rs64_game_pause();
    if (!rs64_game_paused()) {
        fail("not paused after rs64_game_pause");
    }
    if (!rs64_audio_sink_paused()) {
        fail("audio not paused");
    }
    sleep_ms(200);
    rs64_game_resume();
    if (rs64_game_paused()) {
        fail("still paused after rs64_game_resume");
    }
    if (rs64_audio_sink_paused()) {
        fail("audio still paused");
    }
    t1 = osGetTime();
    if (t1 - t0 >= 937500) {
        fail("the clock advanced while paused");
    }
    sleep_ms(50);
    t2 = osGetTime();
    if (t2 - t1 < 1875000) {
        fail("the clock did not advance after resume");
    }
    exit(0);
}

static void *cycle_controller(void *unused) {
    int i;
    int before;
    for (i = 0; i < 100; i++) {
        rs64_game_pause();
        if (i == 50) {
            before = load(&retraces);
            rs64_os_post_mesg(&wake_queue, NULL, 0);
            sleep_ms(100);
            if (load(&retraces) != before || load(&woke) != 0) {
                fail("a game thread ran while paused");
            }
        }
        rs64_game_resume();
    }
    before = load(&retraces);
    sleep_ms(300);
    if (load(&retraces) <= before) {
        fail("retraces stopped after the last resume");
    }
    if (load(&woke) != 1) {
        fail("the woken game thread did not run after resume");
    }
    exit(0);
}

static void wakes(void *arg) {
    for (;;) {
        osRecvMesg(&wake_queue, NULL, OS_MESG_BLOCK);
        __atomic_add_fetch(&woke, 1, __ATOMIC_SEQ_CST);
    }
}

static void case_pause_resume_100_times(void) {
    osCreateMesgQueue(&vi_queue, vi_buf, 1);
    osCreateViManager(OS_PRIORITY_VIMGR);
    osViSetEvent(&vi_queue, NULL, 1);
    osCreateMesgQueue(&wake_queue, wake_buf, 1);
    osCreateThread(&waker, 2, wakes, NULL, NULL, 20);
    osStartThread(&waker);
    start_controller(cycle_controller);
    for (;;) {
        osRecvMesg(&vi_queue, NULL, OS_MESG_BLOCK);
        __atomic_add_fetch(&retraces, 1, __ATOMIC_SEQ_CST);
    }
}

static void hook_slow(OSTask *task) {
    sleep_ms(150);
    __atomic_store_n(&hook_done, 1, __ATOMIC_SEQ_CST);
}

static void *sp_controller(void *unused) {
    int i;
    sleep_ms(20);
    rs64_game_pause();
    if (!load(&hook_done)) {
        fail("pause returned with a task in flight");
    }
    sleep_ms(50);
    if (load(&got_sp)) {
        fail("a game thread ran while paused");
    }
    rs64_game_resume();
    for (i = 0; i < 1000 && !load(&got_sp); i++) {
        sleep_ms(1);
    }
    if (!load(&got_sp)) {
        fail("the game thread did not run after resume");
    }
    exit(0);
}

static void events_setup(void) {
    osCreateMesgQueue(&sp, sp_buf, 8);
    osCreateMesgQueue(&never, never_buf, 1);
    osSetEventMesg(OS_EVENT_SP, &sp, (OSMesg)0x81);
}

static void case_pause_waits_for_sp(void) {
    OSTask task;
    memset(&task, 0, sizeof(task));
    events_setup();
    rs64_gfx_task_hook = hook_slow;
    task.t.type = M_GFXTASK;
    osSpTaskLoad(&task);
    osSpTaskStartGo(&task);
    start_controller(sp_controller);
    osRecvMesg(&sp, NULL, OS_MESG_BLOCK);
    __atomic_store_n(&got_sp, 1, __ATOMIC_SEQ_CST);
    osRecvMesg(&never, NULL, OS_MESG_BLOCK);
}

static void case_pause_waits_for_audio_task(void) {
    OSTask task;
    memset(&task, 0, sizeof(task));
    events_setup();
    rs64_audio_task_hook = hook_slow;
    start_controller(sp_controller);
    task.t.type = M_AUDTASK;
    osSpTaskLoad(&task);
    osSpTaskStartGo(&task);
    osRecvMesg(&sp, NULL, OS_MESG_BLOCK);
    __atomic_store_n(&got_sp, 1, __ATOMIC_SEQ_CST);
    osRecvMesg(&never, NULL, OS_MESG_BLOCK);
}

static void *request_controller(void *unused) {
    int i;
    int before;
    for (i = 0; i < 1000 && !rs64_game_paused(); i++) {
        sleep_ms(1);
    }
    if (!rs64_game_paused()) {
        fail("a requested pause did not happen");
    }
    before = load(&retraces);
    sleep_ms(100);
    if (load(&retraces) != before) {
        fail("a game thread ran while paused");
    }
    rs64_game_request_pause(0);
    sleep_ms(300);
    if (rs64_game_paused() || load(&retraces) <= before) {
        fail("a requested resume did not happen");
    }
    exit(0);
}

static void case_request_pause_from_a_game_thread(void) {
    osCreateMesgQueue(&vi_queue, vi_buf, 1);
    osCreateViManager(OS_PRIORITY_VIMGR);
    osViSetEvent(&vi_queue, NULL, 1);
    start_controller(request_controller);
    rs64_game_request_pause(1);
    for (;;) {
        osRecvMesg(&vi_queue, NULL, OS_MESG_BLOCK);
        __atomic_add_fetch(&retraces, 1, __ATOMIC_SEQ_CST);
    }
}

static void *quiet_controller(void *unused) {
    sleep_ms(50);
    rs64_game_pause();
    sleep_ms(5600);
    rs64_game_resume();
    exit(0);
}

static void case_watchdog_quiet_while_paused(void) {
    events_setup();
    start_controller(quiet_controller);
    osRecvMesg(&never, NULL, OS_MESG_BLOCK);
}

static void run_without_os(void (*entry)(void)) {
    entry();
}

struct test_case {
    const char *name;
    void (*entry)(void);
    int os;
    int slow;
};

static const struct test_case cases[] = {
    {"clock_frozen_while_paused", case_clock_frozen_while_paused, 0},
    {"pause_resume_100_times", case_pause_resume_100_times, 1},
    {"pause_waits_for_sp", case_pause_waits_for_sp, 1},
    {"pause_waits_for_audio_task", case_pause_waits_for_audio_task, 1},
    {"request_pause_from_a_game_thread", case_request_pause_from_a_game_thread, 1},
    {"watchdog_quiet_while_paused", case_watchdog_quiet_while_paused, 1, 1},
};

int main(int argc, char **argv) {
    size_t i;
    int failures = 0;
    for (i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        pid_t pid;
        int status;
        if (argc > 1 ? strcmp(argv[1], cases[i].name) != 0 : cases[i].slow) {
            continue;
        }
        pid = fork();
        if (pid == 0) {
            alarm(cases[i].slow ? 9 : 5);
            if (cases[i].os) {
                rs64_os_run(cases[i].entry);
            } else {
                run_without_os(cases[i].entry);
            }
            _exit(5);
        }
        waitpid(pid, &status, 0);
        if (!WIFEXITED(status) || WEXITSTATUS(status) != 0) {
            fprintf(stderr, "FAIL %s (status 0x%x)\n", cases[i].name, status);
            failures++;
        }
    }
    if (failures == 0) {
        printf("test_lifecycle: ok\n");
    }
    return failures != 0;
}
