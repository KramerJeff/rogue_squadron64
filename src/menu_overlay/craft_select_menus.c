#include "common.h"
#include "common_types.h"

#include "PR/os.h"

#include "game_settings.h"
#include "hud.h"
#include "mission_state.h"
#include "textures.h"

#include "main/main_heap.h"
#include "main/string_utils.h"
#include "main/192E0.h"
#include "main/math_vec_trig.h"
#include "main/texture_loader.h"
#include "main/asset_subchunk_loading.h"
#include "main/text_files.h"
#define findCharEntryAltValueByKey findCharEntryAltValueByKey_hdr
#include "main/font_and_player_anim.h"
#undef findCharEntryAltValueByKey
#include "main/lookup_tables_asset_load.h"
#include "main/model_projection_helpers.h"
#include "main/speech_playback.h"
#include "main/musyx_synth.h"
#include "menu_overlay/craft_select_menus.h"
#include "menu_overlay/format_text_elements.h"
#include "menu_overlay/menu_init_and_unlocks.h"
#include "main/random_numbers.h"
#include "menu_overlay/menu_voice_lines.h"
#include "main/mesh_objects.h"
#include "main/display_list_builder.h"
#include "main/snd_file_parsing.h"
#include "main/song_sequencer.h"
#include "main/audio_listener_snd_load.h"
#include "main/dat_file_loading.h"

// Interim BSS externs
extern u8 D_menu_overlay_800CDC80[0x5C]; // This is really a struct of some kind, until I actually need its internal for match I'm going to leave it as an array
extern struct ui_element bridgeShipBlueprints[9];
extern u16 bridgeShipBlueprintTextureIds[9]; // the loop in bridgeLoadShipBlueprints fills 9 entries (symbol is 0x20 bytes)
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
u32 getControllerNewButtonsPressed(u8);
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
void setVoiceLineLoopFlag(void *);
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
void setupCameraMatrices(void *);
void handleCraftSelectInput(void);
void runScriptedCraftCinematicEvent(f32);
void spawnOrientedEffectWithEasedSpin(void);
void applyPlayerSlotAnimChannelKeyframe(u8, u8, f32);
void tickTimedScreenFadeFloat(f32);
void startSlotLoopAnimWithVoiceSync(f32);
void tickMenuTransitionState(void);
void handleLevelSelectStartConfirm(void);

struct BridgeLight {
    struct BridgeLight *next; /* 0x00 */
    struct BridgeLight *prev; /* 0x04 */
    u8 type;                  /* 0x08 */
    Vec3f dir;                /* 0x0C */
    f32 unk18;                /* 0x18 */
    f32 unk1C;                /* 0x1C */
    f32 unk20;                /* 0x20 */
    Vec3f color;              /* 0x24 */
    f32 unk30;                /* 0x30 */
    f32 unk34;                /* 0x34 */
    u8 pad38[0x20];
}; // size = 0x58

struct BridgeVec3 {
    f32 v[3];
};

struct BridgeDatItem {
    u8 pad00[0x10];
    struct BridgeVec3 pos; /* 0x10 */
    u8 unk1C[0xC];         /* 0x1C */
    f32 unk28;             /* 0x28 */
};

struct BridgeSceneEntry {
    char *name;                 /* 0x00 */
    struct MeshListObj *mesh;   /* 0x04 */
    struct BridgeDatItem *dat;  /* 0x08 */
    struct BridgeVec3 pos;      /* 0x0C */
    void *unk18;                /* 0x18 */
    f32 unk1C;                  /* 0x1C */
}; // size = 0x20

struct BridgeRenderCtxFull {
    struct MeshListNode *head;  /* 0x00 */
    struct BridgeLight *lights; /* 0x04 */
    void *unk8;                 /* 0x08 */
    s32 unkC;                   /* 0x0C */
    s32 unk10;                  /* 0x10 */
    s32 unk14;                  /* 0x14 */
    s32 unk18;                  /* 0x18 */
    s32 unk1C;                  /* 0x1C */
    f32 unk20;                  /* 0x20 */
    f32 unk24;                  /* 0x24 */
    f32 unk28;                  /* 0x28 */
    Mat4x3 unk2C;               /* 0x2C */
}; // size = 0x5C

extern struct BridgeLight D_menu_overlay_800CDB20[4];
extern u8 D_main_bss_80130B62;
extern u32 D_main_bss_8013889C;
extern OSId D_main_bss_80138920;
extern s32 D_menu_overlay_800CDCE0;
extern s32 D_menu_overlay_800CDCE4;
extern void *bridgeDatFilePointer;
extern u8 bridgeMenuDisplayLevel;
extern struct some_texture_context *D_menu_overlay_800CDD70;
extern struct ui_element *D_menu_overlay_800CDD74;
extern struct ui_element *D_menu_overlay_800CDD78;
extern struct ui_element D_menu_overlay_800CDD80;
extern u32 D_menu_overlay_800CDAD0;
extern f32 D_menu_overlay_800CDB18;
char *extractTextBeforeFmtChar(char *);
struct MeshListObj *walkMeshdef0List(char *);

#define gBridgeRenderCtxFull (*(struct BridgeRenderCtxFull *) D_menu_overlay_800CDC80)
#define gBridgeScenes ((struct BridgeSceneEntry *) &D_menu_overlay_800CDCF0)

