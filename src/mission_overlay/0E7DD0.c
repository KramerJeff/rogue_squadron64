#include "common.h"
#include "main/98960.h"

#include "PR/ultratypes.h"

#include "common_types.h"
#include "common_variables.h"
#include "game_settings.h"
#include "level_objectives.h"
#include "levels.h"
#include "main/02420.h"
#include "main/04030.h"
#include "main/192E0.h"
#include "main/1D000.h"
#include "main/3F160.h"
#include "main/47220.h"
#include "main/55250.h"
#include "main/56F50.h"
#include "main/5A750.h"
#include "main/61290.h"
#include "main/65540.h"
#include "main/6C310.h"
#include "main/bss_80139020.h"
#include "mission_overlay/0AB2D0.h"
#include "mission_overlay/0ECD10.h"
#include "mission_overlay/0EDD50.h"
#include "mission_overlay/0F0980.h"
#include "mission_overlay/0F09E0.h"
#include "mission_overlay/0F3E90.h"

typedef struct {
    s32 x, y, z;
} FsV3i;

typedef struct {
    f32 m[12];
} AttachMtx;

/* Same layout as in main/6C310.c (only the start is used here). */
struct CraftNpcCtx {
    f32 unk0;  /* 0x00 */
    f32 unk4;  /* 0x04 */
    f32 unk8;  /* 0x08 */
    f32 unkC;  /* 0x0C */
    f32 unk10; /* 0x10 */
    f32 unk14; /* 0x14 */
    f32 unk18; /* 0x18 */
};

/* Same layout as in main/6C310.c. */
struct BankingBasis {
    f32 pos[3]; /* 0x00 */
    f32 fwd[3]; /* 0x0C */
    f32 up[3];  /* 0x18 */
};

struct GtVec3 {
    f32 x, y, z;
};

/* Rows: position, forward, up, velocity. */
typedef union {
    Mat4x3 m;
    AttachMtx a;
    struct BankingBasis basis;
    struct GtVec3 row[4];
} GtFrame;

/* The object created by createAndInitObject. */
struct GtObject {
    u8 pad000[0x198];
    u16 unk198; /* 0x198 */
};

/* Template the ground troop is placed from (level dat item). */
struct GtTemplate {
    u16 type;                     /* 0x00: 0x3B, 0x3C, 0x3D, 0x50 */
    u8 unk02[0xE];
    f32 pos[3];                   /* 0x10 */
    f32 rot[3];                   /* 0x1C */
    f32 scale[3];                 /* 0x28 */
    u16 unk34[0x16];              /* 0x34 */
    s32 unk60;                    /* 0x60: objective boolean (1-based) */
    s32 unk64;                    /* 0x64: objective count (1-based) */
    s32 unk68;                    /* 0x68: count threshold */
    u8 unk6C[4];
    struct UnkObjectiveArgs {
        s32 v[6];
    } objective;                  /* 0x70 */
    s32 unk88;                    /* 0x88: destroy when out of range */
    s32 nameOffset;               /* 0x8C */
    f32 unk90;                    /* 0x90 */
    f32 unk94;                    /* 0x94 */
    f32 unk98;                    /* 0x98 */
    f32 unk9C;                    /* 0x9C */
    s32 unkA0;                    /* 0xA0: detail level */
    s32 unkA4;                    /* 0xA4 */
    s32 unkA8;                    /* 0xA8 */
};

/* The level dat item an actor is placed on (kind 3, 6 or 7). */
struct GtDatItem {
    u8 unk00[2];
    u8 kind;                      /* 0x02 */
    u8 unk03[0xD];
    f32 pos[3];                   /* 0x10 */
    f32 rot[3];                   /* 0x1C: rot[0] is the radius for kind 7 */
    f32 scale[3];                 /* 0x28: box extents for kind 6 */
};

