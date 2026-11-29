#include "common.h"
#include "main/98960.h"
#include "PR/ultratypes.h"
#include "main/1D000.h"
#include "main/56F50.h"
#include "mission_overlay/0F09E0.h"

struct NiObj {
    u8 pad0[0x34];
    u8 *f34;
    s32 f38;
    u8 pad3C[0x34];
    s16 f70;
    s16 f72;
    s16 f74;
    u8 pad76[2];
    f32 f78;
    f32 f7C;
    s32 f80;
    s32 f84;
};

typedef struct {
    u8 pad0[4];
    struct NiObj *obj;
} NiActor;

typedef struct {
    s16 a;
    s16 b;
    f32 c;
    s32 d;
    s32 e;
    f32 f;
    s8 g;
    u8 pad[0x20 - 0x15];
} ImpactSlotArgs;

extern s32 D_main_bss_80137CE4;
extern u8 D_mission_overlay_8010A5AC[];
extern char D_mission_overlay_800A6994[];
extern char D_mission_overlay_800A69A0[];
extern char D_mission_overlay_800A6A0C[];
extern char D_mission_overlay_800A6A18[];
extern char D_mission_overlay_800A6A24[];
extern char D_mission_overlay_800A6A30[];

s32 spawnNpcDestructionEffect();
s32 playNpcAmbientEffect();
s32 spawnNpcImpactEffectVariant();
s32 playNpcStateChangeEffect();
s32 setNpcHealth(s32, u8 *, u8 *);
void setObjectDetailLevel(s32, s32);
void lookupHmtTextureByName(s32, char *, s32, void *, void *, s32);
void generatePerpEmitDirectionWithJitter(s32, void *, s32);
u8 tickProgressChannel(s32, void *, s32, f32 *);
s32 triggerCueWithSlotEffect(s32, s32, void *, void *, s32, f32, f32);
s32 getObjectMeshTransformOrLocal();
s16 getObjectNpcTypeId(s32);
s32 slotDispatcherIter(u16, s32, void *);
void *walkMeshdef0List(char *);

void initNpcActorFromSpawnMessage(NiActor *arg0) {
    struct NiObj *o = arg0->obj;
    u8 *e;

    if (setNpcHealth(o->f38, o->f34 + 0x6C, o->f34) > 0) {
        o->f72 = 0;
    } else {
        o->f72 = 3;
    }
    o->f84 = 0;
    o->f80 = 0;
    o->f74 = 0;
    o->f7C = 1.0f;
    o->f78 = *(f32 *)(D_main_bss_80137CE4 * 4 + o->f34 + 0x9C);
    initActorMotionParams((struct UnkActorMotion *)o->f38, *(f32 *)(o->f34 + D_main_bss_80137CE4 * 4 + 0x98),
                          *(f32 *)(o->f34 + D_main_bss_80137CE4 * 4 + 0xA0),
                          *(f32 *)(o->f34 + D_main_bss_80137CE4 * 4 + 0xA4),
                          *(f32 *)(o->f34 + D_main_bss_80137CE4 * 4 + 0xA8));
    setObjectDetailLevel(o->f38, *(s32 *)(o->f34 + 0x8C));
    switch (o->f70) {
        case 1:
            e = o->f34;
            initObjectAnimSubstruct((u8 *)o->f38, *(f32 *)(e + 0xAC), *(f32 *)(e + 0xB0), *(f32 *)(e + 0xB4),
                                    *(f32 *)(e + 0xB8), spawnNpcDestructionEffect, 0, 5.0f, 50.0f,
                                    *(f32 *)(D_main_bss_80137CE4 * 4 + e + 0xBC));
            break;
        case 3:
            e = o->f34;
            initObjectAnimSubstruct((u8 *)o->f38, *(f32 *)(e + 0xAC), *(f32 *)(e + 0xB0), *(f32 *)(e + 0xB4),
                                    *(f32 *)(e + 0xB8), playNpcAmbientEffect, 0, 10.0f, 15.0f,
                                    *(f32 *)(D_main_bss_80137CE4 * 4 + e + 0xBC));
            break;
        case 4:
            e = o->f34;
            initObjectAnimSubstruct((u8 *)o->f38, *(f32 *)(e + 0xAC), *(f32 *)(e + 0xB0), *(f32 *)(e + 0xB4),
                                    *(f32 *)(e + 0xB8), spawnNpcImpactEffectVariant, 0, 10.0f, 50.0f,
                                    *(f32 *)(D_main_bss_80137CE4 * 4 + e + 0xBC));
            break;
        default:
            e = o->f34;
            initObjectAnimSubstruct((u8 *)o->f38, *(f32 *)(e + 0xAC), *(f32 *)(e + 0xB0), *(f32 *)(e + 0xB4),
                                    *(f32 *)(e + 0xB8), playNpcStateChangeEffect, 0, 10.0f, 15.0f,
                                    *(f32 *)(D_main_bss_80137CE4 * 4 + e + 0xBC));
            break;
    }
}

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0C89C0", D_mission_overlay_800A6994);

