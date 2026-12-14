#include "PR/ultratypes.h"
#include <PR/os_ai.h>
#include <PR/os_message.h>
#include <PR/rcp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#include "../src/os/os_internal.h"

static OSMesgQueue queue;
static OSMesg queue_buf[64];
static u8 buffers[4][0x300];
static u8 heard[0x300];
static u32 heard_size;
static u32 heard_rate;
static int heard_count;

static void fail(const char *what) {
    fprintf(stderr, "%s\n", what);
    exit(1);
}

static double now_ms(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec * 1000.0 + t.tv_nsec / 1e6;
}

static void sleep_ms(long ms) {
    struct timespec t;
    t.tv_sec = ms / 1000;
    t.tv_nsec = (ms % 1000) * 1000000L;
    nanosleep(&t, NULL);
}

static void listen(const u8 *bytes, u32 size, u32 rate) {
    memcpy(heard, bytes, size < sizeof(heard) ? size : sizeof(heard));
    heard_size = size;
    heard_rate = rate;
    heard_count++;
}

static void case_events_at_buffer_rate(void) {
    OSMesg m;
    int events = 0;
    double start;
    double took;
    osCreateMesgQueue(&queue, queue_buf, 64);
    osSetEventMesg(OS_EVENT_AI, &queue, (OSMesg)1);
    if (osAiSetFrequency(22050) != 22050) {
        fail("frequency");
    }
    start = now_ms();
    osAiSetNextBuffer(buffers[0], 0x300);
    osAiSetNextBuffer(buffers[1], 0x300);
    while (events < 10) {
        osRecvMesg(&queue, &m, OS_MESG_BLOCK);
        events++;
        osAiSetNextBuffer(buffers[events & 3], 0x300);
    }
    took = now_ms() - start;
    if (took < 77.0 || took > 110.0) {
        fprintf(stderr, "10 buffers took %.1f ms\n", took);
        fail("buffer rate");
    }
    exit(0);
}

static void case_rejects_third_buffer(void) {
    osAiSetFrequency(22050);
    if (osAiSetNextBuffer(buffers[0], 0x300) != 0 || osAiSetNextBuffer(buffers[1], 0x300) != 0) {
        fail("two buffers accepted");
    }
    if ((osAiGetStatus() & AI_STATUS_FIFO_FULL) == 0) {
        fail("status full");
    }
    if (osAiSetNextBuffer(buffers[2], 0x300) != -1) {
        fail("third buffer rejected");
    }
    exit(0);
}

static void case_length_counts_down(void) {
    static u8 big[0x300 * 20];
    u32 a;
    u32 b;
    osAiSetFrequency(22050);
    osAiSetNextBuffer(big, sizeof(big));
    sleep_ms(20);
    a = osAiGetLength();
    sleep_ms(50);
    b = osAiGetLength();
    if (a == 0 || a > sizeof(big) || b >= a || b == 0) {
        fprintf(stderr, "lengths %u then %u\n", a, b);
        fail("length counts down");
    }
    exit(0);
}

static void case_sink_hears_each_buffer(void) {
    OSMesg m;
    int i;
    for (i = 0; i < 0x300; i++) {
        buffers[0][i] = (u8)i;
    }
    rs64_ai_set_sink(listen);
    osCreateMesgQueue(&queue, queue_buf, 64);
    osSetEventMesg(OS_EVENT_AI, &queue, (OSMesg)1);
    osAiSetFrequency(32000);
    osAiSetNextBuffer(buffers[0], 0x300);
    osRecvMesg(&queue, &m, OS_MESG_BLOCK);
    if (heard_count != 1 || heard_size != 0x300 || heard_rate != 32000 || memcmp(heard, buffers[0], 0x300) != 0) {
        fail("sink hears the buffer");
    }
    exit(0);
}

static const struct {
    const char *name;
    void (*entry)(void);
} cases[] = {
    {"events_at_buffer_rate", case_events_at_buffer_rate},
    {"rejects_third_buffer", case_rejects_third_buffer},
    {"length_counts_down", case_length_counts_down},
    {"sink_hears_each_buffer", case_sink_hears_each_buffer},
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
