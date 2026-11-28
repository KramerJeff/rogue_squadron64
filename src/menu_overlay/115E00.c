#include "common.h"
#include "common_types.h"

#include "PR/os.h"

#include "game_settings.h"
#include "hud.h"
#include "mission_state.h"
#include "textures.h"

#include "main/02420.h"
#include "main/08120.h"
#include "main/192E0.h"
#include "main/1D000.h"
#include "main/1EE30.h"
#include "main/55AF0.h"
#include "main/562A0.h"
#define findCharEntryAltValueByKey findCharEntryAltValueByKey_hdr
#include "main/61FC0.h"
#undef findCharEntryAltValueByKey
#include "main/64EA0.h"
#include "main/66660.h"
#include "main/67690.h"
#include "main/84830.h"
#include "menu_overlay/115E00.h"
#include "menu_overlay/1197D0.h"
#include "menu_overlay/12CA40.h"

// Interim BSS externs
extern u8 D_menu_overlay_800CDC80[0x5C]; // This is really a struct of some kind, until I actually need its internal for match I'm going to leave it as an array
extern struct ui_element bridgeShipBlueprints[9];
extern u16 bridgeShipBlueprintTextureIds[8]; // This would make it undersized by 1, what gives?
extern struct xy_offset D_menu_overlay_800CDF80[9];
extern struct some_ui_list_root *D_menu_overlay_800CDCDC;
extern struct bridge_mini_hob bridgeBlueLightHobs[7];

struct rgba bridgeYellowColor = {
    0xE1, 0xAF, 0x00, 0xFF
};
struct rgba bridgeWhiteColor = {
    0xD7, 0xD8, 0xD7, 0xFF
};
struct rgba bridgeGreenColor = {
    0x91, 0xFF, 0x91, 0x00
};
struct rgba bridgeRedColor = {
    0xFF, 0x6E, 0x6E, 0x00
};

s32 D_menu_overlay_800CC700 = -1;

f32 bridgeShipBlueprintWidthScales[9] = {
    1.0f, 1.0f, 0.9f,
    1.1f, 0.9f, 1.1f,
    0.9f, 1.0f, 1.0f,
};
f32 bridgeShipBlueprintHeightScales[9] = {
    1.0f, 1.0f, 0.9f,
    0.9f, 0.9f, 1.1f,
    0.7f, 0.9f, 1.0f,
};

struct xy_offset bridgeShipBlueprintScreenPositions[8][8] = {
    {{   0, -16}, {  0,   0}, {   0,   0}, {   0,   0}, {   0,  0}, {  0,  0}, {  0,  0}, {  0,  0}},
    {{   0, -64}, {  0,  64}, {   0,   0}, {   0,   0}, {   0,  0}, {  0,  0}, {  0,  0}, {  0,  0}},
    {{   0, -64}, {-64,  64}, {  64,  64}, {   0,   0}, {   0,  0}, {  0,  0}, {  0,  0}, {  0,  0}},
    {{ -64, -64}, { 64, -64}, { -64,  64}, {  64,  64}, {   0,  0}, {  0,  0}, {  0,  0}, {  0,  0}},
    {{ -64, -64}, { 64, -64}, {-128,  64}, {   0,  64}, { 128, 64}, {  0,  0}, {  0,  0}, {  0,  0}},
    {{-128, -64}, {  0, -64}, { 128, -64}, {-128,  64}, {   0, 64}, {128, 64}, {  0,  0}, {  0,  0}},
    {{-128, -64}, {  0, -64}, { 128, -64}, {-192,  64}, { -64, 64}, { 64, 64}, {192, 64}, {  0,  0}},
    {{-192, -64}, {-64, -64}, {  64, -64}, { 192, -64}, {-192, 64}, {-64, 64}, { 64, 64}, {192, 64}},
};

// DO NOT DELTE ME I AM REQUIRED FOR MATCHING
u32 data_pad_115E00 = 0x27C30020;

// Local externs / prototypes for functions decompiled below
u8 isStructUninitialized(void *);
u32 getControllerNewButtonsPressed(u8);
u8 isAnimInstanceActive(void *);
void markStructInitializedOnce(void *);
void startPlayerSlotAnimationChannel(void *, char *);
void playExitSoundAndToggleScreenMeshes(void);
extern u8 D_menu_overlay_800CDABB;
extern u8 D_menu_overlay_800CDABC;
extern u8 D_menu_overlay_800CDABE;
extern s8 D_menu_overlay_800CDAC0;
extern u8 D_menu_overlay_800CDAC7;
extern u8 D_menu_overlay_800CDAC8;
extern s32 D_menu_overlay_800CDACC;
extern f32 D_menu_overlay_800CDB04;
extern void *D_menu_overlay_800CDFA8;
extern void *D_menu_overlay_800CDFAC;
extern f32 D_menu_overlay_800CE6A8;
extern f32 bridgeRotationVelocityMultiplier;
extern u8 bridgeMenuState;
extern u8 bridgeTransitionState;
extern u8 bridgeMenuDesiredLevel;
extern u8 D_menu_overlay_800CDABF;
extern f32 D_menu_overlay_800CDB0C;
extern void *D_menu_overlay_800CDFB0;
void *mallocVoiceLineStruct(void *, f32, s32);
void setVoiceLineLoopFlag(void *);
s32 startPlayerSlotAnimationChannelLooping(void *, f32);
struct MeshListNode {
    struct MeshListNode *next;
    struct MeshListNode *prev;
};

