#include "common.h"

#include "main/main_heap.h"
#include "main/string_utils.h"
#include "main/display_list_builder.h"
#include "main/192E0.h"
#include "main/math_vec_trig.h"
#include "main/mesh_objects.h"
#include "main/matrix_frame_math.h"
#include "main/image_downscale.h"
#include "textures.h"
#include "main/texture_loader.h"
#include "main/bss_80136FD0.h"
#include "main/asset_dma_manifest.h"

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

void initNpcBookkeepingTables(void) {
    s32 i;

    for (i = 0; i < 0x60; i++) {
        hobObjectListItems[i].nextIndex = i + 1;
    }
    D_main_bss_80139494 = 0xFFFF;
    for (i = 0; i < 25; i++) {
        hobObjectHashMap[i] = 0xFFFF;
    }
    for (i = 0; i < 0x80; i++) {
        D_main_8013A498[i] = i + 1;
    }
    D_main_bss_8013A490 = 0x7F;
    numHobObjectsLoaded = 0;
    D_main_bss_801394E4 = 0;
    D_main_bss_801394E2 = 0;
    D_main_bss_801394E8 = rs_malloc(0x4380, 0);
    for (i = 0; i < 0x60; i++) {
        D_main_801394F0[i] = i;
    }
    D_main_bss_80139550 = 0x60;
    D_main_bss_80139554 = 0;
}

struct HmtTextureSection {
    u16 count;                     /* 0x00 */
    u16 pad02;                     /* 0x02 */
    struct texture_entry ents[1];  /* 0x04 */
};

struct HmtFile {
    u16 material_count;                 /* 0x00 */
    u16 pad02;                          /* 0x02 */
    struct HmtTextureSection *textures; /* 0x04 an offset in the file */
    struct material_entry materials[1]; /* 0x08 */
};

struct HobFile {
    u16 object_count;                /* 0x00 */
    u16 pad02;                       /* 0x02 */
    u32 size;                        /* 0x04 */
    struct object_entry objects[1];  /* 0x08 */
};

int sprintf(char *, const char *, ...);
s32 get_manifest_entry_type(u32, u8 *);
s32 get_asset_size_extra(s32, char *);
void decrypt_ns_hmt(u8 *, s32, u32);
void processMeshTreeExcludingList(struct meshdef0 *arg0, struct UnkMeshExcludeEntry *arg1);
extern s32 D_main_bss_80137CFC;
extern OSId D_main_bss_80138920;
extern s16 D_main_bss_8013805C;
extern u32 D_main_bss_80130B68;

