#include "PR/ultratypes.h"
#include <PR/os_cont.h>
#include <PR/os_eeprom.h>
#include <PR/os_pi.h>
#include <PR/os_exception.h>
#include <PR/os_system.h>
#include <PR/os_time.h>
#include <PR/os_vi.h>
#include <PR/mbi.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#include "../src/os/os_internal.h"

#undef errno

static OSMesgQueue queue;
static OSMesg queue_buf[64];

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

static void case_time_rate(void) {
    struct timespec h0, h1;
    OSTime a;
    OSTime b;
    double d;
    double host;
    clock_gettime(CLOCK_MONOTONIC, &h0);
    a = osGetTime();
    sleep_ms(200);
    b = osGetTime();
    clock_gettime(CLOCK_MONOTONIC, &h1);
    d = (double)(b - a);
    host = (double)(h1.tv_sec - h0.tv_sec) + (double)(h1.tv_nsec - h0.tv_nsec) / 1e9;
    if (host < 0.2 || d < 46875000.0 * 0.2 * 0.98 || d > 46875000.0 * host * 1.01) {
        fail("osGetTime rate");
    }
    if (osClockRate != 46875000) {
        fail("osClockRate");
    }
    exit(0);
}

static int count_vi(u32 retrace, long ms) {
    OSMesg m;
    int n = 0;
    struct timespec end, now;
    osCreateMesgQueue(&queue, queue_buf, 64);
    osCreateViManager(OS_PRIORITY_VIMGR);
    osViSetEvent(&queue, (OSMesg)1, retrace);
    clock_gettime(CLOCK_MONOTONIC, &end);
    end.tv_nsec += ms * 1000000L;
    end.tv_sec += end.tv_nsec / 1000000000L;
    end.tv_nsec %= 1000000000L;
    for (;;) {
        clock_gettime(CLOCK_MONOTONIC, &now);
        if (now.tv_sec > end.tv_sec || (now.tv_sec == end.tv_sec && now.tv_nsec >= end.tv_nsec)) {
            break;
        }
        osRecvMesg(&queue, &m, OS_MESG_BLOCK);
        n++;
    }
    return n;
}

static void case_vi_every_retrace(void) {
    int n = count_vi(1, 500);
    if (n < 27 || n > 33) {
        fprintf(stderr, "vi count %d\n", n);
        exit(1);
    }
    exit(0);
}

static void case_vi_every_second_retrace(void) {
    int n = count_vi(2, 500);
    if (n < 13 || n > 17) {
        fprintf(stderr, "vi count %d\n", n);
        exit(1);
    }
    exit(0);
}

static u8 test_rom[64];

static void case_pi_dma(void) {
    OSIoMesg mb;
    OSMesg m = NULL;
    u8 dst[16];
    int i;
    for (i = 0; i < 64; i++) {
        test_rom[i] = (u8)i;
    }
    rs64_rom_set_for_test(test_rom, sizeof(test_rom));
    osCreateMesgQueue(&queue, queue_buf, 4);
    osCreatePiManager(OS_PRIORITY_PIMGR, &queue, queue_buf, 4);
    osPiStartDma(&mb, OS_MESG_PRI_NORMAL, OS_READ, 0xB0000010, dst, 16, &queue);
    osRecvMesg(&queue, &m, OS_MESG_BLOCK);
    if (m != (OSMesg)&mb || mb.hdr.retQueue != &queue || mb.size != 16) {
        fail("dma message");
    }
    for (i = 0; i < 16; i++) {
        if (dst[i] != 16 + i) {
            fail("dma bytes");
        }
    }
    exit(0);
}

static void case_pi_high_priority_first(void) {
    OSIoMesg a, b;
    OSMesg m = NULL;
    u8 dst[4];
    rs64_rom_set_for_test(test_rom, sizeof(test_rom));
    osCreateMesgQueue(&queue, queue_buf, 4);
    osPiStartDma(&a, OS_MESG_PRI_NORMAL, OS_READ, 0xB0000000, dst, 4, &queue);
    osPiStartDma(&b, OS_MESG_PRI_HIGH, OS_READ, 0xB0000000, dst, 4, &queue);
    osRecvMesg(&queue, &m, OS_MESG_BLOCK);
    exit(m == (OSMesg)&b ? 0 : 1);
}

static int hook_calls;

static void count_hook(OSTask *t) {
    hook_calls++;
}

