#include "common.h"

#include "main/02420.h"
#include "main/08120.h"
#include "main/08510.h"
#include "main/192E0.h"
#include "main/1D000.h"
#include "main/56F50.h"
#include "main/5A750.h"

// Interim BSS externs
extern struct hobObjectListItem hobObjectListItems[0x60];

// You could alternatively consider this the next open hobObjectList index
// In practice this always ends up tracking the number of loaded objects
extern u16 numHobObjectsLoaded;

/*
A hashmap, of sorts
object names have their characters sum'd and then %25'd.
The entires in this array are indices of entries in hobObjectListItems, representing the 
*/
extern u16 hobObjectHashMap[25];

struct UnkMeshExcludeEntry {
    struct meshdef1 *mesh;
    u32 unk4;
    u32 unk8;
};

f32 D_main_8009ECB0[] = {
    19.5f,
    32.0f,
    100.0f,
    200.0f,
};

extern u16 D_main_bss_80139494; // hobObjectListItems[0x5F].nextIndex
extern u16 D_main_bss_801394E2;
extern u16 D_main_bss_801394E4;
extern u8 D_main_801394F0[0x60];
extern u8 D_main_bss_80139550;
extern s32 D_main_bss_80139554;
extern u16 D_main_bss_8013A490;
extern u8 D_main_8013A498[];

INCLUDE_ASM("asm/nonmatchings/main/56F50", initNpcBookkeepingTables);

#if 0
// NON_MATCHING: score 2 - scheduling: li a0,24 lands before move v1,v0 (0xFFFF copy) ahead of the hash map loop
void initNpcBookkeepingTables(void) {
    u8 *p;
    s32 i;

    for (i = 0; i < 0x60; i++) {
        hobObjectListItems[i].nextIndex = i + 1;
    }
    D_main_bss_80139494 = 0xFFFF;
    i = 24;
    do {
        hobObjectHashMap[i] = 0xFFFF;
    } while (--i >= 0);
    for (i = 0; i < 0x80; i++) {
        D_main_8013A498[i] = i + 1;
    }
    D_main_bss_8013A490 = 0x7F;
    numHobObjectsLoaded = 0;
    D_main_bss_801394E4 = 0;
    D_main_bss_801394E2 = 0;
    D_main_bss_801394E8 = rs_malloc(0x4380, 0);
    i = 0x5F;
    p = &D_main_801394F0[i];
    for (; i >= 0; i--) {
        *p-- = i;
    }
    i = 0x60;
    D_main_bss_80139550 = i;
    D_main_bss_80139554 = 0;
}
#endif

INCLUDE_ASM("asm/nonmatchings/main/56F50", load_hmt_and_hob);

u8 isHobObjectLoaded(char *arg0) {
    u8 *name = (u8 *)arg0;
    u8 *p;
    u8 *e;
    s32 sum;
    s32 i;
    u16 idx;

    sum = 0;
    p = name;
    while (*p != 0) {
        sum += *p++;
    }
    idx = hobObjectHashMap[sum % 25];
    while (idx != 0xFFFF) {
        e = (u8 *)hobObjectListItems[idx].object_entry->object_name;
        i = 0;
        while (i < 16 && name[i] != 0 && name[i] == e[i]) {
            i++;
        }
        if (name[i] == e[i]) {
            break;
        }
        idx = hobObjectListItems[idx].nextIndex;
    }
    return idx != 0xFFFF;
}

INCLUDE_ASM("asm/nonmatchings/main/56F50", walkMeshdef0List);

#if 0
// NON_MATCHING: score 4 - inner meshdef1 loop: target schedules m+=92 before the *offs load and loads the 4 into t2 (same pattern as the LOD rebuild drafts)
struct D_main_bss_801394E8_type *walkMeshdef0List(u8 *name) {
    struct D_main_bss_801394E8_type *inst;
    struct meshdef0_prelude *p0;
    struct meshdef0_inner *n0;
    struct meshdef0 *src;
    struct meshdef1 *m;
    struct meshdef1 *prev;
    void *tmp;
    u32 *offs;
    u32 flags;
    u8 *p;
    u8 *e;
    s32 i;
    s32 idx;

    p = name;
    i = 0;
    while (*p != 0) {
        i += *p++;
    }
    idx = hobObjectHashMap[i % 25];
    while (idx != 0xFFFF) {
        e = (u8 *)hobObjectListItems[idx].object_entry->object_name;
        i = 0;
        while (i < 16 && name[i] != 0 && name[i] == e[i]) {
            i++;
        }
        if (name[i] == e[i]) {
            break;
        }
        idx = hobObjectListItems[idx].nextIndex;
    }
    if (idx != 0xFFFF) {
        p0 = hobObjectListItems[idx].object_entry->meshdef0_prelude_offset;
        offs = hobObjectListItems[idx].object_entry->meshdef1_prelude_offsets[0]->meshdef1_offsets_mostly;
        if ((hobObjectListItems[idx].object_entry->ashort & 1) && D_main_bss_80139550 != 0) {
            inst = &D_main_bss_801394E8[D_main_801394F0[--D_main_bss_80139550]];
            inst->unk08 = 4;
            D_main_bss_80139554++;
        } else {
            inst = rs_malloc(p0->meshdef0_count * 0x4C + 0xC + p0->meshdef1_count * 0x5C, 0);
            inst->unk08 = 0;
        }
        hobObjectListItems[idx].object_entry->bshort++;
        inst->object_entry = hobObjectListItems[idx].object_entry;
        inst->unk04 = NULL;
        inst->unk0A = 0;
        inst->unk0B = 0;
        n0 = inst->meshdef0;
        m = (struct meshdef1 *)&n0[p0->meshdef0_count];
        for (idx = 0; idx < p0->meshdef1_count; idx++) {
            m[idx].unk0C = 4;
            clearStructPair2C30(&m[idx]);
        }
        for (i = 0; i < p0->meshdef0_count; i++) {
            flags = p0->ents[i].flags;
            if (flags & 0x3F000000) {
                n0[i].next_meshdef0_pointer = (struct meshdef0 *)&n0[((flags >> 24) & 0x3F) - 1];
            } else {
                n0[i].next_meshdef0_pointer = NULL;
            }
            if (flags & 0xFC0000) {
                n0[i].prev_meshdef0_pointer = (struct meshdef0 *)&n0[((flags >> 18) & 0x3F) - 1];
            } else {
                n0[i].prev_meshdef0_pointer = NULL;
            }
            if (flags & 0x3F000) {
                n0[i].unknown_meshdef0_pointer0 = (struct meshdef0 *)&n0[((flags >> 12) & 0x3F) - 1];
            } else {
                n0[i].unknown_meshdef0_pointer0 = NULL;
            }
            if (flags & 0xFC0) {
                n0[i].unknown_meshdef0_pointer1 = (struct meshdef0 *)&n0[((flags >> 6) & 0x3F) - 1];
            } else {
                n0[i].unknown_meshdef0_pointer1 = NULL;
            }
            src = p0->ents[i].meshdef0_offset;
            *(u32 *)&n0[i].two_floats[0] = *(u32 *)&src->inner.two_floats[0];
            *(u32 *)&n0[i].two_floats[1] = *(u32 *)&src->inner.two_floats[1];
            zmemcpy((u8 *)n0[i].mtx, (u8 *)src->inner.mtx, 0x30);
            prev = NULL;
            if (*offs != 0) {
                n0[i].meshdef1_pointer = m;
            loop:
                tmp = NULL;
                if (offs[1] != 0) {
                    tmp = m + 1;
                }
                m->next_meshdef1_pointer = tmp;
                m->prev_meshdef1_pointer = prev;
                prev = m;
                m->unk08 = *offs++;
                m->unk0C = 4;
                m++;
                if (*offs != 0) {
                    goto loop;
                }
            } else {
                n0[i].meshdef1_pointer = NULL;
            }
            offs++;
        }
        return inst;
    }
    return NULL;
}
#endif

