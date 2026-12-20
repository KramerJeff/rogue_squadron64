#define _GNU_SOURCE
#include <execinfo.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/prctl.h>
#include <ucontext.h>
#include <unistd.h>

#include "rdram.h"

#define RDRAM_SIZE (32 * 1024 * 1024)
#define RDRAM_ADDRESS 0x10000000ULL
#define LOW_START 0x10000ULL
#define LOW_END 0x100000000ULL
#define RS64_ALT_STACK_SIZE (64 * 1024)
#define LOW_BLOCK_ADDRESS 0x0F000000ULL
#define LOW_BLOCK_SIZE (1024 * 1024)

static u8 *arena;
static uintptr_t image_base;
static u8 *low_block;
static unsigned int low_used;

int rs64_rdram_try_map(void) {
    void *p;
    if (arena != NULL) {
        return 0;
    }
    p = mmap((void *)(uintptr_t)RDRAM_ADDRESS, RDRAM_SIZE, PROT_READ | PROT_WRITE,
             MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0);
    if (p == MAP_FAILED) {
        return -1;
    }
    if ((uintptr_t)p != RDRAM_ADDRESS) {
        munmap(p, RDRAM_SIZE);
        return -1;
    }
    low_block = mmap((void *)(uintptr_t)LOW_BLOCK_ADDRESS, LOW_BLOCK_SIZE, PROT_READ | PROT_WRITE,
                     MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0);
    if (low_block == MAP_FAILED || (uintptr_t)low_block != LOW_BLOCK_ADDRESS) {
        if (low_block != MAP_FAILED) {
            munmap(low_block, LOW_BLOCK_SIZE);
        }
        low_block = NULL;
        munmap(p, RDRAM_SIZE);
        return -1;
    }
    arena = p;
    return 0;
}

static void make_arena(void) {
    if (rs64_rdram_try_map() != 0) {
        fprintf(stderr, "rs64: cannot map the RDRAM arena or the low block\n");
        abort();
    }
}

u8 *rs64_rdram_base(void) {
    make_arena();
    return arena;
}

u8 *rs64_rdram_end(void) {
    make_arena();
    return arena + RDRAM_SIZE;
}

void *rs64_low_alloc(unsigned int size) {
    u8 *p;
    make_arena();
    if (size > LOW_BLOCK_SIZE - 15 || ((size + 15) & ~15u) > LOW_BLOCK_SIZE - low_used) {
        fprintf(stderr, "rs64: low block full\n");
        abort();
    }
    p = low_block + low_used;
    low_used += (size + 15) & ~15u;
    return p;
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
        fprintf(stderr, "rs64: warning: no /proc/self/maps, so pointers cut to 32 bits will not fault\n");
        return;
    }
    while (fgets(line, sizeof(line), maps) != NULL) {
        unsigned long long lo, hi;
        if (sscanf(line, "%llx-%llx", &lo, &hi) != 2) {
            continue;
        }
        if (lo >= LOW_END && rs64_range_aliases(lo, hi)) {
            fprintf(stderr,
                    "rs64: warning: %llx-%llx cut to 32 bits lands in the game arena; a truncated pointer there "
                    "corrupts game memory instead of faulting\n",
                    lo, hi);
        }
        if (cursor >= LOW_END) {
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

static char *put_text(char *out, const char *s) {
    while (*s != '\0') {
        *out++ = *s++;
    }
    return out;
}

static char *put_hex(char *out, uintptr_t v) {
    char digits[16];
    int n = 0;
    *out++ = '0';
    *out++ = 'x';
    do {
        digits[n++] = "0123456789abcdef"[v & 15];
        v >>= 4;
    } while (v != 0);
    while (n > 0) {
        *out++ = digits[--n];
    }
    return out;
}

void rs64_crash_set_image_base(uintptr_t base) {
    image_base = base;
}

void rs64_stop_core_dumps(void) {
    prctl(PR_SET_DUMPABLE, 0, 0, 0, 0);
}

static volatile sig_atomic_t crash_reported;

static void on_crash(int sig, siginfo_t *info, void *ctx) {
    char msg[160];
    char *out = msg;
    void *frames[64];
    ucontext_t *uc = ctx;
    void *pc = NULL;
    struct sigaction dfl;
    int n;
    if (crash_reported) {
        _exit(128 + sig);
    }
    crash_reported = 1;
#if defined(__x86_64__)
    pc = (void *)uc->uc_mcontext.gregs[REG_RIP];
#elif defined(__aarch64__)
    pc = (void *)uc->uc_mcontext.pc;
#endif
    out = put_text(out, "crash: signal ");
    if (sig >= 10) {
        *out++ = (char)('0' + sig / 10);
    }
    *out++ = (char)('0' + sig % 10);
    out = put_text(out, " at address ");
    out = put_hex(out, (uintptr_t)info->si_addr);
    out = put_text(out, " pc ");
    out = put_hex(out, (uintptr_t)pc);
    *out++ = '\n';
    out = put_text(out, "crash: image base ");
    out = put_hex(out, image_base);
    *out++ = '\n';
    if (write(2, msg, (size_t)(out - msg)) < 0) {
    }
    n = backtrace(frames, 64);
    backtrace_symbols_fd(frames, n, 2);
    rs64_stop_core_dumps();
    memset(&dfl, 0, sizeof(dfl));
    dfl.sa_handler = SIG_DFL;
    sigemptyset(&dfl.sa_mask);
    sigaction(sig, &dfl, NULL);
}

void rs64_install_crash_handler(void) {
    struct sigaction sa;
    stack_t alt;
    void *frames[1];
    backtrace(frames, 1);
    alt.ss_sp = malloc(RS64_ALT_STACK_SIZE);
    alt.ss_size = RS64_ALT_STACK_SIZE;
    alt.ss_flags = 0;
    sigaltstack(&alt, NULL);
    memset(&sa, 0, sizeof(sa));
    sa.sa_sigaction = on_crash;
    sa.sa_flags = SA_SIGINFO | SA_RESETHAND | SA_ONSTACK;
    sigemptyset(&sa.sa_mask);
    sigaction(SIGSEGV, &sa, NULL);
    sigaction(SIGBUS, &sa, NULL);
    sigaction(SIGILL, &sa, NULL);
    sigaction(SIGFPE, &sa, NULL);
    sigaction(SIGABRT, &sa, NULL);
}

static int overlaps(unsigned long long a, unsigned long long b, unsigned long long c, unsigned long long d) {
    return a < d && c < b;
}

int rs64_range_aliases(unsigned long long lo, unsigned long long hi) {
    unsigned long long cut, end;
    if (hi <= lo) {
        return 0;
    }
    if (hi - lo >= LOW_END) {
        return 1;
    }
    cut = lo & 0xFFFFFFFFULL;
    end = cut + (hi - lo);
    return overlaps(cut, end, RDRAM_ADDRESS, RDRAM_ADDRESS + RDRAM_SIZE) ||
           overlaps(cut, end, RDRAM_ADDRESS + LOW_END, RDRAM_ADDRESS + RDRAM_SIZE + LOW_END);
}
