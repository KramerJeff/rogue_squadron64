#include "common.h"

#include "main/832A0.h"

struct UnkAnimKeyState {
    s32 unk0;
    f32 unk4;
};

struct UnkAnimSlotEntry {
    f32 unk0;
    f32 unk4;
    u8 unk8;
    u8 pad9[3];
    struct UnkAnimKeyState *unkC;
};

struct UnkAnimKey {
    s32 count;
    s32 unk04;
    s16 *times;
    u8 pad0C[0x10];
};

struct UnkAnimTrack {
    struct UnkAnimKey *keys;
    s32 flags;
    s16 vec[3];
    u16 unkE;
};

struct UnkAnimHeader {
    u32 count;
    struct UnkAnimTrack *tracks;
};

void *rs_malloc(u32, u16);
void rs_free(void *);

struct UnkAnimSlot {
    struct UnkAnimHeader *unk0;
    struct UnkAnimSlotEntry *unk4;
    u8 unk8;
    u8 unk9;
    u8 padA[0xA];
};

extern struct UnkAnimSlot D_main_bss_8013A998[];
extern f32 D_main_8003DB1C;
extern const f32 D_main_8003DB14;
extern const f32 D_main_8003DB20;

static inline s16 isAnimSlotActiveInline(u32 slot) {
    s32 result = 0;

    if (slot != 0 && slot <= 32) {
        result = D_main_bss_8013A998[slot - 1].unk8 == 1;
    }
    return result;
}

/* Views of D_main_bss_8013A998[] (stride 0x14) as the asm addresses them by field symbol. */
struct UnkAnimSlotViewA99C {
    struct UnkAnimSlotEntry *entries;
    u8 pad04[0x10];
};

struct UnkAnimSlotViewA9A0 {
    u8 active;
    u8 pad01[0x13];
};

struct UnkAnimSlotViewA9A1 {
    u8 unk0;
    u8 pad01[0x13];
};

struct UnkAnimSlotViewA994 {
    u32 count;
    u8 pad04[0x10];
};

extern struct UnkAnimSlotViewA994 D_main_bss_8013A994[];
extern const f32 D_main_8003DB18;
extern struct UnkAnimSlotViewA99C D_main_bss_8013A99C[];
extern struct UnkAnimSlotViewA9A0 D_main_bss_8013A9A0[];
extern struct UnkAnimSlotViewA9A1 D_main_bss_8013A9A1[];

static inline s16 isAnimSlotActive(u32 slot) {
    s32 result = 0;

    if (slot != 0 && slot <= 32) {
        result = D_main_bss_8013A9A0[slot - 1].active == 1;
    }
    return result;
}

void findModelAnimKeyframeByPhase(u32 slot, u32 idx, f32 phase);

INCLUDE_RODATA("asm/nonmatchings/main/832A0", D_main_8003DB10);

INCLUDE_ASM("asm/nonmatchings/main/832A0", findModelAnimKeyframeByPhase);

#if 0
// NON_MATCHING: score 15 - regalloc only: frame lands in t2 and the two entry-offset givs in t3/t4 (target t4, t3/t2)
void findModelAnimKeyframeByPhase(u32 slot, u32 idx, f32 phase) {
    s16 frame;
    struct UnkAnimTrack *track;
    struct UnkAnimKey *key;
    u32 j;
    s32 hi;
    s32 lo;
    s32 mid;
    s16 *times;

    frame = phase * D_main_8003DB14;
    track = &D_main_bss_8013A998[slot - 1].unk0->tracks[idx];
    for (j = 0; j < track->unkE; j++) {
        if (track->keys[j].count != 0) {
            key = &track->keys[j];
            times = key->times;
            lo = 1;
            hi = key->count;
            do {
                mid = (lo + hi) >> 1;
                if (times[mid - 1] == frame) {
                    goto found;
                }
                if (frame < times[mid - 1]) {
                    hi = mid - 1;
                } else {
                    lo = mid + 1;
                }
            } while (lo < hi);
            mid = lo - (frame < times[lo - 1]);
        found:
            mid--;
            D_main_bss_8013A99C[slot - 1].entries[idx].unkC[j].unk0 = mid;
            if (mid == key->count - 1) {
                goto zero;
            }
            D_main_bss_8013A99C[slot - 1].entries[idx].unkC[j].unk4 =
                (f32)(frame - key->times[mid]) / (f32)(key->times[mid + 1] - key->times[mid]);
        } else {
            D_main_bss_8013A99C[slot - 1].entries[idx].unkC[j].unk0 = 0;
        zero:
            D_main_bss_8013A99C[slot - 1].entries[idx].unkC[j].unk4 = 0.0f;
        }
    }
    D_main_bss_8013A99C[slot - 1].entries[idx].unk0 = phase;
}
#endif

