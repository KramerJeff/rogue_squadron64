#include "common.h"

#include "common_types.h"

#include "main/overlay_loading.h"
#include "main/main_heap.h"
#include "main/npc_slots.h"
#include "main/192E0.h"
#include "main/math_vec_trig.h"
#include "main/matrix_frame_math.h"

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

/* Priority of an NPC context, 0 for none. Needed to match as an inline written in this order: the
   int-typed `return 0` becomes a subreg store, so the first jump pass does not turn the if/else into
   `t2 = 0; if (p) t2 = ...`; that is what lets the first null test of popNpcSlotFromTail branch past
   both tests with `move t2,zero` in its delay slot, as in the target. */
static inline u8 npcPriorityOf(struct D_80130BB8_type *p) {
    if (p == NULL) return 0;
    return p->unk19;
}

u16 popNpcSlotFromTail(u16 arg0, struct D_80130BB8_type *arg1) {
    u8 var_t2;
    u16 var_v1;
    u16 tail;
    struct D_80130BB8_type *ctx;
    s32 ffff;

    if (arg1 != NULL && arg1->unk1B >= 0x10) return 0xFFFF;
    ctx = arg1; // needed to match: keeps the second null test from being folded into the first by cse
    var_t2 = npcPriorityOf(ctx);
    tail = gNpcSlotListTail;
    ffff = 0xFFFF; // needed to match: gives the 0xFFFF constant a3 and the tail's %hi a2
    if (tail == 0xFFFF) return 0xFFFF;
    gNpcSlotListTail = gNpcSlotList[tail].next_idx;
    if (gNpcSlotListTail != 0xFFFF) {
        gNpcSlotList[gNpcSlotListTail].prev_idx = ffff;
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
    // original game bug, kept to match: only bits 0-1 are cleared; bit 8 (deferred destroy) survives the free, so a
    // stale send to this context would run destroyNpcSlotByIndex on it again (ISSUES.md P10, not reached)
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

/* Transform matrix (unk08) of the NPC in slot idx, NULL if the slot is empty. A macro: as a static inline the
   result lands in a1 and is copied to s1 (score 39). */
#define PARENT_MTX(par, idx) { struct D_80130BB8_type *n_ = gNpcSlotList[idx].unk00; par = NULL; if (n_ != NULL) par = (void *)n_->unk08; }

/* Per-NPC data block of an NPC spawned by spawnChildNpcWithTransform (self->unk04). */
struct ChildNpcData {
    Mat4x3 mtx;        /* 0x00 rows: position, then three axes (0x24 = last row) */
    Mat4x3 localMtx;   /* 0x30 transform relative to the parent */
    Vec3f offset;      /* 0x60 */
    u16 parentSlot;    /* 0x6C */
    u16 linkSlot;      /* 0x6E */
    s32 attachModel;   /* 0x70 */
    s16 attachIndex;   /* 0x74 */
    s16 type;          /* 0x76 */
    u16 flags;         /* 0x78 */
};

/* View of struct InheritedSpawnMsg as the handler reads it (halfword reads of unk10). On message 1 the handler
   copies model and attach for every type; spawnInheritedNpcVariantA and B never set them (original game bug,
   reproduced and documented at those callers). */
struct ChildSpawnMsgView {
    u16 type;        /* 0x00 */
    u16 parentSlot;  /* 0x02 */
    u8 *mtx;         /* 0x04 */
    Vec3f *offset;   /* 0x08 */
    s32 model;       /* 0x0C */
    u16 unk10;       /* 0x10 */
    u16 attach;      /* 0x12 */
    u16 flags;       /* 0x14 */
};

typedef struct { f32 x, y, z; } ChildVec3;

/* Same body as getNextSlotNpcTypeId. */
static inline u16 nextSlotNpcTypeIdInline(u16 arg0) {
    if ((arg0 == 0xFFFF) || (gNpcSlotList[arg0].next_idx == 0xFFFF)) {
        return 0xFFFF;
    } else {
        return gNpcSlotList[gNpcSlotList[arg0].next_idx].unk00->unk16;
    }
}

extern u16 D_main_bss_8013959E[]; /* accessed as an array: in_struct, so the load stays after the stores */

s32 spawnChildNpcWithTransform(struct D_80130BB8_type *self, u16 arg1, void *arg2) {
    struct ChildNpcData *buf;
    s32 msg;
    u16 slot;
    f32 (*par)[3];
    Mat4x3 sp20;
    Mat4x3 sp50;
    Vec3f sp80;
    Mat4x3 sp90;
    Mat4x3 spC0;
    Mat4x3 spF0;
    s32 sp120;
    f32 zero;
    f32 one;
    struct ChildSpawnMsgView *a;

    msg = arg1;
    buf = (struct ChildNpcData *)self->unk04;
    switch (msg) {
    case 1: {
        // TODO(revisit): identical-arms branch on the spawn type, approved by the owner 2026-12-04; replace it if the original source shape turns up.
        /* No-op branch on the spawn type (identical arms, merged by cross-jumping). The join it leaves until jump2
           stops cse (both passes) from following the copy into the uses of a, so a stays a separate register (s0)
           from arg2 (s5, read again for type 2). A plain `a = arg2;` is merged into arg2 (score 54). The == 2
           compare reuses the constant-2 register of the outer switch; a test without it (NULL, flags, type 0/1)
           raises arg2's allocation priority over that constant's and swaps s4/s5 (score 8). */
        if (((struct ChildSpawnMsgView *)arg2)->type == 2) {
            a = arg2;
        } else {
            a = arg2;
        }
        if (a->mtx != NULL) {
            zmemcpy((u8 *)buf, a->mtx, 0x30);
        }
        zero = 0.0f;
        buf->mtx[3][2] = zero;
        buf->mtx[3][1] = zero;
        buf->mtx[3][0] = zero;
        self->unk08 = (void *)buf;
        self->unk0C = 0;
        popNpcSlotFromTail(D_main_bss_8013959E[0], self);
        buf->flags = a->flags;
        buf->type = a->type;
        buf->attachModel = a->model;
        buf->attachIndex = a->attach;
        buf->parentSlot = a->parentSlot;
        switch (buf->type) {
        case 0:
            PARENT_MTX(par, a->parentSlot);
            one = 1.0f;
            mat34CrossRowsAndCopyPos(sp20, par, one);
            sp20[3][2] = zero;
            sp20[3][1] = zero;
            sp20[3][0] = zero;
            mat3x3InverseInto(sp50, sp20);
            sp80[0] = buf->mtx[0][0] - par[0][0];
            sp80[1] = buf->mtx[0][1] - par[0][1];
            sp80[2] = buf->mtx[0][2] - par[0][2];
            transformVec3ByMat34(sp50, sp80, sp90[0]);
            transformVec3ByMat34(sp50, buf->mtx[1], sp90[1]);
            transformVec3ByMat34(sp50, buf->mtx[2], sp90[2]);
            mat34CrossRowsAndCopyPos(buf->localMtx, sp90, one);
            break;
        case 1:
            if (buf->flags & 1) {
                *(ChildVec3 *)buf->offset = *(ChildVec3 *)a->offset;
            }
            break;
        case 2:
            PARENT_MTX(par, a->parentSlot);
            zmemcpy((u8 *)buf, (u8 *)par, 0x30);
            *(ChildVec3 *)buf->offset = *(ChildVec3 *)((struct ChildSpawnMsgView *)arg2)->offset; /* arg2, not a: s5 */
            break;
        }
        slot = 0xFFFF;
        {
            u16 idx = buf->parentSlot;
            if (idx != 0xFFFF) {
                if (gNpcSlotList[idx].unk00 != NULL) {
                    slot = allocateNpcSlot(NULL);
                    if (slot != 0xFFFF) {
                        popNpcSlotFromTail(slot, gNpcSlotList[idx].unk00);
                    }
                }
            }
        }
        buf->linkSlot = slot;
        return 1;
    }
    case 2:
        if (buf->linkSlot != 0xFFFF) {
            destroyNpcSlotChain(buf->linkSlot);
        }
        return 1;
    case 3:
        break;
    default:
        return 1;
    }
    {
        u16 pid = buf->linkSlot;
        if (pid != 0xFFFF) {
            pid = nextSlotNpcTypeIdInline(pid); /* the inline puts the entry address in v1, as in the target */
            if (pid == buf->parentSlot) {
                switch (buf->type) {
                case 0:
                    PARENT_MTX(par, pid);
                    mat34CrossRowsAndCopyPos(spC0, par, 1.0f);
                    mat3x4Multiply(spC0, buf->localMtx, spF0);
                    extractOrthonormalFrameFromStruct(buf->mtx, spF0);
                tail:
                    *(ChildVec3 *)buf->mtx[3] = *(ChildVec3 *)par[3];
                    return 1;
                case 1:
                    sp120 = buf->attachIndex;
                    computeNamedAttachPointTransform((void *)buf->attachModel, 0, 0, &sp120, buf, 0, 0);
                    if (buf->flags & 1) {
                        buf->mtx[0][0] = buf->mtx[0][0] + buf->mtx[1][0] * buf->offset[0];
                        buf->mtx[0][1] = buf->mtx[0][1] + buf->mtx[1][1] * buf->offset[1];
                        buf->mtx[0][2] = buf->mtx[0][2] + buf->mtx[1][2] * buf->offset[2];
                    }
                    PARENT_MTX(par, buf->parentSlot);
                    break;
                case 2:
                    PARENT_MTX(par, pid);
                    mat34CrossRowsAndCopyPos(spC0, par, 1.0f);
                    transformVec3ByMat34(spC0, buf->offset, buf->mtx[0]);
                    *(ChildVec3 *)buf->mtx[1] = *(ChildVec3 *)par[1];
                    *(ChildVec3 *)buf->mtx[2] = *(ChildVec3 *)par[2];
                    break;
                default:
                    return 1;
                }
                goto tail;
            }
        }
    }
    destroyNpcSlotByIndex(self->unk16);
    return 1;
}

/* Message passed to spawnChildNpcWithTransform. On message 1 the handler always reads unk0C and the low half of unk10;
 * it reads unk08 for type 2, and for type 1 when bit 0 of unk14 is set. */
struct InheritedSpawnMsg {
    s16 type;       /* 0x00 */
    s16 parentSlot; /* 0x02 */
    void *unk04;    /* 0x04 */
    f32 *unk08;     /* 0x08 position */
    u32 unk0C;      /* 0x0C */
    s32 unk10;      /* 0x10 */
    s16 unk14;      /* 0x14 */
};

s32 spawnChildNpcWithTransform(struct D_80130BB8_type *self, u16 arg1, void *arg2);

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

/* Original bug: the target never sets msg.unk0C or msg.unk10, but spawnChildNpcWithTransform copies both
 * (lw 0xC at 0x8003F28C, lhu 0x12 at 0x8003F298) on message 1 for every type. */
u16 spawnInheritedNpcVariantA(u16 arg0, f32 *arg1) {
    struct InheritedSpawnMsg msg;
    f32 dt;
    u16 ret;

    msg.parentSlot = arg0;
    msg.type = 2;
    msg.unk08 = arg1;
    msg.unk14 = 0;
    msg.unk04 = NULL;
    ret = spawnNpcOfTypeInline(spawnChildNpcWithTransform, &msg, 1, gNpcSlotList[(u16)arg0].unk00->unk19 + 1);
    if (ret != 0xFFFF) {
        dt = 0.033333335f;
        slotDispatcherIter(ret, 3, &dt);
    }
    return ret;
}

/* Original bug: the target never sets msg.unk0C or msg.unk10 (nor msg.unk08, presumably read only when
 * unk14 is set), but spawnChildNpcWithTransform copies both
 * (lw 0xC at 0x8003F28C, lhu 0x12 at 0x8003F298) on message 1 for every type. */
u16 spawnInheritedNpcVariantB(u16 arg0, void *arg1) {
    struct InheritedSpawnMsg msg;
    f32 dt;
    u16 ret;

    msg.parentSlot = arg0;
    msg.type = 0;
    msg.unk04 = arg1;
    msg.unk14 = 0;
    ret = spawnNpcOfTypeInline(spawnChildNpcWithTransform, &msg, 1, gNpcSlotList[(u16)arg0].unk00->unk19 + 1);
    if (ret != 0xFFFF) {
        dt = 0.033333335f;
        slotDispatcherIter(ret, 3, &dt);
    }
    return ret;
}

/* Original bug: the target ignores the result of computeNamedAttachPointTransform ($v0 is overwritten at 0x8003FA78).
 * On failure that function writes neither output, so the unset mtx and attach go into the spawn message, which
 * spawnChildNpcWithTransform copies (msg+0x4 matrix at 0x8003F240, lhu 0x12 at 0x8003F298). This version
 * keeps that behaviour. See docs/breadth_pass/reports/3F160.md. */
u16 spawnInheritedNpcVariantC(u16 arg0, char *arg1, f32 *arg2) {
    struct InheritedSpawnMsg msg;
    f32 mtx[12];
    s32 attach;
    f32 dt;
    struct D_80130BB8_type *parent;
    u16 ret;

    parent = gNpcSlotList[(u16)arg0].unk00;
    // original game bug, kept to match: the result is ignored. On failure mtx and attach stay unset and are
    // copied into the spawn message.
    computeNamedAttachPointTransform((void *)parent->unk0C, (u8 *)arg1, 0, &attach, mtx, 0, 0);
    msg.type = 1;
    msg.parentSlot = arg0;
    msg.unk0C = parent->unk0C;
    msg.unk04 = mtx;
    msg.unk10 = attach;
    if (arg2 != NULL) {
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

INCLUDE_ASM("asm/nonmatchings/main/npc_slots", fake_func_80040304);