typedef struct {
    GtFrame frame;                /* 0x00 */
    struct D_main_bss_801394E8_type *mesh; /* 0x30 */
    struct GtTemplate *tmpl;      /* 0x34 */
    void *obj;                    /* 0x38 */
    struct CraftNpcCtx *path;     /* 0x3C */
    f32 radius;                   /* 0x40 */
    f32 scale;                    /* 0x44 */
    f32 f48;                      /* 0x48 */
    f32 f4C;                      /* 0x4C */
    u16 slot50;                   /* 0x50 */
    u16 slot52;                   /* 0x52 */
    u16 slot54;                   /* 0x54 */
    u16 slot56;                   /* 0x56 */
    f32 unk58;                    /* 0x58 */
    f32 f5C;                      /* 0x5C */
    s16 anim;                     /* 0x60: 0 strun, 1 rprun, 2 civrun, 3 iburun */
    s16 frameIdx;                 /* 0x62 */
    s16 state;                    /* 0x64 */
    u8 unk66;                     /* 0x66 */
    s8 outOfRange;                /* 0x67 */
    f32 timer;                    /* 0x68 */
} FsNpc;

extern Vec3f D_mission_overlay_8010B0B0;
extern u8 D_mission_overlay_8010B0BC[];
extern s32 D_main_bss_80137CE4;

/* Spawn record when the troop is a child of another NPC (slot flag 0x20). */
struct GtParentKind {
    u8 unk00[2];
    u8 unk02;
};

struct GtParent {
    char *name;                   /* 0x00 */
    struct GtParentKind *kind;    /* 0x04 */
    struct GtVec3 *pos;           /* 0x08 */
    struct GtTemplate *tmpl;      /* 0x0C */
};

/* Message 4 (draw). */
struct GtDrawMsg {
    struct UnkRenderCtx *render;  /* 0x00 */
    s32 unk04;
    struct CraftNode **nodes;     /* 0x08 */
};

/* Message 5 (hit). */
struct GtHitMsg {
    u16 unk00;                    /* 0x00 */
    u16 unk02;
    u16 unk04;
    u16 unk06;                    /* 0x06: damage */
};

/* Message 9. */
struct GtSetMsg {
    union {
        s32 asInt;
        f32 asFloat;
    } unk00;                      /* 0x00 */
    s32 unk04;                    /* 0x04 */
    u8 unk08;                     /* 0x08 */
    u8 unk09;                     /* 0x09 */
    u8 unk0A;                     /* 0x0A */
    u8 unk0B[0xD];
    u8 unk18;                     /* 0x18 */
};

/* Run/shoot animation pool entries, one pair per anim. */
struct GtAnimPair {
    u16 run;
    u16 shoot;
};

extern struct GtAnimPair D_main_bss_801399E8[4];
extern u16 D_main_bss_801399EA;
extern u16 D_main_bss_801399EC;
extern u16 D_main_bss_801399F0;
extern u16 D_main_bss_801399F4;
extern u16 D_main_bss_80139582;
extern u8 D_main_bss_80138058[];

struct D_main_bss_801394E8_type *walkMeshdef0List(char *);
f32 wrapAngleToCyclicRange(f32, f32, void *, f32 *);

static inline f32 fabsfAsm(f32 x) { f32 r; __asm__ volatile("abs.s %0,%1" : "=f"(r) : "f"(x)); return r; }

s32 playAttachmentCueNoTexture(void *arg0);
void applyCraftAnimDetailParamsB(void *arg0);

static inline void gtFireCue(FsNpc *npc, f32 dt, f32 one, f32 zero) {
    if (isPendingChildNpcActive(npc->obj) == 1 && validateActorTargetLOS(npc->obj) == 1) {
        initObjectAnimSubstruct(npc->obj, one, zero, one, zero, playAttachmentCueNoTexture, 0, 10.0f, 15.0f, zero);
        applyToObjectSubstructByFlag(npc->obj, dt, zero, 0);
    }
}

void transformCraftAnchorsApplySubFx3(FsNpc *npc, f32 dt) {
    GtFrame saved;
    Mat4x3 mtx;

    if (isPendingChildNpcActive(npc->obj) == 1) {
        saved = npc->frame;
        buildRotationMatrixSlot0(mtx, npc->f4C);
        composeRotationMatrixSlot1(mtx, npc->f48);
        transformVec3ByMat34(mtx, saved.m[1], npc->frame.m[1]);
        transformVec3ByMat34(mtx, saved.m[2], npc->frame.m[2]);
        if (validateActorTargetLOS(npc->obj) == 1) {
            if (gGameSettings.unk23 != 0) {
                npc->state = 3;
            } else {
                gtFireCue(npc, dt, 1.0f, 0.0f);
            }
        }
        npc->frame = saved;
    }
}

