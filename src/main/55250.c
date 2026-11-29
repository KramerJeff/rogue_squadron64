#include "common.h"

#include "main/55250.h"
#include "main/02420.h"
#include "main/04080.h"
#include "main/192E0.h"
#include "main/55AF0.h"
#include "main/bss_80130BD0.h"
/* getTextureAttrBySlot returns u16, but this file calls it as returning s32. */
#define getTextureAttrBySlot getTextureAttrBySlot_hdr
#include "main/1EE30.h"
#undef getTextureAttrBySlot
s32 getTextureAttrBySlot(u16);

/* Same layout as struct TextureDescriptor in main/1EE30.c. */
struct UnkPoolTexDesc {
    u16 id;
    u8 ownsData;
    u8 pad03;
    u16 format;
    u8 unk06[4];
    u8 pad0A[2];
    u32 size;
    u8 *data;
}; // size 0x14

struct UnkPoolEntry {
    struct UnkPoolTexDesc *unk0;
    s16 unk4;
    u16 unk6;
    u32 unk8;
    u32 unkC;
};

extern s32 D_main_bss_80137C80;
extern struct UnkPoolEntry *D_main_bss_80137C84;

s32 fillTextureDescriptorNoCopy(u16, struct UnkPoolTexDesc *);
s32 loadAndDecodeTexture(struct UnkPoolTexDesc *, u8 **, u8 *, u8 *);
s32 uploadTextureDescriptorData(struct UnkPoolTexDesc *, u8 *);

void tickWrappingTimerAccumulatorList(f32 dt) {
    s32 n;
    struct UnkPoolEntry *e;
    s32 i;
    u16 idx;

    n = D_main_bss_80137C80;
    e = D_main_bss_80137C84;
    for (i = n; i > 0; i--, e++) {
        if (e->unk6 & 0x4000) {
            idx = e->unk8 >> 8;
            e->unk8 = e->unk8 + e->unkC * dt;
            if (idx != (e->unk8 >> 8)) {
                idx = (e->unk8 >> 8) % e->unk4;
                e->unk0->data = getTextureDataByMaterialId(e->unk0->id);
                uploadTextureDescriptorData(e->unk0, (u8 *)e->unk0 + 0x14 + e->unk0->size * idx);
            }
        }
    }
}

u16 loadAssetIntoNewSlot(char *name, char *assetName) {
    struct UnkPoolTexDesc desc;
    u8 *dst;
    u16 idx;
    u16 slot;
    struct UnkPoolEntry *e;
    u8 *file;
    u8 *p;
    s32 size;
    s32 h;
    s32 i;
    u8 *pal;

    idx = findTextureByName(name);
    if (idx == 0xFFFF) {
        return 0xFFFF;
    }
    if (!(u8)fillTextureDescriptorNoCopy(idx, &desc)) {
        return 0xFFFF;
    }
    for (slot = 0; slot < D_main_bss_80137C80; slot++) {
        if (!(D_main_bss_80137C84[slot].unk6 & 0x8000)) {
            break;
        }
    }
    if (slot >= D_main_bss_80137C80) {
        return 0xFFFF;
    }
    e = &D_main_bss_80137C84[slot];
    e->unk6 = 0x8000;
    e->unkC = 0;
    e->unk8 = 0;
    file = rs_malloc(get_asset_size_extra(D_main_bss_80137CFC, assetName), 0);
    size = get_asset_size_simple(D_main_bss_80137CFC, assetName);
    p = file;
    h = findAssetAcrossSegments(D_main_bss_80138920, NULL, D_main_bss_80137CFC, assetName, 0);
    setupAssetDma(D_main_bss_80138920, NULL, (void *)h, 0, size, file);
    teardownAssetDma(D_main_bss_80138920, (void *)h);
    e->unk4 = 0;
    while ((u32)(file + size - p) > 0x10) {
        p = (u8 *)(((s32)p + *(s32 *)p + 7) & ~3);
        e->unk4++;
    }
    e->unk0 = rs_malloc(e->unk4 * desc.size + 0x14, 0);
    p = file;
    zmemcpy((u8 *)e->unk0, (u8 *)&desc, 0x14);
    for (i = 0; i < e->unk4; i++) {
        full_header_image_offset_convert((struct texture_entry *)(p + 4), (u32)(p + 4));
        pal = *(u8 **)(p + 0x24);
        dst = (u8 *)e->unk0 + (desc.size * i + 0x14);
        loadAndDecodeTexture(e->unk0, &dst, p + 4, pal);
        p = (u8 *)(((s32)p + *(s32 *)p + 7) & ~3);
    }
    rs_free(file);
    return slot;
}

