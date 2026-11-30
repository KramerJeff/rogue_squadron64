#include "common.h"
#include "game_settings.h"
#include "PR/ultratypes.h"
#include "main/3F160.h"
#include "main/6C310.h"
#include "mission_overlay/0F09E0.h"
#include "main/04030.h"
#include "main/40F10.h"
#include "main/1D000.h"
#include "main/98960.h"
#include "main/56F50.h"
// Defined in main/56F50.c returning u8, but the original callers use the whole return register (they saw an
// int-returning declaration), so callers declare it here and main/56F50.h does not.
s32 checkAndReturnByteFlagAsU8(void *, s32, void *, f32);
#include "main/738F0.h"
#include "main/700B0.h"
#include "main/61290.h"
#include "main/68990.h"
#include "main/bss_80139020.h"
#include "mission_overlay/0ECD10.h"
#include "main/47220.h"
#include "mission_overlay/0AB2D0.h"
#include "mission_overlay/0F3E90.h"
#include "main/65540.h"
#include "mission_overlay/0F0980.h"
#include "main/08120.h"

struct UnkHmtTex30 {
    f32 pos[3];
    u8 padC[0x24];
};

extern u16 D_main_bss_80139580[]; /* slot table entry D_main_bss_80139560[16], named on its own */
extern char *D_mission_overlay_8010A65C[];

u16 findNearestNpcWithinRange(f32 range, f32 *bestDist, struct UnkHmtTex30 *out, s32 *outIdx) {
    f32 *player;
    struct findActiveNpcInSlotChain_arg1 iter;
    struct UnkHmtTex30 tex;
    f32 d[3];
    u16 best;
    s32 i;
    f32 *pos;
    struct D_80130BB8_type *ctx;
    struct D_80130BB8_type *bestCtx;
    u16 idx;
    s32 j;
    s32 k;
    s32 hi;
    f32 len;

    bestCtx = NULL;
    player = getNpcContextField8(getPlayerField2(0));
    best = 0xFFFF;
    *bestDist = 1000000.0f;
    idx = findActiveNpcInSlotChain(D_main_bss_80139580[0], &iter);
    while (idx != 0xFFFF) {
        pos = getNpcContextField8(idx);
        d[0] = player[0] - pos[0];
        d[1] = player[1] - pos[1];
        d[2] = player[2] - pos[2];
        if (!(range < vec3Length(d))) {
            ctx = getNpcContextByIndex(idx);
            for (i = 0; D_mission_overlay_8010A65C[i] != NULL; i++) {
                lookupHmtTextureByName((void *)ctx->unk0C, D_mission_overlay_8010A65C[i], 0, (u8 *)&tex, 0, 0);
                d[0] = player[0] - tex.pos[0];
                d[1] = player[1] - tex.pos[1];
                d[2] = player[2] - tex.pos[2];
                len = vec3Length(d);
                if (!(*bestDist < len)) {
                    best = idx;
                    *bestDist = len;
                    out[0] = tex;
                    *outIdx = i;
                    bestCtx = ctx;
                }
            }
        }
        idx = revalidateNpcSlotIterator(&iter);
    }
    if (best != 0xFFFF) {
        j = *outIdx;
        hi = (j >= 4) * 4;
        for (k = 1; k < 4; k++) {
            j++;
            if ((j & 3) == 0) {
                j = hi;
            }
            lookupHmtTextureByName((void *)bestCtx->unk0C, D_mission_overlay_8010A65C[j], 0, (u8 *)&out[k], 0, 0);
        }
    }
    return best;
}

struct UnkSpawnTemplate {
    u8 pad00[0x4C];
    s32 unk4C;
    u8 pad50[0x6C - 0x50];
    s32 unk6C;
    u8 pad70[0xA0 - 0x70];
    s32 unkA0;
    u8 padA4[0xB0 - 0xA4];
    s32 unkB0[1];
    s32 unkB4[1];
    f32 unkB8[1];
    s32 unkBC[1];
    f32 unkC0[1];
    f32 unkC4;
    f32 unkC8;
    f32 unkCC;
    f32 unkD0;
    u8 padD4[4];
    f32 unkD8;
};

struct UnkSpawnActor {
    u8 pad00[0x24];
    f32 unk24[3];
    void *unk30;
    struct UnkSpawnTemplate *unk34;
    void *unk38;
    u8 pad3C[0xE6 - 0x3C];
    u8 unkE6;
    u8 padE7[0xF8 - 0xE7];
    f32 unkF8;
};

struct UnkSpawnOwner {
    u8 pad0[4];
    struct UnkSpawnActor *unk4;
};

extern s32 D_main_bss_80137CE4;
struct UnkActorMotion;
struct UnkEffectIntensity;
s32 tickActorTexturedSoundEffect(struct UnkSpawnOwner *arg0, s32 arg1);

void initActorFromSpawnTemplate(struct UnkSpawnOwner *arg0) {
    struct UnkSpawnActor *actor = arg0->unk4;
    s32 health;
    struct UnkSpawnTemplate *tmpl;
    s32 i;

    health = setNpcHealth(actor->unk38, &actor->unk34->unk6C, actor->unk34);
    setObjectDetailLevel(actor->unk38, actor->unk34->unkA0);
    if (health > 0) {
        tmpl = actor->unk34;
        if (tmpl->unk4C >= 0) {
            actor->unkE6 = 0;
            i = D_main_bss_80137CE4;
            actor->unkF8 = ((struct UnkSpawnTemplate *)(i + (s32 *)actor->unk34))->unkB8[0] * 3.0f;
            initActorMotionParams(actor->unk38, (i + (f32 *)tmpl)[0x2C], (i + (f32 *)tmpl)[0x2D],
                                  (i + (f32 *)tmpl)[0x2F], (i + (f32 *)tmpl)[0x30]);
            initObjectAnimSubstruct(actor->unk38, tmpl->unkC4, tmpl->unkC8, tmpl->unkCC, tmpl->unkD0,
                                    tickActorTexturedSoundEffect, 0, 10.0f, 15.0f, 0);
            setEffectIntensity(actor->unk38, tmpl->unkD8);
        } else {
            actor->unkE6 = 3;
        }
    } else {
        actor->unkE6 = 4;
    }
}

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0CC9A0", D_mission_overlay_800A6D60);

extern char D_mission_overlay_800A6D60[];

struct UnkCueEvent {
    s16 unk0;
    s16 unk2;
    u8 pad4[8];
    f32 unkC;
    f32 unk10;
    u8 pad14[0xC];
};

extern f32 D_mission_overlay_8010A624[3];
struct Unk3DAudioNode;
struct Unk3DVecCopy;

s32 tickActorTexturedSoundEffect(struct UnkSpawnOwner *arg0, s32 arg1) {
    struct UnkSpawnActor *actor = arg0->unk4;
    u8 buf[0x30];
    struct UnkCueEvent event;
    u8 hit;

    if (arg1 == 0) {
        lookupHmtTextureByName(actor->unk30, D_mission_overlay_800A6D60, 0, buf, 0, 0);
        setObjectSubstructF10IfReady(actor->unk38, 0.06666667f, 0);
    } else {
        lookupHmtTextureByName(actor->unk30, "b", 0, buf, 0, 0);
    }
    hit = tickProgressChannel(actor->unk38, buf, 0, 0);
    if (hit == 1) {
        event.unk0 = 0;
        event.unk2 = getObjectNpcTypeId(actor->unk38);
        event.unkC = 5.0f;
        event.unk10 = 10.0f;
        slotDispatcherIter(triggerCueWithSlotEffect(actor->unk38, 5, buf, D_mission_overlay_8010A624, hit, 10.0f, -1.0f),
                           0xA, (UNIDENTIFIED_TYPE *)&event);
        play3DSoundEvent(0, (struct Unk3DVecCopy *)actor, (struct Unk3DVecCopy *)actor->unk24, 20.0f, 0.4f, 0, 0xD, 0x78, 0x28);
    }
    return 0;
}

struct AtAtVec3 {
    f32 x, y, z;
};

/* Rows: position, forward, up, velocity. */
union AtAtFrame {
    Mat4x3 m;
    struct AtAtVec3 row[4];
};

