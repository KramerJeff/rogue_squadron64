#include "os_internal.h"
#include <PR/mbi.h>
#include <PR/os_rdp.h>

void (*rs64_gfx_task_hook)(OSTask *task);
void (*rs64_audio_task_hook)(OSTask *task);

static OSTask *loaded;

void osSpTaskLoad(OSTask *tp) {
    loaded = tp;
}

void osSpTaskStartGo(OSTask *tp) {
    int gfx = tp->t.type == M_GFXTASK;
    if (gfx && rs64_gfx_task_hook != NULL) {
        rs64_gfx_task_hook(tp);
    }
    if (tp->t.type == M_AUDTASK && rs64_audio_task_hook != NULL) {
        rs64_audio_task_hook(tp);
    }
    rs64_os_post_event(OS_EVENT_SP);
    if (gfx) {
        rs64_os_post_event(OS_EVENT_DP);
    }
}

void osSpTaskYield(void) {
}

OSYieldResult osSpTaskYielded(OSTask *tp) {
    return 0;
}

void osDpGetCounters(u32 *counters) {
    int i;
    for (i = 0; i < 4; i++) {
        counters[i] = 0;
    }
}

void osDpSetStatus(u32 data) {
}