struct MeshListObj {
    u8 pad00[0xC];
    struct MeshListNode node;
};

struct UnkBridgeScene {
    u8 pad00[0x4];
    struct MeshListObj *unk4;
    u8 pad08[0x1C];
    struct MeshListObj *unk24;
    u8 pad28[0x1C];
    struct MeshListObj *unk44;
    u8 pad48[0x1C];
    struct MeshListObj *unk64;
};

struct BridgeRenderCtx {
    struct MeshListNode *head;
    s32 unk4;
    void *unk8;
};

#define gBridgeRenderCtx (*(struct BridgeRenderCtx *) D_menu_overlay_800CDC80)

extern struct UnkBridgeScene D_menu_overlay_800CDCF0;
extern f32 D_menu_overlay_800CDAFC;
extern f32 D_menu_overlay_800CDB14;
extern void *D_menu_overlay_800CDFA4;
extern f32 D_menu_overlay_800CE6A4;
extern u8 bridgeMenuPreviousLevel;
void advancePlayerAnimationPhase(void *, f32, f32);
void setupCameraMatrices(void *);
void handleCraftSelectInput(void);
void runScriptedCraftCinematicEvent(f32);
void spawnOrientedEffectWithEasedSpin(void);
void applyPlayerSlotAnimChannelKeyframe(u8, u8, f32);
void tickTimedScreenFadeFloat(f32);
void startSlotLoopAnimWithVoiceSync(f32);
void tickMenuTransitionState(void);
void handleLevelSelectStartConfirm(void);

INCLUDE_ASM("asm/nonmatchings/menu_overlay/115E00", initCraftSelectScreen);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/115E00", D_menu_overlay_800A58BC);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/115E00", D_menu_overlay_800A58C4);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/115E00", D_menu_overlay_800A58C8);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/115E00", D_menu_overlay_800A58CC);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/115E00", D_menu_overlay_800A58D0);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/115E00", D_menu_overlay_800A58D4);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/115E00", D_menu_overlay_800A58D8);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/115E00", D_menu_overlay_800A58DC);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/115E00", D_menu_overlay_800A58E0);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/115E00", D_menu_overlay_800A58E4);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/115E00", D_menu_overlay_800A58E8);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/115E00", D_menu_overlay_800A58EC);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/115E00", D_menu_overlay_800A58F0);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/115E00", D_menu_overlay_800A58F4);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/115E00", D_menu_overlay_800A58F8);

#define BRIDGE_LIST_PUSH(obj)                                       \
    do {                                                            \
        if (((obj)->node.next = gBridgeRenderCtx.head) != NULL) {   \
            (obj)->node.next->prev = &(obj)->node;                  \
        }                                                           \
        (obj)->node.prev = NULL;                                    \
        gBridgeRenderCtx.head = &(obj)->node;                       \
    } while (0)

s32 tickCraftSelectScreen(void) {
    s32 ret;

    bridgeRotationVelocityMultiplier = advanceWrappingPhaseAccumulator();
    pollControllerInputs();
    setNewAndPreviousButtonsPressed();
    D_menu_overlay_800CDB14 += bridgeRotationVelocityMultiplier * 30.0f;
    waitForPrevFrameDone();
    startSlotLoopAnimWithVoiceSync(bridgeRotationVelocityMultiplier);
    handleCraftSelectInput();
    tickMenuTransitionState();
    tickTimedScreenFadeFloat(bridgeRotationVelocityMultiplier);
    advancePlayerAnimationPhase(D_menu_overlay_800CDFA4, D_menu_overlay_800CDAFC, bridgeRotationVelocityMultiplier);
    advancePlayerAnimationPhase(D_menu_overlay_800CDFA8, D_menu_overlay_800CDAFC, bridgeRotationVelocityMultiplier);
    D_menu_overlay_800CE6A4 += D_menu_overlay_800CE6A8 * bridgeRotationVelocityMultiplier;
    if (D_menu_overlay_800CE6A4 > 1.0f) {
        D_menu_overlay_800CE6A4 = 1.0f;
    }
    if (D_menu_overlay_800CE6A4 < 0.0f) {
        D_menu_overlay_800CE6A4 = 0.0f;
    }
    applyPlayerSlotAnimChannelKeyframe(bridgeMenuDesiredLevel, bridgeMenuPreviousLevel, D_menu_overlay_800CE6A4);
    activateAnimationKeyframe(2, 0, (u32) (D_menu_overlay_800CDAFC * 255.0f));
    runScriptedCraftCinematicEvent(bridgeRotationVelocityMultiplier);
    gBridgeRenderCtx.head = NULL;
    spawnOrientedEffectWithEasedSpin();
    BRIDGE_LIST_PUSH(D_menu_overlay_800CDCF0.unk64);
    BRIDGE_LIST_PUSH(D_menu_overlay_800CDCF0.unk24);
    BRIDGE_LIST_PUSH(D_menu_overlay_800CDCF0.unk44);
    BRIDGE_LIST_PUSH(D_menu_overlay_800CDCF0.unk4);
    frameStartReset();
    gBridgeRenderCtx.unk8 = rebuildActiveDisplayObjectList(D_menu_overlay_800CDCDC);
    setupCameraMatrices(&gBridgeRenderCtx);
    drawFrameProfilerBars();
    submitGfxFrame();
    handleLevelSelectStartConfirm();
    if ((u8) accumulateShipThrottleCharge(D_menu_overlay_800CDCDC, (void *) &gBridgeRenderCtx, bridgeRotationVelocityMultiplier)) {
        ret = 0xFFFFFE;
        if (D_menu_overlay_800CDACC != 0xFFFFFE) {
            ret = D_menu_overlay_800CDACC;
        }
        return ret;
    }
    return 0xFFFFFF;
}