struct UnkAtAtModelHdr {
    u8 pad00[0x34];
    f32 unk34;                   /* 0x34: model scale */
    u8 pad38[0x44 - 0x38];
    f32 unk44;                   /* 0x44: radius */
};

/* The AT-AT mesh (walkMeshdef0List). */
struct UnkAtAtModel {
    struct UnkAtAtModelHdr *unk00;
    f32 *unk04;                  /* 0x04: LOD distances */
    u16 unk08;                   /* 0x08: flags */
    u8 pad0A[0x18 - 0x0A];
    s32 unk18;                   /* 0x18: animation tree */
    u8 pad1C[0x28 - 0x1C];
    Mat4x3 unk28;                /* 0x28: mesh matrix */
};

struct UnkAtAtObj {
    u8 pad000[0x198];
    u16 unk198;
};

/* What lookupHmtMaterialByName returns (the joint_4 and head parts). */
struct AtAtHmtNode {
    u8 pad00[0x1C];
    Mat4x3 mtx;                  /* 0x1C */
};

/* The part definitions written through lookupHmtMaterialByName's third argument. */
struct AtAtMaterial {
    u8 pad00[0x4C];
    s32 unk4C;                   /* 0x4C: 1 pivot, 2 scale, 4 rotation, 8 offset */
    f32 unk50;
    f32 unk54;
    f32 unk58;
    f32 unk5C;
    f32 unk60;
    f32 unk64;
    f32 unk68[4];
    f32 unk78;
    f32 unk7C;
    f32 unk80;
};

/* Same layout as in mission_overlay/0F09E0.c. */
struct UnkObjectiveArgs {
    s32 v[6];
};

/* The level dat item an AT-AT is placed from. */
struct AtAtTemplate {
    u16 type;                          /* 0x00 */
    u8 pad02[0xE];
    f32 pos[3];                        /* 0x10 */
    f32 rot[3];                        /* 0x1C */
    f32 scale[3];                      /* 0x28 */
    u16 unk34[0xC];                    /* 0x34: to func_mission_overlay_800AA6D0 */
    s32 unk4C;                         /* 0x4C: flags (0x40000000 head off, 0x80000000 linked) */
    u8 pad50[0x6C - 0x50];
    s32 unk6C;                         /* 0x6C: health (read indexed by D_main_bss_80137CE4) */
    struct UnkObjectiveArgs objective; /* 0x70 */
    s32 unk88;                         /* 0x88: destroy when out of range */
    s32 nameOffset;                    /* 0x8C */
    f32 unk90;                         /* 0x90: walk cycle rate */
    f32 unk94;
    f32 unk98;
    f32 unk9C;
    s32 unkA0;                         /* 0xA0: detail level */
    s32 unkA4;                         /* 0xA4: fourth slot wanted */
    s32 unkA8;                         /* 0xA8: to func_mission_overlay_800EFDE0 */
    s32 unkAC;
    u8 padB0[0xDC - 0xB0];             /* 0xB0: per-difficulty arrays */
    f32 unkDC;                         /* 0xDC: health fraction kept when the legs give way */
};

/* Same layout as in main/6C310.c (only the start is used here). */
struct CraftNpcCtx {
    f32 unk0;
    f32 unk4;
    f32 unk8;
    f32 unkC;
    f32 unk10;
    f32 unk14;
    f32 unk18;
};

struct UnkAtAtActor {
    union AtAtFrame frame;       /* 0x00 */
    struct UnkAtAtModel *unk30;  /* 0x30: mesh */
    struct AtAtTemplate *unk34;  /* 0x34 */
    void *unk38;                 /* 0x38: object */
    struct AtAtHmtNode *unk3C;   /* 0x3C: joint_4 */
    struct AtAtHmtNode *unk40;   /* 0x40: head */
    struct AtAtMaterial *unk44;  /* 0x44 */
    struct AtAtMaterial *unk48;  /* 0x48 */
    struct CraftNpcCtx *unk4C;   /* 0x4C: path */
    f32 unk50;                   /* 0x50: radius */
    f32 unk54;                   /* 0x54: scale */
    f32 unk58;                   /* 0x58: head yaw */
    f32 unk5C;                   /* 0x5C: head pitch */
    u16 unk60;                   /* 0x60: NPC slot ids */
    u16 unk62;
    u16 unk64;
    u16 unk66;
    u16 unk68;
    u16 unk6A;
    u8 unk6C;                    /* 0x6C: linked to another AT-AT */
    s8 unk6D;                    /* 0x6D: footstep index in the death animation */
    u8 unk6E;                    /* 0x6E: next foot to test */
    u8 unk6F;                    /* 0x6F: animation index (0 walk, 1 die) */
    s32 unk70[2];                /* 0x70: walk/die animations */
    s32 unk78;                   /* 0x78: animation slot */
    s32 unk7C;                   /* 0x7C: animation channel */
    f32 unk80;                   /* 0x80: animation time */
    f32 unk84;                   /* 0x84: cycle duration */
    f32 unk88;                   /* 0x88: cycle rate */
    u8 pad8C[4];
    u8 unk90;                    /* 0x90: switch to the death animation */
    u8 unk91;                    /* 0x91: dying */
    u8 unk92;                    /* 0x92: destroyed */
    u8 unk93;                    /* 0x93: audio active */
    u8 unk94[0xD8 - 0x94];       /* 0x94: audio node */
    s32 unkD8;
    f32 unkDC;                   /* 0xDC: saved anim ramp value */
    u16 unkE0;                   /* 0xE0: inherited NPCs ("sb", "sh") */
    u16 unkE2;
    s16 unkE4;                   /* 0xE4: out-of-range counter */
    u8 unkE6;                    /* 0xE6: state (0 start, 1 walk, 2 falling, 3 down, 4 head off, 5 burning) */
    s8 unkE7;                    /* 0xE7: step sound index */
    u16 unkE8;                   /* 0xE8: linked AT-AT slot */
    u8 padEA[2];
    s32 unkEC;
    f32 unkF0;                   /* 0xF0: step sound phase */
    f32 unkF4;                   /* 0xF4: next step sound time */
    f32 unkF8;                   /* 0xF8: head turn speed, then burn timer */
    f32 unkFC;                   /* 0xFC: LOD override timer */
};

/* A vec3 padded to 16 bytes, for the then-branch vectors of tickAtAtBodyTransform (stack slot reuse, as in
 * updateAtStBodyKinematics in 0CFB20.c) */
typedef struct {
    f32 x, y, z, w;
} AtAtVec3P;

#define AAV(v) ((f32 *)&(v))

