#include "common.h"
#include "game_settings.h"
#include "PR/ultratypes.h"
#include "common_types.h"
#include "main/math_vec_trig.h"
#include "main/npc_slots.h"
#include "textures.h"
#include "main/random_effect_npcs.h"
#include "main/bss_80139020.h"
#include "main/random_numbers.h"
#include "main/explosion_effects.h"
#include "main/craft_npc_spawning.h"
#include "main/npc_spawn_groups.h"
#include "main/mesh_objects.h"
#include "main/heavy_mech_effects.h"
#include "mission_overlay/npc_actor_helpers.h"
#include "main/debris_npcs.h"
#include "main/texture_loader.h"
#include "main/animation_phase_pools.h"
#include "main/terrain_sampling.h"
#include "main/grid_cell_mesh.h"
#include "main/main_heap.h"
#include "main/display_list_builder.h"
#include "main/streamed_voices_3d_audio.h"
#include "dat.h"
#include "main/matrix_frame_math.h"
#include "mission_overlay/object_context_pool.h"
#include "main/dat_file_loading.h"
#include "main/dat_npc_setup.h"
#include "mission_overlay/slot_action_dispatch.h"
#include "npc_common.h"

struct UnkColor4 {
    u8 r, g, b, a;
};

struct UnkWaterSprayTemplate2 {
    f32 *unk00;
    f32 *unk04;
    f32 unk08;
    f32 unk0C;
    f32 unk10;
    f32 unk14;
    f32 unk18;
    u16 unk1C;
    s16 unk1E;
    Vec3f unk20;
};

struct UnkCameraView {
    u8 pad00[0x8];
    f32 unk08;
    u8 pad0C[0x8];
    f32 unk14;
    u8 pad18[0x8];
    f32 unk20;
    f32 unk24;
    f32 unk28;
    f32 unk2C;
};

struct UnkCameraObject {
    u8 pad00[0x28];
    struct UnkCameraView view;
};

extern struct UnkCameraObject *D_main_bss_80138D1C;
extern u8 D_main_bss_80138058[];


struct UnkSprayParticleSlot {
    u8 pad00[0xC];
    s32 unk0C;
    f32 unk10;
    s32 unk14;
    u8 pad18[8];
    u8 unk20;
    u8 pad21[0xF];
}; // size = 0x30

struct UnkMeshRootInner {
    u8 pad00[8];
    void *unk08;
};

struct UnkMeshRoot {
    u8 pad00[0x1C];
    struct UnkMeshRootInner *unk1C;
};

extern f32 D_main_bss_8013A8B0;
extern f32 D_main_bss_8013A8B4;
extern f32 D_main_bss_8013A8B8;
extern struct UnkSprayParticleSlot D_main_bss_8013A8C0;
extern struct UnkSprayParticleSlot D_main_bss_8013A8F0;
extern struct UnkSprayParticleSlot D_main_bss_8013A920;
extern u8 D_main_bss_8013A944;

char *strcpy(char *, const char *);
void *load_asset(char *);
void full_header_image_offset_convert(struct texture_entry *, u32);
void rs_free(void *);

/* The strings are named symbols, shared by initWaterSprayParticles and npcWaterSprayUpdate. */
const char D_main_8003CEF0[] = "gnrc_stuff/wtrspray";
const char D_main_8003CF04[] = "wtrspray";

/* "waterwhite_1", kept as asm data: the 13-byte copy below must read it as words (lw/lw/lw/lb). The string after
 * it stays asm data too: a C definition placed after an INCLUDE_RODATA lands in .text. */
INCLUDE_RODATA("asm/nonmatchings/main/explosion_effects", D_main_8003CF10);

INCLUDE_RODATA("asm/nonmatchings/main/explosion_effects", D_main_8003CF20);

extern u32 D_main_8003CF10[];
extern char D_main_8003CF20[];

void initWaterSprayParticles(void) {
    struct material_entry mat;
    struct UnkMeshRoot *mesh;
    u16 texId;
    struct full_image_header *img;
    u16 matId;

    D_main_bss_8013A8B0 = 0.0f;
    D_main_bss_8013A8C0.unk20 = 0;
    D_main_bss_8013A8C0.unk0C = 0;
    D_main_bss_8013A8C0.unk14 = 0;
    D_main_bss_8013A8F0.unk20 = 0;
    D_main_bss_8013A8F0.unk0C = 0;
    D_main_bss_8013A8F0.unk14 = 0;
    D_main_bss_8013A920.unk20 = 0;
    D_main_bss_8013A920.unk0C = 0;
    D_main_bss_8013A920.unk14 = 0;
    D_main_bss_8013A8C0.unk10 = 2.0f;
    D_main_bss_8013A8F0.unk10 = 1.5f;
    D_main_bss_8013A920.unk10 = 0.5f;
    load_hmt_and_hob((char *)D_main_8003CEF0, 0, 0, 0);
    mesh = (struct UnkMeshRoot *)walkMeshdef0List((char *)D_main_8003CF04);
    texId = findTextureByName((char *)D_main_8003CF10);
    releaseTextureLutEntry(texId);
    img = load_asset((char *)D_main_8003CF20);
    mat.material_type = 1;
    mat.zero = 0;
    mat.alwaysa = 1;
    mat.misc_float = 1.0f;
    mat.one = 1.0f;
    /* 13-byte copy of "waterwhite_1" through a word-typed source, as strcpy of the literal would emit */
    __builtin_memcpy(mat.material_name, D_main_8003CF10, 13);
    full_header_image_offset_convert(&img->ent, (u32)&img->ent);
    matId = registerHmtTextureInTable(&mat, &img->ent, 0);
    rs_free(img);
    setMaterialFlagByIdInMeshTree(mesh->unk1C->unk08, texId, matId);
    releaseMeshAsset(mesh);
    setPoolEntryPhaseAndMarkActive(loadAssetIntoNewSlot((char *)D_main_8003CF10, (char *)D_main_8003CF20), 12.0f, 0);
    D_main_bss_8013A944 = 1;
    D_main_bss_8013A8B4 = 0.0f;
    D_main_bss_8013A8B8 = 0.0f;
}

static inline f32 fabsfAsm(f32 x) { f32 r; __asm__ volatile("abs.s %0,%1" : "=f"(r) : "f"(x)); return r; }

struct UnkSprayMat {
    Mat4x3 m;
};

struct UnkSprayVec {
    f32 x, y, z;
};

struct UnkWaterSprayState {
    Mat4x3 m;                               /* 0x00 */
    struct D_main_bss_801394E8_type *mesh; /* 0x30 */
    Vec3f unk34;                            /* 0x34 */
    struct rgba color;                      /* 0x40 */
    f32 unk44;
    f32 unk48;
    f32 unk4C;
    f32 unk50;
    f32 unk54;
    f32 unk58;
    f32 unk5C;
    f32 unk60;
    u16 unk64;
    u16 unk66;
    u8 unk68;
    u8 unk69;
}; // size 0x6C

struct UnkWaterSprayArgs {
    f32 *unk00;
    f32 *unk04;
    struct rgba *unk08;
    f32 unk0C;
    f32 unk10;
    f32 unk14;
    f32 unk18;
    u16 unk1C;
    u8 unk1E;
    u8 unk1F;
};

extern f32 D_main_bss_80136FA8;
f32 sinf(f32);

s32 npcWaterSprayUpdate(struct D_80130BB8_type *self, u16 msg, void *arg) {
    struct UnkWaterSprayState *s = self->unk04;
    struct UnkWaterSprayArgs *args;
    Vec3f v;
    f32 max;
    f32 dt;
    f32 a;
    f32 b;
    u16 parent;

    switch (msg) {
        case 1:
            args = arg;
            if (gGameSettings.unk23 == 0) {
                parent = args->unk1C;
                if (parent == 0xFFFF) {
                    if (findLargestFreeHeapChunk() < 20000 || countDisplayListChunks() < 30000) {
                        s->unk66 = parent;
                        s->mesh = NULL;
                        destroyNpcSlotByIndex(self->unk16);
                        return 1;
                    }
                }
            }
            s->unk64 = args->unk1C;
            *(struct UnkSprayVec *)s->unk34 = *(struct UnkSprayVec *)args->unk00;
            max = s->unk34[1] < s->unk34[0] ? s->unk34[0] : s->unk34[1];
            if (max < s->unk34[2]) {
                max = s->unk34[2];
            }
            s->unk68 = args->unk1F;
            switch (s->unk68) {
                case 0:
                    s->mesh = (struct D_main_bss_801394E8_type *)walkMeshdef0List((char *)D_main_8003CF04);
                    applyFlagsToMeshTreeOrList((struct UnkMeshTree *)s->mesh, NULL, 0x09010000, 0);
                    *(struct UnkSprayMat *)s->m = *(struct UnkSprayMat *)getNpcContextField8(s->unk64);
                    s->m[0][1] = wrapAngleToCyclicRange(s->m[0][0], s->m[0][2], D_main_bss_80138058, 0);
                    s->m[3][0] = s->m[3][1] = s->m[3][2] = 0.0f;
                    s->unk66 = findFreeNpcSlotByKey(0xFFFF, s->unk64);
                    if (s->unk66 == 0xFFFF) {
                        destroyNpcSlotByIndex(self->unk16);
                        return 1;
                    }
                    s->unk44 = s->mesh->object_entry->afloat_list[2] * max;
                    s->unk50 = fabsfAsm(((rand() & 0x7F) - 64.0f) * 0.015625f);
                    s->unk54 = s->unk34[1];
                    s->unk4C = fabsfAsm(((rand() & 0x7F) - 64.0f) * 0.015625f);
                    s->unk69 = 1;
                    s->unk58 = 1.0f;
                    break;
                case 1:
                case 2:
                case 3:
                    s->mesh = instantiateNamedMeshInstance((u8 *)D_main_8003CF04);
                    applyFlagsToMeshTreeOrList((struct UnkMeshTree *)s->mesh, NULL, 0x09010000, 0);
                    *(struct UnkSprayVec *)s->m[0] = *(struct UnkSprayVec *)args->unk04;
                    s->m[1][0] = 0.0f;
                    s->m[1][1] = 0.0f;
                    s->m[1][2] = 1.0f;
                    s->m[2][0] = 0.0f;
                    s->m[2][1] = 1.0f;
                    s->m[2][2] = 0.0f;
                    s->m[3][0] = s->m[3][1] = s->m[3][2] = s->m[2][2];
                    s->unk5C = args->unk0C;
                    s->unk60 = args->unk10;
                    s->unk48 = 0.0f;
                    if (s->unk68 == 3) {
                        s->color = *args->unk08;
                    } else {
                        s->color.r = 0xFF;
                        s->color.g = 0xFF;
                        s->color.b = 0xFF;
                        s->color.a = 0xFF;
                    }
                    applyRgbaTintToMeshVertices(s->mesh, &s->color);
                    s->unk66 = 0xFFFF;
                    s->unk44 = s->mesh->object_entry->afloat_list[2] * max;
                    if (s->unk68 == 2 || s->unk68 == 3) {
                        s->unk4C = args->unk18;
                        s->unk50 = sinfApprox(s->unk34[1] / s->unk4C);
                        s->unk54 = 3.1415927f - s->unk50;
                        s->unk58 = s->unk34[0] + s->unk5C;
                        s->unk69 = 0;
                    }
                    break;
            }
            popNpcSlotFromTail(D_main_bss_80139560[10], self);
            return 1;
        case 2:
            if (s->unk66 != 0xFFFF) {
                destroyNpcSlotChain(s->unk66);
            }
            if (s->mesh != NULL) {
                switch (s->unk68) {
                    case 0:
                        releaseMeshAsset(s->mesh);
                        break;
                    case 1:
                    case 2:
                    case 3:
                        releaseMeshAsset(s->mesh);
                        break;
                }
            }
            return 1;
        case 3:
            dt = *(f32 *)arg;
            switch (s->unk68) {
                case 0:
                    if (getNextSlotNpcTypeId(s->unk66) == 0xFFFF) {
                        destroyNpcSlotByIndex(self->unk16);
                        return 1;
                    }
                    *(struct UnkSprayMat *)s->m = *(struct UnkSprayMat *)getNpcContextField8(s->unk64);
                    s->m[1][0] = 0.0f;
                    s->m[1][1] = 0.0f;
                    s->m[2][0] = 0.0f;
                    s->m[2][2] = 0.0f;
                    s->m[1][2] = 1.0f;
                    s->m[2][1] = 1.0f;
                    s->m[0][1] = wrapAngleToCyclicRange(s->m[0][0], s->m[0][2], D_main_bss_80138058, 0);
                    s->unk69 = isTerrainCellBlockedAtWorldXz(s->m[0][0], s->m[0][2], D_main_bss_80138058) != 0;
                    if (s->unk69 == 0) {
                        s->unk58 -= dt + dt;
                        if (s->unk58 <= 0.0f) {
                            s->unk58 = 0.0f;
                        }
                    } else {
                        s->unk58 += dt;
                        if (s->unk58 > 1.0f) {
                            s->unk58 = 1.0f;
                        }
                    }
                    s->unk50 += dt;
                    if (s->unk50 >= 1.0f) {
                        s->unk50 -= 1.0f;
                    }
                    s->unk4C += dt * 1.6f;
                    if (s->unk4C >= 1.0f) {
                        s->unk4C -= 1.0f;
                    }
                    a = sinf(s->unk50 * 3.1415927f * 2.0f);
                    b = sinf(s->unk4C * 3.1415927f * 2.0f);
                    s->unk34[1] = s->unk54 + (a + 1.0f) * 0.5f * ((b + 1.0f) * 0.5f * 2.0f);
                    if (s->unk34[1] <= 0.0f) {
                        s->unk34[1] = 0.0001f;
                    }
                    break;
                case 1:
                case 2:
                case 3:
                    s->unk48 += s->unk60 * dt;
                    if (s->unk48 < 1.0f) {
                        s->unk34[0] += s->unk5C * s->unk60 * dt;
                        s->unk34[2] += s->unk5C * s->unk60 * dt;
                        s->color.a = 255.0f - s->unk48 * 255.0f;
                        applyRgbaTintToMeshVertices(s->mesh, &s->color);
                        if (s->unk68 == 2 || s->unk68 == 3) {
                            s->unk50 += s->unk54 * s->unk60 * dt;
                            s->unk34[1] = sinf(s->unk50) * s->unk4C;
                            if (s->unk34[1] <= 0.0f) {
                                s->unk34[1] = 0.01f;
                            }
                        }
                        if (s->unk68 == 2) {
                            if (s->unk69 == 0 && s->unk48 > 0.4f) {
                                s->unk69 = 1;
                                v[0] = s->m[0][0];
                                v[1] = s->m[0][1] - D_main_bss_80136FA8 - 0.05f;
                                v[2] = s->m[0][2];
                                spawnOrientedEffectIfBudgetOkAlt((struct UnkVec3 *)v, NULL, 0, 0.01f,
                                                                 s->unk58 * 0.6f, 1.0f / s->unk60 * 2.2f);
                            }
                        }
                    } else {
                        destroyNpcSlotByIndex(self->unk16);
                        return 1;
                    }
                    break;
            }
            break;
        case 4:
            switch (s->unk68) {
                case 0:
                    v[0] = s->unk34[0];
                    v[1] = s->unk34[1] * s->unk58;
                    v[2] = s->unk34[2];
                    if (s->unk58 > 0.0f) {
                        mat34CrossRowsAndCopyPosPtr(s->mesh->meshdef0[0].mtx, s->m, v);
                        addNpcToVisibilityBucket(*(struct UnkRenderCtx **)arg, s->mesh, s->m[0], s->unk44);
                    }
                    break;
                case 1:
                case 2:
                case 3:
                    mat34CrossRowsAndCopyPosPtr(s->mesh->meshdef0[0].mtx, s->m, s->unk34);
                    addNpcToVisibilityBucket(*(struct UnkRenderCtx **)arg, s->mesh, s->m[0], s->unk44);
                    break;
            }
            break;
    }
    return 1;
}