struct D_main_bss_801394E8_type *instantiateNamedMeshInstance(u8 *name) {
    struct D_main_bss_801394E8_type *inst;
    struct meshdef1 *src;
    struct meshdef1 *m;
    struct object_entry *oe;
    u8 *p;
    u8 *e;
    s32 sum;
    s32 i;
    u32 idx;

    sum = 0;
    p = name;
    while (*p != 0) {
        sum += *p++;
    }
    idx = hobObjectHashMap[sum % 25];
    while (idx != 0xFFFF) {
        e = (u8 *)hobObjectListItems[idx].object_entry->object_name;
        i = 0;
        while (i < 16 && name[i] != 0 && name[i] == e[i]) {
            i++;
        }
        if (name[i] == e[i]) {
            break;
        }
        idx = hobObjectListItems[idx].nextIndex;
    }
    if (idx != 0xFFFF) {
        src = (struct meshdef1 *)hobObjectListItems[idx].object_entry->meshdef1_prelude_offsets[0]->meshdef1_offsets_mostly[0];
        inst = rs_malloc(((u32 *)src)[-1] + 0x58, 0);
        m = inst->meshdef1;
        zmemcpy((u8 *)m, (u8 *)src, ((u32 *)src)[-1]);
        oe = hobObjectListItems[idx].object_entry;
        inst->unk08 = 0x1001;
        inst->unk04 = NULL;
        inst->unk0A = 0;
        inst->unk0B = 0;
        inst->meshdef0[0].unknown_meshdef0_pointer1 = NULL;
        inst->meshdef0[0].unknown_meshdef0_pointer0 = NULL;
        inst->meshdef0[0].next_meshdef0_pointer = NULL;
        inst->meshdef0[0].prev_meshdef0_pointer = NULL;
        inst->meshdef0[0].meshdef1_pointer = m;
        inst->meshdef0[0].two_floats[0] = 0.0f;
        inst->meshdef1[0].prev_meshdef1_pointer = NULL;
        inst->meshdef1[0].next_meshdef1_pointer = NULL;
        inst->object_entry = oe;
        inst->meshdef1[0].unk0C &= ~8;
        inst->meshdef1[0].facegroup_pointer = (u8 *)inst + ((u8 *)inst->meshdef1[0].facegroup_pointer - (u8 *)src + 0x58);
        inst->meshdef1[0].facegroup_pointer->face_offset = (u8 *)inst + ((u8 *)inst->meshdef1[0].facegroup_pointer->face_offset - (u8 *)src + 0x58);
        clearStructPair2C30(m);
        return inst;
    }
    return NULL;
}

void applyRgbaTintToMeshVertices(struct D_main_bss_801394E8_type *arg0, struct rgba *arg1) {
    s32 temp_a1;
    s32 temp_a2;
    s32 temp_t2;
    s32 temp_t3;
    struct face *var_t0;
    struct face *var_t5;
    struct facegroup *temp_v0;
    u32 temp_v1;
    s32 var_t4;
    struct rgba *temp_a0;
    struct rgba *temp_v1_2;

    temp_v0 = arg0->meshdef0[0].meshdef1_pointer->facegroup_pointer;
    var_t0 = temp_v0->face_offset;
    var_t5 = arg0->object_entry->meshdef0->inner.meshdef1_pointer->facegroup_pointer->face_offset;
    temp_t3 = (arg1->r << 8) / 255;
    temp_t2 = (arg1->g << 8) / 255;
    temp_a2 = (arg1->b << 8) / 255;
    temp_a1 = (arg1->a << 8) / 255;
    for (var_t4 = temp_v0->face_count; var_t4 > 0; var_t4--) {
        temp_v1 = (var_t0->stuffed_data & 0x3F000) >> 0xA;
        temp_a0   = (u32) var_t5 + temp_v1;
        temp_v1_2 = (u32) var_t0 + temp_v1;
        temp_v1_2[0].r = (temp_a0[0].r * temp_t3) >> 8;
        temp_v1_2[0].g = (temp_a0[0].g * temp_t2) >> 8;
        temp_v1_2[0].b = (temp_a0[0].b * temp_a2) >> 8;
        temp_v1_2[0].a = (temp_a0[0].a * temp_a1) >> 8;
        if (var_t0->flags & 0x10) {
            temp_v1_2[1].r = (temp_a0[1].r * temp_t3) >> 8;
            temp_v1_2[1].g = (temp_a0[1].g * temp_t2) >> 8;
            temp_v1_2[1].b = (temp_a0[1].b * temp_a2) >> 8;
            temp_v1_2[1].a = (temp_a0[1].a * temp_a1) >> 8;
            temp_v1_2[2].r = (temp_a0[2].r * temp_t3) >> 8;
            temp_v1_2[2].g = (temp_a0[2].g * temp_t2) >> 8;
            temp_v1_2[2].b = (temp_a0[2].b * temp_a2) >> 8;
            temp_v1_2[2].a = (temp_a0[2].a * temp_a1) >> 8;
            if (var_t0->flags & 8) {
                temp_v1_2[3].r = (temp_a0[0].r * temp_t3) >> 8;
                temp_v1_2[3].g = (temp_a0[0].g * temp_t2) >> 8;
                temp_v1_2[3].b = (temp_a0[0].b * temp_a2) >> 8;
                temp_v1_2[3].a = (temp_a0[0].a * temp_a1) >> 8;
            }
        }
        temp_v1 = (var_t0->stuffed_data & 0x3F000000) >> 0x16;
        var_t0 = (u32) var_t0 + temp_v1;
        var_t5 = (u32) var_t5 + temp_v1;
    }
}


