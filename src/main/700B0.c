#include "common.h"

#include "main/04030.h"
/* 1D000.h declares these two as void; they return the vector length. */
#define normalize_vector normalize_vector_hdr
#define vec3NormalizeInto vec3NormalizeInto_hdr
#include "main/1D000.h"
#undef normalize_vector
#undef vec3NormalizeInto
f32 normalize_vector(Vec3f);
f32 vec3NormalizeInto(Vec3f, Vec3f);
#include "main/3F160.h"
#include "main/700B0.h"

void rs_free(void *);

struct DatNode {
    u8 unk00;
    u8 unk01;
    s16 unk02;
    u8 unk04;
    u8 unk05;
    u8 unk06;
    u8 unk07;
    struct DatNode *unk08;
    void *unk0C;
    s16 unk10;
    s16 unk12;
    s16 unk14;
    u8 pad16[2];
    u16 unk18;
    u16 unk1A;
    u8 pad1C[8];
    f32 unk24;
    f32 unk28;
    f32 unk2C;
    s16 unk30;
    s16 unk32;
    struct UnkColor4b {
        u8 r, g, b, a;
    } unk34;
}; // size = 0x38

extern u8 D_main_bss_8013A898;
extern u8 *D_main_bss_8013A89C;
extern u16 D_main_800A0AA0[][4];

struct UnkBurstVec3 {
    f32 x, y, z;
};

struct UnkBurstVariantTemplate {
    f32 unk00;
    struct UnkBurstVec3 pos;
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
    void *unk64;
    s32 unk68;
    u8 unk6C;
    u8 unk6D;
    s16 unk6E;
    s16 unk70;
    s16 unk72;
    s16 unk74;
    s32 unk78;
    u16 unk7C;
};

extern s32 D_main_bss_80130C04;
extern u8 D_main_bss_80139870[];
void initNpcContextFromTransform(struct UnkBurstVariantTemplate *, void *, s32);
u16 spawnRandomBurstNpcVariantWrapper(struct UnkBurstVariantTemplate *);
void assignNpcTargetAndPosition(u16, u16, struct UnkBurstVec3 *, f32);

u16 spawnDestructionDebris(u16 arg0, void *arg1, f32 arg2, f32 arg3, f32 arg4) {
    struct UnkBurstVariantTemplate tmpl;
    struct UnkBurstVec3 target;
    u16 idx;
    f32 zero;

    initNpcContextFromTransform(&tmpl, arg1, 0);
    tmpl.unk64 = D_main_bss_80139870;
    tmpl.unk6C = 11;
    tmpl.unk6E = 0x1E00;
    tmpl.unk6D = 0x10;
    tmpl.unk68 = D_main_bss_80130C04 + 0x40;
    tmpl.unk7C |= 0x18;
    if (arg2 < 0.0f) {
        tmpl.unk6C = 20;
        arg2 = -arg2;
        tmpl.unk6E = 0;
        tmpl.unk68 = 0;
        tmpl.unk6D = 0;
        tmpl.unk7C &= ~0x10;
    }
    tmpl.unk70 = (u32)(arg4 * 0.125f * 256.0f);
    tmpl.unk72 = (u32)(arg4 / 6.0f * 256.0f);
    tmpl.unk3C = 0;
    tmpl.unk3E = 0;
    tmpl.unk40 = arg3;
    tmpl.unk4C = arg2;
    tmpl.unk58 = 1.0f;
    zero = 0.0f;
    tmpl.unk18 = zero;
    tmpl.unk10 = zero;
    tmpl.unk14 = zero;
    tmpl.unk38 = zero;
    tmpl.unk54 = 0.8f;
    tmpl.unk78 |= 0x09000000;
    idx = spawnRandomBurstNpcVariantWrapper(&tmpl);
    if (arg0 != 0xFFFF) {
        target.x = zero;
        target.z = zero;
        target.y = zero;
        assignNpcTargetAndPosition(idx, arg0, &target, zero);
    }
    return idx;
}

struct DebrisVec3 {
    f32 x, y, z;
};

struct Debris1Args {
    struct DebrisVec3 *pos;
    struct DebrisVec3 *vel;
    f32 unk08;
    f32 unk0C;
    f32 unk10;
};

struct DebrisMesh {
    u8 pad00[0x28];
    Mat4x3 mtx;
};

struct Debris1State {
    struct DebrisVec3 pos;
    struct DebrisVec3 fwd;
    struct DebrisVec3 up;
    struct DebrisVec3 vel;
    struct DebrisMesh *mesh;
    struct DebrisVec3 axis;
    f32 spin;
    f32 unk44;
    f32 unk48;
    f32 unk4C;
    f32 unk50;
    f32 unk54;
    f32 unk58;
    u16 unk5C;
};

struct DebrisGroundInfo {
    f32 unk00[3];
    Vec3f normal;
    u8 pad18[0x10];
};

struct DebrisVisArg {
    s32 unk00;
};

extern u16 D_main_bss_80139574;
extern u8 D_main_bss_80138058[];
void *walkMeshdef0List(char *);
void releaseMeshAsset(void *);
void addNpcToVisibilityBucket(s32, void *, Mat4x3, f32);
void mat34CrossRowsAndCopyPos(Mat4x3, void *, f32);
f32 wrapAngleToCyclicRange(f32, f32, void *, struct DebrisGroundInfo *);
s32 isTerrainCellBlockedAtWorldXz(f32, f32, s32);
void triggerObjectDestructionEffects(void *, void *, u16, s32);
void orthonormalizeFrame(void *);

INCLUDE_ASM("asm/nonmatchings/main/700B0", npcDebris1Update);

