#include "common.h"

#include "mission_overlay/100A00.h"
#include "main/02420.h"
#include "main/3F160.h"
#include "main/700B0.h"
#include "mission_overlay/0B4EC0.h"

/* One attachment point of a craft model (list pointed to by the slot). */
typedef struct {
    /* 0x00 */ s32 unk00;
    /* 0x04 */ u8 unk04;
    /* 0x05 */ u8 flags;
    /* 0x06 */ u8 pad06[2];
    /* 0x08 */ f32 unk08;
    /* 0x0C */ f32 unk0C;
} CraftAnimEntry;

typedef struct {
    /* 0x00 */ u8 count;
    /* 0x01 */ u8 pad01[3];
    /* 0x04 */ CraftAnimEntry *entries;
} CraftAnimList;

struct UnkCraftAnimationSlot {
    /* 0x00 */ u8 *unk00;
    /* 0x04 */ CraftAnimList *unk04;
    /* 0x08 */ u16 *npcs[2];
    /* 0x10 */ u8 unk10;
    /* 0x11 */ u8 unk11;
    /* 0x12 */ u8 unk12;
    /* 0x13 */ u8 unk13;
    /* 0x14 */ f32 unk14;
};

extern struct UnkCraftAnimationSlot D_mission_overlay_8010CF20[];

typedef struct { u8 pad[0xF4]; f32 unkF4; f32 unkF8; } CraftAnimCamera;
extern CraftAnimCamera D_mission_overlay_8010CF38;

void resolveCraftAnimationNodeHandles(u8 *);
void applyCraftAnimationKeyframePose(u8 *, f32);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/100A00", resolveCraftAnimationNodeHandles);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/100A00", applyCraftAnimationKeyframePose);

void despawnCraftAnimationSlotNpcs(u8 slot) {
    u8 i;
    u8 j;

    D_mission_overlay_8010CF20[slot].unk10 = 0;
    for (i = 0; i < 2; i++) {
        for (j = 0; j < D_mission_overlay_8010CF20[slot].unk04->count; j++) {
            if (D_mission_overlay_8010CF20[slot].npcs[i][j] != 0xFFFF) {
                destroyNpcSlotByIndex(D_mission_overlay_8010CF20[slot].npcs[i][j]);
                D_mission_overlay_8010CF20[slot].npcs[i][j] = 0xFFFF;
            }
        }
    }
}

void despawnCraftAnimationSlotNpcsAndMarkStopping(u8 slot) {
    u8 i;
    u8 j;

    D_mission_overlay_8010CF20[slot].unk10 = 2;
    for (i = 0; i < 2; i++) {
        for (j = 0; j < D_mission_overlay_8010CF20[slot].unk04->count; j++) {
            if (D_mission_overlay_8010CF20[slot].npcs[i][j] != 0xFFFF) {
                destroyNpcSlotByIndex(D_mission_overlay_8010CF20[slot].npcs[i][j]);
                D_mission_overlay_8010CF20[slot].npcs[i][j] = 0xFFFF;
            }
        }
    }
}

static __inline__ void resetCraftAnimationSlotInline(u8 index) {
    u8 *obj;

    despawnCraftAnimationSlotNpcs(index);
    obj = D_mission_overlay_8010CF20[index].unk00;
    D_mission_overlay_8010CF20[index].unk10 = 0;
    D_mission_overlay_8010CF20[index].unk11 = 0;
    D_mission_overlay_8010CF20[index].unk12 = 0;
    D_mission_overlay_8010CF20[index].unk13 = 0;
    D_mission_overlay_8010CF38.unkF4 = *(f32 *)(obj + 0xE8);
    D_mission_overlay_8010CF38.unkF8 = 1.0f;
}

void allocateCraftAnimationStateForSlot(u8 *arg0, u8 slot, CraftAnimList *list) {
    u8 i;
    u8 j;

    D_mission_overlay_8010CF20[slot].unk04 = list;
    D_mission_overlay_8010CF20[slot].unk00 = arg0;
    if (list->count != 0) {
        D_mission_overlay_8010CF20[slot].npcs[0] = rs_malloc(list->count * 2, 0);
        D_mission_overlay_8010CF20[slot].npcs[1] = rs_malloc(list->count * 2, 0);
        for (i = 0; i < 2; i++) {
            for (j = 0; j < D_mission_overlay_8010CF20[slot].unk04->count; j++) {
                D_mission_overlay_8010CF20[slot].npcs[i][j] = 0xFFFF;
            }
        }
        resetCraftAnimationSlotInline(slot);
    }
    resolveCraftAnimationNodeHandles(arg0);
}

extern s32 gCurrentLevel;
extern s32 D_mission_overlay_8010B510[];
extern s32 D_mission_overlay_8010B514[];
extern s32 D_mission_overlay_8010B524[];
u16 spawnNpcChildForActivePlayerCell(u16, f32, s32, s32, u8, s32, u8);

