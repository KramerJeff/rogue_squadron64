// Material render modes and the frame profiler bars. emitMaterialRenderModeDL / emitMaterialRenderModeDLAlt pick a
// render mode from materialRenderModes / materialRenderModesAlt by the draw flags, the material flags and the cycle
// type, and emit the cycle-type and render-mode commands. emitProfilerBarSegment draws one timing bar (ticks scaled to pixels) when gProfilerBarsEnabled is set;
// recordFrameTimestamp, getTimeSinceLastFrame and getTimeLow32 are the timers behind it.
#include "common.h"

#include "main/080E0.h"
#include "main/display_list_builder.h"
#include "main/render_mode_profiler.h"
#include "PR/os.h"
#include "PR/mbi.h"
#include "PR/sptask.h"
#include "PR/ultratypes.h"
#include "main/video_scheduler.h"

u32 gFrameTimestamp;

struct RenderModes { // the two halves of a G_SETOTHERMODE_L render mode, OR'd together
    u32 cycle1;
    u32 cycle2;
};

struct RenderModes materialRenderModes[] = {
    {0x00442230, 0x00112230},
    {0x00442210, 0x00112210},
    {0x00442220, 0x00112220},
    {0x0C084000, 0x03024000},
    {0x00442230, 0x00112230},
    {0x00442210, 0x00112210},
    {0x00442220, 0x00112220},
    {0x0C084000, 0x03024000},
    {0xC8000000, 0x00112230},
    {0xC8000000, 0x00112210},
    {0xC8000000, 0x00112220},
    {0xC8000000, 0x03024000},
    {0xC4000000, 0x00112230},
    {0xC4000000, 0x00112210},
    {0xC4000000, 0x00112220},
    {0xC4000000, 0x03024000},
    {0x0C080000, 0x00112230},
    {0x0C080000, 0x00112210},
    {0x0C080000, 0x00112220},
    {0x0C080000, 0x03024000},
    {0x0C080000, 0x00112230},
    {0x0C080000, 0x00112210},
    {0x0C080000, 0x00112220},
    {0x0C080000, 0x03024000},
    {0xC8000000, 0x00112230},
    {0xC8000000, 0x00112210},
    {0xC8000000, 0x00112220},
    {0xC8000000, 0x03024000},
    {0xC4000000, 0x00112230},
    {0xC4000000, 0x00112210},
    {0xC4000000, 0x00112220},
    {0xC4000000, 0x03024000},
    {0x00442078, 0x00112078},
    {0x00442058, 0x00112058},
    {0x00442068, 0x00112068},
    {0x00442048, 0x00112048},
    {0x00442078, 0x00112078},
    {0x00442058, 0x00112058},
    {0x00442068, 0x00112068},
    {0x00442048, 0x00112048},
    {0xC8000000, 0x00112078},
    {0xC8000000, 0x00112058},
    {0xC8000000, 0x00112068},
    {0xC8000000, 0x00112048},
    {0xC4000000, 0x00112078},
    {0xC4000000, 0x00112058},
    {0xC4000000, 0x00112068},
    {0xC4000000, 0x00112048},
    {0x0C080000, 0x00112078},
    {0x0C080000, 0x00112058},
    {0x0C080000, 0x00112068},
    {0x0C080000, 0x00112048},
    {0x0C080000, 0x00112078},
    {0x0C080000, 0x00112058},
    {0x0C080000, 0x00112068},
    {0x0C080000, 0x00112048},
    {0xC8000000, 0x00112078},
    {0xC8000000, 0x00112058},
    {0xC8000000, 0x00112068},
    {0xC8000000, 0x00112048},
    {0xC4000000, 0x00112078},
    {0xC4000000, 0x00112058},
    {0xC4000000, 0x00112068},
    {0xC4000000, 0x00112048},
};

