#include "common.h"
#include "game_settings.h"
#include "PR/ultratypes.h"
#include "main/3F160.h"
#include "main/6C310.h"
#include "player.h"
#include "mission_overlay/0AEFF0.h"
#include "mission_overlay/0F09E0.h"
#include "main/bss_80139020.h"
#include "main/04030.h"
#include "main/5D220.h"
#include "main/56F50.h"
// Defined in main/56F50.c returning u8, but the original callers use the whole return register (they saw an
// int-returning declaration), so callers declare it here and main/56F50.h does not.
s32 checkAndReturnByteFlagAsU8(void *, s32, void *, f32);
#include "main/1D000.h"
#include "main/738F0.h"
#include "main/98960.h"
#include "main/700B0.h"
#include "mission_overlay/0F3E90.h"
#include "main/61290.h"
#include "main/bss_80130B10.h"
#include "mission_overlay/0BF800.h"
#include "mission_overlay/0ECD10.h"
#include "main/47220.h"
#include "mission_overlay/0AB2D0.h"
#include "mission_overlay/0EDD50.h"
#include "main/65540.h"
#include "mission_overlay/0F0980.h"
#include "common_variables.h"
#include "main/6A6F0.h"

/* Same layout as in mission_overlay/0F09E0.c. */
struct UnkObjectiveArgs {
    s32 v[6];
};

/* The level dat item an AT-ST is placed from. */
struct AtStTemplate {
    u16 type;                          /* 0x00 */
    u8 pad02[0xE];
    f32 pos[3];                        /* 0x10 */
    f32 rot[3];                        /* 0x1C */
    f32 scale[3];                      /* 0x28 */
    u16 unk34[0x1C];                   /* 0x34: to func_mission_overlay_800AA6D0 */
    s32 unk6C;                         /* 0x6C: health (read indexed by D_main_bss_80137CE4) */
    struct UnkObjectiveArgs objective; /* 0x70 */
    s32 unk88;                         /* 0x88: destroy when out of range */
    s32 nameOffset;                    /* 0x8C */
    f32 unk90;                         /* 0x90: walk cycle rate */
    f32 unk94;                         /* 0x94 */
    f32 unk98;                         /* 0x98 */
    f32 unk9C;                         /* 0x9C */
    s32 unkA0;                         /* 0xA0: detail level */
    s32 unkA4;                         /* 0xA4: fourth slot wanted */
    s32 unkA8;                         /* 0xA8 */
    s32 unkAC;                         /* 0xAC: to func_mission_overlay_800EFDE0 */
    s32 unkB0;                         /* 0xB0: to func_mission_overlay_800EFDE0 */
    u8 padB4[0xC8 - 0xB4];             /* 0xB4: per-difficulty arrays */
    f32 unkC8;
    f32 unkCC;
    f32 unkD0;
    f32 unkD4;
};

/* Spawn record when the AT-ST is a child of another NPC (slot flag 0x20). */
struct AtStParentKind {
    u8 unk00[2];
    u8 unk02;
};

struct AtStParent {
    char *name;                  /* 0x00 */
    struct AtStParentKind *kind; /* 0x04 */
    struct Struct3f *pos;        /* 0x08 */
    struct AtStTemplate *tmpl;   /* 0x0C */
};

struct AtStModelHdr {
    u8 pad00[0x34];
    f32 unk34;
    u8 pad38[0x44 - 0x38];
    f32 unk44;
};

struct AtStModel {
    struct AtStModelHdr *unk00;
    f32 *unk04;                  /* 0x04: LOD distances */
    u8 pad08[0x18 - 0x08];
    s32 unk18;                   /* 0x18: animation tree */
    u8 pad1C[0x28 - 0x1C];
    Mat4x3 unk28;                /* 0x28: mesh matrix */
};

