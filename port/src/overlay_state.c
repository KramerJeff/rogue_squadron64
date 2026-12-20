#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "overlay_state.h"

void rs64_sp_wait_idle(void);

extern char __start_rs64_ovl_mission_data[] __attribute__((weak));
extern char __stop_rs64_ovl_mission_data[] __attribute__((weak));
extern char __start_rs64_ovl_mission_bss[] __attribute__((weak));
extern char __stop_rs64_ovl_mission_bss[] __attribute__((weak));
extern char __start_rs64_ovl_menu_data[] __attribute__((weak));
extern char __stop_rs64_ovl_menu_data[] __attribute__((weak));
extern char __start_rs64_ovl_menu_bss[] __attribute__((weak));
extern char __stop_rs64_ovl_menu_bss[] __attribute__((weak));
extern char __start_rs64_ovl_cinematic_data[] __attribute__((weak));
extern char __stop_rs64_ovl_cinematic_data[] __attribute__((weak));
extern char __start_rs64_ovl_cinematic_bss[] __attribute__((weak));
extern char __stop_rs64_ovl_cinematic_bss[] __attribute__((weak));

struct overlay_ranges {
    char *data;
    char *data_end;
    char *bss;
    char *bss_end;
    char *saved;
};

static struct overlay_ranges overlays[3];

static size_t span(const char *start, const char *end) {
    return start != NULL && end > start ? (size_t)(end - start) : 0;
}

void rs64_overlay_snapshot(void) {
    int i;
    overlays[0] = (struct overlay_ranges){ __start_rs64_ovl_mission_data, __stop_rs64_ovl_mission_data,
                                           __start_rs64_ovl_mission_bss, __stop_rs64_ovl_mission_bss, NULL };
    overlays[1] = (struct overlay_ranges){ __start_rs64_ovl_menu_data, __stop_rs64_ovl_menu_data,
                                           __start_rs64_ovl_menu_bss, __stop_rs64_ovl_menu_bss, NULL };
    overlays[2] = (struct overlay_ranges){ __start_rs64_ovl_cinematic_data, __stop_rs64_ovl_cinematic_data,
                                           __start_rs64_ovl_cinematic_bss, __stop_rs64_ovl_cinematic_bss, NULL };
    for (i = 0; i < 3; i++) {
        size_t size = span(overlays[i].data, overlays[i].data_end);
        if (size == 0) {
            continue;
        }
        overlays[i].saved = malloc(size);
        if (overlays[i].saved == NULL) {
            fprintf(stderr, "rs64: no memory for the overlay %d snapshot\n", i);
            abort();
        }
        memcpy(overlays[i].saved, overlays[i].data, size);
    }
}

void rs64_overlay_restore(int overlay) {
    struct overlay_ranges *o;
    if (overlay < 0 || overlay >= 3) {
        return;
    }
    o = &overlays[overlay];
    rs64_sp_wait_idle();
    if (o->saved != NULL) {
        memcpy(o->data, o->saved, span(o->data, o->data_end));
    }
    if (span(o->bss, o->bss_end) != 0) {
        memset(o->bss, 0, span(o->bss, o->bss_end));
    }
}