struct RenderModes materialRenderModesAlt[] = {
    {0x00404A50, 0x00104A50},
    {0x00404A50, 0x00104A50},
    {0x00404A50, 0x00104A50},
    {0x00404240, 0x00104240},
    {0x00404A50, 0x00104A50},
    {0x00404A50, 0x00104A50},
    {0x00404A50, 0x00104A50},
    {0x00404240, 0x00104240},
    {0xC8000000, 0x00104A50},
    {0xC8000000, 0x00104A50},
    {0xC8000000, 0x00104A50},
    {0xC8000000, 0x00104240},
    {0xC4000000, 0x00104A50},
    {0xC4000000, 0x00104A50},
    {0xC4000000, 0x00104A50},
    {0xC4000000, 0x00104240},
    {0x0C080000, 0x00104A50},
    {0x0C080000, 0x00104A50},
    {0x0C080000, 0x00104A50},
    {0x0C080000, 0x00104240},
    {0x0C080000, 0x00104A50},
    {0x0C080000, 0x00104A50},
    {0x0C080000, 0x00104A50},
    {0x0C080000, 0x00104240},
    {0xC8000000, 0x00104A50},
    {0xC8000000, 0x00104A50},
    {0xC8000000, 0x00104A50},
    {0xC8000000, 0x00104240},
    {0xC4000000, 0x00104A50},
    {0xC4000000, 0x00104A50},
    {0xC4000000, 0x00104A50},
    {0xC4000000, 0x00104240},
    {0x004049D8, 0x001049D8},
    {0x004049D8, 0x001049D8},
    {0x004049D8, 0x001049D8},
    {0x004041C8, 0x001041C8},
    {0x004049D8, 0x001049D8},
    {0x004049D8, 0x001049D8},
    {0x004049D8, 0x001049D8},
    {0x004041C8, 0x001041C8},
    {0xC8000000, 0x001049D8},
    {0xC8000000, 0x001049D8},
    {0xC8000000, 0x001049D8},
    {0xC8000000, 0x001041C8},
    {0xC4000000, 0x001049D8},
    {0xC4000000, 0x001049D8},
    {0xC4000000, 0x001049D8},
    {0xC4000000, 0x001041C8},
    {0x0C080000, 0x001049D8},
    {0x0C080000, 0x001049D8},
    {0x0C080000, 0x001049D8},
    {0x0C080000, 0x001041C8},
    {0x0C080000, 0x001049D8},
    {0x0C080000, 0x001049D8},
    {0x0C080000, 0x001049D8},
    {0x0C080000, 0x001041C8},
    {0xC8000000, 0x001049D8},
    {0xC8000000, 0x001049D8},
    {0xC8000000, 0x001049D8},
    {0xC8000000, 0x001041C8},
    {0xC4000000, 0x001049D8},
    {0xC4000000, 0x001049D8},
    {0xC4000000, 0x001049D8},
    {0xC4000000, 0x001041C8},
};

u8 gProfilerBarsEnabled = 1;

// DO NOT DELETE US WE ARE REQUIRED FOR MATCHING
u8 data_pad_80038CE1 = 0xBD;
u8 data_pad_80038CE2 = 0xFF;
u8 data_pad_80038CE3 = 0xE0;
u8 data_pad_80038CE4 = 0xAF;
u8 data_pad_80038CE5 = 0xB0;
u8 data_pad_80038CE6 = 0x00;
u8 data_pad_80038CE7 = 0x10;
u8 data_pad_80038CE8 = 0x00;
u8 data_pad_80038CE9 = 0x80;
u8 data_pad_80038CEA = 0x80;
u8 data_pad_80038CEB = 0x21;
u8 data_pad_80038CEC = 0xAF;
u8 data_pad_80038CED = 0xBF;
u8 data_pad_80038CEE = 0x00;
u8 data_pad_80038CEF = 0x18;

extern u8 gAlphaCompareOn;
extern u8 gCurMaterialRenderMode;
extern Gfx *gDLChunkEnd;

// Starts a new display list chunk when the current one is full.
#define DL_ENSURE(dl)                       \
    if ((dl) >= gDLChunkEnd) {      \
        gSPLine3D((dl), 0, 0, 0);           \
        (dl) = allocateDisplayListBuffer(); \
    }

Gfx *emitMaterialRenderModeDL(Gfx *dl, s32 flags, s32 materialFlags) {
    u32 mode;
    u32 mask;
    u32 modeByte;
    Gfx *renderModeCmd;
    Gfx *cycleTypeCmd;

    mask = ~(0x2000 & -(gAlphaCompareOn != 0));
    mode = 0;
    if (!(flags & 0x10000)) {
        mode = (gFrameRenderState.fogEnabled != 0) << 3;
    }
    if ((materialFlags & 0x14) == 4) {
        mode |= 4;
    }
    switch (gVideoFlags[1]) {
    case 1:
        mode |= 0x20;
        break;
    case 2:
        mode |= 0x20;
        mask &= ~0x40;
        break;
    }
    if (flags & 0x20000) {
        mode |= 1;
    }
    if (flags & 0x40000) {
        mode |= 2;
    }
    DL_ENSURE(dl);
    if ((gCurMaterialRenderMode & 0x7F) == 2) {
        cycleTypeCmd = dl++;
        cycleTypeCmd->words.w0 = 0xBA001402;
        cycleTypeCmd->words.w1 = 0x100000;
        modeByte = (u8)mode;
        if (!(flags & 0x10000) && gFrameRenderState.fogEnabled != 0) {
            mode = modeByte | 0x18;
        } else {
            mode = modeByte | 0x10;
        }
    } else {
        cycleTypeCmd = dl++;
        cycleTypeCmd->words.w0 = 0xBA001402;
        cycleTypeCmd->words.w1 = 0;
    }
    DL_ENSURE(dl);
    renderModeCmd = dl++;
    renderModeCmd->words.w0 = 0xB900031D;
    renderModeCmd->words.w1 = mask & (materialRenderModes[(u8)mode].cycle1 | materialRenderModes[(u8)mode].cycle2);
    return dl;
}