/* What lookupHmtMaterialByName returns (the head and chin parts). */
struct AtStHmtNode {
    u8 pad00[0x1C];
    Mat4x3 mtx;                  /* 0x1C */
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

/* Rows: position, forward, up, velocity. */
union AtStFrame {
    Mat4x3 m;
    struct Struct3f row[4];
};

struct AtStPlayerMaterial;

struct AtStActor {
    union AtStFrame frame;              /* 0x00 */
    struct AtStModel *unk30;            /* 0x30: mesh */
    struct AtStTemplate *unk34;         /* 0x34 */
    void *unk38;                        /* 0x38: object */
    struct AtStHmtNode *unk3C;          /* 0x3C: head */
    struct AtStHmtNode *unk40;          /* 0x40: chin */
    struct AtStPlayerMaterial *unk44;   /* 0x44 */
    struct AtStPlayerMaterial *unk48;   /* 0x48 */
    struct CraftNpcCtx *unk4C;          /* 0x4C: path */
    f32 unk50;                          /* 0x50: radius */
    f32 unk54;                          /* 0x54: scale */
    f32 unk58;                          /* 0x58: head yaw */
    f32 unk5C;                          /* 0x5C: head pitch */
    f32 unk60;
    f32 unk64;                          /* 0x64: flash timer */
    f32 unk68;                          /* 0x68: flash amount */
    f32 unk6C;
    u16 unk70;                          /* 0x70: NPC slot ids */
    u16 unk72;
    u16 unk74;
    u16 unk76;
    u16 unk78;
    u16 unk7A;                          /* 0x7A: inherited NPC */
    u8 unk7C;
    u8 pad7D;
    s16 unk7E;                          /* 0x7E: 0 walk, 1 start, 2 stop */
    s32 unk80[3];                       /* 0x80: walk/start/stop animations */
    s32 unk8C;                          /* 0x8C: animation slot */
    s32 unk90;                          /* 0x90: animation channel */
    f32 unk94;                          /* 0x94: animation time */
    f32 unk98;                          /* 0x98: cycle duration */
    f32 unk9C;                          /* 0x9C: cycle rate */
    f32 unkA0;                          /* 0xA0: setType1ActorParams arguments */
    s32 unkA4;
    u8 unkA8;
    u8 unkA9;
    u8 unkAA;
    u8 unkAB;                           /* 0xAB: pending phase */
    f32 unkAC;
    f32 unkB0;
    u8 unkB4[0xF8 - 0xB4];              /* 0xB4: audio node */
    u8 unkF8;                           /* 0xF8: audio active */
    u8 unkF9;                           /* 0xF9: out-of-range counter */
    u8 unkFA;                           /* 0xFA: 0 start, 1 alive, 2 destroyed, 3 remove */
    u8 unkFB;
};

struct AtStOwner {
    u8 pad0[4];
    struct AtStActor *unk4;
};

extern s32 D_main_bss_80137CE4;
extern u8 D_main_bss_8013800C[];
extern f32 D_mission_overlay_800A73B8;
struct UnkActorMotion;
void computeBootConfigScaledVec4(s32, f32, f32, void *, f32, f32);
s32 tickAtStCannonFireEffect(struct AtStOwner *arg0, s32 arg1);
struct Unk3DAudioNode;
struct Unk3DVecCopy;
extern f32 D_mission_overlay_8010A698[];
extern f32 D_mission_overlay_8010A6A4[];
extern u8 D_mission_overlay_8010A6B8[];
extern f32 D_mission_overlay_8010A6BC[];
extern u8 D_mission_overlay_8010A6C4[];
extern f32 D_mission_overlay_8010A6C8[];
extern u8 D_mission_overlay_8010A6D8[];

typedef struct Struct3f AtStVec3;

/* What the player AT-ST's material lookups (unk3C/unk40) point at. */
struct AtStPlayerMaterial {
    u8 pad00[0x4C];
    s32 unk4C;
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

struct AtStPlayer {
    AtStVec3 pos;
    f32 vel[3];
    f32 unk18[3];
    f32 unk24[3];
    struct AtStModel *unk30;
    u8 *unk34;
    u8 *unk38;
    struct AtStPlayerMaterial *unk3C;
    struct AtStPlayerMaterial *unk40;
    f32 unk44;
    f32 unk48;
    f32 unk4C;
    f32 unk50;
    f32 unk54;
    f32 unk58;
    u8 unk5C;
    f32 unk60;
    f32 unk64;
    f32 unk68;
    f32 unk6C;
    u8 pad70[0x72 - 0x70];
    u16 unk72;
    s32 unk74[3];
    s32 unk80;
    s32 unk84;
    f32 unk88;
    f32 unk8C;
    f32 unk90;
    u8 pad94[0x9F - 0x94];
    u8 unk9F;
    s16 unkA0;
    u8 unkA2;
    u8 unkA3;
    u8 *unkA4;
    u16 unkA8;
    u8 unkAA;
    u8 unkAB;
    u16 unkAC;
    u8 unkAE;
    u8 unkAF;
    s32 unkB0;
};

extern u8 D_main_bss_80138058[];
extern u16 D_main_bss_8013957C;
f32 wrapAngleToCyclicRange(f32, f32, void *, s32);

void advanceAtStEffectPhaseSound(struct AtStActor *arg0, f32 arg1, u8 arg2) {
    f32 *times;
    u8 *kinds;

    switch (arg0->unk7E) {
    case 0:
        times = D_mission_overlay_8010A6A4;
        kinds = D_mission_overlay_8010A6B8;
        break;
    case 1:
        times = D_mission_overlay_8010A6BC;
        kinds = D_mission_overlay_8010A6C4;
        break;
    case 2:
        times = D_mission_overlay_8010A6C8;
        kinds = D_mission_overlay_8010A6D8;
        break;
    default:
        return;
    }
    arg0->unkAC += arg1 / arg0->unk98;
    if (arg0->unkAC > 1.0f) {
        arg0->unkFB = 0;
        arg0->unkAC = arg0->unk94;
        arg0->unkB0 = times[0];
    }
    if (arg2 == 0 && arg0->unkAC >= arg0->unkB0) {
        if (kinds[arg0->unkFB++] == 0) {
            play3DSoundEvent(0, (struct Unk3DVecCopy *)arg0, (struct Unk3DVecCopy *)arg0->frame.m[3], 18.0f, 0.6f, 0, 5, 0x78, 0x32);
        } else {
            play3DSoundEvent(0, (struct Unk3DVecCopy *)arg0, (struct Unk3DVecCopy *)arg0->frame.m[3], 16.0f, 0.5f, 0, 6, 0x78, 0x32);
        }
        arg0->unkB0 = times[arg0->unkFB];
    }
}

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0CFB20", D_mission_overlay_800A700C);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0CFB20", D_mission_overlay_800A7010);

extern char D_mission_overlay_800A700C[];
extern char D_mission_overlay_800A7010[];

s32 tickAtStCannonFireEffect(struct AtStOwner *arg0, s32 arg1) {
    struct AtStActor *actor = arg0->unk4;
    f32 buf[12];
    f32 progress;
    f32 w;
    u8 hit;

    if (arg1 == 0) {
        lookupHmtTextureByName(actor->unk30, D_mission_overlay_800A700C, 0, (u8 *)buf, 0, 0);
        setObjectSubstructF10IfReady(actor->unk38, 0.06666667f, 0);
        actor->unk6C = buf[1] - actor->frame.m[0][1];
        actor->unk64 = 0.0f;
    } else {
        lookupHmtTextureByName(actor->unk30, D_mission_overlay_800A7010, 0, (u8 *)buf, 0, 0);
    }
    w = (D_main_bss_80137CE4 + (f32 *)actor->unk34)[0x36];
    if (w != 0.0f) {
        resolveNpcAttachmentPos(actor->unk38, (u8 *)buf, 10.0f, w);
    }
    generatePerpEmitDirectionWithJitter(actor->unk38, (u8 *)buf, 0);
    hit = tickProgressChannel(actor->unk38, (u8 *)buf, 0, &progress);
    if (hit == 1) {
        triggerCueWithSlotEffect(actor->unk38, 3, (u8 *)buf, D_mission_overlay_8010A698, hit, 10.0f, progress);
        play3DSoundEvent(0, (struct Unk3DVecCopy *)actor, (struct Unk3DVecCopy *)actor->frame.m[3], 20.0f, 0.4f, 0, 0xD, 0x78, 0x28);
    }
    return 0;
}

extern AtStVec3 D_mission_overlay_8010A68C;
void mat34CrossRowsAndCopyPos(void *, void *, f32);
void transformVec3ByMat34(f32 *, f32 *, f32 *);
void vec3Cross(f32 *, f32 *, f32 *);

static inline f32 fabsfAsm(f32 x) {
    f32 r;
    __asm__ volatile("abs.s %0,%1" : "=f"(r) : "f"(x));
    return r;
}

#define AV(v) ((f32 *)&(v))

/* A vec3 padded to 16 bytes. The then-branch vectors of updateAtStBodyKinematics need this size (needed to
 * match): with 12-byte temps the freed stack slots are too small for the else-branch's from2 to reuse. */
typedef struct {
    f32 x, y, z, w;
} AtStVec3P;

void updateAtStBodyKinematics(struct AtStActor *a, f32 dt) {
    f32 mtx[12];
    f32 inv[12];
    AtStVec3 to;
    AtStVec3 from;
    f32 tf[12];
    f32 *p;
    f32 ang;
    f32 lim;
    f32 yaw;
    f32 pitch;
    f32 c;
    u8 r;
    u8 r2;

    r = isPendingChildNpcActive(a->unk38);
    if (r == 1 && (r2 = computeActorAnchorDeltaAfterLOS(a->unk38)) == r) {
        AtStVec3P axis;
        f32 q[4];
        AtStVec3P cr;
        AtStVec3P kf;
        AtStVec3P af;

        p = getObjectMeshTransformOrLocal(a->unk38, tf);
        mat34CrossRowsAndCopyPos(mtx, a, 1.0f);
        mat3x3InverseInto(inv, mtx);
        transformVec3ByMat34(inv, p, AV(from));
        from.y -= a->unk6C;
        vec3NormalizeInto(AV(to), AV(from));
        buildRotationMatrixSlot0(mtx, a->unk5C);
        composeRotationMatrixSlot1((f32 (*)[3])mtx, a->unk58);
        transformVec3ByMat34(mtx, AV(D_mission_overlay_8010A68C), AV(from));
        ang = constMinusSinfApprox(vec3Dot(AV(from), AV(to))) * 57.29578f;
        if (ang > 0.001f) {
            if (ang > 5.0f && a->unkF8 == 0) {
                a->unkF8 = 1;
                play3DSoundEventVariant(a->unkB4, a, a->frame.m[3], 8.0f, 0.5f, 7, 0x49, 1, 0x6E, 0x28);
            }
            lim = a->unk60 * (dt * 30.0f);
            if (lim < ang) {
                ang = lim;
            }
            vec3Cross(AV(axis), AV(from), AV(to));
            normalize_vector(AV(axis));
            quatFromAxisAngle(q, AV(axis), ang);
            rotateVec3ByQuat(q, AV(from), AV(to));
            axis.x = to.x;
            axis.y = 0.0f;
            axis.z = to.z;
            yaw = constMinusSinfApprox(vec3Dot(AV(D_mission_overlay_8010A68C), AV(axis)) / (vec3Length(AV(D_mission_overlay_8010A68C)) * vec3Length(AV(axis)))) * 57.29578f;
            *(AtStVec3 *)&kf = D_mission_overlay_8010A68C;
            kf.y = 0.0f;
            *(AtStVec3 *)&af = *(AtStVec3 *)&axis;
            af.y = 0.0f;
            vec3Cross(AV(cr), AV(kf), AV(af));
            if (!(cr.y >= 0.0f)) {
                yaw = -yaw;
            }
            buildRotationMatrixSlot1(mtx, -yaw);
            transformVec3ByMat34(mtx, AV(to), AV(axis));
            axis.x = 0.0f;
            a->unk58 = yaw;
            pitch = constMinusSinfApprox(vec3Dot(AV(D_mission_overlay_8010A68C), AV(axis)) / (vec3Length(AV(D_mission_overlay_8010A68C)) * vec3Length(AV(axis)))) * 57.29578f;
            if (!(axis.y <= 0.0f)) {
                pitch = -pitch;
            }
            a->unk5C = pitch;
            if (a->unk58 > 360.0f) {
                a->unk58 = 360.0f;
            } else if (a->unk58 < -360.0f) {
                a->unk58 = -360.0f;
            }
            if (a->unk5C > 20.0f) {
                a->unk5C = 20.0f;
            } else if (a->unk5C < -20.0f) {
                a->unk5C = -20.0f;
            }
        } else if (a->unkF8 == 1) {
            a->unkF8 = 0;
            factor5RemoveListNode(a->unkB4);
        }
    } else {
        f32 m2[12];
        AtStVec3 out;
        AtStVec3 from2;
        AtStVec3 axis;
        f32 q[4];
        AtStVec3 cr;
        AtStVec3 kf;
        AtStVec3 af;

        buildRotationMatrixSlot0(m2, a->unk5C);
        composeRotationMatrixSlot1((f32 (*)[3])m2, a->unk58);
        transformVec3ByMat34(m2, AV(D_mission_overlay_8010A68C), AV(from2));
        ang = constMinusSinfApprox(vec3Dot(AV(D_mission_overlay_8010A68C), AV(from2))) * 57.29578f;
        if (ang > 0.001f) {
            if (ang > 5.0f && a->unkF8 == 0) {
                a->unkF8 = 1;
                play3DSoundEventVariant(a->unkB4, a, a->frame.m[3], 8.0f, 0.5f, 7, 0x49, 1, 0x6E, 0x28);
            }
            lim = a->unk60 * (dt * 30.0f);
            if (lim < ang) {
                ang = lim;
            }
            vec3Cross(AV(axis), AV(from2), AV(D_mission_overlay_8010A68C));
            normalize_vector(AV(axis));
            quatFromAxisAngle(q, AV(axis), ang);
            rotateVec3ByQuat(q, AV(from2), AV(out));
            axis.x = out.x;
            axis.y = 0.0f;
            axis.z = out.z;
            yaw = constMinusSinfApprox(vec3Dot(AV(D_mission_overlay_8010A68C), AV(axis)) / (vec3Length(AV(D_mission_overlay_8010A68C)) * vec3Length(AV(axis)))) * 57.29578f;
            kf = D_mission_overlay_8010A68C;
            kf.y = 0.0f;
            af = axis;
            af.y = 0.0f;
            vec3Cross(AV(cr), AV(kf), AV(af));
            if (!(cr.y >= 0.0f)) {
                yaw = -yaw;
            }
            buildRotationMatrixSlot1(m2, -yaw);
            transformVec3ByMat34(m2, AV(out), AV(axis));
            axis.x = 0.0f;
            a->unk58 = yaw;
            pitch = constMinusSinfApprox(vec3Dot(AV(D_mission_overlay_8010A68C), AV(axis)) / (vec3Length(AV(D_mission_overlay_8010A68C)) * vec3Length(AV(axis)))) * 57.29578f;
            if (!(axis.y <= 0.0f)) {
                pitch = -pitch;
            }
            a->unk5C = pitch;
        } else if (a->unkF8 == 1) {
            a->unkF8 = 0;
            factor5RemoveListNode(a->unkB4);
        }
    }
}

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0CFB20", D_mission_overlay_800A705C);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0CFB20", D_mission_overlay_800A7060);

typedef struct {
    u8 c[4];
} AtStColor;

struct AtStObj198 {
    u8 pad000[0x198];
    u16 unk198;
};

void clearModelAnimChannelEntry(s32);
void releaseModelAnimSlot(s32);
extern AtStColor D_mission_overlay_800A705C;
extern char D_mission_overlay_800A7060[];
void spawnByteAnimDebrisDefault(struct AtStActor *);
u8 *walkMeshdef0List(char *);
void mat34CrossRowsAndCopyPos(void *, void *, f32);

