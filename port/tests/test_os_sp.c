#include "PR/ultratypes.h"
#include <PR/os_thread.h>
#include <PR/os_message.h>
#include <PR/mbi.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#include "../src/os/os_internal.h"

static OSMesgQueue sp;
static OSMesgQueue dp;
static OSMesg sp_buf[8];
static OSMesg dp_buf[8];
static OSThread low_thread;
static int low_ran;
static int hook_saw_low;
static int hook_done;
static int in_flight;
static int max_in_flight;
static int hook_calls;
static void *seen_data;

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

static void events_setup(void) {
    osCreateMesgQueue(&sp, sp_buf, 8);
    osCreateMesgQueue(&dp, dp_buf, 8);
    osSetEventMesg(OS_EVENT_SP, &sp, (OSMesg)0x81);
    osSetEventMesg(OS_EVENT_DP, &dp, (OSMesg)0x82);
}

static void start_gfx(OSTask *task) {
    task->t.type = M_GFXTASK;
    osSpTaskLoad(task);
    osSpTaskStartGo(task);
}

static void low_entry(void *arg) {
    __atomic_store_n(&low_ran, 1, __ATOMIC_SEQ_CST);
}

static void hook_waits_for_low(OSTask *task) {
    int i;
    for (i = 0; i < 2000; i++) {
        if (__atomic_load_n(&low_ran, __ATOMIC_SEQ_CST)) {
            hook_saw_low = 1;
            break;
        }
        sleep_ms(1);
    }
}

static void case_low_thread_runs_while_drawing(void) {
    OSTask task;
    memset(&task, 0, sizeof(task));
    events_setup();
    osCreateThread(&low_thread, 2, low_entry, NULL, NULL, 5);
    osStartThread(&low_thread);
    rs64_gfx_task_hook = hook_waits_for_low;
    start_gfx(&task);
    osRecvMesg(&sp, NULL, OS_MESG_BLOCK);
    if (!hook_saw_low) {
        fail("a lower thread did not run while the graphics task drew");
    }
    exit(0);
}

static void hook_slow(OSTask *task) {
    int n = __atomic_add_fetch(&in_flight, 1, __ATOMIC_SEQ_CST);
    if (n > max_in_flight) {
        max_in_flight = n;
    }
    seen_data = task->t.data_ptr;
    sleep_ms(150);
    __atomic_add_fetch(&hook_calls, 1, __ATOMIC_SEQ_CST);
    __atomic_store_n(&hook_done, 1, __ATOMIC_SEQ_CST);
    __atomic_sub_fetch(&in_flight, 1, __ATOMIC_SEQ_CST);
}

static void case_events_after_the_hook_returns(void) {
    OSTask task;
    OSMesg m = NULL;
    memset(&task, 0, sizeof(task));
    events_setup();
    rs64_gfx_task_hook = hook_slow;
    start_gfx(&task);
    if (sp.validCount != 0 || dp.validCount != 0 || __atomic_load_n(&hook_done, __ATOMIC_SEQ_CST)) {
        fail("the start waited for the task");
    }
    osRecvMesg(&sp, &m, OS_MESG_BLOCK);
    if (!__atomic_load_n(&hook_done, __ATOMIC_SEQ_CST) || m != (OSMesg)0x81) {
        fail("SP event before the task finished");
    }
    osRecvMesg(&dp, &m, OS_MESG_BLOCK);
    if (m != (OSMesg)0x82) {
        fail("DP event");
    }
    exit(0);
}

static void case_second_start_waits_for_the_first(void) {
    OSTask a;
    OSTask b;
    memset(&a, 0, sizeof(a));
    memset(&b, 0, sizeof(b));
    events_setup();
    rs64_gfx_task_hook = hook_slow;
    start_gfx(&a);
    start_gfx(&b);
    if (__atomic_load_n(&hook_calls, __ATOMIC_SEQ_CST) != 1) {
        fail("the second start did not wait for the first task");
    }
    osRecvMesg(&sp, NULL, OS_MESG_BLOCK);
    osRecvMesg(&sp, NULL, OS_MESG_BLOCK);
    osRecvMesg(&dp, NULL, OS_MESG_BLOCK);
    osRecvMesg(&dp, NULL, OS_MESG_BLOCK);
    if (hook_calls != 2 || max_in_flight != 1) {
        fail("two graphics tasks in flight");
    }
    exit(0);
}

static void case_task_is_copied_at_start(void) {
    OSTask task;
    memset(&task, 0, sizeof(task));
    events_setup();
    rs64_gfx_task_hook = hook_slow;
    task.t.data_ptr = (u64 *)0x1234;
    start_gfx(&task);
    task.t.data_ptr = (u64 *)0x5678;
    osRecvMesg(&sp, NULL, OS_MESG_BLOCK);
    if (seen_data != (void *)0x1234) {
        fail("the render thread read the task after the start returned");
    }
    exit(0);
}

static int audio_calls;

static void audio_hook(OSTask *task) {
    audio_calls++;
}

static void case_audio_waits_for_drawing_and_stays_synchronous(void) {
    OSTask g;
    OSTask a;
    memset(&g, 0, sizeof(g));
    memset(&a, 0, sizeof(a));
    events_setup();
    rs64_gfx_task_hook = hook_slow;
    rs64_audio_task_hook = audio_hook;
    start_gfx(&g);
    a.t.type = M_AUDTASK;
    osSpTaskLoad(&a);
    osSpTaskStartGo(&a);
    if (!__atomic_load_n(&hook_done, __ATOMIC_SEQ_CST) || audio_calls != 1) {
        fail("the audio task did not wait for the graphics task, or did not run at once");
    }
    if (sp.validCount != 2 || dp.validCount != 1) {
        fail("events after an audio task");
    }
    exit(0);
}

struct test_case {
    const char *name;
    void (*entry)(void);
};

static const struct test_case cases[] = {
    {"low_thread_runs_while_drawing", case_low_thread_runs_while_drawing},
    {"events_after_the_hook_returns", case_events_after_the_hook_returns},
    {"second_start_waits_for_the_first", case_second_start_waits_for_the_first},
    {"task_is_copied_at_start", case_task_is_copied_at_start},
    {"audio_waits_for_drawing_and_stays_synchronous", case_audio_waits_for_drawing_and_stays_synchronous},
};

int main(int argc, char **argv) {
    size_t i;
    int failures = 0;
    for (i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        pid_t pid;
        int status;
        if (argc > 1 && strcmp(argv[1], cases[i].name) != 0) {
            continue;
        }
        pid = fork();
        if (pid == 0) {
            alarm(5);
            rs64_os_run(cases[i].entry);
            _exit(5);
        }
        waitpid(pid, &status, 0);
        if (!WIFEXITED(status) || WEXITSTATUS(status) != 0) {
            fprintf(stderr, "FAIL %s (status 0x%x)\n", cases[i].name, status);
            failures++;
        }
    }
    if (failures == 0) {
        printf("test_os_sp: ok\n");
    }
    return failures != 0;
}
