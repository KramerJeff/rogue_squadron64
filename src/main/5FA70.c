#include "common.h"

#include "main/5FA70.h"
#include "main/3F160.h"
#include "main/192E0.h"

f32 constMinusSinfApprox(f32);
f32 vec3Dot(f32 *, f32 *);
f32 vec3Length(f32 *);
void vec3Cross(f32 *, f32 *, f32 *);
void quatFromAxisAngle(f32 *, f32 *, f32);
void quatMultiply(f32 *, f32 *, f32 *);
void rotateVec3ByQuat(f32 *, f32 *, f32 *);
void orthonormalizeFrame(f32 *);

static inline f32 fabsfAsm(f32 x) { f32 r; __asm__ volatile("abs.s %0,%1" : "=f"(r) : "f"(x)); return r; }

// THIS IS WRONG, THESE ARE STRUCTS OF SIZE 0x44!!
// But I want to match the BSS of this file some an array of bytes will do for now
u8 D_main_bss_80139750[4][0x44];
s8 D_main_bss_80139860;
s8 bss_pad_5FA70[3];
s8 D_main_bss_80139864[4];

INCLUDE_ASM("asm/nonmatchings/main/5FA70", steerOrientationTowardTarget);

typedef struct {
    f32 x, y, z;
} ReferenceAxis;

void levelOrientationToReferenceAxis(f32 *p, f32 dt) {
    ReferenceAxis ref = { 0.0f, 1.0f, 0.0f };
    f32 q[4];
    f32 cr[3];
    f32 ang;
    f32 x;
    f32 y;

    ang = constMinusSinfApprox(vec3Dot((f32 *)&ref, p + 4)) * 57.29578f;
    if (1.0f < fabsfAsm(ang)) {
        vec3Cross(cr, p + 4, (f32 *)&ref);
        if (vec3Length(cr) > 0.00001f) {
            if (ang < 0.0f) {
                quatFromAxisAngle(q, cr, (ang < -15.0f) ? -15.0f : ang);
            } else if (ang > 0.0f) {
                quatFromAxisAngle(q, cr, (ang > 15.0f) ? 15.0f : ang);
            }
            rotateVec3ByQuat(q, p + 4, cr);
            *(ReferenceAxis *)(p + 4) = *(ReferenceAxis *)cr;
            rotateVec3ByQuat(q, p + 7, cr);
            *(ReferenceAxis *)(p + 7) = *(ReferenceAxis *)cr;
            orthonormalizeFrame(p + 1);
        }
    }
    x = p[4] * p[22];
    y = p[5] * p[22];
    p[23] = p[23] + 0.4f;
    p[10] = x;
    p[11] = y + p[23];
    p[12] = p[6] * p[22];
    p[1] = p[1] + (p[10] * dt);
    p[2] = p[2] + (p[11] * dt);
    p[3] = p[3] + (p[12] * dt);
}

typedef struct {
    f32 v[3];
} TrailVec3;

typedef struct {
    u8 pad0[4];
    TrailVec3 pos;  /* 0x04 */
    TrailVec3 dir;  /* 0x10 */
    TrailVec3 up;   /* 0x1C */
    u8 pad28[0x1C];
    u16 cue;        /* 0x44 */
    u8 pad46[0x12];
    f32 vol;        /* 0x58 */
    u8 pad5C[0x67];
    u8 active;      /* 0xC3 */
} TrailPuffObj;

typedef struct {
    u8 b[5];
} TrailTargetTypes;

typedef struct {
    TrailVec3 pos;           /* 0x00 */
    TrailVec3 dir;           /* 0x0C */
    f32 range;               /* 0x18 */
    f32 width;               /* 0x1C */
    f32 minRange;            /* 0x20 */
    TrailTargetTypes *types; /* 0x24 */
    u16 self;                /* 0x28 */
    s8 one;                  /* 0x2A */
    u16 hits[32];            /* 0x2C: acquireNpcTargetsInAimCone writes up to 32 ids */
} TrailAimQuery;

typedef struct {
    s16 cmd;
    u16 arg;
    s32 zero;
    f32 a;
    f32 b;
    f32 c;
    u8 flag;
    u8 pad15[0x20 - 0x15];
} TrailCueCmd;

typedef struct {
    TrailVec3 pos;
    TrailVec3 dir;
    TrailVec3 up;
    TrailVec3 fwd;
} TrailCue;

