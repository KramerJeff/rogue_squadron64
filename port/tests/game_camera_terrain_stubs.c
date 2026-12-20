#include <string.h>

#include "PR/ultratypes.h"

u8 gCinematicActive;
u8 gGameSettings[0x200];
u32 gMissionFlags;
u8 gDebugFreeCameraActive;
s32 gSceneViSetFlags;
s32 gSceneViClearFlags;
void *gGridLitColorBufs[2];
s32 gGridLitColorBufCount;
s32 gGridLitColorBufsLeft;
u8 (*gGridLitColorBufsFrame)[100];
u32 gFrameCounter;

static u8 cells[64][0x100] __attribute__((aligned(16)));

void *rs64t_terrain_cell(int i) {
    return cells[i];
}

void recycleGridCellToFreeList(void) {
}

void *getGridCellValueAt(s32 x, s32 z, s32 create) {
    (void)create;
    if (x < 0 || z < 0 || x >= 8 || z >= 8) {
        return NULL;
    }
    return cells[z * 8 + x];
}

void touchGridCell(void *cell, f32 t) {
    (void)cell;
    (void)t;
}

void updateGridCellColors(void *cell) {
    (void)cell;
}

void applyWaterTileHeights(void *cell, void *face, s32 level, s32 flags) {
    (void)cell;
    (void)face;
    (void)level;
    (void)flags;
}

s32 setFogParams(s32 r, s32 g, s32 b, f32 near, f32 scale) {
    (void)r;
    (void)g;
    (void)b;
    (void)near;
    (void)scale;
    return 0;
}

s32 setFogEnabled(s8 on) {
    (void)on;
    return 0;
}

s32 slotDispatcherIter(u16 slot, s32 msg, void *arg) {
    (void)slot;
    (void)msg;
    (void)arg;
    return 0;
}

u8 isTowCableDetached(void) {
    return 0;
}

s32 requestViFlagsSet(s32 flags) {
    (void)flags;
    return 0;
}

s32 requestViFlagsClear(s32 flags) {
    (void)flags;
    return 0;
}