extern struct AtAtVec3 D_mission_overlay_8010A618;
void mat34CrossRowsAndCopyPos(void *, void *, f32);
void transformVec3ByMat34(f32 *, f32 *, f32 *);
void vec3Cross(f32 *, f32 *, f32 *);
void tickAtAtBodyTransform(struct UnkAtAtActor *a, f32 dt) {
    f32 mtx[12];
    f32 inv[12];
    struct AtAtVec3 to;
    struct AtAtVec3 from;
    struct AtAtVec3 rel;
    f32 tf[12];
    f32 *p;
    f32 ang;
    f32 lim;
    f32 yaw;
    f32 pitch;
    u8 r;
    s32 r2;

    r = isPendingChildNpcActive((struct UnkPendingChildHolder *)a->unk38);
    if (r == 1 && (r2 = computeActorAnchorDeltaAfterLOS((struct UnkLosActor *)a->unk38)) == r) {
        AtAtVec3P axis;
        f32 q[4];
        AtAtVec3P cr;
        AtAtVec3P kf;
        AtAtVec3P af;

        p = getObjectMeshTransformOrLocal(a->unk38, tf);
        computeAnchorRelativePositionByDistanceRatio((f32 *)a, (f32 (*)[3])p, 10.0f, AAV(rel));
        mat34CrossRowsAndCopyPos(mtx, a, 1.0f);
        mat3x3InverseInto(inv, mtx);
        transformVec3ByMat34(inv, AAV(rel), AAV(from));
        from.x += a->unk54 * -0.851765f;
        from.y += a->unk54 * 55.2586f;
        from.z += a->unk54 * -33.5938f;
        vec3NormalizeInto(AAV(to), AAV(from));
        buildRotationMatrixSlot0(mtx, a->unk5C);
        composeRotationMatrixSlot1((f32 (*)[3])mtx, a->unk58);
        transformVec3ByMat34(mtx, AAV(D_mission_overlay_8010A618), AAV(from));
        ang = constMinusSinfApprox(vec3Dot(AAV(from), AAV(to))) * 57.29578f;
        if (ang > 0.001f) {
            if (ang > 5.0f) {
                if (a->unk93 == 0) {
                    a->unk93 = r2;
                    play3DSoundEventVariant(a->unk94, a, a->frame.m[3], 9.0f, 0.1f, 7, 0x49, r2, 0x6E, 0x28);
                }
            } else if (a->unk93 == r2) {
                a->unk93 = 0;
                factor5RemoveListNode(a->unk94);
            }
            lim = a->unkF8 * dt;
            if (lim < ang) {
                ang = lim;
            }
            vec3Cross(AAV(axis), AAV(from), AAV(to));
            normalize_vector(AAV(axis));
            quatFromAxisAngle(q, AAV(axis), ang);
            rotateVec3ByQuat(q, AAV(from), AAV(to));
            axis.x = to.x;
            axis.y = 0.0f;
            axis.z = to.z;
            yaw = constMinusSinfApprox(vec3Dot(AAV(D_mission_overlay_8010A618), AAV(axis)) / (vec3Length(AAV(D_mission_overlay_8010A618)) * vec3Length(AAV(axis)))) * 57.29578f;
            *(struct AtAtVec3 *)&kf = D_mission_overlay_8010A618;
            kf.y = 0.0f;
            *(struct AtAtVec3 *)&af = *(struct AtAtVec3 *)&axis;
            af.y = 0.0f;
            vec3Cross(AAV(cr), AAV(kf), AAV(af));
            if (!(cr.y >= 0.0f)) {
                yaw = -yaw;
            }
            buildRotationMatrixSlot1(mtx, -yaw);
            transformVec3ByMat34(mtx, AAV(to), AAV(axis));
            axis.x = 0.0f;
            a->unk58 = yaw;
            pitch = constMinusSinfApprox(vec3Dot(AAV(D_mission_overlay_8010A618), AAV(axis)) / (vec3Length(AAV(D_mission_overlay_8010A618)) * vec3Length(AAV(axis)))) * 57.29578f;
            if (!(axis.y <= 0.0f)) {
                pitch = -pitch;
            }
            a->unk5C = pitch;
            if (a->unk58 > 22.0f) {
                a->unk58 = 22.0f;
            } else if (a->unk58 < -22.0f) {
                a->unk58 = -22.0f;
            }
            if (a->unk5C > 30.0f) {
                a->unk5C = 30.0f;
            } else if (a->unk5C < -30.0f) {
                a->unk5C = -30.0f;
            }
        } else if (a->unk93 == r2) {
            a->unk93 = 0;
            factor5RemoveListNode(a->unk94);
        }
    } else {
        f32 m2[12];
        struct AtAtVec3 out;
        struct AtAtVec3 from2;
        struct AtAtVec3 axis;
        f32 q[4];
        struct AtAtVec3 cr;
        struct AtAtVec3 kf;
        struct AtAtVec3 af;

        buildRotationMatrixSlot0(m2, a->unk5C);
        composeRotationMatrixSlot1((f32 (*)[3])m2, a->unk58);
        transformVec3ByMat34(m2, AAV(D_mission_overlay_8010A618), AAV(from2));
        ang = constMinusSinfApprox(vec3Dot(AAV(D_mission_overlay_8010A618), AAV(from2))) * 57.29578f;
        if (ang > 0.001f) {
            if (ang > 5.0f) {
                if (a->unk93 == 0) {
                    a->unk93 = 1;
                    play3DSoundEventVariant(a->unk94, a, a->frame.m[3], 9.0f, 0.1f, 7, 0x49, 1, 0x6E, 0x28);
                }
            } else if (a->unk93 == 1) {
                a->unk93 = 0;
                factor5RemoveListNode(a->unk94);
            }
            lim = a->unkF8 * dt;
            if (lim < ang) {
                ang = lim;
            }
            vec3Cross(AAV(axis), AAV(from2), AAV(D_mission_overlay_8010A618));
            normalize_vector(AAV(axis));
            quatFromAxisAngle(q, AAV(axis), ang);
            rotateVec3ByQuat(q, AAV(from2), AAV(out));
            axis.x = out.x;
            axis.y = 0.0f;
            axis.z = out.z;
            yaw = constMinusSinfApprox(vec3Dot(AAV(D_mission_overlay_8010A618), AAV(axis)) / (vec3Length(AAV(D_mission_overlay_8010A618)) * vec3Length(AAV(axis)))) * 57.29578f;
            kf = D_mission_overlay_8010A618;
            kf.y = 0.0f;
            af = axis;
            af.y = 0.0f;
            vec3Cross(AAV(cr), AAV(kf), AAV(af));
            if (!(cr.y >= 0.0f)) {
                yaw = -yaw;
            }
            buildRotationMatrixSlot1(m2, -yaw);
            transformVec3ByMat34(m2, AAV(out), AAV(axis));
            axis.x = 0.0f;
            a->unk58 = yaw;
            pitch = constMinusSinfApprox(vec3Dot(AAV(D_mission_overlay_8010A618), AAV(axis)) / (vec3Length(AAV(D_mission_overlay_8010A618)) * vec3Length(AAV(axis)))) * 57.29578f;
            if (!(axis.y <= 0.0f)) {
                pitch = -pitch;
            }
            a->unk5C = pitch;
        } else if (a->unk93 == 1) {
            a->unk93 = 0;
            factor5RemoveListNode(a->unk94);
        }
    }
}

extern f32 D_mission_overlay_8010A630[];
void clearModelAnimChannelEntry(s32);
void releaseModelAnimSlot(s32);
s32 flattenAnimTreeAndAllocateSlot(s32, s32);
s32 markModelAnimChannelEntryActive(s32, s32);
void setModelAnimSlotCycleDuration(s32, f32);

void tickAtAtAudioAndWeaponState(struct UnkAtAtActor *actor) {
    f32 u;
    f32 ten;
    f32 t;
    clearModelAnimChannelEntry(actor->unk7C);
    releaseModelAnimSlot(actor->unk78);
    actor->unk6F = 1;
    t = actor->unk84 * actor->unk88;
    actor->unk88 = 0.1012200043f / actor->unk54;
    actor->unk84 = 1.0f / t;
    play3DSoundEvent(0, (struct Unk3DVecCopy *)actor, (struct Unk3DVecCopy *)actor->frame.m[3], 24.0f, 0.8f, 0, 0x60, 0x7F, 0x7F);
    actor->unk6D = 0;
    initActorRenderDescriptorWithNpcVelocity(actor->unk38, (void *)actor->unk34);
    ten = 10.0f;
    actor->unk84 = 1.0f / (actor->unk84 * actor->unk88);
    actor->unk78 = flattenAnimTreeAndAllocateSlot(actor->unk30->unk18, actor->unk70[actor->unk6F]);
    actor->unk7C = markModelAnimChannelEntryActive(actor->unk78, 0);
    setModelAnimSlotCycleDuration(actor->unk78, actor->unk84);
    if (actor->unk6F == 0) {
        actor->unkF0 += ten / actor->unk84;
        if (actor->unkF0 > 1.0f) {
            actor->unkE7 = 0;
            actor->unkF0 = actor->unk80;
            actor->unkF4 = D_mission_overlay_8010A630[0];
        }
    }
    actor->unk90 = 0;
}

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0CC9A0", D_mission_overlay_800A6DCC);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0CC9A0", D_mission_overlay_800A6DD0);

struct UnkHmtTexInfo {
    f32 pos[3];
    u8 padC[0x24];
};

struct UnkSlotEvent9 {
    u8 pad0[0x18];
    u8 unk18;
};

extern u16 D_main_bss_80139582;

