#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "gfx.h"

static int stats = -1;
static unsigned long task_count;

void rs64_gfx_run_task(OSTask *task) {
    u32 list = (u32)(uintptr_t)task->t.data_ptr;
    if (stats < 0) {
        const char *env = getenv("RS64_GFX_STATS");
        stats = env != NULL && env[0] == '1';
    }
    task_count++;
    if (stats) {
        fprintf(stderr, "gfx: task %lu list 0x%08x commands %lu\n", task_count, (unsigned)list, 0UL);
    }
}
