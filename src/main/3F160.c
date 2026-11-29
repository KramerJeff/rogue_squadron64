#include "common.h"

#include "common_types.h"

#include "main/01720.h"
#include "main/02420.h"
#include "main/192E0.h"
#include "main/1D000.h"
#include "main/3F160.h"
#include "main/5A750.h"
#include "main/bss_80139020.h"

s32 computeNamedAttachPointTransform(void *, s32, s32, s32 *, void *, s32, s32);

struct D_80130BB0_type *gNpcSlotList;
u16 gNpcSlotListTail;
u16 pad; // necessary for matching, for some reason. Without this pointers beneath it end up misaligned which makes no sense to me
struct D_80130BB8_type *gNpcContextArray;
struct D_80130BB8_type **gNpcContextArrayPtrs;
UNIDENTIFIED_TYPE *D_main_bss_80130BC0;
UNIDENTIFIED_TYPE *D_main_bss_80130BC4;
s32   gNpcNextOpenSlot;

/* Header of the pooled per-NPC data blocks. idx[] is a stack of free entry numbers, cnt its signed top. */
struct NpcDataBlock {
    s8 cnt;
    s8 idx[0x40];
    struct NpcDataBlock *prev;
    struct NpcDataBlock *next;
};

void initNpcSlotList(void) {
    s32 var_a1;

    gNpcSlotList = rs_malloc(sizeof(struct D_80130BB0_type) * 0x800, 0U);
    for (var_a1 = 0; var_a1 < 0x800; var_a1++) {
        gNpcSlotList[var_a1].unk00 = NULL;
        gNpcSlotList[var_a1].prev_idx = var_a1 - 1 ;
        gNpcSlotList[var_a1].next_idx = var_a1 + 1;
    }
    gNpcSlotListTail = 2;
    gNpcSlotList[0].prev_idx = 0xFFFF;
    gNpcSlotList[0].next_idx = 1;
    gNpcSlotList[1].prev_idx = 0;
    gNpcSlotList[1].next_idx = 0xFFFF;
    gNpcSlotList[1].prev_idx = 0xFFFF;
    gNpcSlotList[2].prev_idx = 0xFFFF;
    gNpcSlotList[0x7FF].next_idx = 0xFFFF;
}

s32 allocateNpcSlot(struct D_80130BB8_type *arg0) {
    u16 tail;

    tail = gNpcSlotListTail;
    if (tail == 0xFFFF) {
        return 0xFFFF;
    }
    gNpcSlotListTail = gNpcSlotList[tail].next_idx;
    if (gNpcSlotListTail != 0xFFFF) {
        gNpcSlotList[gNpcSlotListTail].prev_idx = 0xFFFF;
    }
    gNpcSlotList[tail].prev_idx = 0xFFFF;
    gNpcSlotList[tail].next_idx = 0xFFFF;
    gNpcSlotList[tail].unk00 = NULL;
    if (arg0 != NULL) {
        arg0->unk1C[arg0->unk1B++] = tail;
    }
    return tail;
}
u16 popNpcSlotFromTail(u16 arg0, struct D_80130BB8_type *arg1) {
    u8 var_t2;
    u16 var_v1;
    u16 tail;

    if (arg1 != NULL && arg1->unk1B >= 0x10) return 0xFFFF;
    var_t2 = 0;
    if (arg1 != NULL) var_t2 = arg1->unk19;
    tail = gNpcSlotListTail;
    if (tail == 0xFFFF) return 0xFFFF;
    gNpcSlotListTail = gNpcSlotList[tail].next_idx;
    if (gNpcSlotListTail != 0xFFFF) {
        gNpcSlotList[gNpcSlotListTail].prev_idx = 0xFFFF;
    }
    for (var_v1 = arg0; var_v1 != 0xFFFF; var_v1 = gNpcSlotList[var_v1].next_idx) {
        if (gNpcSlotList[var_v1].unk00 == NULL) continue;
        if (var_t2 >= gNpcSlotList[var_v1].unk00->unk19) break;
        arg0 = var_v1;
    }
    gNpcSlotList[tail].next_idx = gNpcSlotList[arg0].next_idx;
    if (gNpcSlotList[tail].next_idx != 0xFFFF) {
        gNpcSlotList[gNpcSlotList[tail].next_idx].prev_idx = tail;
    }
    gNpcSlotList[tail].prev_idx = arg0;
    gNpcSlotList[arg0].next_idx = tail;
    gNpcSlotList[tail].unk00 = arg1;
    if (arg1 != NULL) {
        arg1->unk1C[arg1->unk1B++] = tail;
    }
    return tail;
}

