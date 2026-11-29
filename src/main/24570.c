#include "common.h"

#include "main/080E0.h"
#include "main/08510.h"
#include "main/24570.h"

u32 D_main_bss_80128F10;

struct RenderModes {
    u32 c0;
    u32 c1;
};

struct RenderModes D_main_800388E0[] = {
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

struct RenderModes D_main_80038AE0[] = {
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

u8 D_main_80038CE0 = 1;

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

extern u8 D_main_bss_801143A8;
extern u8 D_main_bss_8011A861;
extern u8 D_main_bss_8011A898;
extern u8 D_main_bss_8011A908;
extern Gfx *D_main_bss_801163D4;

// Starts a new display list chunk when the current one is full.
#define DL_ENSURE(dl)                       \
    if ((dl) >= D_main_bss_801163D4) {      \
        gSPLine3D((dl), 0, 0, 0);           \
        (dl) = allocateDisplayListBuffer(); \
    }

Gfx *emitMaterialRenderModeDL(Gfx *dl, s32 flags, s32 arg2) {
    u32 mode;
    u32 mask;
    u32 m2;
    Gfx *g2;
    Gfx *g;

    mask = ~(0x2000 & -(D_main_bss_801143A8 != 0));
    mode = 0;
    if (!(flags & 0x10000)) {
        mode = (D_main_bss_8011A898 != 0) << 3;
    }
    if ((arg2 & 0x14) == 4) {
        mode |= 4;
    }
    switch (D_main_bss_8011A861) {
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
    if ((D_main_bss_8011A908 & 0x7F) == 2) {
        g = dl++;
        g->words.w0 = 0xBA001402;
        g->words.w1 = 0x100000;
        m2 = (u8)mode;
        if (!(flags & 0x10000) && D_main_bss_8011A898 != 0) {
            mode = m2 | 0x18;
        } else {
            mode = m2 | 0x10;
        }
    } else {
        g = dl++;
        g->words.w0 = 0xBA001402;
        g->words.w1 = 0;
    }
    DL_ENSURE(dl);
    g2 = dl++;
    g2->words.w0 = 0xB900031D;
    g2->words.w1 = mask & (D_main_800388E0[(u8)mode].c0 | D_main_800388E0[(u8)mode].c1);
    return dl;
}

Gfx *emitMaterialRenderModeDLAlt(Gfx *dl, s32 flags, s32 arg2) {
    u32 mode;
    u32 m2;
    s32 t;
    Gfx *g2;
    Gfx *g;

    mode = 0;
    if (!(flags & 0x10000)) {
        mode = (D_main_bss_8011A898 != 0) << 3;
    }
    if ((arg2 & 0x14) == 4) {
        mode |= 4;
    }
    t = D_main_bss_8011A861;
    if (t < 3) {
        if (t != 0) {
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
    if ((D_main_bss_8011A908 & 0x7F) == 2) {
        g = dl++;
        g->words.w0 = 0xBA001402;
        g->words.w1 = 0x100000;
        m2 = (u8)mode;
        if (!(flags & 0x10000) && D_main_bss_8011A898 != 0) {
            mode = m2 | 0x18;
        } else {
            mode = m2 | 0x10;
        }
    } else {
        g = dl++;
        g->words.w0 = 0xBA001402;
        g->words.w1 = 0;
    }
    DL_ENSURE(dl);
    g2 = dl++;
    g2->words.w0 = 0xB900031D;
    g2->words.w1 = D_main_80038AE0[(u8)mode].c0 | D_main_80038AE0[(u8)mode].c1;
    return dl;
}

void recordFrameTimestamp(void) {
    D_main_bss_80128F10 = osGetTime();
}

u32 getTimeLow32(void) {
    return osGetTime();
}

u32 getTimeSinceLastFrame(void) {
    return osGetTime() - D_main_bss_80128F10;
}

void setProfilerBarGate(u8 arg0) {
    D_main_80038CE0 = arg0;
}

INCLUDE_ASM("asm/nonmatchings/main/24570", emitProfilerBarSegment);

#if 0
// NON_MATCHING: score 2 - code is identical; only the two 64-bit divide calls name __udivdi3 where the target names u64DivU64 (needs a symbol rename)
Gfx *emitProfilerBarSegment(Gfx *dl, u32 ticks, s16 y, u8 r, u8 g, u8 b) {
    u64 nanos;
    u32 width;

    if (D_main_80038CE0 != 0) {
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
#endif

INCLUDE_ASM("asm/nonmatchings/main/24570", fake_func_80024128);