struct UnkVec3Struct {
    f32 x, y, z;
};

struct UnkBurstVariantTemplate {
    f32 unk00;
    struct UnkVec3Struct pos;
    f32 unk10;
    f32 unk14;
    f32 unk18;
    f32 unk1C;
    f32 unk20;
    f32 unk24;
    f32 unk28;
    f32 unk2C;
    f32 unk30;
    f32 unk34;
    f32 unk38;
    s16 unk3C;
    s16 unk3E;
    f32 unk40;
    f32 unk44;
    f32 unk48;
    f32 unk4C;
    f32 unk50;
    f32 unk54;
    f32 unk58;
    f32 unk5C;
    s32 unk60;
    s32 unk64;
    s32 unk68;
    u8 unk6C;
    u8 unk6D;
    s16 unk6E;
    s16 unk70;
    s16 unk72;
    s16 unk74;
    s32 unk78;
    s16 unk7C;
};

extern s32 gCurrentLevel;
extern s32 D_main_bss_80130C04;
extern s32 D_main_bss_80130C08;


u16 spawnDestructionEffectBurst(f32 *arg0, u16 arg1, f32 arg2, f32 arg3, f32 arg4, f32 arg5) {
    struct UnkBurstVariantTemplate tmpl;
    u16 idx;
    f32 a;
    f32 b;

    a = arg3 * 0.5f;
    b = arg3 * 3.0f * 0.5f;
    tmpl.unk00 = 5.0f;
    tmpl.pos = *(struct UnkVec3Struct *)arg0;
    tmpl.unk14 = -arg4;
    tmpl.unk10 = 0.0f;
    tmpl.unk18 = 0.0f;
    tmpl.unk1C = 0.0f;
    tmpl.unk20 = 0.0f;
    tmpl.unk24 = 0.0f;
    tmpl.unk28 = 1.0f;
    tmpl.unk2C = 1.0f;
    tmpl.unk30 = 0.0f;
    tmpl.unk34 = 0.0f;
    tmpl.unk38 = arg2 * 0.1f * 0.25f;
    tmpl.unk3C = 0;
    tmpl.unk3E = 0;
    tmpl.unk40 = arg2 * 4.0f;
    tmpl.unk44 = 0.0f;
    tmpl.unk48 = 0.0f;
    tmpl.unk4C = arg2 / arg4;
    tmpl.unk50 = 0.0f;
    tmpl.unk54 = 0.8f;
    tmpl.unk58 = 1.0f;
    tmpl.unk5C = 0.0f;
    tmpl.unk64 = D_main_bss_80130C08 + 0x18;
    tmpl.unk6C = 2;
    tmpl.unk68 = D_main_bss_80130C04;
    tmpl.unk6D = 0x10;
    tmpl.unk70 = (u32)(a * 256.0f + 1.0f);
    tmpl.unk72 = (u32)(b * 256.0f + 1.0f);
    tmpl.unk74 = (u32)(tmpl.unk40 * arg5);
    tmpl.unk78 = 0x09000000;
    tmpl.unk7C = 3;
    idx = spawnRandomBurstNpcVariantWrapper(&tmpl);
    if (arg1 != 0xFFFF) {
        assignNpcTargetAndPosition(idx, arg1, 0, 0);
    }
    return idx;
}

u16 spawnDistanceScaledDebrisBurst(f32 *arg0, f32 arg1, f32 arg2) {
    struct UnkBurstVariantTemplate tmpl;
    u16 idx;
    f32 a;
    f32 k; // needed to match: 256.0f for unk72 held in a local set early

    arg1 *= distanceFromCameraToPoint(arg0) / 4.5f;
    a = arg1 * 0.5f;
    arg1 *= 3.0f;
    arg1 *= 0.5f;
    tmpl.unk00 = 5.0f;
    tmpl.pos = *(struct UnkVec3Struct *)arg0;
    tmpl.unk3C = 30;
    tmpl.unk10 = 0.0f;
    tmpl.unk14 = -arg2;
    tmpl.unk38 = 0.025f;
    tmpl.unk18 = 0.0f;
    tmpl.unk1C = 0.0f;
    tmpl.unk20 = 0.0f;
    tmpl.unk24 = 0.0f;
    tmpl.unk30 = 0.0f;
    tmpl.unk34 = 0.0f;
    tmpl.unk3E = 30;
    tmpl.unk44 = 0.0f;
    tmpl.unk48 = 0.0f;
    tmpl.unk4C = 0.5f;
    tmpl.unk50 = 0.0f;
    tmpl.unk28 = 1.0f;
    tmpl.unk54 = 0.05f;
    tmpl.unk5C = 0.0f;
    tmpl.unk2C = 1.0f;
    tmpl.unk58 = 1.0f;
    tmpl.unk40 = 60.0f;
    k = 256.0f;
    tmpl.unk64 = D_main_bss_80130C08 + 0x1C;
    tmpl.unk6C = 1;
    if (gCurrentLevel == 4) {
        tmpl.unk68 = D_main_bss_80130C04 + 0xC0;
    } else {
        tmpl.unk68 = D_main_bss_80130C04 + 0x80;
    }
    tmpl.unk6D = 0x10;
    tmpl.unk70 = (u32)(a * 256.0f + 1.0f);
    tmpl.unk72 = (u32)(arg1 * k + 1.0f);
    tmpl.unk74 = 20;
    tmpl.unk78 = 0x09000000;
    tmpl.unk7C = 3;
    idx = spawnRandomBurstNpcVariantWrapper(&tmpl);
    attachChildNpcByIndex(idx, &D_main_bss_8013A8C0);
    return idx;
}

extern u8 D_main_bss_80139870[];

u16 spawnDirectionalDebrisBurst(f32 *arg0, u16 arg1, f32 arg2, f32 arg3, f32 arg4, f32 arg5) {
    struct UnkBurstVariantTemplate tmpl;
    u16 idx;
    f32 a;
    f32 b;

    if (arg1 == 0xFFFF) {
        return 0xFFFF;
    }
    a = arg3 * 0.5f;
    b = arg3 * 3.0f * 0.5f;
    if (arg4 == 0.0f) {
        arg4 = 1.0f;
    }
    tmpl.unk00 = 5.0f;
    tmpl.pos = *(struct UnkVec3Struct *)arg0;
    tmpl.unk14 = -0.0001f;
    tmpl.unk10 = 0.0f;
    tmpl.unk18 = 0.0f;
    tmpl.unk1C = 0.0f;
    tmpl.unk20 = 0.0f;
    tmpl.unk24 = 0.0f;
    tmpl.unk28 = 1.0f;
    tmpl.unk2C = 1.0f;
    tmpl.unk30 = 0.0f;
    tmpl.unk34 = 0.0f;
    tmpl.unk38 = arg2 * 0.1f * 0.25f;
    tmpl.unk3C = 0;
    tmpl.unk3E = 0;
    tmpl.unk40 = arg2 * 4.0f;
    tmpl.unk44 = 0.0f;
    tmpl.unk48 = 0.0f;
    tmpl.unk4C = arg2 / arg4;
    tmpl.unk50 = 0.0f;
    tmpl.unk54 = 0.8f;
    tmpl.unk58 = 1.0f;
    tmpl.unk5C = 0.0f;
    tmpl.unk64 = (s32)D_main_bss_80139870;
    tmpl.unk6C = 0x14;
    tmpl.unk6E = 0x1400;
    tmpl.unk68 = 0;
    tmpl.unk6D = 0;
    tmpl.unk70 = (u32)(a * 256.0f + 1.0f);
    tmpl.unk72 = (u32)(b * 256.0f + 1.0f);
    tmpl.unk74 = (u32)(tmpl.unk40 * arg5);
    tmpl.unk78 = 0x09000000;
    tmpl.unk7C = 0x1B;
    idx = spawnRandomBurstNpcVariantWrapper(&tmpl);
    if (arg1 != 0xFFFF) {
        assignNpcTargetAndPosition(idx, arg1, 0, 0);
    }
    return idx;
}


static inline u8 isPointInCameraCone(f32 *pos, f32 *outDist) {
    Vec3f delta;
    Vec3f fwd;
    struct UnkCameraView *view = &D_main_bss_80138D1C->view;

    delta[0] = pos[0] - view->unk24;
    delta[1] = pos[1] - view->unk28;
    delta[2] = pos[2] - view->unk2C;
    fwd[0] = view->unk08;
    fwd[1] = view->unk14;
    fwd[2] = view->unk20;
    *outDist = vec3Length(delta);
    if (*outDist > 0.0f && vec3Dot(fwd, delta) / *outDist > 0.173648f) {
        return 1;
    }
    return 0;
}

u16 distanceAndDopplerNpcHelper(f32 *arg0, f32 arg1, f32 arg2) {
    struct UnkBurstVariantTemplate tmpl;
    f32 dist;
    s32 count;
    u16 idx;
    f32 b;

    if (!isPointInCameraCone(arg0, &dist)) {
        return 0xFFFF;
    }
    count = 20;
    if (dist > 6.0f) {
        count = 120.0f / dist;
        if (count <= 0) {
            count = 1;
        }
    }
    arg1 *= dist / 4.5f;
    tmpl.unk00 = 5.0f;
    tmpl.pos = *(struct UnkVec3Struct *)arg0;
    tmpl.unk14 = -arg2;
    tmpl.unk10 = 0;
    tmpl.unk18 = 0;
    tmpl.unk1C = 0;
    tmpl.unk20 = 0;
    tmpl.unk24 = 0;
    tmpl.unk28 = 1.0f;
    tmpl.unk2C = 1.0f;
    tmpl.unk30 = 0;
    tmpl.unk34 = 0;
    tmpl.unk38 = 0.025f;
    tmpl.unk3C = 360;
    tmpl.unk3E = 360;
    tmpl.unk40 = 120.0f;
    tmpl.unk44 = 0;
    tmpl.unk48 = 0;
    tmpl.unk4C = 1.0f;
    tmpl.unk50 = 0;
    tmpl.unk54 = 0;
    tmpl.unk58 = 1.0f;
    tmpl.unk5C = 0;
    tmpl.unk64 = D_main_bss_80130C08 + 0x1E;
    tmpl.unk6C = 1;
    tmpl.unk68 = D_main_bss_80130C04 + 0x100;
    tmpl.unk6D = 0x10;
    b = arg1 * 0.0005f;
    tmpl.unk70 = (u32)(arg1 * 3.0f * 0.5f * 256.0f + 1.0f);
    tmpl.unk72 = (u32)(b * 256.0f + 1.0f);
    tmpl.unk74 = count;
    tmpl.unk78 = 0x09000000;
    tmpl.unk7C = 11;
    idx = spawnRandomBurstNpcVariantWrapper(&tmpl);
    attachChildNpcByIndex(idx, &D_main_bss_8013A920);
    return idx;
}

struct UnkExplosionNode {
    struct UnkExplosionNode *next;
    struct UnkExplosionNode *prev;
};

struct UnkExplosionState {
    Mat4x3 m;
    struct UnkExplosionNode node;
    s16 unk38;
    s16 unk3A;
    s16 unk3C;
    u8 pad3E[2];
    u16 unk40;
    u16 unk42;
    u8 pad44[8];
    f32 unk4C;
    f32 unk50;
    f32 unk54;
    s16 unk58;
    s16 unk5A;
    struct UnkColor4 color0;
    struct UnkColor4 color1;
    f32 unk64;
    f32 unk68;
};

struct UnkExplosionArgs {
    f32 *pos;
    struct UnkColor4 *color0;
    struct UnkColor4 *color1;
    f32 scale;
};

struct UnkExplosionList {
    u8 pad00[0x20];
    struct UnkExplosionNode *head;
};

struct UnkExplosionVis {
    void *unk00;
    u8 pad04[0x14];
    f32 unk18;
    f32 unk1C;
    f32 unk20;
    u8 pad24[0x24];
    struct UnkExplosionList *unk48;
};

struct UnkWaterSprayTemplate3 {
    f32 *unk00;
    f32 *unk04;
    void *unk08;
    f32 unk0C;
    f32 unk10;
    f32 unk14;
    f32 unk18;
    u16 unk1C;
    s16 unk1E;
    Vec3f unk20;
};

extern u8 D_main_bss_8013A944;
s32 npcWaterSprayUpdate(struct D_80130BB8_type *, u16, void *);
void orthonormalizeFrame(Mat4x3);
void vec3Cross(Vec3f, Vec3f, Vec3f);

static inline void spawnColoredWaterSprayInline(f32 *anchor, s16 type, f32 x, f32 range, f32 y, f32 unk18, f32 rate,
                                                void *color) {
    struct UnkWaterSprayTemplate3 tmpl;

    if (D_main_bss_8013A944 != 0) {
        tmpl.unk1C = 0xFFFF;
        tmpl.unk20[1] = y;
        tmpl.unk1E = type;
        tmpl.unk04 = anchor;
        tmpl.unk20[0] = x;
        tmpl.unk20[2] = x;
        tmpl.unk00 = tmpl.unk20;
        tmpl.unk18 = unk18;
        tmpl.unk10 = 1.0f / rate;
        tmpl.unk0C = range - x;
        tmpl.unk08 = color;
        spawnNpcOfType(npcWaterSprayUpdate, &tmpl, 1, 15);
    }
}