void processAtAtSubFeatureSlot(struct UnkAtAtActor *actor) {
    struct UnkHmtTexInfo tex;
    struct findActiveNpcInSlotChain_arg1 iter;
    f32 d[3];
    char name[4];
    struct UnkSlotEvent9 event;
    f32 *pos;
    f32 r;
    u16 idx;

    name[0] = 's';
    name[1] = 'f';
    name[2] = actor->unk6E + '1';
    name[3] = 0;
    lookupHmtTextureByName(actor->unk30, name, 0, (u8 *)&tex, 0, 0);
    idx = findActiveNpcInSlotChain(D_main_bss_80139582, &iter);
    while (idx != 0xFFFF) {
        pos = getNpcContextField8(idx);
        d[1] = pos[1] - tex.pos[1];
        if (d[1] < 0.05f) {
            d[0] = pos[0] - tex.pos[0];
            d[2] = pos[2] - tex.pos[2];
            r = (actor->unk54 / 0.042175f) * 0.3239f;
            if (d[0] * d[0] + d[2] * d[2] <= r * r) {
                event.unk18 = 9;
                slotDispatcherIter(idx, 9, (UNIDENTIFIED_TYPE *)&event);
            }
        }
        idx = revalidateNpcSlotIterator(&iter);
    }
    actor->unk6E = (actor->unk6E + 1) & 3;
}

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0CC9A0", D_mission_overlay_800A6DE0);

typedef struct {
    u8 c[4];
} AtAtColor;

static inline f32 fabsfAsm(f32 x) { f32 r; __asm__ volatile("abs.s %0,%1" : "=f"(r) : "f"(x)); return r; }

extern AtAtColor D_mission_overlay_800A6DE0;
extern char D_mission_overlay_800A6DD0[];
extern char D_mission_overlay_800A6DCC[];
extern s32 gCurrentLevel;
void spawnByteAnimDebrisDefault(struct UnkAtAtActor *);
void npcAtAtHandleDestruction(struct UnkAtAtActor *actor, s32 mode) {
    struct AtAtVec3 at;
    struct AtAtVec3 dir;
    struct AtAtVec3 pos;
    AtAtColor color = D_mission_overlay_800A6DE0;
    struct UnkHmtTexInfo tex;
    f32 s;
    f32 a;
    f32 b;
    s32 n;
    s32 i;

    switch (mode) {
    case 0:
        lookupHmtTextureByName(actor->unk30, D_mission_overlay_800A6DCC, 0, (u8 *)&tex, 0, 0);
        pos = *(struct AtAtVec3 *)tex.pos;
        s = actor->unk54 * 23.7107296f;
        spawnEffectNpcWithRampedScale(&pos, 0xFFFF, s * 10.0f, s * 30.0f, 0.5f);
        spawnNpcType0xAFromTemplate(&pos, actor->unk50 * 4.0f);
        spawnByteAnimDebrisDefault(actor);
        play3DSoundEvent(0, (struct Unk3DVecCopy *)actor, (struct Unk3DVecCopy *)actor->frame.m[3], 24.0f, 0.6f, 0, 0x21, 0x7D, 0x50);
        if (gGameSettings.unk23 != 0) {
            n = 80;
        spawn:
            spawnOrientedNpc(0x8002, &pos, NULL, NULL, s * 2.2f, s * 3.5f, 1.0f, 1.0f);
            spawnOrientedNpc(0x8003, &pos, NULL, NULL, s + s, s * 3.3f, 1.0f, 0.9f);
            spawnOrientedNpc(1, &pos, NULL, &color, s, s * 4.9f, 1.5f, 2.0f);
        } else {
            switch (gCurrentLevel) {
            case 3:
            case 6:
            case 9:
            case 13:
                n = 15;
                break;
            default:
                n = 40;
                goto spawn;
            }
        }
        for (i = 0; i < n; i++) {
            composeRandomRotationMatrix(&at, &dir, actor->unk50 * 0.5f, 0xA0, 0, 0);
            at.x += pos.x;
            at.y += pos.y;
            at.z += pos.z;
            scaleVec3ByRandomRange(&dir, 1.5f, 3.0f);
            a = fabsfAsm(((rand() & 0x7F) - 64.0f) * 0.125f);
            a += 15.0f;
            b = fabsfAsm(((rand() & 0x7F) - 64.0f) / 25.6f);
            b += 2.0f;
            spawnDebris1Npc(&at, &dir, a, b, fabsfAsm(((rand() & 0x7F) - 64.0f) / 213.33333f) + 0.3f);
        }
        spawnSplineWalkerCraft(&tex, actor->unk54 * 38.4f, actor->unk54 * 64.0f, 12);
        lookupHmtTextureByName(actor->unk30, D_mission_overlay_800A6DD0, 0, (u8 *)&tex, 0, 0);
        spawnSplineWalkerCraft(&tex, actor->unk54 * 30.0f, actor->unk54 * 35.0f, 12);
        break;
    case 1:
        lookupHmtTextureByName(actor->unk30, D_mission_overlay_800A6DD0, 0, (u8 *)&tex, 0, 0);
        pos = *(struct AtAtVec3 *)tex.pos;
        s = actor->unk54 * 23.7107296f;
        play3DSoundEvent(0, (struct Unk3DVecCopy *)actor, (struct Unk3DVecCopy *)actor->frame.m[3], 24.0f, 0.6f, 0, 0x21, 0x7D, 0x50);
        i = 0;
        pos.y -= 0.5f;
        spawnNpcType0xAFromTemplate(&pos, s * 3.0f);
        spawnOrientedNpc(2, &pos, NULL, NULL, s * 0.4f, s * 0.7f, 1.0f, 1.0f);
        spawnDestructionEffectBurst(&tex, 0xFFFF, 2.0f, s, 0.8f, 0.6f);
        for (; i < 12; i++) {
            composeRandomRotationMatrix(&at, &dir, actor->unk50 * 0.125f, 0xA0, 0, 0);
            at.x += pos.x;
            at.y += pos.y;
            at.z += pos.z;
            scaleVec3ByRandomRange(&dir, 1.5f, 3.0f);
            a = fabsfAsm(((rand() & 0x7F) - 64.0f) / 12.8f);
            a += 12.0f;
            b = fabsfAsm(((rand() & 0x7F) - 64.0f) / 42.666668f);
            b += 1.0f;
            spawnDebris1Npc(&at, &dir, a, b, fabsfAsm(((rand() & 0x7F) - 64.0f) / 320.0f) + 0.3f);
        }
        spawnByteAnimDebrisDefault(actor);
        spawnSplineWalkerCraft(&tex, actor->unk54 * 30.0f, actor->unk54 * 35.0f, 12);
        actor->unk34->unk4C |= 0x40000000;
        break;
    }
}

struct UnkVec3 {
    f32 x, y, z;
};

struct UnkBurstParams {
    f32 unk00;
    struct UnkVec3 pos;
    s32 unk10;
    f32 unk14;
    s32 unk18;
    s32 unk1C;
    s32 unk20;
    s32 unk24;
    f32 unk28;
    f32 unk2C;
    s32 unk30;
    s32 unk34;
    f32 unk38;
    s16 unk3C;
    s16 unk3E;
    f32 unk40;
    s32 unk44;
    s32 unk48;
    f32 unk4C;
    s32 unk50;
    f32 unk54;
    f32 unk58;
    s32 unk5C;
    u8 pad60[4];
    void *unk64;
    void *unk68;
    u8 unk6C;
    u8 unk6D;
    u8 pad6E[2];
    u16 unk70;
    u16 unk72;
    s16 unk74;
    s32 unk78;
    s16 unk7C;
};