static inline void releaseFlaggedObjectMeshes(struct object_entry *e) {
    struct meshdef1_prelude *prelude;
    struct meshdef1 **offs;
    struct meshdef1 *m;
    s32 lod;
    s32 n;

    for (lod = 0; lod < 4; lod++) {
        prelude = e->meshdef1_prelude_offsets[lod];
        if (prelude == NULL) {
            break;
        }
        offs = (struct meshdef1 **)prelude->meshdef1_offsets_mostly;
        for (n = prelude->meshdef0_count; n > 0; n--) {
            while ((m = *offs) != NULL) {
                if (m->unk0C & 0x10) {
                    enqueueMeshForDeferredRelease(m);
                    m->unk0C |= 8;
                }
                offs++;
            }
            offs++;
        }
    }
}

void releaseMeshAsset(struct D_main_bss_801394E8_type *arg0) {
    struct object_entry *e = arg0->object_entry;

    if (!(arg0->unk08 & 0x1000)) {
        if (--e->bshort == 0) {
            releaseFlaggedObjectMeshes(e);
        }
    }
    if (arg0->unk0B != 0) {
        D_main_8013A498[++D_main_bss_8013A490] = arg0->unk0B;
    }
    if (arg0->unk08 & 0x80) {
        D_main_bss_801394E2--;
    }
    if (arg0->unk08 & 0x100) {
        D_main_bss_801394E4--;
    }
    if (arg0->unk08 & 4) {
        D_main_801394F0[D_main_bss_80139550++] = ((u32)arg0 - (u32)D_main_bss_801394E8) / sizeof(struct D_main_bss_801394E8_type);
        D_main_bss_80139554--;
        return;
    }
    if ((*(u32 *)&arg0->unk08 & 0x10010000) != 0x10000) {
        rs_free(arg0);
    }
}

void releaseFlaggedMeshInstanceMeshes(struct D_main_bss_801394E8_type *arg0) {
    s32 i;
    u32 idx;

    if (arg0 == NULL) {
        for (i = 0; i < 25; i++) {
            for (idx = hobObjectHashMap[i]; idx != 0xFFFF; idx = hobObjectListItems[idx].nextIndex) {
                if (!(hobObjectListItems[idx].object_entry->ashort & 2)) {
                    releaseFlaggedObjectMeshes(hobObjectListItems[idx].object_entry);
                }
            }
        }
    } else {
        releaseFlaggedObjectMeshes(arg0->object_entry);
    }
}

struct object_entry *getHobObjectByName(u8 *name) {
    u8 *p;
    u8 *e;
    s32 sum;
    s32 i;
    u32 idx;

    sum = 0;
    p = name;
    while (*p != 0) {
        sum += *p++;
    }
    idx = hobObjectHashMap[sum % 25];
    while (idx != 0xFFFF) {
        e = (u8 *)hobObjectListItems[idx].object_entry->object_name;
        i = 0;
        while (i < 16 && name[i] != 0 && name[i] == e[i]) {
            i++;
        }
        if (name[i] == e[i]) {
            break;
        }
        idx = hobObjectListItems[idx].nextIndex;
    }
    if (idx != 0xFFFF && (hobObjectListItems[idx].object_entry->ashort & 1)) {
        return hobObjectListItems[idx].object_entry;
    }
    return NULL;
}

struct UnkRenderCtx {
    struct meshdef0_inner *head; /* 0x00 */
    u8 pad04[0x24];
    f32 unk28;                   /* 0x28 */
};

extern u32 D_main_bss_8013889C;
u8 transformVec3ToNpcLocalWithScale(void *, s32, void *, f32, f32 *);

static inline void rebuildMeshInstanceNodesInline(struct D_main_bss_801394E8_type *arg0, s32 arg1) {
    void *tmp;
    u32 *offs;
    struct meshdef1 *m;
    struct meshdef1 *prev;
    struct meshdef0_inner *n;
    s32 i;
    s32 count;

    tmp = arg0->object_entry->meshdef1_prelude_offsets[arg1];
    if (tmp == NULL) {
        return;
    }
    if (arg0->object_entry->meshdef0_prelude_offset->meshdef1_count < ((struct meshdef1_prelude *)tmp)->meshdef1_count) {
        return;
    }
    offs = ((struct meshdef1_prelude *)tmp)->meshdef1_offsets_mostly;
    count = arg0->object_entry->meshdef0_prelude_offset->meshdef0_count;
    m = (struct meshdef1 *)&arg0->meshdef0[count];
    n = arg0->meshdef0;
    for (i = 0; i < count; i++, n++, offs++) {
        prev = NULL;
        if (*offs != 0) {
            n->meshdef1_pointer = m;
        loop:
            tmp = NULL;
            if (offs[1] != 0) {
                tmp = m + 1;
            }
            m->next_meshdef1_pointer = tmp;
            m->prev_meshdef1_pointer = prev;
            prev = m;
            m->unk08 = *offs++;
            m++;
            if (*offs != 0) {
                goto loop;
            }
        } else {
            n->meshdef1_pointer = NULL;
        }
    }
    arg0->unk0A = arg1;
}

extern u8 D_main_bss_80130B39;

INCLUDE_ASM("asm/nonmatchings/main/56F50", addNpcToVisibilityBucket);