INCLUDE_ASM("asm/nonmatchings/menu_overlay/115E00", handleCraftSelectInput);

f32 sinf(f32);
u16 rand(void);
extern f32 D_menu_overlay_800CDAF0;
extern f32 D_menu_overlay_800CDB18;
extern f32 bridgeRotationAngle;

#define HOB_LIST_PUSH(hob)                                                                    \
    do {                                                                                      \
        if ((((struct MeshListNode *) (hob))->next = gBridgeRenderCtx.head) != NULL) {        \
            ((struct MeshListNode *) (hob))->next->prev = (struct MeshListNode *) (hob);      \
        }                                                                                     \
        ((struct MeshListNode *) (hob))->prev = NULL;                                         \
        gBridgeRenderCtx.head = (struct MeshListNode *) (hob);                                \
    } while (0)

static inline void vec3NegateCopy(Vec3f dst, Vec3f src) {
    dst[0] = -src[0];
    dst[1] = -src[1];
    dst[2] = -src[2];
}

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/115E00", D_menu_overlay_800A5994);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/115E00", bridgeOuterBlueLightPositions);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/115E00", D_menu_overlay_800A59C4);

INCLUDE_ASM("asm/nonmatchings/menu_overlay/115E00", spawnOrientedEffectWithEasedSpin);

#if 0
// NON_MATCHING: score 59 - loop 3 regalloc/spill (target hoists positions-4 base to stack); enabling needs the 3 INCLUDE_RODATA lines above removed
void spawnOrientedEffectWithEasedSpin(void) {
    f32 angles[3] = { -67.0f, 9.37f, 82.82f };
    Vec3f positions[3] = {
        { -11.31f, 3.39f, 4.71f },
        { -1.47f, 3.39f, -12.15f },
        { 12.27f, 3.39f, 1.59f },
    };
    Vec3f up = { 0.0f, 1.0f, 0.0f };
    Vec3f dir;
    Vec3f axis;
    Vec4f quat;
    u8 i;

    initVec4TripletFromArgs(bridgeBlueLightHobs[0].mini_meshdef0.mtx, quadraticEaseInOut(D_menu_overlay_800CDAF0) * 11.0f + 1.0f, 4.0f, 8.0f);
    composeRotationMatrixSlot1(bridgeBlueLightHobs[0].mini_meshdef0.mtx, bridgeRotationAngle);
    addVec3At0x24(bridgeBlueLightHobs[0].mini_meshdef0.mtx, 0.0f, 5.8f, 0.0f);
    bridgeBlueLightHobs[0].face.vertex_colors[2].a = (u32) (sinf(D_menu_overlay_800CDB18 * 0.125f) * 100.0f + 155.0f);
    bridgeBlueLightHobs[0].mini_meshdef1.unk0C |= 0x20;
    HOB_LIST_PUSH(&bridgeBlueLightHobs[0]);

    for (i = 1; i < 4; i++) {
        initVec4TripletFromArgs(bridgeBlueLightHobs[i].mini_meshdef0.mtx, 0.2f,
                                (1.0f - D_menu_overlay_800CDAF0) * 4.0f + 2.5f + (rand() & 0x1F) / 64.0f, 8.0f);
        composeRotationMatrixSlot2(bridgeBlueLightHobs[i].mini_meshdef0.mtx,
                                   ((D_menu_overlay_800CDAF0 * 0.9f + 0.1f) * ((rand() & 0x7F) - 0x40)) / 1.3f);
        composeRotationMatrixSlot1(bridgeBlueLightHobs[i].mini_meshdef0.mtx, bridgeRotationAngle);
        addVec3At0x24(bridgeBlueLightHobs[i].mini_meshdef0.mtx, 0.0f, 5.8f, 0.0f);
        bridgeBlueLightHobs[i].mini_meshdef1.unk0C |= 0x20;
        HOB_LIST_PUSH(&bridgeBlueLightHobs[i]);
    }

    for (i = 4; i < 7; i++) {
        initVec4TripletFromArgs(bridgeBlueLightHobs[i].mini_meshdef0.mtx, D_menu_overlay_800CDAF0 * 8.0f + 0.1f,
                                D_menu_overlay_800CDAF0 * 8.0f + 0.1f, D_menu_overlay_800CDAF0 * 8.0f + 0.1f);
        composeRotationMatrixSlot1(bridgeBlueLightHobs[i].mini_meshdef0.mtx, angles[i - 4]);
        vec3NegateCopy(dir, positions[i - 4]);
        vec3Cross(axis, dir, up);
        quatFromAxisAngleSafe(quat, axis, 40.0f);
        composeQuatToMat3x4(bridgeBlueLightHobs[i].mini_meshdef0.mtx, quat);
        addVec3At0x24(bridgeBlueLightHobs[i].mini_meshdef0.mtx, positions[i - 4][0], positions[i - 4][1], positions[i - 4][2]);
        bridgeBlueLightHobs[i].face.vertex_colors[2].a = (u32) (sinf(D_menu_overlay_800CDB18 * 0.125f) * 40.0f + 95.0f);
        bridgeBlueLightHobs[i].mini_meshdef1.unk0C |= 0x20;
        HOB_LIST_PUSH(&bridgeBlueLightHobs[i]);
    }
}
#endif

