#include "common.h"
#include "PR/ultratypes.h"
#include "common_types.h"
#include "main/1D000.h"
#include "main/3F160.h"
#include "textures.h"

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

u16 rand(void);
void spawnOrientedNpc(s32, f32 *, s32, struct UnkColor4 *, f32, f32, f32, f32);
f32 wrapAngleToCyclicRange(f32, f32, void *, s32);
u16 distanceAndDopplerNpcHelper(f32 *, f32, f32);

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
extern s32 D_main_bss_8013A8B4;
extern f32 D_main_bss_8013A8B8;
extern struct UnkSprayParticleSlot D_main_bss_8013A8C0;
extern struct UnkSprayParticleSlot D_main_bss_8013A8F0;
extern struct UnkSprayParticleSlot D_main_bss_8013A920;
extern u8 D_main_bss_8013A944;

char *strcpy(char *, const char *);
void load_hmt_and_hob(char *, s32, s32, s32);
struct UnkMeshRoot *walkMeshdef0List(char *);
u16 findTextureByName(char *);
s32 releaseTextureLutEntry(u16);
void *load_asset(char *);
void full_header_image_offset_convert(struct texture_entry *, u32);
u16 registerHmtTextureInTable(struct material_entry *, struct texture_entry *, u8);
void rs_free(void *);
void setMaterialFlagByIdInMeshTree(void *, u16, u16);
void releaseMeshAsset(void *);
u16 loadAssetIntoNewSlot(char *, char *);
void setPoolEntryPhaseAndMarkActive(u16, f32, s32);

INCLUDE_ASM("asm/nonmatchings/main/738F0", initWaterSprayParticles);

INCLUDE_RODATA("asm/nonmatchings/main/738F0", D_main_8003CF04);

INCLUDE_RODATA("asm/nonmatchings/main/738F0", D_main_8003CF10);

INCLUDE_RODATA("asm/nonmatchings/main/738F0", D_main_8003CF20);

INCLUDE_RODATA("asm/nonmatchings/main/738F0", D_main_8003CF38);

INCLUDE_RODATA("asm/nonmatchings/main/738F0", D_main_8003CF3C);

INCLUDE_RODATA("asm/nonmatchings/main/738F0", D_main_8003CF40);

INCLUDE_RODATA("asm/nonmatchings/main/738F0", D_main_8003CF44);

#if 0
// NON_MATCHING: score 1 - matches .text, blocked on rodata: the "wtrspray" literal (D_main_8003CF04) is also
// referenced by name from npcWaterSprayUpdate (still asm). Enabling this and adding
//   __asm__(".globl D_main_8003CF04\nD_main_8003CF04 = $LC1\n");
// after the function makes the object identical except for check_func's HI16/LO16 pairing artifact.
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
    load_hmt_and_hob("gnrc_stuff/wtrspray", 0, 0, 0);
    mesh = walkMeshdef0List("wtrspray");
    texId = findTextureByName("waterwhite_1");
    releaseTextureLutEntry(texId);
    img = load_asset("gnrc_stuff/wtrspray_ANM");
    mat.material_type = 1;
    mat.zero = 0;
    mat.alwaysa = 1;
    mat.misc_float = 1.0f;
    mat.one = 1.0f;
    strcpy(mat.material_name, "waterwhite_1");
    full_header_image_offset_convert(&img->ent, (u32)&img->ent);
    matId = registerHmtTextureInTable(&mat, &img->ent, 0);
    rs_free(img);
    setMaterialFlagByIdInMeshTree(mesh->unk1C->unk08, texId, matId);
    releaseMeshAsset(mesh);
    setPoolEntryPhaseAndMarkActive(loadAssetIntoNewSlot("waterwhite_1", "gnrc_stuff/wtrspray_ANM"), 12.0f, 0);
    D_main_bss_8013A944 = 1;
    D_main_bss_8013A8B4 = 0;
    D_main_bss_8013A8B8 = 0.0f;
}
#endif

