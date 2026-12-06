#include "common.h"
#include "game_settings.h"
#include "main/display_list_builder.h"

#include "main/random_numbers.h"
#include "main/math_vec_trig.h"
#include "main/npc_slots.h"
#include "main/debris_npcs.h"
#include "main/bss_80139020.h"
#include "main/random_effect_npcs.h"
#include "main/mesh_objects.h"
#include "main/craft_npc_spawning.h"
#include "main/npc_spawn_groups.h"
#include "main/explosion_effects.h"
#include "main/terrain_sampling.h"
#include "main/192E0.h"
#include "player.h"

void rs_free(void *);
void *rs_malloc(u32, u16);

#include "npc_common.h"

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
extern u16 D_main_bss_80139870[]; /* explosion texture ids, filled by loadAssetAndIterateSubchunks in random_effect_npcs */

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
    f32 v[3];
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

extern u8 D_main_bss_80138058[];
void *walkMeshdef0List(char *);
void mat34CrossRowsAndCopyPos(Mat4x3, void *, f32);
f32 wrapAngleToCyclicRange(f32, f32, void *, struct DebrisGroundInfo *);
void orthonormalizeFrame(void *);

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
            f = *(volatile f32 *)s->fwd.v; // volatile pair keeps the fwd.x load above the fwd.z store (needed to match)
            *(volatile f32 *)&s->fwd.v[2] = 0.0f;
            speed = s->fwd.v[2]; // reusing speed here gives it the priority it needs for $f4 in case 3 (needed to match)
            if (f == speed) {
                s->fwd.v[0] = speed;
                s->fwd.v[1] = speed;
                s->fwd.v[2] = 1.0f;
                s->spin = 360.0f;
            } else {
                s->spin = normalize_vector(s->fwd.v) * 360.0f;
            }
            s->up.v[0] = 0.0f;
            s->up.v[2] = 0.0f;
            s->up.v[1] = 1.0f;
            self->unk08 = (void *)s;
            s->axis.v[0] = -s->vel.v[2];
            s->axis.v[1] = 0.0f;
            s->axis.v[2] = s->vel.v[0];
            if (s->axis.v[0] == 0.0f && s->axis.v[2] == 0.0f) {
                s->axis.v[0] = 1.0f;
            }
            normalize_vector(s->axis.v);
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
            popNpcSlotFromTail(D_main_bss_80139560[10], self);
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
            if (wrapAngleToCyclicRange(s->pos.v[0], s->pos.v[2], D_main_bss_80138058, &ground) < s->pos.v[1]) {
                if (isTerrainCellBlockedAtWorldXz(s->pos.v[0], s->pos.v[2], 0) == 1) {
                    triggerObjectDestructionEffects(s, &s->fwd, 0xFFFF, 0);
                    s->unk54 = 0.0f;
                    break;
                }
                speed = vec3NormalizeInto(n.v, s->vel.v);
                d = n.v[0] * ground.normal[0] + n.v[1] * ground.normal[1] + n.v[2] * ground.normal[2];
                d2 = d + d;
                e = 0.0f;
                if (d2 > e) {
                    if (s->unk44 < 0.25f && s->vel.v[0] * s->vel.v[0] + s->vel.v[2] * s->vel.v[2] < 0.2f * 0.2f) {
                        speed = e;
                    }
                    speed *= s->unk48;
                    s->unk44 = 0.0f;
                    if (speed < 0.01f) {
                        s->vel.v[0] = s->vel.v[1] = s->vel.v[2] = s->unk44;
                    } else if (s->unk54 < s->unk44 && (e = s->unk44) <= (s->unk54 += 1.0f)) {
                        s->unk54 = e;
                        break;
                    } else {
                        s->vel.v[0] = (n.v[0] - d2 * ground.normal[0]) * speed;
                        s->vel.v[1] = (n.v[1] - d2 * ground.normal[1]) * speed;
                        s->vel.v[2] = (n.v[2] - d2 * ground.normal[2]) * speed;
                    }
                }
            }
            s->pos.v[0] += s->vel.v[0] * dt;
            s->pos.v[1] += s->vel.v[1] * dt;
            s->pos.v[2] += s->vel.v[2] * dt;
            s->vel.v[1] += s->unk4C * dt;
            s->vel.v[0] -= s->vel.v[0] * s->unk50 * dt;
            s->vel.v[1] -= s->vel.v[1] * s->unk50 * dt;
            s->vel.v[2] -= s->vel.v[2] * s->unk50 * dt;
            quatFromAxisAngle(q, s->axis.v, s->spin * dt);
            n = s->fwd;
            rotateVec3ByQuat(q, n.v, s->fwd.v);
            n = s->up;
            rotateVec3ByQuat(q, n.v, s->up.v);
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