void handleLevelSelectStartConfirm(void) {
    u8 var_s0 = 0;

    if ((u32) (bridgeMenuState - 2) < 2U && bridgeTransitionState == 0 && D_menu_overlay_800CDAC0 == 0 &&
        (getControllerNewButtonsPressed(D_menu_overlay_800CDAC8) & 0x4000)) {
        var_s0 = D_menu_overlay_800CDABE == 0;
    }
    if ((var_s0 || D_menu_overlay_800CDABE) && !isAnimInstanceActive(D_menu_overlay_800CDFA8)) {
        if (D_menu_overlay_800CDABB) {
            markStructInitializedOnce(D_menu_overlay_800CDFAC);
            if (D_menu_overlay_800CC700 != -1) {
                stopVoiceByHandleLocked(D_menu_overlay_800CC700);
                D_menu_overlay_800CC700 = -1;
            }
            D_menu_overlay_800CDABB = 0;
            D_menu_overlay_800CDABC = 1;
        }
        if (D_menu_overlay_800CDAC7 == 1) {
            startPlayerSlotAnimationChannel(D_menu_overlay_800CDFA8, getGameOrFrontText(0x39));
            bsearchFactor5TableByU16Key(0x19, 0x5F, 0x40);
            bridgeMenuState = 2;
            D_menu_overlay_800CDAC7 = 0;
            D_menu_overlay_800CE6A8 = 1.0f;
        } else if (!(u8) isPlayerShipActive()) {
            playExitSoundAndToggleScreenMeshes();
            bridgeMenuState = 4;
            bridgeTransitionState = 0;
            D_menu_overlay_800CDACC = 0xFFFFFE;
        }
    }
}

void tickMenuTransitionState(void) {
    if (D_menu_overlay_800CDABC != 0 && isStructUninitialized(D_menu_overlay_800CDFAC)) {
        D_menu_overlay_800CDAC0 = 1;
        D_menu_overlay_800CDABC = 0;
    }
    if (D_menu_overlay_800CDAC0 == -1) {
        if (D_menu_overlay_800CDB04 <= 0.3f) {
            D_menu_overlay_800CDB04 = 0.3f;
            D_menu_overlay_800CDAC0 = 0;
        } else {
            D_menu_overlay_800CDB04 -= bridgeRotationVelocityMultiplier;
            if (D_menu_overlay_800CDB04 <= 0.0f) {
                D_menu_overlay_800CDB04 = 0.0f;
            }
        }
    } else if (D_menu_overlay_800CDAC0 == 1) {
        if (D_menu_overlay_800CDB04 >= 1.0f) {
            D_menu_overlay_800CDB04 = 1.0f;
            D_menu_overlay_800CDAC0 = 0;
            D_menu_overlay_800CDABB = 0;
        } else {
            D_menu_overlay_800CDB04 += bridgeRotationVelocityMultiplier;
            if (D_menu_overlay_800CDB04 >= 1.0f) {
                D_menu_overlay_800CDB04 = 1.0f;
            }
        }
    }
}

INCLUDE_ASM("asm/nonmatchings/menu_overlay/115E00", runScriptedCraftCinematicEvent);