void initCraftSelectScreen(s32 arg0, s32 arg1, s32 arg2) {
    char buf[0x28];
    struct BridgeLight *light;
    struct BridgeSceneEntry *scene;
    struct BridgeDatItem *dat;
    struct ui_element *elem;
    struct ui_element *copy;
    f32 one;
    u32 i;

    D_menu_overlay_800CDAD0 = arg2;
    if (!(arg1 & arg2)) {
        arg1 = 1;
    }
    bridgeMenuDesiredLevel = 0xFF;
    for (i = 0; i < 19; i++) {
        if (arg1 & (1 << i)) {
            bridgeMenuPreviousLevel = bridgeMenuDisplayLevel = bridgeMenuDesiredLevel = i;
            break;
        }
    }
    one = 1.0f;
    D_menu_overlay_800CDAC7 = 0;
    D_menu_overlay_800CDACC = 0xFFFFFF;
    D_menu_overlay_800CDABB = 0;
    D_menu_overlay_800CDABC = 0;
    D_menu_overlay_800CDAC0 = 0;
    D_menu_overlay_800CDABE = 0;
    D_menu_overlay_800CE6A4 = 0.0f;
    D_menu_overlay_800CE6A8 = 0.0f;
    D_menu_overlay_800CDB04 = one;
    D_menu_overlay_800CDB0C = 2.0f;
    initSpeechSubsystem(0, D_main_bss_80130B62);
    D_menu_overlay_800CDFB0 = NULL;
    D_menu_overlay_800CDABF = 0;
    parseLoadedSndSection(3);
    loadSongAssetByName(D_main_bss_80138920, 5);
    playSimpleAudioCmd(0x74, 0, 0xFD);
    playSimpleAudioCmd(0x7F, 0, 0xFE);
    D_menu_overlay_800CDCE0 = playSongById(3, 5, findAudioChannelById(5), 0);
    D_menu_overlay_800CDCE4 = bsearchFactor5TableByU16Key(0x2B, 0x3C, 0x40);
    D_menu_overlay_800CDAC8 = arg0;
    D_main_bss_8013889C = 0;
    gBridgeRenderCtxFull.lights = D_menu_overlay_800CDB20;
    gBridgeRenderCtxFull.unk10 = 0x200;
    gBridgeRenderCtxFull.unk14 = 0x154;
    gBridgeRenderCtxFull.unk18 = 0x100;
    gBridgeRenderCtxFull.unk1C = 0xAA;
    gBridgeRenderCtxFull.unk8 = NULL;
    gBridgeRenderCtxFull.unkC = 0;
    D_menu_overlay_800CDB14 = D_menu_overlay_800CDB18 = 0.0f;
    gBridgeRenderCtxFull.unk20 = 45.0f;
    gBridgeRenderCtxFull.unk24 = 0.1171875f;
    gBridgeRenderCtxFull.unk28 = 97.65625f;
    clearVec4QuadStruct(gBridgeRenderCtxFull.unk2C);
    setRenderStateFlagByteOne(1);
    setRenderStateFlagByteTwo(1);
    setRenderStateFlagByteThree(0);
    D_menu_overlay_800CDCDC = allocateSlotTable(0x40);
    for (i = 0; i < 4; i++) {
        light = &D_menu_overlay_800CDB20[i];
        if (i != 0) {
            light->prev = &D_menu_overlay_800CDB20[i - 1];
        } else {
            light->prev = NULL;
        }
        if (i < 3) {
            light->next = &D_menu_overlay_800CDB20[i + 1];
        } else {
            light->next = NULL;
        }
        light->type = 1;
        light->dir[0] = 0.0f;
        light->dir[1] = 0.0f;
        light->dir[2] = 0.0f;
        light->unk18 = 0.0f;
        light->unk1C = one;
        light->unk20 = 0.0f;
        light->color[0] = 0.3f;
        light->color[1] = 0.3f;
        light->color[2] = 0.3f;
        light->unk30 = 0.0f;
        light->unk34 = one;
    }
    D_menu_overlay_800CDB20[1].type = 0;
    D_menu_overlay_800CDB20[2].type = 2;
    D_menu_overlay_800CDB20[2].dir[0] = 0.0f;
    D_menu_overlay_800CDB20[2].dir[2] = 0.0f;
    D_menu_overlay_800CDB20[3].type = 2;
    D_menu_overlay_800CDB20[3].dir[0] = 0.0f;
    D_menu_overlay_800CDB20[3].dir[1] = 0.0f;
    D_menu_overlay_800CDB20[3].dir[2] = 0.0f;
    D_menu_overlay_800CDB20[1].color[0] = 0.1f;
    D_menu_overlay_800CDB20[1].color[1] = 0.1f;
    D_menu_overlay_800CDB20[1].color[2] = 0.1f;
    D_menu_overlay_800CDB20[2].color[0] = 1.0f;
    D_menu_overlay_800CDB20[2].color[1] = 1.0f;
    D_menu_overlay_800CDB20[2].color[2] = 1.8f;
    D_menu_overlay_800CDB20[2].dir[1] = -8.0f;
    D_menu_overlay_800CDB20[2].unk30 = 55.0f;
    D_menu_overlay_800CDB20[3].color[0] = 0.8f;
    D_menu_overlay_800CDB20[3].color[1] = 0.8f;
    D_menu_overlay_800CDB20[3].color[2] = 0.8f;
    D_menu_overlay_800CDB20[3].unk30 = 250.0f;
    bridgeDatFilePointer = loadDatFile("frontend/bridge");
    gBridgeScenes[0].name = "+bridge";
    gBridgeScenes[1].name = "-console";
    gBridgeScenes[2].name = "-steps";
    gBridgeScenes[3].name = "-lights";
    initNpcBookkeepingTables();
    load_hmt_and_hob("frontend/bridge/bridge", NULL, 0, 0);
    for (i = 0; i < 4; i++) {
        scene = &gBridgeScenes[i];
        scene->mesh = walkMeshdef0List(extractTextBeforeFmtChar(scene->name));
        clearVec4QuadStruct((void *) ((u8 *) scene->mesh + 0x28));
        applyFlagsToMeshTreeOrList(scene->mesh, NULL, 0x14800000, 0);
        dat = getDatItemByName(bridgeDatFilePointer, scene->name + 1);
        scene->dat = dat;
        scene->pos = dat->pos;
        scene->unk18 = dat->unk1C;
        scene->unk1C = dat->unk28;
    }
    applyFlagsToMeshTreeOrList(gBridgeScenes[0].mesh, NULL, 0x40000, 0);
    loadFontAsset(0);
    loadCharTextureSet((u32) D_menu_overlay_800CDCDC, 0, 10, 0x80);
    loadCharTextureSet((u32) D_menu_overlay_800CDCDC, 2, 2, 0x80);
    loadCharTextureSet((u32) D_menu_overlay_800CDCDC, 6, 1, 0x200);
    setMenuOverlayHeaderState(2, 0x200, 0);
    resetPlayerSlotAllChannels(0, 10);
    resetPlayerSlotAllChannels(2, 10);
    resetPlayerSlotAllChannels(6, 20);
    setPlayerSlotEntryRGB(0, 0, &bridgeWhiteColor);
    setPlayerSlotEntryRGB(0, 1, &bridgeWhiteColor);
    setPlayerSlotEntryRGB(0, 2, &bridgeYellowColor);
    setPlayerSlotEntryRGB(0, 3, &bridgeYellowColor);
    ((void (*)(u8, u8)) printLevelSelectWeaponText)(0, 0);
    D_menu_overlay_800CDFA4 = startPlayerSlotAnimationChannelExt(0, getGameOrFrontText(bridgeMenuDesiredLevel), 0x10, 0, -0x100, 0x75);
    D_menu_overlay_800CDFA8 = startPlayerSlotAnimationChannelExt(0, getGameOrFrontText(0x39), 0x10, 2, -0x100, -0xA3);
    setPlayerSlotEntryRGB(2, 0, &bridgeWhiteColor);
    setPlayerSlotAnimationFlag(2, getGameOrFrontText(0x36), 0, -0x100, 0x97);
    setPlayerSlotEntryRGB(6, 0, &bridgeGreenColor);
    D_menu_overlay_800CDFAC = initPlayerSlotAnimationChannelFull(6, 0x3C, 0, -0x94, -0x5F, 0x96, 1.35f);
    sprintf(buf, "level%d", bridgeMenuDesiredLevel);
    D_menu_overlay_800CDD70 = buildScaledFormatTextElement(buf, 2, 0x40, 0x14, 4, D_main_bss_80138920);
    elem = getStructField0xC(D_menu_overlay_800CDD70);
    copy = &D_menu_overlay_800CDD80;
    D_menu_overlay_800CDD74 = elem;
    D_menu_overlay_800CDD78 = copy;
    elem->flags |= 0x09000003;
    *copy = *elem;
    initMenuWidgetArray();
    bridgeLoadShipBlueprints(D_menu_overlay_800CDCDC);
    ((void (*)(u8)) setupPlayerCraftDisplayAnim)(bridgeMenuDesiredLevel);
    insertLookupEntry(D_menu_overlay_800CDCDC, (struct ui_element_mk2 *) D_menu_overlay_800CDD74, 10);
    insertLookupEntry(D_menu_overlay_800CDCDC, (struct ui_element_mk2 *) D_menu_overlay_800CDD78, 10);
    setLookupEntryField5ByKey(D_menu_overlay_800CDCDC, (struct ui_element_mk2 *) D_menu_overlay_800CDD74, 1);
    setLookupEntryField5ByKey(D_menu_overlay_800CDCDC, (struct ui_element_mk2 *) D_menu_overlay_800CDD78, 1);
    layoutMenuTextRow(D_menu_overlay_800CDCDC, bridgeMenuDesiredLevel);
    initFormatMessageWorker(5);
    bridgeTransitionState = 0;
    bridgeMenuState = 0;
}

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
    if (accumulateShipThrottleCharge(D_menu_overlay_800CDCDC, (void *) &gBridgeRenderCtx, bridgeRotationVelocityMultiplier)) {
        ret = 0xFFFFFE;
        if (D_menu_overlay_800CDACC != 0xFFFFFE) {
            ret = D_menu_overlay_800CDACC;
        }
        return ret;
    }
    return 0xFFFFFF;
}