void unregisterAndFreeNpcSlot(u16 arg0, struct D_80130BB8_type *arg1) {
    s32 var_a0;

    for (var_a0 = arg1->unk1B - 1; var_a0 >= 0; var_a0--) {
        if (arg1->unk1C[var_a0] != arg0) continue;

        arg1->unk1B--;
        for (; var_a0 < arg1->unk1B; var_a0++) {
            arg1->unk1C[var_a0] = arg1->unk1C[var_a0 + 1];
        }
        if (gNpcSlotList[arg0].next_idx != 0xFFFF) {
            gNpcSlotList[gNpcSlotList[arg0].next_idx].prev_idx =gNpcSlotList[arg0].prev_idx;
        }
        if (gNpcSlotList[arg0].prev_idx != 0xFFFF) {
            gNpcSlotList[gNpcSlotList[arg0].prev_idx].next_idx = gNpcSlotList[arg0].next_idx;
        }
        gNpcSlotList[arg0].next_idx = gNpcSlotListTail;
        if (gNpcSlotListTail != 0xFFFF) {
            gNpcSlotList[gNpcSlotListTail].prev_idx = arg0;
        }
        gNpcSlotListTail = arg0;
        gNpcSlotList[arg0].prev_idx = 0xFFFF;
        break;
    }
}

s32 slotDispatcherIter(u16 arg0, s32 arg1, UNIDENTIFIED_TYPE *arg2) {
    u16 temp_s3;
    u16 var_s0;
    struct D_80130BB8_type *temp_a0;

    while (arg0 != 0xFFFF) {
        if (gNpcSlotList[arg0].unk00 != NULL) {
            temp_a0 = gNpcSlotList[arg0].unk00;
            temp_a0->unk1A++;
            if (!(temp_a0->unk14 & 8)) {
                var_s0 = gNpcSlotList[arg0].next_idx;
                temp_s3 = gNpcSlotList[arg0].prev_idx;
                if (temp_a0->update_func(temp_a0, arg1, arg2) != 0) {
                    if (gNpcSlotList[arg0].prev_idx == temp_s3) {
                        var_s0 = gNpcSlotList[arg0].next_idx;
                    } else if ((var_s0 != 0xFFFF) && (gNpcSlotList[var_s0].prev_idx != temp_s3)) {
                        var_s0 = 0xFFFF;
                    }
                } else {
                    var_s0 = 0xFFFF;
                }
            } else {
                var_s0 = gNpcSlotList[arg0].next_idx;
            }
            temp_a0->unk1A--;
            if (!temp_a0->unk1A && (temp_a0->unk14 & 8)) {
                destroyNpcSlotByIndex(arg0);
            }
        } else {
            var_s0 = gNpcSlotList[arg0].next_idx;
        }
        arg0 = var_s0;
    }
    return 1;
}

void slotDispatcherInner(struct D_80130BB8_type *arg0) {
    struct NpcDataBlock **head;
    struct NpcDataBlock *b;
    struct NpcDataBlock *n;
    struct NpcDataBlock *x;
    s32 i;
    s8 *q;
    s32 off;
    s8 c;

    if (arg0->unk14 & 4) return;
    if (arg0->unk14 & 1) {
        head = (struct NpcDataBlock **)&D_main_bss_80130BC0;
    } else {
        head = (struct NpcDataBlock **)&D_main_bss_80130BC4;
    }
    b = *head;
    if (b == NULL) {
        b = rs_malloc(0x204C, 0);
        i = 0x3F;
        q = (s8 *)b + 0x3F;
        b->prev = NULL;
        b->next = NULL;
        do {
            q[1] = i;
            i--;
            q--;
        } while (i >= 0);
        c = 0x1F;
        if (arg0->unk14 & 1) c = 0x3F;
        b->cnt = c;
        *head = b;
    }
    arg0->unk18 = b->idx[b->cnt];
    if (arg0->unk14 & 1) {
        off = b->idx[b->cnt--] << 7;
    } else {
        off = b->idx[b->cnt--] << 8;
    }
    arg0->unk04 = (u8 *)b + (off + 0x4C);
    c = b->cnt;
    if (c < 0) {
        if (b->prev != NULL) {
            b->prev->next = b->next;
        } else {
            *head = b->next;
        }
        if (b->next != NULL) {
            b->next->prev = b->prev;
        }
        b->prev = NULL;
        b->next = NULL;
        return;
    }
    if (b->prev != NULL && c < b->prev->cnt) {
        n = b->next;
        if (n != NULL) n->prev = b->prev;
        b->prev->next = b->next;
        x = b->prev;
        b->next = x;
        n = b->prev->prev;
        if (n != NULL) {
            n->next = b;
        } else {
            *head = b;
        }
        b->prev = b->prev->prev;
        b->next->prev = b;
    }
}

