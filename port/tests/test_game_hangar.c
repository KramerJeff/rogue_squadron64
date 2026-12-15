#include "menu_overlay/hangar_scene.c"

#include <stddef.h>
#include <stdio.h>
#include <sys/mman.h>

#include "main/scene_slot_types.h"

static int failures;

static void check(int ok, const char *what) {
    if (!ok) {
        fprintf(stderr, "FAIL %s\n", what);
        failures++;
    }
}

static char *high_string(const char *s) {
    char *p = mmap((void *)0x7e0000000000ULL, 0x1000, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (p == MAP_FAILED) {
        return NULL;
    }
    __builtin_strcpy(p, s);
    return p;
}

static void bay_names_keep_pointers_above_4gb(void) {
    static struct HangarBayDescriptor bays[2];
    char *name = high_string("-redbox#1");

    check(name != NULL, "mmap a high page");
    gHangarBayDescriptorArrayPtr = bays;
    gHangarBayAddCursor = 0;
    check(hangarAddBay(2, name) == 1, "hangarAddBay returns the next index");
    check((char *)gHangarBayDescriptorArrayPtr[0].name == name, "bay name pointer survives");
    check(gHangarBayDescriptorArrayPtr[0].flags.h == 2, "bay flags");
}

static void bay_shadow_overlays_the_shadow_hob(void) {
    size_t node = offsetof(struct HangarBayDescriptor, node);

    check(offsetof(struct HangarBayDescriptor, entries) - node == offsetof(struct ShadowHob, facegroupNext),
          "bay entries sit on the shadow facegroup");
    check(offsetof(struct UnkByteList, entries) == offsetof(struct ShadowHob, faceList) - offsetof(struct ShadowHob, facegroupNext),
          "entry list pointer sits on faceList");
    check(offsetof(struct UnkByteList, count) == offsetof(struct ShadowHob, faceCount) - offsetof(struct ShadowHob, facegroupNext),
          "entry count sits on faceCount");
    check(offsetof(struct HangarBayDescriptor, modelInstance) - node >= sizeof(struct ShadowHob),
          "shadow hob fits before modelInstance");
}

static void hangar_view_reads_as_a_scene_camera(void) {
    check(offsetof(struct HangarView, lights) == offsetof(struct SceneViewCamera, lights), "hangar view lights");
    check(offsetof(struct HangarView, late) == offsetof(struct SceneViewCamera, lateList), "hangar view late");
    check(offsetof(struct HangarView, early) == offsetof(struct SceneViewCamera, earlyList), "hangar view early");
    check(offsetof(struct HangarView, width) == offsetof(struct SceneViewCamera, width), "hangar view width");
    check(offsetof(struct HangarView, nearPlane) == offsetof(struct SceneViewCamera, nearPlane), "hangar view near");
    check(offsetof(struct HangarView, mtx) == offsetof(struct SceneViewCamera, mtx), "hangar view matrix");
}

u16 gCraftShadowTextureIds[14];

s32 resetMeshFrameStamp(struct meshdef1 *m) {
    return 0;
}

void zmemcpy(void *d, void *s, u32 n) {
    __builtin_memcpy(d, s, n);
}

static void shadow_faces_read_in_native_order(void) {
    static const u16 expected[4][4] = { { 0, 3, 4, 1 }, { 1, 4, 5, 2 }, { 3, 6, 7, 4 }, { 4, 7, 8, 5 } };
    static struct ShadowHob hob;
    u8 color[4] = { 1, 2, 3, 0x6E };
    int k;
    int i;

    gCraftShadowTextureIds[5] = 0x55;
    gCraftShadowTextureIds[12] = 0x56;
    hangarInitializeShipShadowHob(&hob, 7, color);
    for (k = 0; k < 4; k++) {
        struct ShadowFace *f = &hob.faces[k];
        u16 *idx = (u16 *)((u8 *)f + (((u32)f->stuffedData >> 16) & 0xFC));
        u8 *col = (u8 *)f + (((u32)f->stuffedData >> 10) & 0xFC);
        check(f->flags == 0x8E, "shadow face flags");
        check(f->materialWord == 7 << 16, "shadow face material");
        for (i = 0; i < 4; i++) {
            check(idx[i] == expected[k][i], "shadow face vertex index");
        }
        check(col == f->col, "shadow face colour offset");
        check(col[3] == 0x6E, "shadow face alpha");
    }
}

int main(void) {
    bay_names_keep_pointers_above_4gb();
    bay_shadow_overlays_the_shadow_hob();
    hangar_view_reads_as_a_scene_camera();
    shadow_faces_read_in_native_order();
    if (failures != 0) {
        return 1;
    }
    printf("test_game_hangar: ok\n");
    return 0;
}