s32 explosionEffectNpcHandler(struct D_80130BB8_type *self, u16 msg, void *arg) {
    struct UnkExplosionState *s = self->unk04;
    struct UnkExplosionArgs *args;
    struct UnkExplosionVis *vis;
    struct UnkCameraView *view;
    f32 dt;
    f32 angle;

    switch (msg) {
        case 1:
            args = arg;
            s->unk40 = 0x201;
            s->color0 = *args->color0;
            s->unk5A = 0;
            s->unk58 = 0;
            s->unk50 = args->scale;
            s->unk54 = args->scale;
            s->unk4C = 0.0f;
            *(struct UnkVec3Struct *)s->m[0] = *(struct UnkVec3Struct *)args->pos;
            s->unk68 = 0.0f;
            s->color1 = *args->color1;
            composeRandomRotationMatrix(s->m[2], s->m[1], 0.0f, 50, 0, 0);
            s->m[2][0] = 1.0f - s->m[1][0];
            s->m[2][1] = 1.0f - s->m[1][1];
            s->m[2][2] = 1.0f - s->m[1][2];
            orthonormalizeFrame(s->m);
            *(struct UnkVec3Struct *)s->m[3] = *(struct UnkVec3Struct *)s->m[1];
            scaleVec3ByRandomRange(s->m[3], 0.8f, 3.5f);
            s->unk64 = 0.0f;
            popNpcSlotFromTail(D_main_bss_80139560[10], self);
            return 1;
        case 2:
            break;
        case 3: {
            Vec3f cross;
            Vec3f v = { 0.0f, -1.0f, 0.0f };

            dt = *(f32 *)arg;
            s->m[0][0] += s->m[3][0] * dt;
            s->m[0][1] += s->m[3][1] * dt;
            s->m[0][2] += s->m[3][2] * dt;
            s->m[3][1] += dt * 5.0f;
            vec3NormalizeInto(s->m[1], s->m[3]);
            angle = constMinusSinfApprox(vec3Dot(v, s->m[1])) * 57.29578f;
            view = &D_main_bss_80138D1C->view;
            v[0] = s->m[0][0] - view->unk24;
            v[1] = s->m[0][1] - view->unk28;
            v[2] = s->m[0][2] - view->unk2C;
            vec3Cross(cross, v, s->m[1]);
            if (cross[1] >= 0.0f) {
                s->unk4C = -angle + 45.0f;
            } else {
                s->unk4C = angle + 45.0f;
            }
            if (s->m[3][1] > 0.0f) {
                s->unk68 += dt * 10.0f;
                if (s->unk68 > 5.0f) {
                    s->unk68 = 5.0f;
                }
            }
            angle = wrapAngleToCyclicRange(s->m[0][0], s->m[0][2], D_main_bss_80138058, 0);
            if (s->m[0][1] > angle) {
                v[0] = s->m[0][0];
                v[1] = angle - 0.2f;
                v[2] = s->m[0][2];
                spawnColoredWaterSprayInline(v, 3, 0.05f, 0.2f, 0.2f, 0.4f, 0.5f, &s->color1);
                destroyNpcSlotByIndex(self->unk16);
            }
            break;
        }
        case 4:
            vis = arg;
            if (transformVec3ToNpcLocalWithScale(vis->unk00, 0, s->m[0], 1.0f, NULL)) {
                s->unk42 = *(u16 *)(D_main_bss_80130C08 + 0xC + (s32)s->unk68 * 2);
                s->unk38 = (s->m[0][0] - vis->unk18) * 256.0f;
                s->unk3A = (s->m[0][1] - vis->unk1C) * 256.0f;
                s->unk3C = (s->m[0][2] - vis->unk20) * 256.0f;
                s->node.next = vis->unk48->head;
                if (s->node.next != NULL) {
                    s->node.next->prev = &s->node;
                }
                s->node.prev = NULL;
                vis->unk48->head = &s->node;
            }
            break;
    }
    return 1;
}

struct UnkExplosionTemplate {
    f32 *pos;
    struct UnkColor4 *color0;
    struct UnkColor4 *color1;
    f32 scale;
    u16 unk10;
};


void triggerDistanceScaledExplosion(f32 *arg0, f32 arg1, f32 arg2, f32 arg3) {
    struct UnkExplosionTemplate tmpl;
    struct UnkColor4 color0 = { 0x80, 0x30, 0x30, 0xFF };
    struct UnkColor4 color1 = { 0x7C, 0x22, 0x06, 0xFF };
    Vec3f pos;
    Vec3f delta;
    struct UnkCameraView *view = &D_main_bss_80138D1C->view;
    f32 dist;
    s32 count;
    s32 i;

    delta[0] = arg0[0] - view->unk24;
    delta[1] = arg0[1] - view->unk28;
    delta[2] = arg0[2] - view->unk2C;
    dist = vec3Length(delta) / 2.5f;
    arg1 *= dist;
    if (dist > 0.0f) {
        count = 7.0f / dist;
    } else {
        count = 1;
    }
    if (count > 7) {
        count = 7;
    }
    pos[0] = arg0[0];
    pos[2] = arg0[2];
    pos[1] = wrapAngleToCyclicRange(pos[0], pos[2], D_main_bss_80138058, 0);
    tmpl.pos = pos;
    tmpl.unk10 = 0xFFFF;
    tmpl.color0 = &color0;
    tmpl.color1 = &color1;
    for (i = 0; i < count; i++) {
        tmpl.scale = arg1 + ((rand() & 0x7F) - 64.0f) / 1280.0f;
        if (tmpl.scale <= 0.0f) {
            tmpl.scale = 0.001f;
        }
        spawnNpcOfType(explosionEffectNpcHandler, &tmpl, 1, 10);
    }
    spawnOrientedNpc(0x8002, pos, 0, &color0, 0.05f, 0.18f, 0.4f, 0.5f);
    distanceAndDopplerNpcHelper(pos, 0.1f, 0.4f);
}

extern f32 D_main_bss_80130BA4;
extern f32 D_main_bss_80136FA8;
extern u8 D_main_bss_801398C0[];
extern u8 D_main_bss_80139920[];
s32 npcWaterSprayUpdate(struct D_80130BB8_type *, u16, void *);

static inline void spawnWaterSprayInline(f32 *anchor, s16 type, f32 x, f32 range, f32 y, f32 unk18, f32 rate) {
    struct UnkWaterSprayTemplate2 tmpl;

    if (D_main_bss_8013A944 != 0) {
        tmpl.unk1C = 0xFFFF;
        tmpl.unk1E = type;
        tmpl.unk04 = anchor;
        tmpl.unk20[0] = x;
        tmpl.unk20[2] = x;
        tmpl.unk20[1] = y;
        tmpl.unk00 = tmpl.unk20;
        tmpl.unk18 = unk18;
        tmpl.unk10 = 1.0f / rate;
        tmpl.unk0C = range - x;
        spawnNpcOfType(npcWaterSprayUpdate, &tmpl, 1, 15);
    }
}

s32 triggerObjectDestructionEffects(f32 *arg0, f32 *arg1, u16 arg2, s32 arg3) {
    Vec3f pos;
    s32 v = isTerrainCellBlockedAtWorldXz(arg0[0], arg0[2], D_main_bss_80138058);

    if (v == 0) {
        spawnMinimalRandomNpc(arg0, 0.5f, D_main_bss_80139920);
        if (arg2 == getPlayerField2(0)) {
            if (D_main_bss_8013A8B0 + 0.1f < D_main_bss_80130BA4) {
                D_main_bss_8013A8B0 = D_main_bss_80130BA4;
                spawnStubMarkerNpc(((struct UnkVec3Struct *)arg0)->x, ((struct UnkVec3Struct *)arg0)->z, 0.08f,
                                   0.08f, 12);
            }
            v = (s16)((s16)rand() % 100);
            if (v < 2) {
                pos[0] = arg1[0];
                pos[1] = -1.0f;
                pos[2] = arg1[2];
                spawnDebris1Npc(arg0, pos, 20.0f, 0.5f, 0.1f);
            } else if (v < 10) {
                spawnDestructionEffectBurst(arg0, 0xFFFF, 1.2f, 0.25f, 0.8f, 0.5f);
            }
            if (gCurrentLevel == 13 && arg0[1] >= 10.0f) {
                triggerDistanceScaledExplosion(arg0, 0.1f, 0.4f, 1.0f);
            }
        }
        return 0;
    }
    if (v == 1) {
        pos[0] = arg0[0];
        pos[2] = arg0[2];
        pos[1] = wrapAngleToCyclicRange(pos[0], pos[2], D_main_bss_80138058, 0) - D_main_bss_80136FA8;
        if (gCurrentLevel != 13) {
            spawnDistanceScaledDebrisBurst(pos, 0.1f, 0.4f);
            spawnMinimalRandomNpc(pos, 0.5f, D_main_bss_801398C0);
            spawnWaterSprayInline(pos, 1, 0.05f, 0.4f, 0.3f, 0.3f, 0.3f);
        } else if (arg2 == getPlayerField2(0)) {
            triggerDistanceScaledExplosion(arg0, 0.1f, 0.4f, 1.0f);
        }
        return 1;
    }
    return 0;
}

struct UnkLimbModel {
    u8 pad00[0x5C];
    Vec3f unk5C;
    Vec3f unk68;
};

struct UnkLimbObject {
    struct UnkLimbModel *unk00;
    u8 pad04[0x24];
    Mat4x3 unk28;
};

void transformVec3ByMat34(Mat4x3, Vec3f, Vec3f);
void mat34CrossRowsAndCopyPos(Mat4x3, Mat4x3, f32);

static inline f32 sqrtfAsm(f32 x) { f32 r; __asm__ volatile("sqrt.s %0,%1" : "=f"(r) : "f"(x)); return r; }

static inline f32 len3Inline(f32 x, f32 y, f32 z) {
    return sqrtfAsm(x * x + y * y + z * z);
}

void transformLimbStrideAnchorsLocal(u16 arg0, Vec3f arg1, Vec3f arg2) {
    Mat4x3 inv;
    Mat4x3 mtx;
    Vec3f a;
    Vec3f b;
    struct UnkLimbObject *obj = (struct UnkLimbObject *)getNpcContextByIndex(arg0)->unk0C;
    f32 (*m)[3] = obj->unk28;
    struct UnkLimbModel *model = obj->unk00;
    f32 *p0 = model->unk5C;
    f32 *p1;

    transformVec3ByMat34(m, p0, a);
    p1 = model->unk68;
    transformVec3ByMat34(m, p1, b);
    arg1[0] = (p1[0] - p0[0]) * len3Inline(m[0][0], m[1][0], m[2][0]);
    arg1[1] = (p1[1] - p0[1]) * len3Inline(m[0][1], m[1][1], m[2][1]);
    arg1[2] = (p1[2] - p0[2]) * len3Inline(m[0][2], m[1][2], m[2][2]);
    if (arg2 != NULL) {
        arg2[0] = a[0] + (b[0] - a[0]) * 0.5f;
        arg2[1] = a[1] + (b[1] - a[1]) * 0.5f;
        arg2[2] = a[2] + (b[2] - a[2]) * 0.5f;
        mat34CrossRowsAndCopyPos(mtx, getNpcContextField8(arg0), 1.0f);
        mat3x3InverseInto(inv, mtx);
        transformVec3ByMat34(inv, arg2, arg2);
    }
}

struct UnkParticleNode {
    struct UnkParticleNode *next;
    struct UnkParticleNode *prev;
    s32 unk08;
    s32 unk0C;
    struct meshdef1 *mesh;
    f32 unk14;
    f32 unk18;
    Mat4x3 mtx;
}; // size 0x4C

struct UnkParentParticleState {
    Vec3f pos;
    f32 unk0C;
    struct UnkParticleNode node; /* 0x10 */
    struct meshdef1 mesh;        /* 0x5C */
    void *unkB8;
    void *unkBC;
    s16 unkC0;
    s16 unkC2;
    s16 unkC4;
    u8 padC6[2];
    u16 unkC8;
    u16 unkCA;
    u8 padCC[0xC];
    f32 unkD8;
    f32 unkDC;
    u8 padE0[4];
    struct UnkColor4 color; /* 0xE4 */
    f32 unkE8;
    f32 unkEC;
    f32 unkF0;
    f32 unkF4;
    f32 unkF8;
    f32 unkFC;
    Vec3f unk100;
    u16 unk10C;
    u16 unk10E;
}; // size 0x110

struct UnkParentParticleArgs {
    f32 unk00;
    f32 unk04;
    u16 unk08;
};

struct UnkParentParticleVis {
    struct UnkParticleNode **head;
};