INCLUDE_RODATA("asm/nonmatchings/main/debris_npcs", strShockSph);

INCLUDE_RODATA("asm/nonmatchings/main/debris_npcs", strShockBig);

INCLUDE_RODATA("asm/nonmatchings/main/debris_npcs", strShockSml);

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

void mat34CrossRowsAndCopyPosPtr(Mat4x3, Mat4x3, Vec3f);
void mat3x4Multiply(Mat4x3, Mat4x3, Mat4x3);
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
            popNpcSlotFromTail(D_main_bss_80139560[10], self);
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
                                              D_main_bss_80139870[(s32)((1.0f - s->unk44) * 20.0f)]);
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
            addNpcToVisibilityBucket(vis->unk00, s->mesh, s->frame.m[0], scale + scale);
            break;
    }
    return 1;
}

/* One quad of a trail ribbon: four indices into the owner's vertex buffer, texture coordinates and colours. */
struct UnkSfxQuad {
    s32 unk00;
    s32 unk04;
    s32 unk08;
    u16 unk0C;
    u16 unk0E;
    u16 unk10;
    u16 unk12;
    s16 st[4][2];
    struct UnkColor4b col[4];
}; // size = 0x34

/* The sfx render node (D_main_8013A670 is the template; multiEventTemplateNpcHandler copies it). */
struct UnkSfxRoot {
    struct UnkSfxRoot *unk00; /* draw list link: next */
    struct UnkSfxRoot *unk04; /* draw list link: prev */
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
    s32 unk60; /* vertex count */
    s32 unk64;
    s32 unk68;
    void *unk6C;
    void *unk70; /* vertex buffer */
    s32 unk74;
    u8 pad78[0x30];
    s32 unkA8;
    s32 unkAC;
    void *unkB0;
    s32 unkB4; /* quad count */
    struct UnkSfxQuad quads[7];
}; // size = 0x224

extern struct UnkSfxRoot D_main_8013A670;

struct MeVec3 {
    f32 v[3];
};

union MeFrame {
    Mat4x3 m;
    struct MeVec3 row[4];
};

struct MeVtx {
    s16 x, y, z, pad;
};

/* spawnMultiEventNpcWrapper / spawnNpcChildForActivePlayerCell build this. */
struct UnkMultiEventTemplate {
    u16 unk00;                 /* npc slot to follow */
    s16 unk02;                 /* lifetime in 1/210 s steps */
    u8 unk04;                  /* attach point index */
    u8 pad05[3];
    s32 unk08;                 /* attach point id, -1 for none */
    f32 unk0C;                 /* half width */
    struct MeVec3 *unk10;      /* offset in the npc frame */
    struct UnkColor4b *unk14;  /* colour, or a colour per segment if unk19 */
    u8 unk18;
    u8 unk19;
};

/* multiEventTemplateNpcHandler's context (rs_malloc'd, 0x2E0): a trail of up to 8 segments. */
struct MultiEventState {
    u16 key;                    /* 0x00 */
    u16 npc;                    /* 0x02 */
    u16 count;                  /* 0x04: segments written */
    u16 life;                   /* 0x06 */
    u8 active;                  /* 0x08 */
    u8 done;                    /* 0x09 */
    u8 fade;                    /* 0x0A */
    u8 attachIdx;               /* 0x0B */
    s32 attachId;               /* 0x0C */
    f32 width;                  /* 0x10 */
    f32 accum;                  /* 0x14 */
    f32 rate;                   /* 0x18 */
    struct MeVec3 last;         /* 0x1C */
    struct MeVec3 offset;       /* 0x28 */
    struct UnkColor4b color;    /* 0x34 */
    struct UnkColor4b *colors;  /* 0x38 */
    struct UnkSfxRoot root;     /* 0x3C */
    struct MeVtx verts[16];     /* 0x260: two per segment */
}; // size = 0x2E0

