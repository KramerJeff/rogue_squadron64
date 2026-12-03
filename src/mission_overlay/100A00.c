#include "common.h"

#include "mission_overlay/100A00.h"
#include "main/02420.h"
#include "main/3F160.h"
#include "main/700B0.h"
#include "mission_overlay/0B4EC0.h"
#include "main/192E0.h"
#include "main/1D000.h"

/* One attachment point of a craft model (list pointed to by the slot). */
typedef struct {
    /* 0x00 */ s32 unk00;
    /* 0x04 */ u8 unk04;
    /* 0x05 */ u8 flags;
    /* 0x06 */ u8 pad06[2];
    /* 0x08 */ f32 unk08;
    /* 0x0C */ f32 unk0C;
} CraftAnimEntry;

typedef struct CraftAnimList {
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

/* One model vertex as the glow quads use it. */
typedef struct {
    s16 x, y, z, w;
} CraftGlowVtx;

/* Face list of a glow node: face records start at `faces`. */
typedef struct {
    /* 0x00 */ u8 pad00[8];
    /* 0x08 */ u8 *faces;
    /* 0x0C */ u32 faceCount;
} CraftGlowMesh;

typedef struct {
    /* 0x00 */ u8 pad00[0xC];
    /* 0x0C */ s32 flags;
    /* 0x10 */ u8 pad10[0x10];
    /* 0x20 */ CraftGlowMesh *mesh;
    /* 0x24 */ CraftGlowVtx *verts;
} CraftGlowNode;

/* Engine glow quads of the player craft (D_mission_overlay_8010CF38). */
typedef struct {
    /* 0x00 */ CraftGlowNode **nodes[2];
    /* 0x08 */ u8 pad08[8];
    /* 0x10 */ u8 nodeCount;
    /* 0x11 */ u8 quadCount;
    /* 0x12 */ u8 pad12[2];
    /* 0x14 */ CraftGlowVtx *quadVerts[4][4];
    /* 0x54 */ CraftGlowVtx restVerts[4][4];
    /* 0xD4 */ s16 centers[4][4];
    /* 0xF4 */ f32 unkF4;
    /* 0xF8 */ f32 unkF8;
} CraftAnimCamera;
extern CraftAnimCamera D_mission_overlay_8010CF38;

void *findModelChildNodeByName(void *, char *);

void resolveCraftAnimationNodeHandles(u8 *);
void applyCraftAnimationKeyframePose(u8 *, f32);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/100A00", resolveCraftAnimationNodeHandles);

#if 0
// NON_MATCHING: score 4 - relocations only (target names D_mission_overlay_8010CF38+0x10 as its own label D_mission_overlay_8010CF48; reloc_addrs lines in reports/100A00.md)
void resolveCraftAnimationNodeHandles(u8 *craft) {
    u8 i;
    u32 j;
    CraftGlowNode *node;
    u8 *face;
    u16 *idx;

    switch (*(u16 *)(craft + 0xB4)) {
    case 0:
        D_mission_overlay_8010CF38.nodes[0] = findModelChildNodeByName(*(void **)craft, "glw_a");
        D_mission_overlay_8010CF38.nodes[1] = findModelChildNodeByName(*(void **)craft, "glw_b");
        D_mission_overlay_8010CF38.nodeCount = 2;
        break;
    case 1:
    case 2:
    case 3:
    case 7:
        D_mission_overlay_8010CF38.nodes[0] = findModelChildNodeByName(*(void **)craft, "glw_a");
        D_mission_overlay_8010CF38.nodeCount = 1;
        break;
    default:
        D_mission_overlay_8010CF38.nodeCount = 0;
        break;
    }
    D_mission_overlay_8010CF38.quadCount = 0;
    for (i = 0; i < D_mission_overlay_8010CF38.nodeCount; i++) {
        node = *D_mission_overlay_8010CF38.nodes[i];
        node->flags &= ~8;
        face = node->mesh->faces;
        for (j = 0; j < node->mesh->faceCount; j++) {
            idx = (u16 *)(face + (*(u16 *)(face + 4) & 0xFC));
            D_mission_overlay_8010CF38.quadVerts[D_mission_overlay_8010CF38.quadCount][0] = &node->verts[idx[0]];
            D_mission_overlay_8010CF38.restVerts[D_mission_overlay_8010CF38.quadCount][0] = node->verts[idx[0]];
            D_mission_overlay_8010CF38.quadVerts[D_mission_overlay_8010CF38.quadCount][1] = &node->verts[idx[1]];
            D_mission_overlay_8010CF38.restVerts[D_mission_overlay_8010CF38.quadCount][1] = node->verts[idx[1]];
            D_mission_overlay_8010CF38.quadVerts[D_mission_overlay_8010CF38.quadCount][2] = &node->verts[idx[2]];
            D_mission_overlay_8010CF38.restVerts[D_mission_overlay_8010CF38.quadCount][2] = node->verts[idx[2]];
            D_mission_overlay_8010CF38.quadVerts[D_mission_overlay_8010CF38.quadCount][3] = &node->verts[idx[3]];
            D_mission_overlay_8010CF38.restVerts[D_mission_overlay_8010CF38.quadCount][3] = node->verts[idx[3]];
            D_mission_overlay_8010CF38.centers[D_mission_overlay_8010CF38.quadCount][0] =
                (u32)(D_mission_overlay_8010CF38.quadVerts[D_mission_overlay_8010CF38.quadCount][0]->x +
                      D_mission_overlay_8010CF38.quadVerts[D_mission_overlay_8010CF38.quadCount][1]->x +
                      D_mission_overlay_8010CF38.quadVerts[D_mission_overlay_8010CF38.quadCount][2]->x +
                      D_mission_overlay_8010CF38.quadVerts[D_mission_overlay_8010CF38.quadCount][3]->x) >> 2;
            D_mission_overlay_8010CF38.centers[D_mission_overlay_8010CF38.quadCount][1] =
                (u32)(D_mission_overlay_8010CF38.quadVerts[D_mission_overlay_8010CF38.quadCount][0]->y +
                      D_mission_overlay_8010CF38.quadVerts[D_mission_overlay_8010CF38.quadCount][1]->y +
                      D_mission_overlay_8010CF38.quadVerts[D_mission_overlay_8010CF38.quadCount][2]->y +
                      D_mission_overlay_8010CF38.quadVerts[D_mission_overlay_8010CF38.quadCount][3]->y) >> 2;
            D_mission_overlay_8010CF38.centers[D_mission_overlay_8010CF38.quadCount][2] =
                (u32)(D_mission_overlay_8010CF38.quadVerts[D_mission_overlay_8010CF38.quadCount][0]->z +
                      D_mission_overlay_8010CF38.quadVerts[D_mission_overlay_8010CF38.quadCount][1]->z +
                      D_mission_overlay_8010CF38.quadVerts[D_mission_overlay_8010CF38.quadCount][2]->z +
                      D_mission_overlay_8010CF38.quadVerts[D_mission_overlay_8010CF38.quadCount][3]->z) >> 2;
            face += (face[4] & 0x3F) * 4;
            D_mission_overlay_8010CF38.quadCount++;
        }
    }
    D_mission_overlay_8010CF38.unkF4 = *(f32 *)(craft + 0xE8);
    D_mission_overlay_8010CF38.unkF8 = 1.0f;
}
#endif

/* Per-craft glow tuning, indexed by the craft type at craft+0xB4. */
typedef struct {
    /* 0x00 */ f32 speedMin;
    /* 0x04 */ f32 speedMax;
    /* 0x08 */ f32 scaleBase;
    /* 0x0C */ f32 scaleRange;
    /* 0x10 */ f32 accelBoost;
    /* 0x14 */ f32 decelDrop;
    /* 0x18 */ f32 growRate;
    /* 0x1C */ f32 shrinkRate;
    /* 0x20 */ f32 maxAccel;
} CraftGlowParams;

extern CraftGlowParams D_mission_overlay_8010B534[];
extern Vec3f D_mission_overlay_8010B678;

INCLUDE_ASM("asm/nonmatchings/mission_overlay/100A00", applyCraftAnimationKeyframePose);

#if 0
// NON_MATCHING: score 2 - relocations only (target names D_mission_overlay_8010CF38+0xF4 as its own label D_mission_overlay_8010D02C; reloc_addrs lines in reports/100A00.md)
void applyCraftAnimationKeyframePose(u8 *craft, f32 dt) {
    Vec4f q;
    Vec3f v[4];
    Vec3f out;
    CraftGlowParams *k;
    f32 cur;
    f32 target;
    f32 prev;
    f32 rate;
    f32 w;
    f32 base;
    f32 angle;
    s16 *center;
    u32 i;
    u32 j;

    if (D_mission_overlay_8010CF38.quadCount == 0) {
        return;
    }
    cur = *(f32 *)(craft + 0xE8);
    k = &D_mission_overlay_8010B534[*(u16 *)(craft + 0xB4)];
    base = k->scaleBase + k->scaleRange * (cur - k->speedMin) / (k->speedMax - k->speedMin);
    prev = D_mission_overlay_8010CF38.unkF4;
    if (prev < cur) {
        rate = (cur - prev) / dt;
        if (k->maxAccel < rate) {
            rate = k->maxAccel;
        }
        target = base + rate * (k->accelBoost / k->maxAccel);
    } else if (cur < prev) {
        rate = (prev - cur) / dt;
        if (k->maxAccel < rate) {
            rate = k->maxAccel;
        }
        target = base - rate * (k->decelDrop / k->maxAccel);
    } else {
        target = base;
    }
    w = D_mission_overlay_8010CF38.unkF8;
    if (w < target) {
        D_mission_overlay_8010CF38.unkF8 = w + k->growRate * dt;
        if (target < D_mission_overlay_8010CF38.unkF8) {
            D_mission_overlay_8010CF38.unkF8 = target;
        }
    } else {
        D_mission_overlay_8010CF38.unkF8 = w - k->shrinkRate * dt;
        if (D_mission_overlay_8010CF38.unkF8 < target) {
            D_mission_overlay_8010CF38.unkF8 = target;
        }
    }
    target = (D_mission_overlay_8010CF38.unkF8 < 2.2f) ? D_mission_overlay_8010CF38.unkF8 : 2.2f;
    for (i = 0; i < D_mission_overlay_8010CF38.quadCount; i++) {
        center = D_mission_overlay_8010CF38.centers[i];
        for (j = 0; j < 4; j++) {
            v[j][0] = (D_mission_overlay_8010CF38.restVerts[i][j].x - center[0]) * target;
            v[j][1] = (D_mission_overlay_8010CF38.restVerts[i][j].y - center[1]) * target;
            v[j][2] = (D_mission_overlay_8010CF38.restVerts[i][j].z - center[2]) * target;
        }
        angle = vec3Dot(D_mission_overlay_8010B678, (f32 *)(craft + 0x1C)) * 90.0f;
        vec3Cross(out, v[0], v[1]);
        quatFromAxisAngleSafe(q, out, angle);
        for (j = 0; j < 4; j++) {
            rotateVec3ByQuat(q, v[j], out);
            D_mission_overlay_8010CF38.quadVerts[i][j]->x = center[0] + (u32)out[0];
            D_mission_overlay_8010CF38.quadVerts[i][j]->y = center[1] + (u32)out[1];
            D_mission_overlay_8010CF38.quadVerts[i][j]->z = center[2] + (u32)out[2];
        }
    }
    D_mission_overlay_8010CF38.unkF4 = *(f32 *)(craft + 0xE8);
}
#endif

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