s32 randomParticleWithParentNpcHandler(struct D_80130BB8_type *self, u16 msg, void *arg) {
    struct UnkParentParticleState *s = self->unk04;
    struct UnkParentParticleArgs *args;
    struct UnkParentParticleVis *vis;
    struct meshdef1 *mesh;
    Mat4x3 mtx;
    u16 id;

    switch (msg) {
        case 1:
            args = arg;
            s = rs_malloc(0x110, 0);
            // needed to match: the do/while(0) keeps the &s->mesh addiu first (sched1 would sink it to its use)
            do {
                mesh = &s->mesh;
            } while (0);
            {
                // needed to match: the flag constant is loaded before the self->unk04 store
                u32 meshFlags = 0x49000000;

                self->unk04 = s;
                s->mesh.unk0C = meshFlags;
            }
            s->mesh.facegroup_pointer = (struct facegroup *)&s->unkB8;
            s->node.unk0C = 0;
            s->node.unk08 = 0;
            s->node.prev = NULL;
            s->node.next = NULL;
            s->node.unk14 = 0;
            s->node.mesh = mesh;
            s->mesh.unk08 = 0;
            s->mesh.prev_meshdef1_pointer = NULL;
            s->mesh.next_meshdef1_pointer = NULL;
            s->mesh.unk10 = 0;
            s->mesh.vertex_counts[1] = 0;
            s->mesh.vertex_counts[0] = 0;
            s->unkBC = NULL;
            s->unkB8 = NULL;
            s->unkC4 = 0;
            s->unkC2 = 0;
            s->unkC0 = 0;
            s->unkC8 = 0x300;
            s->unkC8 |= rand() & 0x1C00;
            s->color.b = 0xFF;
            s->color.g = 0xFF;
            s->color.r = 0xFF;
            s->color.a = 0xFF;
            s->unkEC = 255.0f;
            s->unkF0 = args->unk04;
            s->unkF4 = (fabsfAsm(((rand() & 0x7F) - 64.0f) * 0.00390625f) + 0.625f) * s->unkF0;
            s->unkF8 = s->unkF4 * 2.0f - s->unkF4;
            s->unkD8 = s->unkDC = s->unkF4 + 0.0001f;
            s->unkCA = D_main_bss_80139910[0];
            clearStructPair2C30(mesh);
            s->pos[0] = -100.0f;
            s->pos[1] = -100.0f;
            s->pos[2] = -100.0f;
            s->unkE8 = fabsfAsm(((rand() & 0x7F) - 64.0f) / 160.0f);
            s->unk0C = s->unkE8 * 16.0f;
            s->unkEC = 255.0f - s->unkE8 * 255.0f * 2.0f;
            s->unk10C = args->unk08;
            id = findFreeNpcSlotByKey(0xFFFF, args->unk08);
            s->unk10E = id;
            if (id == 0xFFFF) {
                destroyNpcSlotByIndex(self->unk16);
                return 1;
            }
            s->unkFC = args->unk00;
            popNpcSlotFromTail(D_main_bss_80139560[10], self);
            forwardToNpcGeneratorSpawn(s->unk10C, (s32)s->unk100, s->unkFC);
            return 1;
        case 2:
            if (s->unk10E != 0xFFFF) {
                destroyNpcSlotChain(s->unk10E);
            }
            return 1;
        case 3:
            if (getNextSlotNpcTypeId(s->unk10E) == 0xFFFF) {
                destroyNpcSlotByIndex(self->unk16);
                return 1;
            }
            s->unkE8 += *(f32 *)arg;
            s->unk0C = s->unkE8 * 16.0f;
            s->unkEC = 255.0f - s->unkE8 * 255.0f * 2.0f;
            s->unkF4 +=s->unkF8 * *(f32 *)arg * 2.0f;
            s->unkD8 = s->unkDC = s->unkF0;
            if (s->unkE8 <= 0.5f) {
                s->color.a = s->unkEC;
            } else {
                s->unkEC = 255.0f;
                s->unkE8 = 0.0f;
                s->unk0C = 0.0f;
                forwardToNpcGeneratorSpawn(s->unk10C, (s32)s->unk100, s->unkFC);
                s->unkF4 = (fabsfAsm(((rand() & 0x7F) - 64.0f) * 0.00390625f) + 0.625f) * s->unkF0;
                s->unkF8 = s->unkF4 * 2.0f - s->unkF4;
                s->unkD8 = s->unkDC = s->unkF4;
            }
            mat34CrossRowsAndCopyPos(mtx, getNpcContextField8(s->unk10C), 1.0f);
            transformVec3ByMat34(mtx, s->unk100, s->pos);
            return 1;
        case 4:
            vis = arg;
            setVec3At0x24(s->node.mtx, s->pos[0], s->pos[1], s->pos[2]);
            s->unkCA = D_main_bss_80139910[(s32)s->unk0C % 8];
            if (transformVec3ToNpcLocalWithScale(vis->head, 0, s->pos, 1.0f, NULL)) {
                s->node.next = *vis->head;
                if (s->node.next != NULL) {
                    (*vis->head)->prev = &s->node;
                }
                *vis->head = &s->node;
                s->node.prev = NULL;
            }
            return 1;
    }
    return 1;
}

void extractOrthonormalFrameFromStruct(Mat4x3, Mat4x3);
void vec3Cross(Vec3f, Vec3f, Vec3f);

void buildRandomCameraFacingOrientation(f32 *arg0, f32 *arg1, f32 arg2, s32 arg3, s32 arg4, u8 arg5) {
    Mat4x3 frame;
    Vec4f q0;
    Vec4f q1;
    Vec4f q2;
    Vec3f side;
    f32 len;

    extractOrthonormalFrameFromStruct(frame, (f32 (*)[3])&D_main_bss_80138D1C->view);
    if (arg5 == 0) {
        if (arg3 == 0) {
            quatFromAxisAngle(q0, frame[2], arg4);
        } else {
            quatFromAxisAngle(q1, frame[2], arg4 + (s16)rand() % arg3);
            quatFromAxisAngle(q2, frame[1], (s16)rand());
            quatMultiply(q2, q1, q0);
        }
        rotateVec3ByQuat(q0, frame[1], arg1);
    } else if (arg3 == 0) {
        Vec3f up = { 0.0f, 1.0f, 0.0f };
        Vec3f fwd;

        vec3Cross(side, frame[2], frame[1]);
        vec3Cross(fwd, up, frame[1]);
        len = vec3Length(fwd);
        if (len > 0.00001f) {
            fwd[0] /= len;
            fwd[1] /= len;
            fwd[2] /= len;
            vec3Cross(up, frame[1], fwd);
            normalize_vector(up);
            quatFromAxisAngle(q0, frame[1], -sinfApprox(vec3Dot(side, up)) * 57.29578f);
            rotateVec3ByQuat(q0, frame[2], fwd);
        }
        vec3Cross(side, fwd, frame[1]);
        if (vec3Length(side) > 0.00001f) {
            quatFromAxisAngleSafe(q0, side, arg4);
            rotateVec3ByQuat(q0, fwd, arg1);
        }
    } else {
        quatFromAxisAngle(q1, frame[1], arg4 + (s16)rand() % arg3);
        quatFromAxisAngle(q2, frame[2], (s16)rand());
        quatMultiply(q2, q1, q0);
        rotateVec3ByQuat(q0, frame[2], arg1);
    }
    if (arg0 != NULL) {
        arg0[0] = arg1[0] * arg2;
        arg0[1] = arg1[1] * arg2;
        arg0[2] = arg1[2] * arg2;
    }
}

struct UnkDebrisTemplate {
    Vec3f pos;
    f32 unk0C;
    s16 unk10;
    s32 unk14;
    u8 unk18;
    u8 unk19;
    f32 unk1C;
};

extern s32 D_main_bss_80139740;

void spawnScaledOrientedEffectTriple(f32 *arg0, f32 arg1) {
    struct UnkColor4 color = { 0xE7, 0xFA, 0xFF, 0xFF };
    struct UnkDebrisTemplate tmpl;
    f32 y;

    spawnOrientedNpc(3, arg0, 0, &color, arg1 * 0.1f, arg1 * 0.7f, arg1 * 0.7f, arg1 * 0.37f);
    spawnOrientedNpc(1, arg0, 0, &color, arg1 * 0.15f, arg1 * 1.5f, arg1 * 0.5f, arg1 * 0.7f);
    y = wrapAngleToCyclicRange(arg0[0], arg0[2], D_main_bss_80138058, 0) - 2.0f;
    if (y < arg0[1]) {
        tmpl.pos[0] = arg0[0];
        tmpl.pos[1] = y;
        tmpl.pos[2] = arg0[2];
        tmpl.unk14 = D_main_bss_80139740;
        tmpl.unk0C = 4.0f;
        tmpl.unk18 = 0x30;
        tmpl.unk19 = 0x40;
        tmpl.unk10 = 0x300;
        tmpl.unk1C = 30.0f;
        spawnNpcOfType(byteAnimatedDebrisNpcHandler, &tmpl, 2, 15);
    }
}

struct UnkHeavyBurstState {
    struct UnkHeavyBurstState *next;
    struct UnkHeavyBurstState *prev;
    s16 unk08;
    s16 unk0A;
    s16 unk0C;
    u8 pad0E[2];
    u16 unk10;
    u16 unk12;
    u8 pad14[8];
    s32 unk1C;
    f32 unk20;
    f32 unk24;
    s16 unk28;
    s16 unk2A;
    struct UnkColor4 color;
    Vec3f pos;
    f32 unk3C;
    f32 unk40;
    f32 unk44;
    f32 unk48;
    f32 unk4C;
    f32 unk50;
    f32 unk54;
    f32 unk58;
    f32 unk5C;
    f32 unk60;
    f32 unk64;
};

struct UnkHeavyBurstArgs {
    f32 *pos;
    f32 unk04;
    f32 unk08;
    f32 unk0C;
    f32 unk10;
    f32 unk14;
    f32 unk18;
    f32 unk1C;
    f32 unk20;
};

struct UnkHeavyBurstList {
    u8 pad00[0x20];
    struct UnkHeavyBurstState *head;
};

struct UnkHeavyBurstVis {
    void *unk00;
    u8 pad04[0x14];
    f32 unk18;
    f32 unk1C;
    f32 unk20;
    u8 pad24[0x24];
    struct UnkHeavyBurstList *unk48;
};

f32 cosf(f32);

s32 heavyRandomBurstNpcHandler(struct D_80130BB8_type *self, u16 msg, void *arg) {
    struct UnkHeavyBurstState *s = self->unk04;
    struct UnkHeavyBurstArgs *args;
    struct UnkHeavyBurstVis *vis;
    struct UnkCameraView *view;
    Vec3f d;
    f32 dt;
    f32 scale;

    switch (msg) {
        case 1:
            args = arg;
            s->unk10 = 0x301;
            s->color.r = 0xFF;
            s->color.g = 0xFF;
            s->color.b = 0xFF;
            s->color.a = 0xFF;
            s->unk0C = 0;
            s->unk0A = 0;
            s->unk08 = 0;
            s->unk2A = 0;
            s->unk28 = 0;
            s->unk1C = 0;
            s->unk3C = args->unk04;
            s->unk44 = args->unk10;
            s->unk12 = *(u16 *)(D_main_bss_80130C08 + 0x20);
            s->unk20 = 0.001f;
            s->unk24 = 0.001f;
            *(struct UnkVec3Struct *)s->pos = *(struct UnkVec3Struct *)args->pos;
            s->unk60 = 0.0f;
            s->unk40 = args->unk0C;
            s->unk58 = 1.0f;
            s->unk5C = 1.0f;
            s->unk54 = args->unk08 - args->unk04;
            s->unk50 = args->unk1C;
            s->unk48 = args->unk14;
            s->unk4C = args->unk18;
            s->unk64 = args->unk20;
            if (s->unk64 == 0.0f) {
                s->unk64 = 0.033333335f;
            }
            popNpcSlotFromTail(D_main_bss_80139560[10], self);
            return 1;
        case 2:
            break;
        case 3:
            dt = *(f32 *)arg;
            s->unk60 += s->unk40 * dt;
            if (s->unk60 < 1.0f) {
                s->unk58 = s->unk3C + (1.0f - cosf(s->unk60 * 3.1415927f * 0.5f)) * s->unk54 * (s->unk44 * 3.0f) *
                                          s->unk48;
                s->unk5C = s->unk3C + (1.0f - cosf(s->unk60 * 3.1415927f * 0.5f)) * s->unk54 * (s->unk44 * 0.25f) *
                                          s->unk4C;
                s->unk20 = s->unk58;
                if (s->unk20 < 0.001f) {
                    s->unk20 = 0.001f;
                }
                s->unk24 = s->unk5C;
                if (s->unk24 < 0.001f) {
                    s->unk24 = 0.001f;
                }
                if (s->unk60 > s->unk64) {
                    s->color.a = (1.0f - s->unk60) * (1.0f / s->unk64) * 255.0f;
                }
                if (s->unk50 > 0.0f) {
                    view = &D_main_bss_80138D1C->view;
                    d[0] = view->unk24 - s->pos[0];
                    d[1] = view->unk28 - s->pos[1];
                    d[2] = view->unk2C - s->pos[2];
                    s->pos[0] += d[0] * s->unk50 * dt;
                    s->pos[1] += d[1] * s->unk50 * dt;
                    s->pos[2] += d[2] * s->unk50 * dt;
                }
            } else {
                destroyNpcSlotByIndex(self->unk16);
                return 1;
            }
            break;
        case 4:
            vis = arg;
            // needed to match: a no-op branch here stops cse-skip-blocks from folding vis back into arg.
            // It is not a NULL check and emits no code: the original dereferences arg unconditionally for
            // msg 4, and so does this C.
            if (vis == NULL) {
                vis = NULL;
            }
            if (transformVec3ToNpcLocalWithScale(vis->unk00, 0, s->pos, (s->unk5C < s->unk58) ? s->unk58 : s->unk5C,
                                                 NULL)) {
                s->unk08 = (s->pos[0] - vis->unk18) * 256.0f;
                s->unk0A = (s->pos[1] - vis->unk1C) * 256.0f;
                s->unk0C = (s->pos[2] - vis->unk20) * 256.0f;
                s->next = vis->unk48->head;
                if (s->next != NULL) {
                    s->next->prev = s;
                }
                s->prev = NULL;
                ((struct UnkHeavyBurstVis *)arg)->unk48->head = s;
            }
            break;
    }
    return 1;
}

void buildNpcAnchoredCameraEffectTransform(u16 arg0, void *arg1, s32 arg2, f32 arg3) {
    Vec3f d;
    Vec3f c;
    Vec3f anchor;
    Mat4x3 mtx;
    struct UnkCameraObject *cam = D_main_bss_80138D1C;
    f32 (*m)[3] = getNpcContextField8(arg0);
    f32 len; // needed to match: also holds the first dot product
    f32 dotB;
    f32 dotC;

    d[0] = m[0][0] - cam->view.unk24;
    d[1] = m[0][1] - cam->view.unk28;
    d[2] = m[0][2] - cam->view.unk2C;
    len = vec3Length(d);
    if (len == 0.0f) {
        *(struct UnkVec3Struct *)arg1 = *(struct UnkVec3Struct *)m[0];
        return;
    }
    d[0] /= len;
    d[1] /= len;
    d[2] /= len;
    len = vec3Dot(m[1], d);
    dotB = vec3Dot(m[2], d);
    vec3Cross(c, m[2], m[1]);
    dotC = vec3Dot(c, d);
    transformLimbStrideAnchorsLocal(arg0, d, anchor);
    switch ((s16)((s16)rand() % 3)) {
        case 0:
            c[0] = ((rand() & 0x7F) - 64.0f) / (64.0f / (d[0] * 0.5f * arg3));
            c[1] = ((rand() & 0x7F) - 64.0f) / (64.0f / (d[1] * 0.5f * arg3));
            if (len >= 0.0f) {
                c[2] = d[2] * -0.5f * arg3;
            } else {
                c[2] = d[2] * 0.5f * arg3;
            }
            break;
        case 1:
            c[0] = ((rand() & 0x7F) - 64.0f) / (64.0f / (d[0] * 0.5f * arg3));
            if (dotB >= 0.0f) {
                c[1] = d[1] * -0.5f * arg3;
            } else {
                c[1] = d[1] * 0.5f * arg3;
            }
            c[2] = ((rand() & 0x7F) - 64.0f) / (64.0f / (d[2] * 0.5f * arg3));
            break;
        case 2:
            if (dotC >= 0.0f) {
                c[0] = d[0] * -0.5f * arg3;
            } else {
                c[0] = d[0] * 0.5f * arg3;
            }
            c[1] = ((rand() & 0x7F) - 64.0f) / (64.0f / (d[1] * 0.5f * arg3));
            c[2] = ((rand() & 0x7F) - 64.0f) / (64.0f / (d[2] * 0.5f * arg3));
            break;
    }
    c[0] = anchor[0] + c[0];
    c[1] = anchor[1] + c[1];
    c[2] = anchor[2] + c[2];
    if (arg2 != 0) {
        *(struct UnkVec3Struct *)arg2 = *(struct UnkVec3Struct *)c;
    }
    mat34CrossRowsAndCopyPos(mtx, m, 1.0f);
    transformVec3ByMat34(mtx, c, arg1);
}