struct MeCamera {
    u8 pad00[4];
    u16 unk04;
    u8 pad06[0x46];
    f32 pos[3];
};

struct MeDrawList {
    struct UnkSfxRoot *head;
};

struct MeDrawMsg {
    struct MeDrawList *list;
};

extern struct MeCamera *D_main_bss_80138D1C;
extern s32 D_main_bss_8013A894;

s32 computeNamedAttachPointTransform(void *, s32, s32, s32 *, void *, s32, s32);

static inline f32 sqrtfAsm(f32 x) { f32 r; __asm__ volatile("sqrt.s %0,%1" : "=f"(r) : "f"(x)); return r; }

/* The npc the trail follows. A macro, not an inline: `ME_TARGET(d) != player` must fold into a compare in each arm. */
#define ME_TARGET(d) ((d)->key != 0xFFFF ? getNextSlotNpcTypeId((d)->key) : (d)->npc)

/* The mesh the attach point belongs to. Written with the load in each arm (not as ME_TARGET): the inline's return
 * label puts a block boundary between the `lw a0,12(v0)` and the argument setup, which is what keeps the load
 * above `move a1,zero` (needed to match; cross-jumping merges the two arms afterwards). */
static inline void *meAttachOwner(struct MultiEventState *d) {
    if (d->key != 0xFFFF) {
        return (void *)getNpcContextByIndex(getNextSlotNpcTypeId(d->key))->unk0C;
    }
    return (void *)getNpcContextByIndex(d->npc)->unk0C;
}

#define MEH_TMPL ((struct UnkMultiEventTemplate *)arg)