extern char D_menu_overlay_800CDA90[];
extern u8 D_menu_overlay_800CDAB8;
extern u8 D_menu_overlay_800CDAB9;
extern u8 D_menu_overlay_800CDABA;
extern u8 D_menu_overlay_800CDABD;
extern u8 D_menu_overlay_800CDAC6;
extern f32 D_menu_overlay_800CDAD4;
extern f32 D_menu_overlay_800CDAD8;
extern f32 D_menu_overlay_800CDADC;
extern f32 D_menu_overlay_800CDAE4;
extern f32 D_menu_overlay_800CDAE8;
extern f32 D_menu_overlay_800CDAEC;
extern f32 D_menu_overlay_800CDAF0;
extern f32 D_menu_overlay_800CDAF4;
extern f32 D_menu_overlay_800CDB00;
extern f32 D_menu_overlay_800CDB08;
extern f32 bridgeDisplayFlickerTimer;
extern f32 bridgeRotationAngle;
void releaseSceneObjectMeshTree(void *);
f32 sinf(f32);

void handleCraftSelectInput(void) {
    Mat4x3 mtx;
    u8 msg[8];
    f32 t;
    s32 next;

    bridgeRotationAngle += bridgeRotationVelocityMultiplier * 5.0f;
    if (bridgeRotationAngle >= 360.0f) {
        bridgeRotationAngle -= 360.0f;
    }
    switch (bridgeTransitionState) {
        case 0:
            if (bridgeMenuDisplayLevel != bridgeMenuDesiredLevel) {
                safeLookup3DSoundEntry(bsearchFactor5TableByU16Key(0x2C, 0x51, 0x40), 0);
                D_menu_overlay_800CDB00 = 0.0f;
                bridgeTransitionState = 1;
            }
            break;
        case 1:
            D_menu_overlay_800CDB00 += bridgeRotationVelocityMultiplier * 1.2717f;
            if (D_menu_overlay_800CDB00 > 1.0f) {
                D_menu_overlay_800CDB00 = 1.0f;
            }
            D_menu_overlay_800CDAF0 = 1.0f - quadraticEaseInOut(D_menu_overlay_800CDB00);
            if (D_menu_overlay_800CDB00 >= 1.0f) {
                if (D_menu_overlay_800CDAB9 == 1) {
                    if (!isPlayerShipActive()) {
                        playExitSoundAndToggleScreenMeshes();
                    }
                    bridgeMenuState = 4;
                    D_menu_overlay_800CDACC = bridgeMenuDesiredLevel;
                } else {
                    D_menu_overlay_800CDAC6 = 0;
                    bridgeTransitionState = 2;
                    bridgeMenuDisplayLevel = bridgeMenuDesiredLevel;
                    if (D_menu_overlay_800CDABA == 0) {
                        sprintf(D_menu_overlay_800CDA90, "level%d", bridgeMenuDisplayLevel);
                        enqueueFormatMessage(D_menu_overlay_800CDD70, D_menu_overlay_800CDA90);
                    }
                }
            }
            break;
        case 2:
            if ((u8) pollServiceMessageByte(msg) || D_menu_overlay_800CDABA != 0) {
                if (D_menu_overlay_800CDABA == 0) {
                    layoutMenuTextRow(D_menu_overlay_800CDCDC, bridgeMenuDisplayLevel);
                }
                safeLookup3DSoundEntry(bsearchFactor5TableByU16Key(0x2C, 0x51, 0x40), 0x3000);
                D_menu_overlay_800CDB00 = 0.0f;
                D_menu_overlay_800CDABA = 0;
                bridgeTransitionState = 3;
            }
            break;
        case 3:
            D_menu_overlay_800CDB00 += bridgeRotationVelocityMultiplier * 1.2717f;
            if (D_menu_overlay_800CDB00 > 1.0f) {
                D_menu_overlay_800CDB00 = 1.0f;
            }
            D_menu_overlay_800CDAF0 = t = quadraticEaseInOut(D_menu_overlay_800CDB00);
            if (D_menu_overlay_800CDAB8 == 1) {
                D_menu_overlay_800CDAE4 = quadraticEaseInOut(D_menu_overlay_800CDB00) * -300.0f;
                D_menu_overlay_800CDAFC = t;
                D_menu_overlay_800CDADC = (1.0f - t) * -8.0f + t * -1.6f;
                D_menu_overlay_800CDAD4 = (1.0f - t) * -6.1f + t * -3.6f;
                D_menu_overlay_800CDAD8 = (1.0f - t) * -43.0f + t * -36.5f;
            }
            if (D_menu_overlay_800CDB00 == 1.0f) {
                if (D_menu_overlay_800CDAB8 == 1) {
                    D_menu_overlay_800CDB20[2].next = NULL;
                    applyFlagsToMeshTreeOrList(D_menu_overlay_800CDCF0.unk44, NULL, 0x20000000, 0);
                    applyFlagsToMeshTreeOrList(D_menu_overlay_800CDCF0.unk64, NULL, 0x20000000, 0);
                    releaseSceneObjectMeshTree(D_menu_overlay_800CDCF0.unk44);
                    releaseSceneObjectMeshTree(D_menu_overlay_800CDCF0.unk64);
                    requestViFeatureChange(1);
                    D_menu_overlay_800CDAB8 = 0;
                }
                D_menu_overlay_800CDB00 = 0.0f;
                bridgeMenuState = (D_menu_overlay_800CDAC7 == 1) ? 3 : 2;
                D_menu_overlay_800CDABF = 0;
                bridgeTransitionState = 0;
            }
            break;
    }
    if ((u32) (bridgeMenuState - 2) < 2U && bridgeTransitionState == 0 && D_menu_overlay_800CDAC0 == 0 &&
        ((getControllerNewButtonsPressed(D_menu_overlay_800CDAC8) & 0xF) || D_menu_overlay_800CDABD != 0)) {
        D_menu_overlay_800CDABD = 0;
        if (D_menu_overlay_800CDABB == 0) {
            if (isStructUninitialized(D_menu_overlay_800CDFAC)) {
                D_menu_overlay_800CDABB = 1;
                setMenuOverlayHeaderState(5, 0, 0x128);
                startPlayerSlotAnimationChannelFlagged(D_menu_overlay_800CDFAC, getGameOrFrontText(bridgeMenuDesiredLevel + 0x21), 8);
                setMenuOverlayHeaderState(2, 0x200, 0);
                D_menu_overlay_800CDAC0 = -1;
            }
        } else {
            markStructInitializedOnce(D_menu_overlay_800CDFAC);
            if (D_menu_overlay_800CC700 != -1) {
                stopVoiceByHandleLocked(D_menu_overlay_800CC700);
                D_menu_overlay_800CC700 = -1;
            }
            D_menu_overlay_800CDABC = 1;
            D_menu_overlay_800CDABF = 1;
            D_menu_overlay_800CDB0C = -10.0f;
        }
    }
    switch (bridgeMenuState) {
        case 0:
            D_menu_overlay_800CDAE8 = 0.0f;
            D_menu_overlay_800CDAEC = 0.0f;
            D_menu_overlay_800CDAE4 = 0.0f;
            D_menu_overlay_800CDAB8 = 1;
            D_menu_overlay_800CDAB9 = 0;
            D_menu_overlay_800CDAF0 = 0.0f;
            D_menu_overlay_800CDAF4 = 0.0f;
            D_menu_overlay_800CDAFC = 0.0f;
            bridgeMenuState = 1;
            D_menu_overlay_800CDABA = 0;
            D_menu_overlay_800CDABD = 0;
            bridgeDisplayFlickerTimer = 5.0f;
            D_menu_overlay_800CDADC = -8.0f;
            D_menu_overlay_800CDAD4 = -6.1f;
            D_menu_overlay_800CDAD8 = -43.0f;
            D_menu_overlay_800CDB08 = 0.8f;
            /* fallthrough */
        case 1:
            D_menu_overlay_800CDAE8 += bridgeRotationVelocityMultiplier;
            if (D_menu_overlay_800CDAE8 >= 0.5f) {
                D_menu_overlay_800CDAE8 = 0.0f;
                bridgeMenuState = 2;
                D_menu_overlay_800CDB00 = 0.0f;
                bridgeTransitionState = 3;
                safeLookup3DSoundEntry(bsearchFactor5TableByU16Key(0x2C, 0x51, 0x40), 0x3000);
                D_menu_overlay_800CE6A8 = 1.0f;
            }
            break;
        case 2:
            D_menu_overlay_800CDAE8 += bridgeRotationVelocityMultiplier;
            D_menu_overlay_800CDAEC = D_menu_overlay_800CDAE8 / 5.0f;
            if (D_menu_overlay_800CDAEC >= 0.3f) {
                D_menu_overlay_800CDAEC = 0.3f;
            }
            if (getControllerNewButtonsPressed(D_menu_overlay_800CDAC8) & 0x800200) {
                bridgeMenuPreviousLevel = bridgeMenuDesiredLevel;
                if (bridgeMenuPreviousLevel) {
                    bridgeMenuDesiredLevel = bridgeMenuPreviousLevel - 1;
                }
            levelChanged:
                if (bridgeMenuPreviousLevel != bridgeMenuDesiredLevel) {
                    bsearchFactor5TableByU16Key(0x17, 0x64, 0x40);
                    startPlayerSlotAnimationChannel(D_menu_overlay_800CDFA4, getGameOrFrontText(bridgeMenuDesiredLevel));
                    if (D_menu_overlay_800CDFB0 != NULL) {
                        setVoiceLineLoopFlag(D_menu_overlay_800CDFB0);
                    }
                    D_menu_overlay_800CDB0C = 1.0f;
                    if (D_menu_overlay_800CDABB) {
                        markStructInitializedOnce(D_menu_overlay_800CDFAC);
                        if (D_menu_overlay_800CC700 != -1) {
                            stopVoiceByHandleLocked(D_menu_overlay_800CC700);
                            D_menu_overlay_800CC700 = -1;
                        }
                        D_menu_overlay_800CDABC = 1;
                        D_menu_overlay_800CDABB = 0;
                        D_menu_overlay_800CDABD = 1;
                    }
                }
            } else if (getControllerNewButtonsPressed(D_menu_overlay_800CDAC8) & 0x400100) {
                next = bridgeMenuPreviousLevel = bridgeMenuDesiredLevel;
                next++;
                if ((1 << next) & D_menu_overlay_800CDAD0) {
                    bridgeMenuDesiredLevel = next;
                }
                goto levelChanged;
            } else {
                if ((getControllerNewButtonsPressed(D_menu_overlay_800CDAC8) & 0x9000) &&
                    !isAnimInstanceActive(D_menu_overlay_800CDFA8) && bridgeTransitionState == 0) {
                    if (D_menu_overlay_800CDABB) {
                        markStructInitializedOnce(D_menu_overlay_800CDFAC);
                        if (D_menu_overlay_800CC700 != -1) {
                            stopVoiceByHandleLocked(D_menu_overlay_800CC700);
                            D_menu_overlay_800CC700 = -1;
                        }
                        D_menu_overlay_800CDABB = 0;
                        D_menu_overlay_800CDABC = 1;
                    }
                    bsearchFactor5TableByU16Key(0x18, 0x5F, 0x40);
                    startPlayerSlotAnimationChannel(D_menu_overlay_800CDFA8, getGameOrFrontText(0x3A));
                    ((void (*)(u8, u8)) printLevelSelectWeaponText)(bridgeMenuDesiredLevel, 0);
                    bridgeMenuState = 3;
                    D_menu_overlay_800CDAC7 = 1;
                    D_menu_overlay_800CE6A8 = -1.0f;
                }
                break;
            }
            break;
        case 3:
            if ((getControllerNewButtonsPressed(D_menu_overlay_800CDAC8) & 0x9000) &&
                !isAnimInstanceActive(D_menu_overlay_800CDFA8) && D_menu_overlay_800CDAB9 == 0) {
                if (D_menu_overlay_800CDABB) {
                    markStructInitializedOnce(D_menu_overlay_800CDFAC);
                    if (D_menu_overlay_800CC700 != -1) {
                        stopVoiceByHandleLocked(D_menu_overlay_800CC700);
                        D_menu_overlay_800CC700 = -1;
                    }
                    D_menu_overlay_800CDABB = 0;
                    D_menu_overlay_800CDABC = 1;
                }
                bsearchFactor5TableByU16Key(0x18, 0x5F, 0x40);
                queueAudioVoiceCmd(0, 1000, D_menu_overlay_800CDCE0, 1);
                playSimpleAudioCmd(0, 1000, 0xFE);
                D_menu_overlay_800CDAB9 = 1;
                D_menu_overlay_800CDABA = 1;
                bridgeMenuDisplayLevel = 0xFF;
                bridgeMenuState = 4;
            }
            break;
        case 4:
            break;
    }
    clearVec4QuadStruct(mtx);
    composeRotationMatrixSlot0(mtx, D_menu_overlay_800CDADC);
    addVec3At0x24(mtx, 0.0f, D_menu_overlay_800CDAD4,
                  D_menu_overlay_800CDAD8 + sinf(D_menu_overlay_800CDB14 / 10.0f) * D_menu_overlay_800CDAEC * 0.1f + 0.2f);
    composeRotationMatrixSlot1(mtx, bridgeRotationAngle);
    mat3x3InverseInto(gBridgeRenderCtxFull.unk2C, mtx);
}