void transformVec3ByMat34(Mat4x3, Vec3f, Vec3f);
void mat34CrossRowsAndCopyPos(Mat4x3, Mat4x3, f32);

void computeWalkerLimbStrideTargets(u16 arg0, Vec3f arg1, Vec3f arg2, Vec3f arg3, f32 arg4) {
    Vec3f stride;
    Vec3f anchor;
    Vec3f tmp;
    Mat4x3 mtx;

    mat34CrossRowsAndCopyPos(mtx, getNpcContextField8(arg0), 1.0f);
    transformLimbStrideAnchorsLocal(arg0, stride, anchor);
    tmp[0] = anchor[0] - stride[0] * 0.5f * arg4;
    tmp[1] = anchor[1] + stride[1] * 0.5f * arg4;
    tmp[2] = anchor[2] - stride[2] * 0.5f * arg4;
    transformVec3ByMat34(mtx, tmp, arg1);
    tmp[0] = anchor[0] + stride[0] * 0.5f * arg4;
    tmp[1] = anchor[1] + stride[1] * 0.5f * arg4;
    tmp[2] = anchor[2] - stride[2] * 0.5f * arg4;
    transformVec3ByMat34(mtx, tmp, tmp);
    arg2[0] = tmp[0] - arg1[0];
    arg2[1] = tmp[1] - arg1[1];
    arg2[2] = tmp[2] - arg1[2];
    tmp[0] = anchor[0] - stride[0] * 0.5f * arg4;
    tmp[1] = anchor[1] + stride[1] * 0.5f * arg4;
    tmp[2] = anchor[2] + stride[2] * 0.5f * arg4;
    transformVec3ByMat34(mtx, tmp, tmp);
    arg3[0] = tmp[0] - arg1[0];
    arg3[1] = tmp[1] - arg1[1];
    arg3[2] = tmp[2] - arg1[2];
}

struct UnkMotionNpc {
    u8 pad00[4];
    u16 unk04;
    u8 pad06[2];
    f32 *unk08;
};

extern s32 D_8010CA20;

static inline void extrapolateInline(f32 *src, s32 unused, struct UnkVec3Struct *dst, f32 t) {
    dst->x = src[0] - src[3] * t;
    dst->y = src[1] - src[4] * t;
    dst->z = src[2] - src[5] * t;
}

void extrapolateNpcPositionForCurrentMode(struct UnkMotionNpc *arg0) {
    Vec3f pos;
    Vec3f unusedTmp; // needed to match: unused local, gives the 0x40 frame
    f32 *src = arg0->unk08;
    f32 scale;

    if (src != NULL) {
        if (D_8010CA20 == 0) {
            extrapolateInline(src, 0, (struct UnkVec3Struct *)pos, 0.2f);
        } else {
            *(struct UnkVec3Struct *)pos = *(struct UnkVec3Struct *)src;
        }
        switch (arg0->unk04) {
            case 8:
            case 9:
                break;
            case 12:
                spawnRandomScaleColoredEffectFromCaller(pos, 0.4f, 0.8f, 0);
                break;
            case 10:
            case 11:
            case 13:
            case 14:
                spawnNpcType0xAFromTemplate(pos, 0.6f);
                break;
            default:
                scale = 0.2f;
                distanceAndDopplerNpcHelper(pos, 0.05f, scale);
                spawnNpcType0xAFromTemplate(pos, scale);
                break;
        }
    }
}

INCLUDE_RODATA("asm/nonmatchings/main/explosion_effects", D_main_8003D220);

INCLUDE_RODATA("asm/nonmatchings/main/explosion_effects", D_main_8003D224);

struct UnkGeneratorDatEntry {
    struct dat_item_header header;
    Vec3f pos; /* 0x10 */
};

struct UnkLevelDatView {
    struct dat_file_header *dat;
};

extern struct UnkLevelDatView D_main_bss_801375D8;
extern struct UnkColor4 D_main_8003D220;
extern struct UnkColor4 D_main_8003D224;

static inline f32 distanceFromCameraToPointInline(Vec3f arg0) {
    Vec3f delta;
    struct UnkCameraView *view = &D_main_bss_80138D1C->view;

    delta[0] = arg0[0] - view->unk24;
    delta[1] = arg0[1] - view->unk28;
    delta[2] = arg0[2] - view->unk2C;
    return vec3Length(delta);
}

void npcPowerGeneratorHandleDestruction(void) {
    Vec3f d;
    Vec3f cam;
    Vec3f fwd;
    Vec3f dir;
    u8 idx[16];
    struct UnkExplosionTemplate tmpl;
    struct UnkColor4 color0;
    struct UnkColor4 color1;
    Vec3f ep;
    Vec3f tpos;
    struct UnkCameraView *view;
    struct UnkGeneratorDatEntry *obj;
    f32 distSq;
    f32 dist;
    f32 len;
    f32 scale;
    f32 a;
    s32 i;
    s32 count;
    s32 found;
    u8 more;

    if (gCurrentLevel == 13 && D_main_bss_80130BA4 > D_main_bss_8013A8B4) {
        view = &D_main_bss_80138D1C->view;
        cam[0] = view->unk24;
        cam[1] = view->unk28;
        cam[2] = view->unk2C;
        fwd[0] = view->unk08;
        fwd[1] = view->unk14;
        fwd[2] = view->unk20;
        i = 0;
        found = 0;
        more = 1;
        while (more) {
            if ((u32)i >= D_main_bss_801375D8.dat->type2_count) {
                break;
            }
            obj = (struct UnkGeneratorDatEntry *)D_main_bss_801375D8.dat->type2_ptrs[i];
            d[0] = obj->pos[0] - cam[0];
            d[1] = obj->pos[1] - cam[1];
            d[2] = obj->pos[2] - cam[2];
            distSq = d[0] * d[0] + d[1] * d[1] + d[2] * d[2];
            if (distSq < 900.0f) {
                dist = sqrtfAsm(distSq);
                if (dist > 0.0f && vec3Dot(fwd, d) / dist >= 0.0f) {
                    idx[found] = i;
                    found++;
                }
            }
            i++;
        }
        if (found != 0) {
            color0 = D_main_8003D220;
            color1 = D_main_8003D224;
            obj = (struct UnkGeneratorDatEntry *)D_main_bss_801375D8.dat->type2_ptrs[idx[(s16)rand() % found]];
            scale = 0.2f;
            len = distanceFromCameraToPointInline(obj->pos);
            if (len > 4.0f) {
                len = 4.0f;
            }
            len /= 2.5f;
            scale = len * scale;
            if (len > 0.0f) {
                count = 12.0f / len;
            } else {
                count = 1;
            }
            if (count > 7) {
                count = 12;
            }
            ep[0] = obj->pos[0];
            ep[2] = obj->pos[2];
            ep[1] = wrapAngleToCyclicRange(ep[0], ep[2], D_main_bss_80138058, 0);
            tmpl.unk10 = 0xFFFF;
            tmpl.color0 = &color0;
            tmpl.color1 = &color1;
            tmpl.pos = tpos;
            tpos[1] = ep[1];
            for (i = 0; i < count; i++) {
                // needed to match: the do/while(0) splits cse1's block, so 64.0f/106.67f are loaded twice
                // at loop time; the larger loop keeps loop.c from hoisting the 0.001f below
                do {
                    tpos[0] = ep[0] + ((rand() & 0x7F) - 64.0f) / 106.666664f;
                } while (0);
                tpos[2] = ep[2] + ((rand() & 0x7F) - 64.0f) / 106.666664f;
                tmpl.scale = scale + ((rand() & 0x7F) - 64.0f) / 640.0f;
                if (tmpl.scale <= 0.0f) {
                    tmpl.scale = 0.001f;
                }
                spawnNpcOfType(explosionEffectNpcHandler, &tmpl, 1, 10);
            }
            spawnOrientedNpc(0x8002, (struct UnkVec3 *)ep, NULL, (s32)&color0, 0.4f, 1.3f, 0.4f, 0.5f);
            ep[1] -= 0.3f;
            distanceAndDopplerNpcHelper(ep, 0.2f, 0.4f);
            spawnMinimalRandomNpc(ep, 2.5f, D_main_bss_801398C0);
            if (rand() & 3) {
                composeRandomRotationMatrix(fwd, dir, 0.6f, 40, 0, 0);
                ep[0] += fwd[0];
                ep[1] += fwd[1];
                ep[2] += fwd[2];
                scaleVec3ByRandomRange(dir, 0.5f, 1.5f);
                a = -(((rand() & 0x7F) - 64.0f) * 0.015625f + 3.0f);
                spawnDebris1Npc((s32)ep, (s32)dir, 10.0f, a, ((rand() & 0x7F) - 64.0f) / 320.0f + 0.8f);
            }
            fwd[0] = fwd[1] = fwd[2] = 0.0f;
            play3DSoundEvent(0, (struct Unk3DVecCopy *)ep, (struct Unk3DVecCopy *)fwd, 18.0f, 0.5f, 0, 125, 90, 20);
            D_main_bss_8013A8B4 = D_main_bss_80130BA4 +
                                  (fabsfAsm(((rand() & 0x7F) - 64.0f) * 0.015625f) + 0.5f) / ((f32)found / 3.0f);
        } else {
            D_main_bss_8013A8B4 = D_main_bss_80130BA4;
        }
    }
}

u16 spawnDirectionalDebrisBurstAnchored(u16 arg0, f32 *arg1, s32 arg2, f32 arg3, f32 arg4, s32 arg5) {
    struct UnkBurstVariantTemplate tmpl;
    u16 idx;
    f32 a;
    f32 b;

    tmpl.unk00 = 5.0f;
    tmpl.pos = *(struct UnkVec3Struct *)arg1;
    tmpl.unk14 = -arg4;
    tmpl.unk10 = 0.0f;
    tmpl.unk18 = 0.0f;
    tmpl.unk1C = 0.0f;
    tmpl.unk20 = 0.0f;
    tmpl.unk24 = 0.0f;
    tmpl.unk28 = 1.0f;
    tmpl.unk2C = 1.0f;
    tmpl.unk30 = 0.0f;
    tmpl.unk34 = 0.0f;
    tmpl.unk38 = 0.025f;
    tmpl.unk3C = 30;
    tmpl.unk3E = 30;
    tmpl.unk40 = 10.0f;
    tmpl.unk44 = 0.0f;
    tmpl.unk48 = 0.0f;
    tmpl.unk4C = 0.5f;
    tmpl.unk50 = 0.0f;
    tmpl.unk54 = 0.05f;
    tmpl.unk58 = 1.0f;
    tmpl.unk5C = 0.0f;
    tmpl.unk64 = D_main_bss_80130C08 + 0x1C;
    tmpl.unk6C = 1;
    a = arg3 * 0.5f;
    b = arg3 * 3.0f * 0.5f;
    if (arg5 == 0) {
        s32 v;

        if (gCurrentLevel == 4) {
            v = D_main_bss_80130C04 + 0xC0;
        } else {
            v = D_main_bss_80130C04 + 0x80;
        }
        tmpl.unk68 = v;
        tmpl.unk6D = 0x10;
    } else {
        tmpl.unk68 = arg5;
        tmpl.unk6D = 0x10;
    }
    tmpl.unk70 = (u32)(a * 256.0f + 1.0f);
    tmpl.unk72 = (u32)(b * 256.0f + 1.0f);
    tmpl.unk74 = 5;
    tmpl.unk78 = 0x09000000;
    tmpl.unk7C = 3;
    idx = spawnRandomBurstNpcVariantWrapper(&tmpl);
    attachChildNpcByIndex(idx, &D_main_bss_8013A8C0);
    assignNpcTargetAndPosition(idx, arg0, arg2, 0);
    return idx;
}

struct UnkTrailSource {
    u8 pad00[0x24];
    Vec3f unk24;
};

struct UnkTrailTemplate {
    struct UnkTrailSource *unk00;
    s32 unk04;
    void *unk08;
    void *unk0C;
    f32 unk10;
    f32 unk14;
    f32 unk18;
    f32 unk1C;
    f32 unk20;
    f32 unk24;
    f32 unk28;
    s16 unk2C;
};

struct UnkMat43Copy {
    Mat4x3 m;
};

struct Vec4Struct {
    f32 x, y, z, w;
};

struct UnkWakeState {
    Mat4x3 m0;
    Mat4x3 m1;
    Vec3f unk60;
    Vec3f unk6C;
    struct D_main_bss_801394E8_type *mesh0;
    struct D_main_bss_801394E8_type *mesh1;
    Vec3f unk80;
    f32 unk8C;
    f32 unk90;
    f32 unk94;
    struct rgba color;
    f32 unk9C;
    f32 unkA0;
    f32 unkA4;
};