void load_hmt_and_hob(char *name, Vec3f animColors, s16 flags, u32 matFlags) {
    char path[0x50];
    struct HobFile *hob;
    struct HobFile *orig;
    char *slash;
    u16 *remap;
    s32 i;
    s32 variant;
    u8 *base;
    u8 *origBase;
    u8 copyMode;
    struct HmtTextureSection *tex;
    struct HmtFile *hmt;
    struct UnkMeshExcludeEntry *excl;
    struct meshdef1_prelude *pre1;
    struct meshdef0_prelude *pre0;
    struct meshdef0 *n0;
    struct meshdef1 *m1;
    void *handle;
    u32 size;
    s32 j;
    s32 k;
    s32 l;
    s32 lod;

    tex = NULL;
    variant = D_main_bss_8013805C;
    copyMode = flags & 1;
    sprintf(path, "%s_HMT", name);
    if (variant > 0) {
        for (i = 0, slash = path; path[i] != 0; i++) {
            if (path[i] == '/') {
                slash = &path[i + 1];
            }
        }
        *slash = variant + '0';
        if (get_manifest_entry_type(D_main_bss_80137CFC, (u8 *)path) != 1) {
            sprintf(path, "%s_HMT", name);
            variant = 0;
        }
    }
    size = get_asset_size_extra(D_main_bss_80137CFC, path);
    hmt = rs_malloc(size, 4);
    if (hmt == NULL) {
        hmt = rs_malloc(size, 0);
    }
    handle = (void *)findAssetAcrossSegments(D_main_bss_80138920, NULL, D_main_bss_80137CFC, path, 0);
    setupAssetDma(D_main_bss_80138920, NULL, handle, 0, size, hmt);
    teardownAssetDma(D_main_bss_80138920, handle);
    if (rs_strcmp((u8 *)name, (u8 *)"pl_crafts/koelsch") == 0) {
        decrypt_ns_hmt((u8 *)hmt, size, D_main_bss_80130B68);
        animColors = NULL;
    }
    if (hmt->textures != NULL) {
        tex = (struct HmtTextureSection *)((u8 *)hmt + (u32)hmt->textures);
        hmt->textures = tex;
        for (i = 0; i < tex->count; i++) {
            if (tex->ents[i].plte_offset != NULL) {
                tex->ents[i].plte_offset = (u8 *)tex->ents[i].plte_offset + (u32)hmt;
            }
            if (tex->ents[i].texture_name_offset != NULL) {
                tex->ents[i].texture_name_offset = tex->ents[i].texture_name_offset + (u32)hmt;
            }
            for (j = 0; j < 8; j++) {
                if (tex->ents[i].pixel_offsets[j] != NULL) {
                    tex->ents[i].pixel_offsets[j] = (u8 *)tex->ents[i].pixel_offsets[j] + (u32)hmt;
                }
            }
            if (flags & 2) {
                downscaleImageHalfResBoxFilter((struct HalfImg *)&tex->ents[i]);
                if (flags & 4) {
                    downscaleImageHalfResBoxFilter((struct HalfImg *)&tex->ents[i]);
                }
            }
        }
    }
    if (hmt->material_count != 0) {
        remap = rs_malloc(hmt->material_count * 2, 4);
        if (remap == NULL) {
            remap = rs_malloc(hmt->material_count * 2, 0);
        }
        for (i = 0; i < hmt->material_count; i++) {
            if (hmt->materials[i].material_type & 1) {
                remap[i] = registerHmtTextureInTable(&hmt->materials[i], &tex->ents[hmt->materials[i].texture_index], 0);
            } else {
                remap[i] = registerHmtTextureInTable(&hmt->materials[i], NULL, 0);
            }
        }
        rs_free(hmt);
        sprintf(path, "%s_HOB", name);
        if (variant > 0) {
            *slash = variant + '0';
        }
        size = get_asset_size_extra(D_main_bss_80137CFC, path);
        hob = rs_malloc(size, copyMode ? 4 : 16);
        if (hob == NULL) {
            hob = rs_malloc(size, 16);
        }
        base = origBase = (u8 *)hob;
        handle = (void *)findAssetAcrossSegments(D_main_bss_80138920, NULL, D_main_bss_80137CFC, path, 0);
        setupAssetDma(D_main_bss_80138920, NULL, handle, 0, size, hob);
        teardownAssetDma(D_main_bss_80138920, handle);
        if (copyMode) {
            orig = hob;
            hob = rs_malloc(orig->size + 4, 16);
            origBase = (u8 *)orig; // after the call: sched1 moves the copy back up into the load delay slot
            zmemcpy((u8 *)hob, (u8 *)orig, orig->size + 4);
            base = (u8 *)hob; // same, after zmemcpy
        }
        for (i = 0; i < hob->object_count; i++) {
            hob->objects[i].ashort = 1;
            hob->objects[i].bshort = 0;
            *(u32 *)&hob->objects[i].afloat_list[0] = D_main_bss_8013889C;
            hob->objects[i].offs.hdr.unknown_offsets[0] = hob->objects[i].offs.hdr.unknown_offsets[0] + (u32)base;
            excl = (struct UnkMeshExcludeEntry *)(hob->objects[i].offs.hdr.unknown_offsets[1] + (u32)base);
            hob->objects[i].offs.hdr.unknown_offsets[1] = (u32)excl;
            if (excl->mesh != NULL) {
                struct UnkMeshExcludeEntry *e = excl;
                do {
                    e->mesh = (struct meshdef1 *)((u8 *)e->mesh + (u32)base);
                    e++;
                } while (e->mesh != NULL);
            }
            hob->objects[i].offs.hdr.unknown_offsets[2] = hob->objects[i].offs.hdr.unknown_offsets[2] + (u32)base;
            hob->objects[i].header_end_offset = hob->objects[i].header_end_offset + (u32)base;
            if (hob->objects[i].meshdef0 != NULL) {
                hob->objects[i].meshdef0 = (struct meshdef0 *)((u8 *)hob->objects[i].meshdef0 + (u32)base);
            }
            if (hob->objects[i].meshdef0_prelude_offset != NULL) {
                pre0 = (struct meshdef0_prelude *)((u8 *)hob->objects[i].meshdef0_prelude_offset + (u32)base);
                hob->objects[i].meshdef0_prelude_offset = pre0;
                for (k = 0; k < pre0->meshdef0_count; k++) {
                    pre0->ents[k].meshdef0_offset = (struct meshdef0 *)((u8 *)pre0->ents[k].meshdef0_offset + (u32)base);
                }
                if (*(u32 *)pre0 != 0x10001) {
                    hob->objects[i].ashort &= ~1;
                }
            }
            for (lod = 0; lod < 4; lod++) {
                if (hob->objects[i].offs.hdr.meshdef1_prelude_offsets[lod] != NULL) {
                    pre1 = (struct meshdef1_prelude *)((u8 *)hob->objects[i].offs.hdr.meshdef1_prelude_offsets[lod] + (u32)base);
                    hob->objects[i].offs.hdr.meshdef1_prelude_offsets[lod] = pre1;
                    k = 0;
                    for (j = 0; j < pre1->meshdef0_count; j++, k++) {
                        while (pre1->meshdef1_offsets_mostly[k] != 0) {
                            pre1->meshdef1_offsets_mostly[k] = pre1->meshdef1_offsets_mostly[k] + (u32)base;
                            if (lod > 0) {
                                ((struct meshdef1 *)pre1->meshdef1_offsets_mostly[k])->next_meshdef1_pointer = NULL;
                                meshdef1_offset_convert((struct meshdef1 *)pre1->meshdef1_offsets_mostly[k], (u32)base, (u32)origBase, (u32)remap, (u32)excl);
                                if (animColors != NULL) {
                                    applyMeshdef1AnimColors((struct meshdef1 *)pre1->meshdef1_offsets_mostly[k], animColors);
                                }
                                if (matFlags != 0) {
                                    walkListAndUpdateFlagsAt0xC((struct meshdef1 *)pre1->meshdef1_offsets_mostly[k], matFlags, 0);
                                }
                            }
                            k++;
                        }
                    }
                }
            }
            meshdef0_offset_convert(hob->objects[i].meshdef0, (u32)base, (u32)origBase, (u32)remap, (u32)excl);
            if (matFlags != 0) {
                applyFlagsToMeshdef1List(hob->objects[i].meshdef0, matFlags, 0);
            }
            if (animColors != NULL) {
                walkMeshdef0TreeApplyAnimColors(hob->objects[i].meshdef0, animColors);
            }
            if (hob->objects[i].offs.hdr.meshdef1_prelude_offsets[1] != NULL) {
                applyFlagsToMeshdef1List(hob->objects[i].meshdef0, 0x10000, 0);
            }
            if (copyMode) {
                n0 = hob->objects[i].meshdef0;
                if (n0 != NULL) {
                    do {
                        if (n0->inner.meshdef1_pointer != NULL) {
                            m1 = n0->inner.meshdef1_pointer;
                            do {
                                for (l = 0; excl[l].mesh != NULL; l++) {
                                    if (m1 == excl[l].mesh) {
                                        break;
                                    }
                                }
                                if (excl[l].mesh == NULL) {
                                    processMeshdef1ForLod(m1, 0, 0);
                                }
                                m1 = m1->next_meshdef1_pointer;
                            } while (m1 != NULL);
                        }
                        if (n0->inner.unknown_meshdef0_pointer1 != NULL) {
                            processMeshTreeExcludingList(n0->inner.unknown_meshdef0_pointer1, excl);
                        }
                        n0 = n0->inner.next_meshdef0_pointer;
                    } while (n0 != NULL);
                }
                for (lod = 1; lod < 4; lod++) {
                    if (hob->objects[i].offs.hdr.meshdef1_prelude_offsets[lod] != NULL) {
                        pre1 = hob->objects[i].offs.hdr.meshdef1_prelude_offsets[lod];
                        k = 0;
                        for (j = 0; j < pre1->meshdef0_count; j++, k++) {
                            while (pre1->meshdef1_offsets_mostly[k] != 0) {
                                processMeshdef1ForLod((struct meshdef1 *)pre1->meshdef1_offsets_mostly[k], 0, 0);
                                k++;
                            }
                        }
                    }
                }
                hob->objects[i].bshort = 1;
                hob->objects[i].ashort |= 2;
            }
            j = 0;
            for (k = 0; k < 16; k++) {
                if ((u8)hob->objects[i].object_name[k] == 0) {
                    break;
                }
                j += (u8)hob->objects[i].object_name[k];
            }
            j %= 25;
            k = numHobObjectsLoaded;
            numHobObjectsLoaded = hobObjectListItems[k].nextIndex;
            hobObjectListItems[k].nextIndex = hobObjectHashMap[j];
            hobObjectHashMap[j] = k;
            hobObjectListItems[k].object_entry = &hob->objects[i];
            if (i == 0) {
                hobObjectListItems[k].hob_file = (void *)hob;
            } else {
                hobObjectListItems[k].hob_file = NULL;
            }
        }
        if (copyMode) {
            rs_free(orig);
        }
        rs_free(remap);
    }
}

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
    s32 four;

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
        offs = hobObjectListItems[idx].object_entry->offs.hdr.meshdef1_prelude_offsets[0]->meshdef1_offsets_mostly;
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
        four = 4; // needed to match: a call-crossing pseudo that gets no register, so reload rematerializes 4 in t2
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
                m->unk08 = *offs;
                m->unk0C = four;
                m++;
                offs++;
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
        src = (struct meshdef1 *)hobObjectListItems[idx].object_entry->offs.hdr.meshdef1_prelude_offsets[0]->meshdef1_offsets_mostly[0];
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
        temp_a0 = (struct rgba *)((u32) var_t5 + temp_v1);
        temp_v1_2 = (struct rgba *)((u32) var_t0 + temp_v1);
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
        var_t0 = (struct face *)((u32) var_t0 + temp_v1);
        var_t5 = (struct face *)((u32) var_t5 + temp_v1);
    }
}


