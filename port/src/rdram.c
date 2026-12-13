#define _GNU_SOURCE
#include <execinfo.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <ucontext.h>
#include <unistd.h>

#include "rdram.h"

#define RDRAM_SIZE (8 * 1024 * 1024)
#define RDRAM_ADDRESS 0x10000000ULL
#define LOW_START 0x10000ULL
#define LOW_END 0x100000000ULL

static u8 *arena;

static void make_arena(void) {
    void *p;
    if (arena != NULL) {
        return;
    }
    p = mmap((void *)(uintptr_t)RDRAM_ADDRESS, RDRAM_SIZE, PROT_READ | PROT_WRITE,
             MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0);
    if (p == MAP_FAILED || (uintptr_t)p != RDRAM_ADDRESS) {
        fprintf(stderr, "rs64: cannot map the RDRAM arena\n");
        abort();
    }
    arena = p;
}

u8 *rs64_rdram_base(void) {
    make_arena();
    return arena;
}

u8 *rs64_rdram_end(void) {
    make_arena();
    return arena + RDRAM_SIZE;
}

static void reserve(unsigned long long from, unsigned long long to) {
    if (to <= from) {
        return;
    }
    mmap((void *)(uintptr_t)from, (size_t)(to - from), PROT_NONE,
         MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE | MAP_FIXED_NOREPLACE, -1, 0);
}

void rs64_guard_low_memory(void) {
    make_arena();
#ifdef __linux__
    FILE *maps = fopen("/proc/self/maps", "r");
    unsigned long long cursor = LOW_START;
    char line[512];
    if (maps == NULL) {
        return;
    }
    while (cursor < LOW_END && fgets(line, sizeof(line), maps) != NULL) {
        unsigned long long lo, hi;
        if (sscanf(line, "%llx-%llx", &lo, &hi) != 2) {
            continue;
        }
        if (lo > cursor) {
            reserve(cursor, lo < LOW_END ? lo : LOW_END);
        }
        if (hi > cursor) {
            cursor = hi;
        }
    }
    fclose(maps);
    if (cursor < LOW_END) {
        reserve(cursor, LOW_END);
    }
#endif
}

static void on_crash(int sig, siginfo_t *info, void *ctx) {
    char msg[160];
    void *frames[64];
    ucontext_t *uc = ctx;
    void *pc = NULL;
    int n;
#if defined(__x86_64__)
    pc = (void *)uc->uc_mcontext.gregs[REG_RIP];
#elif defined(__aarch64__)
    pc = (void *)uc->uc_mcontext.pc;
#endif
    n = snprintf(msg, sizeof(msg), "crash: signal %d at address %p pc %p\n", sig, info->si_addr, pc);
    if (write(2, msg, (size_t)n) < 0) {
    }
    n = backtrace(frames, 64);
    backtrace_symbols_fd(frames, n, 2);
}

void rs64_install_crash_handler(void) {
    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_sigaction = on_crash;
    sa.sa_flags = SA_SIGINFO | SA_RESETHAND;
    sigemptyset(&sa.sa_mask);
    sigaction(SIGSEGV, &sa, NULL);
    sigaction(SIGBUS, &sa, NULL);
    sigaction(SIGILL, &sa, NULL);
    sigaction(SIGFPE, &sa, NULL);
    sigaction(SIGABRT, &sa, NULL);
}