s32 npcWakeUpdate(struct D_80130BB8_type *self, u16 msg, void *arg) {
    struct UnkWakeState *s = self->unk04;
    struct UnkTrailTemplate *args;
    Vec3f side;
    Vec3f pos;
    Vec4f q0;
    Vec4f q1;
    Vec4f q2;
    u8 *color;
    f32 r;
    f32 dt;

    switch (msg) {
        case 1:
            args = arg;
            s->mesh0 = instantiateNamedMeshInstance((u8 *)"wake");
            applyFlagsToMeshTreeOrList((struct UnkMeshTree *)s->mesh0, NULL, 0x09010000, 0);
            s->mesh1 = instantiateNamedMeshInstance((u8 *)"wake");
            applyFlagsToMeshTreeOrList((struct UnkMeshTree *)s->mesh1, NULL, 0x09010000, 0);
            *(struct UnkMat43Copy *)s->m0 = *(struct UnkMat43Copy *)args->unk00;
            vec3Cross(side, s->m0[2], s->m0[1]);
            r = ((rand() & 0x7F) - 64.0f) / (64.0f / args->unk10);
            pos[0] = s->m0[0][0] + side[0] * r;
            pos[1] = s->m0[0][1] + side[1] * r;
            pos[2] = s->m0[0][2] + side[2] * r;
            spawnDirectionalDebrisBurstAnchored(args->unk2C, pos, args->unk04, args->unk24, args->unk28,
                                                (s32)args->unk0C);
            *(struct UnkVec3Struct *)s->unk60 = *(struct UnkVec3Struct *)s->m0[1];
            *(struct UnkVec3Struct *)s->unk6C = *(struct UnkVec3Struct *)s->m0[2];
            s->m0[0][0] -= side[0] * args->unk10;
            s->m0[0][1] -= side[1] * args->unk10;
            s->m0[0][2] -= side[2] * args->unk10;
            quatFromAxisAngle(q0, side, 5.0f);
            quatFromAxisAngle(q1, s->m0[1], args->unk1C);
            quatMultiply(q0, q1, q2);
            *(struct Vec4Struct *)q1 = *(struct Vec4Struct *)q2;
            quatFromAxisAngle(q2, s->m0[2], args->unk18);
            quatMultiply(q1, q2, q0);
            rotateVec3ByQuat(q0, s->m0[1], s->m0[1]);
            rotateVec3ByQuat(q0, s->m0[2], s->m0[2]);
            *(struct UnkMat43Copy *)s->m1 = *(struct UnkMat43Copy *)args->unk00;
            s->m1[0][0] += side[0] * args->unk10;
            s->m1[0][1] += side[1] * args->unk10;
            s->m1[0][2] += side[2] * args->unk10;
            quatFromAxisAngle(q0, side, 5.0f);
            quatFromAxisAngle(q1, s->m1[1], -args->unk1C);
            quatMultiply(q0, q1, q2);
            *(struct Vec4Struct *)q1 = *(struct Vec4Struct *)q2;
            quatFromAxisAngle(q2, s->m1[2], -args->unk18);
            quatMultiply(q1, q2, q0);
            rotateVec3ByQuat(q0, s->m1[1], s->m1[1]);
            rotateVec3ByQuat(q0, s->m1[2], s->m1[2]);
            s->color.r = ((u8 *)args->unk08)[0];
            s->color.g = ((u8 *)args->unk08)[1];
            s->color.b = ((u8 *)args->unk08)[2];
            s->color.a = 0xFF;
            applyRgbaTintToMeshVertices(s->mesh0, &s->color);
            applyRgbaTintToMeshVertices(s->mesh1, &s->color);
            s->unk9C = s->mesh0->object_entry->afloat_list[2];
            s->unk80[0] = 0.2f;
            s->unk80[1] = 0.2f;
            s->unk80[2] = args->unk14 * 0.2f;
            s->unk8C = 0.2f;
            s->unk90 = 0.2f;
            s->unk94 = args->unk14 * 0.4f;
            s->unkA4 = 0.0f;
            s->unkA0 = args->unk20;
            popNpcSlotFromTail(D_main_bss_80139560[10], self);
            return 1;
        case 2:
            releaseMeshAsset(s->mesh0);
            releaseMeshAsset(s->mesh1);
            return 1;
        case 3:
            dt = *(f32 *)arg;
            s->unkA4 += dt * s->unkA0;
            if (s->unkA4 < 1.0f) {
                s->color.a = 255.0f - s->unkA4 * 255.0f;
                applyRgbaTintToMeshVertices(s->mesh0, &s->color);
                applyRgbaTintToMeshVertices(s->mesh1, &s->color);
                s->unk80[0] += s->unk8C * dt * s->unkA0;
                s->unk80[1] += s->unk90 * dt * s->unkA0;
                s->unk80[2] += s->unk94 * dt * s->unkA0;
                s->m0[0][1] += dt * 0.2f;
                s->m1[0][1] += dt * 0.2f;
            } else {
                destroyNpcSlotByIndex(self->unk16);
                return 1;
            }
            break;
        case 4:
            mat34CrossRowsAndCopyPosPtr(s->mesh0->meshdef0[0].mtx, s->m0, s->unk80);
            addNpcToVisibilityBucket(*(struct UnkRenderCtx **)arg, s->mesh0, s->m0[0], s->unk9C);
            mat34CrossRowsAndCopyPosPtr(s->mesh1->meshdef0[0].mtx, s->m1, s->unk80);
            addNpcToVisibilityBucket(*(struct UnkRenderCtx **)arg, s->mesh1, s->m1[0], s->unk9C);
            break;
    }
    return 1;
}

INCLUDE_RODATA("asm/nonmatchings/main/explosion_effects", D_main_8003D2D4);

extern u8 D_main_800A0D70[];
s32 npcWakeUpdate(struct D_80130BB8_type *, u16, void *);
extern struct UnkColor4 D_main_8003D224;
extern struct UnkColor4 D_main_8003D2D4;

void spawnGatedDistanceEffectPair(s16 arg0, struct UnkTrailSource *arg1, f32 arg2, f32 arg3, f32 arg4, f32 arg5,
                                  f32 arg6, s32 arg7, f32 arg8) {
    struct UnkTrailTemplate tmpl;
    struct UnkExplosionTemplate etmpl;
    struct UnkColor4 color0;
    struct UnkColor4 color1;
    Vec3f pos;
    Vec3f delta;
    struct UnkCameraView *view;
    f32 dist;
    f32 scale;
    s32 count;
    s32 i;

    if (D_main_bss_8013A944 != 0 && !(D_main_bss_80130BA4 < D_main_bss_8013A8B8)) {
        D_main_bss_8013A8B8 = D_main_bss_80130BA4 + 0.13333334f;
        if (arg5 > 0.0f && vec3Length(arg1->unk24) > 0.0f) {
            if (isTerrainCellBlockedAtWorldXz(((f32 *)arg1)[0], ((f32 *)arg1)[2], D_main_bss_80138058) == 0) {
                tmpl.unk08 = tmpl.unk0C = D_main_bss_80139920;
            } else {
                tmpl.unk08 = D_main_800A0D70;
                tmpl.unk0C = NULL;
            }
            tmpl.unk00 = arg1;
            tmpl.unk14 = arg5;
            tmpl.unk18 = arg3;
            tmpl.unk2C = arg0;
            tmpl.unk1C = arg4;
            tmpl.unk04 = arg7;
            tmpl.unk10 = arg2 * 0.5f;
            tmpl.unk20 = 1.0f / arg6;
            tmpl.unk24 = arg8;
            tmpl.unk28 = 0.3f;
            spawnNpcOfType(npcWakeUpdate, &tmpl, 2, 15);
        }
        if (gCurrentLevel == 13) {
            color0 = D_main_8003D2D4;
            view = &D_main_bss_80138D1C->view;
            color1 = D_main_8003D224;
            delta[0] = ((f32 *)arg1)[0] - view->unk24;
            delta[1] = ((f32 *)arg1)[1] - view->unk28;
            delta[2] = ((f32 *)arg1)[2] - view->unk2C;
            dist = vec3Length(delta) / 2.5f;
            scale = dist * 0.05f;
            if (dist > 0.0f) {
                count = 7.0f / dist;
            } else {
                count = 1;
            }
            if (count > 7) {
                count = 7;
            }
            pos[0] = ((f32 *)arg1)[0];
            pos[2] = ((f32 *)arg1)[2];
            pos[1] = wrapAngleToCyclicRange(pos[0], pos[2], D_main_bss_80138058, 0);
            etmpl.pos = pos;
            etmpl.unk10 = 0xFFFF;
            etmpl.color0 = &color0;
            etmpl.color1 = &color1;
            for (i = 0; i < count; i++) {
                etmpl.scale = scale + ((rand() & 0x7F) - 64.0f) / 1280.0f;
                if (etmpl.scale <= 0.0f) {
                    etmpl.scale = 0.001f;
                }
                spawnNpcOfType(explosionEffectNpcHandler, &etmpl, 1, 10);
            }
            distanceAndDopplerNpcHelper(pos, 0.1f, 0.5f);
        }
    }
}

struct UnkParentParticleTemplate {
    f32 unk00;
    f32 unk04;
    s16 unk08;
    u8 pad0A[6];
};

s32 randomParticleWithParentNpcHandler(struct D_80130BB8_type *, u16, void *);

void spawnRandomParticleWithParent(s32 arg0, u16 arg1, f32 arg2, u8 arg3) {
    struct UnkParentParticleTemplate tmpl;

    if (arg0 != 0) {
        spawnRandomScaleColoredEffectFromCaller((void *)arg0, arg2, arg2 + arg2, 0);
    }
    if (arg3 != 0) {
        tmpl.unk00 = 0.6f;
        tmpl.unk08 = arg1;
        tmpl.unk04 = arg2;
        spawnNpcOfType(randomParticleWithParentNpcHandler, &tmpl, 4, 10);
    }
}

f32 distanceFromCameraToPoint(Vec3f arg0) {
    Vec3f delta;
    struct UnkCameraView *view = &D_main_bss_80138D1C->view;

    delta[0] = arg0[0] - view->unk24;
    delta[1] = arg0[1] - view->unk28;
    delta[2] = arg0[2] - view->unk2C;
    return vec3Length(delta);
}

struct UnkBurstTemplate {
    s32 unk00;
    f32 unk04;
    f32 unk08;
    f32 unk0C;
    f32 unk10;
    f32 unk14;
    f32 unk18;
    f32 unk1C;
    f32 unk20;
    s16 unk24;
};


static inline u16 spawnEffectNpcWithRampedScaleInline(s32 arg0, s16 arg1, f32 arg2, f32 arg3, f32 arg4, f32 arg5,
                                                      f32 arg6, f32 arg7, f32 arg8, f32 arg9) {
    struct UnkBurstTemplate tmpl;

    tmpl.unk00 = arg0;
    tmpl.unk0C = 1.0f;
    if (arg9 > 0.0f) {
        tmpl.unk0C = 1.0f / arg9;
    }
    tmpl.unk04 = arg2;
    tmpl.unk08 = arg3;
    tmpl.unk10 = arg4;
    tmpl.unk14 = arg5;
    tmpl.unk18 = arg6;
    tmpl.unk1C = arg7;
    tmpl.unk20 = arg8;
    tmpl.unk24 = arg1;
    return spawnNpcOfType(heavyRandomBurstNpcHandler, &tmpl, 1, 100);
}

u16 spawnEffectNpcWithRampedScale(s32 arg0, u16 arg1, f32 arg2, f32 arg3, f32 arg4) {
    return spawnEffectNpcWithRampedScaleInline(arg0, arg1, arg2, arg3, 1.3333334f, 1.0f, 1.0f, 3.0f, 0.5f, arg4);
}

u16 spawnEffectNpcWithRampedScaleExt(s32 arg0, s16 arg1, f32 arg2, f32 arg3, f32 arg4, f32 arg5, f32 arg6,
                                     f32 arg7, f32 arg8, f32 arg9) {
    return spawnEffectNpcWithRampedScaleInline(arg0, arg1, arg2, arg3, arg4, arg5, arg6, arg7, arg8, arg9);
}

void vec3ExtrapolateFirstOrder(f32 *arg0, s32 arg1, f32 *arg2, f32 arg3) {
    arg2[0] = arg0[0] - arg0[3] * arg3;
    arg2[1] = arg0[1] - arg0[4] * arg3;
    arg2[2] = arg0[2] - arg0[5] * arg3;
}


void buildNpcAnchoredCameraEffectTransformWrapper(u16 arg0, void *arg1, f32 arg2) {
    buildNpcAnchoredCameraEffectTransform(arg0, arg1, 0, arg2);
}

struct UnkWaterSprayTemplate {
    f32 *unk00; /* spray velocity */
    u8 pad04[0x18];
    u16 unk1C;
    u16 unk1E;
};

extern u8 D_main_bss_8013A944;
s32 npcWaterSprayUpdate(struct D_80130BB8_type *, u16, void *);

u16 spawnWaterSprayNpc(u16 arg0, f32 *arg1) {
    struct UnkWaterSprayTemplate tmpl;
    s32 ret;

    if (D_main_bss_8013A944 == 0) {
        ret = 0xFFFF;
    } else {
        tmpl.unk1C = arg0;
        tmpl.unk00 = arg1;
        tmpl.unk1E = 0;
        ret = spawnNpcOfType(npcWaterSprayUpdate, &tmpl, 1, getNpcContextByIndex(arg0)->unk19 + 1);
    }
    return ret;
}


extern f32 D_main_bss_80136FA8;

void spawnWaterSprayDebrisAndBurst(f32 *arg0, f32 arg1, f32 arg2, f32 arg3, f32 arg4, f32 arg5) {
    struct UnkWaterSprayTemplate2 tmpl;

    if (D_main_bss_8013A944 != 0) {
        tmpl.unk1C = 0xFFFF;
        tmpl.unk20[1] = arg3;
        tmpl.unk1E = 2;
        tmpl.unk04 = arg0;
        tmpl.unk20[0] = arg1;
        tmpl.unk20[2] = arg1;
        tmpl.unk00 = tmpl.unk20;
        tmpl.unk18 = arg4;
        tmpl.unk10 = 1.0f / arg5;
        tmpl.unk0C = arg2 - arg1;
        spawnNpcOfType(npcWaterSprayUpdate, &tmpl, 1, 15);
        spawnDistanceScaledDebrisBurst(arg0, arg2 * 0.75f, arg4 * 0.4f);
        tmpl.unk20[0] = arg0[0];
        tmpl.unk20[1] = (arg0[1] - D_main_bss_80136FA8) - 0.05f;
        tmpl.unk20[2] = arg0[2];
        spawnOrientedEffectIfBudgetOkAlt(tmpl.unk20, 0, 0, arg1 * 0.3f, arg2 * 0.6f, arg5 * 2.2f);
    }
}


void spawnSpeedGatedTrailEffect(s16 arg0, struct UnkTrailSource *arg1, f32 arg2, f32 arg3, f32 arg4, f32 arg5,
                                f32 arg6, s32 arg7, f32 arg8) {
    if (D_main_bss_8013A944 != 0 && arg5 > 0.0f && vec3Length(arg1->unk24) > 0.0f) {
        struct UnkTrailTemplate tmpl;

        tmpl.unk00 = arg1;
        tmpl.unk14 = arg5;
        tmpl.unk18 = arg3;
        tmpl.unk2C = arg0;
        tmpl.unk0C = 0;
        tmpl.unk1C = arg4;
        tmpl.unk04 = arg7;
        tmpl.unk08 = D_main_800A0D70;
        tmpl.unk10 = arg2 * 0.5f;
        tmpl.unk20 = 1.0f / arg6;
        tmpl.unk24 = arg8;
        tmpl.unk28 = 0.3f;
        spawnNpcOfType(npcWakeUpdate, &tmpl, 2, 15);
    }
}