s32 multiEventTemplateNpcHandler(struct D_80130BB8_type *self, u16 msg, void *arg) {
    union MeFrame mtx;
    struct MeVtx prev[2];
    struct MeVec3 pos;
    f32 side[3];
    Mat4x3 mat;
    struct MultiEventState *data;
    struct MeDrawMsg *vis;
    union MeFrame *frame;
    struct UnkSfxQuad *q;
    struct MeVtx *v;
    struct UnkColor4b *c;
    struct UnkSfxRoot *head;
    f32 t;
    f32 r;
    s32 i;
    s32 j;
    s32 n;
    s32 cur;
    s32 k;
    s16 step; /* s16: separate `li 4096` for the dividend and `st`, and the `move t1,v0` step copy (needed to match) */
    s16 st;
    s16 key; /* s16 temp: the 0xFFFF arm is `li -1` and the call result is stored unextended (needed to match) */

    data = (struct MultiEventState *)self->unk04;
    switch (msg) {
        case 1:
            data = rs_malloc(0x2E0, 0);
            self->unk04 = data;
            key = MEH_TMPL->unk18 == 0 ? findFreeNpcSlotByKey(0xFFFF, MEH_TMPL->unk00) : -1;
            data->key = key;
            data->npc = MEH_TMPL->unk00;
            zmemcpy((u8 *)&data->root, (u8 *)&D_main_8013A670, sizeof(struct UnkSfxRoot));
            data->root.unk10 = &data->root.unk4C;
            data->root.unk6C = &data->root.unkA8;
            data->root.unk70 = data->verts;
            data->root.unkB0 = data->root.quads;
            if (MEH_TMPL->unk14 == NULL) {
                data->color.r = data->color.g = data->color.b = 0xFF;
                data->color.a = 0x80;
            } else {
                data->color = *MEH_TMPL->unk14;
            }
            q = data->root.quads;
            for (i = 0; i < 7; i++) {
                q->col[0] = data->color;
                q->col[1] = data->color;
                q->col[2] = data->color;
                q->col[3] = data->color;
                q++;
            }
            data->active = 0;
            data->done = 0;
            data->fade = 0;
            data->colors = MEH_TMPL->unk19 != 0 ? MEH_TMPL->unk14 : NULL;
            data->count = 0;
            data->life = 6;
            data->width = MEH_TMPL->unk0C;
            data->attachId = MEH_TMPL->unk08;
            data->attachIdx = MEH_TMPL->unk04;
            if (MEH_TMPL->unk10 != NULL) {
                data->offset = *MEH_TMPL->unk10;
            }
            data->accum = 0.0f;
            data->rate = 210.0f / MEH_TMPL->unk02;
            popNpcSlotFromTail(D_main_bss_80139560[10], self);
            D_main_bss_8013A894++;
            break;
        case 2:
            destroyNpcSlotChain(data->key);
            D_main_bss_8013A894--;
            break;
        case 12:
            data->fade = 0x80;
            break;
        case 3:
            if (data->done != 0 || (data->key != 0xFFFF && getNextSlotNpcTypeId(data->key) == 0xFFFF)) {
                if (--data->life == 0) {
                    destroyNpcSlotByIndex(self->unk16);
                    return 1;
                }
                return 1;
            }
            data->active = 1;
            data->accum += data->rate * *(f32 *)arg;
            if (data->fade != 0) {
                t = data->fade * 2.0f * *(f32 *)arg; /* `t` reused for the fade step: it is $f6 here as in msg 4 */
                if (data->root.quads[0].col[0].a <= t) {
                    destroyNpcSlotByIndex(self->unk16);
                    return 1;
                }
                q = data->root.quads;
                for (i = 7; i > 0; i--) {
                    q->col[0].a -= t;
                    q->col[1].a -= t;
                    q->col[2].a -= t;
                    q->col[3].a -= t;
                    q++;
                }
                return 1;
            }
            break;
        case 4:
            vis = arg;
            if (data->active != 0 && (data->key == 0xFFFF || getNextSlotNpcTypeId(data->key) != 0xFFFF)) {
                frame = getNpcContextField8(ME_TARGET(data));
                if (frame != NULL) {
                    if (data->count == 0) {
                        data->last = frame->row[0];
                        setVec3At0x24(data->root.unk1C, data->last.v[0], data->last.v[1], data->last.v[2]);
                    }
                    if (data->attachId >= 0) {
                        computeNamedAttachPointTransform(meAttachOwner(data), 0, data->attachIdx, &data->attachId,
                                                         mtx.m, 0, 0);
                        vec3Cross(side, mtx.m[1], mtx.m[2]);
                        pos = mtx.row[0];
                    } else {
                        mat34CrossRowsAndCopyPos(mat, frame->m, 1.0f);
                        transformVec3ByMat34(mat, data->offset.v, pos.v);
                        side[0] = pos.v[0] - D_main_bss_80138D1C->pos[0];
                        side[1] = pos.v[1] - D_main_bss_80138D1C->pos[1];
                        side[2] = pos.v[2] - D_main_bss_80138D1C->pos[2];
                        vec3Cross(side, frame->m[1], side);
                        normalize_vector(side);
                        if (side[0] > 0.0f) {
                            side[0] = -side[0];
                            side[1] = -side[1];
                            side[2] = -side[2];
                        }
                    }
                    pos.v[0] -= data->last.v[0];
                    pos.v[1] -= data->last.v[1];
                    pos.v[2] -= data->last.v[2];
                    if (pos.v[0] * pos.v[0] + pos.v[1] * pos.v[1] + pos.v[2] * pos.v[2] > 4096.0f) {
                        mtx.m[0][0] = (frame->m[0][0] - data->last.v[0]) * 256.0f;
                        mtx.m[0][1] = (frame->m[0][1] - data->last.v[1]) * 256.0f;
                        mtx.m[0][2] = (frame->m[0][2] - data->last.v[2]) * 256.0f;
                        pos.v[0] -= frame->m[0][0] - data->last.v[0];
                        pos.v[1] -= frame->m[0][1] - data->last.v[1];
                        pos.v[2] -= frame->m[0][2] - data->last.v[2];
                        data->last = frame->row[0];
                        v = data->verts;
                        setVec3At0x24(data->root.unk1C, data->last.v[0], data->last.v[1], data->last.v[2]);
                        for (j = 16; j > 0; j--) {
                            v->x -= mtx.m[0][0];
                            v->y -= mtx.m[0][1];
                            v->z -= mtx.m[0][2];
                            v++;
                        }
                    }
                    side[0] *= data->width;
                    side[1] *= data->width;
                    side[2] *= data->width;
                    if (data->count == 0) {
                        v = data->verts;
                        v[0].x = (pos.v[0] - side[0]) * 256.0f;
                        v[0].y = (pos.v[1] - side[1]) * 256.0f;
                        v[0].z = (pos.v[2] - side[2]) * 256.0f;
                        v[1].x = (pos.v[0] + side[0]) * 256.0f;
                        v[1].y = (pos.v[1] + side[1]) * 256.0f;
                        v[1].z = (pos.v[2] + side[2]) * 256.0f;
                        data->accum = 0.0f;
                        data->count++;
                    } else if (data->accum > 1.0f) {
                        prev[0] = data->verts[((data->count - 1) % 8) * 2];
                        prev[1] = data->verts[((data->count - 1) % 8) * 2 + 1];
                        mtx.m[1][0] = (pos.v[0] - side[0]) * 256.0f - prev[0].x;
                        mtx.m[1][1] = (pos.v[1] - side[1]) * 256.0f - prev[0].y;
                        mtx.m[1][2] = (pos.v[2] - side[2]) * 256.0f - prev[0].z;
                        mtx.m[2][0] = (pos.v[0] + side[0]) * 256.0f - prev[1].x;
                        mtx.m[2][1] = (pos.v[1] + side[1]) * 256.0f - prev[1].y;
                        mtx.m[2][2] = (pos.v[2] + side[2]) * 256.0f - prev[1].z;
                        for (t = 1.0f; data->accum - t > 0.0f; t += 1.0f) {
                            r = t / data->accum;
                            v = &data->verts[(data->count % 8) * 2];
                            v[0].x = prev[0].x + mtx.m[1][0] * r;
                            v[0].y = prev[0].y + mtx.m[1][1] * r;
                            v[0].z = prev[0].z + mtx.m[1][2] * r;
                            v[1].x = prev[1].x + mtx.m[2][0] * r;
                            v[1].y = prev[1].y + mtx.m[2][1] * r;
                            v[1].z = prev[1].z + mtx.m[2][2] * r;
                            data->count++;
                        }
                        data->accum -= t - 1.0f;
                    }
                    if (data->accum > 0.0f) {
                        v = &data->verts[(data->count % 8) * 2];
                        v[0].x = (pos.v[0] - side[0]) * 256.0f;
                        v[0].y = (pos.v[1] - side[1]) * 256.0f;
                        v[0].z = (pos.v[2] - side[2]) * 256.0f;
                        v[1].x = (pos.v[0] + side[0]) * 256.0f;
                        v[1].y = (pos.v[1] + side[1]) * 256.0f;
                        v[1].z = (pos.v[2] + side[2]) * 256.0f;
                    }
                    data->active = 0;
                }
            }
            if (data->count >= 2 || (data->count != 0 && data->accum > 0.0f)) {
                /* `i` segments to draw starting at segment `j`. Each branch keeps the unclamped count in its own
                 * variable (k / n): the target holds them in a0 / v1 (needed to match). */
                if (data->accum > 0.0f) {
                    k = data->count;
                    i = k;
                    if (data->life + 1 < i) {
                        i = data->life + 1;
                    }
                    j = k - i;
                    cur = data->count % 8;
                } else {
                    n = data->count - 1;
                    i = n;
                    if (data->life < i) {
                        i = data->life;
                    }
                    j = n - i;
                    cur = n % 8;
                }
                v = &data->verts[cur * 2];
                j %= 8;
                pos.v[0] = (data->verts[j * 2].x - v->x) * 0.001953125f;
                pos.v[1] = (data->verts[j * 2].y - v->y) * 0.001953125f;
                pos.v[2] = (data->verts[j * 2].z - v->z) * 0.001953125f;
                side[0] = v->x * 0.00390625f + data->last.v[0] + pos.v[0];
                side[1] = v->y * 0.00390625f + data->last.v[1] + pos.v[1];
                side[2] = v->z * 0.00390625f + data->last.v[2] + pos.v[2];
                if (transformVec3ToNpcLocalWithScale(vis->list, NULL, side,
                                                     sqrtfAsm(pos.v[0] * pos.v[0] + pos.v[1] * pos.v[1] + pos.v[2] * pos.v[2]), NULL)) {
                    q = data->root.quads;
                    c = data->colors;
                    data->root.unkB4 = i;
                    data->root.unk60 = data->count <= 8 ? data->count * 2 : 16;
                    step = 0x1000 / i;
                    st = 0x1000;
                    for (; i > 0; i--) {
                        q->unk0C = j * 2;
                        q->unk0E = j * 2 + 1;
                        j = (j + 1) % 8;
                        q->st[0][1] = q->st[1][1] = st;
                        q->unk12 = j * 2;
                        q->unk10 = j * 2 + 1;
                        q->st[2][1] = q->st[3][1] = st - step;
                        st -= step;
                        if (c != NULL) {
                            q->col[0].r = q->col[1].r = c->r;
                            q->col[0].g = q->col[1].g = c->g;
                            q->col[0].b = q->col[1].b = c->b;
                            c++;
                            q->col[2].r = q->col[3].r = c->r;
                            q->col[2].g = q->col[3].g = c->g;
                            q->col[2].b = q->col[3].b = c->b;
                        }
                        q++;
                    }
                    if (ME_TARGET(data) == getPlayerField2(0) &&
                        ((D_main_bss_80137F3C.flags & 0x100) || D_main_bss_80138D1C->unk04 == 3)) {
                        break;
                    }
                    head = vis->list->head;
                    data->root.unk00 = head;
                    if (head != NULL) {
                        head->unk04 = &data->root;
                    }
                    vis->list->head = &data->root;
                    data->root.unk04 = NULL;
                }
            }
            break;
    }
    return 1;
}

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
    head = arg2->unk48->unk20;
    ((struct DatLink *)&node->unk08)->next = head;
    if (head != NULL) {
        head->prev = (struct DatLink *)&node->unk08;
    }
    ((struct DatLink *)&node->unk08)->prev = NULL;
    arg2->unk48->unk20 = (struct DatLink *)&node->unk08;
}

