#include "common.h"
#include "main/3F160.h"

#include "level_objectives.h"
#include "mission_overlay/0F3E90.h"

struct UnkType1Vec3 {
    s32 v[3];
};

struct UnkType1Sub {
    struct UnkType1Vec3 unk00;
    f32 unk0C;
    f32 unk10;
    f32 unk14;
    s32 unk18;
    f32 unk1C;
    f32 unk20;
    f32 unk24;
    f32 unk28;
    f32 unk2C;
    s32 unk30;
    u8 unk34;
    u8 unk35;
    u8 pad36[2];
    f32 unk38;
    u8 pad3C[0xC];
    f32 unk48;
    u8 pad4C[0x14];
    f32 unk60;
    u8 pad64[0x18];
    f32 unk7C;
    u8 pad80[0x4C];
    f32 unkCC;
};

struct UnkType1Actor {
    u8 pad000[8];
    struct UnkType1Sub sub;
    u8 pad0D8[0x24];
    s32 unkFC;
    f32 unk100;
    u8 unk104;
    u8 unk105;
    u8 unk106;
    s32 unk108;
    f32 unk10C;
    u16 unk110;
    u8 unk112;
    u8 pad113[0x85];
    u16 unk198;
};

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0F3E90", resolveScriptedNameTokenList);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0F3E90", computeRandomizedOrientationFrame);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0F3E90", updateNpcEffectIntensity);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0F3E90", D_mission_overlay_800A8BB8);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0F3E90", executeActorType1Effect);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0F3E90", executeActorType2Effect);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0F3E90", executeActorType3Effect);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0F3E90", initActorAsType4);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0F3E90", buildSineWaveEffectGeometryA);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0F3E90", buildSineWaveEffectGeometryB);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0F3E90", renderNpcAnchoredProceduralEffect);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0F3E90", spawnAndUpdateEffectActors);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0F3E90", executeActorType4Effect);

void clearObjectField112(struct UnkType1Actor *arg0) {
    arg0->unk112 = 0;
}

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0F3E90", initActorAsType1);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0F3E90", initActorAsType1WithAnchor);

s32 setType1ActorVelocity(struct UnkType1Actor *arg0, f32 arg1, f32 arg2, f32 arg3) {
    struct UnkType1Sub *sub;

    if (arg0->unk112 == 1) {
        sub = &arg0->sub;
        sub->unk7C = arg2;
        sub->unkCC = arg3;
        sub->unk60 = arg1 * 0.25f;
        return 1;
    }
    return 0;
}

f32 setType1ActorField40(struct UnkType1Actor *arg0, f32 arg1) {
    f32 old = 0.0f;

    if (arg0->unk112 == 1) {
        old = arg0->sub.unk38;
        arg0->sub.unk38 = arg1;
    }
    return old;
}

s32 initActorAsType2(struct UnkType1Actor *arg0, s32 arg1, f32 arg2, f32 arg3) {
    struct UnkType1Sub *sub = &arg0->sub;
    f32 zero;

    arg0->unk112 = 2;
    sub->unk00 = *(struct UnkType1Vec3 *)((u8 *)getNpcContextField8(arg0->unk198) + 0xC);
    sub->unk18 = 0;
    zero = *(f32 *)&sub->unk18;
    sub->unk10 = arg3;
    sub->unk0C = arg3;
    sub->unk14 = arg2;
    sub->unk30 = arg1;
    sub->unk35 = 0;
    sub->unk34 = 0;
    sub->unk28 = zero;
    sub->unk24 = zero;
    sub->unk20 = zero;
    sub->unk1C = zero;
    sub->unk2C = zero;
    return 1;
}

s32 setType2ActorVelocity(struct UnkType1Actor *arg0, f32 arg1, f32 arg2, f32 arg3, f32 arg4, f32 arg5) {
    struct UnkType1Sub *sub;

    if (arg0->unk112 == 2) {
        sub = &arg0->sub;
        sub->unk18 = 0;
        sub->unk24 = arg1;
        sub->unk28 = arg2;
        sub->unk1C = arg3;
        sub->unk20 = arg4;
        sub->unk2C = arg5;
        return 1;
    }
    return 0;
}

