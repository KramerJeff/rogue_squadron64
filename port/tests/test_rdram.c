#include "PR/ultratypes.h"
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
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
    check(end - base == 8 * 1024 * 1024, "arena is 8 MiB");
    check((u8 *)(uintptr_t)(s32)(uintptr_t)(end - 1) == end - 1, "arena addresses survive s32");
    check(((uintptr_t)base & 63) == 0, "arena is 64-byte aligned");
    memset(base, 0xA5, (size_t)(end - base));
    check(base[0] == 0xA5 && end[-1] == 0xA5, "arena writable");
    block = malloc(64);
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
    return failures != 0;
}
