#include "common.h"
#include "game_settings.h"
#include "main/98960.h"
#include "PR/ultratypes.h"

#include "common_types.h"
#include "levels.h"
#include "mission_overlay/0EA6E0.h"
#include "main/02420.h"
#include "main/04030.h"
#include "main/1D000.h"
#include "main/3F160.h"
#include "main/192E0.h"
#include "main/47220.h"
#include "main/5A750.h"
#include "main/61290.h"
#include "main/65540.h"
#include "main/67690.h"
#include "main/6C310.h"
#include "main/700B0.h"
#include "main/738F0.h"
#include "main/bss_80130B10.h"
#include "main/bss_80139020.h"
#include "mission_overlay/0AB2D0.h"
#include "mission_overlay/0ECD10.h"
#include "mission_overlay/0F0980.h"
#include "mission_overlay/0F09E0.h"
#include "mission_overlay/0F3E90.h"
/* The header declares it returning u8; the caller here uses the full return register (no andi). */
#define checkAndReturnByteFlagAsU8 checkAndReturnByteFlagAsU8_hdr
#include "main/56F50.h"
#undef checkAndReturnByteFlagAsU8
s32 checkAndReturnByteFlagAsU8(void *, s32, void *, f32);

static inline f32 fabsfAsm(f32 x) { f32 r; __asm__ volatile("abs.s %0,%1" : "=f"(r) : "f"(x)); return r; }

struct AtPtVec3 {
    f32 x, y, z;
};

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

/* Same layout as in mission_overlay/0F09E0.c. */
struct UnkObjectiveArgs {
    s32 v[6];
};

/* Rows: position, forward, up, velocity. */
typedef union {
    Mat4x3 m;
    struct BankingBasis basis;
    struct AtPtVec3 row[4];
} AtPtFrame;

/* The level dat item an AT-PT is placed from. */
struct AtPtTemplate {
    u8 unk00[0x10];
    f32 pos[3];                         /* 0x10 */
    f32 rot[3];                         /* 0x1C */
    f32 scale[3];                       /* 0x28 */
    u16 unk34[0x1C];                    /* 0x34: to func_mission_overlay_800AA6D0 */
    s32 health;                         /* 0x6C */
    struct UnkObjectiveArgs objective;  /* 0x70 */
    s32 unk88;                          /* 0x88: destroy when out of range */
    s32 nameOffset;                     /* 0x8C */
    f32 unk90;                          /* 0x90: walk speed */
    f32 unk94;                          /* 0x94 */
    f32 unk98;                          /* 0x98 */
    f32 unk9C;                          /* 0x9C */
    s32 unkA0;                          /* 0xA0: detail level */
    s32 unkA4;                          /* 0xA4 */
    s32 unkA8;                          /* 0xA8: wants a fourth NPC slot */
    s32 unkAC;                          /* 0xAC: to func_mission_overlay_800EFDE0 */
    s32 unkB0;                          /* 0xB0: to func_mission_overlay_800EFDE0 */
    f32 unkB4[9];                       /* 0xB4: per-difficulty motion parameters, then the cue parameters */
    f32 unkD8[3];                       /* 0xD8: per-difficulty cue range */
};

/* Object record handled by this file (self->unk04). */
typedef struct {
    /* 0x00 */ AtPtFrame frame;
    /* 0x30 */ struct D_main_bss_801394E8_type *mesh;
    /* 0x34 */ struct AtPtTemplate *tmpl;
    /* 0x38 */ void *obj;
    /* 0x3C */ struct meshdef0_inner *gunMat;
    /* 0x40 */ struct meshdef0_inner *barrelMat;
    /* 0x44 */ struct meshdef0 *gunPart;
    /* 0x48 */ struct meshdef0 *barrelPart;
    /* 0x4C */ struct CraftNpcCtx *path;
    /* 0x50 */ f32 radius;
    /* 0x54 */ f32 scale;
    /* 0x58 */ f32 unk58;
    /* 0x5C */ f32 fade;
    /* 0x60 */ f32 recoil;
    /* 0x64 */ f32 unk64;
    /* 0x68 */ f32 unk68;
    /* 0x6C */ s16 state;
    /* 0x6E */ s16 unk6E;
    /* 0x70 */ f32 unk70;
    /* 0x74 */ f32 unk74;
    /* 0x78 */ u16 unk78;
    /* 0x7A */ u16 slot7A;
    /* 0x7C */ u16 slot7C;
    /* 0x7E */ u16 pad7E;
    /* 0x80 */ u16 slot80;
    /* 0x82 */ u16 slot82;
    /* 0x84 */ s16 animIdx;
    /* 0x86 */ s16 pad86;
    /* 0x88 */ void *anim[3];
    /* 0x94 */ s32 animSlot;
    /* 0x98 */ s32 chan;
    /* 0x9C */ f32 phase;
    /* 0xA0 */ f32 dur;
    /* 0xA4 */ f32 rate;
    /* 0xA8 */ f32 unkA8;
    /* 0xAC */ s32 unkAC;
    /* 0xB0 */ u8 unkB0;
    /* 0xB1 */ u8 unkB1;
    /* 0xB2 */ u8 unkB2;
    /* 0xB3 */ u8 pendingState;
    /* 0xB4 */ s32 outOfRange;
} AtPt;