s32 playNpcStateChangeEffect(u8 *arg0) {
    u8 emitA[0x30];
    u8 emitB[0x30];
    u8 matrix[0x30];
    f32 progressA;
    f32 progressB;
    s32 stateA;
    s32 stateB;
    u8 *npc;

    npc = *(u8 **)(arg0 + 4);
    lookupHmtTextureByName(*(s32 *)(npc + 0x30), D_mission_overlay_800A6994, 0, emitA, matrix, 0);
    lookupHmtTextureByName(*(s32 *)(npc + 0x30), D_mission_overlay_800A6994, 1, emitB, matrix, 1);
    generatePerpEmitDirectionWithJitter(*(s32 *)(npc + 0x38), emitA, 0);
    generatePerpEmitDirectionWithJitter(*(s32 *)(npc + 0x38), emitB, 1);
    stateA = tickProgressChannel(*(s32 *)(npc + 0x38), emitA, 0, &progressA);
    if (stateA == 1) {
        stateB = tickProgressChannel(*(s32 *)(npc + 0x38), emitB, 0, &progressB);
        if (stateB == stateA) {
            triggerCueWithSlotEffect(*(s32 *)(npc + 0x38), 2, emitA, D_mission_overlay_8010A5AC, stateB, 10.0f, progressA);
            triggerCueWithSlotEffect(*(s32 *)(npc + 0x38), 2, emitB, D_mission_overlay_8010A5AC, 0, 10.0f, progressB);
            *(s32 *)(npc + 0x7C) = 0;
            play3DSoundEvent(0, (struct Unk3DVecCopy *)npc, (struct Unk3DVecCopy *)(npc + 0x24), 18.0f, 0.5f, 0, 0x16, 0x7F, 0x28);
        }
    }
    return 0;
}

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0C89C0", D_mission_overlay_800A69A0);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0C89C0", spawnNpcDestructionEffect);