f32 sinf(f32);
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
    u32 pbase;
    f32 *src;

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

    /* The target hoists the address of positions[-4] as a loop invariant and adds i * 12 for the negation
     * (positions[i - 4] does not match). It is kept as an integer address so that no pointer outside the
     * array is ever formed; the pointer made from it is always &positions[i - 4]. Assumes 32-bit pointers. */
    for (i = 4, pbase = (u32) positions - 4 * sizeof(Vec3f); i < 7; i++) {
        initVec4TripletFromArgs(bridgeBlueLightHobs[i].mini_meshdef0.mtx, D_menu_overlay_800CDAF0 * 8.0f + 0.1f,
                                D_menu_overlay_800CDAF0 * 8.0f + 0.1f, D_menu_overlay_800CDAF0 * 8.0f + 0.1f);
        composeRotationMatrixSlot1(bridgeBlueLightHobs[i].mini_meshdef0.mtx, angles[i - 4]);
        src = (f32 *) (pbase + i * sizeof(Vec3f));
        dir[0] = -src[0];
        dir[1] = -src[1];
        dir[2] = -src[2];
        vec3Cross(axis, dir, up);
        quatFromAxisAngleSafe(quat, axis, 40.0f);
        composeQuatToMat3x4(bridgeBlueLightHobs[i].mini_meshdef0.mtx, quat);
        addVec3At0x24(bridgeBlueLightHobs[i].mini_meshdef0.mtx, positions[i - 4][0], positions[i - 4][1], positions[i - 4][2]);
        bridgeBlueLightHobs[i].face.vertex_colors[2].a = (u32) (sinf(D_menu_overlay_800CDB18 * 0.125f) * 40.0f + 95.0f);
        bridgeBlueLightHobs[i].mini_meshdef1.unk0C |= 0x20;
        HOB_LIST_PUSH(&bridgeBlueLightHobs[i]);
    }
}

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
        } else if (!isPlayerShipActive()) {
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

void runScriptedCraftCinematicEvent(f32 dt) {
    f32 glow;
    f32 base;
    f32 wave;
    f32 w;
    f32 h;
    f32 a;
    f32 b;
    f32 t;
    f32 b04;
    u32 i;

    D_menu_overlay_800CDD74->rgba.a = 0xD2;
    D_menu_overlay_800CDD78->rgba.a = 0x8C;
    if (bridgeMenuState == 2 || bridgeMenuState == 3) {
        bridgeDisplayFlickerTimer = bridgeDisplayFlickerTimer - dt;
        if (bridgeDisplayFlickerTimer < 0.0f) {
            if (bridgeDisplayFlickerTimer + dt >= 0.0f) {
                bsearchFactor5TableByU16Key(0x2D, 0x50, 0x40);
            }
            D_menu_overlay_800CDD78->rgba.a = (s16) rand() % 63 + 0x50;
            if (bridgeDisplayFlickerTimer < -0.4f) {
                bridgeDisplayFlickerTimer = (rand() & 7) + 2.0f;
            }
        }
    }
    glow = sinf(D_menu_overlay_800CDB18 * 0.125f) * 0.3f + 0.6f;
    if ((bridgeTransitionState == 1 || bridgeTransitionState == 3) && bridgeMenuState != 4) {
        glow *= D_menu_overlay_800CDAF0;
    }
    D_menu_overlay_800CDB20[2].color[2] = glow;
    D_menu_overlay_800CDB20[3].dir[1] = D_menu_overlay_800CDAE4;
    D_menu_overlay_800CDB20[2].color[0] = glow * 0.25f;
    D_menu_overlay_800CDB20[2].color[1] = glow * 0.4f;
    if (bridgeTransitionState != 2 && bridgeMenuState != 4) {
        applyFlagsToMeshTreeOrList(gBridgeScenes[0].mesh, NULL, 0x20, 0x100000);
        applyFlagsToMeshTreeOrList(gBridgeScenes[1].mesh, NULL, 0x20, 0x100000);
        applyFlagsToMeshTreeOrList(gBridgeScenes[2].mesh, NULL, 0x20, 0x100000);
        applyFlagsToMeshTreeOrList(gBridgeScenes[3].mesh, NULL, 0x20, 0x100000);
        D_menu_overlay_800CDB18 += dt * 30.0f;
    } else {
        applyFlagsToMeshTreeOrList(gBridgeScenes[0].mesh, NULL, 0, 0x20);
        applyFlagsToMeshTreeOrList(gBridgeScenes[1].mesh, NULL, 0, 0x20);
        applyFlagsToMeshTreeOrList(gBridgeScenes[2].mesh, NULL, 0, 0x20);
        applyFlagsToMeshTreeOrList(gBridgeScenes[3].mesh, NULL, 0, 0x20);
    }
    wave = sinf(D_menu_overlay_800CDB14 / 3.0f);
    base = (quadraticEaseInOut(D_menu_overlay_800CDAF0) * 0.85f + 0.15f) * 0.9f;
    D_menu_overlay_800CDD74->rgba.r = wave * 24.0f + 200.0f;
    D_menu_overlay_800CDD74->rgba.g = wave * 24.0f + 200.0f;
    D_menu_overlay_800CDD74->rgba.b = wave * 25.0f + 230.0f;
    w = sinf(D_menu_overlay_800CDB14 / 13.0f) * 0.03f + base;
    h = sinf(D_menu_overlay_800CDB14 / 19.0f) * 0.03f + base;
    D_menu_overlay_800CDD74->width_scale = w;
    D_menu_overlay_800CDD74->xpos = w * -160.0f;
    D_menu_overlay_800CDD74->height_scale = h;
    D_menu_overlay_800CDD74->ypos = h * -105.0f - 45.0f;
    if (bridgeDisplayFlickerTimer < 0.0f) {
        w += (rand() & 0xF) / 100.0f;
        h += (rand() & 0xF) / 100.0f;
        wave = (rand() & 0xF) / 15.0f;
    }
    D_menu_overlay_800CDD78->rgba.r = wave * 25.0f + 230.0f;
    D_menu_overlay_800CDD78->rgba.b = wave * 24.0f + 200.0f;
    D_menu_overlay_800CDD78->rgba.g = wave * 24.0f + 200.0f;
    D_menu_overlay_800CDD78->xpos = w * -160.0f + (rand() & 3);
    D_menu_overlay_800CDD78->ypos = h * -105.0f - 45.0f + (rand() & 1);
    D_menu_overlay_800CDD78->width_scale = w;
    D_menu_overlay_800CDD78->height_scale = h;
    if (D_menu_overlay_800CDAC7 == 1) {
        if (D_menu_overlay_800CDB08 > 0.09f) {
            D_menu_overlay_800CDB08 = D_menu_overlay_800CDB08 - dt;
            if (D_menu_overlay_800CDB08 < 0.09f) {
                D_menu_overlay_800CDB08 = 0.09f;
            }
        }
    } else {
        if (D_menu_overlay_800CDB08 < 0.8f) {
            D_menu_overlay_800CDB08 = D_menu_overlay_800CDB08 + dt;
            if (D_menu_overlay_800CDB08 > 0.8f) {
                D_menu_overlay_800CDB08 = 0.8f;
            }
        }
    }
    t = D_menu_overlay_800CDB08;
    D_menu_overlay_800CDD74->rgba.a = D_menu_overlay_800CDD74->rgba.a * D_menu_overlay_800CDAF0 * quadraticEaseInOut(D_menu_overlay_800CDB04) * t;
    D_menu_overlay_800CDD78->rgba.a = D_menu_overlay_800CDD78->rgba.a * D_menu_overlay_800CDAF0 * quadraticEaseInOut(D_menu_overlay_800CDB04) * t;
    b04 = D_menu_overlay_800CDB04;
    {
        // unused max(D_menu_overlay_800CDB08, b04); gcc deletes it, but the block boundary is needed to match
        f32 x = D_menu_overlay_800CDB08;

        if (x < b04) {
            x = b04;
        }
    }
    if (D_menu_overlay_800CDAC7 != 1) {
        wave = 0.0f;
    } else {
        wave = D_menu_overlay_800CDAF0 * 245.0f * b04;
        if (bridgeDisplayFlickerTimer < 0.0f) {
            wave = D_menu_overlay_800CDAF0 * ((s16) rand() % 63 + 0x50);
        }
    }
    for (i = 0; i < 9; i++) {
        if (getAvailablePlayerCraftFlagsIgnoreUnlocks(bridgeMenuDesiredLevel) & (1 << i)) {
            bridgeShipBlueprints[i].rgba.a = wave;
            bridgeShipBlueprints[i].width_scale = w * bridgeShipBlueprintWidthScales[i];
            bridgeShipBlueprints[i].height_scale = h * bridgeShipBlueprintHeightScales[i];
            bridgeShipBlueprints[i].xpos = D_menu_overlay_800CDF80[i].x - (bridgeShipBlueprints[i].width_scale * 64.0f - 64.0f) * 0.5f;
            bridgeShipBlueprints[i].ypos = D_menu_overlay_800CDF80[i].y - (bridgeShipBlueprints[i].height_scale * 64.0f - 64.0f) * 0.5f;
            setLookupEntryField5ByKey(D_menu_overlay_800CDCDC, (struct ui_element_mk2 *) &bridgeShipBlueprints[i], wave != 0.0f);
        }
    }
    a = 1.0f - (D_menu_overlay_800CDB08 - 0.09f) * 1.4084506f;
    if (a < 0.0f) {
        a = 0.0f;
    }
    if (a > 1.0f) {
        a = 1.0f;
    }
    if (bridgeMenuState == 4) {
        a *= D_menu_overlay_800CDAF0;
    }
    b = (D_menu_overlay_800CDB04 - 0.3f) * 1.4285715f;
    if (b < 0.0f) {
        b = 0.0f;
    }
    if (b > 1.0f) {
        b = 1.0f;
    }
    a *= b;
    activateAnimationKeyframe(2, 1, (u8) (a * 255.0f));
}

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

extern u32 D_menu_overlay_800CDAD0;

/* Expanded twice. Matching artifacts: block-scoped locals per copy, and a statement expression for the second pulse. */
#define SLOT_CHANNEL_BLOCK(GET, K0, K1, K2, IDX)                                                         \
    {                                                                                                    \
        struct ui_element_mk2 *p;                                                                        \
        struct ui_element_mk2 *q;                                                                        \
        s32 first;                                                                                       \
        s32 last;                                                                                        \
        u8 a;                                                                                            \
        u8 m;                                                                                            \
                                                                                                         \
        e = GET(D_menu_overlay_800CDFA4);                                                                \
        first = (u16) e->xy_offset_pointer[0].x;                                                         \
        last = (u16) e->xy_offset_pointer[e->texture_count - 1].x;                                       \
        q = (struct ui_element_mk2 *) getPlayerSlotFieldAt34(0, K1);                                     \
        x = first - 0x22;                                                                                \
        y = last + 0x1C;                                                                                 \
        first -= 0x20;                                                                                   \
        q->xy_offset_pointer->x = first;                                                                 \
        q = (struct ui_element_mk2 *) getPlayerSlotFieldAt34(0, K2);                                     \
        q->xy_offset_pointer->x = last + 0x1A;                                                           \
        p = (struct ui_element_mk2 *) getPlayerSlotFieldAt34(0, K0);                                     \
        m = gMissionState.medalPerLevel[IDX];                                                            \
        p->texture_id_pointer[0] = p->texture_id_pointer[1] =                                            \
            findCharEntryAltValueByKey(0, m ? (u8) (m + 1) : -1);                                        \
        p->xy_offset_pointer[0].x = x - 2;                                                               \
        p->xy_offset_pointer[1].x = y - 7;                                                               \
        if (e->rgba.a < 0xFF) {                                                                          \
            a = (u32) (e->rgba.a * arg2);                                                                \
        } else {                                                                                         \
            a = (u32) (arg2 * 254.0f);                                                                   \
        }                                                                                                \
        activateAnimationKeyframe(0, K0, a);                                                             \
        setLookupEntryField5ByKey(D_menu_overlay_800CDCDC, (void *) p, p->texture_id_pointer[0] != 0xFFFF); \
        activateAnimationKeyframe(0, K1,                                                                 \
            showLeft ? (u8) (u32) (a * (sinf(D_menu_overlay_800CDB14 / 9.0f) * 0.5f + 0.5f)) : 0);       \
        activateAnimationKeyframe(0, K2,                                                                 \
            showRight ? ({ f32 t = sinf(D_menu_overlay_800CDB14 / 9.0f) * 0.5f + 0.5f; (u8) (u32) (a * t); }) : 0); \
    }

void applyPlayerSlotAnimChannelKeyframe(u8 arg0, u8 arg1, f32 arg2) {
    struct ui_element_mk2 *e;
    s32 x;
    s32 y;
    u8 showLeft;
    u8 showRight;

    showLeft = arg0 != 0;
    showRight = (D_menu_overlay_800CDAD0 & (1 << (arg0 + 1))) != 0;
    SLOT_CHANNEL_BLOCK(getPlayerAnimChannelEntryByIds, 6, 4, 5, arg0)
    SLOT_CHANNEL_BLOCK(getPlayerAnimChannelEntryReversed, 9, 7, 8, arg1)
}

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
void setVoiceLineLoopFlag(void *);
void releaseSceneObjectMeshTree(void *);
s32 beginSceneRenderFrame(s32);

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

INCLUDE_ASM("asm/nonmatchings/menu_overlay/craft_select_menus", fake_func_800B2628);

const u32 D_menu_overlay_800A5C1C = 0xC4229840;