void reinsertNpcIntoSortedFreeList(struct D_80130BB8_type *arg0) {
    struct NpcDataBlock **head;
    struct NpcDataBlock *b;
    struct NpcDataBlock *n;
    struct NpcDataBlock *x;
    u8 *base;
    u8 t;

    if (arg0->unk14 & 4) {
        if (arg0->unk04 != NULL) {
            rs_free(arg0->unk04);
        }
        return;
    }
    if (arg0->unk14 & 1) {
        head = (struct NpcDataBlock **)&D_main_bss_80130BC0;
    } else {
        head = (struct NpcDataBlock **)&D_main_bss_80130BC4;
    }
    /* Matching artifact: unk04 is reloaded in each branch, so the base assignment is repeated. */
    if (arg0->unk14 & 1) {
        base = (u8 *)arg0->unk04 - 0x4C;
        b = (struct NpcDataBlock *)(base - (arg0->unk18 << 7));
    } else {
        base = (u8 *)arg0->unk04 - 0x4C;
        b = (struct NpcDataBlock *)(base - (arg0->unk18 << 8));
    }
    /* Matching artifact: u8 temporary with an (s8) cast on the index. */
    t = b->cnt + 1;
    b->cnt = t;
    b->idx[(s8)t] = arg0->unk18;
    if (b->next == NULL && b->prev == NULL && b->cnt == 0) {
        struct NpcDataBlock *h = *head;
        b->next = h;
        if (h != NULL) {
            h->prev = b;
        }
        *head = b;
    } else if (b->next != NULL) {
        n = b->next;
        if (n->cnt < b->cnt) {
            if (b->prev != NULL) {
                b->prev->next = n;
            } else {
                *head = n;
            }
            b->next->prev = b->prev;
            if (b->next->next != NULL) {
                b->next->next->prev = b;
            }
            x = b->next;
            b->prev = x;
            b->next = x->next;
            b->prev->next = b;
        }
    }
    arg0->unk04 = NULL;
    arg0->unk14 &= 0xFFFC;
}

void destroyNpcSlotByIndex(u16 arg0) {
    s32 var_a2;
    struct D_80130BB8_type *temp_s0;

    temp_s0 = gNpcSlotList[arg0].unk00;
    if (temp_s0 == NULL) return;
    if (temp_s0->unk1A != 0) {
        temp_s0->unk14 |= 8;
    } else {
        temp_s0->unk08 = NULL;
        temp_s0->unk1A++;
        if (temp_s0->update_func != NULL) temp_s0->update_func(temp_s0, 2, NULL);
        temp_s0->unk1A--;
        reinsertNpcIntoSortedFreeList(temp_s0);
        for (var_a2 = temp_s0->unk1B - 1; var_a2 >= 0; var_a2--) {
            if (gNpcSlotList[temp_s0->unk1C[var_a2]].next_idx != 0xFFFF) {
                gNpcSlotList[gNpcSlotList[temp_s0->unk1C[var_a2]].next_idx].prev_idx = gNpcSlotList[temp_s0->unk1C[var_a2]].prev_idx;
            }
            if (gNpcSlotList[temp_s0->unk1C[var_a2]].prev_idx != 0xFFFF) {
                gNpcSlotList[gNpcSlotList[temp_s0->unk1C[var_a2]].prev_idx].next_idx = gNpcSlotList[temp_s0->unk1C[var_a2]].next_idx;
            }
            gNpcSlotList[temp_s0->unk1C[var_a2]].next_idx = gNpcSlotListTail;
            if (gNpcSlotListTail != 0xFFFF) {
                gNpcSlotList[gNpcSlotListTail].prev_idx = temp_s0->unk1C[var_a2];
            }
            gNpcSlotList[temp_s0->unk1C[var_a2]].prev_idx = 0xFFFF;
            gNpcSlotListTail = temp_s0->unk1C[var_a2];
        }
        gNpcNextOpenSlot++;
        gNpcContextArrayPtrs[gNpcNextOpenSlot] = temp_s0;
    }
}

u16 revalidateNpcSlotIterator(struct findActiveNpcInSlotChain_arg1 *arg0) {
    u16 idx;

    idx = arg0->unk2;
    if (idx != gNpcSlotList[arg0->unk0].next_idx &&
        (idx == 0xFFFF || arg0->unk4 != gNpcSlotList[idx].next_idx ||
         (arg0->unk4 != 0xFFFF && idx != gNpcSlotList[arg0->unk4].prev_idx))) {
        return 0xFFFF;
    }
    while (idx != 0xFFFF) {
        if (gNpcSlotList[idx].unk00 != NULL) {
            arg0->unk0 = idx;
            arg0->unk2 = gNpcSlotList[idx].next_idx;
            if (arg0->unk2 != 0xFFFF) {
                arg0->unk4 = gNpcSlotList[arg0->unk2].next_idx;
            } else {
                arg0->unk4 = 0xFFFF;
            }
            return gNpcSlotList[idx].unk00->unk16;
        }
        idx = gNpcSlotList[idx].next_idx;
    }
    return 0xFFFF;
}