#if 0
// NON_MATCHING: score 16 - case 3 bounce: zero const/speed get $f4/$f6 swapped vs target, and fwd.x load scheduled after the fwd.z=0 store
s32 npcDebris1Update(struct D_80130BB8_type *self, u16 msg, void *arg) {
    struct Debris1State *s;
    struct DebrisVec3 n;
    struct DebrisGroundInfo ground;
    Vec4f q;
    f32 dt;
    f32 e;
    f32 speed;
    f32 d;
    f32 d2;
    f32 f;

    s = (struct Debris1State *)self->unk04;
    switch (msg) {
        case 1:
            s->pos = *((struct Debris1Args *)arg)->pos;
            s->vel = *((struct Debris1Args *)arg)->vel;
            s->fwd = s->vel;
            f = s->fwd.x;
            s->fwd.z = 0.0f;
            e = s->fwd.z;
            if (f == e) {
                s->fwd.x = e;
                s->fwd.y = e;
                s->fwd.z = 1.0f;
                s->spin = 360.0f;
            } else {
                s->spin = normalize_vector(&s->fwd.x) * 360.0f;
            }
            s->up.x = 0.0f;
            s->up.z = 0.0f;
            s->up.y = 1.0f;
            self->unk08 = (void *)s;
            s->axis.x = -s->vel.z;
            s->axis.y = 0.0f;
            s->axis.z = s->vel.x;
            if (s->axis.x == 0.0f && s->axis.z == 0.0f) {
                s->axis.x = 1.0f;
            }
            normalize_vector(&s->axis.x);
            s->unk50 = 0.0f;
            s->unk44 = 0.0f;
            s->unk4C = 4.0f;
            s->unk48 = 0.5f;
            s->unk54 = 2.0f;
            s->unk58 = ((struct Debris1Args *)arg)->unk10 * 0.05f;
            if (s->unk58 < 0.0f || !(rand() & 3)) {
                if (s->unk58 < 0.0f) {
                    ((struct Debris1Args *)arg)->unk10 = -((struct Debris1Args *)arg)->unk10;
                }
                s->unk4C = 0.0f;
                s->mesh = NULL;
                s->unk50 = 0.8f;
                s->unk54 *= 0.5f;
            } else {
                s->mesh = walkMeshdef0List("debris1");
            }
            popNpcSlotFromTail(D_main_bss_80139574, self);
            f = ((struct Debris1Args *)arg)->unk08;
            s->unk5C = spawnDestructionDebris(self->unk16, self->unk08, s->mesh == NULL ? -f : f, ((struct Debris1Args *)arg)->unk0C,
                                              ((struct Debris1Args *)arg)->unk10);
            break;
        case 2:
            if (s->mesh != NULL) {
                releaseMeshAsset(s->mesh);
            }
            return 1;
        case 3:
            dt = *(f32 *)arg;
            if (s->unk54 >= 0.0f) {
                s->unk54 -= dt;
                if (s->unk54 < 0.0f) {
                    destroyNpcSlotByIndex(self->unk16);
                    return 1;
                }
            }
            s->unk44 += dt;
            if (wrapAngleToCyclicRange(s->pos.x, s->pos.z, D_main_bss_80138058, &ground) < s->pos.y) {
                if (isTerrainCellBlockedAtWorldXz(s->pos.x, s->pos.z, 0) == 1) {
                    triggerObjectDestructionEffects(s, &s->fwd, 0xFFFF, 0);
                    s->unk54 = 0.0f;
                    break;
                }
                speed = vec3NormalizeInto(&n.x, &s->vel.x);
                d = n.x * ground.normal[0] + n.y * ground.normal[1] + n.z * ground.normal[2];
                d2 = d + d;
                e = 0.0f;
                if (d2 > e) {
                    if (s->unk44 < 0.25f && s->vel.x * s->vel.x + s->vel.z * s->vel.z < 0.2f * 0.2f) {
                        speed = e;
                    }
                    speed *= s->unk48;
                    s->unk44 = 0.0f;
                    if (speed < 0.01f) {
                        s->vel.x = s->vel.y = s->vel.z = s->unk44;
                    } else if (s->unk54 < (e = s->unk44) && e <= (s->unk54 += 1.0f)) {
                        s->unk54 = e;
                        break;
                    } else {
                        s->vel.x = (n.x - d2 * ground.normal[0]) * speed;
                        s->vel.y = (n.y - d2 * ground.normal[1]) * speed;
                        s->vel.z = (n.z - d2 * ground.normal[2]) * speed;
                    }
                }
            }
            s->pos.x += s->vel.x * dt;
            s->pos.y += s->vel.y * dt;
            s->pos.z += s->vel.z * dt;
            s->vel.y += s->unk4C * dt;
            s->vel.x -= s->vel.x * s->unk50 * dt;
            s->vel.y -= s->vel.y * s->unk50 * dt;
            s->vel.z -= s->vel.z * s->unk50 * dt;
            quatFromAxisAngle(q, &s->axis.x, s->spin * dt);
            n = s->fwd;
            rotateVec3ByQuat(q, &n.x, &s->fwd.x);
            n = s->up;
            rotateVec3ByQuat(q, &n.x, &s->up.x);
            orthonormalizeFrame(s);
            return 1;
        case 4:
            if (s->mesh != NULL) {
                mat34CrossRowsAndCopyPos(s->mesh->mtx, s, s->unk58);
                addNpcToVisibilityBucket(((struct DebrisVisArg *)arg)->unk00, s->mesh, (void *)s, 1.0f);
            }
            break;
    }
    return 1;
}
#endif

INCLUDE_RODATA("asm/nonmatchings/main/700B0", strShockSph);

INCLUDE_RODATA("asm/nonmatchings/main/700B0", strShockBig);

INCLUDE_RODATA("asm/nonmatchings/main/700B0", strShockSml);

struct UnkMtxBlock {
    Mat4x3 m;
};

struct UnkOrientedNpcArgs {
    struct UnkMtxBlock *frame;
    struct UnkColor4b *color;
    s32 flags;
    f32 unk0C;
    f32 unk10;
    f32 unk14;
};

struct UnkOrientedMesh {
    u8 pad00[0x28];
    Mat4x3 mtx;
    u8 unk58[0xC];
    s32 unk64;
};

struct UnkOrientedNpcState {
    struct UnkOrientedMesh *mesh;
    struct UnkMtxBlock frame;
    struct UnkColor4b color;
    s32 flags;
    f32 unk3C;
    f32 unk40;
    f32 unk44;
    f32 unk48;
    f32 unk4C;
    f32 unk50;
};

struct UnkVisBucketArg {
    s32 unk00;
};

extern char *D_main_800A0A90[];
extern u16 D_main_bss_80139574;
extern u16 D_main_bss_80139870_u16[] __asm__("D_main_bss_80139870");
extern u16 D_main_bss_80139900[];
struct UnkOrientedMesh *instantiateNamedMeshInstance(char *);

