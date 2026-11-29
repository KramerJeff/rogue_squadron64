#include "common.h"

#include "main/544B0.h"
#include "main/02420.h"
#include "main/3F160.h"
#include "main/04080.h"
#include "main/55AF0.h"
#include "main/bss_80130BD0.h"
#include "textures.h"
#include "main/1D000.h"

struct OverlayFaceMesh {
    u8 pad00[0x8];
    u32 *faces;       /* 0x08 */
    s32 faceCount;    /* 0x0C */
};

struct OverlayMeshModel {
    u8 pad00[0x20];
    struct OverlayFaceMesh *mesh; /* 0x20 */
    s16 (*positions)[4];          /* 0x24 */
    s16 (*normals)[4];            /* 0x28 */
};

extern u16 D_main_bss_80137AB0[16];
extern u16 D_main_bss_80137AD0[16];
extern struct Struct3f D_main_bss_80137AF0[16];
extern struct Struct3f D_main_bss_80137BB0[16];

void rotateVec3ByMat3x3(f32 *, void *, void *);
void transformVec3ByMat34(f32 *, void *, void *);

void trackResourceListWithMappingTables(struct OverlayMeshModel *model, f32 *mtx, f32 *eye) {
    struct Struct3f v;
    s32 i;
    s32 n;
    u32 *face;
    u16 *normalIdx;
    u16 *positionIdx;
    u16 *uv;
    s32 k;
    u32 word;
    u32 idx;
    s16 *src;
    struct Struct3f *out;

    for (i = 0; i < 16; i++) {
        D_main_bss_80137AD0[i] = 0xFFFF;
        D_main_bss_80137AB0[i] = 0xFFFF;
    }
    n = model->mesh->faceCount;
    face = model->mesh->faces;
    for (; n > 0; n--) {
        word = face[1];
        k = 2;
        normalIdx = (u16 *)((u8 *)face + ((word & 0xFC0) >> 4));
        positionIdx = (u16 *)((u8 *)face + ((word >> 16) & 0xFC));
        uv = (u16 *)((u8 *)face + ((word & 0x3F) << 2));
        if (face[0] & 8) {
            k = 3;
        }
        for (; k >= 0; k--) {
            idx = *normalIdx++;
            out = &D_main_bss_80137AF0[idx & 0xF];
            if (D_main_bss_80137AB0[idx & 0xF] != idx) {
                D_main_bss_80137AB0[idx & 0xF] = idx;
                src = model->normals[idx];
                v.x = src[0];
                v.y = src[1];
                v.z = src[2];
                rotateVec3ByMat3x3(mtx, &v, out);
                normalize_vector((f32 *)out);
            }
            idx = *positionIdx++;
            out = &D_main_bss_80137BB0[idx & 0xF];
            if (D_main_bss_80137AD0[idx & 0xF] != idx) {
                D_main_bss_80137AD0[idx & 0xF] = idx;
                src = model->positions[idx];
                v.x = src[0] * 0.00390625f;
                v.y = src[1] * 0.00390625f;
                v.z = src[2] * 0.00390625f;
                transformVec3ByMat34(mtx, &v, out);
                out->x -= eye[0];
                out->y -= eye[1];
                out->z -= eye[2];
                normalize_vector((f32 *)out);
            }
            uv[0] = (u32)((1.0f - out->x) * 4.0f * 4096.0f);
            uv[1] = (u32)((1.0f - out->z) * 4.0f * 4096.0f);
            uv += 2;
        }
        face = (u32 *)((u8 *)face + ((face[1] >> 22) & 0xFC));
    }
}

INCLUDE_ASM("asm/nonmatchings/main/544B0", dispatchOverlaySetupByParentAssetName);

INCLUDE_ASM("asm/nonmatchings/main/544B0", updateAnimatedTextureStreaming);

void dispatchOverlaySetupByParentAssetName(s32, void *, u16);
void updateAnimatedTextureStreaming(u16 *, f32 *, f32);

extern char D_main_8009EBD0[];
extern u8 *D_main_bss_80138D1C;
extern u16 D_main_bss_80139594;

static inline f32 sqrtfAsm(f32 x) { f32 r; __asm__ volatile("sqrt.s %0,%1" : "=f"(r) : "f"(x)); return r; }