struct AtPtSlot {
    u8 unk00[4];
    AtPt *ctx; /* 0x04 */
};

void initObjectAnimAndDetail(struct AtPtSlot *arg0);
s32 spawnObjectImpactEffectWithSound(struct AtPtSlot *arg0, s32 arg1);

extern s32 D_main_bss_80137CE4;

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0EA6E0", initObjectAnimAndDetail);

#if 0
// NON_MATCHING: score 3 - by hand (check_func shows 57: build/ref still splits it at 800E9B10); target loads the second ctx->tmpl into v0 for the addu and copies it to s0 in the jal delay slot, mine loads it straight into s0
void initObjectAnimAndDetail(struct AtPtSlot *arg0) {
    AtPt *ctx;
    struct AtPtTemplate *tmpl;

    ctx = arg0->ctx;
    if (setNpcHealth(ctx->obj, &ctx->tmpl->health, (void *)ctx->tmpl) > 0) {
        ctx->state = 0;
        ctx->recoil = 0.0f;
        ctx->unk6E = 0;
        ctx->fade = 1.0f;
        ctx->unk58 = (D_main_bss_80137CE4 + ctx->tmpl->unkB4)[2] * 10.0f;
        tmpl = ctx->tmpl;
        initActorMotionParams(ctx->obj, (D_main_bss_80137CE4 + tmpl->unkB4)[0], (D_main_bss_80137CE4 + tmpl->unkB4)[1],
                              (D_main_bss_80137CE4 + tmpl->unkB4)[3], (D_main_bss_80137CE4 + tmpl->unkB4)[4]);
        initObjectAnimSubstruct(ctx->obj, tmpl->unkB4[5], tmpl->unkB4[6], tmpl->unkB4[7], tmpl->unkB4[8],
                                spawnObjectImpactEffectWithSound, 0, 10.0f, 15.0f, 0.0f);
        setObjectDetailLevel(ctx->obj, ctx->tmpl->unkA0);
    } else {
        ctx->state = 3;
    }
}
#endif

extern f32 D_mission_overlay_8010B184[];
extern u8 D_mission_overlay_8010B198[];
extern f32 D_mission_overlay_8010B19C[];
extern u8 D_mission_overlay_8010B1AC[];
extern f32 D_mission_overlay_8010B1B0[];
extern u8 D_mission_overlay_8010B1B8[];

void playStateGatedDestroySound(AtPt *o, f32 dt, u8 arg2) {
    f32 *tbl;
    u8 *flags;
    f32 t;

    switch (o->animIdx) {
    case 0:
        tbl = D_mission_overlay_8010B184;
        flags = D_mission_overlay_8010B198;
        break;
    case 1:
        tbl = D_mission_overlay_8010B19C;
        flags = D_mission_overlay_8010B1AC;
        break;
    case 2:
        tbl = D_mission_overlay_8010B1B0;
        flags = D_mission_overlay_8010B1B8;
        break;
    default:
        return;
    }
    t = o->unk70 + dt / o->dur;
    o->unk70 = t;
    if (t > 1.0f) {
        o->unk78 = 0;
        o->unk70 = o->phase;
        o->unk74 = tbl[0];
        return;
    }
    if (arg2 == 0 && o->unk74 <= t) {
        if (flags[(s16)o->unk78++] == 0) {
            play3DSoundEvent(0, (struct Unk3DVecCopy *)o, (struct Unk3DVecCopy *)o->frame.m[3], 12.0f, 0.3f, 0, 0x62, 0x78, 0x28);
        } else {
            play3DSoundEvent(0, (struct Unk3DVecCopy *)o, (struct Unk3DVecCopy *)o->frame.m[3], 12.0f, 0.3f, 0, 0x63, 0x78, 0x28);
        }
        o->unk74 = tbl[(s16)o->unk78];
    }
}

extern f32 D_mission_overlay_8010B178[];

s32 spawnObjectImpactEffectWithSound(struct AtPtSlot *arg0, s32 arg1) {
    Mat4x3 sp28;
    /* slot message; the trailing words are unused here but set the stack frame size */
    struct {
        s16 a;
        s16 b;
        s32 sp58[2];
        f32 c;
        f32 d;
        s32 pad[2];
    } sp58;
    s32 result;
    AtPt *obj;

    obj = arg0->ctx;
    lookupHmtTextureByName(obj->mesh, (u8 *)"a_b", arg1, (f32 *)sp28, 0, 0);
    if (arg1 == 0) {
        setObjectSubstructF10IfReady(obj->obj, 0.06666667f, 0);
        obj->fade = 0.0f;
    }
    result = tickProgressChannel(obj->obj, (f32 *)sp28, 0, 0);
    if (result == 1) {
        sp58.a = 0;
        sp58.b = getObjectNpcTypeId(obj->obj);
        sp58.c = 5.0f;
        sp58.d = *(D_main_bss_80137CE4 + obj->tmpl->unkD8); /* index first: addu (idx, base) */
        slotDispatcherIter(triggerCueWithSlotEffect(obj->obj, 4, (f32 *)sp28, D_mission_overlay_8010B178, result, 10.0f, -1.0f), 0xA, (void *)&sp58);
        play3DSoundEvent(0, (struct Unk3DVecCopy *)obj, (struct Unk3DVecCopy *)obj->frame.m[3], 20.0f, 0.4f, 0, 0xD, 0x78, 0x28);
    }
    return 0;
}