void *relinkNpcSlotToNewParentGroup(struct findActiveNpcInSlotChain_arg1 *arg0) {
    struct D_80130BB8_type *ctx;
    u16 idx;

    idx = arg0->unk2;
    if (idx != gNpcSlotList[arg0->unk0].next_idx &&
        (idx == 0xFFFF || arg0->unk4 != gNpcSlotList[idx].next_idx ||
         (arg0->unk4 != 0xFFFF && idx != gNpcSlotList[arg0->unk4].prev_idx))) {
        return NULL;
    }
    while (idx != 0xFFFF) {
        ctx = gNpcSlotList[idx].unk00;
        if (ctx != NULL && ctx->unk08 != NULL) {
            arg0->unk0 = idx;
            arg0->unk2 = gNpcSlotList[idx].next_idx;
            if (arg0->unk2 != 0xFFFF) {
                arg0->unk4 = gNpcSlotList[arg0->unk2].next_idx;
            } else {
                arg0->unk4 = 0xFFFF;
            }
            return ctx->unk08;
        }
        idx = gNpcSlotList[idx].next_idx;
    }
    return NULL;
}

void destroyNpcSlotChain(u16 arg0) {
    u16 var_a0;

    while (arg0 != 0xFFFF) {
        var_a0 = gNpcSlotList[arg0].next_idx;
        if (gNpcSlotList[arg0].unk00 != NULL) {
            unregisterAndFreeNpcSlot(arg0, gNpcSlotList[arg0].unk00);
        } else {
            if (var_a0 != 0xFFFF) {
                gNpcSlotList[gNpcSlotList[arg0].next_idx].prev_idx = gNpcSlotList[arg0].prev_idx;
            }
            if (gNpcSlotList[arg0].prev_idx != 0xFFFF) {
                gNpcSlotList[gNpcSlotList[arg0].prev_idx].next_idx = gNpcSlotList[arg0].next_idx;
            }
            gNpcSlotList[arg0].next_idx = gNpcSlotListTail;
            if (gNpcSlotListTail != 0xFFFF) {
                gNpcSlotList[gNpcSlotListTail].prev_idx = arg0;
            }
            gNpcSlotListTail = arg0;
            gNpcSlotList[arg0].prev_idx = 0xFFFF;
        }
        arg0 = var_a0;
    }
}

/* Message passed to spawnChildNpcWithTransform. On message 1 the handler always reads unk0C and the low half of unk10;
 * it reads unk08 for type 2, and for type 1 when bit 0 of unk14 is set. */
struct InheritedSpawnMsg {
    s16 type;       /* 0x00 */
    s16 parentSlot; /* 0x02 */
    void *unk04;    /* 0x04 */
    s32 unk08;      /* 0x08 */
    u32 unk0C;      /* 0x0C */
    s32 unk10;      /* 0x10 */
    s16 unk14;      /* 0x14 */
};

typedef struct { f32 v[3]; } Vec3Copy;

/* Data block of an NPC spawned by spawnChildNpcWithTransform (self->unk04). */
struct ChildNpcData {
    Mat4x3 m;     /* 0x00 world transform */
    Mat4x3 local; /* 0x30 transform relative to the parent (type 0) */
    Vec3f off;    /* 0x60 */
    u16 parent;   /* 0x6C parent slot */
    u16 chain;    /* 0x6E */
    u32 model;    /* 0x70 */
    s16 attach;   /* 0x74 */
    s16 type;     /* 0x76 */
    u16 flags;    /* 0x78 */
};

/* Same bodies as getNpcContextField8, findFreeNpcSlotByKey and getNextSlotNpcTypeId (defined later in the file). */
static inline void *getNpcContextField8Inline(u16 arg0) {
    if (gNpcSlotList[arg0].unk00 != NULL) {
        return gNpcSlotList[arg0].unk00->unk08;
    } else {
        return NULL;
    }
}

static inline u16 findFreeNpcSlotByKeyInline(u16 arg1) {
    u16 var_s0;

    var_s0 = 0xFFFF;
    if (arg1 != 0xFFFF) {
        if (gNpcSlotList[arg1].unk00 != NULL) {
            var_s0 = allocateNpcSlot(NULL);
            if (var_s0 != 0xFFFF) {
                popNpcSlotFromTail(var_s0, gNpcSlotList[arg1].unk00);
            }
        }
    }
    return var_s0;
}