INCLUDE_RODATA("asm/nonmatchings/main/debris_npcs", strVYa4Hi);

INCLUDE_RODATA("asm/nonmatchings/main/debris_npcs", strVYa2Hi);

INCLUDE_RODATA("asm/nonmatchings/main/debris_npcs", strProbeDroid);

INCLUDE_RODATA("asm/nonmatchings/main/debris_npcs", strVCrsHi);

INCLUDE_RODATA("asm/nonmatchings/main/debris_npcs", strRTrPillar);

INCLUDE_RODATA("asm/nonmatchings/main/debris_npcs", strBThcapHi);

INCLUDE_RODATA("asm/nonmatchings/main/debris_npcs", strRBlkHi);

INCLUDE_RODATA("asm/nonmatchings/main/debris_npcs", strBTspHi);

INCLUDE_RODATA("asm/nonmatchings/main/debris_npcs", strBTrpHi);

INCLUDE_RODATA("asm/nonmatchings/main/debris_npcs", strRaptor);

INCLUDE_RODATA("asm/nonmatchings/main/debris_npcs", strRebTransport);

INCLUDE_RODATA("asm/nonmatchings/main/debris_npcs", strWrldDvstr);

INCLUDE_RODATA("asm/nonmatchings/main/debris_npcs", strVHlsHi);