void npcAtStHandleDestruction(struct AtStActor *arg0) {
    AtStVec3 at;
    AtStVec3 dir;
    AtStVec3 pos;
    AtStColor color = D_mission_overlay_800A705C;
    f32 s;
    f32 a;
    f32 b;
    f32 t;
    s32 n;
    s32 i;
    u8 *mesh;

    if (arg0->unk80[0] != 0) {
        arg0->unk80[0] = 0;
        clearModelAnimChannelEntry(arg0->unk90);
        releaseModelAnimSlot(arg0->unk8C);
    }
    pos = arg0->frame.row[0];
    if (arg0->unk34->unkA8 == 0) {
        transformMeshPartIntoWorld((struct D_main_bss_801394E8_type *)arg0->unk30, (f32 *)&pos);
    }
    s = arg0->unk54 * 2.0f;
    spawnNpcType0xAFromTemplate(&pos, arg0->unk50 * 4.0f);
    spawnByteAnimDebrisDefault(arg0);
    play3DSoundEvent(0, (struct Unk3DVecCopy *)arg0, (struct Unk3DVecCopy *)arg0->frame.m[3], 24.0f, 0.7f, 0, 0x21, 0x7D, 0x50);
    if (gGameSettings.unk23 != 0) {
spawn:
        spawnOrientedNpc(0x8002, &pos, NULL, NULL, s * 0.75f, s * 1.2f, 1.0f, 0.6f);
        spawnOrientedNpc(0x8001, &pos, NULL, &color, s * 0.75f, s * 0.9f, 1.0f, 0.4f);
    } else {
        /* gCurrentLevel is an enum (unsigned here); the target compares signed (slti). */
        switch ((s32)gCurrentLevel) {
        case 3:
        case 6:
        case 9:
        case 13:
            break;
        default:
            goto spawn;
        }
    }
    spawnDestructionEffectBurst(&pos, 0xFFFF, 1.6f, s * 0.5f, 1.5f, 1.0f);
    n = (s16)((s16)rand() % 3) + 5;
    for (i = 0; i < n; i++) {
        composeRandomRotationMatrix(&at, &dir, arg0->unk50 * 0.5f, 0x3C, 0, 0);
        at.x += pos.x;
        at.y += pos.y;
        at.z += pos.z;
        scaleVec3ByRandomRange(&dir, 3.0f, 4.0f);
        t = ((rand() & 0x7F) - 64.0f) / 12.8f;
        a = fabsfAsm(t) + 12.0f;
        t = ((rand() & 0x7F) - 64.0f) * 0.0078125f;
        b = fabsfAsm(t) + 1.8f;
        spawnDebris1Npc(&at, &dir, a, b, fabsfAsm(((rand() & 0x7F) - 64.0f) / 320.0f) + 0.2f);
    }
    switch (arg0->unk34->unkA8) {
    case 0:
        releaseMeshAsset(arg0->unk30);
        mesh = walkMeshdef0List(D_mission_overlay_800A7060);
        arg0->unk30 = (struct AtStModel *)mesh;
        mat34CrossRowsAndCopyPos(mesh + 0x28, arg0, arg0->unk54);
        getNpcContextByIndex(((struct AtStObj198 *)arg0->unk38)->unk198)->unk0C = (u32)arg0->unk30;
        arg0->unkFA = 2;
        initActorRenderDescriptorWithNpcVelocity(arg0->unk38, arg0->unk34);
        break;
    case 1:
        spawnSplineWalkerCraft(arg0, arg0->unk54 * 1.75f, arg0->unk54 * 2.25f, 12);
        /* fallthrough */
    default:
        arg0->unkFA = 3;
        break;
    }
}

s32 flattenAnimTreeAndAllocateSlot(s32, s32);
s32 markModelAnimChannelEntryActive(s32, s32);
void setModelAnimSlotCycleDuration(s32, f32);

/* A plain-block macro, needed to match. As a static inline, the parameter k is set up first, the unk54 load
 * gets a shorter life and takes $f4 from the l98 * l9C product. Wrapped in do-while(0), the three per-case
 * 1.0f loads are cross-jumped into one. */
#define AT_ST_SET_ANIM_RATE(a, k)              \
    {                                          \
        f32 t_ = (a)->unk98 * (a)->unk9C;      \
        (a)->unk9C = (k) / (a)->unk54;         \
        (a)->unk98 = 1.0f / t_;                \
    }

void advanceAtStDeathAnimPhase(struct AtStActor *arg0) {
    clearModelAnimChannelEntry(arg0->unk90);
    releaseModelAnimSlot(arg0->unk8C);
    switch (arg0->unkAB) {
    case 1:
        arg0->unk7E = 2;
        AT_ST_SET_ANIM_RATE(arg0, 0.35576922f);
        break;
    case 2:
        arg0->unk94 = 0.0f;
        arg0->unk7E = 1;
        AT_ST_SET_ANIM_RATE(arg0, 1.6818181f);
        break;
    case 3:
        arg0->unk7E = 0;
        AT_ST_SET_ANIM_RATE(arg0, 0.5f);
        break;
    default:
        return;
    }
    arg0->unk98 = 1.0f / (arg0->unk98 * arg0->unk9C);
    arg0->unk8C = flattenAnimTreeAndAllocateSlot(arg0->unk30->unk18, arg0->unk80[arg0->unk7E]);
    arg0->unk90 = markModelAnimChannelEntryActive(arg0->unk8C, 0);
    setModelAnimSlotCycleDuration(arg0->unk8C, arg0->unk98);
    advanceAtStEffectPhaseSound(arg0, 10.0f, 1);
    arg0->unkAB = 0;
}

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0CFB20", D_mission_overlay_800A70DC);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0CFB20", D_mission_overlay_800A70E0);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0CFB20", D_mission_overlay_800A70E8);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0CFB20", D_mission_overlay_800A70F4);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0CFB20", D_mission_overlay_800A7100);

/* Message 4 (draw). */
struct AtStDrawMsg {
    struct UnkRenderCtx *render; /* 0x00 */
    s32 unk04;
    struct CraftNode **nodes;    /* 0x08 */
};

/* Message 5 (hit). */
struct AtStHitMsg {
    u16 unk00;                   /* 0x00: projectile slot */
    u16 unk02;
    u16 unk04;                   /* 0x04: projectile kind */
    u16 unk06;                   /* 0x06: damage */
    f32 *unk08;                  /* 0x08: hit position */
};

/* Message 9 (set): the layout after the first word depends on the sub-kind at 0x18. */
struct AtStSetMsg {
    union {
        s32 asInt;
        f32 asFloat;
    } unk00;                     /* 0x00 */
    s32 unk04;                   /* 0x04 */
    u8 unk08;
    u8 unk09;
    u8 unk0A;
    u8 pad0B[0x18 - 0x0B];
    u8 unk18;                    /* 0x18: sub-kind */
};

/* npcAtStUpdate's strings "-", "atst", "atst_hed", "atst_chn" and "imp_stuff/atst_walk" stay INCLUDE_RODATA while
   playerAtStUpdate (still asm) references the last four by symbol; "-" is used only here but must stay ahead of them. */
extern char D_mission_overlay_800A70DC[];
extern char D_mission_overlay_800A70E0[];
extern char D_mission_overlay_800A70E8[];
extern char D_mission_overlay_800A70F4[];
extern char D_mission_overlay_800A7100[];
extern f32 D_mission_overlay_8010A680[];
extern struct AtStModel *D_main_bss_80138D1C;
void rs_free(void *);
void zmemcpy(u8 *, u8 *, u32);
u8 *lookupHmtMaterialByName(void *, char *, struct AtStPlayerMaterial **);
void parseModelAnimType2Entry(s32);
void mat3x4Multiply(Mat4x3, Mat4x3, Mat4x3);
void seekAllModelAnimChannelsInSlotToTime(s32, f32);
void composeEulerRotationXYZ(Mat4x3, f32, f32, f32);
s32 sampleTerrainAtNpcPosition(f32 *, f32 *, void *, f32 *);
void npcInitFromTemplate(struct AtStOwner *arg0);

/* Turns the frame by the head angles for the line-of-sight test, then restores it. An inline: its locals are
   one stack chunk that message 4's matrices reuse afterwards. */
static inline s32 atStHeadHasLos(struct AtStActor *ctx) {
    union AtStFrame saved;
    Mat4x3 m;
    s32 los = 0;

    if (isPendingChildNpcActive(ctx->unk38) == 1) {
        saved = ctx->frame;
        buildRotationMatrixSlot0(m, ctx->unk5C);
        composeRotationMatrixSlot1(m, ctx->unk58);
        transformVec3ByMat34(m[0], saved.m[1], ctx->frame.m[1]);
        transformVec3ByMat34(m[0], saved.m[2], ctx->frame.m[2]);
        if (validateActorTargetLOS(ctx->unk38) == 1) {
            los = 1;
        }
        ctx->frame = saved;
    }
    return los;
}