void allocAnimationPhasePool(s32 arg0) {
    s32 i;

    D_main_bss_80137C80 = arg0;
    D_main_bss_80137C84 = rs_malloc(arg0 * 28, 0);
    for (i = 0; i < arg0; i++) {
        D_main_bss_80137C84[i].unk6 = 0;
    }
}

void freeAnimationPhasePool(void) {
    s32 i;

    for (i = 0; i < D_main_bss_80137C80; i++) {
        if (D_main_bss_80137C84[i].unk6 & 0x8000) {
            rs_free(D_main_bss_80137C84[i].unk0);
        }
    }
    rs_free(D_main_bss_80137C84);
}

void setPoolEntryPhaseAndMarkActive(u16 idx, f32 phase, s32 flags) {
    if (idx < D_main_bss_80137C80) {
        D_main_bss_80137C84[idx].unkC = phase * 256.0f;
        D_main_bss_80137C84[idx].unk6 = flags | 0xC000;
    }
}

void setPoolEntryPhase(u16 idx, f32 phase) {
    if (idx < D_main_bss_80137C80) {
        D_main_bss_80137C84[idx].unkC = phase * 256.0f;
    }
}

u32 getPoolEntryFrameIndex(u16 arg0) {
    return (D_main_bss_80137C84[arg0].unk8 >> 8) % D_main_bss_80137C84[arg0].unk4;
}

struct UnkTextureAnimSlot {
    u16 unk0;
    u8 unk2;
    u8 unk3;
    u16 unk4;
    u16 unk6;
    u16 unk8;
};

extern struct UnkTextureAnimSlot D_main_bss_80137C90[8];

void resetTextureAnimSlots(void) {
    s32 i;

    for (i = 7; i >= 0; i--) {
        D_main_bss_80137C90[i].unk4 = 0;
    }
}

s32 registerTextureAnimSlot(char *arg0, s8 arg1, s8 arg2, f32 arg3, u16 arg4) {
    f32 v;
    u16 tex;
    s32 attr;
    struct UnkTextureAnimSlot *s;
    s32 i;

    i = 0;
    s = D_main_bss_80137C90;
    for (; i < 8; i++, s++) {
        if (s->unk4 != 0) {
            continue;
        }
        tex = findTextureByName(arg0);
        if (tex == 0xFFFF) {
            continue;
        }
        attr = getTextureAttrBySlot(tex);
        if ((attr & 0xFFFF) != 0xFFFF) {
            v = arg3 * 256.0f;
            s->unk0 = attr;
            s->unk2 = arg1;
            s->unk3 = arg2;
            s->unk6 = (u32)v;
            s->unk8 = 0;
            s->unk4 = arg4;
            return i & 0xFFFF;
        }
    }
    return 0xFFFF;
}

void tickTextureAnimSlots(f32 dt) {
    s32 i;
    f32 v;
    u32 val;
    struct UnkTextureAnimSlot *s;

    i = 0;
    s = D_main_bss_80137C90;
    do {
        if (s->unk4 != 0) {
            v = (f32)s->unk8 + dt * (f32)s->unk6;
            val = (u32)v;
            s->unk8 = val;
            if (val & 0xFF00) {
                do {
                    s->unk8 -= 0x100;
                    shiftTlutEntryWithinChunk(s->unk0, s->unk2, s->unk3, (s->unk4 & 1) ? 1 : -1);
                } while (s->unk8 & 0xFF00);
            }
        }
        i++;
        s++;
    } while (i < 8);
}

/* Alignment padding words at the end of this file's rodata. */
const u32 rodata_junk_55250[] = {
    0x025E1821,
    0x8FAF05A4,
};