static inline u16 getNextSlotNpcTypeIdInline(u16 arg0) {
    if ((arg0 == 0xFFFF) || (gNpcSlotList[arg0].next_idx == 0xFFFF)) {
        return 0xFFFF;
    } else {
        return gNpcSlotList[gNpcSlotList[arg0].next_idx].unk00->unk16;
    }
}

s32 computeNamedAttachPointTransform(void *, s32, s32, s32 *, void *, s32, s32);
extern u16 D_main_bss_8013959E; // TEMP permuter

s32 spawnChildNpcWithTransform(struct D_80130BB8_type *self, u16 arg1, void *arg2) {
    Mat4x3 tmp;
    Mat4x3 inv;
    Vec3f d;
    Mat4x3 loc;
    Mat4x3 a;
    Mat4x3 b;
    s32 idx;
    struct ChildNpcData *data;
    struct InheritedSpawnMsg *m = arg2;
    f32 *parent;

    data = (struct ChildNpcData *)self->unk04;
    switch (arg1) {
        case 1:

            if (m->unk04 != NULL) {
                zmemcpy((u8 *)data, m->unk04, 0x30);
            }
            data->m[3][0] = data->m[3][1] = data->m[3][2] = 0.0f;
            self->unk08 = (UNIDENTIFIED_TYPE *)data;
            self->unk0C = 0;
            popNpcSlotFromTail(D_main_bss_8013959E, self);
            data->flags = m->unk14;
            data->type = m->type;
            data->model = m->unk0C;
            data->attach = m->unk10;
            data->parent = m->parentSlot;
            switch (data->type) {
                case 0:
                    parent = getNpcContextField8Inline(m->parentSlot);
                    mat34CrossRowsAndCopyPos(tmp, (void *)parent, 1.0f);
                    tmp[3][0] = tmp[3][1] = tmp[3][2] = 0.0f;
                    mat3x3InverseInto(inv, tmp);
                    d[0] = data->m[0][0] - parent[0];
                    d[1] = data->m[0][1] - parent[1];
                    d[2] = data->m[0][2] - parent[2];
                    transformVec3ByMat34(inv, d, loc[0]);
                    transformVec3ByMat34(inv, data->m[1], loc[1]);
                    transformVec3ByMat34(inv, data->m[2], loc[2]);
                    mat34CrossRowsAndCopyPos(data->local, loc, 1.0f);
                    break;
                case 1:
                    if (data->flags & 1) {
                        *(Vec3Copy *)data->off = *(Vec3Copy *)m->unk08;
                    }
                    break;
                case 2:
                    parent = getNpcContextField8Inline(m->parentSlot);
                    zmemcpy((u8 *)data, (u8 *)parent, 0x30);
                    *(Vec3Copy *)data->off = *(Vec3Copy *)m->unk08;
                    break;
            }
            data->chain = findFreeNpcSlotByKeyInline(data->parent);
            break;
        case 2:
            if (data->chain != 0xFFFF) {
                destroyNpcSlotChain(data->chain);
            }
            return 1;
        case 3:
            if (data->chain != 0xFFFF && getNextSlotNpcTypeIdInline(data->chain) == data->parent) {
                switch (data->type) {
                    case 0:
                        parent = getNpcContextField8Inline(data->parent);
                        mat34CrossRowsAndCopyPos(a, (void *)parent, 1.0f);
                        mat3x4Multiply(a, data->local, b);
                        extractOrthonormalFrameFromStruct(data->m, b);
                    copy_pos:
                        *(Vec3Copy *)data->m[3] = *(Vec3Copy *)(parent + 9);
                        return 1;
                    case 1:
                        idx = data->attach;
                        computeNamedAttachPointTransform((void *)data->model, 0, 0, &idx, data, 0, 0);
                        if (data->flags & 1) {
                            data->m[0][0] += data->m[1][0] * data->off[0];
                            data->m[0][1] += data->m[1][1] * data->off[1];
                            data->m[0][2] += data->m[1][2] * data->off[2];
                        }
                        parent = getNpcContextField8Inline(data->parent);
                        goto copy_pos;
                    case 2:
                        parent = getNpcContextField8Inline(data->parent);
                        mat34CrossRowsAndCopyPos(a, (void *)parent, 1.0f);
                        transformVec3ByMat34(a, data->off, data->m[0]);
                        *(Vec3Copy *)data->m[1] = *(Vec3Copy *)(parent + 3);
                        *(Vec3Copy *)data->m[2] = *(Vec3Copy *)(parent + 6);
                        goto copy_pos;
                }
                return 1;
            }
            destroyNpcSlotByIndex(self->unk16);
            break;
    }
    return 1;
}

