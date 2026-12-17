#include "PR/ultratypes.h"
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/prctl.h>
#include <sys/wait.h>
#include <unistd.h>

#include "../src/rdram.h"

static int failures;

static void check(int ok, const char *what) {
    if (!ok) {
        fprintf(stderr, "FAIL %s\n", what);
        failures++;
    }
}

static int recurse(volatile int depth) {
    volatile char pad[1024];
    pad[0] = (char)depth;
    return recurse(depth + 1) + pad[0];
}

static int child_report(void (*body)(void), char *err, size_t errlen, int *status) {
    int fds[2];
    pid_t pid;
    size_t got = 0;
    ssize_t n;
    if (pipe(fds) != 0) {
        return -1;
    }
    pid = fork();
    if (pid == 0) {
        close(fds[0]);
        dup2(fds[1], 2);
        rs64_install_crash_handler();
        body();
        _exit(0);
    }
    close(fds[1]);
    while (got < errlen - 1 && (n = read(fds[0], err + got, errlen - 1 - got)) > 0) {
        got += (size_t)n;
    }
    err[got] = '\0';
    close(fds[0]);
    waitpid(pid, status, 0);
    return 0;
}

static void overflow_stack(void) {
    recurse(0);
}

int main(void) {
    u8 *base;
    u8 *end;
    void *block;
    int fds[2];
    pid_t pid;
    int status;
    char err[512];
    ssize_t n;

    rs64_guard_low_memory();
    base = rs64_rdram_base();
    end = rs64_rdram_end();
    check(end - base == 32 * 1024 * 1024, "arena is 32 MiB");
    check((u8 *)(uintptr_t)(s32)(uintptr_t)(end - 1) == end - 1, "arena addresses survive s32");
    check(((uintptr_t)base & 63) == 0, "arena is 64-byte aligned");
    memset(base, 0xA5, (size_t)(end - base));
    check(base[0] == 0xA5 && end[-1] == 0xA5, "arena writable");
    check(rs64_range_aliases(0x7f0010000000ULL, 0x7f0010001000ULL), "a range whose low word is in the arena aliases");
    check(rs64_range_aliases(0x7f000ff00000ULL, 0x7f0010000100ULL), "a range reaching into the arena aliases");
    check(!rs64_range_aliases(0x7f0020000000ULL, 0x7f0020001000ULL), "a range clear of the arena does not alias");
    check(rs64_range_aliases(0x7f0000000000ULL, 0x7f0100000000ULL), "a range of 4 GiB or more aliases");
    do {
        block = malloc(64);
    } while (rs64_range_aliases((uintptr_t)block, (uintptr_t)block + 64));
    check((uintptr_t)base == 0x10000000ULL, "arena at the fixed low address");
    check((uintptr_t)block >= 0x100000000ULL, "malloc above 4 GiB");

    if (pipe(fds) != 0) {
        return 1;
    }
    pid = fork();
    if (pid == 0) {
        volatile u8 *cut;
        close(fds[0]);
        dup2(fds[1], 2);
        rs64_install_crash_handler();
        cut = (volatile u8 *)(uintptr_t)(u32)(uintptr_t)block;
        *cut = 1;
        _exit(0);
    }
    close(fds[1]);
    n = read(fds[0], err, sizeof(err) - 1);
    err[n > 0 ? n : 0] = '\0';
    waitpid(pid, &status, 0);
    check(WIFSIGNALED(status) && WTERMSIG(status) == SIGSEGV, "truncated pointer faults");
    check(strstr(err, "crash: signal 11") != NULL, "crash report printed");
    {
        char big_err[4096];
        int st;
        child_report(overflow_stack, big_err, sizeof(big_err), &st);
        check(strstr(big_err, "crash: signal 11") != NULL, "stack overflow reported");
    }
    {
        int before = prctl(PR_GET_DUMPABLE, 0, 0, 0, 0);
        rs64_stop_core_dumps();
        check(before == 1 && prctl(PR_GET_DUMPABLE, 0, 0, 0, 0) == 0, "core dumps can be switched off");
    }
    {
        u8 *a = rs64_low_alloc(0x28);
        u8 *b = rs64_low_alloc(3);
        u8 *c = rs64_low_alloc(0x100);
        int i, zero = 1;
        check(a != NULL && b != NULL && c != NULL, "low alloc succeeds");
        check((uintptr_t)a < 0x100000000ULL && (uintptr_t)c + 0x100 <= 0x100000000ULL, "low alloc below 4 GiB");
        check(((uintptr_t)a & 15) == 0 && ((uintptr_t)b & 15) == 0 && ((uintptr_t)c & 15) == 0, "low alloc 16-aligned");
        check(b >= a + 0x28 && c >= b + 3, "low allocs do not overlap");
        check(!(a >= rs64_rdram_base() && a < rs64_rdram_end()), "low alloc outside the game arena");
        for (i = 0; i < 0x100; i++) {
            zero &= c[i] == 0;
        }
        check(zero, "low alloc zeroed");
    }
    return failures != 0;
}