void tickCraftAnimationSlot(u8 slot, f32 dt) {
    u8 n; /* matching artifact: counted but never read; removing it changes register allocation */
    struct UnkCraftAnimationSlot *s;
    u8 en;
    u8 i;
    u8 ok;

    if (gCurrentLevel == 5 || gCurrentLevel == 0x11) {
        en = 0;
    } else {
        en = 1;
    }
    s = &D_mission_overlay_8010CF20[slot];
    if (s->unk04->count != 0) {
        switch (s->unk10) {
        case 0:
            if (s->unk12 != 0) {
                for (i = 0; i < s->unk04->count; i++) {
                    if ((s->unk04->entries[i].flags & 1) && (en || (s->unk04->entries[i].flags & 0xF0))) {
                        if (s->unk12 == 1) {
                            s->npcs[0][i] = spawnNpcChildForActivePlayerCell(*(u16 *)(s->unk00 + 0xB6), s->unk04->entries[i].unk08 * 0.0035f, (u8)(u32)(s->unk04->entries[i].unk0C * 6.0f), s->unk04->entries[i].unk00, s->unk04->entries[i].unk04, (s32)&D_mission_overlay_8010B514[s->unk04->entries[i].flags >> 4], 1);
                        } else {
                            s->npcs[0][i] = spawnNpcChildForActivePlayerCell(*(u16 *)(s->unk00 + 0xB6), s->unk04->entries[i].unk08 * 0.0035f, (u8)(u32)(s->unk04->entries[i].unk0C * 7.0f), s->unk04->entries[i].unk00, s->unk04->entries[i].unk04, (s32)&D_mission_overlay_8010B524[s->unk04->entries[i].flags >> 4], 1);
                        }
                    }
                }
                s->unk10 = 1;
                s->unk13 = s->unk12;
            }
            break;
        case 1:
            if (s->unk14 != 0.0f) {
                s->unk14 -= dt;
                if (s->unk14 <= 0.0f) {
                    s->unk12 = 0;
                    goto despawn;
                }
            }
            if (s->unk12 != s->unk13) {
            despawn:
                for (i = 0; i < s->unk04->count; i++) {
                    if ((s->unk04->entries[i].flags & 1) && s->npcs[0][i] != 0xFFFF) {
                        sendSlotActionTwelve(s->npcs[0][i]);
                        s->npcs[0][i] = 0xFFFF;
                    }
                }
                s->unk13 = 0;
                s->unk10 = 0;
            }
            break;
        case 2:
            break;
        }
        if (en) {
            switch (*(u16 *)(s->unk00 + 0xB4)) {
            case 0:
                ok = !isWeaponSlotReady(0);
                break;
            case 2:
                ok = 4.5f < *(f32 *)(s->unk00 + 0xE8);
                break;
            case 3:
                ok = 3.6000001f < *(f32 *)(s->unk00 + 0xE8);
                break;
            case 7:
                ok = 3.8999999f < *(f32 *)(s->unk00 + 0xE8);
                break;
            case 8:
                ok = 4.8f < *(f32 *)(s->unk00 + 0xE8);
                break;
            default:
                ok = 0;
                break;
            }
            if (ok) {
                if (s->unk11 == 0) {
                    n = 0;
                    for (i = 0; i < s->unk04->count; i++) {
                        if (s->unk04->entries[i].flags & 2) {
                            s->npcs[1][i] = spawnNpcChildForActivePlayerCell(*(u16 *)(s->unk00 + 0xB6), s->unk04->entries[i].unk08 * 0.008f, (u8)(u32)(s->unk04->entries[i].unk0C * 3.0f), s->unk04->entries[i].unk00, s->unk04->entries[i].unk04, (s32)D_mission_overlay_8010B510, 1);
                            n++;
                        }
                    }
                    s->unk11 = 1;
                }
            } else if (s->unk11 != 0) {
                for (i = 0; i < s->unk04->count; i++) {
                    if ((s->unk04->entries[i].flags & 2) && s->npcs[1][i] != 0xFFFF) {
                        sendSlotActionTwelve(s->npcs[1][i]);
                        s->npcs[1][i] = 0xFFFF;
                    }
                }
                s->unk11 = 0;
            }
        }
    }
    applyCraftAnimationKeyframePose(s->unk00, dt);
}

void freePlayerAuxBuffersIfActive(u8 arg0) {
    struct UnkCraftAnimationSlot *base = D_mission_overlay_8010CF20;
    struct UnkCraftAnimationSlot *slot = &base[arg0];

    if (slot->unk04->count != 0) {
        despawnCraftAnimationSlotNpcs(arg0);
        rs_free(slot->npcs[0]);
        rs_free(slot->npcs[1]);
    }
}

void resetCraftAnimationStateForSlot(u8 index) {
    u8 *obj;

    despawnCraftAnimationSlotNpcs(index);
    obj = D_mission_overlay_8010CF20[index].unk00;
    D_mission_overlay_8010CF20[index].unk10 = 0;
    D_mission_overlay_8010CF20[index].unk11 = 0;
    D_mission_overlay_8010CF20[index].unk12 = 0;
    D_mission_overlay_8010CF20[index].unk13 = 0;
    D_mission_overlay_8010CF38.unkF4 = *(f32 *)(obj + 0xE8);
    D_mission_overlay_8010CF38.unkF8 = 1.0f;
}

// leftover linker padding after this file's 1.0f literal
const u32 D_mission_overlay_800A954C = 0xB8480003;

void setCraftAnimationSlotParams(u8 slot, u8 flag, f32 value) {
    D_mission_overlay_8010CF20[slot].unk12 = flag;
    D_mission_overlay_8010CF20[slot].unk14 = value;
}

u8 getCraftAnimationSlotFlag(u8 arg0) {
    return D_mission_overlay_8010CF20[arg0].unk13;
}

f32 getCraftAnimationSlotValue(u8 arg0) {
    return D_mission_overlay_8010CF20[arg0].unk14;
}