Gfx *emitMaterialRenderModeDLAlt(Gfx *dl, s32 flags, s32 materialFlags) {
    u32 mode;
    u32 modeByte;
    s32 level;
    Gfx *renderModeCmd;
    Gfx *cycleTypeCmd;

    mode = 0;
    if (!(flags & 0x10000)) {
        mode = (gFrameRenderState.fogEnabled != 0) << 3;
    }
    if ((materialFlags & 0x14) == 4) {
        mode |= 4;
    }
    level = gVideoFlags[1];
    if (level < 3) {
        if (level != 0) {
            mode |= 0x20;
        }
    }
    if (flags & 0x20000) {
        mode |= 1;
    }
    if (flags & 0x40000) {
        mode |= 2;
    }
    DL_ENSURE(dl);
    if ((gCurMaterialRenderMode & 0x7F) == 2) {
        cycleTypeCmd = dl++;
        cycleTypeCmd->words.w0 = 0xBA001402;
        cycleTypeCmd->words.w1 = 0x100000;
        modeByte = (u8)mode;
        if (!(flags & 0x10000) && gFrameRenderState.fogEnabled != 0) {
            mode = modeByte | 0x18;
        } else {
            mode = modeByte | 0x10;
        }
    } else {
        cycleTypeCmd = dl++;
        cycleTypeCmd->words.w0 = 0xBA001402;
        cycleTypeCmd->words.w1 = 0;
    }
    DL_ENSURE(dl);
    renderModeCmd = dl++;
    renderModeCmd->words.w0 = 0xB900031D;
    renderModeCmd->words.w1 = materialRenderModesAlt[(u8)mode].cycle1 | materialRenderModesAlt[(u8)mode].cycle2;
    return dl;
}

void recordFrameTimestamp(void) {
    gFrameTimestamp = osGetTime();
}

u32 getTimeLow32(void) {
    return osGetTime();
}

u32 getTimeSinceLastFrame(void) {
    return osGetTime() - gFrameTimestamp;
}

void setProfilerBarsEnabled(u8 enabled) {
    gProfilerBarsEnabled = enabled;
}

Gfx *emitProfilerBarSegment(Gfx *dl, u32 ticks, s16 y, u8 r, u8 g, u8 b) {
    u64 nanos;
    u32 width;

    if (gProfilerBarsEnabled != 0) {
        nanos = (u64)ticks * 1000000000 / osClockRate;
        width = nanos * 32 / 0x32DCD5;
        if (width >= 0x141U) {
            width = 0x140;
        }
        DL_ENSURE(dl);
        gDPPipeSync(dl++);
        DL_ENSURE(dl);
        gDPSetRenderMode(dl++, G_RM_OPA_SURF, G_RM_OPA_SURF2);
        DL_ENSURE(dl);
        gDPSetCycleType(dl++, G_CYC_FILL);
        DL_ENSURE(dl);
        gDPSetFillColor(dl++, 0x42114211);
        DL_ENSURE(dl);
        gDPFillRectangle(dl++, 0, y, 160, y + 3);
        DL_ENSURE(dl);
        gDPPipeSync(dl++);
        DL_ENSURE(dl);
        gDPSetFillColor(dl++, 0x21092109);
        DL_ENSURE(dl);
        gDPFillRectangle(dl++, 161, y, 320, y + 3);
        DL_ENSURE(dl);
        gDPPipeSync(dl++);
        DL_ENSURE(dl);
        gDPSetFillColor(dl++, (GPACK_RGBA5551(r, g, b, 1) << 16) | GPACK_RGBA5551(r, g, b, 1));
        DL_ENSURE(dl);
        gDPFillRectangle(dl++, 0, y, width, y + 3);
    }
    return dl;
}

INCLUDE_ASM("asm/nonmatchings/main/render_mode_profiler", fake_func_80024128);