s32 npcAtStUpdate(struct D_80130BB8_type *self, u16 msg, void *arg2) {
    struct AtStActor *ctx;
    struct AtStTemplate *tmpl;
    struct AtStParent *parent;
    struct AtStModel *mesh;
    char *name;
    s32 health;
    f32 inv;
    f32 dt;
    f32 step;

    ctx = self->unk04;
    switch (msg) {
    case 1:
    case 8: {
        f32 v[3];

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
                name = D_mission_overlay_800A70DC;
                ctx->frame.m[0][0] = 0.0f;
                ctx->frame.m[0][1] = 0.0f;
                ctx->frame.m[0][2] = 0.0f;
            }
        }
        health = *(D_main_bss_80137CE4 + &ctx->unk34->unk6C);
        ctx->unk30 = (struct AtStModel *)walkMeshdef0List(health > 0 ? D_mission_overlay_800A70E0 : D_mission_overlay_800A7060);
        /* Read back into a variable that message 4 uses again: CSE then keeps the store from v0 (needed to match). */
        mesh = ctx->unk30;
        if (gGameSettings.unk23 != 0) {
            mesh->unk04 = &D_mission_overlay_8010A680[0];
        } else {
            mesh->unk04 = &D_mission_overlay_8010A680[2];
        }
        composeEulerRotationXYZ(ctx->frame.m, tmpl->rot[0], tmpl->rot[1], tmpl->rot[2]);
        ctx->frame.m[3][0] = ctx->frame.m[3][1] = ctx->frame.m[3][2] = 0.0f;
        inv = 1.0f / ctx->unk30->unk00->unk34;
        ctx->unk54 = inv * tmpl->scale[0];
        ctx->unk6C = ctx->unk54 * 4.0f * -0.520477f;
        initVec4TripletFromArgs(ctx->unk30->unk28, inv * tmpl->scale[0], inv * tmpl->scale[1], inv * tmpl->scale[2]);
        composeRotationMatrixSlot0(ctx->unk30->unk28, tmpl->rot[0]);
        composeRotationMatrixSlot1(ctx->unk30->unk28, tmpl->rot[1]);
        composeRotationMatrixSlot2(ctx->unk30->unk28, tmpl->rot[2]);
        addVec3At0x24(ctx->unk30->unk28, ctx->frame.m[0][0], ctx->frame.m[0][1], ctx->frame.m[0][2]);
        self->unk08 = ctx;
        self->unk0C = (u32)ctx->unk30;
        if (health > 0) {
            ctx->unk70 = popNpcSlotFromTail(D_main_bss_80139560[14], self);
            ctx->unk72 = popNpcSlotFromTail(D_main_bss_80139560[tmpl->unkA0 == 1 ? 0x17 : 0x16], self);
            ctx->unk3C = (struct AtStHmtNode *)lookupHmtMaterialByName(ctx->unk30, D_mission_overlay_800A70E8, &ctx->unk44);
            ctx->unk40 = (struct AtStHmtNode *)lookupHmtMaterialByName(ctx->unk30, D_mission_overlay_800A70F4, &ctx->unk48);
            ctx->unk76 = popNpcSlotFromTail(D_main_bss_80139560[tmpl->unkA0 == 1 ? 7 : 9], self);
            if (tmpl->unkA4 != 0) {
                ctx->unk78 = popNpcSlotFromTail(D_main_bss_80139560[tmpl->unkA0 == 1 ? 0xD : 0xC], self);
            } else {
                ctx->unk78 = 0xFFFF;
            }
            v[0] = ctx->unk54 * 0.0f;
            v[1] = ctx->unk54 * -1.8f;
            v[2] = ctx->unk54 * 0.0f;
            ctx->unk7A = spawnInheritedNpcVariantA(self->unk16, v);
        } else {
            popNpcSlotFromTail(D_main_bss_80139560[10], self);
            ctx->unk70 = popNpcSlotFromTail(D_main_bss_80139560[14], self);
            ctx->unk7A = 0xFFFF;
        }
        ctx->unk50 = ctx->unk30->unk00->unk44 * ctx->unk54;
        ctx->unk58 = 0.0f;
        ctx->unk5C = 0.0f;
        ctx->unkF9 = 0;
        ctx->unkF8 = 0;
        ctx->unk4C = allocateAndInitCraftNpcContext(ctx->unk54 * 0.7f, ctx->unk54 * 0.9f, 10);
        ctx->unk4C->unk14 = 1.0f;
        ctx->unk4C->unk4 = ctx->unk54 * -0.65f;
        ctx->unk4C->unk10 = 0.0f;
        ctx->unk4C->unk18 = 0.6f;
        createAndInitObject((struct UnkPooledObject **)&ctx->unk38, 0, self, (void *)npcInitFromTemplate,
                            msg == 1 ? NULL : (void *)parent);
        if (health > 0) {
            if (*name != '-') {
                initActorAsType1(ctx->unk38, getLevelDatItemByName(name), ctx->unk34->unk90, ctx->unk34->unk9C,
                                 ctx->unk34->unk94, ctx->unk34->unk98, 0.0f);
                updateObjectFlags110(ctx->unk38, 7, 0);
            }
            ctx->unk7E = 0;
            ctx->unkAC = 0.0f;
            ctx->unk9C = 0.5f / ctx->unk54;
            ctx->unkB0 = D_mission_overlay_8010A6A4[0];
            ctx->unkFB = 0;
            ctx->unkAB = 0;
            ctx->unk80[0] = (s32)load_model_animation(D_mission_overlay_800A7100);
            ctx->unk80[1] = (s32)load_model_animation("imp_stuff/atst_start");
            ctx->unk80[2] = (s32)load_model_animation("imp_stuff/atst_stop");
            ctx->unk8C = flattenAnimTreeAndAllocateSlot(ctx->unk30->unk18, ctx->unk80[ctx->unk7E]);
            ctx->unk90 = markModelAnimChannelEntryActive(ctx->unk8C, 0);
            ctx->unk94 = fabsfAsm(((rand() & 0x7F) - 64.0f) * 0.015625f);
            ctx->unk98 = 1.0f / (ctx->unk34->unk90 * ctx->unk9C);
            setModelAnimSlotCycleDuration(ctx->unk8C, ctx->unk98);
            seekAllModelAnimChannelsInSlotToTime(ctx->unk8C, 0.0f);
            return 1;
        }
        ctx->unk80[2] = 0;
        ctx->unk80[1] = 0;
        ctx->unk80[0] = 0;
        break;
    }
    case 2:
        if (ctx->unk80[0] != 0) {
            ctx->unk80[0] = 0;
            clearModelAnimChannelEntry(ctx->unk90);
            releaseModelAnimSlot(ctx->unk8C);
        }
        if (ctx->unkF8 == 1) {
            ctx->unkF8 = 0;
            factor5RemoveListNode((void *)ctx->unkB4);
        }
        if (ctx->unk4C != NULL) {
            rs_free(ctx->unk4C);
        }
        if (ctx->unk7A != 0xFFFF) {
            destroyNpcSlotByIndex(ctx->unk7A);
            ctx->unk7A = 0xFFFF;
        }
        if (!(self->unk14 & 0x20)) {
            initActorRenderDescriptorIfUninit(ctx->unk38, ctx->unk34->unkA8 != 0, (void *)ctx->unk34, 0,
                                              &ctx->unk34->objective);
        } else {
            initActorRenderDescriptorIfUninit(ctx->unk38, getNpcCurrentHealth(ctx->unk38) < 1, (void *)ctx->unk34, 0,
                                              &ctx->unk34->objective);
        }
        clearPendingAndDestroyChildNpc(&ctx->unk38);
        releaseMeshAsset((void *)ctx->unk30);
        return 1;
    case 3:
        dt = *(f32 *)arg2;
        step = dt * 4.0f; /* before the test: the target multiplies ahead of the branch */
        if (ctx->unk64 < 1.0f) {
            ctx->unk64 += step;
            if (ctx->unk64 > 1.0f) {
                ctx->unk64 = 1.0f;
                ctx->unk68 = 0.0f;
            } else if (ctx->unk64 < 0.2f) {
                ctx->unk68 = ctx->unk64 * 5.0f;
            } else {
                ctx->unk68 = 1.0f - (ctx->unk64 - 0.2f) * 1.25f;
            }
        }
        switch (ctx->unkFA) {
        case 0:
            ctx->unkFA = 1;
        case 1:
            switch (ctx->unk7E) {
            case 0:
                func_mission_overlay_800AA6D0((void *)ctx, dt, ctx->unk34->unk34);
                dispatchEffectByActorType(ctx->unk38, dt);
                ctx->unk94 += dt / ctx->unk98;
                if (ctx->unk94 > 1.0f) {
                    ctx->unk94 -= 1.0f;
                    if (ctx->unkAB != 0) {
                        advanceAtStDeathAnimPhase(ctx);
                    }
                }
                advanceAtStEffectPhaseSound(ctx, dt, 0);
                break;
            case 1:
                func_mission_overlay_800AA6D0((void *)ctx, dt, ctx->unk34->unk34);
                dispatchEffectByActorType(ctx->unk38, dt);
                ctx->unk94 += dt / ctx->unk98;
                if (ctx->unk94 > 1.0f) {
                    ctx->unk94 -= 1.0f;
                    ctx->unkAB = 3;
                    advanceAtStDeathAnimPhase(ctx);
                }
                advanceAtStEffectPhaseSound(ctx, dt, 0);
                break;
            case 2:
                if (ctx->unk94 < 1.0f) {
                    ctx->unk94 += dt / ctx->unk98;
                    if (ctx->unk94 >= 1.0f) {
                        ctx->unk94 = 1.0f;
                        setType1ActorParams(ctx->unk38, ctx->unkA0, ctx->unkA9, ctx->unkAA, ctx->unkA8, ctx->unkA4);
                    } else if (ctx->unk94 < 0.25f) {
                        func_mission_overlay_800AA6D0((void *)ctx, dt, ctx->unk34->unk34);
                        dispatchEffectByActorType(ctx->unk38, dt);
                        advanceAtStEffectPhaseSound(ctx, dt, 0);
                    }
                } else {
                    dispatchEffectByActorType(ctx->unk38, dt);
                    if (ctx->unkAB != 0) {
                        advanceAtStDeathAnimPhase(ctx);
                    }
                }
                break;
            }
            seekAllModelAnimChannelsInSlotToTime(ctx->unk8C, ctx->unk94 * ctx->unk98);
            if (func_mission_overlay_800EFDE0((s32)ctx->unk38, ctx->unk34->unkAC, ctx->unk34->unkB0, dt)) {
                ctx->unkFA = 1;
            }
            updateAtStBodyKinematics(ctx, dt);
            if (atStHeadHasLos(ctx) == 1) {
                applyToObjectSubstructByFlag(ctx->unk38, dt, 0.0f, 0);
            }
            break;
        case 2:
            break;
        case 3:
            destroyNpcSlotByIndex(self->unk16);
            return 1;
        }
        if (ctx->unk34->unk88 == 0 || isNpcWithinActiveReferenceRange(ctx->frame.m[0]) != 0) {
            ctx->unkF9 = 0;
        } else if (++ctx->unkF9 >= 0x15) {
            destroyNpcSlotByIndex(self->unk16);
            return 1;
        }
        destroyObjectOwnedNpcSlot(ctx->unk38);
        break;
    case 4: {
        struct AtStDrawMsg *draw = arg2;

        if (checkAndReturnByteFlagAsU8(draw->render, (s32)ctx->unk30, ctx, ctx->unk50) != 0) {
            if (ctx->unkFA != 2) {
                /* The matrices first: they are carved out of the freed atStHeadHasLos chunk (sp+0x38/0x68), the
                   vectors then get new slots (0x98/0xA8/0xB8). */
                Mat4x3 rot;
                Mat4x3 tmp;
                f32 pos[3];
                f32 cam[3];
                f32 d[3];
                f32 (*m)[3];
                struct AtStPlayerMaterial *mat;

                pos[0] = ctx->frame.m[0][0] - ctx->frame.m[1][0] * ctx->unk54 * 0.3f;
                pos[1] = ctx->frame.m[0][1] - ctx->unk54 * 2.6f;
                pos[2] = ctx->frame.m[0][2] - ctx->frame.m[1][2] * ctx->unk54 * 0.3f;
                m = D_main_bss_80138D1C->unk28; /* same variable as the part matrices below (keeps it in s3) */
                cam[0] = m[3][0];
                cam[1] = m[3][1];
                cam[2] = m[3][2];
                d[0] = pos[0] - cam[0];
                d[1] = pos[1] - cam[1];
                d[2] = pos[2] - cam[2];
                if (sampleTerrainAtNpcPosition(cam, d, D_main_bss_80138058, NULL) == 0) {
                    parseModelAnimType2Entry(ctx->unk8C);
                }
                m = ctx->unk3C->mtx;
                buildRotationMatrixSlot0(rot, -ctx->unk5C);
                composeRotationMatrixSlot1(rot, ctx->unk58);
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
                addVec3At0x24(m, 0.0f, 0.0f, ctx->unk68 * 8.0f);
                if ((mat->unk4C & 9) == 9) {
                    addVec3At0x24(m, mat->unk78 + mat->unk50, mat->unk7C + mat->unk54, mat->unk80 + mat->unk58);
                } else if ((mat->unk4C & 9) == 8) {
                    addVec3At0x24(m, mat->unk78, mat->unk7C, mat->unk80);
                } else if (mat->unk4C & 1) {
                    addVec3At0x24(m, mat->unk50, mat->unk54, mat->unk58);
                }
            }
            if (ctx->unkF8 != 0) {
                updateActive3DAudioSource((void *)ctx->unkB4, (void *)ctx, (void *)ctx->frame.m[3], 100);
            }
            mat34CrossRowsAndCopyPos(ctx->unk30->unk28, ctx, ctx->unk54);
            mesh = ctx->unk30; /* see message 1 */
            addNpcToVisibilityBucket(draw->render, (void *)mesh, ctx->frame.m, ctx->unk50);
        } else {
            if (ctx->unkF8 != 0) {
                updateActive3DAudioSource((void *)ctx->unkB4, (void *)ctx, (void *)ctx->frame.m[3], 100);
            }
            enqueueMeshTypeForCleanup((void *)ctx->unk30);
            mat34CrossRowsAndCopyPos(ctx->unk30->unk28, ctx, ctx->unk54);
        }
        if (ctx->unk4C != NULL) {
            advanceNpcOnCurvedPath(draw->nodes, draw->render, (void *)ctx, ctx->unk4C);
        }
        break;
    }
    case 5: {
        struct AtStHitMsg *hit = arg2;

        if (ctx->unkFA == 2) {
            if (hit->unk08 != NULL) {
                /* One literal held in an FPR for both calls (needed to match: a literal at each call is passed as li.s). */
                f32 size = 0.15f;

                if (hit->unk04 != 0xC) {
                    spawnNpcType0xAFromTemplate((s32)hit->unk08, size);
                } else {
                    spawnRandomParticleWithParent((s32)hit->unk08, 0xFFFF, size, 0);
                }
            }
        } else {
            extrapolateNpcPositionForCurrentMode(arg2);
        }
        if (getNpcCurrentHealth(ctx->unk38) > 0) {
            play3DSoundEvent(NULL, (void *)ctx, (void *)ctx->frame.m[3], 24.0f, 0.5f, 0, 0x21, 0x7D, 0x50);
            if (getObjectDetailLevel(ctx->unk38) == 1 && D_main_bss_80130B39 == 0) {
                func_mission_overlay_800EFD6C(500);
            }
            if (dealDamageToNpc(ctx->unk38, hit->unk06) <= 0) {
                npcAtStHandleDestruction(ctx);
                if (ctx->unk4C != NULL) {
                    rs_free(ctx->unk4C);
                }
                ctx->unk4C = NULL;
                unregisterAndFreeNpcSlot(ctx->unk72, self);
                unregisterAndFreeNpcSlot(ctx->unk76, self);
                if (ctx->unk78 != 0xFFFF) {
                    unregisterAndFreeNpcSlot(ctx->unk78, self);
                }
                popNpcSlotFromTail(D_main_bss_80139560[10], self);
                {
                    struct AtStTemplate *t = ctx->unk34;

                    datItemSetObjectiveBooleanCount(t->objective.v[2], t->objective.v[3], t->objective.v[0],
                                                    t->objective.v[1], t->objective.v[4], ctx->unk34->objective.v[5]);
                }
                tallyMidDetailObject(self);
                clearPendingChildNpc(ctx->unk38);
                setObjectFlagBit4((void *)self);
                if (ctx->unk7A != 0xFFFF) {
                    destroyNpcSlotByIndex(ctx->unk7A);
                    ctx->unk7A = 0xFFFF;
                }
                if (ctx->unkF8 == 1) {
                    ctx->unkF8 = 0;
                    factor5RemoveListNode((void *)ctx->unkB4);
                }
            }
        }
        if (hit->unk00 != 0xFFFF) {
            destroyNpcSlotByIndex(hit->unk00);
        }
        break;
    }
    case 9: {
        struct AtStSetMsg *set = arg2;

        switch (set->unk18) {
        case 1:
            ctx->unkA9 = set->unk09;
            ctx->unkAA = set->unk0A;
            ctx->unkA8 = set->unk08;
            ctx->unkA4 = set->unk04;
            ctx->unkA0 = set->unk00.asFloat;
            ctx->unkAB = 1;
            break;
        case 2:
            ctx->unk98 = 1.0f / (set->unk00.asFloat * ctx->unk9C);
            setModelAnimSlotCycleDuration(ctx->unk8C, ctx->unk98);
            break;
        case 3:
            ctx->unkAB = 2;
            break;
        case 8:
            if (getNpcCurrentHealth(ctx->unk38) > 0) {
                unregisterAndFreeNpcSlot(ctx->unk72, self);
                ctx->unk72 = popNpcSlotFromTail(D_main_bss_80139560[set->unk00.asInt == 1 ? 0x17 : 0x16], self);
                unregisterAndFreeNpcSlot(ctx->unk76, self);
                ctx->unk76 = popNpcSlotFromTail(D_main_bss_80139560[set->unk00.asInt == 1 ? 7 : 9], self);
                if (ctx->unk78 != 0xFFFF) {
                    unregisterAndFreeNpcSlot(ctx->unk78, self);
                    if (ctx->unk34->unkA4 != 0) {
                        ctx->unk78 = popNpcSlotFromTail(D_main_bss_80139560[set->unk00.asInt == 1 ? 0xD : 0xC], self);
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

struct AtStPlayerMesh {
    u8 pad00[0x04];
    void *unk04;
};

u8 refreshPlayerSecondaryWeaponHud(u8);

void playerAtStInit(s32 arg0, s16 arg1) {
    struct inner_player_struct *p = &gPlayers[0].inner;

    p->unk180.flags = arg1;
    p->unk0B4 = 0;
    initPlayerCraftMovementMode(p);
    p->unk0CC[28] = 0.0f;
    p->unk0CC[32] = 0.0f;
    p->unk0CC[20] = 0.0f;
    p->unk0CC[3] = 0.0f;
    p->unk0CC[4] = 0.0f;
    p->unk0CC[5] = 0.0f;
    p->blaster_to_fire = 0;
    p->currentHealth = 150.0f;
    p->maxHealth = 150.0f;
    p->unk0CC[7] = 2.625f;
    p->unk0CC[8] = 2.625f;
    p->unk0CC[9] = 0.11875f;
    p->unk0CC[10] = 0.11875f;
    p->unk0CC[11] = 1.4f;
    p->unk0CC[12] = 1.8f;
    p->unk0CC[14] = 15.0f;
    p->unk0CC[15] = 10.0f;
    p->unk0CC[16] = 1.0f;
    p->unk0CC[17] = -40.0f;
    p->unk0CC[18] = -40.0f;
    p->unk0CC[19] = 35.0f;
    p->unk0CC[21] = 35.0f;
    p->unk0CC[22] = 35.0f;
    p->unk0CC[25] = 0.75f;
    p->unk0CC[26] = 3.0f;
    p->unk0CC[27] = 20.0f;
    p->unk0CC[29] = 10.0f;
    p->unk0CC[30] = 60.0f;
    p->unk0CC[31] = 10.0f;
    p->unk0CC[33] = 5.0f;
    p->unk0CC[34] = 40.0f;
    p->unk0CC[23] = 0.2f;
    p->unk0CC[24] = 0.15f;
    p->unk160[0] = 0.0f;
    p->unk170[0] = 0.0f;
    p->unk160[1] = 0.0f;
    p->unk160[2] = 0.0f;
    p->unk170[1] = 0.0f;
    p->unk194 = 4;
    gGameSettings.unlockAndSettingsFlags[0] &= 0xFEFFFFFF;
    p->unk178 = refreshPlayerSecondaryWeaponHud(0);
}

typedef struct {
    Mat4x3 m;
} AtStMtx;


s32 spawnPlayerAtStCannonFire(struct AtStPlayer *arg0, s32 arg1) {
    f32 buf[12];
    AtStVec3 scale = { 1.0f, 1.0f, 1.5f };
    struct UnkAimCone cone;
    u8 flags[2];
    AtStMtx mtx;
    AtStVec3 axis;
    f32 quat[4];
    struct D_80130BB8_type *ctx;
    f32 ang;
    f32 lim;

    flags[0] = 0xE;
    flags[1] = 0xFF;
    if (arg1 == 0) {
        lookupHmtTextureByName(arg0->unk30, D_mission_overlay_800A700C, 0, (u8 *)buf, 0, 0);
    } else {
        lookupHmtTextureByName(arg0->unk30, D_mission_overlay_800A7010, 0, (u8 *)buf, 0, 0);
    }
    arg0->unk50 = 0.0f;
    buf[0] -= buf[3] * 0.2f;
    buf[1] -= buf[4] * 0.2f;
    buf[2] -= buf[5] * 0.2f;
    cone.pos = *(AimConeVec3 *)&buf[0];
    cone.dir = *(AimConeVec3 *)&buf[3];
    cone.angleDeg = 6.0f;
    cone.maxRange = 15.0f;
    cone.minRange = 0.0f;
    cone.slotTypes = flags;
    cone.self = arg0->unk72;
    cone.skipFlagged = 0;
    if (acquireNpcTargetsInAimCone(&cone) == 0) {
        dispatchCueByCategory(3, arg0->unk72, buf, &scale.x, 1, 10.0f, 1.0f);
    } else {
        ctx = getNpcContextByIndex(cone.ids[0]);
        lim = 3.5f;
        if (ctx->unk0C == 0) {
            mtx = *(AtStMtx *)ctx->unk08;
        } else {
            mtx = *(AtStMtx *)ctx->unk08;
            transformMeshPartIntoWorld((struct D_main_bss_801394E8_type *)ctx->unk0C, (f32 *)&mtx);
        }
        computeAnchorRelativePositionByDistanceRatio(buf, mtx.m, 10.0f, &axis.x);
        *(AtStVec3 *)&mtx.m[0] = axis;
        ang = computeTurnVectorTowardTarget((f32 (*)[3])buf, mtx.m[0], &axis);
        if (fabsfAsm(ang) > 0.01f) {
            if (ang > lim) {
                ang = lim;
            } else if (ang < -lim) {
                ang = -lim;
            }
            quatFromAxisAngleSafe(quat, &axis, ang);
            rotateVec3ByQuat(quat, &buf[3], &buf[3]);
            rotateVec3ByQuat(quat, &buf[6], &buf[6]);
        }
        dispatchCueByCategory(3, arg0->unk72, buf, &scale.x, 1, 10.0f, 1.0f);
    }
    play3DSoundEvent(0, (struct Unk3DVecCopy *)arg0, (struct Unk3DVecCopy *)arg0->unk24, 20.0f, 0.4f, 0, 0xD, 0x78, 0x28);
    return 0;
}

u8 advancePlayerAtStLocomotion(struct AtStPlayer *arg0, f32 dt) {
    u8 hit[0x28];
    AtStVec3 pos;
    f32 dir[3];
    struct findActiveNpcInSlotChain_arg1 iter;
    u16 idx;
    u32 obj;
    f32 t;
    f32 u;

    if (arg0->unk60 >= 0.0f) {
        pos.x = arg0->pos.x + arg0->vel[0];
        pos.z = arg0->pos.z + arg0->vel[2];
    } else {
        t = -arg0->vel[0];
        pos.x = arg0->pos.x + t;
        u = -arg0->vel[2];
        pos.z = arg0->pos.z + u;
    }
    if (wrapAngleToCyclicRange(pos.x, pos.z, D_main_bss_80138058, 0) < 0.8f) {
        return 1;
    }
    pos = arg0->pos;
    pos.y -= 0.12f;
    dir[0] = arg0->vel[0] * 0.2f;
    dir[1] = arg0->vel[1] * 0.2f;
    dir[2] = arg0->vel[2] * 0.2f;
    if (arg0->unk60 < 0.0f) {
        dir[0] = -dir[0];
        dir[1] = -dir[1];
        dir[2] = -dir[2];
    }
    idx = findActiveNpcInSlotChain(D_main_bss_8013957C, &iter);
    while (idx != 0xFFFF) {
        if (idx != arg0->unk72) {
            obj = getNpcContextByIndex(idx)->unk0C;
            if (obj != 0 && findSegmentObjectSphereHit((struct D_main_bss_801394E8_type *)obj, &pos, dir, (struct SegmentSphereHit *)hit)) {
                return 1;
            }
        }
        idx = revalidateNpcSlotIterator(&iter);
    }
    return 0;
}

extern u8 D_main_bss_80130B92;
void orthonormalizeFrameAndSnapToZero(Mat4x3);

void updatePlayerAtStBehavior(struct AtStPlayer *arg0, f32 dt) {
    f32 quat[4];
    f32 stick;
    f32 sx;
    f32 k;
    s32 pad;
    volatile f32 *row;

    pad = 0;
    if (!(D_main_bss_80130B88[pad].button & D_mission_overlay_8010BE18[pad].asStruct.brakes1)) {
        // Both stick reads are volatile: the sx read then depends on the stick read in the scheduler,
        // which gives the target's load order (unk64, 0.0f, stick, sx).
        row = D_mission_overlay_8010BDD8[pad];
        stick = row[1];
        sx = *(volatile f32 *)&D_mission_overlay_8010BDD8[pad][0];
        if (arg0->unk64 == 0.0f) {
            if (fabsf(stick) < 0.1f) {
                stick = 0.0f;
            }
            arg0->unk60 = stick * ((D_main_bss_80130B88[pad].button & D_mission_overlay_8010BE18[pad].asStruct.thrust) ? 5.0f : 3.0f);
        } else {
            // Dead (k is reassigned before use): keeps sx live out of the first block for sched1, and
            // jump2 deletes the empty branch, leaving only the volatile sx load.
            if (sx < 0.0f) {
                k = sx;
            }
            arg0->unk64 -= dt;
            if (arg0->unk64 < 0.0f) {
                arg0->unk64 = 0.0f;
            }
        }
        if ((arg0->unkA2 != 0 && arg0->unk60 > 0.0f) || (arg0->unkA3 != 0 && arg0->unk60 < 0.0f)) {
            arg0->unk60 = 0.0f;
        } else if (arg0->unk60 > 0.0f && arg0->unkA3 != 0) {
            arg0->unkA3 = 0;
        } else if (arg0->unk60 < 0.0f && arg0->unkA2 != 0) {
            arg0->unkA2 = 0;
        }
        if (advancePlayerAtStLocomotion(arg0, dt)) {
            if (arg0->unk60 > 0.0f) {
                arg0->unkA2 = 1;
            } else if (arg0->unk60 < 0.0f) {
                arg0->unkA3 = 1;
            }
            arg0->unk60 = 0.0f;
        }
        if (fabsfAsm(arg0->unk60) > 0.05f) {
            quatFromAxisAngle(quat, arg0->unk18, D_mission_overlay_8010BDD8[0][0] * stick);
            rotateVec3ByQuat(quat, arg0->vel, arg0->vel);
            rotateVec3ByQuat(quat, arg0->unk18, arg0->unk18);
            orthonormalizeFrameAndSnapToZero((f32 (*)[3])arg0);
        }
        if (D_main_bss_80130B92 != 1) {
            arg0->unk68 = 0.0f;
            arg0->unk6C = 0.0f;
        } else {
            pad = 1;
            arg0->unk68 = D_mission_overlay_8010BDD8[pad][0] * 80.0f;
            arg0->unk6C = D_mission_overlay_8010BDD8[pad][1] * -30.0f;
        }
    } else {
        if ((arg0->unkA2 != 0 && arg0->unk60 > 0.0f) || (arg0->unkA3 != 0 && arg0->unk60 < 0.0f)) {
            arg0->unk60 = 0.0f;
        } else if (arg0->unk60 > 0.0f && arg0->unkA3 != 0) {
            arg0->unkA3 = 0;
        } else if (arg0->unk60 < 0.0f && arg0->unkA2 != 0) {
            arg0->unkA2 = 0;
        }
        if (advancePlayerAtStLocomotion(arg0, dt)) {
            if (arg0->unk60 > 0.0f) {
                arg0->unkA2 = 1;
            } else if (arg0->unk60 < 0.0f) {
                arg0->unkA3 = 1;
            }
            arg0->unk60 = 0.0f;
        }
        if (arg0->unkAE != 0) {
            arg0->unk60 = 0.0f;
        }
        arg0->unk68 = D_mission_overlay_8010BDD8[pad][0] * 80.0f;
        arg0->unk6C = D_mission_overlay_8010BDD8[pad][1] * -30.0f;
        arg0->unk64 = 0.06f;
    }
    if (arg0->unk60 == 0.0f) {
        arg0->unkAE = 0;
        arg0->unk64 = 0.0f;
        if (arg0->unk88 > 0.83f || arg0->unk88 < 0.36f) {
            if (arg0->unk88 > 0.13f && arg0->unk88 < 0.36f) {
                arg0->unk60 = -2.0f;
                arg0->unkAE = 1;
            } else if (arg0->unk88 > 0.83f) {
                arg0->unk60 = 2.0f;
                arg0->unkAE = 1;
            }
        } else if (arg0->unk88 <= 0.83f && arg0->unk88 > 0.6f) {
            arg0->unk60 = -2.0f;
            arg0->unkAE = 1;
        } else if (arg0->unk88 < 0.53f) {
            arg0->unk60 = 2.0f;
            arg0->unkAE = 1;
        }
    }
    if (arg0->unk60 > 0.5f) {
        if (arg0->unk88 >= 0.0176f && arg0->unk88 < 0.16f && arg0->unkAB == 0) {
            arg0->unkAB = 1;
            play3DSoundEvent(0, (struct Unk3DVecCopy *)arg0, (struct Unk3DVecCopy *)arg0->unk24, 18.0f, 0.6f, 0, 5, 0x78, 0x32);
            arg0->unkAA = 0;
        } else if (arg0->unk88 >= 0.16f && arg0->unk88 < 0.545f && arg0->unkAA == 0) {
            arg0->unkAA = 1;
            play3DSoundEvent(0, (struct Unk3DVecCopy *)arg0, (struct Unk3DVecCopy *)arg0->unk24, 16.0f, 0.5f, 0, 6, 0x78, 0x32);
            arg0->unkAB = 0;
        } else if (arg0->unk88 >= 0.545f && arg0->unk88 < 0.625f && arg0->unkAB == 0) {
            arg0->unkAB = 1;
            play3DSoundEvent(0, (struct Unk3DVecCopy *)arg0, (struct Unk3DVecCopy *)arg0->unk24, 18.0f, 0.6f, 0, 5, 0x78, 0x32);
            arg0->unkAA = 0;
        } else if (arg0->unk88 >= 0.625f && arg0->unk88 < 1.0f && arg0->unkAA == 0) {
            arg0->unkAA = 1;
            play3DSoundEvent(0, (struct Unk3DVecCopy *)arg0, (struct Unk3DVecCopy *)arg0->unk24, 16.0f, 0.5f, 0, 6, 0x78, 0x32);
            arg0->unkAB = 0;
        }
    } else if (arg0->unk60 < -0.5f) {
        if (arg0->unk88 < 1.0f && arg0->unk88 > 0.625f && arg0->unkAA == 0) {
            arg0->unkAA = 1;
            play3DSoundEvent(0, (struct Unk3DVecCopy *)arg0, (struct Unk3DVecCopy *)arg0->unk24, 16.0f, 0.5f, 0, 6, 0x78, 0x32);
            arg0->unkAB = 0;
        } else if (arg0->unk88 < 0.59f && arg0->unk88 > 0.545f && arg0->unkAB == 0) {
            arg0->unkAB = 1;
            play3DSoundEvent(0, (struct Unk3DVecCopy *)arg0, (struct Unk3DVecCopy *)arg0->unk24, 18.0f, 0.6f, 0, 5, 0x78, 0x32);
            arg0->unkAA = 0;
        } else if (arg0->unk88 < 0.53f && arg0->unk88 > 0.16f && arg0->unkAA == 0) {
            arg0->unkAA = 1;
            play3DSoundEvent(0, (struct Unk3DVecCopy *)arg0, (struct Unk3DVecCopy *)arg0->unk24, 16.0f, 0.5f, 0, 6, 0x78, 0x32);
            arg0->unkAB = 0;
        } else if (arg0->unk88 < 0.12f && arg0->unk88 > 0.0176f && arg0->unkAB == 0) {
            arg0->unkAB = 1;
            play3DSoundEvent(0, (struct Unk3DVecCopy *)arg0, (struct Unk3DVecCopy *)arg0->unk24, 18.0f, 0.6f, 0, 5, 0x78, 0x32);
            arg0->unkAA = 0;
        }
    }
    if (arg0->unk48 != arg0->unk68) {
        arg0->unk48 += (arg0->unk68 - arg0->unk48) * dt * 3.0f;
    }
    if (arg0->unk4C != arg0->unk6C) {
        sx = arg0->unk6C;
        arg0->unk4C += (sx - arg0->unk4C) * dt * 3.0f;

    }
    if (arg0->unk60 > 0.0f) {
        arg0->unk8C = 1.0f / (arg0->unk60 * arg0->unk90);
        setModelAnimSlotCycleDuration(arg0->unk80, arg0->unk8C);
        arg0->unk88 += dt / arg0->unk8C;
        if (arg0->unk88 > 1.0f) {
            arg0->unk88 -= 1.0f;
        }
        seekAllModelAnimChannelsInSlotToTime(arg0->unk80, arg0->unk88 * arg0->unk8C);
    } else if (arg0->unk60 < 0.0f) {
        arg0->unk8C = -1.0f / (arg0->unk60 * arg0->unk90);
        setModelAnimSlotCycleDuration(arg0->unk80, arg0->unk8C);
        arg0->unk88 -= dt / arg0->unk8C;
        if (arg0->unk88 < 0.0f) {
            arg0->unk88 += 1.0f;
        }
        seekAllModelAnimChannelsInSlotToTime(arg0->unk80, arg0->unk88 * arg0->unk8C);
    }
    arg0->unk24[0] = arg0->vel[0] * arg0->unk60 * 0.1f;
    arg0->unk24[1] = arg0->vel[1] * arg0->unk60 * 0.1f;
    arg0->unk24[2] = arg0->vel[2] * arg0->unk60 * 0.1f;
    arg0->pos.x += arg0->unk24[0] * dt;
    arg0->pos.z += arg0->unk24[2] * dt;
    arg0->pos.y = wrapAngleToCyclicRange(arg0->pos.x, arg0->pos.z, D_main_bss_80138058, 0);
    if (arg0->unk58 != 0.0f) {
        arg0->unk58 -= dt;
        if (arg0->unk58 < 0.0f) {
            arg0->unk58 = 0.0f;
        }
    }
    if (arg0->unk58 == 0.0f
        && ((D_main_bss_80130B88[pad].button & D_mission_overlay_8010BE18[pad].asStruct.fire_blasters) || arg0->unk5C == 1)) {
        spawnPlayerAtStCannonFire(arg0, arg0->unk5C);
        k = 0.4f;
        arg0->unk5C ^= 1;
        if (arg0->unk5C != 0) {
            k = 0.1f;
        }
        arg0->unk58 = k;
    }
    if (arg0->unk50 < 1.0f) {
        arg0->unk50 += dt * 5.0f;
        if (arg0->unk50 > 1.0f) {
            arg0->unk50 = 1.0f;
            arg0->unk54 = 0.0f;
        } else if (arg0->unk50 < 0.2f) {
            arg0->unk54 = arg0->unk50 * 5.0f;
        } else {
            arg0->unk54 = 1.0f - (arg0->unk50 - 0.2f) * 1.25f;
        }
    }
}

struct AtStCraftCtx {
    u8 pad00[0x04];
    f32 unk04;
    u8 pad08[0x10 - 0x08];
    s32 unk10;
    f32 unk14;
    f32 unk18;
};

struct AtStHeavyMechTmpl {
    u8 pad00[0x08];
    f32 unk08[3];
    f32 unk14;
    f32 unk18;
    f32 unk1C;
    f32 unk20;
    f32 unk24;
    f32 unk28;
    f32 unk2C;
};

struct AtStUpdateArgs {
    u16 unk00;
    u8 pad02[0x06 - 0x02];
    u16 unk06;
    f32 *unk08;
};

struct AtStViewEntry {
    u8 pad000[0x04];
    struct {
        u8 pad00[0x04];
        u16 unk04;
    } *unk004;
    u8 pad008[0x144 - 0x008];
};

extern u8 D_main_8009E5F8[];
extern u8 D_mission_overlay_8010A6DC[];
extern struct AtStViewEntry D_main_bss_80138D18[];
extern s32 D_mission_overlay_8010C9E0;
extern s32 D_mission_overlay_8010CA1C;
void *rs_malloc(u32, u16);
void playerAtStInit(s32, s16);
void resetTransientPlayerStateFlags(void);
void teardownHudInstancesAndUnbindNpcs(void);
void updatePlayerAtStBehavior(struct AtStPlayer *, f32);
u16 spawnHeavyMechSubEffect(struct AtStHeavyMechTmpl *, struct D_80130BB8_type *, char *);
void updatePlayerHudFrame(s32, void *, f32 *);

static inline void bootScaleInl(f32 *dt) { computeBootConfigScaledVec4(0, 0.046875f, 0.046875f, D_main_bss_8013800C, 1.0f, *dt); }
static inline void bootScaleV(f32 dt) { computeBootConfigScaledVec4(0, 0.046875f, 0.046875f, D_main_bss_8013800C, 1.0f, dt); }

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0CFB20", playerAtStUpdate);

#if 0
// NON_MATCHING: score 4 - case 3 only: *dt should load first into $f2 and be stored to 0x14 before move a2 and the 1.0f store; the *dt load depends on the 0x10 store (may-alias), and a by-value helper loads it first but keeps the stores in arg order (9). Helper shapes and two permuter runs tried
s32 playerAtStUpdate(struct D_80130BB8_type *self, u16 msg, void *arg2) {
    struct AtStPlayer *pl = (struct AtStPlayer *)self->unk04;
    struct inner_player_struct *ps;
    struct AtStCraftCtx *ctx;
    f32 at[3];

    if (msg != 2 && (D_mission_overlay_8010CA1C & 4)) {
        return 1;
    }
    ps = &gPlayers[0].inner;
    switch (msg) {
    case 1:
        pl->unkA4 = rs_malloc(0x168, 0);
        zmemcpy((u8 *)pl->unkA4, (u8 *)D_main_8009E5F8, 0x168);
        zmemcpy((u8 *)D_main_8009E5F8, (u8 *)D_mission_overlay_8010A6DC, 0x168);
        pl->unkA8 = D_mission_overlay_8010BE18[0].asStruct.look_around;
        D_mission_overlay_8010BE18[0].asStruct.look_around = 0;
        pl->unkAF = (gGameSettings.unlockAndSettingsFlags[0] & 0x80) >> 7;
        gGameSettings.unlockAndSettingsFlags[0] &= ~0x80;
        ps = &gPlayers[0].inner;
        ps->object = (struct object_entry *)walkMeshdef0List(D_mission_overlay_800A70E0);
        pl->unk30 = (struct AtStModel *)ps->object;
        ((struct AtStPlayerMesh *)ps->object)->unk04 = D_mission_overlay_8010A680;
        ps->unk0B6 = self->unk16;
        self->unk0C = (u32)ps->object;
        self->unk08 = (void *)&ps->posX;
        gPlayers[0].unk002 = self->unk16;
        ps->unk0B8 = 0;
        loadPlayerStartPosition(ps, NULL);
        playerAtStInit((s32)pl, 1);
        popNpcSlotFromTail(D_main_bss_80139560[1], self);
        popNpcSlotFromTail(D_main_bss_80139560[14], self);
        pl->unk44 = (1.0f / pl->unk30->unk00->unk34) * 0.2f;
        ctx = allocateAndInitCraftNpcContext(0.18f, 0.18f, 10);
        ctx->unk14 = 1.0f;
        ctx->unk10 = 0;
        ctx->unk04 = -0.08f;
        ctx->unk18 = 0.5f;
        ps->unk0BC = ctx;
        pl->unk34 = lookupHmtMaterialByName(pl->unk30, D_mission_overlay_800A70E8, &pl->unk3C);
        pl->unk38 = lookupHmtMaterialByName(pl->unk30, D_mission_overlay_800A70F4, &pl->unk40);
        pl->unk48 = 0.0f;
        pl->unk4C = 0.0f;
        pl->unk60 = 0.1f;
        pl->unk72 = self->unk16;
        pl->unkAA = 1;
        pl->unkB0 = 40;
        pl->unk50 = 1.0f;
        pl->unk54 = 0.0f;
        pl->unk58 = 0.0f;
        pl->unk5C = 0;
        pl->unk68 = 0;
        pl->unk6C = 0;
        pl->unk64 = 0;
        pl->unkA3 = 0;
        pl->unkA2 = 0;
        pl->unkAB = 0;
        pl->unkAC = 0xFFFF;
        pl->unkAE = 0;
        pl->unk9F = 0;
        pl->unkA0 = 0;
        pl->unk90 = 0.5f / pl->unk44;
        pl->unk74[0] = load_model_animation(D_mission_overlay_800A7100);
        pl->unk74[1] = 0;
        pl->unk74[2] = 0;
        pl->unk80 = flattenAnimTreeAndAllocateSlot(pl->unk30->unk18, pl->unk74[pl->unkA0]);
        pl->unk84 = markModelAnimChannelEntryActive(pl->unk80, 0);
        pl->unk88 = 0.0f;
        pl->unk8C = 1.0f / (pl->unk60 * pl->unk90);
        setModelAnimSlotCycleDuration(pl->unk80, pl->unk8C);
        seekAllModelAnimChannelsInSlotToTime(pl->unk80, 0.0f);
        clearObjectFlagBit4(self);
        self->unk14 |= 0xC0;
        *(AtStMtx *)pl = *(AtStMtx *)&ps->posX;
        break;
    case 12:
        loadPlayerStartPosition(ps, &ps->posX);
        playerAtStInit((s32)pl, 0x40);
        resetTransientPlayerStateFlags();
        break;
    case 2:
        zmemcpy((u8 *)D_main_8009E5F8, (u8 *)pl->unkA4, 0x168);
        rs_free(pl->unkA4);
        D_mission_overlay_8010BE18[0].asStruct.look_around = pl->unkA8;
        if (pl->unkAF != 0) {
            gGameSettings.unlockAndSettingsFlags[0] |= 0x80;
        }
        rs_free(ps->unk0BC);
        releaseMeshAsset((void *)ps->object);
        teardownHudInstancesAndUnbindNpcs();
        break;
    case 3: {
        f32 *dt = arg2;

        D_main_bss_80130B88[0].button &= 0xF0FF;
        gGameSettings.unlockAndSettingsFlags[0] &= ~0x80;
        if (pl->unkB0 > 0) {
            updatePlayerAtStBehavior(pl, *dt);
        }
        *(AtStMtx *)&ps->posX = *(AtStMtx *)pl;
        bootScaleInl(dt);
        break;
    }
    case 5: {
        struct AtStUpdateArgs *args = arg2;

        if (args->unk08 != NULL) {
            vec3ExtrapolateFirstOrder(args->unk08, 0, at, -0.1f);
            distanceAndDopplerNpcHelper(at, 0.05f, 0.2f);
            spawnNpcType0xAFromTemplate((AtStVec3 *)at, 0.2f);
        }
        if (pl->unkB0 > 0) {
            pl->unkB0 -= args->unk06;
            if (pl->unkB0 <= 0) {
                struct AtStHeavyMechTmpl tmpl;
                AtStVec3 pos;

                transformMeshPartIntoWorld((struct D_main_bss_801394E8_type *)pl->unk30, (f32 *)&pos);
                pos.y -= 0.12f;
                spawnByteAnimDebrisDefault((struct AtStActor *)pl);
                spawnDestructionEffectBurst(&pos, 0xFFFF, 1.2f, 0.5f, 0.6f, 10.0f);
                spawnNpcType0xAFromTemplate(&pos, 3.0f);
                play3DSoundEvent(0, (struct Unk3DVecCopy *)pl, (struct Unk3DVecCopy *)pl->unk24, 24.0f, 0.7f, 0, 0x21, 0x7D, 0x50);
                buildRandomCameraFacingOrientation(NULL, tmpl.unk08, 0.0f, 5, -15, 1);
                tmpl.unk08[0] *= -2.0f;
                tmpl.unk08[1] *= -2.0f;
                tmpl.unk08[2] *= -2.0f;
                tmpl.unk2C = 180.0f;
                tmpl.unk24 = -0.05f;
                tmpl.unk14 = 4.0f;
                tmpl.unk18 = -3.0f;
                tmpl.unk1C = 0.5f;
                tmpl.unk20 = 0.0f;
                tmpl.unk28 = 0.0f;
                pl->unkAC = spawnHeavyMechSubEffect(&tmpl, self, D_mission_overlay_800A70E8);
                D_mission_overlay_8010C9E0 |= 2;
            }
        }
        if (args->unk00 != 0xFFFF) {
            destroyNpcSlotByIndex(args->unk00);
        }
        break;
    }
    case 15:
        *(u16 *)arg2 = 0xFFFF;
        break;
    case 4: {
        struct AtStUpdateArgs *args = arg2;
        f32 *pos;

        if (pl->unkB0 > 0) {
            f32 rot[12];
            f32 tmp[12];
            u8 *m;
            struct AtStPlayerMaterial *mat;

            parseModelAnimType2Entry(pl->unk80);
            m = pl->unk34 + 0x1C;
            buildRotationMatrixSlot0(rot, -pl->unk4C);
            composeRotationMatrixSlot1(rot, pl->unk48);
            zmemcpy((u8 *)tmp, (u8 *)m, 0x30);
            mat3x4Multiply(tmp, rot, m);
            mat = pl->unk40;
            m = pl->unk38 + 0x1C;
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
            addVec3At0x24(m, 0.0f, 0.0f, pl->unk54 * 8.0f);
            if ((mat->unk4C & 9) == 9) {
                addVec3At0x24(m, mat->unk78 + mat->unk50, mat->unk7C + mat->unk54, mat->unk80 + mat->unk58);
            } else if ((mat->unk4C & 9) == 8) {
                addVec3At0x24(m, mat->unk78, mat->unk7C, mat->unk80);
            } else if (mat->unk4C & 1) {
                addVec3At0x24(m, mat->unk50, mat->unk54, mat->unk58);
            }
        }
        pos = &ps->posX;
        mat34CrossRowsAndCopyPos(ps->object->meshdef0[0].mtx, pos, 0.2f);
        mat34CrossRowsAndCopyPos(D_main_bss_8013800C, pos, 1.0f);
        enqueueMeshTypeForCleanup(ps->object);
        if (!(ps->unk180.flags & 0x100)) {
            if (D_main_bss_80138D18[ps->unk0B8].unk004->unk04 != 3) {
                addNpcToVisibilityBucket(*(s32 *)args, ps->object, pos, 1.0f);
                if (pl->unkAC != 0xFFFF) {
                    slotDispatcherIter(pl->unkAC, 0xE, arg2);
                }
                if (!(ps->unk180.flags & 0x80)) {
                    advanceNpcOnCurvedPath(args->unk08, *(void **)args, pos, ps->unk0BC);
                }
            }
            updatePlayerHudFrame(0, args, &ps->posX);
        }
        break;
    }
    }
    return 1;
}
#endif

void npcInitFromTemplate(struct AtStOwner *arg0) {
    struct AtStActor *actor = arg0->unk4;
    struct AtStTemplate *tmpl = actor->unk34;
    s32 i;

    actor->unk64 = 1.0f;
    actor->unk68 = 0;
    if (setNpcHealth(actor->unk38, &tmpl->unk6C, tmpl) > 0) {
        actor->unkFA = 0;
        actor->unk7C = 0;
        i = D_main_bss_80137CE4;
        actor->unk60 = ((f32 *)(i + (s32 *)tmpl))[0x2F];
        initActorMotionParams(actor->unk38, (i + (f32 *)tmpl)[0x2D], (i + (f32 *)tmpl)[0x2E],
                              (i + (f32 *)tmpl)[0x30], (i + (f32 *)tmpl)[0x31]);
        initObjectAnimSubstruct(actor->unk38, tmpl->unkC8, tmpl->unkCC, tmpl->unkD0, tmpl->unkD4,
                                tickAtStCannonFireEffect, 0, 10.0f, 15.0f, 0);
        setObjectDetailLevel(actor->unk38, tmpl->unkA0);
    } else {
        actor->unkFA = 2;
    }
}
INCLUDE_ASM("asm/nonmatchings/mission_overlay/0CFB20", spawnScaledBootVec4Effect);

#if 0
// NON_MATCHING: score 6 - arg1 should be copied mtc1 a1,$f4 at entry and stored with swc1; here it is stored with sw a1 (and sw ra lands late); store order is right; enabling needs the D_mission_overlay_800A73B8 INCLUDE_RODATA swapped for a const u32 rodata_pad_0CFB20[] = { 0x8FBE0008 }
void spawnScaledBootVec4Effect(s32 arg0, f32 arg1) {
    bootScaleV(arg1);
}
#endif

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0CFB20", fake_func_800D2C98);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0CFB20", D_mission_overlay_800A73B8);