INCLUDE_RODATA("asm/nonmatchings/main/debris_npcs", strWaveskimmer);

INCLUDE_RODATA("asm/nonmatchings/main/debris_npcs", strBPwrtranHi);

INCLUDE_RODATA("asm/nonmatchings/main/debris_npcs", strBMedHi);

INCLUDE_RODATA("asm/nonmatchings/main/debris_npcs", strBMe5Hi);

INCLUDE_RODATA("asm/nonmatchings/main/debris_npcs", strIRfcHi);

INCLUDE_RODATA("asm/nonmatchings/main/debris_npcs", strBGs2Hi);

INCLUDE_RODATA("asm/nonmatchings/main/debris_npcs", strBGs1Hi);

INCLUDE_RODATA("asm/nonmatchings/main/debris_npcs", strITrd2Hi);

INCLUDE_RODATA("asm/nonmatchings/main/debris_npcs", strBKm7Hi);

INCLUDE_RODATA("asm/nonmatchings/main/debris_npcs", strBKm6Hi);

INCLUDE_RODATA("asm/nonmatchings/main/debris_npcs", strBKm5newHi);

INCLUDE_RODATA("asm/nonmatchings/main/debris_npcs", strBKm4Hi);

INCLUDE_RODATA("asm/nonmatchings/main/debris_npcs", strBKm3Hi);

