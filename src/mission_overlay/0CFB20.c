#include "common.h"
#include "PR/ultratypes.h"
#include "main/3F160.h"

struct AtStTemplate {
    u8 pad00[0x6C];
    s32 unk6C;
    u8 pad70[0xA0 - 0x70];
    s32 unkA0;
    u8 padA4[0xA8 - 0xA4];
    s32 unkA8;
    u8 padAC[0xC8 - 0xAC];
    s32 unkC8;
    s32 unkCC;
    s32 unkD0;
    f32 unkD4;
};

struct AtStModel {
    u8 pad00[0x18];
    s32 unk18;
};

struct AtStActor {
    f32 unk00;
    f32 unk04;
    u8 pad08[0x24 - 0x08];
    f32 unk24[3];
    struct AtStModel *unk30;
    struct AtStTemplate *unk34;
    void *unk38;
    u8 pad3C[0x50 - 0x3C];
    f32 unk50;
    f32 unk54;
    f32 unk58;
    f32 unk5C;
    f32 unk60;
    f32 unk64;
    s32 unk68;
    f32 unk6C;
    u8 pad70[0x7C - 0x70];
    u8 unk7C;
    u8 pad7D;
    s16 unk7E;
    s32 unk80[3];
    s32 unk8C;
    s32 unk90;
    f32 unk94;
    f32 unk98;
    f32 unk9C;
    u8 padA0[0xAB - 0xA0];
    u8 unkAB;
    f32 unkAC;
    f32 unkB0;
    u8 unkB4[0xF8 - 0xB4];
    u8 unkF8;
    u8 padF9;
    u8 unkFA;
    u8 unkFB;
};

struct AtStOwner {
    u8 pad0[4];
    struct AtStActor *unk4;
};

extern s32 D_main_bss_80137CE4;
extern u8 D_main_bss_8013800C[];
extern f32 D_mission_overlay_800A73B8;
s32 setNpcHealth(void *, s32 *, struct AtStTemplate *);
void setObjectDetailLevel(void *, s32);
void initActorMotionParams(void *, s32, s32, s32, f32);
void initObjectAnimSubstruct(void *, s32, s32, s32, f32, void *, s32, f32, f32, s32);
void computeBootConfigScaledVec4(s32, s32, s32, void *, f32, f32);
s32 tickAtStCannonFireEffect(struct AtStOwner *arg0, s32 arg1);
void lookupHmtTextureByName(void *, char *, s32, u8 *, s32, s32);
void setObjectSubstructF10IfReady(void *, f32, s32);
void resolveNpcAttachmentPos(void *, u8 *, f32, f32);
void generatePerpEmitDirectionWithJitter(void *, u8 *, s32);
u8 tickProgressChannel(void *, u8 *, s32, f32 *);
u16 triggerCueWithSlotEffect(void *, s32, u8 *, f32 *, s32, f32, f32);
void play3DSoundEvent(s32, void *, f32 *, f32, f32, s32, s32, s32, s32);
extern f32 D_mission_overlay_8010A698[];
extern f32 D_mission_overlay_8010A6A4[];
extern u8 D_mission_overlay_8010A6B8[];
extern f32 D_mission_overlay_8010A6BC[];
extern u8 D_mission_overlay_8010A6C4[];
extern f32 D_mission_overlay_8010A6C8[];
extern u8 D_mission_overlay_8010A6D8[];

typedef struct {
    f32 x, y, z;
} AtStVec3;

struct AtStPlayer {
    AtStVec3 pos;
    f32 vel[3];
    u8 pad18[0x24 - 0x18];
    f32 unk24[3];
    struct AtStModel *unk30;
    u8 pad34[0x50 - 0x34];
    f32 unk50;
    u8 pad54[0x60 - 0x54];
    f32 unk60;
    u8 pad64[0x72 - 0x64];
    u16 unk72;
};

