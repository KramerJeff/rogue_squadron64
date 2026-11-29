#include "common.h"

#include "PR/ultratypes.h"
#include "mission_overlay/0F09E0.h"

typedef struct {
    f32 x, y, z;
} AttVec3;

struct AttachState {
    u8 pad0[0x8];
    f32 unk8;
    f32 unkC;
    f32 unk10[3];
    f32 unk1C[3];
    u8 unk28[0xB0 - 0x28];
    u8 unkB0;
    u8 padB1[0xB3 - 0xB1];
    u8 unkB3;
    u8 unkB4[4];
};

struct CraftTemplate {
    u8 pad0[0x6C];
    s32 unk6C;
    u8 pad70[0x90 - 0x70];
    f32 unk90;
    u8 pad94[0xA4 - 0x94];
    s32 unkA4;
    u8 padA8[0xE4 - 0xA8];
    f32 unkE4;
    f32 unkE8;
    f32 unkEC;
    f32 unkF0;
    u8 padF4[0x108 - 0xF4];
    f32 unk108;
    f32 unk10C;
    f32 unk110;
    f32 unk114;
    u8 pad118[0x128 - 0x118];
    s32 unk128;
    s32 unk12C;
    s32 unk130;
};

struct AttachObj {
    u8 pad0[0x198];
    u16 unk198;
    u8 pad19A[0x1A8 - 0x19A];
    struct AttachState *unk1A8;
};

struct DebrisBone;

struct AttachActor {
    u8 pad0[0xC];
    AttVec3 unkC;
    u8 pad18[0x24 - 0x18];
    f32 unk24[3];
    void *unk30;
    struct CraftTemplate *unk34;
    struct AttachObj *unk38;
    void *unk3C[3];
    void *unk48[3];
    void *unk54[3];
    struct DebrisBone *unk60[3];
    struct DebrisBone *unk6C[3];
    struct DebrisBone *unk78[3];
    s32 unk84;
    f32 unk88;
    f32 unk8C[3];
    f32 unk98[3];
    u8 padA4[0xB1 - 0xA4];
    u8 unkB1;
    u8 unkB2;
    u8 padB3;
    s16 unkB4;
    s16 unkB6;
    u8 padB8[0xC6 - 0xB8];
    u8 unkC6;
    u8 unkC7;
    u16 unkC8;
    u8 padCA[0xFC - 0xCA];
    u8 unkFC;
    u8 unkFD;
};

struct AttachOwner {
    u8 pad0[4];
    struct AttachActor *unk4;
};

struct AttachCueDef {
    f32 pos[3][3];
    f32 val[3];
};

struct AttachCueDefB {
    f32 pos[7];
    f32 val;
    f32 pad20[4];
};

struct AttachCueEvent {
    s16 unk0;
    s16 unk2;
    f32 unk4;
    f32 unk8;
    f32 unkC;
    f32 unk10;
    u8 unk14;
    u8 pad15[0xB];
};

extern s32 D_main_bss_80137CE4;
extern char D_mission_overlay_800A7FB0[];
extern char D_mission_overlay_800A7FB8[];
extern char D_mission_overlay_800A7FC0[];
extern struct AttachCueDef D_mission_overlay_8010ABA0[];
extern struct AttachCueDefB D_mission_overlay_8010ABAC[];
/* D_mission_overlay_8010ABAC is D_mission_overlay_8010ABA0[0].pos[1]; the original indexed ABA0 */
#define ATTACH_CUE_DEFS_B ((struct AttachCueDef *)((u8 *)D_mission_overlay_8010ABAC - 0xC))

void lookupHmtTextureByName(void *, char *, s32, u8 *, s32, s32);
void setObjectSubstructF10IfReady(void *, f32, s32);
void resolveNpcAttachmentPos(void *, u8 *, f32, f32);
u8 tickProgressChannel(void *, u8 *, void *, f32 *);
u16 triggerCueWithSlotEffect(void *, s32, u8 *, f32 *, s32, f32, f32);
struct Unk3DAudioNode;
struct Unk3DVecCopy;
s32 play3DSoundEvent(struct Unk3DAudioNode *, struct Unk3DVecCopy *, struct Unk3DVecCopy *, f32, f32, s32, u16, u8, u8);
s16 getObjectNpcTypeId(void *);
s32 slotDispatcherIter(u16, s32, void *);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0E0790", D_mission_overlay_800A7F60);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0E0790", D_mission_overlay_800A7F68);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0E0790", D_mission_overlay_800A7F74);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0E0790", D_mission_overlay_800A7F80);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0E0790", D_mission_overlay_800A7F88);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0E0790", D_mission_overlay_800A7F94);

extern s32 D_mission_overlay_8010C0B0;
extern s32 D_mission_overlay_8010C0B4;
s32 setNpcHealth(void *, s32 *, struct CraftTemplate *);
void setObjectDetailLevel(void *, s32);
s32 playAttachmentMaterialSoundVariantA(struct AttachOwner *arg0, s32 arg1);
s32 playAttachmentMaterialSoundVariantB(struct AttachOwner *arg0, s32 arg1);
s32 playAttachmentCueWithSlotIter(struct AttachOwner *arg0);
s32 playAttachmentMaterialSoundSimple(struct AttachOwner *arg0);
void playDualTextureAttachmentCueMode0(s32 arg0, s32 arg1);
void playDualTextureAttachmentCueMode1(s32 arg0, s32 arg1);