INCLUDE_ASM("asm/nonmatchings/main/738F0", npcWaterSprayUpdate);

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
f32 distanceFromCameraToPoint(Vec3f);
u16 spawnRandomBurstNpcVariantWrapper(struct UnkBurstVariantTemplate *);
void attachChildNpcByIndex(u16, void *);

void assignNpcTargetAndPosition(u16, u16, s32, f32);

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

f32 vec3Dot(Vec3f, Vec3f);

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

INCLUDE_ASM("asm/nonmatchings/main/738F0", distanceAndDopplerNpcHelper);

#if 0
// NON_MATCHING: score 2 - only the lw of D_main_bss_80130C08 is one slot early (before li.s 0.025, target after); rodata order OK. Tried: every position of unk64 x unk38, struct/volatile/pointer forms of the load, float locals for the constants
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
    tmpl.unk3C = 360;
    tmpl.unk3E = 360;
    tmpl.unk10 = 0;
    tmpl.unk18 = 0;
    tmpl.unk1C = 0;
    tmpl.unk20 = 0;
    tmpl.unk24 = 0;
    tmpl.unk28 = 1.0f;
    tmpl.unk2C = 1.0f;
    tmpl.unk30 = 0;
    tmpl.unk34 = 0;
    tmpl.unk14 = -arg2;
    tmpl.unk64 = D_main_bss_80130C08 + 0x1E;
    tmpl.unk40 = 120.0f;
    tmpl.unk44 = 0;
    tmpl.unk48 = 0;
    tmpl.unk4C = 1.0f;
    tmpl.unk50 = 0;
    tmpl.unk54 = 0;
    tmpl.unk58 = 1.0f;
    tmpl.unk5C = 0;
    tmpl.unk38 = 0.025f;
    tmpl.unk6C = 1;
    tmpl.unk68 = D_main_bss_80130C04 + 0x100;
    tmpl.unk6D = 0x10;
    b = arg1 * 0.0005f;
    tmpl.unk70 = (u32)(arg1 * 3.0f * 0.5f * 256.0f + 1.0f);
    tmpl.unk72 = (u32)(b * 256.0f + 1.0f);
    tmpl.unk78 = 0x09000000;
    tmpl.unk74 = count;
    tmpl.unk7C = 11;
    idx = spawnRandomBurstNpcVariantWrapper(&tmpl);
    attachChildNpcByIndex(idx, &D_main_bss_8013A920);
    return idx;
}
#endif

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

// needed to match: a struct-typed alias, so the s->unk64 store before popNpcSlotFromTail stays above this load
extern struct { u16 v; } D_main_bss_80139574_s __asm__("D_main_bss_80139574");
extern u8 D_main_bss_8013A944;
s32 npcWaterSprayUpdate(struct D_80130BB8_type *, u16, void *);
void composeRandomRotationMatrix(Vec3f, Vec3f, f32, s32, s32, s32);
void scaleVec3ByRandomRange(Vec3f, f32, f32);
void orthonormalizeFrame(Mat4x3);
void vec3Cross(Vec3f, Vec3f, Vec3f);
f32 vec3Dot(Vec3f, Vec3f);
u8 transformVec3ToNpcLocalWithScale(void *, s32, void *, f32, f32 *);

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
            popNpcSlotFromTail(D_main_bss_80139574_s.v, self);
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

s32 explosionEffectNpcHandler(struct D_80130BB8_type *, u16, void *);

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
s32 isTerrainCellBlockedAtWorldXz(f32, f32, void *);
u16 spawnDestructionEffectBurst(f32 *, u16, f32, f32, f32, f32);
u16 spawnDistanceScaledDebrisBurst(f32 *, f32, f32);
void spawnMinimalRandomNpc(f32 *, f32, void *);
u16 getPlayerField2(s32);
void spawnStubMarkerNpc(f32, f32, f32, f32, s32);
void spawnDebris1Npc(f32 *, f32 *, f32, f32, f32);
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