extern u8 *D_main_bss_80130C08;
extern u8 D_main_bss_80138058[];
extern u8 D_main_bss_801398C0[];
extern u8 D_main_bss_80139920[];

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0CC9A0", spawnAtAtFootstepDustBurst);
#if 0
// NON_MATCHING: score 35 - FPU regalloc/sched of the constant loads: target keeps 1.0f in f0 (loaded 4th) and 5.0f in f2; ours reuses f0 for 5.0f then 1.0f, which also reorders the li.s rodata (1.0f lands last)
void spawnAtAtFootstepDustBurst(f32 *pos) {
    struct UnkBurstParams params;
    f32 sx;
    f32 sy;

    params.unk00 = 5.0f;
    sx = 1.5f;
    params.pos = *(struct UnkVec3 *)pos;
    params.unk64 = D_main_bss_80130C08 + 0x1C;
    params.unk10 = 0;
    params.unk14 = -2.0f;
    params.unk18 = 0;
    params.unk1C = 0;
    params.unk20 = 0;
    params.unk24 = 0;
    params.unk28 = 1.0f;
    params.unk2C = 1.0f;
    params.unk30 = 0;
    params.unk34 = 0;
    params.unk38 = 0.1f;
    params.unk3C = 0;
    params.unk3E = 0;
    params.unk40 = 16.0f;
    params.unk44 = 0;
    params.unk48 = 0;
    params.unk4C = sx;
    params.unk50 = 0;
    params.unk54 = 0.8f;
    params.unk58 = params.unk28;
    params.unk5C = 0;
    params.unk6C = 1;
    if (isTerrainCellBlockedAtWorldXz(pos[0], pos[2], D_main_bss_80138058) == 0) {
        params.unk68 = D_main_bss_80139920;
    } else {
        params.unk68 = D_main_bss_801398C0;
    }
    params.unk6D = 0x10;
    sy = 2.25f;
    params.unk70 = (u32)(sx * 256.0f);
    params.unk72 = (u32)(sy * 256.0f);
    params.unk74 = 8;
    params.unk78 = 0x09000000;
    params.unk7C = 1;
    spawnRandomBurstNpcVariantWrapper(&params);
}
#endif

extern char D_mission_overlay_800A6DCC[];
f32 wrapAngleToCyclicRange(f32, f32, void *, s32);
void spawnAtAtFootstepDustBurst(f32 *);

void updateAtAtLegArticulation(struct UnkAtAtActor *actor) {
    f32 base[3];
    f32 a[3];
    f32 b[3];
    f32 p[3];
    struct UnkHmtTexInfo tex;
    s32 i;
    f32 fi;

    lookupHmtTextureByName(actor->unk30, D_mission_overlay_800A6DCC, 0, (u8 *)&tex, 0, 0);
    computeWalkerLimbStrideTargets(((struct UnkAtAtObj *)actor->unk38)->unk198, base, a, b, 0.7f);
    base[0] = tex.pos[0] - a[0] * 0.5f - b[0] * 0.5f;
    base[1] = tex.pos[1] - a[1] * 0.5f - b[1] * 0.5f;
    base[2] = tex.pos[2] - a[2] * 0.5f - b[2] * 0.5f;
    for (i = 0; i < 3; i++) {
        fi = i;
        p[0] = base[0] + b[0] * 0.5f * fi;
        p[2] = base[2] + b[2] * 0.5f * fi;
        p[1] = wrapAngleToCyclicRange(p[0], p[2], D_main_bss_80138058, 0);
        spawnAtAtFootstepDustBurst(p);
        p[0] = base[0] + a[0] + b[0] * 0.5f * fi;
        p[2] = base[2] + a[2] + b[2] * 0.5f * fi;
        p[1] = wrapAngleToCyclicRange(p[0], p[2], D_main_bss_80138058, 0);
        spawnAtAtFootstepDustBurst(p);
    }
}

/* Spawn record when the AT-AT is a child of another NPC (slot flag 0x20). */
struct AtAtParentKind {
    u8 unk00[2];
    u8 unk02;
};

struct AtAtParent {
    char *name;                  /* 0x00 */
    struct AtAtParentKind *kind; /* 0x04 */
    struct AtAtVec3 *pos;        /* 0x08 */
    struct AtAtTemplate *tmpl;   /* 0x0C */
};

/* Message 4 (draw). */
struct AtAtDrawMsg {
    struct UnkRenderCtx *render; /* 0x00 */
    s32 unk04;
    struct CraftNode **nodes;    /* 0x08 */
};

/* What a hit came from: the part name. */
struct AtAtHitPart {
    u8 pad00[0x24];
    u8 *name;                    /* 0x24 */
};

/* Message 5 (hit). */
struct AtAtHitMsg {
    u16 unk00;                   /* 0x00: projectile slot */
    u16 unk02;
    u16 unk04;
    u16 unk06;                   /* 0x06: damage */
    struct AtAtHitPart *unk08;   /* 0x08 */
};

/* Message 9 (set); also what one AT-AT sends to the AT-AT it is linked to (sub-kind 14). */
struct AtAtSetMsg {
    union {
        s32 asInt;
        u16 asU16;
    } unk00;                     /* 0x00: detail level / sender slot */
    s32 unk04;
    u8 pad08[0x18 - 0x08];
    u8 unk18;                    /* 0x18: sub-kind */
};