extern u8 D_main_bss_80138058[];
extern u16 D_main_bss_8013957C;
f32 wrapAngleToCyclicRange(f32, f32, void *, s32);
u16 revalidateNpcSlotIterator(struct findActiveNpcInSlotChain_arg1 *);
s32 findSegmentObjectSphereHit(u32, AtStVec3 *, f32 *, u8 *);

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
            play3DSoundEvent(0, arg0, arg0->unk24, 18.0f, 0.6f, 0, 5, 0x78, 0x32);
        } else {
            play3DSoundEvent(0, arg0, arg0->unk24, 16.0f, 0.5f, 0, 6, 0x78, 0x32);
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
        actor->unk6C = buf[1] - actor->unk04;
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
        play3DSoundEvent(0, actor, actor->unk24, 20.0f, 0.4f, 0, 0xD, 0x78, 0x28);
    }
    return 0;
}

extern AtStVec3 D_mission_overlay_8010A68C;
u8 isPendingChildNpcActive(void *);
u8 computeActorAnchorDeltaAfterLOS(void *);
f32 *getObjectMeshTransformOrLocal(void *, f32 *);
void mat34CrossRowsAndCopyPos(void *, void *, f32);
void mat3x3InverseInto(f32 *, f32 *);
void transformVec3ByMat34(f32 *, f32 *, f32 *);
void vec3NormalizeInto(f32 *, f32 *);
void buildRotationMatrixSlot0(f32 *, f32);
void composeRotationMatrixSlot1(f32 *, f32);
void buildRotationMatrixSlot1(f32 *, f32);
f32 vec3Dot(f32 *, f32 *);
f32 constMinusSinfApprox(f32);
void vec3Cross(f32 *, f32 *, f32 *);
void normalize_vector(f32 *);
void quatFromAxisAngle(f32 *, f32 *, f32);
void rotateVec3ByQuat(f32 *, f32 *, f32 *);
f32 vec3Length(f32 *);
s32 factor5RemoveListNode(void *);
void play3DSoundEventVariant(void *, void *, f32 *, f32, f32, s32, s32, s32, s32, s32);

#define AV(v) ((f32 *)&(v))

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0CFB20", updateAtStBodyKinematics);