struct UnkModelAnimSlot {
    s32 unk00;
    s32 unk04;
    s32 unk08;
    u8 pad0C[4];
    u8 unk10;
    u8 pad11[3];
};

extern struct UnkModelAnimSlot gActiveModelAnimSlots[];

s32 resetModelAnimSlotTable(void) {
    u16 i;

    for (i = 0; i < 32; i++) {
        gActiveModelAnimSlots[i].unk00 = 0;
        gActiveModelAnimSlots[i].unk04 = 0;
        gActiveModelAnimSlots[i].unk08 = 0;
        gActiveModelAnimSlots[i].unk10 = 0;
    }
    return 1;
}

u32 allocateModelAnimSlot(u8 **buf, struct UnkAnimHeader *hdr, u32 count) {
    u32 slot = 0;
    u32 i;

    for (i = 0; i < 32; i++) {
        if (D_main_bss_8013A9A0[i].active == 0) {
            slot = i + 1;
            break;
        }
    }
    if (slot != 0) {
        gActiveModelAnimSlots[slot - 1].unk00 = (s32)buf;
        D_main_bss_8013A994[slot - 1].count = count;
        D_main_bss_8013A998[slot - 1].unk0 = hdr;
        D_main_bss_8013A99C[slot - 1].entries = rs_malloc(hdr->count * sizeof(struct UnkAnimSlotEntry), 0);
        D_main_bss_8013A9A0[slot - 1].active = 1;
        D_main_bss_8013A9A1[slot - 1].unk0 = 0;
        for (i = 0; i < D_main_bss_8013A998[slot - 1].unk0->count; i++) {
            D_main_bss_8013A99C[slot - 1].entries[i].unk0 = 0.0f;
            D_main_bss_8013A99C[slot - 1].entries[i].unk4 = D_main_8003DB18;
            D_main_bss_8013A99C[slot - 1].entries[i].unk8 = 0;
            D_main_bss_8013A99C[slot - 1].entries[i].unkC = rs_malloc(count * sizeof(struct UnkAnimKeyState), 0);
            D_main_bss_8013A99C[slot - 1].entries[i].unkC->unk0 = 0;
            D_main_bss_8013A99C[slot - 1].entries[i].unkC->unk4 = 0.0f;
        }
    }
    return slot;
}

struct UnkAnimHandleNode {
    struct UnkAnimHandleNode *unk00;
    u8 pad04[8];
    struct UnkAnimHandleNode *unk0C;
    u8 pad10[0xC];
    u8 unk1C[4];
};

extern u8 **D_main_bss_8013AC10;

void appendAnimHandleAndDescendantsToBuffer(struct UnkAnimHandleNode *arg0) {
    *D_main_bss_8013AC10++ = arg0->unk1C;
    if (arg0->unk0C != NULL) {
        appendAnimHandleAndDescendantsToBuffer(arg0->unk0C);
    }
    if (arg0->unk00 != NULL) {
        appendAnimHandleAndDescendantsToBuffer(arg0->unk00);
    }
}


u32 flattenAnimTreeAndAllocateSlot(struct UnkAnimHandleNode *node, struct UnkAnimHeader *hdr) {
    u32 count = hdr->tracks->unkE;
    u8 **buf = rs_malloc(count * sizeof(u8 *), 0);
    u32 slot;

    D_main_bss_8013AC10 = buf + 1;
    buf[0] = node->unk1C;
    if (node->unk0C != NULL) {
        appendAnimHandleAndDescendantsToBuffer(node->unk0C);
    }
    if (node->unk00 != NULL) {
        appendAnimHandleAndDescendantsToBuffer(node->unk00);
    }
    slot = allocateModelAnimSlot(buf, hdr, count);
    if (slot != 0) {
        D_main_bss_8013A9A1[slot - 1].unk0 = 1;
    }
    return slot;
}


struct UnkAnimFileKey {
    u8 pad00[8];
    s32 unk08;
    s32 unk0C;
    s32 unk10;
    s32 unk14;
    s32 unk18;
};

struct UnkAnimFileTrack {
    s32 keys;
    u8 pad04[0xA];
    u16 count;
};

struct UnkAnimFile {
    u32 count;
    s32 tracks;
};