INCLUDE_RODATA("asm/nonmatchings/main/debris_npcs", strBKm2Hi);

INCLUDE_RODATA("asm/nonmatchings/main/debris_npcs", strBKm1Hi);

INCLUDE_RODATA("asm/nonmatchings/main/debris_npcs", strBTecHi);

INCLUDE_RODATA("asm/nonmatchings/main/debris_npcs", strB20sbHi);

INCLUDE_RODATA("asm/nonmatchings/main/debris_npcs", strBCr8Hi);

INCLUDE_RODATA("asm/nonmatchings/main/debris_npcs", strBCr7Hi);

INCLUDE_RODATA("asm/nonmatchings/main/debris_npcs", strBCr6Hi);

INCLUDE_RODATA("asm/nonmatchings/main/debris_npcs", strBCr5Hi);

INCLUDE_RODATA("asm/nonmatchings/main/debris_npcs", strBCr4Hi);

INCLUDE_RODATA("asm/nonmatchings/main/debris_npcs", strBCr2Hi);

INCLUDE_RODATA("asm/nonmatchings/main/debris_npcs", strBLrsp);

INCLUDE_RODATA("asm/nonmatchings/main/debris_npcs", strImpShuttle);

INCLUDE_RODATA("asm/nonmatchings/main/debris_npcs", strILndHi);

INCLUDE_RODATA("asm/nonmatchings/main/debris_npcs", strILtsrcHi);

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