void applyRgbaTintToMeshVertices(struct UnkOrientedMesh *, struct UnkColor4b *);
void setMaterialFlagByIdInMeshTree(void *, u16, u16);
void mat34CrossRowsAndCopyPosPtr(Mat4x3, Mat4x3, Vec3f);
void mat3x4Multiply(Mat4x3, Mat4x3, Mat4x3);
void addNpcToVisibilityBucket(s32, void *, Mat4x3, f32);
f32 sinf(f32);

#define ONH_ARG ((struct UnkOrientedNpcArgs *)arg)

s32 orientedNpcHandler(struct D_80130BB8_type *self, u16 msg, void *arg) {
    struct UnkOrientedNpcState *s;
    struct UnkVisBucketArg *vis;
    Vec3f pos;
    Mat4x3 rot;
    f32 (*r)[3];
    f32 dt;
    f32 scale;

    s = (struct UnkOrientedNpcState *)self->unk04;
    switch (msg) {
        case 1:
            s->frame = *ONH_ARG->frame;
            self->unk08 = (void *)&s->frame;
            s->flags = ONH_ARG->flags;
            s->mesh = instantiateNamedMeshInstance(D_main_800A0A90[s->flags & 0xFF]);
            s->mesh->unk64 = (s->mesh->unk64 & 0xF03FFFFF) | 0x09000000;
            s->unk3C = ONH_ARG->unk0C;
            s->unk40 = ONH_ARG->unk10 - ONH_ARG->unk0C;
            s->unk44 = 1.0f;
            s->unk4C = 640.0f;
            s->unk50 = 0.0f;
            s->unk48 = 1.0f / ONH_ARG->unk14;
            if (ONH_ARG->color == NULL) {
                s->color.r = 0xFF;
                s->color.g = 0xFF;
                s->color.b = 0xFF;
            } else {
                s->color = *ONH_ARG->color;
            }
            popNpcSlotFromTail(D_main_bss_80139574, self);
            return 1;
        case 2:
            releaseMeshAsset(s->mesh);
            return 1;
        case 3:
            dt = *(f32 *)arg;
            s->unk44 -= dt * s->unk48;
            if (s->unk44 <= 0.0f) {
                destroyNpcSlotByIndex(self->unk16);
                return 1;
            }
            s->unk50 += s->unk4C * dt;
            break;
        case 4:
            vis = arg;
            s->color.a = s->unk44 * 255.0f;
            applyRgbaTintToMeshVertices(s->mesh, &s->color);
            if ((s->flags & 0xFF) == 2) {
                setMaterialFlagByIdInMeshTree(s->mesh->unk58, 0xFFFF,
                                              D_main_bss_80139870_u16[(s32)((1.0f - s->unk44) * 20.0f)]);
            } else if ((s->flags & 0xFF) == 3) {
                setMaterialFlagByIdInMeshTree(s->mesh->unk58, 0xFFFF,
                                              D_main_bss_80139900[(s32)((1.0f - s->unk44) * 6.0f)]);
            }
            if (!(s->flags & 0x8000)) {
                scale = s->unk3C + sinf((1.0f - s->unk44) * 3.1415927f * 0.5f) * s->unk40;
            } else if (s->unk44 > 0.5f) {
                scale = s->unk3C + sinf((1.0f - s->unk44) * 3.1415927f) * s->unk40;
            } else {
                scale = sinf((1.0f - s->unk44) * 3.1415927f) * (s->unk3C + s->unk40);
            }
            pos[0] = s->frame.m[3][0] * scale;
            pos[1] = s->frame.m[3][1] * scale;
            pos[2] = s->frame.m[3][2] * scale;
            mat34CrossRowsAndCopyPosPtr(s->mesh->mtx, s->frame.m, pos);
            r = rot;
            buildRotationMatrixSlot1(r, s->unk50);
            mat3x4Multiply(s->mesh->mtx, r, s->mesh->mtx);
            addNpcToVisibilityBucket(vis->unk00, s->mesh, s->frame.m, scale + scale);
            break;
    }
    return 1;
}

INCLUDE_ASM("asm/nonmatchings/main/700B0", multiEventTemplateNpcHandler);

s32 findNameTreeEntryIndexByName(void *, void *, s32 *);
void *rs_malloc(u32, u16);
extern struct UnkColor4b D_main_800A0B38[];
extern f32 D_main_800A0B84[];
extern s32 D_main_bss_80130B50;
extern u8 *D_main_bss_80130C08;

s32 walkDatTreeAndAllocSubtypeBuffers(struct DatNode *node, void *arg1, void *arg2, s32 arg3, s32 arg4, s32 arg5) {
    s32 idx;
    s32 count;
    f32 scale;

    count = findNameTreeEntryIndexByName(arg1, arg2, &idx);
    if (count > 0) {
        if ((count >= 2 || (arg3 & 0x80)) && arg4 < 0) {
            if (node->unk00 == 0xFF) {
                node->unk00 = 0x80;
                node->unk04 = 0;
                node->unk08 = rs_malloc(0x2A0, 0);
            }
            for (idx = 0; node->unk04 < 12 && idx < count; idx++, node->unk04++) {
                node->unk08[node->unk04].unk00 = 0xFF;
                walkDatTreeAndAllocSubtypeBuffers(&node->unk08[node->unk04], arg1, arg2, arg3 & ~0x80, idx, arg5);
            }
            return 1;
        }
        if (node->unk00 != 0xFF && (node->unk00 & 0x80)) {
            if (node->unk04 >= 12) {
                return 0;
            }
            node->unk04++;
            node = &node->unk08[node->unk04 - 1];
        }
        node->unk00 = arg3;
        node->unk01 = 0;
        node->unk02 = arg5;
        node->unk04 = idx;
        if (arg4 >= 0) {
            node->unk05 = arg4;
        } else {
            node->unk05 = 0;
        }
        node->unk18 = 0x301;
        node->unk06 = 0;
        node->unk32 = 0;
        node->unk30 = 0;
        node->unk24 = 45.0f;
        scale = D_main_800A0B84[arg3 & 0x1F];
        if (scale <= 0.5f) {
            node->unk28 = node->unk2C = scale * ((D_main_bss_80130B50 & 1) ? 1.1f : 1.3f);
        } else {
            node->unk28 = node->unk2C = scale;
        }
        node->unk34 = D_main_800A0B38[arg3 & 0x1F];
        node->unk1A = *(u16 *)(D_main_bss_80130C08 + 0x24);
    } else {
        node->unk00 = 0xFF;
    }
    return 0;
}