void initMenuWidgetArray(void) {
    u32 var_a1;
    u32 var_s1;
    Vec3f *temp_v0;
    struct bridge_mini_hob *var_s0;

    for (var_s1 = 0; var_s1 < 7; var_s1++) {
        var_s0 = &bridgeBlueLightHobs[var_s1];
        var_s0->mini_meshdef1.unk0C = 0x09000009;
        var_s0->mini_meshdef0.next_meshdef0_pointer = \
        var_s0->mini_meshdef0.prev_meshdef0_pointer = \
        var_s0->mini_meshdef0.unknown_meshdef0_pointer0 = \
        var_s0->mini_meshdef0.unknown_meshdef0_pointer1 = NULL;
        var_s0->mini_meshdef0.meshdef1_pointer = &var_s0->mini_meshdef1;
        var_s0->mini_meshdef1.vertex_counts[0] = 3;
        var_s0->mini_meshdef0.two_floats[0] = 0.0f;
        var_s0->mini_meshdef1.prev_meshdef1_pointer = NULL;
        var_s0->mini_meshdef1.next_meshdef1_pointer = NULL;
        var_s0->mini_meshdef1.facegroup_pointer = &var_s0->facegroup;
        var_s0->mini_meshdef1.unk08 = 0;
        var_s0->mini_meshdef1.some_float = 0.0f;
        var_s0->mini_meshdef1.unk10 = 0;
        var_s0->mini_meshdef1.vertex_counts[1] = 0;
        var_s0->mini_meshdef1.vertex_pointers[0] = var_s0->vertices;
        var_s0->mini_meshdef1.vertex_pointers[1] = NULL;
        clearStructPair2C30(&var_s0->mini_meshdef1);
        var_s0->facegroup.face_offset = (struct face *) &var_s0->face;
        var_s0->face.flags = 0x10;
        var_s0->facegroup.prev_facegroup = NULL;
        var_s0->facegroup.next_facegroup = NULL;
        var_s0->facegroup.face_count = 1;
        var_s0->face.stuffed_data = 0x080C5000;
        var_s0->face.material_index = 0;
        var_s0->face.flags |= 0x82;
        var_s0->face.material_index = 0;
        for (var_a1 = 0; var_a1 < 3; var_a1++) {
            var_s0->face.vertex_indices[var_a1] = var_a1;
        }
        if (var_s1 == 0) {
            var_s0->face.vertex_colors[0].r = 0xB4;
            var_s0->face.vertex_colors[0].g = 0xB4;
            var_s0->face.vertex_colors[0].b = 0xF5;
            var_s0->face.vertex_colors[0].a = 0;
            var_s0->face.vertex_colors[1].r = 0xB4;
            var_s0->face.vertex_colors[1].g = 0xB4;
            var_s0->face.vertex_colors[1].b = 0xF5;
            var_s0->face.vertex_colors[1].a = 0;
            var_s0->face.vertex_colors[2].r = 0;
            var_s0->face.vertex_colors[2].g = 0;
            var_s0->face.vertex_colors[2].b = 0xA0;
            var_s0->face.vertex_colors[2].a = 0;
        } else {
            if (var_s1 < 4U) {
                var_s0->face.vertex_colors[0].r = 0xFF;
                var_s0->face.vertex_colors[0].g = 0xFF;
                var_s0->face.vertex_colors[0].b = 0xFF;
                var_s0->face.vertex_colors[0].a = 0;
                var_s0->face.vertex_colors[1].r = 0xFF;
                var_s0->face.vertex_colors[1].g = 0xFF;
                var_s0->face.vertex_colors[1].b = 0xFF;
                var_s0->face.vertex_colors[1].a = 0;
                var_s0->face.vertex_colors[2].r = 0x50;
                var_s0->face.vertex_colors[2].g = 0x50;
                var_s0->face.vertex_colors[2].b = 0xFF;
                var_s0->face.vertex_colors[2].a = 0xC8;
            } else {
                var_s0->face.vertex_colors[0].r = 0;
                var_s0->face.vertex_colors[0].g = 0;
                var_s0->face.vertex_colors[0].b = 0x37;
                var_s0->face.vertex_colors[0].a = 0;
                var_s0->face.vertex_colors[1].r = 0;
                var_s0->face.vertex_colors[1].g = 0;
                var_s0->face.vertex_colors[1].b = 0x37;
                var_s0->face.vertex_colors[1].a = 0;
                var_s0->face.vertex_colors[2].r = 0x1E;
                var_s0->face.vertex_colors[2].g = 0x1E;
                var_s0->face.vertex_colors[2].b = 0xE1;
                var_s0->face.vertex_colors[2].a = 0x9B;
            }
        }
        temp_v0 = var_s0->mini_meshdef1.vertex_pointers[0];
        temp_v0[0][0] = 1.0f;
        temp_v0[0][1] = -2.0f;
        temp_v0[0][2] = 0;
        temp_v0[1][0] = -1.0f;
        temp_v0[1][1] = -2.0f;
        temp_v0[1][2] = 0;
        temp_v0[2][0] = 0;
        temp_v0[2][1] = 0;
        temp_v0[2][2] = 0;
    }
}

void bridgeLoadShipBlueprints(struct some_ui_list_root *arg0) {
    char sp10[0x20];
    char *bridgeShipBlueprintNames[9] = {
        "xwing",
        "ywing",
        "awing",
        "vwing",
        "speeder",
        "falcon",
        "interceptor",
        "t16",
        "xwing",
    };
    struct material_entry sp58;
    u32 var_s4;
    struct full_image_header *temp_v0;
    struct texture_entry *temp_s0;

    for (var_s4 = 0; var_s4 < 9; var_s4++) {
        sprintf(sp10, "blueprints/%s", bridgeShipBlueprintNames[var_s4]);
        temp_v0 = load_asset(sp10);
        temp_s0 = &temp_v0->ent;
        full_header_image_offset_convert(temp_s0, (u32)temp_s0);
        sp58.material_type = 1;
        rs_strcpy(sp58.material_name, (u8 *) temp_s0->texture_name_offset);
        temp_s0->flags_type = 0x2004;
        bridgeShipBlueprintTextureIds[var_s4] = registerHmtTextureInTable(&sp58, temp_s0, 1U);
        rs_memset(&bridgeShipBlueprints[var_s4], 0U, 0x30U);
        bridgeShipBlueprints[var_s4].texture_id_pointer = &bridgeShipBlueprintTextureIds[var_s4];
        bridgeShipBlueprints[var_s4].unknown0A = 1;
        bridgeShipBlueprints[var_s4].texture_count = 1;
        bridgeShipBlueprints[var_s4].width_scale = bridgeShipBlueprintWidthScales[var_s4];
        bridgeShipBlueprints[var_s4].height_scale = bridgeShipBlueprintHeightScales[var_s4];
        bridgeShipBlueprints[var_s4].flags = 3;
        bridgeShipBlueprints[var_s4].rgba.r = 0;
        bridgeShipBlueprints[var_s4].rgba.g = 0;
        bridgeShipBlueprints[var_s4].rgba.b = 0;
        bridgeShipBlueprints[var_s4].rgba.a = 0xFF;
        insertLookupEntry(arg0, &bridgeShipBlueprints[var_s4], 0xAU);
        rs_free(temp_v0);
    }
}