#if 0
// NON_MATCHING: score 52 - only stack layout differs: else-branch locals from from2 onward sit 0x10 higher (target frame 0x1B8, ours 0x1C8); code otherwise identical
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
        AtStVec3 axis;
        f32 q[4];
        AtStVec3 cr;
        AtStVec3 kf;
        AtStVec3 af;

        p = getObjectMeshTransformOrLocal(a->unk38, tf);
        mat34CrossRowsAndCopyPos(mtx, a, 1.0f);
        mat3x3InverseInto(inv, mtx);
        transformVec3ByMat34(inv, p, AV(from));
        from.y -= a->unk6C;
        vec3NormalizeInto(AV(to), AV(from));
        buildRotationMatrixSlot0(mtx, a->unk5C);
        composeRotationMatrixSlot1(mtx, a->unk58);
        transformVec3ByMat34(mtx, AV(D_mission_overlay_8010A68C), AV(from));
        ang = constMinusSinfApprox(vec3Dot(AV(from), AV(to))) * 57.29578f;
        if (ang > 0.001f) {
            if (ang > 5.0f && a->unkF8 == 0) {
                a->unkF8 = 1;
                play3DSoundEventVariant(a->unkB4, a, a->unk24, 8.0f, 0.5f, 7, 0x49, 1, 0x6E, 0x28);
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
            kf = D_mission_overlay_8010A68C;
            kf.y = 0.0f;
            af = axis;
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
        composeRotationMatrixSlot1(m2, a->unk58);
        transformVec3ByMat34(m2, AV(D_mission_overlay_8010A68C), AV(from2));
        ang = constMinusSinfApprox(vec3Dot(AV(D_mission_overlay_8010A68C), AV(from2))) * 57.29578f;
        if (ang > 0.001f) {
            if (ang > 5.0f && a->unkF8 == 0) {
                a->unkF8 = 1;
                play3DSoundEventVariant(a->unkB4, a, a->unk24, 8.0f, 0.5f, 7, 0x49, 1, 0x6E, 0x28);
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
#endif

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
extern u8 D_main_bss_80130B63;
extern s32 gCurrentLevel;
void transformMeshPartIntoWorld(u32, void *);
void spawnNpcType0xAFromTemplate(AtStVec3 *, f32);
void spawnByteAnimDebrisDefault(struct AtStActor *);
void spawnOrientedNpc(s32, AtStVec3 *, AtStVec3 *, AtStColor *, f32, f32, f32, f32);
void spawnDestructionEffectBurst(AtStVec3 *, s32, f32, f32, f32, f32);
u16 rand(void);
void composeRandomRotationMatrix(AtStVec3 *, AtStVec3 *, f32, s32, s32, s32);
void scaleVec3ByRandomRange(AtStVec3 *, f32, f32);
void spawnDebris1Npc(AtStVec3 *, AtStVec3 *, f32, f32, f32);
void releaseMeshAsset(void *);
u8 *walkMeshdef0List(char *);
void mat34CrossRowsAndCopyPos(void *, void *, f32);
void initActorRenderDescriptorWithNpcVelocity(void *, void *);
void spawnSplineWalkerCraft(struct AtStActor *, f32, f32, s16);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0CFB20", npcAtStHandleDestruction);

#if 0
// NON_MATCHING: score 38 - regalloc: rand-spread intermediates should be in $f0 with abs.s into $f22/$f20; loop i++ and at.z load order scheduling; spline-walker mul regs swapped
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
    pos = *(AtStVec3 *)arg0;
    if (arg0->unk34->unkA8 == 0) {
        transformMeshPartIntoWorld((u32)arg0->unk30, &pos);
    }
    s = arg0->unk54 * 2.0f;
    spawnNpcType0xAFromTemplate(&pos, arg0->unk50 * 4.0f);
    spawnByteAnimDebrisDefault(arg0);
    play3DSoundEvent(0, arg0, arg0->unk24, 24.0f, 0.7f, 0, 0x21, 0x7D, 0x50);
    if (D_main_bss_80130B63 != 0) {
spawn:
        spawnOrientedNpc(0x8002, &pos, NULL, NULL, s * 0.75f, s * 1.2f, 1.0f, 0.6f);
        spawnOrientedNpc(0x8001, &pos, NULL, &color, s * 0.75f, s * 0.9f, 1.0f, 0.4f);
    } else {
        switch (gCurrentLevel) {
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
        a = fabsf(t) + 12.0f;
        t = ((rand() & 0x7F) - 64.0f) * 0.0078125f;
        b = fabsf(t) + 1.8f;
        spawnDebris1Npc(&at, &dir, a, b, fabsf(((rand() & 0x7F) - 64.0f) / 320.0f) + 0.2f);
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
        arg0->unkFA = 3;
        break;
    default:
        arg0->unkFA = 3;
        break;
    }
}
#endif

s32 flattenAnimTreeAndAllocateSlot(s32, s32);
s32 markModelAnimChannelEntryActive(s32, s32);
void setModelAnimSlotCycleDuration(s32, f32);

static inline void setAtStAnimRate(struct AtStActor *arg0, f32 k) {
    f32 t = arg0->unk98 * arg0->unk9C;
    arg0->unk9C = k / arg0->unk54;
    arg0->unk98 = 1.0f / t;
}

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0CFB20", advanceAtStDeathAnimPhase);

#if 0
// NON_MATCHING: score 11 - regalloc: product t and unk54 swapped between $f4/$f6 in the three per-case blocks (inline is required to keep the per-case 1.0f loads)
void advanceAtStDeathAnimPhase(struct AtStActor *arg0) {
    clearModelAnimChannelEntry(arg0->unk90);
    releaseModelAnimSlot(arg0->unk8C);
    switch (arg0->unkAB) {
    case 1:
        arg0->unk7E = 2;
        setAtStAnimRate(arg0, 0.35576922f);
        break;
    case 2:
        arg0->unk94 = 0.0f;
        arg0->unk7E = 1;
        setAtStAnimRate(arg0, 1.6818181f);
        break;
    case 3:
        arg0->unk7E = 0;
        setAtStAnimRate(arg0, 0.5f);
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
#endif

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0CFB20", D_mission_overlay_800A70DC);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0CFB20", D_mission_overlay_800A70E0);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0CFB20", D_mission_overlay_800A70E8);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0CFB20", D_mission_overlay_800A70F4);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0CFB20", D_mission_overlay_800A7100);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0CFB20", npcAtStUpdate);

struct AtStPlayerState {
    u8 pad000[0xB4];
    u16 unkB4;
    u8 padB6[0xC0 - 0xB6];
    f32 unkC0;
    f32 unkC4;
    f32 unkC8;
    f32 unkCC;
    f32 unkD0;
    f32 unkD4;
    f32 unkD8;
    f32 unkDC;
    f32 unkE0;
    f32 unkE4;
    f32 unkE8;
    f32 unkEC;
    f32 unkF0;
    f32 unkF4;
    f32 unkF8;
    f32 unkFC;
    f32 unk100;
    f32 unk104;
    f32 unk108;
    f32 unk10C;
    f32 unk110;
    f32 unk114;
    f32 unk118;
    f32 unk11C;
    f32 unk120;
    f32 unk124;
    f32 unk128;
    f32 unk12C;
    f32 unk130;
    f32 unk134;
    f32 unk138;
    f32 unk13C;
    f32 unk140;
    f32 unk144;
    f32 unk148;
    f32 unk14C;
    f32 unk150;
    f32 unk154;
    u16 unk158;
    u16 pad15A;
    f32 unk15C;
    f32 unk160;
    f32 unk164;
    f32 unk168;
    f32 unk16C;
    f32 unk170;
    f32 unk174;
    s32 unk178;
    u8 pad17C[0x180 - 0x17C];
    s16 unk180;
    u8 pad182[0x194 - 0x182];
    s32 unk194;
};

extern struct AtStPlayerState D_main_bss_80137DBC;
extern u32 gGameSettings[];
void initPlayerCraftMovementMode(void *);
u8 refreshPlayerSecondaryWeaponHud(u8);

void playerAtStInit(s32 arg0, s16 arg1) {
    struct AtStPlayerState *p = &D_main_bss_80137DBC;

    p->unk180 = arg1;
    p->unkB4 = 0;
    initPlayerCraftMovementMode(p);
    p->unk13C = 0.0f;
    p->unk14C = 0.0f;
    p->unk11C = 0.0f;
    p->unkD8 = 0.0f;
    p->unkDC = 0.0f;
    p->unkE0 = 0.0f;
    p->unk158 = 0;
    p->unkC0 = 150.0f;
    p->unkC4 = 150.0f;
    p->unkE8 = 2.625f;
    p->unkEC = 2.625f;
    p->unkF0 = 0.11875f;
    p->unkF4 = 0.11875f;
    p->unkF8 = 1.4f;
    p->unkFC = 1.8f;
    p->unk104 = 15.0f;
    p->unk108 = 10.0f;
    p->unk10C = 1.0f;
    p->unk110 = -40.0f;
    p->unk114 = -40.0f;
    p->unk118 = 35.0f;
    p->unk120 = 35.0f;
    p->unk124 = 35.0f;
    p->unk130 = 0.75f;
    p->unk134 = 3.0f;
    p->unk138 = 20.0f;
    p->unk140 = 10.0f;
    p->unk144 = 60.0f;
    p->unk148 = 10.0f;
    p->unk150 = 5.0f;
    p->unk154 = 40.0f;
    p->unk128 = 0.2f;
    p->unk12C = 0.15f;
    p->unk160 = 0.0f;
    p->unk170 = 0.0f;
    p->unk164 = 0.0f;
    p->unk168 = 0.0f;
    p->unk174 = 0.0f;
    p->unk194 = 4;
    gGameSettings[3] &= 0xFEFFFFFF;
    p->unk178 = refreshPlayerSecondaryWeaponHud(0);
}


typedef struct {
    f32 m[12];
} AtStMtx;

struct AtStAimCone {
    AtStVec3 pos;
    AtStVec3 dir;
    f32 unk18;
    f32 unk1C;
    s32 unk20;
    u8 *unk24;
    u16 unk28;
    u8 unk2A;
    u8 pad2B;
    u16 unk2C;
    u8 pad2E[0x70 - 0x2E];
};

s32 acquireNpcTargetsInAimCone(struct AtStAimCone *);
void transformMeshPartIntoWorld(u32, void *);
void computeAnchorRelativePositionByDistanceRatio(f32 *, AtStMtx *, f32, AtStVec3 *);
f32 computeTurnVectorTowardTarget(f32 *, AtStMtx *, AtStVec3 *);
void quatFromAxisAngleSafe(f32 *, AtStVec3 *, f32);
void rotateVec3ByQuat(f32 *, f32 *, f32 *);
void dispatchCueByCategory(s32, u16, f32 *, AtStVec3 *, s32, f32, f32);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0CFB20", D_mission_overlay_800A721C);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0CFB20", spawnPlayerAtStCannonFire);

#if 0
// NON_MATCHING: score 14 - no-target branch should be bnez+j with &buf kept in s0 (CSE through skipped block); abs.s/0.01f reg order; needs D_mission_overlay_800A721C INCLUDE_RODATA removed (scale initializer)
s32 spawnPlayerAtStCannonFire(struct AtStPlayer *arg0, s32 arg1) {
    f32 buf[12];
    AtStVec3 scale = { 1.0f, 1.0f, 1.5f };
    struct AtStAimCone cone;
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
    cone.pos = *(AtStVec3 *)&buf[0];
    cone.dir = *(AtStVec3 *)&buf[3];
    cone.unk18 = 6.0f;
    cone.unk1C = 15.0f;
    cone.unk20 = 0;
    cone.unk24 = flags;
    cone.unk2A = 0;
    cone.unk28 = arg0->unk72;
    if (acquireNpcTargetsInAimCone(&cone) != 0) {
        ctx = getNpcContextByIndex(cone.unk2C);
        lim = 3.5f;
        if (ctx->unk0C == 0) {
            mtx = *(AtStMtx *)ctx->unk08;
        } else {
            mtx = *(AtStMtx *)ctx->unk08;
            transformMeshPartIntoWorld(ctx->unk0C, &mtx);
        }
        computeAnchorRelativePositionByDistanceRatio(buf, &mtx, 10.0f, &axis);
        *(AtStVec3 *)&mtx.m[0] = axis;
        ang = computeTurnVectorTowardTarget(buf, &mtx, &axis);
        if (fabsf(ang) > 0.01f) {
            if (ang > lim) {
                ang = lim;
            } else if (ang < -lim) {
                ang = -lim;
            }
            quatFromAxisAngleSafe(quat, &axis, ang);
            rotateVec3ByQuat(quat, &buf[3], &buf[3]);
            rotateVec3ByQuat(quat, &buf[6], &buf[6]);
        }
    }
    dispatchCueByCategory(3, arg0->unk72, buf, &scale, 1, 10.0f, 1.0f);
    play3DSoundEvent(0, arg0, arg0->unk24, 20.0f, 0.4f, 0, 0xD, 0x78, 0x28);
    return 0;
}
#endif

s32 advancePlayerAtStLocomotion(struct AtStPlayer *arg0) {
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
            if (obj != 0 && findSegmentObjectSphereHit(obj, &pos, dir, hit)) {
                return 1;
            }
        }
        idx = revalidateNpcSlotIterator(&iter);
    }
    return 0;
}

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0CFB20", updatePlayerAtStBehavior);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0CFB20", playerAtStUpdate);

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
        initActorMotionParams(actor->unk38, (i + (s32 *)tmpl)[0x2D], (i + (s32 *)tmpl)[0x2E],
                              (i + (s32 *)tmpl)[0x30], ((f32 *)(i + (s32 *)tmpl))[0x31]);
        initObjectAnimSubstruct(actor->unk38, tmpl->unkC8, tmpl->unkCC, tmpl->unkD0, tmpl->unkD4,
                                tickAtStCannonFireEffect, 0, 10.0f, 15.0f, 0);
        setObjectDetailLevel(actor->unk38, tmpl->unkA0);
    } else {
        actor->unkFA = 2;
    }
}
INCLUDE_ASM("asm/nonmatchings/mission_overlay/0CFB20", spawnScaledBootVec4Effect);

#if 0
// NON_MATCHING: score 8 - arg1 stored with sw a1 instead of mtc1/swc1, scheduling; needs D_mission_overlay_800A73B8 INCLUDE_RODATA replaced by the 1.0f literal plus a trailing .word 0x8FBE0008 rodata pad
void spawnScaledBootVec4Effect(s32 arg0, f32 arg1) {
    computeBootConfigScaledVec4(0, 0x3D400000, 0x3D400000, D_main_bss_8013800C, 1.0f, arg1);
}
#endif

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0CFB20", fake_func_800D2C98);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0CFB20", D_mission_overlay_800A73B8);