extern struct UnkSfxMeshFlag D_main_800A0C1C[];
extern void *D_main_bss_8013A8A0;
extern s32 gCurrentLevel;
extern s32 D_main_bss_8013A894;
void *walkMeshdef0List(char *);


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
    clearStructPair2C30((struct meshdef1 *)&D_main_8013A670.unk4C);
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
        q->col[0].r = 0xFF;
        q->col[0].g = 0xFF;
        q->col[0].b = 0xFF;
        q->col[0].a = 0xFF;
        q->col[1].r = 0xFF;
        q->col[1].g = 0xFF;
        q->col[1].b = 0xFF;
        q->col[1].a = 0xFF;
        q->col[2].r = 0xFF;
        q->col[2].g = 0xFF;
        q->col[2].b = 0xFF;
        q->col[2].a = 0xFF;
        q->col[3].r = 0xFF;
        q->col[3].g = 0xFF;
        q->col[3].b = 0xFF;
        q->col[3].a = 0xFF;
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
    if (gGameSettings.unk23 != 0) {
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

u32 findLargestFreeHeapChunk(void);

void spawnDebris1Npc(s32 arg0, s32 arg1, f32 arg2, f32 arg3, f32 arg4) {
    struct UnkDebris1Template tmpl;

    if (gGameSettings.unk23 != 0 || findLargestFreeHeapChunk() >= 15000) {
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

void orthonormalizeFrame(void *);

void spawnOrientedEffectIfBudgetOk(struct UnkVec3 *pos, struct UnkVec3 *up, s32 arg2, f32 arg3, f32 arg4) {
    struct UnkOrientFrame frame;
    struct UnkOrientedNpcTemplate tmpl;
    struct UnkOrientFrame *fp;
    f32 k = 0.0001f;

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
    if (gGameSettings.unk23 != 0 || (findLargestFreeHeapChunk() >= 15000 && countDisplayListChunks() >= 20000)) {
        tmpl.unk0C = k;
        tmpl.unk00 = (s32)fp;
        tmpl.unk04 = arg2;
        tmpl.unk08 = 0;
        tmpl.unk10 = arg3;
        tmpl.unk14 = arg4;
        spawnNpcOfType(orientedNpcHandler, &tmpl, 1, 15);
    }
}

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
    if (gGameSettings.unk23 != 0 || (findLargestFreeHeapChunk() >= 15000 && countDisplayListChunks() >= 20000)) {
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
    if (gGameSettings.unk23 != 0 || (findLargestFreeHeapChunk() >= 15000 && countDisplayListChunks() >= 20000)) {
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

    if (gGameSettings.unk23 != 0 || (findLargestFreeHeapChunk() >= 15000 && countDisplayListChunks() >= 20000)) {
        tmpl.unk10 = arg4;
        tmpl.unk00 = arg1;
        tmpl.unk04 = arg2;
        tmpl.unk08 = arg0;
        tmpl.unk0C = arg3;
        tmpl.unk14 = arg5;
        spawnNpcOfType(orientedNpcHandler, &tmpl, 1, 15);
    }
}

extern s32 D_main_bss_8013A894;

/* tmpl.unk04 (the attach-point index) is left unset, as in the original. multiEventTemplateNpcHandler copies it
 * to data+0xB on message 1 (0x80070244), but its only read of data+0xB (0x80070590) is behind
 * `if (data+0xC >= 0)`, and data+0xC is tmpl.unk08, set to -1 here and never rewritten. So it is never used. */
u16 spawnMultiEventNpcWrapper(u16 arg0, f32 arg1, s32 arg2, s32 arg3, s32 arg4, u8 arg5, u8 arg6) {
    struct UnkMultiEventTemplate tmpl;
    struct D_80130BB8_type *ctx;

    ctx = getNpcContextByIndex(arg0);
    if (ctx != NULL) {
        if (gGameSettings.unk23 != 0 || arg0 == getPlayerField2(0) || D_main_bss_8013A894 < 11) {
            tmpl.unk00 = arg0;
            tmpl.unk18 = arg5;
            tmpl.unk19 = arg6;
            tmpl.unk10 = (struct MeVec3 *)arg3;
            tmpl.unk02 = arg2;
            if ((s16)arg2 <= 0) {
                tmpl.unk02 = 1;
            }
            tmpl.unk08 = -1;
            tmpl.unk0C = arg1;
            tmpl.unk14 = (struct UnkColor4b *)arg4;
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
        if (gGameSettings.unk23 != 0 || arg0 == getPlayerField2(0) || D_main_bss_8013A894 < 11) {
            if (ctx->unk0C != 0 && computeNamedAttachPointTransform((void *)ctx->unk0C, arg3, arg4, &tmpl.unk08, mtx, 0, 0) != 0) {
                tmpl.unk04 = arg4;
                tmpl.unk00 = arg0;
                tmpl.unk18 = arg6;
                tmpl.unk19 = 0;
                tmpl.unk10 = NULL;
                tmpl.unk02 = arg2;
                if ((s16)arg2 <= 0) {
                    tmpl.unk02 = 1;
                }
                tmpl.unk0C = arg1;
                tmpl.unk14 = (struct UnkColor4b *)arg5;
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

void walkDatTreeAndCollectSubtypes(struct DatNode *node, void *arg1) {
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

INCLUDE_ASM("asm/nonmatchings/main/debris_npcs", fake_func_80072CE8);

/* Trailing .rodata words that followed D_main_8003CEE0 (1.0f, now a C literal in spawnOrientedNpc). */
__asm__(".section .rodata\n"
        "    .word 0x152A00C3\n"
        "    .word 0x00000000\n"
        "    .word 0x03688024\n"
        ".section .text");