struct UnkDatMeshInfo {
    u8 pad00[0x18];
    s32 flags;
};

struct UnkDatMesh {
    u8 pad00[0x10];
    struct UnkDatMeshInfo *info;
};

s32 dispatchDatSubtypeByRandomIndex(struct DatNode *node, struct UnkDatMesh **mesh) {
    s32 ret;
    s32 rnd;
    s32 flags;

    ret = 0;
    rnd = rand() & 0x7FF;
    node->unk00 = 0xFF;
    flags = (*mesh)->info->flags;
    if (flags & 0xFFFFF) {
        if (flags & 1) {
            ret = (u8)walkDatTreeAndAllocSubtypeBuffers(node, mesh, "glwa", 0, -1, rnd);
        }
        if ((*mesh)->info->flags & 0x200) {
            ret |= (u8)walkDatTreeAndAllocSubtypeBuffers(node, mesh, "glwa", 11, -1, rnd);
        }
        if ((*mesh)->info->flags & 0x20) {
            ret |= (u8)walkDatTreeAndAllocSubtypeBuffers(node, mesh, "glwa", 5, -1, rnd);
        }
        if ((*mesh)->info->flags & 0x4000) {
            ret |= (u8)walkDatTreeAndAllocSubtypeBuffers(node, mesh, "glwa", 15, -1, rnd);
        }
        if ((*mesh)->info->flags & 0x2) {
            ret |= (u8)walkDatTreeAndAllocSubtypeBuffers(node, mesh, "glwb", 3, -1, rnd);
        }
        if ((*mesh)->info->flags & 0x400) {
            ret |= (u8)walkDatTreeAndAllocSubtypeBuffers(node, mesh, "glwb", 12, -1, rnd);
        }
        if ((*mesh)->info->flags & 0x4) {
            ret |= (u8)walkDatTreeAndAllocSubtypeBuffers(node, mesh, "glwa", 0x81, -1, rnd);
            ret |= (u8)walkDatTreeAndAllocSubtypeBuffers(node, mesh, "glwb", 0x81, -1, rnd);
            ret |= (u8)walkDatTreeAndAllocSubtypeBuffers(node, mesh, "glwc", 0x81, -1, rnd);
        }
        if ((*mesh)->info->flags & 0x8) {
            ret |= (u8)walkDatTreeAndAllocSubtypeBuffers(node, mesh, "glwa", 4, -1, rnd);
        }
        if ((*mesh)->info->flags & 0x10) {
            ret |= (u8)walkDatTreeAndAllocSubtypeBuffers(node, mesh, "glwa", 6, -1, rnd);
        }
        if ((*mesh)->info->flags & 0x40) {
            ret |= (u8)walkDatTreeAndAllocSubtypeBuffers(node, mesh, "glwa", 7, -1, rnd);
        }
        if ((*mesh)->info->flags & 0x80) {
            ret |= (u8)walkDatTreeAndAllocSubtypeBuffers(node, mesh, "glwb", 0, -1, rnd);
        }
        if ((*mesh)->info->flags & 0x100) {
            ret |= (u8)walkDatTreeAndAllocSubtypeBuffers(node, mesh, "glwa", 0x8A, -1, rnd);
            ret |= (u8)walkDatTreeAndAllocSubtypeBuffers(node, mesh, "glwb", 0xC9, -1, rnd);
        }
        if ((*mesh)->info->flags & 0x800) {
            ret |= (u8)walkDatTreeAndAllocSubtypeBuffers(node, mesh, "glwa", 12, -1, rnd);
        }
        if ((*mesh)->info->flags & 0x1000) {
            ret |= (u8)walkDatTreeAndAllocSubtypeBuffers(node, mesh, "glwa", 13, -1, rnd);
        }
        if ((*mesh)->info->flags & 0x2000) {
            ret |= (u8)walkDatTreeAndAllocSubtypeBuffers(node, mesh, "glwa", 14, -1, rnd);
        }
        if ((*mesh)->info->flags & 0x8000) {
            ret |= (u8)walkDatTreeAndAllocSubtypeBuffers(node, mesh, "glwa", 0x50, -1, rnd);
        }
        if ((*mesh)->info->flags & 0x10000) {
            ret |= (u8)walkDatTreeAndAllocSubtypeBuffers(node, mesh, "glwb", 2, -1, rnd);
            ret |= (u8)walkDatTreeAndAllocSubtypeBuffers(node, mesh, "glwa", 12, -1, rnd);
        }
        if ((*mesh)->info->flags & 0x20000) {
            ret |= (u8)walkDatTreeAndAllocSubtypeBuffers(node, mesh, "glwa", 0x11, -1, rnd);
        }
        if ((*mesh)->info->flags & 0x40000) {
            ret |= (u8)walkDatTreeAndAllocSubtypeBuffers(node, mesh, "glwa", 0x12, -1, rnd);
        }
        if ((*mesh)->info->flags & 0x80000) {
            ret |= (u8)walkDatTreeAndAllocSubtypeBuffers(node, mesh, "glwb", 0x12, -1, rnd);
        }
        return ret > 0;
    }
    return 0;
}

struct DatLink {
    struct DatLink *next;
    struct DatLink *prev;
};

struct UnkDatListOwner {
    u8 pad00[0x20];
    struct DatLink *unk20;
};

struct UnkDatCamera {
    u8 pad00[0x18];
    Vec3f pos;
    Vec3f dir;
    u8 pad30[0x18];
    struct UnkDatListOwner *unk48;
};

struct UnkDatAttachOwner {
    u8 pad00[8];
    u16 unk08;
};

extern void *D_main_bss_8013A8A0;
extern f32 D_main_800A0BD0[];
s32 computeNamedAttachPointTransform(void *, s32, s32, s32 *, void *, s32, s32);