void applyCraftAnimAndDetailParams(struct AttachOwner *arg0, struct AttachState *state) {
    struct AttachActor *actor = arg0->unk4;
    struct CraftTemplate *tmpl = actor->unk34;
    s32 i;
    s32 j;
    s32 kind;

    actor->unkB4 = 0;
    for (j = 0; j < 3; j++) {
        actor->unk8C[j] = 0;
        actor->unk98[j] = 0;
        state->unk10[j] = 1.0f;
        state->unk1C[j] = 0;
    }
    actor->unkB6 = 0;
    state->unkB3 = 0;
    state->unkC = actor->unk34->unk90;
    actor->unkC6 = 0;
    actor->unkB1 = 0;
    setNpcHealth(actor->unk38, &actor->unk34->unk6C, actor->unk34);
    setObjectDetailLevel(actor->unk38, actor->unk34->unkA4);
    kind = actor->unkB2;
    switch (kind) {
    case 0:
        i = D_main_bss_80137CE4;
        state->unk8 = ((f32 *)(i + (s32 *)actor->unk34))[0xD8 / 4];
        initActorMotionParams((struct UnkActorMotion *)actor->unk38, (i + (f32 *)actor->unk34)[0xD0 / 4], (i + (f32 *)actor->unk34)[0xD4 / 4],
                              (i + (f32 *)actor->unk34)[0xDC / 4], ((f32 *)(i + (s32 *)actor->unk34))[0xE0 / 4]);
        initObjectAnimSubstruct((u8 *)actor->unk38, tmpl->unkE4, tmpl->unkE8, tmpl->unkEC, tmpl->unkF0,
                                playAttachmentMaterialSoundVariantA, 0, D_mission_overlay_8010ABA0[actor->unkB2].val[0],
                                15.0f, 0);
        initObjectAnimSubstruct((u8 *)actor->unk38, tmpl->unkE4, tmpl->unkE8, tmpl->unkEC, tmpl->unkF0,
                                playAttachmentMaterialSoundVariantB, 1, D_mission_overlay_8010ABA0[actor->unkB2].val[1],
                                15.0f, 0);
        initAnimSubstructFromParams((struct UnkAnimSubFull *)state->unkB4, tmpl->unk108, tmpl->unk10C, tmpl->unk110, tmpl->unk114,
                                    playAttachmentCueWithSlotIter, D_mission_overlay_8010ABA0[actor->unkB2].val[2],
                                    50.0f, 0);
        actor->unkFC = 3;
        actor->unkFD = 0;
        D_mission_overlay_8010C0B4 = 0;
        break;
    case 1:
        i = D_main_bss_80137CE4;
        state->unk8 = ((f32 *)(i + (s32 *)actor->unk34))[0xD8 / 4];
        initActorMotionParams((struct UnkActorMotion *)actor->unk38, (i + (f32 *)actor->unk34)[0xD0 / 4], (i + (f32 *)actor->unk34)[0xD4 / 4],
                              (i + (f32 *)actor->unk34)[0xDC / 4], ((f32 *)(i + (s32 *)actor->unk34))[0xE0 / 4]);
        initObjectAnimSubstruct((u8 *)actor->unk38, tmpl->unkE4, tmpl->unkE8, tmpl->unkEC, tmpl->unkF0,
                                playDualTextureAttachmentCueMode0, 0, D_mission_overlay_8010ABA0[actor->unkB2].val[0],
                                15.0f, 0);
        initObjectAnimSubstruct((u8 *)actor->unk38, tmpl->unkE4, tmpl->unkE8, tmpl->unkEC, tmpl->unkF0,
                                playDualTextureAttachmentCueMode1, kind, D_mission_overlay_8010ABA0[actor->unkB2].val[1],
                                15.0f, 0);
        initAnimSubstructFromParams((struct UnkAnimSubFull *)state->unkB4, tmpl->unk108, tmpl->unk10C, tmpl->unk110, tmpl->unk114,
                                    playAttachmentMaterialSoundSimple, D_mission_overlay_8010ABA0[actor->unkB2].val[2],
                                    50.0f, 0);
        break;
    case 3:
        actor->unkFC = kind;
        actor->unkFD = 0;
        D_mission_overlay_8010C0B0 = 0;
        break;
    }
}

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0E0790", D_mission_overlay_800A7FB0);

s32 playAttachmentMaterialSoundVariantA(struct AttachOwner *arg0, s32 arg1) {
    struct AttachActor *actor = arg0->unk4;
    struct AttachState *state = actor->unk38->unk1A8;
    u8 buf[0x30];
    f32 progress;
    f32 weight;

    lookupHmtTextureByName(actor->unk30, D_mission_overlay_800A7FB0, arg1, buf, 0, 0);
    if (arg1 != 3) {
        setObjectSubstructF10IfReady(actor->unk38, 0.033333335f, 0);
        if (arg1 == 0) {
            state->unk10[0] = 0;
        }
    }
    weight = (D_main_bss_80137CE4 + (f32 *)actor->unk34)[0xF4 / 4];
    if (weight != 0.0f) {
        resolveNpcAttachmentPos(actor->unk38, buf, D_mission_overlay_8010ABA0[actor->unkB2].val[0], weight);
    }
    if (tickProgressChannel(actor->unk38, buf, 0, &progress) == 1) {
        triggerCueWithSlotEffect(actor->unk38, 2, buf, D_mission_overlay_8010ABA0[actor->unkB2].pos[0], 0,
                                 D_mission_overlay_8010ABA0[actor->unkB2].val[0], progress);
        play3DSoundEvent(0, (struct Unk3DVecCopy *)actor, (struct Unk3DVecCopy *)actor->unk24, 15.0f, 0.31f, 0, 0x1D, 0x6E, 0x28);
    }
    return 0;
}

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0E0790", D_mission_overlay_800A7FB8);

s32 playAttachmentMaterialSoundVariantB(struct AttachOwner *arg0, s32 arg1) {
    struct AttachActor *actor = arg0->unk4;
    struct AttachState *state = actor->unk38->unk1A8;
    u8 buf[0x30];
    f32 progress;
    f32 weight;

    lookupHmtTextureByName(actor->unk30, D_mission_overlay_800A7FB8, arg1, buf, 0, 0);
    if (arg1 == 0) {
        setObjectSubstructF10IfReady(actor->unk38, 0.033333335f, 1);
        state->unk10[1] = 0;
    }
    weight = (D_main_bss_80137CE4 + (f32 *)actor->unk34)[0xF4 / 4];
    if (weight != 0.0f) {
        resolveNpcAttachmentPos(actor->unk38, buf, D_mission_overlay_8010ABA0[actor->unkB2].val[1], weight);
    }
    if (tickProgressChannel(actor->unk38, buf, (void *)1, &progress) == 1) {
        triggerCueWithSlotEffect(actor->unk38, 2, buf, ATTACH_CUE_DEFS_B[actor->unkB2].pos[1], 0,
                                 ATTACH_CUE_DEFS_B[actor->unkB2].val[1], progress);
        play3DSoundEvent(0, (struct Unk3DVecCopy *)actor, (struct Unk3DVecCopy *)actor->unk24, 15.0f, 0.3f, 0, 0xD, 0x6E, 0x28);
    }
    return 0;
}

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0E0790", D_mission_overlay_800A7FC0);