void model_animation_offset_convert(struct UnkAnimFile *file) {
    u32 i;
    u32 j;
    struct UnkAnimFileKey *key;

    if (file->tracks != 0) {
        file->tracks += (s32)file;
        for (i = 0; i < file->count; i++) {
            if (((struct UnkAnimFileTrack *)file->tracks)[i].keys != 0) {
                ((struct UnkAnimFileTrack *)file->tracks)[i].keys += (s32)file;
                for (j = 0; j < ((struct UnkAnimFileTrack *)file->tracks)[i].count; j++) {
                    key = (struct UnkAnimFileKey *)(j * sizeof(struct UnkAnimFileKey) + ((struct UnkAnimFileTrack *)file->tracks)[i].keys);
                    if (key->unk08 != 0) {
                        key->unk08 += (s32)file;
                    }
                    key = (struct UnkAnimFileKey *)(j * sizeof(struct UnkAnimFileKey) + ((struct UnkAnimFileTrack *)file->tracks)[i].keys);
                    if (key->unk0C != 0) {
                        key->unk0C += (s32)file;
                    }
                    key = (struct UnkAnimFileKey *)(j * sizeof(struct UnkAnimFileKey) + ((struct UnkAnimFileTrack *)file->tracks)[i].keys);
                    if (key->unk10 != 0) {
                        key->unk10 += (s32)file;
                    }
                    key = (struct UnkAnimFileKey *)(j * sizeof(struct UnkAnimFileKey) + ((struct UnkAnimFileTrack *)file->tracks)[i].keys);
                    if (key->unk14 != 0) {
                        key->unk14 += (s32)file;
                    }
                    key = (struct UnkAnimFileKey *)(j * sizeof(struct UnkAnimFileKey) + ((struct UnkAnimFileTrack *)file->tracks)[i].keys);
                    if (key->unk18 != 0) {
                        key->unk18 += (s32)file;
                    }
                }
            }
        }
    }
}

void releaseModelAnimSlot(u32 slot) {
    u32 i;
    u32 s = slot - 1;

    for (i = 0; i < D_main_bss_8013A998[s].unk0->count; i++) {
        rs_free(D_main_bss_8013A99C[s].entries[i].unkC);
    }
    rs_free(D_main_bss_8013A99C[s].entries);
    if (D_main_bss_8013A9A1[s].unk0 != 0) {
        rs_free((void *)gActiveModelAnimSlots[s].unk00);
    }
    gActiveModelAnimSlots[s].unk00 = 0;
    D_main_bss_8013A994[s].count = 0;
    D_main_bss_8013A998[s].unk0 = NULL;
    D_main_bss_8013A9A0[s].active = 0;
}

u32 markModelAnimChannelEntryActive(u32 slot, u32 idx) {
    u32 ret = 0;

    if (isAnimSlotActive(slot)) {
        D_main_bss_8013A99C[slot - 1].entries[idx].unk8 |= 1;
        ret = (slot << 16) + idx;
    }
    return ret;
}

void clearModelAnimChannelEntry(u32 handle) {
    u32 slot = handle >> 16;
    u32 idx = handle & 0xFFFF;

    if (isAnimSlotActive(slot)) {
        D_main_bss_8013A99C[slot - 1].entries[idx].unk8 = 0;
    }
}

void seekModelAnimChannelToTime(u32 handle, f32 t) {
    u32 slot = handle >> 16;
    u32 idx = handle & 0xFFFF;

    if (isAnimSlotActive(slot)) {
        if (t < 0.0f) {
            t = 0.0f;
        } else if (D_main_bss_8013A99C[slot - 1].entries[idx].unk4 < t) {
            t = D_main_bss_8013A99C[slot - 1].entries[idx].unk4;
        }
        findModelAnimKeyframeByPhase(slot, idx, t / D_main_bss_8013A99C[slot - 1].entries[idx].unk4);
    }
}

void seekAllModelAnimChannelsInSlotToTime(u32 slot, f32 t) {
    u32 i;
    f32 p;

    if (isAnimSlotActive(slot)) {
        for (i = 0; i < D_main_bss_8013A998[slot - 1].unk0->count; i++) {
            if (t < 0.0f) {
                p = 0.0f;
            } else if (D_main_bss_8013A99C[slot - 1].entries[i].unk4 < t) {
                p = D_main_bss_8013A99C[slot - 1].entries[i].unk4;
            } else {
                p = t;
            }
            findModelAnimKeyframeByPhase(slot, i, p / D_main_bss_8013A99C[slot - 1].entries[i].unk4);
        }
    }
}