/* Same body as spawnNpcOfType, inlined into the spawnInheritedNpcVariant* functions. */
static inline u16 spawnNpcOfTypeInline(npc_update arg0, void *arg1, u32 arg2, u8 arg3) {
    u16 var_a1;
    struct D_80130BB8_type *temp_s0;

    if (gNpcNextOpenSlot < 0) {
        for (var_a1 = gNpcSlotList[1].prev_idx; var_a1 != 0xFFFF; var_a1 = gNpcSlotList[var_a1].prev_idx) {
            if ((gNpcSlotList[var_a1].unk00 != NULL) && (gNpcSlotList[var_a1].unk00->unk1A == 0)) {
                destroyNpcSlotByIndex(var_a1);
                break;
            }
        }
    }
    temp_s0 = gNpcContextArrayPtrs[gNpcNextOpenSlot--];
    temp_s0->unk04 = NULL;
    temp_s0->unk08 = NULL;
    temp_s0->unk0C = 0;
    temp_s0->update_func = arg0;
    temp_s0->unk10 = 0;
    temp_s0->unk14 = arg2;
    temp_s0->unk1B = 0;
    temp_s0->unk1A = 0;
    temp_s0->unk19 = arg3;
    temp_s0->unk16 = allocateNpcSlot(temp_s0);
    gNpcSlotList[temp_s0->unk16].unk00 = temp_s0;
    popNpcSlotFromTail(0U, temp_s0);
    slotDispatcherInner(temp_s0);
    slotDispatcherIter(temp_s0->unk16, 1, arg1);
    return temp_s0->unk16;
}

INCLUDE_ASM("asm/nonmatchings/main/3F160", spawnInheritedNpcVariantA);

#if 0
// NON_MATCHING: score 3 - extra stores that initialise the msg fields the original leaves unset
/* Original bug: the target never sets msg.unk0C or msg.unk10, but spawnChildNpcWithTransform copies both
 * (lw 0xC at 0x8003F28C, lhu 0x12 at 0x8003F298) on message 1 for every type. */
u16 spawnInheritedNpcVariantA(s16 arg0, s32 arg1) {
    struct InheritedSpawnMsg msg;
    f32 dt;
    u16 ret;

    msg.parentSlot = arg0;
    msg.type = 2;
    msg.unk08 = arg1;
    msg.unk14 = 0;
    msg.unk0C = 0;
    msg.unk10 = 0;
    msg.unk04 = NULL;
    ret = spawnNpcOfTypeInline(spawnChildNpcWithTransform, &msg, 1, gNpcSlotList[(u16)arg0].unk00->unk19 + 1);
    if (ret != 0xFFFF) {
        dt = 0.033333335f;
        slotDispatcherIter(ret, 3, &dt);
    }
    return ret;
}
#endif

INCLUDE_ASM("asm/nonmatchings/main/3F160", spawnInheritedNpcVariantB);

#if 0
// NON_MATCHING: score 4 - extra stores that initialise the msg fields the original leaves unset
/* Original bug: the target never sets msg.unk0C or msg.unk10, but spawnChildNpcWithTransform copies both
 * (lw 0xC at 0x8003F28C, lhu 0x12 at 0x8003F298) on message 1 for every type. */
u16 spawnInheritedNpcVariantB(s16 arg0, s32 arg1) {
    struct InheritedSpawnMsg msg;
    f32 dt;
    u16 ret;

    msg.parentSlot = arg0;
    msg.type = 0;
    msg.unk04 = (void *)arg1;
    msg.unk14 = 0;
    msg.unk08 = 0;
    msg.unk0C = 0;
    msg.unk10 = 0;
    ret = spawnNpcOfTypeInline(spawnChildNpcWithTransform, &msg, 1, gNpcSlotList[(u16)arg0].unk00->unk19 + 1);
    if (ret != 0xFFFF) {
        dt = 0.033333335f;
        slotDispatcherIter(ret, 3, &dt);
    }
    return ret;
}
#endif

INCLUDE_ASM("asm/nonmatchings/main/3F160", spawnInheritedNpcVariantC);

#if 0
// NON_MATCHING: score 17 - the added check for a failed attach point lookup (3 more insns, two saved registers swap)
/* Original bug: the target ignores the result of computeNamedAttachPointTransform ($v0 is overwritten at 0x8003FA78).
 * On failure that function writes neither output, so the unset mtx and attach go into the spawn message, which
 * spawnChildNpcWithTransform copies (msg+0x4 matrix at 0x8003F240, lhu 0x12 at 0x8003F298). Returning 0xFFFF
 * (no NPC) is a chosen behaviour, not the original one. See docs/breadth_pass/reports/3F160.md. */