void walkDatTreeAndVisitChildren(struct DatNode *node, struct UnkDatAttachOwner *arg1, struct UnkDatCamera *arg2) {
    Mat4x3 local;
    Vec3f n;
    Vec3f diff;
    s32 idx;
    f32 *mtx;
    f32 t;
    f32 k;
    struct DatLink *head;

    idx = node->unk04;
    if (node->unk00 & 0x80) {
        for (idx = 0; idx < node->unk04; idx++) {
            walkDatTreeAndVisitChildren(&node->unk08[idx], arg1, arg2);
        }
        return;
    }
    if (node->unk06 != 0) {
        mtx = (f32 *)((u8 *)D_main_bss_8013A8A0 + node->unk06 * 0x30);
    } else if ((arg1->unk08 & 0x20) && D_main_bss_8013A898 != 0) {
        node->unk06 = D_main_bss_8013A89C[--D_main_bss_8013A898];
        mtx = (f32 *)((u8 *)D_main_bss_8013A8A0 + node->unk06 * 0x30);
        computeNamedAttachPointTransform(arg1, 0, node->unk05, &idx, mtx, 0, 0);
    } else {
        mtx = local[0];
        computeNamedAttachPointTransform(arg1, 0, node->unk05, &idx, mtx, 0, 0);
    }
    diff[0] = mtx[0] - arg2->pos[0];
    diff[1] = mtx[1] - arg2->pos[1];
    diff[2] = mtx[2] - arg2->pos[2];
    vec3NormalizeInto(n, diff);
    t = -(mtx[3] * n[0] + mtx[4] * n[1] + mtx[5] * n[2]);
    if (!(node->unk00 & 0x40)) {
        t += 0.6f;
    } else {
        t += 0.95f;
    }
    if (t < 0.0f) {
        t = 0.0f;
    } else if (t > 1.0f) {
        t = 1.0f;
    }
    switch (node->unk01) {
        case 0:
            break;
        case 1:
            t *= (0x100 - node->unk02) * 0.00390625f;
            break;
        case 2:
            t = 0.0f;
            break;
        case 3:
            t *= node->unk02 * 0.00390625f;
            break;
    }
    node->unk34.a = D_main_800A0B38[node->unk00 & 0x1F].a * t;
    if (node->unk34.a < 4) {
        return;
    }
    t = n[0] * arg2->dir[0] + n[1] * arg2->dir[1] + n[2] * arg2->dir[2];
    node->unk24 = t * 180.0f;
    k = D_main_800A0BD0[node->unk00 & 0x1F];
    node->unk10 = (diff[0] - n[0] * k) * 256.0f;
    node->unk12 = (diff[1] - n[1] * k) * 256.0f;
    node->unk14 = (diff[2] - n[2] * k) * 256.0f;
    do {
        head = arg2->unk48->unk20;
        ((struct DatLink *)&node->unk08)->next = head;
        if (head != NULL) {
            head->prev = (struct DatLink *)&node->unk08;
        }
        ((struct DatLink *)&node->unk08)->prev = NULL;
        arg2->unk48->unk20 = (struct DatLink *)&node->unk08;
    } while (0);
}

INCLUDE_RODATA("asm/nonmatchings/main/700B0", strVYa4Hi);

INCLUDE_RODATA("asm/nonmatchings/main/700B0", strVYa2Hi);

INCLUDE_RODATA("asm/nonmatchings/main/700B0", strProbeDroid);

INCLUDE_RODATA("asm/nonmatchings/main/700B0", strVCrsHi);

INCLUDE_RODATA("asm/nonmatchings/main/700B0", strRTrPillar);

INCLUDE_RODATA("asm/nonmatchings/main/700B0", strBThcapHi);

INCLUDE_RODATA("asm/nonmatchings/main/700B0", strRBlkHi);

INCLUDE_RODATA("asm/nonmatchings/main/700B0", strBTspHi);

INCLUDE_RODATA("asm/nonmatchings/main/700B0", strBTrpHi);

INCLUDE_RODATA("asm/nonmatchings/main/700B0", strRaptor);

INCLUDE_RODATA("asm/nonmatchings/main/700B0", strRebTransport);

INCLUDE_RODATA("asm/nonmatchings/main/700B0", strWrldDvstr);

INCLUDE_RODATA("asm/nonmatchings/main/700B0", strVHlsHi);

INCLUDE_RODATA("asm/nonmatchings/main/700B0", strWaveskimmer);

INCLUDE_RODATA("asm/nonmatchings/main/700B0", strBPwrtranHi);

INCLUDE_RODATA("asm/nonmatchings/main/700B0", strBMedHi);

INCLUDE_RODATA("asm/nonmatchings/main/700B0", strBMe5Hi);

INCLUDE_RODATA("asm/nonmatchings/main/700B0", strIRfcHi);

INCLUDE_RODATA("asm/nonmatchings/main/700B0", strBGs2Hi);

INCLUDE_RODATA("asm/nonmatchings/main/700B0", strBGs1Hi);

INCLUDE_RODATA("asm/nonmatchings/main/700B0", strITrd2Hi);

INCLUDE_RODATA("asm/nonmatchings/main/700B0", strBKm7Hi);

INCLUDE_RODATA("asm/nonmatchings/main/700B0", strBKm6Hi);

INCLUDE_RODATA("asm/nonmatchings/main/700B0", strBKm5newHi);

INCLUDE_RODATA("asm/nonmatchings/main/700B0", strBKm4Hi);

INCLUDE_RODATA("asm/nonmatchings/main/700B0", strBKm3Hi);

INCLUDE_RODATA("asm/nonmatchings/main/700B0", strBKm2Hi);

INCLUDE_RODATA("asm/nonmatchings/main/700B0", strBKm1Hi);

INCLUDE_RODATA("asm/nonmatchings/main/700B0", strBTecHi);

INCLUDE_RODATA("asm/nonmatchings/main/700B0", strB20sbHi);

INCLUDE_RODATA("asm/nonmatchings/main/700B0", strBCr8Hi);

INCLUDE_RODATA("asm/nonmatchings/main/700B0", strBCr7Hi);

INCLUDE_RODATA("asm/nonmatchings/main/700B0", strBCr6Hi);

INCLUDE_RODATA("asm/nonmatchings/main/700B0", strBCr5Hi);

INCLUDE_RODATA("asm/nonmatchings/main/700B0", strBCr4Hi);

INCLUDE_RODATA("asm/nonmatchings/main/700B0", strBCr2Hi);

INCLUDE_RODATA("asm/nonmatchings/main/700B0", strBLrsp);

INCLUDE_RODATA("asm/nonmatchings/main/700B0", strImpShuttle);

INCLUDE_RODATA("asm/nonmatchings/main/700B0", strILndHi);