s32 spawnNpcImpactEffectVariant(u8 *arg0) {
    u8 emitA[0x30];
    u8 emitB[0x30];
    u8 matrix[0x30];
    ImpactSlotArgs args;
    f32 progressA;
    f32 progressB;
    u8 *npc;
    u8 *tmpl;
    s32 stateA;
    s32 stateB;
    s32 idA;
    s32 idB;
    s32 *cnt;
    s32 v;

    npc = *(u8 **)(arg0 + 4);
    tmpl = *(u8 **)(npc + 0x34);
    if (*(s32 *)(tmpl + 0xC0) == 0) {
        lookupHmtTextureByName(*(s32 *)(npc + 0x30), D_mission_overlay_800A6994, 0, emitA, matrix, 0);
        lookupHmtTextureByName(*(s32 *)(npc + 0x30), D_mission_overlay_800A6994, 1, emitB, matrix, 1);
        generatePerpEmitDirectionWithJitter(*(s32 *)(npc + 0x38), emitA, 0);
        generatePerpEmitDirectionWithJitter(*(s32 *)(npc + 0x38), emitB, 1);
        stateA = tickProgressChannel(*(s32 *)(npc + 0x38), emitA, 0, &progressA) & 0xFF;
        if (stateA != 1) {
            return 0;
        }
        stateB = tickProgressChannel(*(s32 *)(npc + 0x38), emitB, 0, &progressB) & 0xFF;
        if (stateB != stateA) {
            return 0;
        }
        triggerCueWithSlotEffect(*(s32 *)(npc + 0x38), 2, emitA, D_mission_overlay_8010A5AC, stateB, 10.0f, progressA);
        triggerCueWithSlotEffect(*(s32 *)(npc + 0x38), 2, emitB, D_mission_overlay_8010A5AC, 0, 10.0f, progressB);
        play3DSoundEvent(0, (struct Unk3DVecCopy *)npc, (struct Unk3DVecCopy *)(npc + 0x24), 18.0f, 0.5f, 0, 0x16, 0x7F, 0x28);
        return 0;
    } else {
        if (*(f32 *)(getObjectMeshTransformOrLocal(*(s32 *)(npc + 0x38), emitA) + 4) > *(f32 *)(tmpl + 0xD4) * 0.25f) {
            return 0;
        }
        cnt = (s32 *)&tmpl[D_main_bss_80137CE4 * 4 + 0xC4];
        v = *cnt;
        if (v <= 0) {
            return 0;
        }
        if (*(s32 *)(tmpl + 0xC8) == 0) {
            *cnt = v - 2;
        } else {
            *cnt = v - 1;
        }
        args.a = 0;
        idB = 0xFFFF;
        args.b = getObjectNpcTypeId(*(s32 *)(npc + 0x38));
        args.c = (f32)*(s32 *)&tmpl[D_main_bss_80137CE4 * 4 + 0xD0] * 0.033333335f;
        args.d = 0;
        args.e = 0;
        args.f = -1.0f;
        args.g = 2;
        lookupHmtTextureByName(*(s32 *)(npc + 0x30), D_mission_overlay_800A6994, 0, emitA, matrix, 0);
        lookupHmtTextureByName(*(s32 *)(npc + 0x30), D_mission_overlay_800A6994, 1, emitB, matrix, 1);
        generatePerpEmitDirectionWithJitter(*(s32 *)(npc + 0x38), emitA, 0);
        generatePerpEmitDirectionWithJitter(*(s32 *)(npc + 0x38), emitB, 1);
        idA = idB;
        if (*(s32 *)(tmpl + 0xC8) == 0) {
            if ((tickProgressChannel(*(s32 *)(npc + 0x38), emitA, 0, &progressA)) == 1) {
                idA = triggerCueWithSlotEffect(*(s32 *)(npc + 0x38), 0xB, emitA, NULL, 0, 5.0f, progressA);
            }
            if ((tickProgressChannel(*(s32 *)(npc + 0x38), emitB, 0, &progressB)) == 1) {
                idB = triggerCueWithSlotEffect(*(s32 *)(npc + 0x38), 0xB, emitB, NULL, 0, 5.0f, progressB);
            }
        } else {
            *(u16 *)(npc + 0x74) ^= 1;
            if (*(u16 *)(npc + 0x74) != 0) {
                if ((tickProgressChannel(*(s32 *)(npc + 0x38), emitA, 0, &progressA)) == 1) {
                    idA = triggerCueWithSlotEffect(*(s32 *)(npc + 0x38), 0xB, emitA, NULL, 0, 5.0f, progressA);
                }
            } else if ((tickProgressChannel(*(s32 *)(npc + 0x38), emitB, 0, &progressB)) == 1) {
                idA = triggerCueWithSlotEffect(*(s32 *)(npc + 0x38), 0xB, emitB, NULL, 0, 5.0f, progressB);
            }
        }
        if (*(s32 *)(tmpl + 0xCC) != 0) {
            if ((u16)idA != 0xFFFF) {
                slotDispatcherIter(idA & 0xFFFF, 0xA, &args);
            }
            if ((u16)idB != 0xFFFF) {
                slotDispatcherIter(idB & 0xFFFF, 0xA, &args);
            }
        }
        if ((u16)idA != 0xFFFF || (u16)idB != 0xFFFF) {
            play3DSoundEvent(0, (struct Unk3DVecCopy *)npc, (struct Unk3DVecCopy *)(npc + 0x24), 19.0f, 0.5f, 0, 0x30, 0x7F, 0x28);
        }
    }
    return 0;
}

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0C89C0", updateNpcOrientationFromMotion);