void layoutMenuTextRow(struct some_ui_list_root *arg0, u8 arg1) {
    f32 temp_fv0;
    s32 temp_s4;
    s32 temp_s6;
    s32 var_v1;
    s32 k;
    u32 var_s0;

    temp_s6 = getAvailablePlayerCraftFlagsConsiderUnlocks(arg1);
    temp_s4 = getAvailablePlayerCraftFlagsIgnoreUnlocks(arg1);
    var_v1 = 0;
    for (var_s0 = 0; var_s0 < 9; var_s0++) {
        if (temp_s4 & (1 << var_s0)) var_v1++;
    }
    k = 0;
    for (var_s0 = 0; var_s0 < 9; var_s0++) {
        if (temp_s4 & (1 << var_s0)) {
            temp_fv0 = (((bridgeShipBlueprintScreenPositions[var_v1 - 1][k].x / 1.5f) - 32.0f) * 512.0f) / 512.0f;
            bridgeShipBlueprints[var_s0].xpos = temp_fv0;
            D_menu_overlay_800CDF80[var_s0].x = temp_fv0;
            temp_fv0 = (((bridgeShipBlueprintScreenPositions[var_v1 - 1][k].y / 1.1f) - 75.0f) * 340.0f) / 340.0f;
            k++;
            bridgeShipBlueprints[var_s0].ypos = temp_fv0;
            D_menu_overlay_800CDF80[var_s0].y = temp_fv0;
        }
        if (temp_s6 & (1 << var_s0)) {
            bridgeShipBlueprints[var_s0].rgba = bridgeGreenColor;
        } else {
            bridgeShipBlueprints[var_s0].rgba = bridgeRedColor;
        }
        setLookupEntryField5ByKey(arg0, &bridgeShipBlueprints[var_s0], (temp_s4 & (1 << var_s0)) != 0);
    }
}

void printLevelSelectWeaponText(u8 arg0) {
    char sp20[0x100];
    u16 var_v1_2;
    s32 temp_a0;
    s32 var_s1;
    u8 var_v1;
    char *temp_s3;
    char *temp_s4;
    char *temp_s5;
    char *var_s0;
    char *var_s2;

    var_s1 = 0;
    temp_a0 = getAvailablePlayerCraftFlagsIgnoreUnlocks(arg0);
    for (var_v1 = 0; var_v1 < 9; var_v1++) {
        if (temp_a0 & (1 << var_v1)) {
            var_s1 += 1;
        }
    }
    temp_s5 = getGameOrFrontText(0x48);
    if (ADVANCED_BLASTERS_UNLOCKED) {
        var_s2 = getGameOrFrontText(0x4B);
    } else {
        var_s2 = "";
    }
    temp_s4 = getGameOrFrontText(0x4D);
    temp_s3 = getGameOrFrontText(0x4A);
    if (ADVANCED_SHIELD_UNLOCKED) {
        var_s0 = getGameOrFrontText(0x4B);
    } else {
        var_s0 = "";
    }
    sprintf(sp20, "%s%s%s\n%s%s%s", temp_s5, var_s2, temp_s4, temp_s3, var_s0, getGameOrFrontText(0x4C));
    if (var_s1 == 1) {
        var_v1_2 = -3;
    } else {
        var_v1_2 = -0x30;
    }
    setPlayerSlotAnimationFlag(2U, sp20, 1U, -0x100, var_v1_2);
    setPlayerSlotEntryRGB(2U, 1U, &bridgeWhiteColor);
}

