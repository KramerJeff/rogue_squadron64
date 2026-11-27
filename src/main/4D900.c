#include "common.h"
#include "player.h"

#include "main/1D000.h"
#include "main/4D900.h"

INCLUDE_ASM("asm/nonmatchings/main/4D900", applyPlayerVehicleStateUpdate);

INCLUDE_ASM("asm/nonmatchings/main/4D900", rotateObjectMatrixAboutStoredAxis);

INCLUDE_ASM("asm/nonmatchings/main/4D900", updatePlayerVehicleByControlMode);

INCLUDE_ASM("asm/nonmatchings/main/4D900", updateEffectObjectMotionOnTerrain);

INCLUDE_ASM("asm/nonmatchings/main/4D900", applyObjectLocalToWorldTransform);

INCLUDE_ASM("asm/nonmatchings/main/4D900", updateEffectObjectOrientationQuat);

INCLUDE_ASM("asm/nonmatchings/main/4D900", releaseEffectObjectNpcSlots);

INCLUDE_ASM("asm/nonmatchings/main/4D900", releaseEffectObjectNpcSlotsVariant);

INCLUDE_ASM("asm/nonmatchings/main/4D900", buildEffectObjectWorldTransform);

INCLUDE_ASM("asm/nonmatchings/main/4D900", destroyEffectObjectTypeNpcSlots);

INCLUDE_ASM("asm/nonmatchings/main/4D900", computeBootConfigScaledVec4);

INCLUDE_ASM("asm/nonmatchings/main/4D900", initPlayerVehicleStateTables);

INCLUDE_ASM("asm/nonmatchings/main/4D900", updateMultiNodeAudioListeners);

INCLUDE_ASM("asm/nonmatchings/main/4D900", resetEffectObjectVecQuads);

INCLUDE_ASM("asm/nonmatchings/main/4D900", activateSceneNodeAndAudioListener);

INCLUDE_ASM("asm/nonmatchings/main/4D900", updateEffectObjectTransformPieces);

INCLUDE_ASM("asm/nonmatchings/main/4D900", spawnRandomizedEffectBurst);

INCLUDE_ASM("asm/nonmatchings/main/4D900", spawnScatteredDebrisParticles);

INCLUDE_ASM("asm/nonmatchings/main/4D900", submitActiveEffectObjectRender);

INCLUDE_ASM("asm/nonmatchings/main/4D900", initEffectObjectDefaults);

INCLUDE_ASM("asm/nonmatchings/main/4D900", spawnEffectObjectAtNpc);

INCLUDE_ASM("asm/nonmatchings/main/4D900", initEffectObjectFromLevelData);

INCLUDE_ASM("asm/nonmatchings/main/4D900", destroyEffectObjectAndAssets);

INCLUDE_ASM("asm/nonmatchings/main/4D900", deactivateEffectObject);

INCLUDE_ASM("asm/nonmatchings/main/4D900", refreshEffectObjectCamerasAndState);

extern s32 D_main_8009EB98[];
void updateEffectObjectTransformPieces(s32, s32, s32, f32, s32);

void dispatchEffectObjectBehavior(s32 arg0, s32 arg1, s32 arg2) {
    updateEffectObjectTransformPieces(D_main_8009EB98[arg1], arg0, arg2, 0.046875f, gPlayers[arg0].inner.unk1C8);
}

struct UnkCinematicNodeState {
    u16 unk0;
    u8 pad2[6];
    s32 unk8;
};

struct UnkSceneNode {
    u8 pad000[4];
    struct UnkCinematicNodeState *unk04;
    s32 unk08;
    u8 pad00C[4];
    s32 unk10;
    s32 unk14;
    u8 pad018[0x4C];
    s32 unk64;
    s32 unk68;
    s32 unk6C;
    s32 unk70;
    u8 pad074[0xD0];
};