extern f32 D_mission_overlay_8010B16C[];

typedef struct { f32 x, y, z; } AimVec3;

void computeNpcOrientationFromAimVectors(AtPt *npc, f32 dt) {
    f32 mtx[12];
    f32 inv[12];
    f32 dir[3];
    f32 v80[3];
    f32 v90[3];
    f32 meshbuf[12];
    f32 ang;
    f32 lim;
    f32 b;

    if (isPendingChildNpcActive(npc->obj) == 1 && computeActorAnchorDeltaAfterLOS(npc->obj) == 1) {
        f32 axis[4];
        f32 q[4];
        f32 cr[4];
        f32 t1[4];
        f32 t2[4];

        computeAnchorRelativePositionByDistanceRatio(npc->frame.m[0], (void *)getObjectMeshTransformOrLocal(npc->obj, (u8 *)meshbuf), 10.0f, v90);
        mat34CrossRowsAndCopyPos((void *)mtx, npc->frame.m, 1.0f);
        mat3x3InverseInto((void *)inv, (void *)mtx);
        transformVec3ByMat34((void *)inv, v90, v80);
        v80[0] += npc->scale * -0.033912f;
        v80[1] += npc->scale * 13.6147f;
        v80[2] += npc->scale * -6.70809f;
        vec3NormalizeInto(dir, v80);
        buildRotationMatrixSlot0((void *)mtx, npc->unk68);
        composeRotationMatrixSlot1((void *)mtx, npc->unk64);
        transformVec3ByMat34((void *)mtx, D_mission_overlay_8010B16C, v80);
        ang = constMinusSinfApprox(vec3Dot(v80, dir)) * 57.29578f;
        if (0.001f < ang) {
            lim = npc->unk58 * dt;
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
            ang = constMinusSinfApprox(vec3Dot(D_mission_overlay_8010B16C, axis) / (vec3Length(D_mission_overlay_8010B16C) * vec3Length(axis))) * 57.29578f;
            *(AimVec3 *)t1 = *(AimVec3 *)D_mission_overlay_8010B16C;
            t1[1] = 0.0f;
            *(AimVec3 *)t2 = *(AimVec3 *)axis;
            t2[1] = 0.0f;
            vec3Cross(cr, t1, t2);
            if (!(0.0f <= cr[1])) {
                ang = -ang;
            }
            buildRotationMatrixSlot1((void *)mtx, -ang);
            transformVec3ByMat34((void *)mtx, dir, axis);
            axis[0] = 0.0f;
            npc->unk64 = ang;
            b = constMinusSinfApprox(vec3Dot(D_mission_overlay_8010B16C, axis) / (vec3Length(D_mission_overlay_8010B16C) * vec3Length(axis))) * 57.29578f;
            if (!(axis[1] <= 0.0f)) {
                b = -b;
            }
            npc->unk68 = b;
            if (25.0f < npc->unk64) {
                npc->unk64 = 25.0f;
            } else if (npc->unk64 < -25.0f) {
                npc->unk64 = -25.0f;
            }
            if (25.0f < npc->unk68) {
                npc->unk68 = 25.0f;
            } else if (npc->unk68 < -25.0f) {
                npc->unk68 = -25.0f;
            }
        }
    } else {
        f32 m[12];
        f32 r[4];
        f32 v[4];
        f32 axis[4];
        f32 q[4];
        f32 cr[4];
        f32 t1[4];
        f32 t2[4];

        buildRotationMatrixSlot0((void *)m, npc->unk68);
        composeRotationMatrixSlot1((void *)m, npc->unk64);
        transformVec3ByMat34((void *)m, D_mission_overlay_8010B16C, v);
        ang = constMinusSinfApprox(vec3Dot(D_mission_overlay_8010B16C, v)) * 57.29578f;
        if (0.001f < ang) {
            if (npc->unk58 * (dt * 30.0f) < ang) {
                ang = npc->unk58 * (dt * 30.0f);
            }
            vec3Cross(axis, v, D_mission_overlay_8010B16C);
            normalize_vector(axis);
            quatFromAxisAngle(q, axis, ang);
            rotateVec3ByQuat(q, v, r);
            axis[1] = 0.0f;
            axis[0] = r[0];
            axis[2] = r[2];
            ang = constMinusSinfApprox(vec3Dot(D_mission_overlay_8010B16C, axis) / (vec3Length(D_mission_overlay_8010B16C) * vec3Length(axis))) * 57.29578f;
            *(AimVec3 *)t1 = *(AimVec3 *)D_mission_overlay_8010B16C;
            t1[1] = 0.0f;
            *(AimVec3 *)t2 = *(AimVec3 *)axis;
            t2[1] = 0.0f;
            vec3Cross(cr, t1, t2);
            if (!(0.0f <= cr[1])) {
                ang = -ang;
            }
            buildRotationMatrixSlot1((void *)m, -ang);
            transformVec3ByMat34((void *)m, r, axis);
            axis[0] = 0.0f;
            npc->unk64 = ang;
            b = constMinusSinfApprox(vec3Dot(D_mission_overlay_8010B16C, axis) / (vec3Length(D_mission_overlay_8010B16C) * vec3Length(axis))) * 57.29578f;
            if (!(axis[1] <= 0.0f)) {
                b = -b;
            }
            npc->unk68 = b;
        }
    }
}