#if 0
// NON_MATCHING: score 28 - only the inlined LOD rebuild differs (same regalloc/scheduling issue as setMeshInstanceLodAndRebuildNodes)
s32 addNpcToVisibilityBucket(struct UnkRenderCtx *arg0, struct D_main_bss_801394E8_type *arg1, Mat4x3 arg2, f32 arg3) {
    struct object_entry *e;
    struct meshdef0_inner *head;
    f32 dist;
    f32 *lods;
    s32 lod;

    e = arg1->object_entry;
    lod = -1;
    if (arg1->unk0B != 0 && !(arg1->unk08 & 0x20)) {
        D_main_8013A498[++D_main_bss_8013A490] = arg1->unk0B;
        arg1->unk0B = 0;
    }
    if (D_main_bss_80130B39 == 0) {
        if (D_main_bss_8013889C & 1) {
            if (arg1->unk08 & 0x80) {
                goto check;
            }
            if (!(arg1->unk08 & 0x180)) {
                if (D_main_bss_801394E2 < D_main_bss_801394E4) {
                    arg1->unk08 |= 0x80;
                    D_main_bss_801394E2++;
                } else {
                    arg1->unk08 |= 0x100;
                    D_main_bss_801394E4++;
                }
            }
            if (!transformVec3ToNpcLocalWithScale(arg0, 0, arg2, arg3, &dist)) {
                arg1->unk08 &= ~0x200;
                return 0;
            }
            lod = 0;
            arg1->unk08 |= 0x200;
        } else {
            if (arg1->unk08 & 0x100) {
                goto check;
            }
            if (!(arg1->unk08 & 0x180)) {
                if (D_main_bss_801394E2 < D_main_bss_801394E4) {
                    arg1->unk08 |= 0x80;
                    D_main_bss_801394E2++;
                } else {
                    arg1->unk08 |= 0x100;
                    D_main_bss_801394E4++;
                }
            }
            if (!transformVec3ToNpcLocalWithScale(arg0, 0, arg2, arg3, &dist)) {
                arg1->unk08 &= ~0x200;
                return 0;
            }
            lod = 0;
            arg1->unk08 |= 0x200;
        }
    } else if (transformVec3ToNpcLocalWithScale(arg0, 0, arg2, arg3, &dist)) {
        arg1->unk08 |= 0x200;
    } else {
        arg1->unk08 &= ~0x200;
    }
check:
    if (!(arg1->unk08 & 0x200)) {
        return 0;
    }
    if (e->meshdef1_prelude_offsets[1] != NULL && lod == 0) {
        lods = (f32 *)arg1->unk04;
        if (lods == NULL) {
            lods = D_main_8009ECB0;
        }
        for (; lod < 4; lod++) {
            if (e->meshdef1_prelude_offsets[lod + 1] == NULL || dist < lods[lod]) {
                break;
            }
        }
        if (lod != arg1->unk0A) {
            rebuildMeshInstanceNodesInline(arg1, lod);
        }
    }
    if ((*(u32 *)&arg1->unk08 & 0x8FF00) == 0x80000 && *(u32 *)&e->afloat_list[0] <= D_main_bss_8013889C) {
        *(u32 *)&e->afloat_list[0] = D_main_bss_8013889C + 1;
        e->ashort ^= 0x10;
        if (e->ashort & 0x10) {
            applyFlagsToMeshdef1List(e->meshdef0, 0x120, 0x100000);
        } else {
            applyFlagsToMeshdef1List(e->meshdef0, 0xA0, 0x100000);
        }
    }
    head = arg0->head;
    arg1->meshdef0[0].next_meshdef0_pointer = (struct meshdef0 *)head;
    if (head != NULL) {
        head->prev_meshdef0_pointer = (struct meshdef0 *)&arg1->meshdef0[0];
    }
    arg1->meshdef0[0].prev_meshdef0_pointer = NULL;
    arg0->head = &arg1->meshdef0[0];
    return 1;
}
#endif

INCLUDE_ASM("asm/nonmatchings/main/56F50", selectMeshLodAndSubmitForRender);

#if 0
// NON_MATCHING: score 36 - only the inlined LOD rebuild differs (same regalloc/scheduling issue as setMeshInstanceLodAndRebuildNodes)
s32 selectMeshLodAndSubmitForRender(struct UnkRenderCtx *arg0, struct D_main_bss_801394E8_type *arg1, Mat4x3 arg2, f32 arg3, f32 arg4) {
    struct object_entry *e;
    struct meshdef0_inner *head;
    f32 dist;
    f32 *lods;
    s32 lod;

    e = arg1->object_entry;
    if (arg1->unk0B != 0 && !(arg1->unk08 & 0x20)) {
        D_main_8013A498[++D_main_bss_8013A490] = arg1->unk0B;
        arg1->unk0B = 0;
    }
    if (transformVec3ToNpcLocalWithScale(arg0, 0, arg2, e->afloat_list[2] * (arg3 + arg4), &dist)) {
        if (e->meshdef1_prelude_offsets[1] != NULL) {
            lods = (f32 *)arg1->unk04;
            lod = 0;
            if (lods == NULL) {
                lods = D_main_8009ECB0;
            }
            for (; lod < 4; lod++) {
                if (e->meshdef1_prelude_offsets[lod + 1] == NULL || dist < lods[lod]) {
                    break;
                }
            }
            if (lod != arg1->unk0A) {
                rebuildMeshInstanceNodesInline(arg1, lod);
            }
        }
        if ((*(u32 *)&arg1->unk08 & 0x8FF00) == 0x80000 && *(u32 *)&e->afloat_list[0] <= D_main_bss_8013889C) {
            *(u32 *)&e->afloat_list[0] = D_main_bss_8013889C + 1;
            e->ashort ^= 0x10;
            if (e->ashort & 0x10) {
                applyFlagsToMeshdef1List(e->meshdef0, 0x120, 0x100000);
            } else {
                applyFlagsToMeshdef1List(e->meshdef0, 0xA0, 0x100000);
            }
        }
        dist = dist / arg0->unk28;
        if (dist > 1.0f) {
            dist = arg4;
        } else {
            dist = dist * arg4;
        }
        mat34CrossRowsAndCopyPos(arg1->meshdef0[0].mtx, arg2, arg3 + dist);
        head = arg0->head;
        arg1->meshdef0[0].next_meshdef0_pointer = (struct meshdef0 *)head;
        if (head != NULL) {
            head->prev_meshdef0_pointer = (struct meshdef0 *)&arg1->meshdef0[0];
        }
        arg1->meshdef0[0].prev_meshdef0_pointer = NULL;
        arg0->head = &arg1->meshdef0[0];
        return 1;
    }
    mat34CrossRowsAndCopyPos(arg1->meshdef0[0].mtx, arg2, arg3);
    return 0;
}
#endif

struct UnkHmtTexNode {
    u8 name[6];
    u8 meshIndex;
    u8 count;
};

s32 lookupHmtTextureByName(struct D_main_bss_801394E8_type *arg0, u8 *name, s32 idx, f32 *out, Mat4x3 arg4, s32 arg5) {
    Mat4x3 buf[2];
    struct UnkHmtTexNode *node;
    struct meshdef0_inner *m0;
    f32 *src;
    f32 *mtx;
    f32 *in;
    s32 i;

    node = (struct UnkHmtTexNode *)arg0->object_entry->unknown_offsets[2];
    while (node->name[0] != 0) {
        for (i = 0; i < 6; i++) {
            if (node->name[i] != name[i] || node->name[i] == 0) {
                break;
            }
        }
        if (node->name[i] == name[i] && node->name[i] == 0) {
            if (idx < node->count) {
                src = (f32 *)((u8 *)node + idx * 36 + 8);
            } else {
                src = (f32 *)((u8 *)node + (node->count - 1) * 36 + 8);
            }
            if (arg4 != NULL && arg5 != 0) {
                mtx = (f32 *)arg4;
            } else {
                m0 = &arg0->meshdef0[node->meshIndex];
                if (m0->unknown_meshdef0_pointer0 == NULL) {
                    if (arg4 != NULL) {
                        mtx = (f32 *)arg4;
                        zmemcpy((u8 *)mtx, (u8 *)m0->mtx, 0x30);
                    } else {
                        mtx = (f32 *)m0->mtx;
                    }
                } else {
                    in = (f32 *)m0->mtx;
                    m0 = (struct meshdef0_inner *)m0->unknown_meshdef0_pointer0;
                    do {
                        if (m0->unknown_meshdef0_pointer0 == NULL && arg4 != NULL) {
                            mtx = (f32 *)arg4;
                        } else {
                            i++;
                            mtx = (f32 *)buf[i & 1];
                        }
                        mat3x4Multiply(m0->mtx, in, mtx);
                        in = mtx;
                        m0 = (struct meshdef0_inner *)m0->unknown_meshdef0_pointer0;
                    } while (m0 != NULL);
                }
            }
            transformVec3ByMat34(mtx, src, out);
            rotateVec3ByMat3x3(mtx, src + 3, out + 3);
            normalize_vector(out + 3);
            rotateVec3ByMat3x3(mtx, src + 6, out + 6);
            normalize_vector(out + 6);
            return 1;
        }
        node = (struct UnkHmtTexNode *)((u8 *)node + node->count * 36 + 8);
    }
    return 0;
}