struct UnkSceneShakeState {
    s32 unk00;
    s32 unk04;
    u8 unk08;
    u8 pad09[3];
    s32 unk0C;
    s32 unk10;
    s32 unk14;
    s32 unk18;
    s32 unk1C;
    s32 unk20;
    f32 unk24;
    f32 unk28;
    f32 unk2C;
    s32 unk30;
    f32 unk34;
    u8 pad38[0x20];
};

extern s32 D_8010CA20;
extern u8 D_main_8009EBBC;
extern s32 D_main_8009EBC0;
extern s32 D_main_8009EC10;
extern u32 D_8010C9E0;
extern struct UnkSceneNode D_main_bss_80138D18[];
extern struct UnkSceneShakeState D_main_bss_80137D08[][2];
extern s32 D_main_bss_80138260;
extern struct UnkSceneNode *D_main_bss_80138894;

struct UnkSceneVec3Words {
    s32 v[3];
};

struct UnkSceneRegistrant {
    u8 pad00[0xC];
    s32 unkC;
    u8 pad10[0x18];
    u8 unk28[0x30];
};

struct UnkTransformNode {
    u8 pad00[0x10];
    struct UnkSceneVec3Words unk10;
    struct UnkSceneVec3Words unk1C;
    u8 unk28[0x30];
};

void buildOrientationFromPosAndAngles(void *, struct UnkSceneVec3Words *, struct UnkSceneVec3Words *);

static inline void registerSceneNodeInline(u8 *arg0, struct UnkSceneRegistrant *arg1) {
    if (D_main_bss_80138260 == 1) {
        D_main_bss_80138894->unk04 = (struct UnkCinematicNodeState *)arg1;
    } else {
        D_main_bss_80138D18[arg1->unkC].unk04 = (struct UnkCinematicNodeState *)arg1;
    }
    mat3x3InverseInto((void *)(arg0 + 0x2C), (void *)arg1->unk28);
}

void registerSceneNodeAndInvertRotation(u8 *arg0, struct UnkSceneRegistrant *arg1) {
    if (D_main_bss_80138260 == 1) {
        D_main_bss_80138894->unk04 = (struct UnkCinematicNodeState *)arg1;
    } else {
        D_main_bss_80138D18[arg1->unkC].unk04 = (struct UnkCinematicNodeState *)arg1;
    }
    mat3x3InverseInto((void *)(arg0 + 0x2C), (void *)arg1->unk28);
}

void initTransformNodeFromVectors(struct UnkTransformNode *arg0, struct UnkSceneVec3Words *arg1, struct UnkSceneVec3Words *arg2) {
    buildOrientationFromPosAndAngles(arg0->unk28, arg1, arg2);
    arg0->unk10 = *arg1;
    arg0->unk1C = *arg2;
}

// The argument types for `arg0` and `arg1` are almost certainly wrong, but function isn't called anywhere so who cares
void computeAimAnglesFromObjectPositions(Mat4x3 arg0, Mat4x3 arg1, Vec3f arg2, f32 arg3) {
    Vec3f sp10;
    f32 temp_fa0;
    f32 temp_ft1;
    f32 temp_fv0;

    sp10[0] = arg1[3][0] - arg0[3][0];
    sp10[1] = arg1[3][1] - arg0[3][1];
    sp10[2] = arg1[3][2] - arg0[3][2];
    temp_ft1 = vec3Length(sp10);
    arg2[2] = arg3;
    if (temp_ft1 > 0.0001f) {
        temp_fv0 = 1.0f / temp_ft1;
        sp10[0] = temp_fv0 * sp10[0];
        sp10[1] = temp_fv0 * sp10[1];
        sp10[2] = temp_fv0 * sp10[2];
        arg2[1] = RADIAN_TO_DEGREE_F(sinfApprox(sp10[1]));
        arg2[0] = RADIAN_TO_DEGREE_F(atan2Approx(-sp10[0], sp10[2]));
    }
}