u16 spawnInheritedNpcVariantC(s16 arg0, s32 arg1, s32 arg2) {
    struct InheritedSpawnMsg msg;
    f32 mtx[12];
    s32 attach;
    f32 dt;
    struct D_80130BB8_type *parent;
    u16 ret;

    parent = gNpcSlotList[(u16)arg0].unk00;
    if (computeNamedAttachPointTransform((void *)parent->unk0C, arg1, 0, &attach, mtx, 0, 0) == 0) {
        return 0xFFFF;
    }
    msg.type = 1;
    msg.parentSlot = arg0;
    msg.unk0C = parent->unk0C;
    msg.unk04 = mtx;
    msg.unk10 = attach;
    if (arg2 != 0) {
        msg.unk14 = 1;
        msg.unk08 = arg2;
    } else {
        msg.unk14 = 0;
    }
    ret = spawnNpcOfTypeInline(spawnChildNpcWithTransform, &msg, 1, parent->unk19 + 1);
    if (ret != 0xFFFF) {
        dt = 0.033333335f;
        slotDispatcherIter(ret, 3, &dt);
    }
    return ret;
}
#endif

void freeNpcSlotArray(void) {
    rs_free(gNpcSlotList);
    gNpcSlotList = NULL;
}

u16 findActiveNpcInSlotChain(u16 arg0, struct findActiveNpcInSlotChain_arg1 *arg1) {
    while (arg0 != 0xFFFF) {
        if (gNpcSlotList[arg0].unk00 != NULL) {
            if (arg1 != NULL) {
                arg1->unk0 = arg0;
                arg1->unk2 = gNpcSlotList[arg0].next_idx;
                if (arg1->unk2 != 0xFFFF) {
                    arg1->unk4 = gNpcSlotList[arg1->unk2].next_idx;
                } else {
                    arg1->unk4 = 0xFFFF;
                }
            }
            return gNpcSlotList[arg0].unk00->unk16;
        }
        arg0 = gNpcSlotList[arg0].next_idx;
    }
    return 0xFFFF;
}

void *findFirstActiveNpcChildInChain(u16 arg0, struct findActiveNpcInSlotChain_arg1 *arg1) {
    struct D_80130BB8_type *ctx;

    while (arg0 != 0xFFFF) {
        ctx = gNpcSlotList[arg0].unk00;
        if (ctx != NULL && ctx->unk08 != NULL) {
            if (arg1 != NULL) {
                arg1->unk0 = arg0;
                arg1->unk2 = gNpcSlotList[arg0].next_idx;
                if (arg1->unk2 != 0xFFFF) {
                    arg1->unk4 = gNpcSlotList[arg1->unk2].next_idx;
                } else {
                    arg1->unk4 = 0xFFFF;
                }
            }
            return ctx->unk08;
        }
        arg0 = gNpcSlotList[arg0].next_idx;
    }
    return NULL;
}

void allocNpcContextArrays(void) {
    s32 var_a2;
    struct D_80130BB8_type **temp_v0;
    struct D_80130BB8_type **var_a1;
    struct D_80130BB8_type *var_a0;

    gNpcContextArray     = rs_malloc(sizeof(struct D_80130BB8_type)  * 0xC0, 0U);
    gNpcContextArrayPtrs = rs_malloc(sizeof(struct D_80130BB8_type*) * 0xC0, 0U);
    for (var_a2 = 0xBF; var_a2 >= 0; var_a2--) {
        gNpcContextArrayPtrs[var_a2] = &gNpcContextArray[var_a2];
    }
    gNpcNextOpenSlot = 0xBF;
    D_main_bss_80130BC4 = NULL;
    D_main_bss_80130BC0 = NULL;
}

void destroyNpcContextArrays(void) {
    UNIDENTIFIED_TYPE *node;

    while (gNpcNextOpenSlot < 191) {
        destroyTransientNpcSlots();
    }
    node = D_main_bss_80130BC0;
    while (node != NULL) {
        D_main_bss_80130BC0 = *(UNIDENTIFIED_TYPE **)((u8 *)node + 0x48);
        rs_free(node);
        node = D_main_bss_80130BC0;
    }
    node = D_main_bss_80130BC4;
    while (node != NULL) {
        D_main_bss_80130BC4 = *(UNIDENTIFIED_TYPE **)((u8 *)node + 0x48);
        rs_free(node);
        node = D_main_bss_80130BC4;
    }
    rs_free(gNpcContextArrayPtrs);
    rs_free(gNpcContextArray);
    gNpcContextArrayPtrs = NULL;
    gNpcContextArray = NULL;
}