INCLUDE_RODATA("asm/nonmatchings/main/700B0", strILtsrcHi);

struct UnkSfxQuad {
    s32 unk00;
    s32 unk04;
    s32 unk08;
    u8 pad0C[8];
    s16 st[4][2];
    u8 col[4][4];
}; // size = 0x34

struct UnkSfxRoot {
    s32 unk00;
    s32 unk04;
    s32 unk08;
    s32 unk0C;
    void *unk10;
    s32 unk14;
    u8 pad18[4];
    Mat4x3 unk1C;
    s32 unk4C;
    s32 unk50;
    s32 unk54;
    s32 unk58;
    s32 unk5C;
    s32 unk60;
    s32 unk64;
    s32 unk68;
    void *unk6C;
    s32 unk70;
    s32 unk74;
    u8 pad78[0x30];
    s32 unkA8;
    s32 unkAC;
    void *unkB0;
    s32 unkB4;
    struct UnkSfxQuad quads[7];
};

struct UnkSfxMeshFlag {
    char *name;
    s32 flags;
};

struct UnkSfxMesh {
    u8 pad00[0x10];
    struct UnkSfxMeshSub {
        u8 pad00[0x18];
        s32 unk18;
    } *unk10;
};

extern struct UnkSfxRoot D_main_8013A670;
extern struct UnkSfxMeshFlag D_main_800A0C1C[];
extern void *D_main_bss_8013A8A0;
extern s32 gCurrentLevel;
extern u8 D_main_bss_80130B63;
extern s32 D_main_bss_8013A894;
void load_hmt_and_hob(char *, s32, s32, s32);
u8 isHobObjectLoaded(char *);
void *walkMeshdef0List(char *);

s32 clearStructPair2C30(void *);

void loadSfxAsset(void) {
    struct UnkSfxQuad *q;
    s32 v;
    struct UnkSfxMesh **m;
    s32 i;

    load_hmt_and_hob("gnrc_stuff/sfx", 0, 0, 0);
    D_main_8013A670.unk0C = 0;
    D_main_8013A670.unk08 = 0;
    D_main_8013A670.unk04 = 0;
    D_main_8013A670.unk00 = 0;
    D_main_8013A670.unk10 = &D_main_8013A670.unk4C;
    D_main_8013A670.unk14 = 0;
    clearVec4QuadStruct(D_main_8013A670.unk1C);
    D_main_8013A670.unk58 = 0x100000;
    D_main_8013A670.unk50 = 0;
    D_main_8013A670.unk4C = 0;
    D_main_8013A670.unk54 = 0;
    D_main_8013A670.unk68 = 0;
    D_main_8013A670.unk5C = 0;
    D_main_8013A670.unk60 = 0;
    D_main_8013A670.unk64 = 0;
    D_main_8013A670.unk6C = &D_main_8013A670.unkA8;
    D_main_8013A670.unk70 = 0;
    D_main_8013A670.unk74 = 0;
    clearStructPair2C30(&D_main_8013A670.unk4C);
    D_main_8013A670.unkAC = 0;
    D_main_8013A670.unkA8 = 0;
    D_main_8013A670.unkB0 = D_main_8013A670.quads;
    q = D_main_8013A670.unkB0;
    D_main_8013A670.unkB4 = 0;
    v = *(u16 *)(D_main_bss_80130C08 + 0x22) << 16;
    for (i = 0; i < 7; i++) {
        q->unk00 = 0x9E;
        q->unk04 = 0x0D0C9005;
        q->unk08 = v;
        q->st[0][0] = q->st[3][0] = 0;
        q->st[0][1] = q->st[1][1] = ((7 - i) << 12) / 7;
        q->st[2][1] = q->st[3][1] = ((6 - i) << 12) / 7;
        q->st[1][0] = q->st[2][0] = 0x1000;
        q->col[0][0] = 0xFF;
        q->col[0][1] = 0xFF;
        q->col[0][2] = 0xFF;
        q->col[0][3] = 0xFF;
        q->col[1][0] = 0xFF;
        q->col[1][1] = 0xFF;
        q->col[1][2] = 0xFF;
        q->col[1][3] = 0xFF;
        q->col[2][0] = 0xFF;
        q->col[2][1] = 0xFF;
        q->col[2][2] = 0xFF;
        q->col[2][3] = 0xFF;
        q->col[3][0] = 0xFF;
        q->col[3][1] = 0xFF;
        q->col[3][2] = 0xFF;
        q->col[3][3] = 0xFF;
        q++;
    }
    D_main_bss_8013A894 = 0;
    for (i = 0; D_main_800A0C1C[i].name != NULL; i++) {
        if (isHobObjectLoaded(D_main_800A0C1C[i].name)) {
            m = walkMeshdef0List(D_main_800A0C1C[i].name);
            (*m)->unk10->unk18 |= D_main_800A0C1C[i].flags;
            releaseMeshAsset(m);
        }
    }
    if (D_main_bss_80130B63 != 0) {
        D_main_bss_8013A898 = 0xFF;
    } else {
        switch (gCurrentLevel) {
            case 0:
            case 4:
            case 9:
            case 10:
                D_main_bss_8013A898 = 0xAA;
                break;
            default:
                D_main_bss_8013A898 = 0;
                break;
        }
    }
    if (D_main_bss_8013A898 != 0) {
        D_main_bss_8013A89C = rs_malloc(D_main_bss_8013A898, 0);
        D_main_bss_8013A8A0 = rs_malloc(D_main_bss_8013A898 * 0x30, 0);
        for (i = 0; i < D_main_bss_8013A898; i++) {
            D_main_bss_8013A89C[i] = i;
        }
    }
}

void composeRandomRotationMatrix(Vec3f arg0, Vec3f arg1, f32 arg2, s32 arg3, s32 arg4, s32 arg5) {
    Mat4x3 m;

    buildRotationMatrixSlot0(m, arg3 != 0 ? (f32)((s16)rand() % arg3) : 0.0f);
    composeRotationMatrixSlot1(m, (s16)rand());
    if (arg4 != 0) {
        composeRotationMatrixSlot0(m, arg4);
    }
    if (arg5 != 0) {
        composeRotationMatrixSlot1(m, arg5);
    }
    arg1[0] = -m[0][1];
    arg1[1] = -m[1][1];
    arg1[2] = -m[2][1];
    arg0[0] = arg1[0] * arg2;
    arg0[1] = arg1[1] * arg2;
    arg0[2] = arg1[2] * arg2;
}