INCLUDE_ASM("asm/nonmatchings/main/4D900", setupSceneNodeTransitionBetweenNodes);

void requestCinematicNodeEvent(s32 arg0) {
    struct UnkCinematicNodeState *state;

    if (D_8010CA20 == 0) {
        state = D_main_bss_80138D18[arg0].unk04;
        if (!(state->unk0 & 0x10) || state->unk8 == 3) {
            D_main_8009EBBC = 1;
            D_main_8009EC10 = D_main_8009EBC0;
            D_8010C9E0 |= 0x40;
        }
    }
}

void resetSceneNodeShakeStateArray(void) {
    s32 i;
    s32 j;
    struct UnkSceneShakeState *state;

    for (i = 0; i < 1; i++) {
        for (j = 0; j < 2; j++) {
            state = &D_main_bss_80137D08[i][j];
            state->unk00 = 0;
            state->unk04 = 0;
            state->unk08 = 0;
            state->unk0C = 0;
            state->unk10 = 0;
            state->unk14 = 0;
            state->unk18 = 0;
            state->unk1C = 0;
            state->unk20 = 0;
            state->unk24 = state->unk28 = state->unk2C = 1.0f;
            state->unk30 = 0;
            state->unk34 = 1.0f;
        }
    }
}

void clearSceneNodeMotionFields(void) {
    struct UnkSceneNode *node;
    s32 i;

    if (D_main_bss_80138260 == 1) {
        node = D_main_bss_80138894;
        node->unk08 = 0;
        node->unk14 = 0;
        node->unk10 = 0;
        node->unk70 = 0;
        node->unk6C = 0;
        node->unk68 = 0;
        node->unk64 = 0;
    } else {
        for (i = 0; i < 1; i++) {
            node = &D_main_bss_80138D18[i];
            node->unk08 = 0;
            node->unk14 = 0;
            node->unk10 = 0;
            node->unk70 = 0;
            node->unk6C = 0;
            node->unk68 = 0;
            node->unk64 = 0;
        }
    }
}

void refreshAllSceneNodeInverseTransforms(void) {
    struct UnkSceneNode *node;
    s32 i;

    destroyEffectObjectTypeNpcSlots();
    for (i = 0; i < 1; i++) {
        node = &D_main_bss_80138D18[i];
        if (node->pad000[0] != 0) {
            registerSceneNodeInline((u8 *)&node->unk08, (struct UnkSceneRegistrant *)node->unk04);
        }
    }
}

// The argument types for `arg0` and `arg1` are probably wrong, but this function is unused so who cares
void computeAimAnglesFromPoints(Vec3f arg0, Vec3f arg1, Vec3f arg2, f32 arg3) {
    Vec3f sp10;
    f32 temp_fv0; 
    f32 temp_fv0_2;
    f32 temp_fv0_3;

    sp10[0] = arg1[0] - arg0[0];
    sp10[1] = arg1[1] - arg0[1];
    sp10[2] = arg1[2] - arg0[2];
    temp_fv0 = vec3Length(sp10);
    if (temp_fv0 > 0.0001f) {
        temp_fv0_2 = 1.0f / temp_fv0;
        sp10[0] = temp_fv0_2 * sp10[0];
        sp10[1] = temp_fv0_2 * sp10[1];
        sp10[2] = temp_fv0_2 * sp10[2];
        temp_fv0_3 = RADIAN_TO_DEGREE_F(sinfApprox(sp10[1]));
        arg2[2] = arg3;
        arg2[1] = temp_fv0_3;
        arg2[0] = RADIAN_TO_DEGREE_F(atan2Approx(-sp10[0], sp10[2]));
    }
}

const rodata_pad_4D900[] = {
    0x000F1880,
    0x00431021,
    0x02A2102B,
};

INCLUDE_ASM("asm/nonmatchings/main/4D900", fake_func_800538AC);