void startSlotLoopAnimWithVoiceSync(f32 arg0) {
    u16 sp10[2] = { 0, 0xFFFF };
    s32 temp_s0;

    temp_s0 = startPlayerSlotAnimationChannelLooping(D_menu_overlay_800CDFAC, arg0) & 0xFF;
    switch (temp_s0) {
        case 1:
            if (D_menu_overlay_800CDFB0 == NULL) {
                sp10[0] = bridgeMenuDesiredLevel + 0x279;
                D_menu_overlay_800CDFB0 = mallocVoiceLineStruct(sp10, 0.7f, 0x6E);
                D_menu_overlay_800CDABF = temp_s0;
                D_menu_overlay_800CDB0C = -10.0f;
            }
            D_menu_overlay_800CC700 = bsearchFactor5TableByU16Key(0x43, 0x32, 0x40);
            break;
        case 2:
            stopVoiceByHandleLocked(D_menu_overlay_800CC700);
            D_menu_overlay_800CC700 = -1;
            break;
        case 3:
            if (D_menu_overlay_800CDFB0 != NULL) {
                setVoiceLineLoopFlag(D_menu_overlay_800CDFB0);
            }
            stopVoiceByHandleLocked(D_menu_overlay_800CC700);
            /* fallthrough */
        case 4:
            bsearchFactor5TableByU16Key(0x42, 0x55, 0x40);
            break;
    }
    if (bridgeTransitionState == 0) {
        D_menu_overlay_800CDB0C -= arg0;
        if (D_menu_overlay_800CDB0C > -5.0f && D_menu_overlay_800CDB0C < 0.0f && D_menu_overlay_800CDABF == 0 &&
            D_menu_overlay_800CDFB0 == NULL && bridgeMenuState != 4) {
            sp10[0] = bridgeMenuDesiredLevel + 0x279;
            D_menu_overlay_800CDFB0 = mallocVoiceLineStruct(sp10, 0.7f, 0x6E);
            D_menu_overlay_800CDABF = 1;
            D_menu_overlay_800CDB0C = -10.0f;
        }
    }
}

void setupPlayerCraftDisplayAnim(void) {
    u8 var_s2;

    setPlayerSlotAnimationFlag(0U, "XX", 6U, -0x100, 0x72);
    setPlayerSlotAnimationFlag(0U, "XX", 9U, -0x100, 0x72);
    samplePlayerAnimChannel(0U, 6U, 1.0f);
    samplePlayerAnimChannel(0U, 9U, 1.0f);
    relocateLookupEntryToNewKey(D_menu_overlay_800CDCDC, getPlayerSlotFieldAt34(0U, 6U), 0x19U);
    relocateLookupEntryToNewKey(D_menu_overlay_800CDCDC, getPlayerSlotFieldAt34(0U, 9U), 0x19U);
    setPlayerSlotAnimationFlag(0U, "{", 4U, -0x100, 0x76);
    setPlayerSlotAnimationFlag(0U, "{", 7U, -0x100, 0x76);
    setPlayerSlotAnimationFlag(0U, "}", 5U, -0x100, 0x76);
    setPlayerSlotAnimationFlag(0U, "}", 8U, -0x100, 0x76);
    for (var_s2 = 4; var_s2 < 0xA; var_s2++) {
        activateAnimationKeyframe(0U, var_s2, 0U);
        setPlayerSlotEntryRGB(0U, var_s2, &bridgeWhiteColor);
        samplePlayerAnimChannel(0U, var_s2, 1.0f);
    }
}

struct ui_element_mk2 *getPlayerAnimChannelEntryByIds(void *, s32);
struct ui_element_mk2 *getPlayerAnimChannelEntryReversed(void *);
u16 findCharEntryAltValueByKey(u16, s32);
extern u32 D_menu_overlay_800CDAD0;
extern const f32 D_menu_overlay_800A5C18;

INCLUDE_ASM("asm/nonmatchings/menu_overlay/115E00", applyPlayerSlotAnimChannelKeyframe);