struct AtAtHeavyMechTmpl {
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

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0CC9A0", D_mission_overlay_800A6ECC);

extern char D_mission_overlay_800A6ECC[];
extern struct UnkAtAtModel *D_main_bss_80138D1C;
extern f32 D_mission_overlay_8010A610;
extern f32 D_mission_overlay_8010A614;
extern u8 D_mission_overlay_8010A654[];
extern s32 D_mission_overlay_8010C9E0;
void *walkMeshdef0List(char *);
void *lookupHmtMaterialByName(void *, char *, void *);
void composeEulerRotationXYZ(Mat4x3, f32, f32, f32);
void seekAllModelAnimChannelsInSlotToTime(s32, f32);
void parseModelAnimType2Entry(s32);
void mat3x4Multiply(Mat4x3, Mat4x3, Mat4x3);
void rs_free(void *);
void zmemcpy(u8 *, u8 *, u32);
s32 sampleTerrainAtNpcPosition(f32 *, f32 *, void *, f32 *);
u16 spawnInheritedNpcVariantC(u16, char *, f32 *);
void spawnNpcWithRandomRotation(f32 *);
u16 spawnHeavyMechSubEffect(struct AtAtHeavyMechTmpl *, struct D_80130BB8_type *, char *);

/* Footstep sounds of the walk cycle (the same code as advanceAtStEffectPhaseSound in 0CFB20.c). */
static inline void atAtStepSound(struct UnkAtAtActor *ctx, f32 dt, f32 *times, u8 *kinds) {
    ctx->unkF0 += dt / ctx->unk84;
    if (ctx->unkF0 > 1.0f) {
        ctx->unkE7 = 0;
        ctx->unkF0 = ctx->unk80;
        ctx->unkF4 = D_mission_overlay_8010A630[0]; /* the array itself, as in tickAtAtAudioAndWeaponState: keeps the
                                                        load after the unkF0 store */
    } else if (ctx->unkF4 <= ctx->unkF0) {
        if (kinds[ctx->unkE7++] == 0) {
            play3DSoundEvent(NULL, (void *)ctx, (void *)ctx->frame.m[3], 24.0f, 0.5f, 0, 8, 0x7F, 0x5A);
        } else {
            play3DSoundEvent(NULL, (void *)ctx, (void *)ctx->frame.m[3], 15.0f, 0.6f, 0, 9, 0x78, 0x28);
        }
        ctx->unkF4 = times[ctx->unkE7];
    }
}

s32 npcAtAtUpdate(struct D_80130BB8_type *self, u16 msg, void *arg2) {
    struct UnkAtAtActor *ctx;
    struct AtAtTemplate *tmpl;
    struct AtAtParent *parent;
    char *name;
    s32 health;
    f32 inv;
    f32 dt;

    ctx = self->unk04;
    switch (msg) {
    case 1:
    case 8: {
        tmpl = arg2;
        parent = arg2;
        self->unk14 |= 0x100;
        if (!(self->unk14 & 0x20)) {
            ctx->unk34 = arg2;
            ctx->frame.m[0][0] = tmpl->pos[0];
            ctx->frame.m[0][1] = tmpl->pos[1];
            ctx->frame.m[0][2] = tmpl->pos[2];
            name = (char *)(tmpl->nameOffset + (s32)tmpl);
        } else {
            tmpl = parent->tmpl;
            ctx->unk34 = tmpl;
            if (parent->kind->unk02 == 3) {
                ctx->frame.row[0] = *parent->pos;
                name = parent->name;
            } else {
                name = D_mission_overlay_800A6ECC; /* "-" (a literal once the INCLUDE_RODATA line can go) */
                ctx->frame.m[0][0] = 0.0f;
                ctx->frame.m[0][1] = 0.0f;
                ctx->frame.m[0][2] = 0.0f;
            }
        }
        health = *(D_main_bss_80137CE4 + &ctx->unk34->unk6C);
        ctx->unk30 = walkMeshdef0List("atat");
        ctx->unk30->unk04 = &D_mission_overlay_8010A610;
        composeEulerRotationXYZ(ctx->frame.m, tmpl->rot[0], tmpl->rot[1], tmpl->rot[2]);
        ctx->frame.m[3][0] = ctx->frame.m[3][1] = ctx->frame.m[3][2] = 0.0f;
        inv = 1.0f / ctx->unk30->unk00->unk34;
        ctx->unk54 = inv * tmpl->scale[0];
        initVec4TripletFromArgs(ctx->unk30->unk28, inv * tmpl->scale[0], inv * tmpl->scale[1], inv * tmpl->scale[2]);
        composeRotationMatrixSlot0(ctx->unk30->unk28, tmpl->rot[0]);
        composeRotationMatrixSlot1(ctx->unk30->unk28, tmpl->rot[1]);
        composeRotationMatrixSlot2(ctx->unk30->unk28, tmpl->rot[2]);
        addVec3At0x24(ctx->unk30->unk28, ctx->frame.m[0][0], ctx->frame.m[0][1], ctx->frame.m[0][2]);
        self->unk08 = ctx;
        self->unk0C = (u32)ctx->unk30;
        if (health > 0) {
            ctx->unk60 = popNpcSlotFromTail(D_main_bss_80139560[14], self);
            ctx->unk3C = lookupHmtMaterialByName(ctx->unk30, "joint_4", &ctx->unk44);
            ctx->unk40 = lookupHmtMaterialByName(ctx->unk30, "head", &ctx->unk48);
            ctx->unk66 = popNpcSlotFromTail(D_main_bss_80139560[tmpl->unkA0 == 1 ? 7 : 9], self);
            if (tmpl->unkA4 != 0) {
                ctx->unk68 = popNpcSlotFromTail(D_main_bss_80139560[tmpl->unkA0 == 1 ? 0xD : 0xC], self);
            } else {
                ctx->unk68 = 0xFFFF;
            }
            if (!(ctx->unk34->unk4C & 0x40000000)) {
                f32 v[3]; /* declared here, its slot is free again for message 3 (needed to match the frame) */

                v[2] = 0.0f;
                v[0] = 0.0f;
                v[1] = ctx->unk54 * -20.0f;
                ctx->unkE0 = spawnInheritedNpcVariantC(self->unk16, D_mission_overlay_800A6DCC, v);
                v[1] = ctx->unk54 * -5.0f;
                ctx->unkE2 = spawnInheritedNpcVariantC(self->unk16, D_mission_overlay_800A6DD0, v);
            } else {
                ctx->unkE0 = 0xFFFF;
                ctx->unkE2 = 0xFFFF;
            }
            if (!(ctx->unk34->unk4C & 0xC0000000)) {
                ctx->unk62 = popNpcSlotFromTail(D_main_bss_80139560[tmpl->unkA0 == 1 ? 0x17 : 0x16], self);
            } else {
                ctx->unk62 = 0xFFFF;
            }
        } else {
            ctx->unk60 = popNpcSlotFromTail(D_main_bss_80139560[14], self);
            popNpcSlotFromTail(D_main_bss_80139560[10], self);
            ctx->unk3C = lookupHmtMaterialByName(ctx->unk30, "joint_4", &ctx->unk44);
            ctx->unk40 = lookupHmtMaterialByName(ctx->unk30, "head", &ctx->unk48);
            ctx->unkE0 = 0xFFFF;
            ctx->unkE2 = 0xFFFF;
        }
        ctx->unk50 = ctx->unk30->unk00->unk44 * ctx->unk54;
        ctx->unk58 = 0.0f;
        ctx->unk5C = 0.0f;
        ctx->unk91 = 0;
        ctx->unk6C = 0;
        ctx->unk92 = 0;
        ctx->unk6E = 0;
        ctx->unkE4 = 0;
        ctx->unk93 = 0;
        ctx->unk4C = allocateAndInitCraftNpcContext(ctx->unk54 * 12.0f, ctx->unk54 * 32.0f, 11);
        ctx->unk4C->unk14 = 7.0f;
        ctx->unk4C->unk4 = ctx->unk54 * 0.0f;
        ctx->unk4C->unk10 = 0.0f;
        ctx->unk4C->unk18 = 0.6f;
        createAndInitObject((struct UnkPooledObject **)&ctx->unk38, 0, self, (void *)initActorFromSpawnTemplate,
                            msg == 1 ? NULL : (void *)parent);
        ctx->unkFC = 0.0f;
        if (health > 0) {
            ctx->unkD8 = 0;
            if (ctx->unk34->unk4C >= 0 && *name != '-') {
                initActorAsType1(ctx->unk38, getLevelDatItemByName(name), ctx->unk34->unk90, ctx->unk34->unk9C,
                                 ctx->unk34->unk94, ctx->unk34->unk98, 0.0f);
                updateObjectFlags110(ctx->unk38, 0x24, 0);
            }
        }
        ctx->unk90 = 0;
        ctx->unk70[0] = (s32)load_model_animation("imp_stuff/atat_walk");
        ctx->unk70[1] = (s32)load_model_animation("imp_stuff/atat_die");
        if (health > 0 && ctx->unk34->unk4C >= 0) {
            ctx->unk6F = 0;
            ctx->unkF0 = 0.0f;
            ctx->unk88 = 0.0379575f / ctx->unk54;
            ctx->unkF4 = D_mission_overlay_8010A630[0];
            ctx->unkE7 = 0;
            ctx->unk80 = fabsfAsm(((rand() & 0x7F) - 64.0f) * 0.015625f);
            ctx->unk6A = popNpcSlotFromTail(D_main_bss_80139580[0], self);
        } else {
            ctx->unk6F = 1;
            ctx->unk88 = 0.1012200043f / ctx->unk54;
            ctx->unkF0 = 2.0f;
            ctx->unkF4 = D_mission_overlay_8010A630[0];
            ctx->unkE7 = 0;
            ctx->unk80 = 1.0f;
            ctx->unk30->unk08 |= 0x40;
            ctx->unk91 = 1;
            ctx->unk6A = 0xFFFF;
            clearPendingChildNpc(ctx->unk38);
            setObjectFlagBit4((void *)self);
        }
        ctx->unk78 = flattenAnimTreeAndAllocateSlot(ctx->unk30->unk18, ctx->unk70[ctx->unk6F]);
        ctx->unk7C = markModelAnimChannelEntryActive(ctx->unk78, 0);
        ctx->unk84 = 1.0f / (ctx->unk34->unk90 * ctx->unk88);
        if (ctx->unkE6 != 4 && !(ctx->unk34->unk4C & 0x40000000)) {
            setModelAnimSlotCycleDuration(ctx->unk78, ctx->unk84);
            seekAllModelAnimChannelsInSlotToTime(ctx->unk78, ctx->unk80);
        } else {
            struct AtAtHeavyMechTmpl ht; /* in the else block: freed again for message 3 */

            setModelAnimSlotCycleDuration(ctx->unk78, 1.0f);
            seekAllModelAnimChannelsInSlotToTime(ctx->unk78, 1.0f);
            spawnNpcWithRandomRotation((void *)&ht);
            ht.unk18 = 0.0f;
            spawnHeavyMechSubEffect(&ht, self, "joint_4");
        }
        return 1;
    }
    case 2:
        if (ctx->unk70[0] != 0) {
            ctx->unk70[0] = 0;
            clearModelAnimChannelEntry(ctx->unk7C);
            releaseModelAnimSlot(ctx->unk78);
        }
        if (ctx->unk93 == 1) {
            ctx->unk93 = 0;
            factor5RemoveListNode((void *)ctx->unk94);
        }
        rs_free(ctx->unk4C);
        if (ctx->unkE0 != 0xFFFF) {
            destroyNpcSlotByIndex(ctx->unkE0);
            ctx->unkE0 = 0xFFFF;
        }
        if (ctx->unkE2 != 0xFFFF) {
            destroyNpcSlotByIndex(ctx->unkE2);
            ctx->unkE2 = 0xFFFF;
        }
        initActorRenderDescriptorIfUninit(ctx->unk38, ctx->unk92, (void *)ctx->unk34, 0, &ctx->unk34->objective);
        clearPendingAndDestroyChildNpc(&ctx->unk38);
        releaseMeshAsset((void *)ctx->unk30);
        return 1;
    case 3:
        dt = *(f32 *)arg2;
        /* Stack slots (needed to match the frame): a block-local whose address is taken moves out one block level
           after each expression statement of its current level, and its slot is freed when that level ends. ev
           (sp+0x28, in the rest of message 1's freed slots) moves out to this switch's level through the two ifs
           without braces and `los = 0`, so it stays allocated until the switch ends: the frame copy below no longer
           fits in the remaining 0x20 bytes and goes to sp+0x68. The cases are braced blocks so that no statement
           of this level follows, and message 4 then reuses all of it. */
        switch (ctx->unkE6) {
        case 0:
            ctx->unkE6 = 1;
        case 1: {
            s32 los;

            if (ctx->unk6F == 0) {
                func_mission_overlay_800AA6D0((void *)ctx, dt, ctx->unk34->unk34);
                dispatchEffectByActorType(ctx->unk38, dt);
                ctx->unk80 += dt / ctx->unk84;
                if (ctx->unk6C == 1) {
                    ctx->unk80 = 1.0f;
                }
                if (ctx->unk80 >= 1.0f) {
                    ctx->unk80 -= 1.0f;
                    if (ctx->unk91 == 1) {
                        if (ctx->unk6C != 0) {
                            struct AtAtSetMsg ev;

                            ev.unk18 = 0xE;
                            ev.unk00.asU16 = self->unk16;
                            ev.unk04 = ctx->unkEC;
                            slotDispatcherIter(ctx->unkE8, 9, (void *)&ev);
                        }
                        ctx->unk90 = 1;
                        ctx->unkE6 = 2;
                        ctx->unk30->unk08 |= 0x40;
                    }
                    if (ctx->unk90 != 0)
                        tickAtAtAudioAndWeaponState(ctx);
                }
                if (ctx->unk6F == 0)
                    atAtStepSound(ctx, dt, D_mission_overlay_8010A630, D_mission_overlay_8010A654);
            }
            los = 0; /* before the calls: the target clears it in the delay slot of the seek */
            seekAllModelAnimChannelsInSlotToTime(ctx->unk78, ctx->unk80 * ctx->unk84);
            func_mission_overlay_800EFDE0((s32)ctx->unk38, ctx->unk34->unkA8, ctx->unk34->unkAC, dt);
            tickAtAtBodyTransform(ctx, dt);
            if (isPendingChildNpcActive(ctx->unk38) == 1) {
                union AtAtFrame saved;

                saved = ctx->frame;
                lookupHmtTextureByName((void *)ctx->unk30, (u8 *)D_mission_overlay_800A6D60, 0, ctx->frame.m[0], NULL, 0);
                if (validateActorTargetLOS(ctx->unk38) == 1) {
                    los = 1;
                }
                ctx->frame = saved;
            }
            if (los == 1) {
                applyToObjectSubstructByFlag(ctx->unk38, dt, 0.0f, 0);
            }
            processAtAtSubFeatureSlot(ctx);
            break;
        }
        case 2: {
            s32 hp;

            ctx->unk80 += dt / ctx->unk84;
            switch (ctx->unk6D) {
            case 0:
                if (ctx->unk80 > 0.42f) {
                    ctx->unk6D++;
                    play3DSoundEvent(NULL, (void *)ctx, (void *)ctx->frame.m[3], 24.0f, 0.8f, 0, 0x61, 0x7F, 0x7F);
                }
                break;
            case 1:
                if (ctx->unk80 > 0.68f) {
                    ctx->unk6D++;
                    play3DSoundEvent(NULL, (void *)ctx, (void *)ctx->frame.m[3], 24.0f, 0.8f, 0, 0x61, 0x7F, 0x7F);
                }
                break;
            case 2:
                if (ctx->unk80 > 0.75f) {
                    ctx->unk6D++;
                    updateAtAtLegArticulation(ctx);
                }
            case 3:
                if (ctx->unk80 > 0.92f) {
                    ctx->unk6D++;
                    play3DSoundEvent(NULL, (void *)ctx, (void *)ctx->frame.m[3], 24.0f, 0.6f, 0, 0x77, 0x7D, 0x7D);
                }
                break;
            }
            if (ctx->unk80 > 1.0f) {
                if (ctx->unk6C != 0) {
                    D_mission_overlay_8010C9E0 |= 0x80;
                }
                ctx->unk80 = 1.0f;
                ctx->unkE6 = 3;
                hp = getNpcCurrentHealth(ctx->unk38);
                if (ctx->unk34->unkDC > 0.0f && ctx->unk34->unkDC < 1.0f) {
                    dealDamageToNpc(ctx->unk38, hp * ctx->unk34->unkDC);
                } else if (ctx->unk34->unkDC == 0.0f) {
                    dealDamageToNpc(ctx->unk38, hp + 10);
                    npcAtAtHandleDestruction(ctx, 0);
                    ctx->unkE6 = 5;
                    D_mission_overlay_8010C9E0 &= ~0x80;
                    ctx->unkF8 = 1.0f;
                    ctx->unk92 = 1;
                    return 1;
                } else if ((s32)ctx->unk34->unkDC < hp) {
                    dealDamageToNpc(ctx->unk38, hp - (s32)ctx->unk34->unkDC);
                }
                {
                    struct AtAtTemplate *t = ctx->unk34;

                    datItemSetObjectiveBooleanCount(t->objective.v[2], t->objective.v[3], t->objective.v[0],
                                                    t->objective.v[1], t->objective.v[4], ctx->unk34->objective.v[5]);
                }
                tallyMidDetailObject(self);
                unregisterAndFreeNpcSlot(ctx->unk62, self);
            }
            seekAllModelAnimChannelsInSlotToTime(ctx->unk78, ctx->unk80 * ctx->unk84);
            func_mission_overlay_800EFDE0((s32)ctx->unk38, 6, 6, dt);
            tickAtAtBodyTransform(ctx, dt);
            break;
        }
        case 3: {
            setModelAnimSlotCycleDuration(ctx->unk78, 1.0f);
            seekAllModelAnimChannelsInSlotToTime(ctx->unk78, 1.0f);
            if (getNpcCurrentHealth(ctx->unk38) <= 0) {
                npcAtAtHandleDestruction(ctx, 0);
                goto remove;
            }
            break;
        }
        case 5: {
            ctx->unkF8 -= dt;
            if (ctx->unkF8 <= 0.0f) {
                D_mission_overlay_8010C9E0 |= 0x80;
                ctx->unk92 = 1;
            remove:
                /* shared by state 3 and the out-of-range test below (the target has one copy, here) */
                destroyNpcSlotByIndex(self->unk16);
                return 1;
            }
            return 1;
        }
        }
        if (ctx->unkFC != 0.0f) {
            ctx->unkFC -= dt;
            if (ctx->unkFC <= 0.0f) {
                ctx->unkFC = 0.0f;
                ctx->unk30->unk04 = &D_mission_overlay_8010A610;
            }
        }
        if (ctx->unk34->unk88 == 0 || isNpcWithinActiveReferenceRange(ctx->frame.m[0]) != 0) {
            ctx->unkE4 = 0;
        } else if (++ctx->unkE4 >= 0x15) {
            goto remove;
        }
        destroyObjectOwnedNpcSlot(ctx->unk38);
        break;
    case 4: {
        struct AtAtDrawMsg *draw = arg2;

        if (ctx->unkE6 == 5) {
            break;
        }
        if (checkAndReturnByteFlagAsU8(draw->render, (s32)ctx->unk30, ctx, ctx->unk50) != 0) {
            if (ctx->unkE6 != 4) {
                Mat4x3 rot;
                Mat4x3 tmp;
                f32 pos[3];
                f32 cam[3];
                f32 d[3];
                f32 (*m)[3];
                struct AtAtMaterial *mat;

                pos[0] = ctx->frame.m[0][0];
                pos[1] = ctx->frame.m[0][1] - ctx->unk54 * 80.0f;
                pos[2] = ctx->frame.m[0][2];
                m = D_main_bss_80138D1C->unk28; /* same variable as the part matrices below */
                cam[0] = m[3][0];
                cam[1] = m[3][1];
                cam[2] = m[3][2];
                d[0] = pos[0] - cam[0];
                d[1] = pos[1] - cam[1];
                d[2] = pos[2] - cam[2];
                if (sampleTerrainAtNpcPosition(cam, d, D_main_bss_80138058, NULL) == 0) {
                    parseModelAnimType2Entry(ctx->unk78);
                }
                mat = ctx->unk44;
                m = ctx->unk3C->mtx;
                addVec3At0x24(m, -mat->unk50, -mat->unk54, -mat->unk58);
                composeRotationMatrixSlot0(m, ctx->unk5C * 0.5f);
                addVec3At0x24(m, mat->unk50, mat->unk54, mat->unk58);
                buildRotationMatrixSlot1(rot, ctx->unk58 * 0.25f);
                zmemcpy((u8 *)tmp, (u8 *)m, 0x30);
                mat3x4Multiply(tmp, rot, m);
                mat = ctx->unk48;
                m = ctx->unk40->mtx;
                clearVec4QuadStruct(m);
                if (mat->unk4C & 1) {
                    addVec3At0x24(m, -mat->unk50, -mat->unk54, -mat->unk58);
                }
                if (mat->unk4C & 2) {
                    applyScaleToMat3x4(m, mat->unk5C, mat->unk60, mat->unk64);
                }
                if (mat->unk4C & 4) {
                    composeQuatToMat3x4(m, mat->unk68);
                }
                composeRotationMatrixSlot0(m, ctx->unk5C * 0.5f);
                composeRotationMatrixSlot1(m, ctx->unk58);
                if ((mat->unk4C & 9) == 9) {
                    addVec3At0x24(m, mat->unk78 + mat->unk50, mat->unk7C + mat->unk54, mat->unk80 + mat->unk58);
                } else if ((mat->unk4C & 9) == 8) {
                    addVec3At0x24(m, mat->unk78, mat->unk7C, mat->unk80);
                } else if (mat->unk4C & 1) {
                    addVec3At0x24(m, mat->unk50, mat->unk54, mat->unk58);
                }
            }
            mat34CrossRowsAndCopyPos(ctx->unk30->unk28, ctx, ctx->unk54);
            addNpcToVisibilityBucket(draw->render, (void *)ctx->unk30, ctx->frame.m, ctx->unk50);
        } else {
            enqueueMeshTypeForCleanup((void *)ctx->unk30);
            mat34CrossRowsAndCopyPos(ctx->unk30->unk28, ctx, ctx->unk54);
        }
        /* no braces: the call is a statement of this block, which moves the matrices above out to the switch level
           (message 5's ht then goes above them, at sp+0xB8) */
        if (ctx->unk93 != 0)
            updateActive3DAudioSource((void *)ctx->unk94, (void *)ctx, (void *)ctx->frame.m[3], 100);
        if (ctx->unk4C != NULL) {
            struct UnkHmtTexInfo tex;

            lookupHmtTextureByName((void *)ctx->unk30, (u8 *)D_mission_overlay_800A6DCC, 0, tex.pos, NULL, 0);
            advanceNpcOnCurvedPath(draw->nodes, draw->render, (void *)&tex, ctx->unk4C);
            return 1;
        }
        break;
    }
    case 5: {
        struct AtAtHitMsg *hit = arg2;
        f32 mult;
        u8 weak;
        s32 tier;

        extrapolateNpcPositionForCurrentMode(arg2);
        play3DSoundEvent(NULL, (void *)ctx, (void *)ctx->frame.m[3], 20.0f, 0.5f, 0, 0x2A, 0x78, 0x50);
        if (getNpcCurrentHealth(ctx->unk38) > 0) {
            weak = 0;
            if (hit->unk08 != NULL && hit->unk08->name != NULL && rs_strcmp(hit->unk08->name, "body") != 0) {
                if (rs_strcmp(hit->unk08->name, "head") == 0) {
                    mult = 0.6f;
                    weak = 1;
                } else if (rs_strcmp(hit->unk08->name, "neck") == 0) {
                    mult = 1.0f;
                    weak = 1;
                } else {
                    goto body;
                }
            } else {
            body:
                mult = 0.2f;
                if (ctx->unkE6 < 2) {
                    mult = 0.1f;
                }
            }
            tier = 0;
            switch (ctx->unkE6) {
            case 0:
            case 1:
                tier = 1;
            case 2:
            case 3:
                hit->unk06 = hit->unk06 * mult;
                break;
            }
            if (dealDamageToNpc(ctx->unk38, hit->unk06) <= 0) {
                if (tier == 1 || !weak) {
                    if (ctx->unk91 == 0) {
                        struct AtAtTemplate *t = ctx->unk34;

                        datItemSetObjectiveBooleanCount(t->objective.v[2], t->objective.v[3], t->objective.v[0],
                                                        t->objective.v[1], t->objective.v[4], ctx->unk34->objective.v[5]);
                    }
                    npcAtAtHandleDestruction(ctx, 0);
                    ctx->unk92 = 1;
                    destroyNpcSlotByIndex(self->unk16);
                } else {
                    struct AtAtHeavyMechTmpl ht;

                    if (ctx->unk93 == 1) {
                        ctx->unk93 = 0;
                        factor5RemoveListNode((void *)ctx->unk94);
                    }
                    npcAtAtHandleDestruction(ctx, 1);
                    spawnNpcWithRandomRotation((void *)&ht);
                    ht.unk18 = 0.0f;
                    spawnHeavyMechSubEffect(&ht, self, "joint_4");
                    ctx->unkE6 = 4;
                    ctx->unk30->unk08 &= ~0x40;
                    if (ctx->unkE2 != 0xFFFF) {
                        destroyNpcSlotByIndex(ctx->unkE2);
                        ctx->unkE2 = 0xFFFF;
                    }
                    dealDamageToNpc(ctx->unk38, dealDamageToNpc(ctx->unk38, 0) - 500);
                }
                clearPendingChildNpc(ctx->unk38);
                setObjectFlagBit4((void *)self);
            }
        }
        if (hit->unk00 != 0xFFFF) {
            destroyNpcSlotByIndex(hit->unk00);
        }
        break;
    }
    case 9: {
        struct AtAtSetMsg *set = arg2;

        switch (set->unk18) {
        case 12:
            ctx->unkDC = getActorCurrentValueByType(ctx->unk38);
            updateType1AnimRamp(ctx->unk38, 0.0f, 0.0f, 0.0f, 0);
            ctx->unk30->unk04 = &D_mission_overlay_8010A614;
            ctx->unkFC = 0.0f;
            break;
        case 13:
            updateType1AnimRamp(ctx->unk38, ctx->unkDC, 0.0f, 0.0f, 0);
            ctx->unkFC = 3.0f;
            break;
        case 14:
            ctx->unk91 = 1;
            ctx->unk34->unk4C |= 0x80000000;
            ctx->unkEC = set->unk04;
            ctx->unkE8 = set->unk00.asU16;
            ctx->unk6C = 1;
            ctx->unkFC = 3.0f;
            if (ctx->unk6A != 0xFFFF) {
                unregisterAndFreeNpcSlot(ctx->unk6A, self);
                ctx->unk6A = 0xFFFF;
            }
            clearPendingChildNpc(ctx->unk38);
            setObjectFlagBit4((void *)self);
            break;
        case 8:
            if (getNpcCurrentHealth(ctx->unk38) > 0) {
                unregisterAndFreeNpcSlot(ctx->unk62, self);
                ctx->unk62 = popNpcSlotFromTail(D_main_bss_80139560[set->unk00.asInt == 1 ? 0x17 : 0x16], self);
                unregisterAndFreeNpcSlot(ctx->unk66, self);
                ctx->unk66 = popNpcSlotFromTail(D_main_bss_80139560[set->unk00.asInt == 1 ? 7 : 9], self);
                if (ctx->unk68 != 0xFFFF) {
                    unregisterAndFreeNpcSlot(ctx->unk68, self);
                    if (ctx->unk34->unkA4 != 0) {
                        ctx->unk68 = popNpcSlotFromTail(D_main_bss_80139560[set->unk00.asInt == 1 ? 0xD : 0xC], self);
                    }
                }
                setObjectDetailLevel(ctx->unk38, set->unk00.asInt);
            }
            break;
        }
        break;
    }
    case 7:
        dispatchSlotAction5IfActive((s32)self, arg2);
        break;
    }
    return 1;
}

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0CC9A0", fake_func_800CEF1C);