s32 playAttachmentCueWithSlotIter(struct AttachOwner *arg0) {
    struct AttachActor *actor = arg0->unk4;
    struct AttachState *state = actor->unk38->unk1A8;
    u8 buf[0x30];
    struct AttachCueEvent event;
    f32 progress;
    s32 hit;
    u16 slot;

    lookupHmtTextureByName(actor->unk30, D_mission_overlay_800A7FC0, actor->unkB6, buf, 0, 0);
    actor->unkB6 = (actor->unkB6 + 1) % 5;
    hit = tickProgressChannel(actor->unk38, buf, state->unkB4, &progress);
    if (hit == 1) {
        event.unk0 = 0;
        event.unk2 = getObjectNpcTypeId(actor->unk38);
        event.unk4 = 0.033333335f;
        event.unk8 = 5.0f;
        event.unkC = 6.0f;
        event.unk10 = 10.0f;
        event.unk14 = hit;
        slot = triggerCueWithSlotEffect(actor->unk38, 0xB, buf, NULL, 0, D_mission_overlay_8010ABA0[actor->unkB2].val[2],
                                        progress);
        if (slot != 0xFFFF) {
            slotDispatcherIter(slot, 0xA, &event);
        }
        play3DSoundEvent(0, (struct Unk3DVecCopy *)actor, (struct Unk3DVecCopy *)actor->unk24, 15.0f, 0.3f, 0, 0x30, 0x6E, 0x28);
    }
    return 0;
}

s32 playDualTextureAttachmentCue(struct AttachOwner *arg0, s32 arg1, s32 mode) {
    struct AttachActor *actor = arg0->unk4;
    struct AttachState *state = actor->unk38->unk1A8;
    u8 buf0[0x30];
    u8 buf1[0x30];
    u8 extra[0x30];
    AttVec3 saved;
    f32 progress0;
    f32 progress1;
    f32 weight;
    u8 ok;

    lookupHmtTextureByName(actor->unk30, (mode == 0) ? D_mission_overlay_800A7FB0 : D_mission_overlay_800A7FB8, 0, buf0,
                           (s32)extra, 0);
    lookupHmtTextureByName(actor->unk30, (mode == 0) ? D_mission_overlay_800A7FB0 : D_mission_overlay_800A7FB8, 1, buf1,
                           (s32)extra, 1);
    weight = (D_main_bss_80137CE4 + (f32 *)actor->unk34)[0xF4 / 4];
    if (weight != 0.0f) {
        resolveNpcAttachmentPos(actor->unk38, buf0, D_mission_overlay_8010ABA0[actor->unkB2].val[mode], weight);
        resolveNpcAttachmentPos(actor->unk38, buf1, D_mission_overlay_8010ABA0[actor->unkB2].val[mode], weight);
    }
    if (mode == 0) {
        ok = tickProgressChannel(actor->unk38, buf0, 0, &progress0) == 1 &&
             tickProgressChannel(actor->unk38, buf1, 0, &progress1) == 1;
    } else {
        saved = actor->unkC;
        actor->unkC.x = -actor->unkC.x;
        actor->unkC.y = -actor->unkC.y;
        actor->unkC.z = -actor->unkC.z;
        ok = tickProgressChannel(actor->unk38, buf0, (void *)1, &progress0) == 1 &&
             tickProgressChannel(actor->unk38, buf1, (void *)1, &progress1) == 1;
        actor->unkC = saved;
    }
    if (ok == 1) {
        state->unk10[mode] = 0;
        triggerCueWithSlotEffect(actor->unk38, 2, buf0, D_mission_overlay_8010ABA0[actor->unkB2].pos[mode], 0,
                                 D_mission_overlay_8010ABA0[actor->unkB2].val[mode], progress0);
        triggerCueWithSlotEffect(actor->unk38, 2, buf1, D_mission_overlay_8010ABA0[actor->unkB2].pos[mode], 0,
                                 D_mission_overlay_8010ABA0[actor->unkB2].val[mode], progress1);
        play3DSoundEvent(0, (struct Unk3DVecCopy *)actor, (struct Unk3DVecCopy *)actor->unk24, 15.0f, 0.3f, 0, 0xD, 0x6E, 0x28);
    }
    return 0;
}

s32 playAttachmentMaterialSoundSimple(struct AttachOwner *arg0) {
    struct AttachActor *actor = arg0->unk4;
    struct AttachState *state = actor->unk38->unk1A8;
    u8 buf[0x30];
    AttVec3 saved;
    f32 progress;
    f32 weight;
    u8 hit;

    saved = actor->unkC;
    actor->unkC.x = -actor->unkC.x;
    actor->unkC.y = -actor->unkC.y;
    actor->unkC.z = -actor->unkC.z;
    lookupHmtTextureByName(actor->unk30, D_mission_overlay_800A7FC0, actor->unkB6, buf, 0, 0);
    weight = (D_main_bss_80137CE4 + (f32 *)actor->unk34)[0xF4 / 4];
    if (weight != 0.0f) {
        resolveNpcAttachmentPos(actor->unk38, buf, D_mission_overlay_8010ABA0[actor->unkB2].val[2], weight);
    }
    hit = tickProgressChannel(actor->unk38, buf, state->unkB4, &progress);
    actor->unkC = saved;
    actor->unkB6 ^= 1;
    if (hit == 1) {
        triggerCueWithSlotEffect(actor->unk38, 0xB, buf, NULL, 0, D_mission_overlay_8010ABA0[actor->unkB2].val[2],
                                 progress);
        play3DSoundEvent(0, (struct Unk3DVecCopy *)actor, (struct Unk3DVecCopy *)actor->unk24, 15.0f, 0.3f, 0, 0x30, 0x6E, 0x28);
    }
    return 0;
}

typedef struct {
    f32 m[4][3];
} AttMat;

extern s32 gObjectiveCounts[0x80];
extern u8 gObjectiveBooleans[0x80];
u8 isPendingChildNpcActive(void *);
void buildRotationMatrixSlot0(AttMat *, f32);
void composeRotationMatrixSlot1(f32 (*)[3], f32);
void transformVec3ByMat34(AttMat *, f32 *, f32 *);
s32 evaluateTargetTrackingVisibility(void *, s32, s32);
s32 validateActorTargetLOS(void *);
void tickObjectAnimSubstruct(void *, void *, f32, f32);
void setPoolEntryPhaseAndMarkActive(u16, f32, s32);
void setPoolEntryPhase(u16, f32);