void composeRandomRotationMatrixVariant(Vec3f arg0, Vec3f arg1, f32 arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6) {
    Mat4x3 m;

    buildRotationMatrixSlot0(m, arg3 != 0 ? arg4 + (s16)rand() % arg3 : arg4);
    composeRotationMatrixSlot1(m, (s16)rand());
    if (arg5 != 0) {
        composeRotationMatrixSlot0(m, arg5);
    }
    if (arg6 != 0) {
        composeRotationMatrixSlot1(m, arg6);
    }
    arg1[0] = -m[0][1];
    arg1[1] = -m[1][1];
    arg1[2] = -m[2][1];
    arg0[0] = arg1[0] * arg2;
    arg0[1] = arg1[1] * arg2;
    arg0[2] = arg1[2] * arg2;
}

void scaleVec3ByRandomRange(Vec3f arg0, f32 arg1, f32 arg2) {
    f32 temp_fv0;

    temp_fv0 = (((rand() % 4096) * (arg2 - arg1)) / 4095.0f) + arg1;
    arg0[0] *= temp_fv0;
    arg0[1] *= temp_fv0;
    arg0[2] *= temp_fv0;
}

struct UnkDebris1Template {
    s32 unk00;
    s32 unk04;
    f32 unk08;
    f32 unk0C;
    f32 unk10;
    u8 pad14[4];
};

extern u8 D_main_bss_80130B63;
u32 findLargestFreeHeapChunk(void);
s32 npcDebris1Update(struct D_80130BB8_type *, u16, void *);

void spawnDebris1Npc(s32 arg0, s32 arg1, f32 arg2, f32 arg3, f32 arg4) {
    struct UnkDebris1Template tmpl;

    if (D_main_bss_80130B63 != 0 || findLargestFreeHeapChunk() >= 15000) {
        tmpl.unk00 = arg0;
        tmpl.unk04 = arg1;
        tmpl.unk10 = arg3;
        tmpl.unk0C = arg2;
        tmpl.unk08 = arg4;
        spawnNpcOfType(npcDebris1Update, &tmpl, 1, 15);
    }
}

struct UnkOrientedNpcTemplate {
    s32 unk00;
    s32 unk04;
    s32 unk08;
    f32 unk0C;
    f32 unk10;
    f32 unk14;
};

struct UnkVec3 {
    f32 x, y, z;
};

struct UnkOrientFrame {
    struct UnkVec3 pos;
    struct UnkVec3 side;
    struct UnkVec3 up;
    struct UnkVec3 scale;
};

s32 countDisplayListChunks(void);
s32 orientedNpcHandler(struct D_80130BB8_type *, u16, void *);
void orthonormalizeFrame(void *);

INCLUDE_ASM("asm/nonmatchings/main/700B0", spawnOrientedEffectIfBudgetOk);

#if 0
// NON_MATCHING: score 6 - 1e-4 constant gets $f2 and is stored in the jal delay slot instead of $f0 stored first
void spawnOrientedEffectIfBudgetOk(struct UnkVec3 *pos, struct UnkVec3 *up, s32 arg2, f32 arg3, f32 arg4) {
    struct UnkOrientFrame frame;
    struct UnkOrientedNpcTemplate tmpl;
    struct UnkOrientFrame *fp;

    frame.pos = *pos;
    if (up != NULL) {
        frame.up = *up;
    } else {
        frame.up.x = 0.0f;
        frame.up.z = 0.0f;
        frame.up.y = 1.0f;
    }
    frame.side.x = 1.0f - frame.up.x;
    frame.side.y = 1.0f - frame.up.y;
    frame.side.z = 1.0f - frame.up.z;
    frame.scale.z = 1.0f;
    frame.scale.y = 1.0f;
    frame.scale.x = 1.0f;
    orthonormalizeFrame(&frame);
    fp = &frame;
    if (D_main_bss_80130B63 != 0 || (findLargestFreeHeapChunk() >= 15000 && countDisplayListChunks() >= 20000)) {
        tmpl.unk14 = arg4;
        tmpl.unk0C = 0.0001f;
        tmpl.unk00 = (s32)fp;
        tmpl.unk04 = arg2;
        tmpl.unk08 = 0;
        tmpl.unk10 = arg3;
        spawnNpcOfType(orientedNpcHandler, &tmpl, 1, 15);
    }
}
#endif

void spawnOrientedEffectIfBudgetOkAlt(struct UnkVec3 *pos, struct UnkVec3 *up, s32 arg2, f32 arg3, f32 arg4, f32 arg5) {
    struct UnkOrientFrame frame;
    struct UnkOrientedNpcTemplate tmpl;
    struct UnkOrientFrame *fp;

    frame.pos = *pos;
    if (up != NULL) {
        frame.up = *up;
    } else {
        frame.up.x = 0.0f;
        frame.up.z = 0.0f;
        frame.up.y = 1.0f;
    }
    frame.side.x = 1.0f - frame.up.x;
    frame.side.y = 1.0f - frame.up.y;
    frame.side.z = 1.0f - frame.up.z;
    frame.scale.z = 1.0f;
    frame.scale.y = 1.0f;
    frame.scale.x = 1.0f;
    orthonormalizeFrame(&frame);
    fp = &frame;
    if (D_main_bss_80130B63 != 0 || (findLargestFreeHeapChunk() >= 15000 && countDisplayListChunks() >= 20000)) {
        tmpl.unk10 = arg4;
        tmpl.unk00 = (s32)fp;
        tmpl.unk04 = arg2;
        tmpl.unk08 = 0;
        tmpl.unk0C = arg3;
        tmpl.unk14 = arg5;
        spawnNpcOfType(orientedNpcHandler, &tmpl, 1, 15);
    }
}