typedef struct {
    u8 pad0[0x1C];
    f32 rot[3];
    f32 scale[3];
} NpcModelTemplate;

typedef struct {
    f32 pos[3];
    u8 padC[0x24];
    struct D_main_bss_801394E8_type *mesh;
    NpcModelTemplate *tmpl;
    u8 pad38[0x38];
    s16 state;
} NpcModelOwner;

void setupNpcModelForState(NpcModelOwner *npc) {
    NpcModelTemplate *tmpl;

    releaseMeshAsset(npc->mesh);
    switch (npc->state) {
        case 2:
            npc->mesh = walkMeshdef0List(D_mission_overlay_800A6A0C);
            break;
        case 3:
            npc->mesh = walkMeshdef0List(D_mission_overlay_800A6A18);
            break;
        case 4:
            npc->mesh = walkMeshdef0List(D_mission_overlay_800A6A24);
            break;
        default:
            npc->mesh = walkMeshdef0List(D_mission_overlay_800A6A30);
            break;
    }
    tmpl = npc->tmpl;
    initVec4TripletFromArgs((f32 (*)[3])((u8 *)npc->mesh + 0x28), tmpl->scale[0], tmpl->scale[1], tmpl->scale[2]);
    composeRotationMatrixSlot0((f32 (*)[3])((u8 *)npc->mesh + 0x28), tmpl->rot[0]);
    composeRotationMatrixSlot1((f32 (*)[3])((u8 *)npc->mesh + 0x28), tmpl->rot[1]);
    composeRotationMatrixSlot2((f32 (*)[3])((u8 *)npc->mesh + 0x28), tmpl->rot[2]);
    addVec3At0x24((f32 (*)[3])((u8 *)npc->mesh + 0x28), npc->pos[0], npc->pos[1], npc->pos[2]);
}

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0C89C0", D_mission_overlay_800A6A0C);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0C89C0", D_mission_overlay_800A6A18);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0C89C0", D_mission_overlay_800A6A24);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0C89C0", D_mission_overlay_800A6A30);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0C89C0", npcTurretUpdate);

s32 playNpcAmbientEffect(u8 *arg0) {
    u8 *npc;
    u8 emit[0x30];
    f32 progress;
    u8 state;

    npc = *(u8 **)(arg0 + 4);
    lookupHmtTextureByName(*(s32 *)(npc + 0x30), D_mission_overlay_800A69A0, 0, emit, 0, 0);
    generatePerpEmitDirectionWithJitter(*(s32 *)(npc + 0x38), emit, 0);
    state = tickProgressChannel(*(s32 *)(npc + 0x38), emit, 0, &progress);
    if (state == 1) {
        triggerCueWithSlotEffect(*(s32 *)(npc + 0x38), 0, emit, D_mission_overlay_8010A5AC, state, 10.0f, progress);
        play3DSoundEvent(0, (struct Unk3DVecCopy *)npc, (struct Unk3DVecCopy *)(npc + 0x24), 15.0f, 0.5f, 0, 0x16, 0x7F, 0x28);
    }
    return 0;
}

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0C89C0", fake_func_800CA26C);

/* garbage words in the alignment padding after the last literal */
const u32 D_mission_overlay_800A6B74[] = { 0x3C02801C, 0x8C423BBC, 0x3043008B };