void transformCraftAnchorsAndApplySubFx(struct AttachActor *actor, f32 dt) {
    struct AttachState *state;
    s32 i;
    s32 kind;
    s32 c7;
    u8 vis;
    AttMat saved;
    AttMat mtx;
    AttVec3 savedFwd;
    struct CraftTemplate *tmpl;

    kind = actor->unkB2;
    if (kind < 5) {
        if (kind >= 2) {
            return;
        }
    }
    {
        state = actor->unk38->unk1A8;
        for (i = 0; (actor->unkB2 == 0) ? i < 2 : i < 3; i++) {

            if (isPendingChildNpcActive(actor->unk38) != 1) {
                continue;
            }
            vis = 0;
            saved = *(AttMat *)actor;
            buildRotationMatrixSlot0(&mtx, actor->unk98[i]);
            composeRotationMatrixSlot1((f32 (*)[3])&mtx, actor->unk8C[i]);
            transformVec3ByMat34(&mtx, saved.m[1], &actor->unkC.x);
            transformVec3ByMat34(&mtx, saved.m[2], ((AttMat *)actor)->m[2]);
            switch (actor->unkB2) {
            case 0:
                if (i == 0) {
                    vis = validateActorTargetLOS(actor->unk38);
                } else if (i == 1) {
                    vis = evaluateTargetTrackingVisibility(actor->unk38,
                                                           (D_main_bss_80137CE4 + (s32 *)actor->unk34)[0x104 / 4],
                                                           (D_main_bss_80137CE4 + (s32 *)actor->unk34)[0x100 / 4]);
                }
                break;
            case 1:
                if (i == 0) {
                    vis = validateActorTargetLOS(actor->unk38);
                } else {
                    savedFwd = actor->unkC;
                    actor->unkC.x = -actor->unkC.x;
                    actor->unkC.y = -actor->unkC.y;
                    actor->unkC.z = -actor->unkC.z;
                    vis = evaluateTargetTrackingVisibility(actor->unk38,
                                                           (D_main_bss_80137CE4 + (s32 *)actor->unk34)[0x104 / 4],
                                                           (D_main_bss_80137CE4 + (s32 *)actor->unk34)[0x100 / 4]);
                    actor->unkC = savedFwd;
                }
                break;
            default:
                continue;
            }
            if (vis == 1) {
                switch (i) {
                case 0:
                    applyToObjectSubstructByFlag((u8 *)actor->unk38, dt, 0, 0);
                    break;
                case 1:
                    applyToObjectSubstructByFlag((u8 *)actor->unk38, dt, 0, 1);
                    break;
                case 2:
                    tickObjectAnimSubstruct(actor->unk38, state->unkB4, dt, 0.0f);
                    break;
                }
            }
            *(AttMat *)actor = saved;
        }
        if (actor->unkB2 == 0) {
            tmpl = actor->unk34;
            if (tmpl->unk128 != 0 && gObjectiveBooleans[tmpl->unk128 - 1] == 0) {
                return;
            }
            if (tmpl->unk12C != 0 && gObjectiveCounts[tmpl->unk12C - 1] < tmpl->unk130) {
                return;
            }
            if (state->unkB3 == 0) {
                state->unkB3 = 1;
                initActorMotionParams((struct UnkActorMotion *)actor->unk38, 180.0f, (D_main_bss_80137CE4 + (f32 *)actor->unk34)[0xD4 / 4],
                                      (D_main_bss_80137CE4 + (f32 *)actor->unk34)[0xDC / 4],
                                      (D_main_bss_80137CE4 + (f32 *)actor->unk34)[0xE0 / 4]);
                setPoolEntryPhaseAndMarkActive(actor->unkC8, 5000.0f, 0);
                actor->unkC7 = 0;
            }
            c7 = actor->unkC7;
            if (c7 == 3) {
                setPoolEntryPhase(actor->unkC8, 0.0f);
                actor->unkC7++;
            } else if (c7 != 4) {
                actor->unkC7 = c7 + 1;
            }
            tickObjectAnimSubstruct(actor->unk38, state->unkB4, dt, 0.0f);
        }
    }
}

struct DebrisDef {
    u8 pad0[0x24];
    AttVec3 unk24[3];
    f32 unk48[3];
    f32 unk54[3];
    f32 unk60[3];
    f32 unk6C[3];
    f32 unk78[3];
    f32 unk84[3];
};

extern struct DebrisDef D_mission_overlay_8010AC90[];
extern AttVec3 D_mission_overlay_8010AB08;
void mat34CrossRowsAndCopyPos(void *, struct AttachActor *, f32);
void mat3x3InverseInto(AttMat *, AttMat *);
u8 computeActorAnchorDeltaAfterLOS(void *);
f32 *getObjectMeshTransformOrLocal(void *, u8 *);
void vec3NormalizeInto(f32 *, f32 *);
f32 normalize_vector(f32 *);
void buildRotationMatrixSlot1(AttMat *, f32);
void play3DSoundEventVariant(u8 *, struct AttachActor *, f32 *, f32, f32, s32, s32, s32, s32, s32);
void factor5RemoveListNode(u8 *);
f32 vec3Dot(f32 *, f32 *);
f32 vec3Length(f32 *);
void vec3Cross(f32 *, f32 *, f32 *);
f32 constMinusSinfApprox(f32);
void quatFromAxisAngle(f32 *, f32 *, f32);
void rotateVec3ByQuat(f32 *, f32 *, f32 *);

static inline f32 craftSignedYaw(AttVec3 *v) {
    AttVec3 cross;
    AttVec3 ref;
    AttVec3 cur;
    f32 angle;

    angle = constMinusSinfApprox(vec3Dot(&D_mission_overlay_8010AB08.x, &v->x) /
                                 (vec3Length(&D_mission_overlay_8010AB08.x) * vec3Length(&v->x))) *
            57.29578f;
    ref = D_mission_overlay_8010AB08;
    ref.y = 0.0f;
    cur = *v;
    cur.y = 0.0f;
    vec3Cross(&cross.x, &ref.x, &cur.x);
    if (0.0f <= cross.y) {
        return angle;
    }
    return -angle;
}

static inline f32 craftSignedPitch(AttVec3 *v) {
    f32 angle;

    angle = constMinusSinfApprox(vec3Dot(&D_mission_overlay_8010AB08.x, &v->x) /
                                 (vec3Length(&D_mission_overlay_8010AB08.x) * vec3Length(&v->x))) *
            57.29578f;
    if (v->y <= 0.0f) {
        return angle;
    }
    return -angle;
}