void forwardToNpcGeneratorSpawn(u16 arg0, s32 arg1, f32 arg2) {
    u8 transform[0x10];

    buildNpcAnchoredCameraEffectTransform(arg0, transform, arg1, arg2);
}

/* func_main_80077AF0: the power generator (level.dat item type 74). Its spinning base / main transmitter / top, eight
 * coils ("cb_trns1".."cb_trns8", each with its own health and child NPC "cb1".."cb8") and an energy beam
 * ("engybeam"). Destroying all eight coils sets state 1: the parts spin down, two heavy-mech effects spawn debris
 * bursts (spawnDebrisBurstFromTemplate) and the NPC is removed once both are done. */

/* The level.dat item. */
struct PgTemplate {
    struct dat_item_header header;
    f32 pos[3];                         /* 0x10 */
    f32 rot[3];                         /* 0x1C */
    f32 scale[3];                       /* 0x28 */
    u8 pad34[0x5C - 0x34];
    char *meshName;                     /* 0x5C */
    u8 pad60[0x70 - 0x60];
    struct UnkObjectiveArgs objective;  /* 0x70: on destruction */
    s32 destroyOutOfRange;              /* 0x88 */
    s32 detail;                         /* 0x8C */
    s32 extraSlot;                      /* 0x90 */
    f32 spinSpeed;                      /* 0x94 */
};

struct PgVec3 {
    f32 x, y, z;
};

/* The context, 0x214 bytes (rs_malloc in message 1). */
struct PgCtx {
    Mat4x3 frame;                            /* 0x000: position, forward, up, velocity */
    struct D_main_bss_801394E8_type *mesh;   /* 0x030 */
    Mat4x3 beamMtx;                          /* 0x034: the "03" anchor of the beam */
    struct D_main_bss_801394E8_type *beam;   /* 0x064: "engybeam" */
    struct PgTemplate *tmpl;                 /* 0x068 */
    void *obj;                               /* 0x06C */
    struct meshdef0_inner *node[3];          /* 0x070: "base", "maintrns", "top_top" */
    struct meshdef0_inner *coilNode[8];      /* 0x07C */
    struct meshdef0 *joint[3];               /* 0x09C */
    struct meshdef0 *coilJoint[8];           /* 0x0A8 */
    f32 beamScale[3];                        /* 0x0C8 */
    s32 coilHealth[8];                       /* 0x0D4 */
    u16 coilSlot[8];                         /* 0x0F4 */
    u16 fx[2];                               /* 0x104: heavy-mech effects of state 1 */
    u16 debris[2];                           /* 0x108: the ones whose debris burst is pending */
    struct PgVec3 debrisPos[2];              /* 0x10C */
    u8 debrisDone;                           /* 0x124: counted by spawnDebrisBurstFromTemplate */
    u8 state;                                /* 0x125: 0 running, 1 destroyed */
    s16 coilsDown;                           /* 0x126 */
    f32 radius;                              /* 0x128 */
    f32 scale;                               /* 0x12C */
    f32 angleMain;                           /* 0x130 */
    f32 angleBase;                           /* 0x134 */
    f32 angleCoil;                           /* 0x138 */
    f32 t;                                   /* 0x13C: spin-down time */
    f32 ease;                                /* 0x140 */
    u16 slot144;                             /* 0x144 */
    u16 slot146;                             /* 0x146 */
    u16 slot148;                             /* 0x148 */
    u16 slot14A;                             /* 0x14A */
    s32 outOfRange;                          /* 0x14C */
    u8 audio[0x88];                          /* 0x150 */
    u8 audioActive;                          /* 0x1D8 */
    struct DatNode dat;                      /* 0x1DC */
};

/* Same layout as WdHeavyTmpl_7CEA0 in main/textured_effect_npcs.c. */
struct PgHeavyTmpl {
    u16 parent;
    u8 pad02[2];
    char *name;
    f32 unk08[3];
    f32 unk14;
    f32 unk18;
    f32 unk1C;
    f32 unk20;
    f32 unk24;
    f32 unk28;
    f32 unk2C;
};

struct PgTickMsg {
    f32 dt;
};

struct PgDrawMsg {
    struct UnkRenderCtx *renderCtx;
};

struct PgHitSrc {
    f32 pos[3];
    u8 pad0C[0x24 - 0xC];
    char *part;
};

struct PgHitMsg {
    u16 slot;
    u16 unk02;
    u16 unk04;
    u16 damage;
    struct PgHitSrc *src;
};

/* Message 15: a heavy-mech effect reports where its debris should burst. */
struct PgDebrisMsg {
    u16 slot;
    u8 pad02[2];
    struct PgVec3 pos;
};

void spawnNpcWithRandomRotation(f32 *);
int sprintf(char *, const char *, ...);
f32 quadraticEaseInOut(f32);
extern u8 D_main_bss_80130BA0;
extern u8 D_main_bss_80130B39;

/* Rebuilds a joint's matrix from its node: pivot, scale and rotation, then (after the caller's own rotation) the
 * translation. */
static inline void pgJointBegin(struct meshdef0 *m, f32 (*mtx)[3]) {
    clearVec4QuadStruct(mtx);
    if (m->flags & 1) {
        addVec3At0x24(mtx, -m->somevector0[0], -m->somevector0[1], -m->somevector0[2]);
    }
    if (m->flags & 2) {
        applyScaleToMat3x4(mtx, m->somevector1[0], m->somevector1[1], m->somevector1[2]);
    }
    if (m->flags & 4) {
        composeQuatToMat3x4(mtx, m->somequat0);
    }
}

static inline void pgJointEnd(struct meshdef0 *m, f32 (*mtx)[3]) {
    if ((m->flags & 9) == 9) {
        addVec3At0x24(mtx, m->somevector2[0] + m->somevector0[0], m->somevector2[1] + m->somevector0[1],
                      m->somevector2[2] + m->somevector0[2]);
    } else if ((m->flags & 9) == 8) {
        addVec3At0x24(mtx, m->somevector2[0], m->somevector2[1], m->somevector2[2]);
    } else if (m->flags & 1) {
        addVec3At0x24(mtx, m->somevector0[0], m->somevector0[1], m->somevector0[2]);
    }
}

static inline u8 pgIsAlive(struct PgCtx *ctx) {
    if (D_main_bss_80130B39 == 0) {
        return getNpcCurrentHealth(ctx->obj) > 0;
    }
    return 1;
}

/* Stack layout: block locals whose address is passed to a call keep their slot for the rest of the function (the
 * "cb_trns1" name at sp+0x28); those of a block that ends normally are freed and reused by later messages, which
 * is why message 1's template and texts sit in the inner block. */