extern void clearModelAnimChannelEntry(s32);
extern void releaseModelAnimSlot(s32);
extern s32 flattenAnimTreeAndAllocateSlot(void *, void *);
extern s32 markModelAnimChannelEntryActive(s32, s32);
extern void setModelAnimSlotCycleDuration(s32, f32);

void func_mission_overlay_800EA470(AtPt *arg0) {
    clearModelAnimChannelEntry(arg0->chan);
    releaseModelAnimSlot(arg0->animSlot);
    switch (arg0->pendingState) {
    case 1:
        arg0->animIdx = 2;
        arg0->dur = 1.0f / (arg0->dur * arg0->rate);
        arg0->rate = 0.14400001f / arg0->scale;
        break;
    case 2:
        arg0->phase = 0.0f;
        arg0->animIdx = 1;
        arg0->dur = 1.0f / (arg0->dur * arg0->rate);
        arg0->rate = 0.074999996f / arg0->scale;
        break;
    case 3:
        arg0->animIdx = 0;
        arg0->dur = 1.0f / (arg0->dur * arg0->rate);
        arg0->rate = 0.06f / arg0->scale;
        break;
    default:
        return;
    }
    arg0->dur = 1.0f / (arg0->dur * arg0->rate);
    arg0->animSlot = flattenAnimTreeAndAllocateSlot(arg0->mesh->meshdef0[0].unknown_meshdef0_pointer1, arg0->anim[arg0->animIdx]);
    arg0->chan = markModelAnimChannelEntryActive(arg0->animSlot, 0);
    setModelAnimSlotCycleDuration(arg0->animSlot, arg0->dur);
    playStateGatedDestroySound(arg0, 10.0f, 1);
    arg0->pendingState = 0;
}

/* Spawn record when the AT-PT is a child of another NPC (slot flag 0x20). */
struct AtPtParentKind {
    u8 unk00[2];
    u8 unk02;
};

struct AtPtParent {
    char *name;                   /* 0x00 */
    struct AtPtParentKind *kind;  /* 0x04 */
    struct AtPtVec3 *pos;         /* 0x08 */
    struct AtPtTemplate *tmpl;    /* 0x0C */
};

/* Message 4 (draw). */
struct AtPtDrawMsg {
    struct UnkRenderCtx *render;  /* 0x00 */
    s32 unk04;
    struct CraftNode **nodes;     /* 0x08 */
};

/* Message 5 (hit). */
struct AtPtHitMsg {
    u16 unk00;                    /* 0x00: projectile slot */
    u16 unk02;                    /* 0x02: attacker */
    u16 unk04;
    u16 unk06;                    /* 0x06: damage */
};