void tickCraftSplineOrientation(struct AttachActor *actor, f32 dt) {
    AttMat m;
    AttMat inv;
    AttVec3 dir;
    AttVec3 local;
    u8 meshBuf[0x30];
    AttVec3 axis;
    f32 quat[4];
    AttMat m2;
    AttVec3 flat;
    f32 quat2[4];
    struct AttachState *state;
    u8 hit;
    u8 big;
    s32 i;
    f32 angle;
    f32 result;
    f32 limit;

    state = actor->unk38->unk1A8;
    for (i = 0; (actor->unkB2 == 0) ? i < 2 : i < 3; i++) {
        mat34CrossRowsAndCopyPos(&m, actor, 1.0f);
        mat3x3InverseInto(&inv, &m);
        hit = isPendingChildNpcActive(actor->unk38);
        if (hit == 1 && computeActorAnchorDeltaAfterLOS(actor->unk38) == 1) {
            transformVec3ByMat34(&inv, getObjectMeshTransformOrLocal(actor->unk38, meshBuf), &local.x);
            local.x = 0.0f;
            local.y += D_mission_overlay_8010AC90[actor->unkB2].unk24[i].y * actor->unk88;
            local.z += D_mission_overlay_8010AC90[actor->unkB2].unk24[i].z * actor->unk88;
            vec3NormalizeInto(&dir.x, &local.x);
            buildRotationMatrixSlot0(&m, actor->unk98[i]);
            composeRotationMatrixSlot1((f32 (*)[3])&m, actor->unk8C[i]);
            transformVec3ByMat34(&m, &D_mission_overlay_8010AB08.x, &local.x);
            angle = constMinusSinfApprox(vec3Dot(&local.x, &dir.x)) * 57.29578f;
            if (angle > 0.001f) {
                big = 0;
                if (angle > 10.0f) {
                    big = 1;
                }
                limit = state->unk8 * (dt * 30.0f);
                if (limit < angle) {
                    angle = limit;
                }
                vec3Cross(&axis.x, &local.x, &dir.x);
                normalize_vector(&axis.x);
                quatFromAxisAngle(quat, &axis.x, angle);
                rotateVec3ByQuat(quat, &local.x, &dir.x);
                actor->unk8C[i] = 0.0f;
                result = craftSignedPitch(&dir);
                actor->unk98[i] = result;
                if (D_mission_overlay_8010AC90[actor->unkB2].unk6C[i] < result) {
                    actor->unk98[i] = D_mission_overlay_8010AC90[actor->unkB2].unk6C[i];
                    big = 0;
                } else if (result < D_mission_overlay_8010AC90[actor->unkB2].unk78[i]) {
                    actor->unk98[i] = D_mission_overlay_8010AC90[actor->unkB2].unk78[i];
                    big = 0;
                }
                if (big) {
                    struct AttachState *st = actor->unk38->unk1A8;
                    if (st->unkB0 == 0) {
                        st->unkB0 = 1;
                        play3DSoundEventVariant(st->unk28, actor, actor->unk24, 8.0f, 0.1f, 7, 0x27, 1, 0x6E, 0x28);
                    }
                }
            } else {
                struct AttachState *st = actor->unk38->unk1A8;
                if (st->unkB0 == 1) {
                    st->unkB0 = 0;
                    factor5RemoveListNode(st->unk28);
                }
            }
        } else {
            buildRotationMatrixSlot0(&m2, actor->unk98[i]);
            composeRotationMatrixSlot1((f32 (*)[3])&m2, actor->unk8C[i]);
            transformVec3ByMat34(&m2, &D_mission_overlay_8010AB08.x, quat);
            angle = constMinusSinfApprox(vec3Dot(&D_mission_overlay_8010AB08.x, quat)) * 57.29578f;
            if (angle > 0.001f) {
                if (angle > 10.0f) {
                    struct AttachState *st = actor->unk38->unk1A8;
                    if (st->unkB0 == 0) {
                        st->unkB0 = 1;
                        play3DSoundEventVariant(st->unk28, actor, actor->unk24, 8.0f, 0.1f, 7, 0x27, 1, 0x6E, 0x28);
                    }
                }
                limit = state->unk8 * (dt * 30.0f);
                if (limit < angle) {
                    angle = limit;
                }
                vec3Cross(&flat.x, quat, &D_mission_overlay_8010AB08.x);
                normalize_vector(&flat.x);
                quatFromAxisAngle(quat2, &flat.x, angle);
                rotateVec3ByQuat(quat2, quat, &axis.x);
                flat.y = 0.0f;
                flat.x = axis.x;
                flat.z = axis.z;
                angle = craftSignedYaw(&flat);
                buildRotationMatrixSlot1(&m2, -angle);
                transformVec3ByMat34(&m2, &axis.x, &flat.x);
                flat.x = 0.0f;
                actor->unk8C[i] = angle;
                actor->unk98[i] = craftSignedPitch(&flat);
            } else {
                struct AttachState *st = actor->unk38->unk1A8;
                if (st->unkB0 == 1) {
                    st->unkB0 = 0;
                    factor5RemoveListNode(st->unk28);
                }
            }
        }
    }
}