s32 func_main_80077AF0(struct D_80130BB8_type *self, u16 msg, void *arg2) {
    struct PgCtx *ctx = (struct PgCtx *)self->unk04;

    switch (msg) {
    case 1:
        {
            struct PgTemplate *tmpl = arg2;
            char name[16];
            f32 inv;
            s32 i;

            ctx = rs_malloc(0x214, 0);
            self->unk04 = (void *)ctx;
            self->unk14 |= 0x100;
            ctx->tmpl = tmpl;
            ctx->mesh = (struct D_main_bss_801394E8_type *)walkMeshdef0List(tmpl->meshName);
            ctx->beam = (struct D_main_bss_801394E8_type *)walkMeshdef0List("engybeam");
            applyFlagsToMeshTreeOrList((struct UnkMeshTree *)ctx->beam, 0, 0x10000, 0);
            ctx->frame[0][0] = tmpl->pos[0];
            ctx->frame[0][1] = tmpl->pos[1];
            ctx->frame[0][2] = tmpl->pos[2];
            composeEulerRotationXYZ(ctx->frame, tmpl->rot[0], tmpl->rot[1], tmpl->rot[2]);
            ctx->frame[3][0] = ctx->frame[3][1] = ctx->frame[3][2] = 0.0f;
            inv = 1.0f / ctx->mesh->object_entry->afloat;
            ctx->scale = inv * tmpl->scale[0];
            initVec4TripletFromArgs(ctx->mesh->meshdef0[0].mtx, inv * tmpl->scale[0], inv * tmpl->scale[1],
                                    inv * tmpl->scale[2]);
            composeRotationMatrixSlot0(ctx->mesh->meshdef0[0].mtx, tmpl->rot[0]);
            composeRotationMatrixSlot1(ctx->mesh->meshdef0[0].mtx, tmpl->rot[1]);
            composeRotationMatrixSlot2(ctx->mesh->meshdef0[0].mtx, tmpl->rot[2]);
            addVec3At0x24(ctx->mesh->meshdef0[0].mtx, ctx->frame[0][0], ctx->frame[0][1], ctx->frame[0][2]);
            self->unk08 = (void *)ctx;
            self->unk0C = (u32)ctx->mesh;
            ctx->node[0] = (struct meshdef0_inner *)lookupHmtMaterialByName((struct UnkHmtOwner *)ctx->mesh, "base", (s32 *)&ctx->joint[0]);
            ctx->node[1] = (struct meshdef0_inner *)lookupHmtMaterialByName((struct UnkHmtOwner *)ctx->mesh, "maintrns", (s32 *)&ctx->joint[1]);
            ctx->node[2] = (struct meshdef0_inner *)lookupHmtMaterialByName((struct UnkHmtOwner *)ctx->mesh, "top_top", (s32 *)&ctx->joint[2]);
            strcpy(name, "cb_trns1");
            for (i = 0; i < 8; i++) {
                ctx->coilNode[i] =
                    (struct meshdef0_inner *)lookupHmtMaterialByName((struct UnkHmtOwner *)ctx->mesh, name, (s32 *)&ctx->coilJoint[i]);
                name[7]++;
            }
            strcpy(name, "cb1");
            for (i = 0; i < 8; i++) {
                ctx->coilSlot[i] = spawnInheritedNpcVariantC(self->unk16, name, NULL);
                name[2]++;
            }
            lookupHmtTextureByName(ctx->mesh, (u8 *)"03", 0, ctx->beamMtx[0], NULL, 0);
            ctx->beamMtx[2][0] = -ctx->beamMtx[2][0];
            ctx->beamMtx[2][1] = -ctx->beamMtx[2][1];
            ctx->beamMtx[2][2] = -ctx->beamMtx[2][2];
            ctx->beamScale[0] = ctx->scale * 1.8f;
            ctx->beamScale[1] = 1.5f;
            ctx->beamScale[2] = ctx->scale * 1.8f;
            ctx->slot148 = popNpcSlotFromTail(D_main_bss_80139560[tmpl->detail == 1 ? 7 : 9], self);
            if (tmpl->extraSlot != 0) {
                ctx->slot14A = popNpcSlotFromTail(D_main_bss_80139560[tmpl->detail == 1 ? 0xD : 0xC], self);
            } else {
                ctx->slot14A = 0xFFFF;
            }
            ctx->slot144 = popNpcSlotFromTail(D_main_bss_80139560[14], self);
            ctx->slot146 = popNpcSlotFromTail(
                D_main_bss_80139560[tmpl->detail == 1 ? 0x13 : tmpl->detail == 0 ? 0x14 : 0x15], self);
            ctx->radius = ctx->mesh->object_entry->afloat_list[2] * ctx->scale;
            ctx->angleMain = 0.0f;
            ctx->angleBase = 0.0f;
            ctx->angleCoil = 0.0f;
            ctx->t = 0.0f;
            ctx->ease = 0.0f;
            ctx->debrisDone = 0;
            ctx->coilsDown = 0;
            ctx->outOfRange = 0;
            ctx->debris[0] = ctx->debris[1] = ctx->fx[0] = ctx->fx[1] = 0xFFFF;
            ctx->audioActive = 1;
            play3DSoundEventVariant((void *)ctx->audio, (void *)ctx, (void *)ctx->frame[3], 14.0f, 0.6f, 7, 0x14, 1,
                                    0x7F, 0x3C);
            if (D_main_bss_80130B39 == 0) {
                createAndInitObject((struct UnkPooledObject **)&ctx->obj, 0, self,
                                    (void *)initSpawnedNpcHealthAndDetail, NULL);
            } else {
                ctx->state = 0;
                if (D_main_bss_80130BA0 != 0) {
                    struct PgHeavyTmpl ht;
                    char tag[4]; /* the coil's NPC name "cb<n>", filled in but never used */
                    char text[16];

                    for (i = 0; i < 7; i++) {
                        ctx->coilHealth[i] = -1;
                        tag[0] = 'c';
                        tag[1] = 'b';
                        tag[2] = i + '1';
                        tag[3] = 0;
                        spawnNpcWithRandomRotation((f32 *)&ht);
                        ht.unk18 = 0.0f;
                        sprintf(text, "cb_trns%d", i + 1);
                        spawnHeavyMechSubEffect((struct UnkHeavyMechTemplate *)&ht, (struct UnkHeavyMechSource *)self, text);
                        destroyNpcSlotByIndex(ctx->coilSlot[i]);
                        ctx->coilSlot[i] = 0xFFFF;
                    }
                    ctx->coilHealth[7] = 1;
                    ctx->coilsDown = 7;
                }
            }
            dispatchDatSubtypeByRandomIndex(&ctx->dat, (void *)ctx->mesh);
            return 1;
        }
    case 2:
        if (ctx->audioActive == 1) {
            ctx->audioActive = 0;
            factor5RemoveListNode((void *)ctx->audio);
        }
        if (D_main_bss_80130B39 == 0) {
            initActorRenderDescriptorIfUninit(ctx->obj, ctx->state == 1, (void *)ctx->tmpl, 0, &ctx->tmpl->objective);
            clearPendingAndDestroyChildNpc(&ctx->obj);
        }
        walkDatTreeAndCollectSubtypes(&ctx->dat, ctx->mesh);
        releaseMeshAsset(ctx->mesh);
        return 1;
    case 3:
        {
            f32 dt = ((struct PgTickMsg *)arg2)->dt;
            f32 d;

            npcPowerGeneratorHandleDestruction();
            switch (ctx->state) {
            case 0:
                d = ctx->tmpl->spinSpeed * dt * 30.0f;
                ctx->angleBase = floatModulo(ctx->angleBase + d, 360.0f);
                ctx->angleMain = floatModulo(ctx->angleMain - d, 360.0f);
                ctx->angleCoil = floatModulo(ctx->angleCoil + (d + d), 360.0f);
                break;
            case 1:
                {
                    f32 e;

                    ctx->t += dt / 1.5f;
                    if (ctx->t > 1.0f) {
                        ctx->t = 1.0f;
                    }
                    e = quadraticEaseInOut(ctx->t);
                    ctx->ease = e;
                    d = ctx->tmpl->spinSpeed * dt * 30.0f * (1.0f - e);
                    ctx->angleBase = floatModulo(ctx->angleBase + d, 360.0f);
                    ctx->angleMain = floatModulo(ctx->angleMain - d, 360.0f);
                    if (ctx->debris[0] != 0xFFFF) {
                        ctx->debrisPos[0].y -= 6.0f;
                        spawnDebrisBurstFromTemplate((struct UnkDebrisBurstOwner *)ctx, 0);
                    }
                    if (ctx->debris[1] != 0xFFFF) {
                        spawnDebrisBurstFromTemplate((struct UnkDebrisBurstOwner *)ctx, 1);
                    }
                    if (ctx->debrisDone == 2) {
                        destroyNpcSlotByIndex(self->unk16);
                        return 1;
                    }
                }
                break;
            }
            if (ctx->tmpl->destroyOutOfRange == 0 || isNpcWithinActiveReferenceRange(ctx->frame[0]) != 0) {
                ctx->outOfRange = 0;
            } else if (++ctx->outOfRange >= 0x15) {
                destroyNpcSlotByIndex(self->unk16);
                return 1;
            }
            if (ctx->dat.unk00 != 0xFF) {
                walkDatTreeAndScaleLeafByFloat(&ctx->dat, (s32)ctx->mesh, ((struct PgTickMsg *)arg2)->dt);
            }
            if (D_main_bss_80130B39 == 0) {
                destroyObjectOwnedNpcSlot(ctx->obj);
            }
            return 1;
        }
    case 4:
        {
            struct PgDrawMsg *draw = arg2;
            f32 scale[3];
            struct meshdef0 *m;
            f32 (*mtx)[3];
            s32 i;

            m = ctx->joint[0];
            mtx = ctx->node[0]->mtx;
            pgJointBegin(m, mtx);
            composeRotationMatrixSlot1(mtx, ctx->angleBase);
            pgJointEnd(m, mtx);
            m = ctx->joint[1];
            mtx = ctx->node[1]->mtx;
            pgJointBegin(m, mtx);
            composeRotationMatrixSlot1(mtx, ctx->angleMain);
            pgJointEnd(m, mtx);
            m = ctx->joint[2];
            mtx = ctx->node[2]->mtx;
            pgJointBegin(m, mtx);
            addVec3At0x24(mtx, 0.0f, ctx->ease + ctx->ease, 0.0f);
            pgJointEnd(m, mtx);
            for (i = 0; i < 8; i++) {
                if (ctx->coilHealth[i] > 0) {
                    m = ctx->coilJoint[i];
                    mtx = ctx->coilNode[i]->mtx;
                    pgJointBegin(m, mtx);
                    composeRotationMatrixSlot1(mtx, ctx->angleCoil);
                    pgJointEnd(m, mtx);
                }
            }
            mat34CrossRowsAndCopyPos(ctx->mesh->meshdef0[0].mtx, ctx->frame, ctx->scale);
            if (addNpcToVisibilityBucket(draw->renderCtx, ctx->mesh, ctx->frame[0], ctx->radius) != 0 &&
                ctx->dat.unk00 != 0xFF) {
                walkDatTreeAndVisitChildren(&ctx->dat, (void *)ctx->mesh, (void *)draw);
            }
            lookupHmtTextureByName(ctx->mesh, (u8 *)"03", 0, ctx->beamMtx[0], NULL, 0);
            ctx->beamMtx[2][0] = -ctx->beamMtx[2][0];
            ctx->beamMtx[2][1] = -ctx->beamMtx[2][1];
            ctx->beamMtx[2][2] = -ctx->beamMtx[2][2];
            scale[0] = ctx->beamScale[0] * (1.0f - ctx->ease);
            scale[1] = ctx->beamScale[1] * (1.0f - ctx->ease);
            scale[2] = ctx->beamScale[2] * (1.0f - ctx->ease);
            if (scale[1] > 0.0f) {
                mat34CrossRowsAndCopyPosPtr(ctx->beam->meshdef0[0].mtx, ctx->beamMtx, scale);
                addNpcToVisibilityBucket(draw->renderCtx, ctx->beam, ctx->beamMtx[0], ctx->radius);
            }
            for (i = 0; i < 2; i++) {
                if (ctx->fx[i] != 0xFFFF) {
                    slotDispatcherIter(ctx->fx[i], 0xE, arg2);
                }
            }
            if (ctx->audioActive != 0) {
                updateActive3DAudioSource((void *)ctx->audio, (void *)ctx, (void *)ctx->frame[3], 0x7F);
            }
        }
        return 1;
    case 5:
        {
            struct PgHitMsg *hit = arg2;
            struct PgHeavyTmpl ht;
            Mat4x3 m;
            char tag[4];
            s32 idx; /* declared before alive: both are spilled, and idx's stack slot comes first */
            s32 alive = pgIsAlive(ctx);

            if (alive == 1) {
                char *name;
                u8 c0;
                u8 c1;

                extrapolateNpcPositionForCurrentMode((struct UnkMotionNpc *)hit);
                if (hit->src != NULL && (name = hit->src->part) != NULL && (c0 = name[0]) == 'c' &&
                    (c1 = name[1]) == 'b' && name[2] == '_') {
                    u8 c7 = name[7];
                    idx = c7 - '1';

                    if (ctx->coilHealth[idx] > 0) {
                        play3DSoundEvent(0, (void *)ctx, (void *)ctx->frame[3], 24.0f, 0.4f, 0, 0x2A, 0x78, 0x3C);
                        if ((ctx->coilHealth[idx] -= hit->damage) <= 0) {
                            tag[0] = c0;
                            tag[1] = c1;
                            tag[2] = c7;
                            tag[3] = 0;
                            lookupHmtTextureByName(ctx->mesh, (u8 *)tag, 0, m[0], NULL, 0);
                            spawnOrientedNpc(2, (void *)m, NULL, 0, ctx->scale * 1.3f, ctx->scale * 1.9f, 0.8f,
                                             0.6f);
                            spawnOrientedNpc(2, (void *)m, NULL, 0, ctx->scale * 1.1f, ctx->scale + ctx->scale,
                                             0.8f, 0.5f);
                            spawnOrientedNpc(3, (void *)m, NULL, 0, ctx->scale * 0.9f, ctx->scale * 2.2f, 0.8f,
                                             0.45f);
                            spawnNpcType0xAFromTemplate((s32)m, ctx->scale * 4.0f);
                            play3DSoundEvent(0, (void *)ctx, (void *)ctx->frame[3], 24.0f, 0.6f, 0, 0x23, 0x7D, 0x50);
                            if (ctx->coilSlot[idx] != 0xFFFF) {
                                destroyNpcSlotByIndex(ctx->coilSlot[idx]);
                            }
                            ctx->coilSlot[idx] = 0xFFFF;
                            spawnNpcWithRandomRotation((f32 *)&ht);
                            ht.unk18 = 0.0f;
                            spawnHeavyMechSubEffect((struct UnkHeavyMechTemplate *)&ht, (struct UnkHeavyMechSource *)self, name);
                            if (++ctx->coilsDown == 8) {
                                ctx->state = alive;
                                spawnNpcWithRandomRotation((f32 *)&ht);
                                ht.unk20 = 0.0f;
                                ht.unk24 = 0.0f;
                                ht.unk28 = 0.0f;
                                ht.unk08[2] = 0.5f;
                                ht.unk08[0] = -0.5f;
                                ht.unk08[1] = -2.8f;
                                ht.unk14 = 2.4f;
                                ht.unk2C = 5.0f;
                                ht.unk18 = 2.5f;
                                ctx->fx[0] = spawnHeavyMechSubEffect((struct UnkHeavyMechTemplate *)&ht, (struct UnkHeavyMechSource *)self, "maintrns");
                                ht.unk08[2] = 0.9f;
                                ht.unk14 = 1.3f;
                                ht.unk08[0] = 0.2f;
                                ht.unk08[1] = 0.2f;
                                ht.unk2C = 45.0f;
                                ht.unk18 = 3.4f;
                                ctx->fx[1] = spawnHeavyMechSubEffect((struct UnkHeavyMechTemplate *)&ht, (struct UnkHeavyMechSource *)self, "base");
                                if (D_main_bss_80130B39 == 0) {
                                    unregisterAndFreeNpcSlot(ctx->slot146, self);
                                    unregisterAndFreeNpcSlot(ctx->slot148, self);
                                    if (ctx->slot14A != 0xFFFF) {
                                        unregisterAndFreeNpcSlot(ctx->slot14A, self);
                                    }
                                    popNpcSlotFromTail(D_main_bss_80139560[10], self);
                                    {
                                        struct PgTemplate *t = ctx->tmpl;

                                        datItemSetObjectiveBooleanCount(t->objective.v[2], t->objective.v[3],
                                                                        t->objective.v[0], t->objective.v[1],
                                                                        t->objective.v[4], ctx->tmpl->objective.v[5]);
                                    }
                                    tallyMidDetailObject(self);
                                    setObjectFlagBit4((void *)self);
                                }
                                if (ctx->audioActive == 1) {
                                    ctx->audioActive = 0;
                                    factor5RemoveListNode((void *)ctx->audio);
                                }
                            }
                        }
                    }
                } else {
                    play3DSoundEvent(0, (void *)ctx, (void *)ctx->frame[3], 18.0f, 0.4f, 0, 0x2A, 0x78, 0x3C);
                }
            }
            if (hit->slot != 0xFFFF) {
                destroyNpcSlotByIndex(hit->slot);
            }
            return 1;
        }
    case 15:
        {
            struct PgDebrisMsg *done = arg2;
            s32 i;

            for (i = 0; i < 2; i++) {
                if (ctx->fx[i] == done->slot) {
                    ctx->debris[i] = ctx->fx[i];
                    ctx->debrisPos[i] = done->pos;
                    done->slot = 0xFFFF;
                    return 1;
                }
            }
            return 1;
        }
    case 7:
        if (D_main_bss_80130B39 == 0) {
            dispatchSlotAction5IfActive((s32)self, arg2);
        }
        break;
    }
    return 1;
}

struct UnkDebrisBurstOwner {
    u8 pad000[0x104];
    u16 unk104[2];
    u16 unk108[2];
    Vec3f unk10C[2];
    u8 unk124;
};

float fabsf(float);


void spawnDebrisBurstFromTemplate(struct UnkDebrisBurstOwner *arg0, u8 arg1) {
    f32 *base;
    Vec3f pos;
    Vec3f dir;
    struct Struct3f up = { 0.0f, 1.0f, 0.0f };
    struct UnkColor4 color = { 0xFF, 0xFF, 0xFF, 0x80 };
    f32 a;
    f32 b;
    f32 c;
    u8 i;

    for (i = 0; i < 12; i++) {
        composeRandomRotationMatrix(pos, dir, 1.5f, 120, 0, 0);
        base = (f32 *)(arg1 * 12 + (s32)arg0 + 0x10C);
        pos[0] = base[0] + pos[0];
        pos[1] = base[1] + pos[1];
        pos[2] = base[2] + pos[2];
        scaleVec3ByRandomRange(dir, 2.0f, 4.0f);
        a = fabsfAsm(((rand() & 0x7F) - 64.0f) / 12.8f) + 12.0f;
        b = (fabsfAsm(((rand() & 0x7F) - 64.0f) * 0.0078125f) + 1.0f) * 3.0f + 6.0f;
        c = (fabsfAsm(((rand() & 0x7F) - 64.0f) / 320.0f) + 0.6f) * 1.5f;
        spawnDebris1Npc(pos, dir, a, b, c);
        if (i & 1) {
            composeRandomRotationMatrix(pos, dir, 5.0f, 120, 0, 0);
            scaleVec3ByRandomRange(pos, 0.25f, 1.5f);
            pos[0] = base[0] + pos[0];
            pos[1] = base[1] + pos[1];
            pos[2] = base[2] + pos[2];
            spawnNpcType0xAFromTemplate(pos, ((rand() & 0x7F) - 64.0f) * 0.0625f + 10.0f);
        }
    }
    spawnOrientedNpc(0, arg0->unk10C[arg1], (s32)&up, &color, 0.5f, 15.0f, 1.5f, 0.5f);
    spawnOrientedNpc(0, arg0->unk10C[arg1], (s32)&up, &color, 0.5f, 14.0f, 1.5f, 1.0f);
    spawnOrientedNpc(0, arg0->unk10C[arg1], (s32)&up, &color, 0.5f, 13.0f, 1.5f, 1.5f);
    spawnOrientedNpc(2, arg0->unk10C[arg1], (s32)&up, &color, 0.5f, 12.0f, 0.75f, 0.25f);
    destroyNpcSlotByIndex(arg0->unk108[arg1]);
    arg0->unk108[arg1] = 0xFFFF;
    arg0->unk104[arg1] = 0xFFFF;
    arg0->unk124++;
}

struct UnkSpawnedNpcStats {
    u8 pad00[0x6C];
    s32 unk6C[8];
    s32 unk8C;
};

struct UnkSpawnedNpcCtx {
    u8 pad000[0x68];
    struct UnkSpawnedNpcStats *unk68;
    void *unk6C;
    u8 pad070[0x64];
    s32 unkD4[8];
    u8 padF4[0x31];
    u8 unk125;
};

struct UnkSpawnedNpcOwner {
    u8 pad0[4];
    struct UnkSpawnedNpcCtx *unk4;
};

extern s32 D_main_bss_80137CE4;

void initSpawnedNpcHealthAndDetail(struct UnkSpawnedNpcOwner *arg0) {
    struct UnkSpawnedNpcCtx *ctx = arg0->unk4;
    s32 i;

    ctx->unk125 = 0;
    for (i = 0; i < 8; i++) {
        ctx->unkD4[i] = *(D_main_bss_80137CE4 + ctx->unk68->unk6C);
    }
    setNpcHealth(ctx->unk6C, ctx->unk68->unk6C, ctx->unk68);
    setObjectDetailLevel(ctx->unk6C, ctx->unk68->unk8C);
}

INCLUDE_ASM("asm/nonmatchings/main/explosion_effects", fake_func_80079278);