s32 computeNamedAttachPointTransform(struct D_main_bss_801394E8_type *arg0, u8 *name, s32 idx, s32 *arg3, f32 *out, Mat4x3 arg5, s32 arg6) {
    Mat4x3 buf[2];
    struct UnkHmtTexNode *node;
    struct meshdef0_inner *m0;
    f32 *src;
    f32 *mtx;
    f32 *in;
    s32 i;
    s32 count;

    node = (struct UnkHmtTexNode *)arg0->object_entry->unknown_offsets[2];
    count = 0;
    if (name == NULL) {
        for (count = *arg3; count > 0; count--) {
            node = (struct UnkHmtTexNode *)((u8 *)node + node->count * 36 + 8);
        }
        goto found;
    }
    while (node->name[0] != 0) {
        for (i = 0; i < 6; i++) {
            if (node->name[i] != name[i] || node->name[i] == 0) {
                break;
            }
        }
        if (node->name[i] == name[i] && node->name[i] == 0) {
        found:
            if (idx < node->count) {
                src = (f32 *)((u8 *)node + idx * 36 + 8);
            } else {
                src = (f32 *)((u8 *)node + (node->count - 1) * 36 + 8);
            }
            if (arg5 != NULL && arg6 != 0) {
                mtx = (f32 *)arg5;
            } else {
                m0 = &arg0->meshdef0[node->meshIndex];
                if (m0->unknown_meshdef0_pointer0 == NULL) {
                    if (arg5 != NULL) {
                        mtx = (f32 *)arg5;
                        zmemcpy((u8 *)mtx, (u8 *)m0->mtx, 0x30);
                    } else {
                        mtx = (f32 *)m0->mtx;
                    }
                } else {
                    in = (f32 *)m0->mtx;
                    m0 = (struct meshdef0_inner *)m0->unknown_meshdef0_pointer0;
                    do {
                        if (m0->unknown_meshdef0_pointer0 == NULL && arg5 != NULL) {
                            mtx = (f32 *)arg5;
                        } else {
                            i++;
                            mtx = (f32 *)buf[i & 1];
                        }
                        mat3x4Multiply(m0->mtx, in, mtx);
                        in = mtx;
                        m0 = (struct meshdef0_inner *)m0->unknown_meshdef0_pointer0;
                    } while (m0 != NULL);
                }
            }
            transformVec3ByMat34(mtx, src, out);
            rotateVec3ByMat3x3(mtx, src + 3, out + 3);
            normalize_vector(out + 3);
            rotateVec3ByMat3x3(mtx, src + 6, out + 6);
            normalize_vector(out + 6);
            if (name != NULL) {
                *arg3 = count;
            }
            return 1;
        }
        count++;
        node = (struct UnkHmtTexNode *)((u8 *)node + node->count * 36 + 8);
    }
    return 0;
}

void meshdef1_offset_convert(struct meshdef1 *arg0, u32 arg1, u32 arg2, u32 arg3, u32 arg4) {
    u16 *materials = (u16 *)arg3;
    s32 i;
    struct facegroup *fg;
    struct face *f;
    u32 j;
    u32 off;

    while (arg0 != NULL) {
        off = arg2;
        for (i = 0; ((struct UnkMeshExcludeEntry *)arg4)[i].mesh != NULL; i++) {
            if (arg0 == ((struct UnkMeshExcludeEntry *)arg4)[i].mesh) {
                off = arg1;
                break;
            }
        }
        ((u32 *)arg0)[-1] -= (u32)arg0 - arg1;
        arg0->unk0C |= 0x100008;
        if (arg0->next_meshdef1_pointer != NULL) {
            arg0->next_meshdef1_pointer = (u32)arg0->next_meshdef1_pointer + arg1;
        }
        if (arg0->prev_meshdef1_pointer != NULL) {
            arg0->prev_meshdef1_pointer = (u32)arg0->prev_meshdef1_pointer + arg1;
        }
        if (arg0->facegroup_pointer != NULL) {
            arg0->facegroup_pointer = (u32)arg0->facegroup_pointer + off;
            for (fg = arg0->facegroup_pointer; fg != NULL; fg = fg->next_facegroup) {
                if (fg->next_facegroup != NULL) {
                    fg->next_facegroup = (u32)fg->next_facegroup + off;
                }
                if (fg->prev_facegroup != NULL) {
                    fg->prev_facegroup = (u32)fg->prev_facegroup + off;
                }
                if (fg->face_offset != NULL && materials != NULL) {
                    fg->face_offset = (u32)fg->face_offset + off;
                    f = fg->face_offset;
                    for (j = 0; j < fg->face_count; j++) {
                        f->unk08.as_word = materials[f->unk08.as_pair.material_index] << 16;
                        f = (u32)f + ((f->stuffed_data & 0x3F000000) >> 0x16);
                    }
                }
            }
        }
        if (arg0->vertex_pointers[0] != NULL) {
            arg0->vertex_pointers[0] = (u32)arg0->vertex_pointers[0] + off;
        }
        if (arg0->vertex_pointers[1] != NULL) {
            arg0->vertex_pointers[1] = (u32)arg0->vertex_pointers[1] + off;
        }
        arg0 = arg0->next_meshdef1_pointer;
    }
}