void tickCraftSplineOrientationDual(struct AttachActor *actor, f32 dt) {
    AttMat m;
    AttMat inv;
    AttVec3 dir;
    AttVec3 local;
    u8 meshBuf[0x30];
    struct AttachState *state;
    s32 kind;
    s32 i;
    s16 ok;
    u8 big;
    f32 angle;
    f32 result;
    f32 limit;

    kind = actor->unkB2;
    state = actor->unk38->unk1A8;
    if (kind < 5) {
        if (kind >= 2) {
            return;
        }
    }
    if (kind == 0) {
        tickCraftSplineOrientation(actor, dt);
        return;
    }
    for (i = 0; i < 3; i++) {
        mat34CrossRowsAndCopyPos(&m, actor, 1.0f);
        mat3x3InverseInto(&inv, &m);
        if (actor->unkB2 != 1) {
            return;
        }
        switch (i) {
        case 0:
            ok = isPendingChildNpcActive(actor->unk38) == 1 && computeActorAnchorDeltaAfterLOS(actor->unk38) == 1;
            break;
        case 1:
        case 2:
            ok = 0;
            dir = actor->unkC;
            actor->unkC.x = -actor->unkC.x;
            actor->unkC.y = -actor->unkC.y;
            actor->unkC.z = -actor->unkC.z;
            if (isPendingChildNpcActive(actor->unk38) == 1) {
                ok = (u8)evaluateTargetTrackingVisibility(actor->unk38,
                                                          (D_main_bss_80137CE4 + (s32 *)actor->unk34)[0xFC / 4],
                                                          (D_main_bss_80137CE4 + (s32 *)actor->unk34)[0xF8 / 4]) == 1;
            }
            actor->unkC = dir;
            break;
        default:
            continue;
        }
        if (ok == 1) {
            AttVec3 axis;
            f32 quat[4];

            transformVec3ByMat34(&inv, getObjectMeshTransformOrLocal(actor->unk38, meshBuf), &local.x);
            local.x += D_mission_overlay_8010AC90[actor->unkB2].unk24[i].x * actor->unk88;
            local.y += D_mission_overlay_8010AC90[actor->unkB2].unk24[i].y * actor->unk88;
            local.z += D_mission_overlay_8010AC90[actor->unkB2].unk24[i].z * actor->unk88;
            vec3NormalizeInto(&dir.x, &local.x);
            buildRotationMatrixSlot0(&m, actor->unk98[i] + D_mission_overlay_8010AC90[actor->unkB2].unk48[i]);
            composeRotationMatrixSlot1((f32 (*)[3])&m, actor->unk8C[i]);
            transformVec3ByMat34(&m, &D_mission_overlay_8010AB08.x, &local.x);
            angle = constMinusSinfApprox(vec3Dot(&local.x, &dir.x)) * 57.29578f;
            if (angle > 0.001f) {
                big = 0;
                if (angle > 10.0f) {
                    big = 1;
                }
                limit = state->unk8 * (dt * 30.0f);
                if (limit < angle) {
                    angle = limit;
                }
                vec3Cross(&axis.x, &local.x, &dir.x);
                normalize_vector(&axis.x);
                quatFromAxisAngle(quat, &axis.x, angle);
                rotateVec3ByQuat(quat, &local.x, &dir.x);
                axis.y = 0.0f;
                axis.x = dir.x;
                axis.z = dir.z;
                angle = craftSignedYaw(&axis);
                buildRotationMatrixSlot1(&m, -angle + D_mission_overlay_8010AC90[actor->unkB2].unk48[i]);
                transformVec3ByMat34(&m, &dir.x, &axis.x);
                axis.x = 0.0f;
                actor->unk8C[i] = angle + D_mission_overlay_8010AC90[actor->unkB2].unk48[i];
                result = craftSignedPitch(&axis);
                actor->unk98[i] = result + D_mission_overlay_8010AC90[actor->unkB2].unk48[i];
                if (D_mission_overlay_8010AC90[actor->unkB2].unk48[i] == 0.0f) {
                    if (actor->unk8C[i] > D_mission_overlay_8010AC90[actor->unkB2].unk54[i]) {
                        actor->unk8C[i] = D_mission_overlay_8010AC90[actor->unkB2].unk54[i];
                        big = 0;
                    } else if (actor->unk8C[i] < D_mission_overlay_8010AC90[actor->unkB2].unk60[i]) {
                        actor->unk8C[i] = D_mission_overlay_8010AC90[actor->unkB2].unk60[i];
                        big = 0;
                    }
                    if (D_mission_overlay_8010AC90[actor->unkB2].unk6C[i] < actor->unk98[i]) {
                        actor->unk98[i] = D_mission_overlay_8010AC90[actor->unkB2].unk6C[i];
                        big = 0;
                    } else if (actor->unk98[i] < D_mission_overlay_8010AC90[actor->unkB2].unk78[i]) {
                        actor->unk98[i] = D_mission_overlay_8010AC90[actor->unkB2].unk78[i];
                        big = 0;
                    }
                } else {
                    if (actor->unk8C[i] > 180.0f) {
                        if (D_mission_overlay_8010AC90[actor->unkB2].unk54[i] < 360.0f - actor->unk8C[i]) {
                            actor->unk8C[i] = 360.0f - D_mission_overlay_8010AC90[actor->unkB2].unk54[i];
                            big = 0;
                        }
                    } else if (D_mission_overlay_8010AC90[actor->unkB2].unk54[i] < actor->unk8C[i]) {
                        actor->unk8C[i] = D_mission_overlay_8010AC90[actor->unkB2].unk54[i];
                        big = 0;
                    }
                    if (actor->unk98[i] > 180.0f) {
                        if (D_mission_overlay_8010AC90[actor->unkB2].unk6C[i] < 360.0f - actor->unk98[i]) {
                            actor->unk98[i] = 360.0f - D_mission_overlay_8010AC90[actor->unkB2].unk6C[i];
                            big = 0;
                        }
                    } else if (-actor->unk98[i] < D_mission_overlay_8010AC90[actor->unkB2].unk78[i]) {
                        actor->unk98[i] = -D_mission_overlay_8010AC90[actor->unkB2].unk78[i];
                        big = 0;
                    }
                }
                if (big) {
                    struct AttachState *st = actor->unk38->unk1A8;
                    if (st->unkB0 == 0) {
                        st->unkB0 = 1;
                        play3DSoundEventVariant(st->unk28, actor, actor->unk24, 8.0f, 0.1f, 7, 0x27, 1, 0x6E, 0x28);
                    }
                }
            } else {
                struct AttachState *st = actor->unk38->unk1A8;
                if (st->unkB0 == 1) {
                    st->unkB0 = 0;
                    factor5RemoveListNode(st->unk28);
                }
            }
        } else {
            AttMat m2;
            AttVec3 rotated;
            AttVec3 tvec;
            AttVec3 flat;
            f32 quat2[4];

            buildRotationMatrixSlot0(&m2, actor->unk98[i]);
            composeRotationMatrixSlot1((f32 (*)[3])&m2, actor->unk8C[i]);
            transformVec3ByMat34(&m2, &D_mission_overlay_8010AB08.x, &tvec.x);
            angle = constMinusSinfApprox(vec3Dot(&D_mission_overlay_8010AB08.x, &tvec.x)) * 57.29578f;
            if (angle > 0.001f) {
                if (angle > 10.0f) {
                    struct AttachState *st = actor->unk38->unk1A8;
                    if (st->unkB0 == 0) {
                        st->unkB0 = 1;
                        play3DSoundEventVariant(st->unk28, actor, actor->unk24, 8.0f, 0.1f, 7, 0x27, 1, 0x6E, 0x28);
                    }
                }
                limit = state->unk8 * (dt * 30.0f);
                if (limit < angle) {
                    angle = limit;
                }
                vec3Cross(&flat.x, &tvec.x, &D_mission_overlay_8010AB08.x);
                normalize_vector(&flat.x);
                quatFromAxisAngle(quat2, &flat.x, angle);
                rotateVec3ByQuat(quat2, &tvec.x, &rotated.x);
                flat.y = 0.0f;
                flat.x = rotated.x;
                flat.z = rotated.z;
                angle = craftSignedYaw(&flat);
                buildRotationMatrixSlot1(&m2, -angle);
                transformVec3ByMat34(&m2, &rotated.x, &flat.x);
                flat.x = 0.0f;
                actor->unk8C[i] = angle;
                actor->unk98[i] = craftSignedPitch(&flat);
            } else {
                struct AttachState *st = actor->unk38->unk1A8;
                if (st->unkB0 == 1) {
                    st->unkB0 = 0;
                    factor5RemoveListNode(st->unk28);
                }
            }
        }
    }
}