s32 attachedMeshOverlayNpcHandler(struct D_80130BB8_type *self, u16 message, void *arg2) {
    f32 eye[3];
    f32 len;
    u8 *vel;
    u8 *model;
    u16 *data;
    s32 i;

    data = (u16 *)self->unk04;
    switch (message) {
    case 1:
        *data = *(u16 *)arg2;
        model = (u8 *)getNpcContextByIndex(*data)->unk0C;
        if (model == NULL) {
            destroyNpcSlotByIndex(self->unk16);
            return 1;
        }
        dispatchOverlaySetupByParentAssetName((s32)model, data, *data);
        *(char **)(model + 4) = D_main_8009EBD0;
        popNpcSlotFromTail(D_main_bss_80139594, self);
        return 1;
    case 2:
        for (i = 0; i < 2; i++) {
            rs_free(((void **)((u8 *)data + 0x1C))[i]);
        }
        return 1;
    case 4:
        model = (u8 *)getNpcContextByIndex(*data)->unk0C;
        if (model != NULL) {
            vel = getNpcContextField8(*data);
            len = sqrtfAsm(*(f32 *)(vel + 0x24) * *(f32 *)(vel + 0x24) + *(f32 *)(vel + 0x28) * *(f32 *)(vel + 0x28) +
                           *(f32 *)(vel + 0x2C) * *(f32 *)(vel + 0x2C));
            eye[0] = *(f32 *)(D_main_bss_80138D1C + 0x4C);
            eye[1] = *(f32 *)(D_main_bss_80138D1C + 0x50);
            eye[2] = *(f32 *)(D_main_bss_80138D1C + 0x54);
            updateAnimatedTextureStreaming(data, eye, len);
        }
        return 1;
    }
    return 1;
}

extern u16 D_main_bss_80137C70;
u16 registerHmtTextureInTable(struct material_entry *, struct texture_entry *, u8);

u16 load_full_header_image(char *name) {
    struct material_entry mat;
    u32 size;
    struct full_image_header *image;
    s32 handle;

    size = get_asset_size_extra(D_main_bss_80137CFC, name);
    image = rs_malloc(size, 0);
    handle = findAssetAcrossSegments(D_main_bss_80138920, 0, D_main_bss_80137CFC, name, 0);
    setupAssetDma(D_main_bss_80138920, 0, (void *)handle, 0, size, image);
    teardownAssetDma(D_main_bss_80138920, (void *)handle);
    full_header_image_offset_convert(&image->ent, (u32)&image->ent);
    mat.material_type = 1;
    mat.zero = 0;
    mat.alwaysa = 1;
    mat.misc_float = 0.2f;
    mat.one = 1.0f;
    image->ent.flags_type |= 0x300;
    D_main_bss_80137C70 = registerHmtTextureInTable(&mat, &image->ent, 1);
    rs_free(image);
    return D_main_bss_80137C70;
}

void *allocAndSetupModelInstance(s32 arg0) {
    void *inst = rs_malloc(0x34, 0);

    if (inst != NULL) {
        dispatchOverlaySetupByParentAssetName(arg0, inst, 0xFFFF);
    }
    return inst;
}

struct ListSpacingEntry {
    u8 unk00[0x4];
    s16 unk04;
    u8 unk06[0x2];
};

s32 rand(void);

void randomizeListEntrySpacing(struct ListSpacingEntry *entries, struct ListSpacingEntry *src, u16 range) {
    u16 value = src->unk04;
    s32 modulus = range; /* matching: copy order sets the order of the register saves */
    struct ListSpacingEntry *p = src;
    struct ListSpacingEntry *dst = entries;

    do {
        p++;
        dst->unk04 = value - (s16)rand() % modulus;
        value = p->unk04;
        dst++;
    } while (p->unk04 - src->unk04 < 0x10);
}

struct UnkListEntryOwner {
    u8 unk00[0x1C];
    void *unk1C[2];
};

void rs_free(void *);

void freeListEntryPointers(struct UnkListEntryOwner *arg0) {
    s32 i;

    for (i = 0; i < 2; i++) {
        rs_free(arg0->unk1C[i]);
    }
}

INCLUDE_ASM("asm/nonmatchings/main/544B0", fake_func_80054648);