void meshdef0_offset_convert(struct meshdef0 *arg0, u32 arg1, u32 arg2, u32 arg3, u32 arg4) {
    if (arg0 != NULL) {
        do {
            if (arg0->inner.next_meshdef0_pointer != 0) {
                arg0->inner.next_meshdef0_pointer = (u32)arg0->inner.next_meshdef0_pointer + arg1;
            }
            if (arg0->inner.prev_meshdef0_pointer != 0) {
                arg0->inner.prev_meshdef0_pointer = (u32)arg0->inner.prev_meshdef0_pointer + arg1;
            }
            if (arg0->inner.unknown_meshdef0_pointer0 != 0) {
                arg0->inner.unknown_meshdef0_pointer0 = (u32)arg0->inner.unknown_meshdef0_pointer0 + arg1;
            }
            if (arg0->inner.unknown_meshdef0_pointer1 != 0) {
                arg0->inner.unknown_meshdef0_pointer1 = (u32)arg0->inner.unknown_meshdef0_pointer1 + arg1;
            }
            if (arg0->inner.meshdef1_pointer != 0) {
                arg0->inner.meshdef1_pointer = (u32)arg0->inner.meshdef1_pointer + arg1;
                meshdef1_offset_convert(arg0->inner.meshdef1_pointer, arg1, arg2, arg3, arg4);
            }
            if (arg0->inner.unknown_meshdef0_pointer1 != 0) {
                meshdef0_offset_convert(arg0->inner.unknown_meshdef0_pointer1, arg1, arg2, arg3, arg4);
            }
            clearVec4QuadStruct(arg0->inner.mtx);
            if (arg0->flags & 1) {
                addVec3At0x24(arg0->inner.mtx, -arg0->somevector0[0], -arg0->somevector0[1], -arg0->somevector0[2]);
            }
            if (arg0->flags & 2) {
                applyScaleToMat3x4(arg0->inner.mtx, arg0->somevector1[0], arg0->somevector1[1], arg0->somevector1[2]);
            }
            if (arg0->flags & 4) {
                composeQuatToMat3x4(arg0->inner.mtx, arg0->somequat0);
            }
            if ((arg0->flags & 9) == 9) {
                addVec3At0x24(arg0->inner.mtx, arg0->somevector2[0] + arg0->somevector0[0], arg0->somevector2[1] + arg0->somevector0[1], arg0->somevector2[2] + arg0->somevector0[2]);
            } else if ((arg0->flags & 9) == 8) {
                addVec3At0x24(arg0->inner.mtx, arg0->somevector2[0], arg0->somevector2[1], arg0->somevector2[2]);
            } else if ((arg0->flags & 9) & 1) {
                addVec3At0x24(arg0->inner.mtx, arg0->somevector0[0], arg0->somevector0[1], arg0->somevector0[2]);
            }
            arg0 = arg0->inner.next_meshdef0_pointer;
        } while (arg0 != NULL);
    }
}

#if 0
// https://decomp.me/scratch/cBIpL
// For some reason there's some extraneous temp juggling occuring in the target assembly, no idea why could be triggering it

#define clamp(x,y,floattmp,u8tmp) do { \
    floattmp = x * y;                  \
    if (floattmp < 0.0f ) {            \
        u8tmp = 0;                     \
    } else if (floattmp >= 256.0f) {   \
        u8tmp = 0xFF;                  \
    } else {                           \
        u8tmp = floattmp;              \
    }                                  \
    x = u8tmp;                         \
} while(0)

void applyMeshdef1AnimColors(struct meshdef1 *arg0, Vec3f arg1) {
    u32 var_t2;
    f32 temp;
    u8 why;
    struct rgba *temp_a2;
    struct face *var_t0;
    struct facegroup *var_t1;

    while (arg0 != NULL) {
        var_t1 = arg0->facegroup_pointer;
        while (var_t1 != NULL) {
            var_t0 = var_t1->face_offset;
            if (var_t0 != NULL) {
                for (var_t2 = 0; var_t2 < var_t1->face_count; var_t2++) {
                    temp_a2 = (u32)var_t0 + (((u32) var_t0->stuffed_data >> 0xC) & 0x3F)*4;
                    if (var_t0->flags & 0x10) {
                        clamp(temp_a2[0].r, arg1[0], temp, why);
                        clamp(temp_a2[0].g, arg1[1], temp, why);
                        clamp(temp_a2[0].b, arg1[2], temp, why);
                        clamp(temp_a2[1].r, arg1[0], temp, why);
                        clamp(temp_a2[1].g, arg1[1], temp, why);
                        clamp(temp_a2[1].b, arg1[2], temp, why);
                        clamp(temp_a2[2].r, arg1[0], temp, why);
                        clamp(temp_a2[2].g, arg1[1], temp, why);
                        clamp(temp_a2[2].b, arg1[2], temp, why);
                        if (var_t0->flags & 8) {
                            clamp(temp_a2[3].r, arg1[0], temp, why);
                            clamp(temp_a2[3].g, arg1[1], temp, why);
                            clamp(temp_a2[3].b, arg1[2], temp, why);
                        }
                    } else {
                        clamp(temp_a2[0].r, arg1[0], temp, why);
                        clamp(temp_a2[0].g, arg1[1], temp, why);
                        clamp(temp_a2[0].b, arg1[2], temp, why);
                    }
                    var_t0 = (u32)var_t0 + (((u32) var_t0->stuffed_data >> 0x16) & 0xFC);
                }
            }
            var_t1 = var_t1->next_facegroup;
        }
        arg0 = arg0->next_meshdef1_pointer;
    }
}

#undef clamp
#else
INCLUDE_ASM("asm/nonmatchings/main/56F50", applyMeshdef1AnimColors);
#endif

void freeAllHobFiles(void) {
    s32 i;
    s32 idx;
    struct hobObjectListItem *item;

    for (i = 0; i < 25; i++) {
        idx = hobObjectHashMap[i];
        while (idx != 0xFFFF) {
            item = &hobObjectListItems[idx];
            if (item->hob_file != NULL) {
                rs_free(item->hob_file);
            }
            hobObjectHashMap[i] = item->nextIndex;
            idx = hobObjectHashMap[i];
        }
    }
}

struct D_main_bss_801394E8_type *createMeshInstanceFromSource(struct object_entry *arg0, struct D_main_bss_801394E8_type *arg1) {
    struct D_main_bss_801394E8_type *var_s0;
    struct meshdef1 *temp_a0;

    var_s0 = arg1;
    if (var_s0 == NULL) {
        var_s0 = rs_malloc(sizeof(struct D_main_bss_801394E8_type), 0U);
    }
    var_s0->object_entry = arg0;
    temp_a0 = var_s0->meshdef1;
    arg0->bshort += 1;
    var_s0->unk04 = NULL;
    var_s0->unk08 = 1;
    var_s0->unk0A = 0;
    var_s0->unk0B = 0;
    var_s0->meshdef0[0].unknown_meshdef0_pointer1 = NULL;
    var_s0->meshdef0[0].unknown_meshdef0_pointer0 = NULL;
    var_s0->meshdef0[0].next_meshdef0_pointer = NULL;
    var_s0->meshdef0[0].prev_meshdef0_pointer = NULL;
    var_s0->meshdef0[0].meshdef1_pointer = temp_a0;
    var_s0->meshdef0[0].two_floats[0] = 0.0f;
    var_s0->meshdef1[0].prev_meshdef1_pointer = NULL;
    var_s0->meshdef1[0].next_meshdef1_pointer = NULL;
    var_s0->meshdef1[0].unk08 = arg0->meshdef1_prelude_offsets[0]->meshdef1_offsets_mostly[0];
    var_s0->meshdef1[0].unk0C = 4;
    clearStructPair2C30(temp_a0);
    return var_s0;
}

INCLUDE_ASM("asm/nonmatchings/main/56F50", setMeshInstanceLodAndRebuildNodes);