typedef struct {
    s32 count;
    s32 offset;
} TrainRelList;

typedef struct {
    u16 unk0;
    u16 idx;
} TrainLink;

typedef struct {
    u16 type;
    u8 pad2[4];
    u16 unk6;
    u8 pad8[0xC8 - 0x8];
    TrainRelList lC8;
    u8 padD0[0xD4 - 0xD0];
    TrainRelList lD4;
    u8 padDC[0x11C - 0xDC];
    TrainRelList l11C;
    u8 pad124[0x134 - 0x124];
    TrainRelList l134;
} TrainDatEntry;

typedef struct {
    u8 pad0[0x34];
    TrainDatEntry *unk34;
    u8 pad38[0xB2 - 0x38];
    u8 unkB2;
    u8 padB3[0xCA - 0xB3];
    u16 unkCA[16];
    u8 unkEA[16];
    s16 unkFA;
    s8 unkFC;
    u8 unkFD;
} TrainCar;

extern struct {
    s32 count;
    TrainDatEntry **ptrs;
} *D_main_bss_801375D8;

#define TRAIN_REL(e, l) ((TrainLink *)((u8 *)(e) + ((e)->l.offset + (s32)&((TrainDatEntry *)0)->l)))

void tickTrainCarStateMachine(TrainCar *car) {
    TrainDatEntry *e;
    TrainLink *link;
    s32 i;
    s32 more;

    if (car->unkFD != 0) {
        return;
    }
    if (--car->unkFC > 0) {
        return;
    }
    car->unkFD = 1;
    if (car->unkB2 == 0) {
        e = car->unk34;
        if (e->l134.count == 0) {
            car->unkFA = 0;
            return;
        }
        link = TRAIN_REL(e, l134);
    } else {
        e = car->unk34;
        if (e->lD4.count == 0) {
            car->unkFA = 0;
            return;
        }
        link = TRAIN_REL(e, lD4);
    }
    i = 0;
    more = 1;
    for (; i < 16; i++) {
        if (more == 0) {
            break;
        }
        e = D_main_bss_801375D8->ptrs[link->idx];
        car->unkCA[i] = e->unk6;
        car->unkEA[i] = 1;
        switch (e->type) {
        case 0x2F:
            more = e->l134.count;
            link = TRAIN_REL(e, l134);
            break;
        case 0x30:
            more = e->l11C.count;
            link = TRAIN_REL(e, l11C);
            break;
        case 0x34:
            more = e->lD4.count;
            link = TRAIN_REL(e, lD4);
            break;
        case 0x31:
        case 0x35:
            more = e->lC8.count;
            link = TRAIN_REL(e, lC8);
            break;
        }
    }
    car->unkFA = i;
}

struct DebrisBone {
    u8 pad0[0x4C];
    s32 flags;
    f32 pivot[3];
    f32 scale[3];
    u8 quat[0x10];
    f32 offset[3];
};

s32 getNpcCurrentHealth(void *);
void clearVec4QuadStruct(AttMat *);
void addVec3At0x24(AttMat *, f32, f32, f32);
void applyScaleToMat3x4(f32 (*)[3], f32, f32, f32);
void composeQuatToMat3x4(AttMat *, void *);
void composeRotationMatrixSlot0(f32 (*)[3], f32);

static inline void debrisBoneBegin(AttMat *m, struct DebrisBone *bone) {
    clearVec4QuadStruct(m);
    if (bone->flags & 1) {
        addVec3At0x24(m, -bone->pivot[0], -bone->pivot[1], -bone->pivot[2]);
    }
    if (bone->flags & 2) {
        applyScaleToMat3x4((f32 (*)[3])m, bone->scale[0], bone->scale[1], bone->scale[2]);
    }
    if (bone->flags & 4) {
        composeQuatToMat3x4(m, bone->quat);
    }
}

static inline void debrisBoneEnd(AttMat *m, struct DebrisBone *bone) {
    if ((bone->flags & 9) == 9) {
        addVec3At0x24(m, bone->offset[0] + bone->pivot[0], bone->offset[1] + bone->pivot[1],
                      bone->offset[2] + bone->pivot[2]);
    } else if ((bone->flags & 9) == 8) {
        addVec3At0x24(m, bone->offset[0], bone->offset[1], bone->offset[2]);
    } else if (bone->flags & 1) {
        addVec3At0x24(m, bone->pivot[0], bone->pivot[1], bone->pivot[2]);
    }
}

void buildDebrisTransformStack(struct AttachActor *actor) {
    struct AttachState *state = actor->unk38->unk1A8;
    AttMat *m;
    struct DebrisBone *bone;
    s32 i;

    if (getNpcCurrentHealth(actor->unk38) > 0) {
        for (i = 0; i < 3; i++) {
            if (actor->unk3C[i] != NULL) {
                m = (AttMat *)((u8 *)actor->unk3C[i] + 0x1C);
                bone = actor->unk60[i];
                debrisBoneBegin(m, bone);
                composeRotationMatrixSlot1((f32 (*)[3])m, actor->unk8C[i]);
                debrisBoneEnd(m, bone);
            }
            if (actor->unk48[i] != NULL) {
                m = (AttMat *)((u8 *)actor->unk48[i] + 0x1C);
                bone = actor->unk6C[i];
                debrisBoneBegin(m, bone);
                if (actor->unk54[i] == NULL) {
                    addVec3At0x24(m, 0.0f, 0.0f,
                                  -state->unk1C[i] * D_mission_overlay_8010AC90[actor->unkB2].unk84[i]);
                }
                composeRotationMatrixSlot0((f32 (*)[3])m, actor->unk98[i]);
                debrisBoneEnd(m, bone);
            }
            if (actor->unk54[i] != NULL) {
                m = (AttMat *)((u8 *)actor->unk54[i] + 0x1C);
                bone = actor->unk78[i];
                debrisBoneBegin(m, bone);
                addVec3At0x24(m, 0.0f, 0.0f, -state->unk1C[i] * D_mission_overlay_8010AC90[actor->unkB2].unk84[i]);
                debrisBoneEnd(m, bone);
            }
        }
    }
    mat34CrossRowsAndCopyPos((u8 *)actor->unk30 + 0x28, actor, actor->unk88);
}