void tickFighterSquadronWithSplinePaths(FsNpc *npc, f32 dt) {
    Mat4x3 mtx;
    Mat4x3 inv;
    f32 dir[4];
    f32 v80[4];
    f32 meshbuf[12];
    f32 ang;
    f32 lim;
    f32 b;

    if (isPendingChildNpcActive((struct UnkPendingChildHolder *)npc->obj) == 1 && computeActorAnchorDeltaAfterLOS((struct UnkLosActor *)npc->obj) == 1) {
        f32 axis[4];
        f32 q[4];
        f32 cr[4];
        f32 t1[4];
        f32 t2[4];
        void *mesh;

        mesh = getObjectMeshTransformOrLocal(npc->obj, meshbuf);
        mat34CrossRowsAndCopyPos(mtx, (f32 (*)[3])npc, 1.0f);
        mat3x3InverseInto(inv, mtx);
        transformVec3ByMat34(inv, mesh, v80);
        vec3NormalizeInto(dir, v80);
        buildRotationMatrixSlot0(mtx, npc->f4C);
        composeRotationMatrixSlot1(mtx, npc->f48);
        transformVec3ByMat34(mtx, D_mission_overlay_8010B0B0, v80);
        ang = constMinusSinfApprox(vec3Dot(v80, dir)) * 57.29578f;
        if (0.001f < ang) {
            lim = npc->f5C * (dt * 30.0f);
            if (lim < ang) {
                ang = lim;
            }
            vec3Cross(axis, v80, dir);
            normalize_vector(axis);
            quatFromAxisAngle(q, axis, ang);
            rotateVec3ByQuat(q, v80, dir);
            axis[1] = 0.0f;
            axis[0] = dir[0];
            axis[2] = dir[2];
            ang = constMinusSinfApprox(vec3Dot(D_mission_overlay_8010B0B0, axis) / (vec3Length(D_mission_overlay_8010B0B0) * vec3Length(axis))) * 57.29578f;
            *(FsV3i *)t1 = *(FsV3i *)D_mission_overlay_8010B0B0;
            t1[1] = 0.0f;
            *(FsV3i *)t2 = *(FsV3i *)axis;
            t2[1] = 0.0f;
            vec3Cross(cr, t1, t2);
            if (!(0.0f <= cr[1])) {
                ang = -ang;
            }
            buildRotationMatrixSlot1(mtx, -ang);
            transformVec3ByMat34(mtx, dir, axis);
            axis[0] = 0.0f;
            npc->f48 = ang;
            b = constMinusSinfApprox(vec3Dot(D_mission_overlay_8010B0B0, axis) / (vec3Length(D_mission_overlay_8010B0B0) * vec3Length(axis))) * 57.29578f;
            if (!(axis[1] <= 0.0f)) {
                b = -b;
            }
            npc->f4C = b;
        }
    } else {
        Mat4x3 m;
        f32 r[4];
        f32 v[4];
        f32 axis[4];
        f32 q[4];
        f32 cr[4];
        f32 t1[4];
        f32 t2[4];

        buildRotationMatrixSlot0(m, npc->f4C);
        composeRotationMatrixSlot1(m, npc->f48);
        transformVec3ByMat34(m, D_mission_overlay_8010B0B0, v);
        ang = constMinusSinfApprox(vec3Dot(D_mission_overlay_8010B0B0, v)) * 57.29578f;
        if (0.001f < ang) {
            lim = npc->f5C * (dt * 30.0f);
            if (lim < ang) {
                ang = lim;
            }
            vec3Cross(axis, v, D_mission_overlay_8010B0B0);
            normalize_vector(axis);
            quatFromAxisAngle(q, axis, ang);
            rotateVec3ByQuat(q, v, r);
            axis[1] = 0.0f;
            axis[0] = r[0];
            axis[2] = r[2];
            ang = constMinusSinfApprox(vec3Dot(D_mission_overlay_8010B0B0, axis) / (vec3Length(D_mission_overlay_8010B0B0) * vec3Length(axis))) * 57.29578f;
            *(FsV3i *)t1 = *(FsV3i *)D_mission_overlay_8010B0B0;
            t1[1] = 0.0f;
            *(FsV3i *)t2 = *(FsV3i *)axis;
            t2[1] = 0.0f;
            vec3Cross(cr, t1, t2);
            if (!(0.0f <= cr[1])) {
                ang = -ang;
            }
            buildRotationMatrixSlot1(m, -ang);
            transformVec3ByMat34(m, r, axis);
            axis[0] = 0.0f;
            npc->f48 = ang;
            b = constMinusSinfApprox(vec3Dot(D_mission_overlay_8010B0B0, axis) / (vec3Length(D_mission_overlay_8010B0B0) * vec3Length(axis))) * 57.29578f;
            if (!(axis[1] <= 0.0f)) {
                b = -b;
            }
            npc->f4C = b;
        }
    }
}