#if 0
// NON_MATCHING: score 28 - regalloc only (offs/count/i/n/prev registers rotated) plus m+=92 scheduled after the *offs load; goto inner loop is what hoists the &m->unk08 pointer
void setMeshInstanceLodAndRebuildNodes(struct D_main_bss_801394E8_type *arg0, s32 arg1) {
    void *tmp;
    u32 *offs;
    struct meshdef1 *m;
    struct meshdef1 *prev;
    struct meshdef0_inner *n;
    s32 i;
    s32 count;

    tmp = arg0->object_entry->meshdef1_prelude_offsets[arg1];
    if (tmp == NULL) {
        return;
    }
    if (arg0->object_entry->meshdef0_prelude_offset->meshdef1_count < ((struct meshdef1_prelude *)tmp)->meshdef1_count) {
        return;
    }
    offs = ((struct meshdef1_prelude *)tmp)->meshdef1_offsets_mostly;
    count = arg0->object_entry->meshdef0_prelude_offset->meshdef0_count;
    m = (struct meshdef1 *)&arg0->meshdef0[count];
    n = arg0->meshdef0;
    for (i = 0; i < count; i++, n++, offs++) {
        prev = NULL;
        if (*offs != 0) {
            n->meshdef1_pointer = m;
        loop:
            tmp = NULL;
            if (offs[1] != 0) {
                tmp = m + 1;
            }
            m->next_meshdef1_pointer = tmp;
            m->prev_meshdef1_pointer = prev;
            prev = m;
            m->unk08 = *offs++;
            m++;
            if (*offs != 0) {
                goto loop;
            }
        } else {
            n->meshdef1_pointer = NULL;
        }
    }
    arg0->unk0A = arg1;
}
#endif

u8 transformVec3ToNpcLocalWithScale(void *, s32, void *, f32, f32 *);

u8 checkAndReturnByteFlagAsU8(void *arg0, s32 arg1, void *arg2, f32 arg3) {
    f32 local[2];

    return transformVec3ToNpcLocalWithScale(arg0, 0, arg2, arg3, local);
}

struct UnkHmtMaterialName {
    u8 name[9];
    u8 index;
};

struct UnkHmtEntry {
    s32 unk0;
    s32 unk4;
};

struct UnkHmtEntryTable {
    u8 pad0[8];
    struct UnkHmtEntry entries[1];
};

struct UnkHmtMaterial {
    u8 data[76];
};

struct UnkHmtOwnerInner {
    u8 pad00[0x14];
    struct UnkHmtEntryTable *unk14;
    u8 pad18[0x10];
    struct UnkHmtMaterialName *unk28;
};

struct UnkHmtOwner {
    struct UnkHmtOwnerInner *unk0;
    u8 pad4[8];
    struct UnkHmtMaterial materials[1];
};

u8 *lookupHmtMaterialByName(struct UnkHmtOwner *arg0, u8 *arg1, s32 *arg2) {
    struct UnkHmtMaterialName *e = arg0->unk0->unk28;
    s32 i;

    if (e == NULL) {
        return NULL;
    }
    for (; e->name[0] != 0; e++) {
        for (i = 0; i < 9; i++) {
            if (e->name[i] != arg1[i]) {
                break;
            }
            if (e->name[i] == 0) {
                if (arg2 != NULL) {
                    *arg2 = arg0->unk0->unk14->entries[e->index].unk0;
                }
                return arg0->materials[e->index].data;
            }
        }
    }
    return NULL;
}

struct UnkFloatAt34 {
    u8 pad00[0x34];
    f32 unk34;
};

f32 getNpcContextFloatAt34(struct UnkFloatAt34 **arg0) {
    return (*arg0)->unk34;
}

struct UnkModelChildNode {
    void *unk0;
    u8 name[8];
};

struct UnkModelChildOwnerInner {
    u8 pad00[0x2C];
    struct UnkModelChildNode *unk2C;
};

struct UnkModelChildOwner {
    struct UnkModelChildOwnerInner *unk0;
};

struct UnkModelChildNode *findModelChildNodeByName(struct UnkModelChildOwner *arg0, u8 *arg1) {
    struct UnkModelChildNode *node = arg0->unk0->unk2C;
    u32 i;

    if (node == NULL) {
        return NULL;
    }
    while (node->unk0 != NULL) {
        for (i = 0; i < 7; i++) {
            if (node->name[i] != arg1[i]) {
                break;
            }
            if (node->name[i] == 0) {
                return node;
            }
        }
        node++;
    }
    return NULL;
}

struct UnkMeshTreeInner {
    u8 pad00[0x10];
    struct meshdef0 *unk10;
};

struct UnkMeshTree {
    struct UnkMeshTreeInner *unk0;
};

void applyFlagsToMeshTreeOrList(struct UnkMeshTree *arg0, struct meshdef1 *arg1, u32 arg2, u32 arg3) {
    if (arg0 != NULL) {
        applyFlagsToMeshdef1List(arg0->unk0->unk10, arg2, arg3);
    } else {
        walkListAndUpdateFlagsAt0xC(arg1, arg2, arg3);
    }
}

void setMaterialFlagByIdInMeshTree(struct meshdef1 *arg0, u16 arg1, u16 arg2) {
    s32 temp_a1;
    struct face *var_v1;
    struct facegroup *var_a3;
    s32 var_a0;

    var_a3 = arg0->facegroup_pointer;
    while (var_a3 != NULL) {
        var_v1 = var_a3->face_offset;
        for (var_a0 = var_a3->face_count; var_a0 > 0; var_a0--) {
            if ((arg1 == 0xFFFF) || (var_v1->unk08.as_pair.material_index == arg1)) {
                var_v1->unk08.as_word = var_v1->unk08.as_pair.unk0A | (arg2 << 0x10);
            }
            var_v1 = (u32) var_v1 + ((u32) (var_v1->stuffed_data & 0x3F000000) >> 0x16);
        }
        var_a3 = var_a3->next_facegroup;
    }
}

struct UnkSceneObjectMeshOwner {
    u8 unk00[0x10];
    struct meshdef0 *unk10;
};

void releaseSceneObjectMeshTree(struct UnkSceneObjectMeshOwner **arg0) {
    recursivelyReleaseMeshTree((*arg0)->unk10);
}

void recursivelyReleaseMeshTree(struct meshdef0 *arg0) {
    struct meshdef1 *temp_a0;
    struct meshdef1 *var_s0;

    if (arg0 != NULL) {
        do {
            temp_a0 = arg0->inner.meshdef1_pointer;
            if (temp_a0 != NULL) {
                var_s0 = temp_a0;
                do {
                    if (var_s0->unk0C & 0x10) {
                        enqueueMeshForDeferredRelease(var_s0);
                        var_s0->unk0C |= 8;
                    }
                    var_s0 = var_s0->next_meshdef1_pointer;
                } while (var_s0 != NULL);
            }
            if (arg0->inner.unknown_meshdef0_pointer1 != NULL) {
                recursivelyReleaseMeshTree(arg0->inner.unknown_meshdef0_pointer1);
            }
            arg0 = arg0->inner.next_meshdef0_pointer;
        } while (arg0 != NULL);
    }
}