/* Message 9. */
struct AtPtSetMsg {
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

/* The camera object; its view matrix holds the camera position in row 3. */
struct AtPtCamera {
    u8 pad00[0x28];
    Mat4x3 view;                  /* 0x28 */
};

extern f32 D_mission_overlay_8010C0C0;
extern f32 D_mission_overlay_8010B160[3];
extern struct AtPtCamera *D_main_bss_80138D1C;
extern u8 D_main_bss_80138058[];

struct D_main_bss_801394E8_type *walkMeshdef0List(char *);
void *lookupHmtMaterialByName(void *, char *, void *);
void seekAllModelAnimChannelsInSlotToTime(s32, f32);
void transformMeshPartIntoWorld(struct D_main_bss_801394E8_type *, f32 *);
void spawnByteAnimDebrisDefault(f32 *);
s32 sampleTerrainAtNpcPosition(f32 *, f32 *, void *, f32 *);
void parseModelAnimType2Entry(s32);

/* Turns the frame by the aim angles for the line-of-sight test, then restores it. */
static inline s32 atPtAimHasLos(AtPt *ctx) {
    AtPtFrame saved;
    Mat4x3 mtx;
    s32 hit;

    hit = 0;
    if (isPendingChildNpcActive(ctx->obj) == 1) {
        saved = ctx->frame;
        buildRotationMatrixSlot0(mtx, ctx->unk68);
        composeRotationMatrixSlot1(mtx, ctx->unk64);
        transformVec3ByMat34(mtx, saved.m[1], ctx->frame.m[1]);
        transformVec3ByMat34(mtx, saved.m[2], ctx->frame.m[2]);
        if (validateActorTargetLOS(ctx->obj) == 1) {
            hit = 1;
        }
        ctx->frame = saved;
    }
    return hit;
}

s32 npcAtPtUpdate(struct D_80130BB8_type *self, u16 msg, void *arg2) {
    AtPt *ctx;
    struct AtPtTemplate *tmpl;
    struct AtPtParent *parent;
    char *name;
    f32 dt;
    f32 t;
    f32 inv;
    f32 step;
    f32 *pal;
    struct D_main_bss_801394E8_type *mesh;

    ctx = self->unk04;
    switch (msg) {
    case 1:
    case 8:
        tmpl = arg2;
        parent = arg2;
        if (!(self->unk14 & 0x20)) {
            ctx->tmpl = arg2;
            ctx->frame.m[0][0] = tmpl->pos[0];
            ctx->frame.m[0][1] = tmpl->pos[1];
            ctx->frame.m[0][2] = tmpl->pos[2];
            /* Integer add: a char * add puts the operands of the addu the other way round. */
            name = (char *)(tmpl->nameOffset + (s32)tmpl);
        } else {
            tmpl = parent->tmpl;
            ctx->tmpl = tmpl;
            if (parent->kind->unk02 == 3) {
                ctx->frame.row[0] = *parent->pos;
                name = parent->name;
            } else {
                name = "-";
                ctx->frame.m[0][0] = 0.0f;
                ctx->frame.m[0][1] = 0.0f;
                ctx->frame.m[0][2] = 0.0f;
            }
        }
        /* The mesh store comes from v0 and the copy in a0 is used for the palette. */
        mesh = ctx->mesh = walkMeshdef0List("atpt_imp");
        if (gGameSettings.unk23 != 0) {
            pal = D_mission_overlay_8010B160;
        } else {
            pal = &D_mission_overlay_8010B160[2];
        }
        mesh->unk04 = pal;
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
        ctx->slot7A = popNpcSlotFromTail(D_main_bss_80139560[14], self);
        ctx->slot7C = popNpcSlotFromTail(D_main_bss_80139560[tmpl->unkA0 == 1 ? 0x17 : 0x16], self);
        ctx->gunMat = lookupHmtMaterialByName(ctx->mesh, "rohr_tra", &ctx->gunPart);
        ctx->barrelMat = lookupHmtMaterialByName(ctx->mesh, "barrel_t", &ctx->barrelPart);
        ctx->slot80 = popNpcSlotFromTail(D_main_bss_80139560[tmpl->unkA0 == 1 ? 7 : 9], self);
        if (tmpl->unkA8 != 0) {
            ctx->slot82 = popNpcSlotFromTail(D_main_bss_80139560[tmpl->unkA0 == 1 ? 0xD : 0xC], self);
        } else {
            ctx->slot82 = 0xFFFF;
        }
        ctx->radius = ctx->mesh->object_entry->afloat_list[2] * ctx->scale;
        ctx->unk64 = 0.0f;
        ctx->unk68 = 0.0f;
        ctx->outOfRange = 0;
        ctx->path = allocateAndInitCraftNpcContext(ctx->scale * 6.0f, ctx->scale * 10.0f, 10);
        ctx->path->unk14 = 1.0f;
        ctx->path->unk4 = ctx->scale * 0.0f;
        ctx->path->unk10 = 0.0f;
        ctx->path->unk18 = 0.6f;
        createAndInitObject((struct UnkPooledObject **)&ctx->obj, 0, self, (void *)initObjectAnimAndDetail,
                            msg == 1 ? NULL : (void *)parent);
        if (*name != '-') {
            void *item = getLevelDatItemByName(name);

            initActorAsType1(ctx->obj, item, ctx->tmpl->unk90, ctx->tmpl->unk9C, ctx->tmpl->unk94, ctx->tmpl->unk98, 0.0f);
            updateObjectFlags110(ctx->obj, 0x17, 0);
        }
        ctx->animIdx = 0;
        ctx->unk70 = 0.0f;
        ctx->rate = 0.06f / ctx->scale;
        ctx->unk74 = D_mission_overlay_8010B184[0];
        ctx->unk78 = 0;
        ctx->pendingState = 0;
        ctx->anim[0] = load_model_animation("reb_stuff/atpt_walk");
        ctx->anim[1] = load_model_animation("reb_stuff/atpt_start");
        ctx->anim[2] = load_model_animation("reb_stuff/atpt_stop");
        ctx->animSlot = flattenAnimTreeAndAllocateSlot(ctx->mesh->meshdef0[0].unknown_meshdef0_pointer1, ctx->anim[ctx->animIdx]);
        ctx->chan = markModelAnimChannelEntryActive(ctx->animSlot, 0);
        ctx->phase = fabsfAsm(((f32)(rand() & 0x7F) - 64.0f) * 0.015625f);
        ctx->dur = 1.0f / (ctx->tmpl->unk90 * ctx->rate);
        setModelAnimSlotCycleDuration(ctx->animSlot, ctx->dur);
        seekAllModelAnimChannelsInSlotToTime(ctx->animSlot, 0.0f);
        return 1;
    case 2:
        if (ctx->anim[0] != NULL) {
            ctx->anim[0] = NULL;
            clearModelAnimChannelEntry(ctx->chan);
            releaseModelAnimSlot(ctx->animSlot);
        }
        rs_free(ctx->path);
        initActorRenderDescriptorIfUninit(ctx->obj, getNpcCurrentHealth(ctx->obj) < 1, (void *)ctx->tmpl, 0, &ctx->tmpl->objective);
        clearPendingAndDestroyChildNpc(&ctx->obj);
        releaseMeshAsset(ctx->mesh);
        return 1;
    case 3:
        dt = *(f32 *)arg2;
        /* Computed before the fade test, as in the target. */
        step = dt * 4.0f;
        if (ctx->fade < 1.0f) {
            t = ctx->fade + step;
            ctx->fade = t;
            if (t > 1.0f) {
                ctx->fade = 1.0f;
                ctx->recoil = 0.0f;
            } else if (t < 0.2f) {
                ctx->recoil = t * 5.0f;
            } else {
                ctx->recoil = 1.0f - (t - 0.2f) * 1.25f;
            }
        }
        switch (ctx->state) {
        case 0:
            ctx->state = 1;
        case 1:
            switch (ctx->animIdx) {
            case 0:
                func_mission_overlay_800AA6D0((void *)ctx, dt, ctx->tmpl->unk34);
                dispatchEffectByActorType(ctx->obj, dt);
                ctx->phase += dt / ctx->dur;
                if (ctx->phase >= 1.0f) {
                    ctx->phase -= 1.0f;
                    if (ctx->pendingState != 0) {
                        func_mission_overlay_800EA470(ctx);
                    }
                }
                playStateGatedDestroySound(ctx, dt, 0);
                break;
            case 1:
                func_mission_overlay_800AA6D0((void *)ctx, dt, ctx->tmpl->unk34);
                dispatchEffectByActorType(ctx->obj, dt);
                ctx->phase += dt / ctx->dur;
                if (ctx->phase >= 1.0f) {
                    /* Phase before the flag store: the other order reuses the sum through a mov.s. */
                    ctx->phase -= 1.0f;
                    ctx->pendingState = 3;
                    func_mission_overlay_800EA470(ctx);
                }
                playStateGatedDestroySound(ctx, dt, 0);
                break;
            case 2:
                if (ctx->phase < 1.0f) {
                    ctx->phase += dt / ctx->dur;
                    if (ctx->phase >= 1.0f) {
                        ctx->phase = 1.0f;
                        setType1ActorParams(ctx->obj, ctx->unkA8, ctx->unkB1, ctx->unkB2, ctx->unkB0, ctx->unkAC);
                    } else {
                        func_mission_overlay_800AA6D0((void *)ctx, dt, ctx->tmpl->unk34);
                        dispatchEffectByActorType(ctx->obj, dt);
                        playStateGatedDestroySound(ctx, dt, 0);
                    }
                } else {
                    dispatchEffectByActorType(ctx->obj, dt);
                    if (ctx->pendingState != 0) {
                        func_mission_overlay_800EA470(ctx);
                    }
                }
                break;
            }
            seekAllModelAnimChannelsInSlotToTime(ctx->animSlot, ctx->phase * ctx->dur);
            if (func_mission_overlay_800EFDE0((s32)ctx->obj, ctx->tmpl->unkAC, ctx->tmpl->unkB0, dt)) {
                ctx->state = 1;
            }
            computeNpcOrientationFromAimVectors(ctx, dt);
            if (atPtAimHasLos(ctx) == 1) {
                applyToObjectSubstructByFlag(ctx->obj, dt, 0.0f, 0);
            }
            break;
        case 2:
            /* The return inside the block frees its stack slots for message 4. */
            {
                struct AtPtVec3 at;
                struct AtPtVec3 dir;
                struct AtPtVec3 center;
                u8 col[4] = {0x9C, 0x52, 0x10, 0xFF};
                f32 sc;
                s32 n;
                s32 i;
                f32 a, b;

                sc = ctx->scale * 13.333f;
                transformMeshPartIntoWorld(ctx->mesh, &center.x);
                spawnNpcType0xAFromTemplate((s32)&center, ctx->radius * 3.0f);
                spawnByteAnimDebrisDefault(ctx->frame.m[0]);
                play3DSoundEvent(NULL, (void *)ctx, (void *)ctx->frame.m[3], 24.0f, 0.7f, 0, 0x21, 0x7D, 0x50);
                /* The level test sits after the spawns in the target and jumps back into them. */
                if (gGameSettings.unk23 != 0) {
                spawnFire:
                    spawnOrientedNpc(0x8002, (void *)&center, NULL, 0, sc * 0.75f, sc * 1.2f, 1.0f, 0.6f);
                    spawnOrientedNpc(0x8003, (void *)&center, NULL, (s32)col, sc * 0.6f, sc, 1.0f, 0.6f);
                } else {
                    /* s32: the target's decision tree uses slti (enum Level compares unsigned). */
                    switch ((s32)gCurrentLevel) {
                    case 3:
                    case 6:
                    case 9:
                    case 13:
                        break;
                    default:
                        goto spawnFire;
                    }
                }
                spawnDestructionEffectBurst(ctx->frame.m[0], 0xFFFF, 1.6f, sc * 1.6f, 1.4f, 1.0f);
                n = (s16)((s16)rand() % 3) + 4;
                for (i = 0; i < n; i++) {
                    composeRandomRotationMatrix(&at.x, &dir.x, ctx->radius * 0.5f, 0x3C, 0, 0);
                    at.x += center.x;
                    at.y += center.y;
                    at.z += center.z;
                    scaleVec3ByRandomRange(&dir.x, 3.0f, 4.0f);
                    a = fabsfAsm(((f32)(rand() & 0x7F) - 64.0f) / 12.8f) + 12.0f;
                    b = fabsfAsm(((f32)(rand() & 0x7F) - 64.0f) * 0.0078125f) + 1.4f;
                    spawnDebris1Npc((s32)&at, (s32)&dir, a, b, fabsfAsm(((f32)(rand() & 0x7F) - 64.0f) / 320.0f) + 0.2f);
                }
                /* 0x41666667: one ulp above 14.4f, probably a folded product in the original. */
                spawnSplineWalkerCraft(ctx, ctx->scale * 14.400001f, ctx->scale * 20.0f, 0xC);
                ctx->state = 3;
                destroyNpcSlotByIndex(self->unk16);
                return 1;
            }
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
            struct AtPtDrawMsg *draw = arg2;

            if (checkAndReturnByteFlagAsU8(draw->render, (s32)ctx->mesh, ctx, ctx->radius) != 0) {
                if (ctx->state != 3) {
                    struct AtPtVec3 below;
                    struct AtPtVec3 cam;
                    struct AtPtVec3 ray;
                    struct meshdef0 *part;
                    f32 (*m)[3];
                    s32 fl;

                    below.x = ctx->frame.m[0][0] - ctx->frame.m[1][0] * ctx->scale * 0.3f;
                    below.y = ctx->frame.m[0][1] - ctx->scale * 20.0f;
                    below.z = ctx->frame.m[0][2] - ctx->frame.m[1][2] * ctx->scale * 0.3f;
                    /* One matrix pointer for the camera view and the part matrices (s2 in the target). */
                    m = D_main_bss_80138D1C->view;
                    cam.x = m[3][0];
                    cam.y = m[3][1];
                    cam.z = m[3][2];
                    ray.x = below.x - cam.x;
                    ray.y = below.y - cam.y;
                    ray.z = below.z - cam.z;
                    if (sampleTerrainAtNpcPosition(&cam.x, &ray.x, D_main_bss_80138058, NULL) == 0) {
                        parseModelAnimType2Entry(ctx->animSlot);
                    }
                    part = ctx->gunPart;
                    m = ctx->gunMat->mtx;
                    addVec3At0x24(m, -part->somevector0[0], -part->somevector0[1], -part->somevector0[2]);
                    composeRotationMatrixSlot0(m, ctx->unk68);
                    composeRotationMatrixSlot1(m, ctx->unk64);
                    addVec3At0x24(m, part->somevector0[0], part->somevector0[1], part->somevector0[2]);
                    part = ctx->barrelPart;
                    m = ctx->barrelMat->mtx;
                    clearVec4QuadStruct(m);
                    if (part->flags & 1) {
                        addVec3At0x24(m, -part->somevector0[0], -part->somevector0[1], -part->somevector0[2]);
                    }
                    if (part->flags & 2) {
                        applyScaleToMat3x4(m, part->somevector1[0], part->somevector1[1], part->somevector1[2]);
                    }
                    if (part->flags & 4) {
                        composeQuatToMat3x4(m, part->somequat0);
                    }
                    addVec3At0x24(m, 0.0f, 0.0f, ctx->recoil * -2.0f);
                    fl = part->flags;
                    if ((fl & 9) == 9) {
                        addVec3At0x24(m, part->somevector2[0] + part->somevector0[0], part->somevector2[1] + part->somevector0[1],
                                      part->somevector2[2] + part->somevector0[2]);
                    } else if ((fl & 9) == 8) {
                        addVec3At0x24(m, part->somevector2[0], part->somevector2[1], part->somevector2[2]);
                    } else if (fl & 1) {
                        addVec3At0x24(m, part->somevector0[0], part->somevector0[1], part->somevector0[2]);
                    }
                }
                mat34CrossRowsAndCopyPos(ctx->mesh->meshdef0[0].mtx, ctx->frame.m, ctx->scale);
                addNpcToVisibilityBucket(draw->render, ctx->mesh, ctx->frame.m, ctx->radius);
            } else {
                enqueueMeshTypeForCleanup((void *)ctx->mesh);
                mat34CrossRowsAndCopyPos(ctx->mesh->meshdef0[0].mtx, ctx->frame.m, ctx->scale);
            }
            if (ctx->path != NULL) {
                advanceNpcOnCurvedPath(draw->nodes, draw->render, &ctx->frame.basis, ctx->path);
            }
        }
        return 1;
    case 5:
        {
            struct AtPtHitMsg *hit = arg2;

            if (getNpcCurrentHealth(ctx->obj) > 0) {
                extrapolateNpcPositionForCurrentMode((void *)hit);
                play3DSoundEvent(NULL, (void *)ctx, (void *)ctx->frame.m[3], 24.0f, 0.5f, 0, 0x2A, 0x7D, 0x50);
                if (dealDamageToNpc(ctx->obj, hit->unk06) <= 0) {
                    ctx->state = 2;
                    unregisterAndFreeNpcSlot(ctx->slot7A, self);
                    unregisterAndFreeNpcSlot(ctx->slot7C, self);
                    unregisterAndFreeNpcSlot(ctx->slot80, self);
                    if (ctx->slot82 != 0xFFFF) {
                        unregisterAndFreeNpcSlot(ctx->slot82, self);
                    }
                    popNpcSlotFromTail(D_main_bss_80139560[10], self);
                    {
                        struct AtPtTemplate *t = ctx->tmpl;
                        datItemSetObjectiveBooleanCount(t->objective.v[2], t->objective.v[3], t->objective.v[0],
                                                        t->objective.v[1], t->objective.v[4], ctx->tmpl->objective.v[5]);
                    }
                    tallyMidDetailObject(self);
                    clearPendingChildNpc(ctx->obj);
                    setObjectFlagBit4((void *)self);
                } else if (hit->unk02 != 0xFFFF && getObjectDetailLevel(ctx->obj) == 0 && hit->unk02 == getPlayerField2(0)
                           && D_mission_overlay_8010C0C0 < D_main_bss_80130BA4) {
                    s32 clip;

                    D_mission_overlay_8010C0C0 = D_main_bss_80130BA4 + 20.0f;
                    /* Nested if/else: the && form puts the 0x217 arm in the fall-through. */
                    if (gCurrentLevel == 0xB) {
                        if (rand() & 1) {
                            clip = 0x1F0;
                        } else {
                            clip = 0x217;
                        }
                    } else {
                        clip = 0x217;
                    }
                    playSpeechClip(clip, 0x73, 0.0f, 0);
                }
            }
            if (hit->unk00 != 0xFFFF) {
                destroyNpcSlotByIndex(hit->unk00);
            }
        }
        return 1;
    case 9:
        {
            struct AtPtSetMsg *set = arg2;
            s32 kind = set->unk18;

            switch (kind) {
            case 1:
                ctx->unkB1 = set->unk09;
                ctx->unkB2 = set->unk0A;
                ctx->unkB0 = set->unk08;
                ctx->unkAC = set->unk04;
                ctx->unkA8 = set->unk00.asFloat;
                ctx->pendingState = 1;
                break;
            case 2:
                ctx->dur = 1.0f / (set->unk00.asFloat * ctx->rate);
                setModelAnimSlotCycleDuration(ctx->animSlot, ctx->dur);
                return 1;
            case 3:
                ctx->pendingState = 2;
                break;
            case 8:
                if (getNpcCurrentHealth(ctx->obj) > 0) {
                    unregisterAndFreeNpcSlot(ctx->slot7C, self);
                    ctx->slot7C = popNpcSlotFromTail(D_main_bss_80139560[set->unk00.asInt == 1 ? 0x17 : 0x16], self);
                    unregisterAndFreeNpcSlot(ctx->slot80, self);
                    ctx->slot80 = popNpcSlotFromTail(D_main_bss_80139560[set->unk00.asInt == 1 ? 7 : 9], self);
                    if (ctx->slot82 != 0xFFFF) {
                        unregisterAndFreeNpcSlot(ctx->slot82, self);
                        if (ctx->tmpl->unkA8 != 0) {
                            ctx->slot82 = popNpcSlotFromTail(D_main_bss_80139560[set->unk00.asInt == 1 ? 0xD : 0xC], self);
                        }
                    }
                    setObjectDetailLevel(ctx->obj, set->unk00.asInt);
                }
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

void resetObjectPoolListHead(void) {
    D_mission_overlay_8010C0C0 = 0.0f;
}

/* Garbage words in the alignment padding after the last literal. */
__asm__(".section .rodata\n"
        ".word 0xE4400000\n"
        ".word 0x8FC20020\n"
        ".section .text\n");