s32 initActorAsType3(struct UnkType1Actor *arg0, s32 arg1, f32 arg2, f32 arg3) {
    struct UnkType1Sub *sub = &arg0->sub;
    f32 zero;

    arg0->unk112 = 3;
    sub->unk00 = *(struct UnkType1Vec3 *)((u8 *)getNpcContextField8(arg0->unk198) + 0xC);
    sub->unk18 = 0;
    zero = *(f32 *)&sub->unk18;
    sub->unk10 = arg3;
    sub->unk0C = arg3;
    sub->unk14 = arg2;
    sub->unk30 = arg1;
    sub->unk35 = 0;
    sub->unk34 = 0;
    sub->unk28 = zero;
    sub->unk24 = zero;
    sub->unk20 = zero;
    sub->unk1C = zero;
    sub->unk2C = zero;
    return 1;
}

s32 setType3ActorParams(struct UnkType1Actor *arg0, f32 arg1, f32 arg2, f32 arg3, f32 arg4, f32 arg5) {
    struct UnkType1Sub *sub;

    if (arg0->unk112 == 3) {
        sub = &arg0->sub;
        sub->unk18 = 0;
        sub->unk24 = arg1;
        sub->unk28 = arg2;
        sub->unk1C = arg3;
        sub->unk20 = arg4;
        sub->unk2C = arg5;
        return 1;
    }
    return 0;
}

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0F3E90", dispatchEffectByActorType);

s32 setType1ActorParams(struct UnkType1Actor *arg0, f32 arg1, u8 arg2, u8 arg3, u8 arg4, s32 arg5) {
    if (arg0->unk112 == 1) {
        arg0->unk10C = arg1;
        arg0->unk104 = arg2;
        arg0->unk105 = arg3;
        arg0->unk106 = arg4;
        arg0->unk108 = arg5;
        return 1;
    }
    return 0;
}

void updateObjectFlags110(struct UnkType1Actor *arg0, s32 arg1, s32 arg2) {
    arg0->unk110 = (arg0->unk110 | arg1) & ~arg2;
}

void resetType1FxFields(struct UnkType1Actor *arg0) {
    if (arg0->unk112 == 1) {
        arg0->unkFC = 0;
        arg0->unk100 = 1.0f;
    }
}

struct UnkType1RampTarget {
    u8 pad00[0x24];
    f32 unk24;
};

struct UnkType1Ramp {
    u8 pad00[0x24];
    struct UnkType1RampTarget *unk24;
    u8 pad28[4];
    f32 unk2C;
    u8 pad30[0x18];
    f32 unk48;
    f32 unk4C;
    f32 unk50;
    f32 unk54;
    f32 unk58;
    f32 unk5C;
};

void updateType1AnimRamp(struct UnkType1Actor *arg0, f32 arg1, f32 arg2, f32 arg3, u8 arg4) {
    struct UnkType1Ramp *ramp;

    if (arg0->unk112 == 1) {
        ramp = (struct UnkType1Ramp *)&arg0->sub;
        if (arg4 == 1) {
            ramp->unk50 = ramp->unk48 * arg1;
        } else {
            ramp->unk50 = arg1;
        }
        if (ramp->unk50 < arg2) {
            ramp->unk50 = arg2;
        }
        ramp->unk4C = ramp->unk48;
        ramp->unk54 = ramp->unk50 - ramp->unk48;
        if (ramp->unk54 != 0.0f) {
            ramp->unk58 = 0.0f;
            if (0.0f < arg3) {
                ramp->unk5C = 1.0f / arg3;
                return;
            }
            ramp->unk48 = ramp->unk50;
            ramp->unk2C = ramp->unk50 / ramp->unk24->unk24;
        }
    }
}

f32 getActorCurrentValueByType(struct UnkType1Actor *arg0) {
    switch (arg0->unk112) {
        case 1:
            return arg0->sub.unk48;
        case 4:
            return arg0->sub.unk20;
    }
    return 0.0f;
}

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0F3E90", syncType1ActorFrameToAnchorIfZeroGate);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0F3E90", spawnNpcAnchoredEffectSlot);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0F3E90", load_model_animation);

struct UnkModelAnimation {
    void *unk00;
    u8 pad04[0x20];
};