void setModelAnimChannelEntryDuration(u32 handle, f32 d) {
    u32 slot = handle >> 16;
    u32 idx = handle & 0xFFFF;

    if (isAnimSlotActive(slot)) {
        D_main_bss_8013A99C[slot - 1].entries[idx].unk4 = d;
    }
}

f32 getModelAnimChannelEntryDuration(u32 handle) {
    u32 slot = handle >> 16;
    u32 idx = handle & 0xFFFF;
    f32 ret;

    if (isAnimSlotActive(slot)) {
        ret = D_main_bss_8013A99C[slot - 1].entries[idx].unk4;
    } else {
        ret = D_main_8003DB1C;
    }
    return ret;
}
void setModelAnimSlotCycleDuration(u32 arg0, f32 arg1) {
    u32 i;

    if (isAnimSlotActiveInline(arg0)) {
        for (i = 0; i < D_main_bss_8013A998[arg0 - 1].unk0->count; i++) {
            D_main_bss_8013A998[arg0 - 1].unk4[i].unk4 = arg1;
        }
    }
}

s32 sampleModelAnimKeyframeVec3(u32 handle, f32 *out) {
    u32 slot = handle >> 16;
    u32 idx = handle & 0xFFFF;

    if (isAnimSlotActive(slot)) {
        if (D_main_bss_8013A998[slot - 1].unk0->tracks[idx].flags & 1) {
            out[0] = D_main_bss_8013A998[slot - 1].unk0->tracks[idx].vec[0] * D_main_bss_8013A99C[slot - 1].entries[idx].unk0 * D_main_8003DB20;
            out[1] = D_main_bss_8013A998[slot - 1].unk0->tracks[idx].vec[1] * D_main_bss_8013A99C[slot - 1].entries[idx].unk0 * D_main_8003DB20;
            out[2] = D_main_bss_8013A998[slot - 1].unk0->tracks[idx].vec[2] * D_main_bss_8013A99C[slot - 1].entries[idx].unk0 * D_main_8003DB20;
            return 1;
        }
        return 0;
    }
    return 0;
}

#include "common_types.h"

struct UnkAnimKeyFull {
    s32 count;
    s32 flags;
    s16 *times;
    s16 (*pos)[3];
    s16 (*scl)[3];
    s16 (*rot)[4];
    s16 (*piv)[3];
};

void quatToRotationMatrix(Vec4f, Mat4x3);
void slerpQuaternions(Vec4f, Vec4f, f32, Vec4f);
extern const f32 D_main_8003DB24;
extern const f32 D_main_8003DB28;
extern f32 D_main_8003DB2C;

// TODO: D_main_8003DB18 is only used by C code in this file, through an extern.
// It should become a literal or const there; until then its bytes are emitted here.
__asm__(".section .rodata\n"
        ".align 2\n"
        ".globl D_main_8003DB18\n"
        "D_main_8003DB18:\n"
        ".word 0x3F800000\n"
        ".section .text\n");

// TODO: D_main_8003DB1C is only used by C code in this file, through an extern.
// It should become a literal or const there; until then its bytes are emitted here.
__asm__(".section .rodata\n"
        ".align 2\n"
        ".globl D_main_8003DB1C\n"
        "D_main_8003DB1C:\n"
        ".word 0x3F800000\n"
        ".section .text\n");

// TODO: D_main_8003DB20 is only used by C code in this file, through an extern.
// It should become a literal or const there; until then its bytes are emitted here.
__asm__(".section .rodata\n"
        ".align 2\n"
        ".globl D_main_8003DB20\n"
        "D_main_8003DB20:\n"
        ".word 0x3B800000\n"
        ".section .text\n");

INCLUDE_ASM("asm/nonmatchings/main/832A0", parseModelAnimType2Entry);