void spawnOrientedNpc(s32 arg0, struct UnkVec3 *pos, struct UnkVec3 *up, s32 arg3, f32 arg4, f32 arg5, f32 arg6, f32 arg7) {
    struct UnkOrientFrame frame;
    struct UnkOrientedNpcTemplate tmpl;
    struct UnkOrientFrame *fp;

    frame.pos = *pos;
    if (up != NULL) {
        frame.up = *up;
    } else {
        frame.up.x = 0.0f;
        frame.up.z = 0.0f;
        frame.up.y = 1.0f;
    }
    frame.side.x = 1.0f - frame.up.x;
    frame.scale.y = arg6;
    frame.side.y = 1.0f - frame.up.y;
    frame.side.z = 1.0f - frame.up.z;
    frame.scale.x = 1.0f;
    frame.scale.z = 1.0f;
    orthonormalizeFrame(&frame);
    fp = &frame;
    if (D_main_bss_80130B63 != 0 || (findLargestFreeHeapChunk() >= 15000 && countDisplayListChunks() >= 20000)) {
        tmpl.unk0C = arg4;
        tmpl.unk10 = arg5;
        tmpl.unk00 = (s32)fp;
        tmpl.unk04 = arg3;
        tmpl.unk08 = arg0;
        tmpl.unk14 = arg7;
        spawnNpcOfType(orientedNpcHandler, &tmpl, 1, 15);
    }
}

void gameStateByteGatedNpcHelper(s32 arg0, s32 arg1, s32 arg2, f32 arg3, f32 arg4, f32 arg5) {
    struct UnkOrientedNpcTemplate tmpl;

    if (D_main_bss_80130B63 != 0 || (findLargestFreeHeapChunk() >= 15000 && countDisplayListChunks() >= 20000)) {
        tmpl.unk10 = arg4;
        tmpl.unk00 = arg1;
        tmpl.unk04 = arg2;
        tmpl.unk08 = arg0;
        tmpl.unk0C = arg3;
        tmpl.unk14 = arg5;
        spawnNpcOfType(orientedNpcHandler, &tmpl, 1, 15);
    }
}

struct UnkMultiEventTemplate {
    u16 unk00;
    s16 unk02;
    u8 unk04;
    u8 pad05[3];
    s32 unk08;
    f32 unk0C;
    s32 unk10;
    s32 unk14;
    u8 unk18;
    u8 unk19;
};

u16 getPlayerField2(s32);
extern s32 D_main_bss_8013A894;
s32 multiEventTemplateNpcHandler(struct D_80130BB8_type *, u16, void *);


u16 spawnMultiEventNpcWrapper(u16 arg0, f32 arg1, s32 arg2, s32 arg3, s32 arg4, u8 arg5, u8 arg6) {
    struct UnkMultiEventTemplate tmpl;
    struct D_80130BB8_type *ctx;

    ctx = getNpcContextByIndex(arg0);
    if (ctx != NULL) {
        if (D_main_bss_80130B63 != 0 || arg0 == getPlayerField2(0) || D_main_bss_8013A894 < 11) {
            tmpl.unk00 = arg0;
            tmpl.unk18 = arg5;
            tmpl.unk19 = arg6;
            tmpl.unk10 = arg3;
            tmpl.unk02 = arg2;
            if ((s16)arg2 <= 0) {
                tmpl.unk02 = 1;
            }
            tmpl.unk08 = -1;
            tmpl.unk0C = arg1;
            tmpl.unk14 = arg4;
            return spawnNpcOfType(multiEventTemplateNpcHandler, &tmpl, 4, ctx->unk19 + 1);
        }
        return 0xFFFF;
    }
    return 0xFFFF;
}

u16 spawnNpcChildForActivePlayerCell(u16 arg0, f32 arg1, s32 arg2, s32 arg3, u8 arg4, s32 arg5, u8 arg6) {
    struct UnkMultiEventTemplate tmpl;
    u8 mtx[0x30];
    struct D_80130BB8_type *ctx;

    ctx = getNpcContextByIndex(arg0);
    if (ctx != NULL) {
        if (D_main_bss_80130B63 != 0 || arg0 == getPlayerField2(0) || D_main_bss_8013A894 < 11) {
            if (ctx->unk0C != 0 && computeNamedAttachPointTransform((void *)ctx->unk0C, arg3, arg4, &tmpl.unk08, mtx, 0, 0) != 0) {
                tmpl.unk04 = arg4;
                tmpl.unk00 = arg0;
                tmpl.unk18 = arg6;
                tmpl.unk19 = 0;
                tmpl.unk10 = 0;
                tmpl.unk02 = arg2;
                if ((s16)arg2 <= 0) {
                    tmpl.unk02 = 1;
                }
                tmpl.unk0C = arg1;
                tmpl.unk14 = arg5;
                return spawnNpcOfType(multiEventTemplateNpcHandler, &tmpl, 4, ctx->unk19 + 1);
            }
            goto fail;
        }
        return 0xFFFF;
    }
fail:
    return 0xFFFF;
}

void sendSlotActionTwelve(u16 arg0) {
    if (arg0 != 0xFFFF) {
        slotDispatcherIter(arg0, 0xC, NULL);
    }
}

void walkDatTreeAndCollectSubtypes(struct DatNode *node) {
    s32 i;

    if (node->unk00 == 0xFF) {
        return;
    }
    if (node->unk00 & 0x80) {
        for (i = 0; i < node->unk04; i++) {
            if (node->unk08[i].unk06 != 0) {
                D_main_bss_8013A89C[D_main_bss_8013A898++] = node->unk08[i].unk06;
            }
        }
        rs_free(node->unk08);
        node->unk00 = 0xFF;
    } else if (node->unk06 != 0) {
        D_main_bss_8013A89C[D_main_bss_8013A898++] = node->unk06;
    }
}

void walkDatTreeAndScaleLeafByFloat(struct DatNode *node, s32 arg1, f32 arg2) {
    s32 i;

    if (node->unk00 & 0x80) {
        for (i = 0; i < node->unk04; i++) {
            walkDatTreeAndScaleLeafByFloat(&node->unk08[i], arg1, arg2);
        }
    } else {
        node->unk02 += D_main_800A0AA0[node->unk00 & 0x1F][node->unk01] * arg2;
        if (node->unk02 > 0x100) {
            node->unk02 = 0;
            node->unk01 = (node->unk01 + 1) & 3;
        }
    }
}

INCLUDE_ASM("asm/nonmatchings/main/700B0", fake_func_80072CE8);

/* Trailing .rodata words that followed D_main_8003CEE0 (1.0f, now a C literal in spawnOrientedNpc). */
__asm__(".section .rodata\n"
        "    .word 0x152A00C3\n"
        "    .word 0x00000000\n"
        "    .word 0x03688024\n"
        ".section .text");