/* Swaps between the running and the shooting mesh. */
static inline void gtSwapMesh(FsNpc *ctx, s32 shoot) {
    releaseMeshAsset(ctx->mesh);
    ctx->mesh = walkMeshdef0List(shoot == 0 ? "gt_strun" : "gt_stsht");
    getNpcContextByIndex(((struct GtObject *)ctx->obj)->unk198)->unk0C = (u32)ctx->mesh;
    mat34CrossRowsAndCopyPos(ctx->mesh->meshdef0[0].mtx, ctx->frame.m, ctx->scale);
}

s32 npcGroundTroopUpdate(struct D_80130BB8_type *self, u16 msg, void *arg2) {
    FsNpc *ctx;
    struct GtTemplate *tmpl;
    struct GtParent *parent;
    char *name;
    char *meshName;
    f32 speed;
    f32 inv;
    f32 dt;
    f32 d[3];

    ctx = self->unk04;
    switch (msg) {
    case 1:
    case 8:
        tmpl = arg2;
        parent = arg2;
        self->unk14 |= 0x100;
        speed = 2.4f;
        if (gGameSettings.unk23 != 0) {
            speed = 12.0f;
        }
        if (!(self->unk14 & 0x20)) {
            ctx->tmpl = arg2;
            ctx->frame.m[0][0] = tmpl->pos[0];
            ctx->frame.m[0][1] = tmpl->pos[1];
            ctx->frame.m[0][2] = tmpl->pos[2];
            name = (char *)(tmpl->nameOffset + (s32)tmpl);
        } else {
            tmpl = parent->tmpl;
            ctx->tmpl = tmpl;
            switch (parent->kind->unk02) {
            case 3:
            case 6:
            case 7:
                ctx->frame.row[0] = *parent->pos;
                name = parent->name;
                break;
            default:
                name = "-";
                ctx->frame.m[0][0] = 0.0f;
                ctx->frame.m[0][1] = 0.0f;
                ctx->frame.m[0][2] = 0.0f;
                break;
            }
        }
        switch (tmpl->type) {
        case 0x3B:
            ctx->anim = 0;
            meshName = "gt_strun";
            setPoolEntryPhase(D_main_bss_801399E8[0].run, speed * tmpl->unk90);
            setPoolEntryPhase(D_main_bss_801399E8[0].shoot, speed * tmpl->unk90);
            break;
        case 0x3C:
            ctx->anim = 1;
            meshName = "gt_rprun";
            setPoolEntryPhase(D_main_bss_801399EC, speed * tmpl->unk90);
            break;
        case 0x3D:
        default:
            ctx->anim = 2;
            meshName = "gt_civrun";
            setPoolEntryPhase(D_main_bss_801399F0, speed * tmpl->unk90);
            break;
        case 0x50:
            ctx->anim = 3;
            meshName = "gt_iburun";
            setPoolEntryPhase(D_main_bss_801399F4, speed * tmpl->unk90);
            break;
        }
        ctx->mesh = walkMeshdef0List(meshName);
        composeEulerRotationXYZ(ctx->frame.m, tmpl->rot[0], tmpl->rot[1], tmpl->rot[2]);
        ctx->frame.m[3][0] = ctx->frame.m[3][1] = ctx->frame.m[3][2] = 0.0f;
        inv = 1.0f / ctx->mesh->object_entry->afloat;
        ctx->scale = inv * tmpl->scale[0];
        initVec4TripletFromArgs(ctx->mesh->meshdef0[0].mtx, inv * tmpl->scale[0], inv * tmpl->scale[1], inv * tmpl->scale[2]);
        composeRotationMatrixSlot0(ctx->mesh->meshdef0[0].mtx, tmpl->rot[0]);
        composeRotationMatrixSlot1(ctx->mesh->meshdef0[0].mtx, tmpl->rot[1]);
        composeRotationMatrixSlot2(ctx->mesh->meshdef0[0].mtx, tmpl->rot[2]);
        addVec3At0x24(ctx->mesh->meshdef0[0].mtx, ctx->frame.m[0][0], ctx->frame.m[0][1], ctx->frame.m[0][2]);
        self->unk08 = ctx;
        self->unk0C = (u32)ctx->mesh;
        ctx->slot50 = popNpcSlotFromTail(D_main_bss_80139560[14], self);
        ctx->slot52 = popNpcSlotFromTail(D_main_bss_80139560[tmpl->unkA0 == 1 ? 0x17 : 0x16], self);
        ctx->slot54 = popNpcSlotFromTail(D_main_bss_80139560[tmpl->unkA0 == 1 ? 7 : 9], self);
        if (tmpl->unkA4 != 0) {
            ctx->slot56 = popNpcSlotFromTail(D_main_bss_80139560[tmpl->unkA0 == 1 ? 0xD : 0xC], self);
        } else {
            ctx->slot56 = 0xFFFF;
        }
        popNpcSlotFromTail(D_main_bss_80139582, self);
        ctx->radius = ctx->mesh->object_entry->afloat_list[2] * ctx->scale;
        ctx->f48 = 0.0f;
        ctx->f4C = 0.0f;
        ctx->frameIdx = 0;
        ctx->outOfRange = 0;
        ctx->timer = 0.0f;
        createAndInitObject((struct UnkPooledObject **)&ctx->obj, 0, self, (void *)applyCraftAnimDetailParamsB,
                            msg == 1 ? NULL : (void *)parent);
        if (*name != '-') {
            struct GtDatItem *item = getLevelDatItemByName(name);

            switch (item->kind) {
            case 3:
                initActorAsType1(ctx->obj, (void *)item, ctx->unk58, ctx->tmpl->unk9C, ctx->tmpl->unk94, ctx->tmpl->unk98, 0.0f);
                updateObjectFlags110(ctx->obj, 4, 0);
                break;
            case 7:
                initActorAsType2(ctx->obj, (s32)item, ctx->unk58, 5.0f);
                setType2ActorVelocity(ctx->obj, 4.0f, 3.0f, 22.5f, 180.0f, 1.0f);
                if (self->unk14 & 0x20) {
                    ctx->frame.m[0][0] = item->pos[0] + ((f32)(rand() & 0x7F) - 64.0f) / (64.0f / item->rot[0]);
                    ctx->frame.m[0][1] = item->pos[1];
                    ctx->frame.m[0][2] = item->pos[2] + ((f32)(rand() & 0x7F) - 64.0f) / (64.0f / item->rot[0]);
                    d[0] = ctx->frame.m[0][0] - item->pos[0];
                    d[1] = ctx->frame.m[0][1] - item->pos[1];
                    d[2] = ctx->frame.m[0][2] - item->pos[2];
                    {
                        f32 len = vec3Length(d);

                        if (item->rot[0] < len) {
                            ctx->frame.m[0][0] = item->pos[0] + d[0] * (item->rot[0] / len);
                            ctx->frame.m[0][2] = item->pos[2] + d[2] * (item->rot[0] / len);
                        }
                    }
                    ctx->frame.m[0][1] = wrapAngleToCyclicRange(ctx->frame.m[0][0], ctx->frame.m[0][2], D_main_bss_80138058, NULL);
                    ctx->frame.m[1][0] = ((f32)(rand() & 0x7F) - 64.0f) * 0.015625f;
                    ctx->frame.m[1][1] = 0.0f;
                    ctx->frame.m[1][2] = ((f32)(rand() & 0x7F) - 64.0f) * 0.015625f;
                    normalize_vector(ctx->frame.m[1]);
                }
                break;
            case 6:
                initActorAsType3(ctx->obj, (s32)item, ctx->unk58, 5.0f);
                setType3ActorParams(ctx->obj, 4.0f, 3.0f, 22.5f, 180.0f, 1.0f);
                if (self->unk14 & 0x20) {
                    ctx->frame.m[0][0] = item->pos[0] + fabsfAsm(((f32)(rand() & 0x7F) - 64.0f) / (64.0f / item->scale[0]));
                    ctx->frame.m[0][2] = item->pos[2] + fabsfAsm(((f32)(rand() & 0x7F) - 64.0f) / (64.0f / item->scale[2]));
                    ctx->frame.m[0][1] = wrapAngleToCyclicRange(ctx->frame.m[0][0], ctx->frame.m[0][2], D_main_bss_80138058, NULL);
                    ctx->frame.m[1][0] = ((f32)(rand() & 0x7F) - 64.0f) * 0.015625f;
                    ctx->frame.m[1][1] = 0.0f;
                    ctx->frame.m[1][2] = ((f32)(rand() & 0x7F) - 64.0f) * 0.015625f;
                    normalize_vector(ctx->frame.m[1]);
                }
                break;
            }
            updateObjectFlags110(ctx->obj, 4, 0);
        }
        ctx->path = allocateAndInitCraftNpcContext(ctx->scale, ctx->scale, 10);
        ctx->path->unk14 = 1.0f;
        ctx->path->unk10 = 0.0f;
        ctx->path->unk18 = 0.8f;
        break;
    case 2:
        if (ctx->path != NULL) {
            rs_free(ctx->path);
        }
        initActorRenderDescriptorIfUninit(ctx->obj, getNpcCurrentHealth(ctx->obj) < 1, (void *)ctx->tmpl, 0, &ctx->tmpl->objective);
        clearPendingAndDestroyChildNpc(&ctx->obj);
        releaseMeshAsset(ctx->mesh);
        return 1;
    case 3:
        dt = *(f32 *)arg2;
        if (gCurrentLevel == 0x14) {
            struct GtTemplate *t = ctx->tmpl;

            if ((t->unk60 != 0 && gObjectiveBooleans[t->unk60 - 1] == 0) ||
                (t->unk64 != 0 && gObjectiveCounts[t->unk64 - 1] < t->unk68)) {
                destroyNpcSlotByIndex(self->unk16);
                return 1;
            }
        }
        switch (ctx->state) {
        case 0:
            ctx->state = 1;
        case 1:
            ctx->frameIdx = getPoolEntryFrameIndex(D_main_bss_801399E8[ctx->anim].run);
            func_mission_overlay_800AA6D0((void *)ctx, dt, ctx->tmpl->unk34);
            dispatchEffectByActorType(ctx->obj, dt);
            if (ctx->anim == 0) {
                if (gGameSettings.unk23 != 0) {
                    if (ctx->frameIdx >= 2) {
                        if (func_mission_overlay_800EFDE0((s32)ctx->obj, ctx->tmpl->unkA8, 6, dt)) {
                            ctx->state = 1;
                        }
                        tickFighterSquadronWithSplinePaths(ctx, dt);
                        transformCraftAnchorsApplySubFx3(ctx, dt);
                    }
                } else {
                    ctx->timer += dt;
                    if (ctx->timer >= 1.0f) {
                        ctx->timer -= 1.0f;
                        if (func_mission_overlay_800EFDE0((s32)ctx->obj, ctx->tmpl->unkA8, 6, dt)) {
                            ctx->state = 1;
                        }
                        tickFighterSquadronWithSplinePaths(ctx, dt);
                        transformCraftAnchorsApplySubFx3(ctx, dt);
                    }
                }
            }
            break;
        case 3:
            if ((ctx->frameIdx = getPoolEntryFrameIndex(D_main_bss_801399E8[0].run)) == 0) {
                gtSwapMesh(ctx, 1);
                ctx->state = 4;
                ctx->unk66 = 0;
            } else {
                func_mission_overlay_800AA6D0((void *)ctx, dt, ctx->tmpl->unk34);
                dispatchEffectByActorType(ctx->obj, dt);
            }
            break;
        case 4:
            if ((ctx->frameIdx = getPoolEntryFrameIndex(D_main_bss_801399EA)) == 0 && ctx->unk66 == 1) {
                gtSwapMesh(ctx, 0);
                ctx->state = 1;
            } else if (ctx->frameIdx == 4) {
                gtFireCue(ctx, dt, 1.0f, 0.0f);
                ctx->unk66 = 1;
            }
            break;
        case 2:
            spawnNpcType0xAFromTemplate((s32)ctx, ctx->radius * 3.0f);
            play3DSoundEvent(NULL, (void *)ctx, (void *)ctx->frame.m[3], 24.0f, 0.5f, 0, 0x4E, 0x78, 0x3C);
            destroyNpcSlotByIndex(self->unk16);
            return 1;
        }
        if (ctx->tmpl->unk88 == 0 || isNpcWithinActiveReferenceRange(ctx->frame.m[0]) != 0) {
            ctx->outOfRange = 0;
        } else if (++ctx->outOfRange >= 0x15) {
            destroyNpcSlotByIndex(self->unk16);
            return 1;
        }
        destroyObjectOwnedNpcSlot(ctx->obj);
        return 1;
    case 4:
        {
            struct GtDrawMsg *draw = arg2;

            mat34CrossRowsAndCopyPos(ctx->mesh->meshdef0[0].mtx, ctx->frame.m, ctx->scale);
            addNpcToVisibilityBucket(draw->render, ctx->mesh, ctx->frame.m, ctx->radius);
            if (ctx->path != NULL) {
                advanceNpcOnCurvedPath(draw->nodes, draw->render, &ctx->frame.basis, ctx->path);
            }
        }
        return 1;
    case 5:
        {
            struct GtHitMsg *hit = arg2;

            if (getNpcCurrentHealth(ctx->obj) > 0) {
                play3DSoundEvent(NULL, (void *)ctx, (void *)ctx->frame.m[3], 24.0f, 0.5f, 0, 0xC, 0x78, 0x3C);
                if (getObjectDetailLevel(ctx->obj) == 1 && D_main_bss_80130B39 == 0) {
                    func_mission_overlay_800EFD6C(500);
                }
                if (dealDamageToNpc(ctx->obj, hit->unk06) <= 0) {
                    ctx->state = 2;
                    unregisterAndFreeNpcSlot(ctx->slot50, self);
                    unregisterAndFreeNpcSlot(ctx->slot52, self);
                    unregisterAndFreeNpcSlot(ctx->slot54, self);
                    if (ctx->slot56 != 0xFFFF) {
                        unregisterAndFreeNpcSlot(ctx->slot56, self);
                    }
                    popNpcSlotFromTail(D_main_bss_80139560[10], self);
                    {
                        struct GtTemplate *t = ctx->tmpl;
                        datItemSetObjectiveBooleanCount(t->objective.v[2], t->objective.v[3], t->objective.v[0],
                                                        t->objective.v[1], t->objective.v[4], ctx->tmpl->objective.v[5]);
                    }
                    tallyMidDetailObject(self);
                    clearPendingChildNpc(ctx->obj);
                    setObjectFlagBit4((void *)self);
                }
            }
            if (hit->unk00 != 0xFFFF) {
                destroyNpcSlotByIndex(hit->unk00);
            }
        }
        return 1;
    case 9:
        {
            struct GtSetMsg *set = arg2;

            switch (set->unk18) {
            case 1:
                setType1ActorParams(ctx->obj, set->unk00.asFloat, set->unk09, set->unk0A, set->unk08, set->unk04);
                return 1;
            case 8:
                if (getNpcCurrentHealth(ctx->obj) > 0) {
                    unregisterAndFreeNpcSlot(ctx->slot52, self);
                    ctx->slot52 = popNpcSlotFromTail(D_main_bss_80139560[set->unk00.asInt == 1 ? 0x17 : 0x16], self);
                    unregisterAndFreeNpcSlot(ctx->slot54, self);
                    ctx->slot54 = popNpcSlotFromTail(D_main_bss_80139560[set->unk00.asInt == 1 ? 7 : 9], self);
                    if (ctx->slot56 != 0xFFFF) {
                        unregisterAndFreeNpcSlot(ctx->slot56, self);
                        if (ctx->tmpl->unkA4 != 0) {
                            ctx->slot56 = popNpcSlotFromTail(D_main_bss_80139560[set->unk00.asInt == 1 ? 0xD : 0xC], self);
                        }
                    }
                    setObjectDetailLevel(ctx->obj, set->unk00.asInt);
                }
                return 1;
            case 9:
                play3DSoundEvent(NULL, (void *)ctx, (void *)ctx->frame.m[3], 24.0f, 0.5f, 0, 0x4E, 0x78, 0x3C);
                {
                    struct GtTemplate *t = ctx->tmpl;
                    datItemSetObjectiveBooleanCount(t->objective.v[2], t->objective.v[3], t->objective.v[0],
                                                    t->objective.v[1], t->objective.v[4], ctx->tmpl->objective.v[5]);
                }
                spawnSplineWalkerCraft(ctx, ctx->scale, ctx->scale, 0xC);
                destroyNpcSlotByIndex(self->unk16);
                return 1;
            }
        }
        break;
    case 7:
        dispatchSlotAction5IfActive((s32)self, arg2);
        break;
    }
    return 1;
}