extern struct UnkModelAnimation D_mission_overlay_8010C4A0[];
s32 resetModelAnimSlotTable(void);

s32 reset_model_animations(void) {
    s32 i;

    resetModelAnimSlotTable();
    for (i = 15; i >= 0; i--) {
        D_mission_overlay_8010C4A0[i].unk00 = NULL;
    }
    return 1;
}

void rs_free(void *);

s32 reset_and_free_model_animations(void) {
    s32 i;

    for (i = 0; i < 16; i++) {
        if (D_mission_overlay_8010C4A0[i].unk00 != NULL) {
            rs_free(D_mission_overlay_8010C4A0[i].unk00);
        }
        D_mission_overlay_8010C4A0[i].unk00 = NULL;
    }
    resetModelAnimSlotTable();
    return 1;
}

#if 0
// The major mismatch with this is that the original code accesses a bunch of information
// via negative offsets from the unk0D element. This is strange, I don't think you can tickle
// GCC into doing this through "normal" code.
s32 checkObjectiveHandles(f32 arg0) {
    s32 var_s2;
    s32 temp_a0;
    s32 temp_a1;
    struct simpleCheckHandle *var_s1;

    for (var_s2 = 0; var_s2 < 0x30; var_s2++) {
        var_s1 = &simpleCheckHandles[var_s2];
        if (var_s1->active != 1) continue;

        switch (var_s1->checkType) {
            case 0:
                temp_a0 = var_s1->checks.boolcount.objectiveBooleanIndex;
                if ((temp_a0 != 0) && (gObjectiveBooleans[temp_a0 - 1] != var_s1->checks.boolcount.objectiveBooleanValue)) continue;

                temp_a0 = var_s1->checks.boolcount.objectiveCountIndex;
                if (temp_a0 == 0) break;
                temp_a1 = var_s1->checks.boolcount.unk07;
                if ((temp_a1 == 0) && (gObjectiveCounts[temp_a0 - 1] < var_s1->objectiveCountValue)) continue;

                if (var_s1->checks.boolcount.unk07 != 1) break;
                if (gObjectiveCounts[var_s1->checks.boolcount.unk07 - 1] >= var_s1->objectiveCountValue) continue;
                break;
            case 1:
                var_s1->checks.timer.timer -= arg0;
                if (var_s1->checks.timer.timer > 0.0f) continue;
                break;
            default:
                continue;
        }
        var_s1->active = 0;
        if (var_s1->unk0D == 0) {
            var_s1->handle();
        }
    }
    return 1;

//         if (simpleCheckHandles[var_s2].checkType != 0) {
//             if (simpleCheckHandles[var_s2].checkType != 1) continue;
//             simpleCheckHandles[var_s2].checks.timer.timer -= arg0;
//             if (simpleCheckHandles[var_s2].checks.timer.timer <= 0.0f) {
//                 simpleCheckHandles[var_s2].active = 0;
//                 if (simpleCheckHandles[var_s2].unk0D == 0) {
//                     simpleCheckHandles[var_s2].handle();
//                 }
//             }
//         } else {
//             temp_a0 = simpleCheckHandles[var_s2].checks.boolcount.objectiveBooleanIndex;
//             if ((temp_a0 == 0) ||
//                 (gObjectiveBooleans[temp_a0 - 1] == simpleCheckHandles[var_s2].checks.boolcount.objectiveBooleanValue)) {
//                     temp_a0 = simpleCheckHandles[var_s2].checks.boolcount.objectiveCountIndex;
//                     if (temp_a0 == 0) {
//                         temp_a1 = simpleCheckHandles[var_s2].checks.boolcount.unk07;
//                         if((temp_a1 != 0) || (gObjectiveCounts[temp_a0 - 1] >= simpleCheckHandles[var_s2].objectiveCountValue)) {
//                             if (temp_a1 == 1)
//                         }
//                     } else {
//                         simpleCheckHandles[var_s2].active = 0;
//                         if (simpleCheckHandles[var_s2].unk0D == 0) {
//                             simpleCheckHandles[var_s2].handle();
//                         }
//                     }
//                 }
//         }
//     }
//     return 1;
//     var_s2 = 0;
//     var_s1 = simpleCheckHandles;
//     var_s0 = &simpleCheckHandles->unk0D;
//     do {
//         temp_a1 = var_s0->unk1;
//         if (temp_a1 == 1) {
//             temp_v0 = var_s0->unk-1;
//             if (temp_v0 != 0) {
//                 if (temp_v0 != temp_a1) {
//                     var_s2 += 1;
//                 } else {
//                     temp_fv0 = var_s0->unk-9 - arg0;
//                     var_s0->unk-9 = temp_fv0;
//                     if (!(temp_fv0 > 0.0f)) {
//                         goto block_14;
//                     }
//                     goto block_16;
//                 }
//             } else {
//                 temp_v0_2 = (bitwise u8) var_s0->unk-9;
//                 if ((temp_v0_2 == 0) || (gObjectiveBooleans[temp_v0_2].unk-1 == var_s0->unk-8)) {
//                     temp_v0_3 = var_s0->unk-7;
//                     if (temp_v0_3 != 0) {
//                         temp_a0 = var_s0->unk-6;
//                         if ((temp_a0 != 0) || ((s32) gObjectiveCounts[temp_v0_3 - 1] >= var_s0->unk-5)) {
//                             if (temp_a0 == temp_a1) {
//                                 if ((s32) gObjectiveCounts[var_s0->unk-7 - 1] < var_s0->unk-5) {
//                                     goto block_14;
//                                 }
//                             } else {
//                                 goto block_14;
//                             }
//                         }
//                     } else {
// block_14:
//                         var_s0->unk1 = 0U;
//                         if (var_s0->unk0 == 0) {
//                             var_s1->handle();
//                         }
//                     }
//                 }
//                 goto block_16;
//             }
//         } else {
// block_16:
//             var_s2 += 1;
//         }
//         var_s0 += 0x10;
//         var_s1 += 0x10;
//     } while (var_s2 < 0x30);
//     return 1;
}
#else
INCLUDE_ASM("asm/nonmatchings/mission_overlay/0F3E90", checkObjectiveHandles);
#endif