#if 0
// NON_MATCHING: score 99 - same length; float regalloc (DB24 const should be in fa1 not callee-saved, px/py/pz order) and inner-loop prologue scheduling
void parseModelAnimType2Entry(u32 slot) {
    Mat4x3 m;
    Vec4f qr;
    Vec4f qa;
    Vec4f qb;
    u32 i;
    u32 j;
    struct UnkAnimKeyFull *key;
    f32 *out;
    s32 k0;
    s32 k1;
    f32 t;
    f32 u;
    f32 px, py, pz;
    f32 sx, sy, sz;
    f32 vx, vy, vz;
    f32 a, b, c;
    struct UnkAnimKeyState *state;

    if (isAnimSlotActive(slot)) {
        for (i = 0; i < D_main_bss_8013A998[slot - 1].unk0->count; i++) {
            if (D_main_bss_8013A99C[slot - 1].entries[i].unk8 == 1) {
                for (j = 0; j < D_main_bss_8013A998[slot - 1].unk0->tracks[i].unkE; j++) {
                    key = &((struct UnkAnimKeyFull *)D_main_bss_8013A998[slot - 1].unk0->tracks[i].keys)[j];
                    state = &D_main_bss_8013A99C[slot - 1].entries[i].unkC[j];
                    t = state->unk4;
                    k0 = state->unk0;
                    u = D_main_8003DB2C - t;
                    out = ((f32 **)gActiveModelAnimSlots[slot - 1].unk00)[j];
                    k1 = k0 + (k0 != key->count - 1);

                    if (key->flags & 1) {
                        px = (u * key->pos[k0][0] + t * key->pos[k1][0]) * D_main_8003DB24;
                        py = (u * key->pos[k0][1] + t * key->pos[k1][1]) * D_main_8003DB24;
                        pz = (u * key->pos[k0][2] + t * key->pos[k1][2]) * D_main_8003DB24;
                    } else {
                        px = key->pos[0][0] * D_main_8003DB24;
                        py = key->pos[0][1] * D_main_8003DB24;
                        pz = key->pos[0][2] * D_main_8003DB24;
                    }

                    if (key->flags & 2) {
                        sx = (u * key->scl[k0][0] + t * key->scl[k1][0]) * D_main_8003DB28;
                        sy = (u * key->scl[k0][1] + t * key->scl[k1][1]) * D_main_8003DB28;
                        sz = (u * key->scl[k0][2] + t * key->scl[k1][2]) * D_main_8003DB28;
                    } else {
                        sx = key->scl[0][0] * D_main_8003DB28;
                        sy = key->scl[0][1] * D_main_8003DB28;
                        sz = key->scl[0][2] * D_main_8003DB28;
                    }

                    if (key->flags & 4) {
                        qa[1] = key->rot[k0][0] * D_main_8003DB28;
                        qa[2] = key->rot[k0][1] * D_main_8003DB28;
                        qa[3] = key->rot[k0][2] * D_main_8003DB28;
                        qa[0] = key->rot[k0][3] * D_main_8003DB28;
                        qb[1] = key->rot[k1][0] * D_main_8003DB28;
                        qb[2] = key->rot[k1][1] * D_main_8003DB28;
                        qb[3] = key->rot[k1][2] * D_main_8003DB28;
                        qb[0] = key->rot[k1][3] * D_main_8003DB28;
                        slerpQuaternions(qa, qb, t, qr);
                        quatToRotationMatrix(qr, m);
                    } else {
                        qa[1] = key->rot[0][0] * D_main_8003DB28;
                        qa[2] = key->rot[0][1] * D_main_8003DB28;
                        qa[3] = key->rot[0][2] * D_main_8003DB28;
                        qa[0] = key->rot[0][3] * D_main_8003DB28;
                        quatToRotationMatrix(qa, m);
                    }

                    if (key->flags & 8) {
                        vx = (u * key->piv[k0][0] + t * key->piv[k1][0]) * D_main_8003DB24;
                        vy = (u * key->piv[k0][1] + t * key->piv[k1][1]) * D_main_8003DB24;
                        vz = (u * key->piv[k0][2] + t * key->piv[k1][2]) * D_main_8003DB24;
                    } else {
                        vx = key->piv[0][0] * D_main_8003DB24;
                        vy = key->piv[0][1] * D_main_8003DB24;
                        vz = key->piv[0][2] * D_main_8003DB24;
                    }

                    out[0] = a = m[0][0] * sx;
                    out[1] = b = m[0][1] * sy;
                    out[2] = c = m[0][2] * sz;
                    out[9] = px + vx - px * a - py * b - pz * c;
                    out[3] = a = m[1][0] * sx;
                    out[4] = b = m[1][1] * sy;
                    out[5] = c = m[1][2] * sz;
                    out[10] = py + vy - px * a - py * b - pz * c;
                    out[6] = a = m[2][0] * sx;
                    out[7] = b = m[2][1] * sy;
                    out[8] = c = m[2][2] * sz;
                    out[11] = pz + vz - px * a - py * b - pz * c;
                }
            }
        }
    }
}
#endif

INCLUDE_ASM("asm/nonmatchings/main/832A0", fake_func_80083C28);