s32 playAttachmentCueNoTexture(void *arg0) {
    AttachMtx mtx;
    f32 progress;
    u8 *npc = *(u8 **)((u8 *)arg0 + 4);
    u8 r;

    mtx = *(AttachMtx *)npc;
    mtx.m[1] -= *(f32 *)(npc + 0x44) * 2.4f;
    resolveNpcAttachmentPos(*(s32 *)(npc + 0x38), &mtx, 10.0f, 45.0f);
    r = tickProgressChannel(*(s32 *)(npc + 0x38), &mtx, 0, &progress);
    if (r == 1) {
        triggerCueWithSlotEffect(*(s32 *)(npc + 0x38), 6, &mtx, D_mission_overlay_8010B0BC, r, 10.0f, progress);
        play3DSoundEvent(0, (struct Unk3DVecCopy *)npc, (struct Unk3DVecCopy *)(npc + 0x24), 12.0f, 0.8f, 0, 0x1D, 0x6E, 0x28);
    }
    return 0;
}

void applyCraftAnimDetailParamsB(void *arg0) {
    u8 *npc = *(u8 **)((u8 *)arg0 + 4);

    *(s16 *)(npc + 0x64) = 0;
    *(f32 *)(npc + 0x58) = *(f32 *)(*(u8 **)(npc + 0x34) + 0x90);
    *(f32 *)(npc + 0x5C) = 10.0f;
    setNpcHealth(*(s32 *)(npc + 0x38), *(u8 **)(npc + 0x34) + 0x6C, *(u8 **)(npc + 0x34));
    setObjectDetailLevel(*(s32 *)(npc + 0x38), *(s32 *)(*(u8 **)(npc + 0x34) + 0xA0));
    if (*(s16 *)(npc + 0x60) == 0) {
        initActorMotionParams((struct UnkActorMotion *)*(s32 *)(npc + 0x38), ((f32 *)(*(u8 **)(npc + 0x34) + 0xAC))[D_main_bss_80137CE4], ((f32 *)(*(u8 **)(npc + 0x34) + 0xB0))[D_main_bss_80137CE4], ((f32 *)(*(u8 **)(npc + 0x34) + 0xB4))[D_main_bss_80137CE4], ((f32 *)(*(u8 **)(npc + 0x34) + 0xB8))[D_main_bss_80137CE4]);
        initObjectAnimSubstruct((u8 *)*(s32 *)(npc + 0x38), 1.0f, 0.0f, 1.0f, 0.0f, playAttachmentCueNoTexture, 0, 10.0f, 15.0f, 0.0f);
    }
}

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0E7DD0", fake_func_800E8A34);