static inline void releaseFlaggedObjectMeshes(struct object_entry *e) {
    struct meshdef1_prelude *prelude;
    struct meshdef1 **offs;
    struct meshdef1 *m;
    s32 lod;
    s32 n;

    for (lod = 0; lod < 4; lod++) {
        prelude = e->offs.hdr.meshdef1_prelude_offsets[lod];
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


// TODO(revisit): matching trick accepted by the owner 2026-12-06 (ISSUES.md section 11).
// Matching trick, no legitimate form found yet: the four do { } while (0) nests below (10 levels) only weight
// register-allocation priorities: flow counts each reference with its loop depth, and global alloc ranks pseudos
// by floor_log2(refs) * refs / live length. The target order is tmp > count > m > offs > prev > giv(&m->unk08) >
// n > i (> the caller's lod). Each nest is sized so that all three users (setMesh..., addNpc..., selectMesh...)
// get that order; see the mesh_objects report. Tried 2026-12-06 without the nests: a plain nested for/do-while
// (score 21 in each caller: loop.c reduces &m->unk08 in the inner loop, and count loses v1), the goto inner
// loop with a for, a do/while or a while outer loop (23, 27, 32), m taken as n + count (32). Second look the same
// day: plain C gives count 7 weighted refs where the target order needs about 21, so a macro wrapper, count reuse,
// a `pre` local, index/pointer-walk loops and a separate next pointer all stay at 23-34 (permuter: only count++/--).
static inline void rebuildMeshInstanceNodesInline(struct D_main_bss_801394E8_type *arg0, s32 arg1) {
    void *tmp;
    u32 *offs;
    struct meshdef1 *m;
    struct meshdef1 *prev;
    struct meshdef0_inner *n;
    s32 i;
    s32 count;
    s32 more;

    tmp = arg0->object_entry->offs.lod_scan[arg1];
    if (tmp == NULL) {
        return;
    }
    if (arg0->object_entry->meshdef0_prelude_offset->meshdef1_count < ((struct meshdef1_prelude *)tmp)->meshdef1_count) {
        return;
    }
    offs = ((struct meshdef1_prelude *)tmp)->meshdef1_offsets_mostly;
    do { do { do {
        count = arg0->object_entry->meshdef0_prelude_offset->meshdef0_count;
    } while (0); } while (0); } while (0);
    i = 0; // between the two nests, so it stays after the count load as in the target
    do { do {
        m = (struct meshdef1 *)&arg0->meshdef0[count]; // a third level would rank selectMesh's arg1 above e
    } while (0); } while (0);
    n = arg0->meshdef0;
    if (count != 0) { // with a for loop, combine moves i = 0 down to the exit test, past the nests
        do {
            do { do {
                prev = NULL;
            } while (0); } while (0);
            if (*offs != 0) {
                n->meshdef1_pointer = m;
            loop: // a goto loop, so loop.c treats the outer loop as innermost and hoists &m->unk08
                tmp = NULL;
                if (offs[1] != 0) {
                    tmp = m + 1;
                }
                m->next_meshdef1_pointer = tmp;
                m->prev_meshdef1_pointer = prev;
                prev = m;
                m->unk08 = *offs;
                m++; // m++ before offs++ puts m += 92 ahead of the *offs load, as in the target
                offs++;
                if (*offs != 0) {
                    goto loop;
                }
            } else {
                n->meshdef1_pointer = NULL;
            }
            i++;
            n++;
            offs++;
            do { do { do {
                more = i < count; // weights count (and i) without touching the caller's lod
            } while (0); } while (0); } while (0);
        } while (more);
    }
    count = arg1;
    arg0->unk0A = count;
}

extern u8 D_main_bss_80130B39;

s32 addNpcToVisibilityBucket(struct UnkRenderCtx *arg0, struct D_main_bss_801394E8_type *arg1, Vec3f arg2, f32 arg3) {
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
    if (e->offs.hdr.meshdef1_prelude_offsets[1] != NULL && lod == 0) {
        lods = (f32 *)arg1->unk04;
        if (lods == NULL) {
            lods = D_main_8009ECB0;
        }
        // Original bug: at lod == 3 the target reads object_entry+0x28 (index 4, i.e. offs.hdr.unknown_offsets[0], which
        // load_hmt_and_hob always relocates, so it is non-null) and can select lod 4. See the 56F50 report.
        for (; lod < 4; lod++) {
            if (e->offs.lod_scan[lod + 1] == NULL || dist < lods[lod]) {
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
        if (e->offs.hdr.meshdef1_prelude_offsets[1] != NULL) {
            lods = (f32 *)arg1->unk04;
            lod = 0;
            if (lods == NULL) {
                lods = D_main_8009ECB0;
            }
            for (; lod < 4; lod++) { // same index-4 read as in addNpcToVisibilityBucket
                if (e->offs.lod_scan[lod + 1] == NULL || dist < lods[lod]) {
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

    node = (struct UnkHmtTexNode *)arg0->object_entry->offs.hdr.unknown_offsets[2];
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
                        mat3x4Multiply(m0->mtx, (f32 (*)[3])in, (f32 (*)[3])mtx);
                        in = mtx;
                        m0 = (struct meshdef0_inner *)m0->unknown_meshdef0_pointer0;
                    } while (m0 != NULL);
                }
            }
            transformVec3ByMat34((f32 (*)[3])mtx, src, out);
            rotateVec3ByMat3x3((f32 (*)[3])mtx, src + 3, out + 3);
            normalize_vector(out + 3);
            rotateVec3ByMat3x3((f32 (*)[3])mtx, src + 6, out + 6);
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

    node = (struct UnkHmtTexNode *)arg0->object_entry->offs.hdr.unknown_offsets[2];
    count = 0;
    if (name == NULL) {
        for (count = *arg3; count > 0; count--) {
            node = (struct UnkHmtTexNode *)((u8 *)node + node->count * 36 + 8);
        }
        // Original game bug, kept to match: i is never set on this path (the target uses $s2 as the caller left
        // it). Only its parity is read below.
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
                        mat3x4Multiply(m0->mtx, (f32 (*)[3])in, (f32 (*)[3])mtx);
                        in = mtx;
                        m0 = (struct meshdef0_inner *)m0->unknown_meshdef0_pointer0;
                    } while (m0 != NULL);
                }
            }
            transformVec3ByMat34((f32 (*)[3])mtx, src, out);
            rotateVec3ByMat3x3((f32 (*)[3])mtx, src + 3, out + 3);
            normalize_vector(out + 3);
            rotateVec3ByMat3x3((f32 (*)[3])mtx, src + 6, out + 6);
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
            arg0->next_meshdef1_pointer = (struct meshdef1 *)((u32)arg0->next_meshdef1_pointer + arg1);
        }
        if (arg0->prev_meshdef1_pointer != NULL) {
            arg0->prev_meshdef1_pointer = (struct meshdef1 *)((u32)arg0->prev_meshdef1_pointer + arg1);
        }
        if (arg0->facegroup_pointer != NULL) {
            arg0->facegroup_pointer = (struct facegroup *)((u32)arg0->facegroup_pointer + off);
            for (fg = arg0->facegroup_pointer; fg != NULL; fg = fg->next_facegroup) {
                if (fg->next_facegroup != NULL) {
                    fg->next_facegroup = (struct facegroup *)((u32)fg->next_facegroup + off);
                }
                if (fg->prev_facegroup != NULL) {
                    fg->prev_facegroup = (struct facegroup *)((u32)fg->prev_facegroup + off);
                }
                if (fg->face_offset != NULL && materials != NULL) {
                    fg->face_offset = (struct face *)((u32)fg->face_offset + off);
                    f = fg->face_offset;
                    for (j = 0; j < fg->face_count; j++) {
                        f->unk08.as_word = materials[f->unk08.as_pair.material_index] << 16;
                        f = (struct face *)((u32)f + ((f->stuffed_data & 0x3F000000) >> 0x16));
                    }
                }
            }
        }
        if (arg0->vertex_pointers[0] != NULL) {
            arg0->vertex_pointers[0] = (struct vertex *)((u32)arg0->vertex_pointers[0] + off);
        }
        if (arg0->vertex_pointers[1] != NULL) {
            arg0->vertex_pointers[1] = (struct vertex *)((u32)arg0->vertex_pointers[1] + off);
        }
        arg0 = arg0->next_meshdef1_pointer;
    }
}

void meshdef0_offset_convert(struct meshdef0 *arg0, u32 arg1, u32 arg2, u32 arg3, u32 arg4) {
    if (arg0 != NULL) {
        do {
            if (arg0->inner.next_meshdef0_pointer != 0) {
                arg0->inner.next_meshdef0_pointer = (struct meshdef0 *)((u32)arg0->inner.next_meshdef0_pointer + arg1);
            }
            if (arg0->inner.prev_meshdef0_pointer != 0) {
                arg0->inner.prev_meshdef0_pointer = (struct meshdef0 *)((u32)arg0->inner.prev_meshdef0_pointer + arg1);
            }
            if (arg0->inner.unknown_meshdef0_pointer0 != 0) {
                arg0->inner.unknown_meshdef0_pointer0 = (struct meshdef0 *)((u32)arg0->inner.unknown_meshdef0_pointer0 + arg1);
            }
            if (arg0->inner.unknown_meshdef0_pointer1 != 0) {
                arg0->inner.unknown_meshdef0_pointer1 = (struct meshdef0 *)((u32)arg0->inner.unknown_meshdef0_pointer1 + arg1);
            }
            if (arg0->inner.meshdef1_pointer != 0) {
                arg0->inner.meshdef1_pointer = (struct meshdef1 *)((u32)arg0->inner.meshdef1_pointer + arg1);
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

// The v0 -> t1/t0 copies come from testing the loaded field before assigning it to the loop variable.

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
        if (arg0->facegroup_pointer != NULL) {
            var_t1 = arg0->facegroup_pointer;
            do {
                if (var_t1->face_offset != NULL) {
                    var_t0 = var_t1->face_offset;
                    for (var_t2 = 0; var_t2 < var_t1->face_count; var_t2++) {
                        temp_a2 = (struct rgba *)((u32)var_t0 + (((u32) var_t0->stuffed_data >> 0xC) & 0x3F)*4);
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
                        var_t0 = (struct face *)((u32)var_t0 + (((u32) var_t0->stuffed_data >> 0x16) & 0xFC));
                    }
                }
                var_t1 = var_t1->next_facegroup;
            } while (var_t1 != NULL);
        }
        arg0 = arg0->next_meshdef1_pointer;
    }
}

#undef clamp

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
    var_s0->meshdef1[0].unk08 = arg0->offs.hdr.meshdef1_prelude_offsets[0]->meshdef1_offsets_mostly[0];
    var_s0->meshdef1[0].unk0C = 4;
    clearStructPair2C30(temp_a0);
    return var_s0;
}

void setMeshInstanceLodAndRebuildNodes(struct D_main_bss_801394E8_type *arg0, s32 arg1) {
    rebuildMeshInstanceNodesInline(arg0, arg1);
}


s32 checkAndReturnByteFlagAsU8(void *arg0, s32 arg1, void *arg2, f32 arg3) {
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

void *lookupHmtMaterialByName(struct UnkHmtOwner *arg0, u8 *arg1, s32 *arg2) {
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
            var_v1 = (struct face *)((u32) var_v1 + ((u32) (var_v1->stuffed_data & 0x3F000000) >> 0x16));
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

void walkMeshdef0TreeApplyAnimColors(struct meshdef0 *arg0, f32 *arg1) {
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

s32 findNameTreeEntryIndexByName(struct UnkNameTreeOwner *arg0, u8 *arg1, s32 *arg2) {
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


u8 readFirstNameTreeEntry(struct UnkNameTreeOwner *arg0, struct UnkNameTreeCursor *arg1) {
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

u8 readFirstNameTreeEntryFromNode(struct UnkNameTreeCursor *arg0) {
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
        // Possibly an inlined copy of `walkListAndUpdateFlagsAt0xC`; calling it as a static inline did not match.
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

INCLUDE_ASM("asm/nonmatchings/main/mesh_objects", fake_func_80059B4C);