s32 triggerObjectDestructionEffects(f32 *arg0, f32 *arg1, u16 arg2) {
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

INCLUDE_ASM("asm/nonmatchings/main/738F0", randomParticleWithParentNpcHandler);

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
s32 byteAnimatedDebrisNpcHandler(struct D_80130BB8_type *, u16, void *);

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

extern u16 D_main_bss_80139574;
f32 cosf(f32);
u8 transformVec3ToNpcLocalWithScale(void *, s32, void *, f32, f32 *);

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
            popNpcSlotFromTail(D_main_bss_80139574, self);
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
            // needed to match: a no-op branch here stops cse-skip-blocks from folding vis back into arg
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
void transformLimbStrideAnchorsLocal(u16, Vec3f, Vec3f);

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
void spawnRandomScaleColoredEffectFromCaller(s32, f32, f32, s32);
void spawnNpcType0xAFromTemplate(f32 *, f32);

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
                spawnRandomScaleColoredEffectFromCaller((s32)pos, 0.4f, 0.8f, 0);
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

INCLUDE_RODATA("asm/nonmatchings/main/738F0", D_main_8003D220);

INCLUDE_RODATA("asm/nonmatchings/main/738F0", D_main_8003D224);

INCLUDE_ASM("asm/nonmatchings/main/738F0", npcPowerGeneratorHandleDestruction);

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

INCLUDE_ASM("asm/nonmatchings/main/738F0", npcWakeUpdate);

INCLUDE_RODATA("asm/nonmatchings/main/738F0", D_main_8003D2D4);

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

void spawnRandomScaleColoredEffectFromCaller(s32, f32, f32, s32);
s32 randomParticleWithParentNpcHandler(struct D_80130BB8_type *, u16, void *);

void spawnRandomParticleWithParent(s32 arg0, s16 arg1, f32 arg2, u8 arg3) {
    struct UnkParentParticleTemplate tmpl;

    if (arg0 != 0) {
        spawnRandomScaleColoredEffectFromCaller(arg0, arg2, arg2 + arg2, 0);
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

s32 heavyRandomBurstNpcHandler(struct D_80130BB8_type *, u16, void *);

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

u16 spawnEffectNpcWithRampedScale(s32 arg0, s16 arg1, f32 arg2, f32 arg3, f32 arg4) {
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

void buildNpcAnchoredCameraEffectTransform(u16, void *, s32, f32);

void buildNpcAnchoredCameraEffectTransformWrapper(u16 arg0, void *arg1, f32 arg2) {
    buildNpcAnchoredCameraEffectTransform(arg0, arg1, 0, arg2);
}

struct UnkWaterSprayTemplate {
    s32 unk00;
    u8 pad04[0x18];
    u16 unk1C;
    u16 unk1E;
};

extern u8 D_main_bss_8013A944;
s32 npcWaterSprayUpdate(struct D_80130BB8_type *, u16, void *);

s32 spawnWaterSprayNpc(u16 arg0, s32 arg1) {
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
u16 spawnDistanceScaledDebrisBurst(f32 *, f32, f32);
void spawnOrientedEffectIfBudgetOkAlt(f32 *, s32, s32, f32, f32, f32);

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

INCLUDE_ASM("asm/nonmatchings/main/738F0", func_main_80077AF0);

struct UnkDebrisBurstOwner {
    u8 pad000[0x104];
    u16 unk104[2];
    u16 unk108[2];
    Vec3f unk10C[2];
    u8 unk124;
};

void composeRandomRotationMatrix(Vec3f, Vec3f, f32, s32, s32, s32);
void scaleVec3ByRandomRange(Vec3f, f32, f32);
float fabsf(float);
void destroyNpcSlotByIndex(u16);

static inline f32 fabsfAsm(f32 x) { f32 r; __asm__ volatile("abs.s %0,%1" : "=f"(r) : "f"(x)); return r; }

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
void setNpcHealth(void *, s32 *, struct UnkSpawnedNpcStats *);
void setObjectDetailLevel(void *, s32);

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

INCLUDE_ASM("asm/nonmatchings/main/738F0", fake_func_80079278);