struct SlerpFrame {
    f32 pos[3];
    AttVec3 fwd;
    AttVec3 up;
    f32 vel[3];
    u8 pad30[0xB8 - 0x30];
    f32 unkB8;
    f32 unkBC;
    u8 padC0[4];
    u8 unkC4;
};

extern u8 D_main_bss_80138058[];
f32 vec3Dot(f32 *, f32 *);
f32 vec3Length(f32 *);
void vec3Cross(f32 *, f32 *, f32 *);
f32 constMinusSinfApprox(f32);
void quatFromAxisAngle(f32 *, f32 *, f32);
void quatFromCardinalAxis(f32 *, u8, f32);
void quatMultiply(f32 *, f32 *, f32 *);
void rotateVec3ByQuat(f32 *, f32 *, f32 *);
void orthonormalizeFrame(void *);
f32 wrapAngleToCyclicRange(f32, f32, void *, s32);

static inline f32 fabsfAsm(f32 x) { f32 r; __asm__ volatile("abs.s %0,%1" : "=f"(r) : "f"(x)); return r; }

s32 slerpFrameTowardTargetAxis(struct SlerpFrame *frame, f32 dt) {
    AttVec3 target = { 0.0f, 1.0f, 0.0f };
    f32 axisQuat[4];
    AttVec3 axis;
    f32 cardQuat[4];
    f32 rot[4];
    f32 angle;

    angle = constMinusSinfApprox(vec3Dot(&target.x, &frame->fwd.x));
    angle *= 57.29578f;
    if (fabsfAsm(angle) > 1.0f) {
        vec3Cross(&axis.x, &frame->fwd.x, &target.x);
        if (vec3Length(&axis.x) > 0.00001f) {
            if (angle < 0.0f) {
                quatFromAxisAngle(axisQuat, &axis.x, (angle < -5.0f) ? -5.0f : angle);
            } else if (angle > 0.0f) {
                quatFromAxisAngle(axisQuat, &axis.x, (angle > 5.0f) ? 5.0f : angle);
            }
            quatFromCardinalAxis(cardQuat, frame->unkC4, frame->unkBC);
            frame->unkBC += dt * 10.0f;
            quatMultiply(cardQuat, axisQuat, rot);
            rotateVec3ByQuat(rot, &frame->fwd.x, &axis.x);
            frame->fwd = axis;
            rotateVec3ByQuat(rot, &frame->up.x, &axis.x);
            frame->up = axis;
            orthonormalizeFrame(frame);
        }
    }
    frame->unkB8 += dt * 0.6f;
    frame->vel[1] += frame->unkB8;
    frame->pos[0] += frame->vel[0] * dt;
    frame->pos[1] += frame->vel[1] * dt;
    frame->pos[2] += frame->vel[2] * dt;
    angle = wrapAngleToCyclicRange(frame->pos[0], frame->pos[2], D_main_bss_80138058, 0);
    if (angle <= frame->pos[1]) {
        frame->pos[1] = angle;
        return 1;
    }
    return 0;
}

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0E0790", D_mission_overlay_800A8084);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0E0790", D_mission_overlay_800A8090);

struct WalkerBurstTemplate {
    f32 unk00;
    f32 unk04[3];
    f32 unk10;
    f32 unk14;
    f32 unk18;
    u8 pad1C[0x38 - 0x1C];
    f32 unk38;
    s16 unk3C;
    s16 unk3E;
    f32 unk40;
    u8 pad44[0x48 - 0x44];
    f32 unk48;
    u8 pad4C[0x54 - 0x4C];
    f32 unk54;
    f32 unk58;
    u8 pad5C[0x64 - 0x5C];
    s32 unk64;
    s32 unk68;
    u8 unk6C;
    u8 unk6D;
    u8 pad6E[2];
    s16 unk70;
    s16 unk72;
    u8 pad74[4];
    s32 unk78;
    u16 unk7C;
    u8 pad7E[2];
};

extern s32 D_main_bss_80130C04;
extern s32 D_main_bss_80130C08;
void initNpcContextFromTransform(struct WalkerBurstTemplate *, struct AttachActor *, s32);
u16 spawnRandomBurstNpcVariantWrapper(struct WalkerBurstTemplate *);
void assignNpcTargetAndPosition(u16, u16, f32 *, f32);

void tickWalkerCraftWithLimbsAndDestruction(struct AttachActor *arg0) {
    struct WalkerBurstTemplate tmpl;
    f32 offset[3];
    u16 idx;
    f32 zero = 0.0f;

    initNpcContextFromTransform(&tmpl, arg0, 0);
    tmpl.unk6C = 2;
    tmpl.unk6D = 0x10;
    tmpl.unk70 = 0x80;
    tmpl.unk72 = 0x400;
    tmpl.unk64 = D_main_bss_80130C08 + 0x18;
    tmpl.unk14 = -3.0f;
    tmpl.unk3C = 0;
    tmpl.unk3E = 0;
    tmpl.unk68 = D_main_bss_80130C04;
    tmpl.unk58 = 1.0f;
    tmpl.unk7C |= 2;
    tmpl.unk18 = zero;
    tmpl.unk10 = zero;
    tmpl.unk40 = 4.0f;
    tmpl.unk38 = 0.1f;
    tmpl.unk54 = 0.8f;
    tmpl.unk48 = 1.0f;
    tmpl.unk78 |= 0x09000000;
    idx = spawnRandomBurstNpcVariantWrapper(&tmpl);
    offset[0] = zero;
    offset[2] = zero;
    offset[1] = -0.1f;
    assignNpcTargetAndPosition(idx, arg0->unk38->unk198, offset, 0.3f);
    idx = spawnRandomBurstNpcVariantWrapper(&tmpl);
    offset[0] = zero;
    offset[1] = -0.1f;
    offset[2] = -0.6f;
    assignNpcTargetAndPosition(idx, arg0->unk38->unk198, offset, 0.3f);
    idx = spawnRandomBurstNpcVariantWrapper(&tmpl);
    offset[0] = zero;
    offset[1] = -0.1f;
    offset[2] = 0.6f;
    assignNpcTargetAndPosition(idx, arg0->unk38->unk198, offset, 0.3f);
}

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0E0790", npcTrainCarUpdate);



void playDualTextureAttachmentCueMode0(s32 arg0, s32 arg1) {
    playDualTextureAttachmentCue((struct AttachOwner *)arg0, arg1, 0);
}

void playDualTextureAttachmentCueMode1(s32 arg0, s32 arg1) {
    playDualTextureAttachmentCue((struct AttachOwner *)arg0, arg1, 1);
}

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0E0790", fake_func_800E406C);