void walkMeshdef0TreeApplyAnimColors(struct meshdef0 *arg0, u32 arg1) {
    if (arg0 != NULL) {
        do {
            if (arg0->inner.meshdef1_pointer != NULL) {
                applyMeshdef1AnimColors(arg0->inner.meshdef1_pointer, arg1);
            }
            if (arg0->inner.unknown_meshdef0_pointer1 != NULL) {
                walkMeshdef0TreeApplyAnimColors(arg0->inner.unknown_meshdef0_pointer1, arg1);
            }
            arg0 = arg0->inner.next_meshdef0_pointer;
        } while (arg0 != NULL);
    }
}

struct UnkNameTreeNode {
    u8 name[7];
    u8 count;
};

struct UnkNameTreeCursor {
    u8 name[6];
    u16 count;
    u8 *next;
};

struct UnkNameTreeOwnerInner {
    u8 pad00[0x30];
    struct UnkNameTreeNode *unk30;
};

struct UnkNameTreeOwner {
    struct UnkNameTreeOwnerInner *unk0;
};

u8 findNameTreeEntryIndexByName(struct UnkNameTreeOwner *arg0, u8 *arg1, s32 *arg2) {
    struct UnkNameTreeNode *node = arg0->unk0->unk30;
    s32 idx = 0;
    s32 i;

    while (node->name[0] != 0) {
        for (i = 0; i < 6; i++) {
            if (node->name[i] != arg1[i] || node->name[i] == 0) {
                break;
            }
        }
        if (node->name[i] == arg1[i] && node->name[i] == 0) {
            if (arg2 != NULL) {
                *arg2 = idx;
            }
            return node->count;
        }
        idx++;
        node = (struct UnkNameTreeNode *)((u8 *)node + node->count * 36 + 8);
    }
    return 0;
}

u8 *findNameTreeEntryNodeByName(struct UnkNameTreeOwner *arg0, u8 *arg1, s32 arg2) {
    struct UnkNameTreeNode *node = arg0->unk0->unk30;
    s32 i;

    while (node->name[0] != 0) {
        for (i = 0; i < 6; i++) {
            if (node->name[i] != arg1[i] || node->name[i] == 0) {
                break;
            }
        }
        if (node->name[i] == arg1[i] && node->name[i] == 0) {
            return (u8 *)node + arg2 * 36 + 8;
        }
        node = (struct UnkNameTreeNode *)((u8 *)node + node->count * 36 + 8);
    }
    return NULL;
}


s32 readFirstNameTreeEntry(struct UnkNameTreeOwner *arg0, struct UnkNameTreeCursor *arg1) {
    struct UnkNameTreeNode *node;

    arg1->next = NULL;
    arg1->name[0] = 0;
    arg1->count = 0;
    node = arg0->unk0->unk30;
    if (node == NULL) {
        return 0;
    }
    if (node->name[0] == 0) {
        return 0;
    }
    rs_strcpy(arg1->name, node->name);
    arg1->count = node->count;
    arg1->next = (u8 *)node + node->count * 36 + 8;
    return 1;
}

s32 readFirstNameTreeEntryFromNode(struct UnkNameTreeCursor *arg0) {
    struct UnkNameTreeNode *node = (struct UnkNameTreeNode *)arg0->next;

    if (node != NULL && node->name[0] != 0) {
        rs_strcpy(arg0->name, node->name);
        arg0->count = node->count;
        arg0->next = (u8 *)node + node->count * 36 + 8;
        return 1;
    }
    arg0->next = NULL;
    arg0->name[0] = 0;
    arg0->count = 0;
    return 0;
}

struct UnkCleanupMesh {
    u8 pad0[8];
    u16 unk8;
    u8 padA;
    u8 unkB;
};


void enqueueMeshTypeForCleanup(struct UnkCleanupMesh *arg0) {
    if (arg0->unkB != 0 && !(arg0->unk8 & 0x20)) {
        D_main_8013A498[++D_main_bss_8013A490] = arg0->unkB;
        arg0->unkB = 0;
    }
}

void walkListAndUpdateFlagsAt0xC(struct meshdef1 *arg0, u32 arg1, u32 arg2) {
    if (arg0 != NULL) {
        do {
            arg0->unk0C = (arg0->unk0C & ~arg2) | arg1;
            arg0 = arg0->next_meshdef1_pointer;
        } while (arg0 != NULL);
    }
}

void applyFlagsToMeshdef1List(struct meshdef0 *arg0, u32 arg1, u32 arg2) {
    struct meshdef1 *why;
    struct meshdef0 *doublewhy;
    struct meshdef1 *var_v1;

    doublewhy = arg0;
    while (doublewhy != NULL) {
        // It feels like this is meant to be an inlined version of `walkListAndUpdateFlagsAt0xC`, but I can't get that to match
        why = doublewhy->inner.meshdef1_pointer;
        if (why != NULL) {
            var_v1 = why;
            while (var_v1 != NULL) {
                var_v1->unk0C = ((var_v1->unk0C & ~arg2) | arg1);
                var_v1 = var_v1->next_meshdef1_pointer;
            }
        }
        if (doublewhy->inner.unknown_meshdef0_pointer1 != NULL) {
            applyFlagsToMeshdef1List(doublewhy->inner.unknown_meshdef0_pointer1, arg1, arg2);
        }
        doublewhy = doublewhy->inner.next_meshdef0_pointer;
    }
}

void processMeshdef1ForLod(struct meshdef1 *, s32, s32);

void processMeshTreeExcludingList(struct meshdef0 *arg0, struct UnkMeshExcludeEntry *arg1) {
    struct meshdef1 *var_s0;
    s32 i;

    if (arg0 != NULL) {
        do {
            if (arg0->inner.meshdef1_pointer != NULL) {
                var_s0 = arg0->inner.meshdef1_pointer;
                do {
                    for (i = 0; arg1[i].mesh != NULL; i++) {
                        if (var_s0 == arg1[i].mesh) {
                            break;
                        }
                    }
                    if (arg1[i].mesh == NULL) {
                        processMeshdef1ForLod(var_s0, 0, 0);
                    }
                    var_s0 = var_s0->next_meshdef1_pointer;
                } while (var_s0 != NULL);
            }
            if (arg0->inner.unknown_meshdef0_pointer1 != NULL) {
                processMeshTreeExcludingList(arg0->inner.unknown_meshdef0_pointer1, arg1);
            }
            arg0 = arg0->inner.next_meshdef0_pointer;
        } while (arg0 != NULL);
    }
}

INCLUDE_ASM("asm/nonmatchings/main/56F50", fake_func_80059B4C);