typedef struct {
    TrailTargetTypes types;
    TrailAimQuery aim;
} TrailTargetQuery;

extern s32 acquireNpcTargetsInAimCone(TrailAimQuery *);
extern s32 dispatchCueByCategory(s32, u16, TrailCue *, void *, s32, f32, f32);
extern u8 D_main_8009ED60[];

static const TrailTargetTypes kTrailTargetTypes = { { 0x1F, 5, 6, 7, 0xFF } };

static inline s32 findTrailPuffTargets(TrailPuffObj *obj, u16 *hits, TrailTargetQuery *query) {
    s32 n;
    s32 i;

    query->types = kTrailTargetTypes;
    {
        f32 *src = obj->pos.v;
        query->aim.pos.v[0] = src[0];
        query->aim.pos.v[1] = src[1];
        query->aim.pos.v[2] = src[2];
    }
    query->aim.dir = obj->dir;
    query->aim.range = 35.0f;
    query->aim.width = 35.0f;
    query->aim.minRange = 0.0f;
    query->aim.types = &query->types;
    query->aim.self = 0xFFFF;
    query->aim.one = 1;
    n = acquireNpcTargetsInAimCone(&query->aim);
    if (n > 0) {
        TrailAimQuery *aim = &query->aim;

        for (i = 0; n < 7; i++, n++) {
            aim->hits[n] = aim->hits[i];
        }
    }
    zmemcpy((u8 *)hits, (u8 *)query->aim.hits, 0xE);
    return n;
}

s32 emitTrailPuffAndCue(TrailPuffObj *arg0) {
    u16 hits[7];
    s32 i;
    s32 slot;
    /* the target's emit locals reuse the target query's stack space */
    union {
        TrailTargetQuery query;
        struct {
            TrailCueCmd cmd;
            f32 q0[4];
            f32 q1[4];
            f32 q2[4];
            f32 cr[3];
            u8 unused8C[0x1C]; /* frame space the code never touches */
        } emit;
    } u;
    TrailCue cue;

    if (arg0->active == 0 || findTrailPuffTargets(arg0, hits, &u.query) == 0) {
        arg0->active = 0;
    }
    u.emit.cmd.zero = 0;
    u.emit.cmd.flag = 1;
    u.emit.cmd.a = 15.0f;
    u.emit.cmd.b = 10.0f;
    u.emit.cmd.c = 7.5f;
    cue.pos = arg0->pos;
    for (i = 0; i < 7; i++) {
        if (i == 0) {
            cue.dir = arg0->dir;
            cue.up = arg0->up;
            cue.fwd = cue.dir;
            vec3Cross(u.emit.cr, arg0->up.v, arg0->dir.v);
            quatFromAxisAngle(u.emit.q0, u.emit.cr, 6.25f);
        } else {
            quatFromAxisAngle(u.emit.q1, arg0->dir.v, i * 60.0f);
            quatMultiply(u.emit.q1, u.emit.q0, u.emit.q2);
            rotateVec3ByQuat(u.emit.q2, arg0->dir.v, cue.dir.v);
            rotateVec3ByQuat(u.emit.q2, arg0->up.v, cue.up.v);
            cue.fwd = cue.dir;
        }
        slot = dispatchCueByCategory(0xA, arg0->cue, &cue, D_main_8009ED60 + 4, 0, arg0->vol, 1.0f);
        if (arg0->active != 0) {
            u.emit.cmd.cmd = 0;
            u.emit.cmd.arg = hits[i];
            slotDispatcherIter(slot, 0xA, &u.emit.cmd);
        }
        u.emit.cmd.cmd = 5;
        slotDispatcherIter(slot, 0xA, &u.emit.cmd);
    }

    return 1;
}

INCLUDE_ASM("asm/nonmatchings/main/5FA70", guidedEffectNpcHandler);

void initWeaponSlotIndexTable(void) {
    s32 var_v1;
    s8 *why;

    var_v1 = 3;
    why = &D_main_bss_80139864[var_v1];
    for (; var_v1 >= 0; var_v1--) {
        *why-- = var_v1;
    }
    D_main_bss_80139860 = 4;
}

INCLUDE_RODATA("asm/nonmatchings/main/5FA70", D_main_8003B2F4);