u16 spawnNpcWithSubtype(npc_update arg0, void *arg1, u32 arg2, u8 arg3) {
    u16 var_a1;
    struct D_80130BB8_type *temp_s0;

    if (gNpcNextOpenSlot < 0) {
        for (var_a1 = gNpcSlotList[1].prev_idx; var_a1 != 0xFFFF; var_a1 = gNpcSlotList[var_a1].prev_idx) {
            if ((gNpcSlotList[var_a1].unk00 != NULL) && (gNpcSlotList[var_a1].unk00->unk1A == 0)) {
                destroyNpcSlotByIndex(var_a1);
                break;
            }
        }
    }
    temp_s0 = gNpcContextArrayPtrs[gNpcNextOpenSlot--];
    temp_s0->unk04 = NULL;
    temp_s0->unk08 = NULL;
    temp_s0->unk0C = 0;
    temp_s0->update_func = arg0;
    temp_s0->unk10 = 0;
    temp_s0->unk14 = arg2;
    temp_s0->unk1B = 0;
    temp_s0->unk1A = 0;
    temp_s0->unk19 = arg3;
    temp_s0->unk16 = allocateNpcSlot(temp_s0);
    gNpcSlotList[temp_s0->unk16].unk00 = temp_s0;
    popNpcSlotFromTail(0U, temp_s0);
    slotDispatcherInner(temp_s0);
    slotDispatcherIter(temp_s0->unk16, 8, arg1);
    return temp_s0->unk16;
}

u16 spawnNpcOfType(npc_update arg0, void *arg1, u32 arg2, u8 arg3) {
    u16 var_a1;
    struct D_80130BB8_type *temp_s0;

    if (gNpcNextOpenSlot < 0) {
        for (var_a1 = gNpcSlotList[1].prev_idx; var_a1 != 0xFFFF; var_a1 = gNpcSlotList[var_a1].prev_idx) {
            if ((gNpcSlotList[var_a1].unk00 != NULL) && (gNpcSlotList[var_a1].unk00->unk1A == 0)) {
                destroyNpcSlotByIndex(var_a1);
                break;
            }
        }
    }
    temp_s0 = gNpcContextArrayPtrs[gNpcNextOpenSlot--];
    temp_s0->unk04 = NULL;
    temp_s0->unk08 = NULL;
    temp_s0->unk0C = 0;
    temp_s0->update_func = arg0;
    temp_s0->unk10 = 0;
    temp_s0->unk14 = arg2;
    temp_s0->unk1B = 0;
    temp_s0->unk1A = 0;
    temp_s0->unk19 = arg3;
    temp_s0->unk16 = allocateNpcSlot(temp_s0);
    gNpcSlotList[temp_s0->unk16].unk00 = temp_s0;
    popNpcSlotFromTail(0U, temp_s0);
    slotDispatcherInner(temp_s0);
    slotDispatcherIter(temp_s0->unk16, 1, arg1);
    return temp_s0->unk16;
}

struct D_80130BB8_type *getNpcContextByIndex(u16 arg0) {
    return gNpcSlotList[arg0].unk00;
}

void *getNpcContextField8(u16 arg0) {
    if (gNpcSlotList[arg0].unk00 != NULL) {
        return gNpcSlotList[arg0].unk00->unk08;
    } else {
        return NULL;
    }
}

u16 findFreeNpcSlotByKey(u16 arg0, u16 arg1) {
    u16 var_s0;

    var_s0 = 0xFFFF;
    if (arg1 != 0xFFFF) {
        if (gNpcSlotList[arg1].unk00 != NULL) {
            var_s0 = allocateNpcSlot(NULL);
            if (var_s0 != 0xFFFF) {
                popNpcSlotFromTail(var_s0, gNpcSlotList[arg1].unk00);
            }
        }
    }
    return var_s0;
}

u16 getNextSlotNpcTypeId(u16 arg0) {
    if ((arg0 == 0xFFFF) || (gNpcSlotList[arg0].next_idx == 0xFFFF)) {
        return 0xFFFF;
    } else {
        return gNpcSlotList[gNpcSlotList[arg0].next_idx].unk00->unk16;
    }
}

u16 getNpcNextSlotIndex(u16 arg0) {
    u16 ret;
    if (arg0 != 0xFFFF) {
        ret = gNpcSlotList[arg0].next_idx;
    } else {
        ret = 0xFFFF;
    }
    return ret;
}

void destroyTransientNpcSlots(void) {
    u16 var_a1;

    for (var_a1 = gNpcSlotList[1].prev_idx; var_a1 != 0xFFFF; var_a1 = gNpcSlotList[var_a1].prev_idx) {
        if ((gNpcSlotList[var_a1].unk00 != NULL) && (gNpcSlotList[var_a1].unk00->unk1A == 0)) {
            destroyNpcSlotByIndex(var_a1);
            break;
        }
    }
}

INCLUDE_ASM("asm/nonmatchings/main/3F160", fake_func_80040304);