s32 initializeObjectiveHandles(void) {
    s32 var_v1;

    for (var_v1 = 0x2F; var_v1 >= 0; var_v1--) {
        simpleCheckHandles[var_v1].active = 0;
    }
    return 1;
}

s32 addBooleanCountHandle(void (*handle)(), u8 booleanIndex, u8 booleanValue, u8 checkIndex, u32 checkCount, u8 arg5) {
    s32 var_v1;

    for (var_v1 = 0; var_v1 < 0x30; var_v1++) {
        if (simpleCheckHandles[var_v1].active == 0) break;
    }

    if (var_v1 == 0x30) {
        return 0;
    } else { 
        simpleCheckHandles[var_v1].active = 1;
        simpleCheckHandles[var_v1].unk0D = 0;
        simpleCheckHandles[var_v1].checkType = 0;
        simpleCheckHandles[var_v1].handle = handle;
        simpleCheckHandles[var_v1].checks.boolcount.objectiveBooleanIndex = booleanIndex;
        simpleCheckHandles[var_v1].checks.boolcount.objectiveBooleanValue = booleanValue;
        simpleCheckHandles[var_v1].checks.boolcount.objectiveCountIndex = checkIndex;
        simpleCheckHandles[var_v1].objectiveCountValue = checkCount;
        simpleCheckHandles[var_v1].checks.boolcount.unk07 = arg5;
        return 1;
    }
}

s32 addTimerHandle(void (*handle)(), f32 timerValue) {
    s32 var_v1;

    for (var_v1 = 0; var_v1 < 0x30; var_v1++) {
        if (simpleCheckHandles[var_v1].active == 0) break;
    }

    if (var_v1 == 0x30) {
        return 0;
    } else {
        simpleCheckHandles[var_v1].active = 1;
        simpleCheckHandles[var_v1].unk0D = 0;
        simpleCheckHandles[var_v1].checkType = 1;
        simpleCheckHandles[var_v1].handle = handle;
        simpleCheckHandles[var_v1].checks.timer.timer = timerValue;
        return 1;
    }
}

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0F3E90", fake_func_800FA248);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0F3E90", D_mission_overlay_800A8F64);