static void case_sp_events(void) {
    static OSMesgQueue sp, dp;
    static OSMesg spb[4], dpb[4];
    OSTask task;
    memset(&task, 0, sizeof(task));
    osCreateMesgQueue(&sp, spb, 4);
    osCreateMesgQueue(&dp, dpb, 4);
    osSetEventMesg(OS_EVENT_SP, &sp, (OSMesg)0x81);
    osSetEventMesg(OS_EVENT_DP, &dp, (OSMesg)0x82);
    rs64_gfx_task_hook = count_hook;
    task.t.type = M_GFXTASK;
    osSpTaskLoad(&task);
    osSpTaskStartGo(&task);
    osRecvMesg(&sp, NULL, OS_MESG_BLOCK);
    osRecvMesg(&dp, NULL, OS_MESG_BLOCK);
    if (hook_calls != 1) {
        fail("gfx task events");
    }
    task.t.type = M_AUDTASK;
    osSpTaskLoad(&task);
    osSpTaskStartGo(&task);
    if (sp.validCount != 1 || dp.validCount != 0 || hook_calls != 1) {
        fail("audio task events");
    }
    exit(0);
}

static int audio_calls;
static int audio_saw_signal;
static OSMesgQueue *audio_sp;

static void audio_hook(OSTask *task) {
    audio_calls++;
    audio_saw_signal = audio_sp->validCount;
}

static void case_audio_task_runs_hook_then_signals(void) {
    static OSMesgQueue sp;
    static OSMesg spb[4];
    OSTask task;
    memset(&task, 0, sizeof(task));
    osCreateMesgQueue(&sp, spb, 4);
    osSetEventMesg(OS_EVENT_SP, &sp, (OSMesg)0x81);
    audio_sp = &sp;
    rs64_gfx_task_hook = count_hook;
    rs64_audio_task_hook = audio_hook;
    task.t.type = M_AUDTASK;
    osSpTaskLoad(&task);
    osSpTaskStartGo(&task);
    if (audio_calls != 1 || audio_saw_signal != 0 || sp.validCount != 1 || hook_calls != 0) {
        fail("audio hook runs once before the SP event");
    }
    task.t.type = M_GFXTASK;
    osSpTaskLoad(&task);
    osSpTaskStartGo(&task);
    osRecvMesg(&sp, NULL, OS_MESG_BLOCK);
    osRecvMesg(&sp, NULL, OS_MESG_BLOCK);
    if (audio_calls != 1 || hook_calls != 1) {
        fail("graphics task after an audio task");
    }
    exit(0);
}

static void case_eeprom(void) {
    u8 w[8] = {1, 2, 3, 4, 5, 6, 7, 8};
    u8 r[8];
    if (osEepromProbe(&queue) != EEPROM_TYPE_4K) {
        fail("probe");
    }
    if (osEepromLongWrite(&queue, 3, w, 8) != 0 || osEepromLongRead(&queue, 3, r, 8) != 0 || memcmp(w, r, 8) != 0) {
        fail("round trip");
    }
    if (osEepromLongRead(&queue, 64, r, 8) != -1) {
        fail("out of range");
    }
    exit(0);
}

static void case_controller(void) {
    u8 bits = 0;
    OSContStatus st[4];
    OSContPad pad[4];
    osCreateMesgQueue(&queue, queue_buf, 4);
    osSetEventMesg(OS_EVENT_SI, &queue, (OSMesg)5);
    if (osContInit(&queue, &bits, st) != 0 || bits != 1 || st[0].type != CONT_TYPE_NORMAL ||
        st[1].errno != CONT_NO_RESPONSE_ERROR) {
        fail("init");
    }
    osContStartReadData(&queue);
    osRecvMesg(&queue, NULL, OS_MESG_BLOCK);
    memset(pad, 0xFF, sizeof(pad));
    osContGetReadData(pad);
    if (pad[0].button != 0 || pad[0].errno != 0 || pad[1].errno != CONT_NO_RESPONSE_ERROR) {
        fail("read");
    }
    exit(0);
}

struct test_case {
    const char *name;
    void (*entry)(void);
};

static const struct test_case cases[] = {
    {"time_rate", case_time_rate},
    {"vi_every_retrace", case_vi_every_retrace},
    {"vi_every_second_retrace", case_vi_every_second_retrace},
    {"pi_dma", case_pi_dma},
    {"pi_high_priority_first", case_pi_high_priority_first},
    {"sp_events", case_sp_events},
    {"audio_task_runs_hook_then_signals", case_audio_task_runs_hook_then_signals},
    {"eeprom", case_eeprom},
    {"controller", case_controller},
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
    return failures != 0;
}