#if 0
// NON_MATCHING: score 70 - regalloc (arg0 in s0 not s2, first/last in s1/s2); also last 2^31 literal is D_menu_overlay_800A5C18 in the trailing INCLUDE_RODATA (rodata-blocked)
void applyPlayerSlotAnimChannelKeyframe(u8 arg0, u8 arg1, f32 arg2) {
    struct ui_element_mk2 *entry;
    struct ui_element_mk2 *elem;
    u16 first;
    u16 last;
    s16 x;
    s16 y;
    u16 tex;
    u16 *texIds;
    s32 conv;
    u8 alpha;
    u8 showLeft;
    u8 showRight;

    showLeft = arg0 != 0;
    showRight = (D_menu_overlay_800CDAD0 & (1 << (arg0 + 1))) != 0;

    entry = getPlayerAnimChannelEntryByIds(D_menu_overlay_800CDFA4, arg0 + 1);
    first = ((u16 *) entry->xy_offset_pointer)[0];
    last = ((u16 *) entry->xy_offset_pointer)[entry->texture_count * 2 - 2];
    x = first - 0x22;
    y = last + 0x1C;
    getPlayerSlotFieldAt34(0, 4)->xy_offset_pointer->x = first - 0x20;
    getPlayerSlotFieldAt34(0, 5)->xy_offset_pointer->x = last + 0x1A;
    elem = getPlayerSlotFieldAt34(0, 6);
    tex = findCharEntryAltValueByKey(0, gMissionState.medalPerLevel[arg0] != 0 ? (u8) (gMissionState.medalPerLevel[arg0] + 1) : -1);
    texIds = elem->texture_id_pointer;
    texIds[1] = tex;
    texIds[0] = tex;
    elem->xy_offset_pointer[0].x = x - 2;
    elem->xy_offset_pointer[1].x = y - 7;
    conv = (entry->rgba.a < 0xFF) ? (u32) (entry->rgba.a * arg2) : (u32) (arg2 * 254.0f);
    alpha = conv;
    activateAnimationKeyframe(0, 6, alpha);
    setLookupEntryField5ByKey(D_menu_overlay_800CDCDC, elem, *elem->texture_id_pointer != 0xFFFF);
    activateAnimationKeyframe(0, 4, showLeft ? (u8) (u32) (alpha * (sinf(D_menu_overlay_800CDB14 / 9.0f) * 0.5f + 0.5f)) : 0);
    activateAnimationKeyframe(0, 5, showRight ? (u8) (u32) ((sinf(D_menu_overlay_800CDB14 / 9.0f) * 0.5f + 0.5f) * (u8) conv) : 0);

    entry = getPlayerAnimChannelEntryReversed(D_menu_overlay_800CDFA4);
    first = ((u16 *) entry->xy_offset_pointer)[0];
    last = ((u16 *) entry->xy_offset_pointer)[entry->texture_count * 2 - 2];
    x = first - 0x22;
    y = last + 0x1C;
    getPlayerSlotFieldAt34(0, 7)->xy_offset_pointer->x = first - 0x20;
    getPlayerSlotFieldAt34(0, 8)->xy_offset_pointer->x = last + 0x1A;
    elem = getPlayerSlotFieldAt34(0, 9);
    tex = findCharEntryAltValueByKey(0, gMissionState.medalPerLevel[arg1] != 0 ? (u8) (gMissionState.medalPerLevel[arg1] + 1) : -1);
    texIds = elem->texture_id_pointer;
    texIds[1] = tex;
    texIds[0] = tex;
    elem->xy_offset_pointer[0].x = x - 2;
    elem->xy_offset_pointer[1].x = y - 7;
    conv = (entry->rgba.a < 0xFF) ? (u32) (entry->rgba.a * arg2) : (u32) (arg2 * 254.0f);
    alpha = conv;
    activateAnimationKeyframe(0, 9, alpha);
    setLookupEntryField5ByKey(D_menu_overlay_800CDCDC, elem, *elem->texture_id_pointer != 0xFFFF);
    activateAnimationKeyframe(0, 7, showLeft ? (u8) (u32) (alpha * (sinf(D_menu_overlay_800CDB14 / 9.0f) * 0.5f + 0.5f)) : 0);
    activateAnimationKeyframe(0, 8, showRight ? (u8) (u32) ((sinf(D_menu_overlay_800CDB14 / 9.0f) * 0.5f + 0.5f) * (u8) conv) : 0);
}
#endif

void drainAudioAndFinalizeSpeechBuffer(void) {
    tickMusyXIfActive();
    do {

    } while (!(anyAudioSlotActive()));
    bufferArbiterProducerScanWait();
    destroyPlayerShipRecord(D_menu_overlay_800CDCDC, &D_menu_overlay_800CDC80);
    shutdownFormatMessageWorker();
    finalizeCurrentSpeechBuffer();
}

extern void *D_menu_overlay_800CDFB0;
u8 tickMultiPartVoiceLine(void *, f32);

void tickTimedScreenFadeFloat(f32 arg0) {
    if (D_menu_overlay_800CDFB0 != NULL) {
        if (tickMultiPartVoiceLine(D_menu_overlay_800CDFB0, arg0) == 1) {
            D_menu_overlay_800CDFB0 = NULL;
        }
    }
}

extern s32 D_menu_overlay_800CDCE0;
extern void *D_menu_overlay_800CDFB0;
extern struct UnkBridgeScene D_menu_overlay_800CDCF0;
void queueAudioVoiceCmd(s32, s32, s32, s32);
void setVoiceLineLoopFlag(void *);
void applyFlagsToMeshTreeOrList(void *, void *, u32, u32);
void releaseSceneObjectMeshTree(void *);
s32 beginSceneRenderFrame(s32);
void updateTextOverlayLookupEntry(struct some_ui_list_root *, u8 *, f32);

void playExitSoundAndToggleScreenMeshes(void) {
    queueAudioVoiceCmd(0, 400, D_menu_overlay_800CDCE0, 1);
    playSimpleAudioCmd(0, 400, 0xFE);
    if (D_menu_overlay_800CDFB0 != NULL) {
        setVoiceLineLoopFlag(D_menu_overlay_800CDFB0);
    }
    applyFlagsToMeshTreeOrList(D_menu_overlay_800CDCF0.unk44, NULL, 0x10000000, 0);
    applyFlagsToMeshTreeOrList(D_menu_overlay_800CDCF0.unk64, NULL, 0x10000000, 0);
    releaseSceneObjectMeshTree(D_menu_overlay_800CDCF0.unk44);
    releaseSceneObjectMeshTree(D_menu_overlay_800CDCF0.unk64);
    beginSceneRenderFrame(1);
    updateTextOverlayLookupEntry(D_menu_overlay_800CDCDC, D_menu_overlay_800CDC80, 24.0f);
}

INCLUDE_ASM("asm/nonmatchings/menu_overlay/115E00", fake_func_800B2628);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/115E00", D_menu_overlay_800A5C18);
