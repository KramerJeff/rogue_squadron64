#include "common.h"
#include "main/main_heap.h"
#include "compiler/gcc/string.h"

#include "PR/ultratypes.h"
#include "game_settings.h"
#include "secondary_weapons.h"
#include "textures.h"

#include "main/math_vec_trig.h"
#include "main/texture_loader.h"
#include "main/asset_subchunk_loading.h"
#include "main/font_and_player_anim.h"
#include "main/text_files.h"
#include "main/lookup_tables_asset_load.h"
#include "main/model_projection_helpers.h"
#include "main/speech_playback.h"
#include "main/craft_npc_spawning.h"
#include "main/musyx_synth.h"
#include "main/audio_listener_snd_load.h"
// The header declares hangarInitialize(s32, u8, s32, u8); the definition takes a u8 first parameter
#define hangarInitialize hangarInitialize_hdr
#include "menu_overlay/hangar_scene.h"
#undef hangarInitialize
#include "menu_overlay/format_text_elements.h"
#include "menu_overlay/menu_init_and_unlocks.h"
#include "menu_overlay/menu_voice_lines.h"
#include "main/streamed_voices_3d_audio.h"
#include "main/display_list_builder.h"
#include "main/animation_phase_pools.h"
/* AUDIT: kept local load_hmt_and_hob (u32 third parameter, the header says s16); hide the header copy */
#define load_hmt_and_hob load_hmt_and_hob_hdr
#include "main/mesh_objects.h"
#undef load_hmt_and_hob
#include "main/resource_tracking.h"
#include "main/song_sequencer.h"

// Interim Data externs
extern u8 hangarActiveSecondaryWeaponString;

// Interim BSS externs
extern struct some_ui_list_root *D_menu_overlay_800CD668;
extern char hangarSecondaryWeaponStrings[4][0x30];
extern u8  D_menu_overlay_800CD520[0x20];
extern u8  gAvailableCraftBitsForLevel; // 0x800CD6D0
extern f32 D_menu_overlay_800CD704;
extern f32 D_menu_overlay_800CD708;
extern Vec3f D_menu_overlay_800CD800;
extern Vec3f D_menu_overlay_800CD810;
extern Vec3f D_menu_overlay_800CDA60;
extern Vec3f D_menu_overlay_800CDA70;
extern f32 D_menu_overlay_800CD604;
extern u8 D_menu_overlay_800CDA08[];
extern u8 D_menu_overlay_800CDA10;
extern u8 D_menu_overlay_800CDA11;
extern f32 D_menu_overlay_800CDA14;
extern void *D_menu_overlay_800CDA18;
extern void *gCraftVoiceLineLists[];
extern u8 hangarBaytoMap1Map[];
extern u8 hangarCameraState;
extern u8 hangarDesiredBay;
extern f32 D_menu_overlay_800CD6DC;
u32 getControllerNewButtonsPressed(u8);
void setVoiceLineLoopFlag(void *);

struct HangarModelLink {
    struct HangarModelLink *next;
    struct HangarModelLink *prev;
};

struct HangarModel {
    u8 *unk0;
    void *unk4;
    u8 pad08[4];
    struct HangarModelLink link; // 0x0C
    u8 pad14[0x14];
    u8 unk28[1];
};

struct UnkByteListEntry {
    u8 pad00[0x27];
    u8 unk27;
};

struct UnkByteList {
    u8 pad00[8];
    struct UnkByteListEntry *entries;
    u32 count;
};

struct HangarVec3 {
    f32 v[3];
};

struct HangarNode {
    struct HangarModelLink link;
    u8 pad08[0x14];
    Mat4x3 mtx; // 0x1C
}; // size 0x4C

struct HangarBayDescriptor {
    s32 unk0;
    struct HangarModel *model;
    u8 *unk8;
    struct HangarVec3 pos; // 0x0C
    struct HangarVec3 rot; // 0x18
    struct HangarVec3 vel;     // 0x24
    struct HangarVec3 prevPos; // 0x30
    f32 scale;                 // 0x3C
    union {
        u16 h;
        u32 w;
    } flags; // 0x40
    u8 pad44[4];
    struct HangarNode node; // 0x48
    u8 pad94[0x5C];
    struct UnkByteList entries; // 0xF0
    u8 pad100[0x10C];
    s32 unk20C;
    u8 anchor[0xC]; // 0x210
    f32 timer;      // 0x21C
    f32 period;     // 0x220
    f32 unk224;
    u8 audio[8];    // 0x228
    s32 unk230;
    u8 pad234[0x38];
    u16 soundId;    // 0x26C
    u16 direction;  // 0x26E
    u8 pad270;
    u8 visible;     // 0x271
    u8 pad272;
    u8 unk273;
    u8 pad274[4];
}; // size 0x278

extern struct HangarBayDescriptor *gHangarBayDescriptorArrayPtr;
struct HangarDrawList {
    struct HangarModelLink *head;
    s32 unk4;
    void *unk8;
};

// Hangar model draw list (its type is opaque to gracefulMenuShutdown)
extern struct HangarModelLink *D_menu_overlay_800CD670;
#define HANGAR_DRAW_LIST (*(struct HangarDrawList *)&D_menu_overlay_800CD670)
#define HANGAR_HMT(owner, name) \
    ((struct HangarMaterial *)lookupHmtMaterialByName((struct UnkHmtOwner *)(owner), (u8 *)(name), NULL))

void loadCutsceneAssetsByIndex(u16 index) {

    if ((gHangarBayDescriptorArrayPtr[index].flags.h & 8) ||
        projectModelBoundsToScreen(&D_menu_overlay_800CD670, gHangarBayDescriptorArrayPtr[index].model->unk28, gHangarBayDescriptorArrayPtr[index].model->unk0 + 0x5C,
                                   gHangarBayDescriptorArrayPtr[index].model->unk0 + 0x68, (gHangarBayDescriptorArrayPtr[index].flags.h >> 4) & 1, gHangarBayDescriptorArrayPtr[index].unk0)) {
        gHangarBayDescriptorArrayPtr[index].model->link.next = D_menu_overlay_800CD670;
        if (D_menu_overlay_800CD670 != NULL) {
            gHangarBayDescriptorArrayPtr[index].model->link.next->prev = &gHangarBayDescriptorArrayPtr[index].model->link;
        }
        gHangarBayDescriptorArrayPtr[index].model->link.prev = NULL;
        D_menu_overlay_800CD670 = &gHangarBayDescriptorArrayPtr[index].model->link;
        gHangarBayDescriptorArrayPtr[index].visible = 1;
    } else {
        gHangarBayDescriptorArrayPtr[index].visible = 0;
    }
}

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/hangar_scene", D_menu_overlay_800A5130);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/hangar_scene", strMenuEDread);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/hangar_scene", D_menu_overlay_800A514C);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/hangar_scene", strMenuECalamari);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/hangar_scene", strMenuEBacta);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/hangar_scene", strMenuEVolcano);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/hangar_scene", strMenuEChandrila);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/hangar_scene", strMenuEResearch);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/hangar_scene", strMenuETaloraan);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/hangar_scene", strMenuEKessel);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/hangar_scene", strMenuEKile);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/hangar_scene", strMenuECon);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/hangar_scene", strMenuEJade);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/hangar_scene", strMenuEKasan);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/hangar_scene", strMenuECorellia);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/hangar_scene", strMenuEChorax);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/hangar_scene", strMenuEBarkesh);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/hangar_scene", strMenuETatooine);

// A dat-file item as returned by getDatItemByName / findDatItemInTableByName
struct HangarDatItem {
    u8 pad00[0x10];
    struct HangarVec3 pos; // 0x10
    struct HangarVec3 rot; // 0x1C
    f32 scale;             // 0x28
    u8 pad2C[0x14];
    f32 unk40;             // 0x40
    f32 unk44;             // 0x44
};

// Camera route slots filled from the "camroute_%ld" dat items
struct HangarCamRoute {
    u8 anchor[0xC];        // 0x00
    struct HangarVec3 *pos; // 0x0C
    f32 offset[3];         // 0x10
    f32 unk1C;             // 0x1C
    f32 unk20;             // 0x20
}; // size 0x24

struct HangarCamState {
    s32 unk0;
    struct HangarCamState *prev; // 0x04
    u8 unk8;
    s32 unkC;
    s32 unk10;
    s32 unk14;
    s32 unk18;
    s32 unk1C;
    s32 unk20;
    f32 unk24;
    f32 unk28;
    f32 unk2C;
    s32 unk30;
    s32 unk34;
    u8 pad38[0x20];
}; // size 0x58

struct HangarView {
    struct HangarModelLink *head; // 0x00
    s32 unk4;
    void *unk8;
    s32 unkC;
    s32 unk10;
    s32 unk14;
    s32 unk18;
    s32 unk1C;
    f32 unk20;
    f32 unk24;
    f32 unk28;
    Mat4x3 unk2C;
};
#define HANGAR_VIEW (*(struct HangarView *)&D_menu_overlay_800CD670)

struct ShadowHob;
void hangarInitializeShipShadowHob(struct ShadowHob *hob, u16 texture, u8 *color);
void hangarSetSecondaryWeaponDisplay(u8 arg0, u8 arg1);
void updateHangarBayScene(u8);
extern Vec3f D_menu_overlay_800CC52C[8];
extern enum PlayerCraft dDefaultCraftForLevel[];
extern u32 D_main_bss_8013889C;
extern OSId D_main_bss_80138920;
// load_hmt_and_hob is defined with an s16 third parameter, but this caller passes 0x8000 unextended
void load_hmt_and_hob(char *, void *, u32, u32);

extern s32 D_main_bss_80130B58;
extern u8 D_main_bss_80130B62;
extern u32 D_main_bss_80130B68;
extern u8 D_menu_overlay_800CC3E0[];
extern u8 D_menu_overlay_800CC520[];
extern u8 D_menu_overlay_800CC525;
extern char *D_menu_overlay_800CC59C[];
extern u8 D_menu_overlay_800CC5E8[];
extern f32 D_menu_overlay_800CC5FC[];
extern u8 D_menu_overlay_800CD600;
extern struct HangarCamState D_menu_overlay_800CD610[1];
extern s32 D_menu_overlay_800CD6D8;
extern struct HangarVec3 D_menu_overlay_800CD720[8];
extern struct HangarVec3 D_menu_overlay_800CD780[9];
extern struct HangarCamRoute D_menu_overlay_800CD890[6];
extern u8 D_menu_overlay_800CD968;
extern s32 D_menu_overlay_800CD96C;
extern s32 D_menu_overlay_800CD974;
extern u16 D_menu_overlay_800CDA40;
extern u16 D_menu_overlay_800CDA42;
extern u16 D_menu_overlay_800CDA44;
extern u16 D_menu_overlay_800CDA46;
extern u16 D_menu_overlay_800CDA48;
extern u16 D_menu_overlay_800CDA4A;
extern u16 D_menu_overlay_800CDA4C;
extern u16 D_menu_overlay_800CDA4E;
extern u16 D_menu_overlay_800CDA50;
extern u16 D_menu_overlay_800CDA52;
extern u16 D_menu_overlay_800CDA54;
extern u16 D_menu_overlay_800CDA56;
extern u16 D_menu_overlay_800CDA58;
extern f32 D_menu_overlay_800CD608;
extern f32 D_menu_overlay_800CD6E0;
extern f32 D_menu_overlay_800CDA20[8];
extern struct dat_file_header *hangarDatFilePointer;
extern u8 hangarMilleniumFalconAvailable;
extern u8 hangarNabooStarfighterAvailable;
extern u8 hangarTieInterceptorAvailable;
extern u8 hangarSettledBay;
extern u8 hangarMap1ToCraftIdMap[];
extern u8 gHangarCurrentBayCraft;
extern struct rgba hangarYellowColor;
extern struct rgba hangarWhiteColor;
extern u8 hangarRedColor[4];
extern s32 D_menu_overlay_800CD66C;

static inline char *hangarExtractName(char *s) {
    s32 i = 0;
    s32 j = 1;

    while (s[j] != 0 && s[j] != '#' && s[j] != '*') {
        D_menu_overlay_800CD520[i++] = s[j++];
    }
    D_menu_overlay_800CD520[i] = 0;
    return (char *)D_menu_overlay_800CD520;
}

static inline u16 hangarAddBay(u16 flags, char *name) {
    gHangarBayDescriptorArrayPtr[D_menu_overlay_800CDA40].unk0 = (s32)name;
    gHangarBayDescriptorArrayPtr[D_menu_overlay_800CDA40].flags.h = flags;
    return ++D_menu_overlay_800CDA40;
}

void hangarInitialize(u8 craftBits, u8 craft, s32 arg2, u8 level) {
    char buf[128];
    char *planet;
    s32 n;
    struct HangarDatItem *item;
    struct HangarDatItem *route;
    struct HangarCamState *cam;
    u32 base;
    u32 i;

    if (D_main_bss_80130B58 & 2) {
        D_menu_overlay_800CC525 = 0xB;
        D_menu_overlay_800CC52C[1][0] *= 0.5f;
    }
    D_menu_overlay_800CDA10 = 0;
    for (i = 0; i < 8; i++) {
        D_menu_overlay_800CDA08[i] = 0;
    }
    initSpeechSubsystem(0, D_main_bss_80130B62);
    D_menu_overlay_800CDA18 = NULL;
    gAvailableCraftBitsForLevel = craftBits;
    D_menu_overlay_800CD6D8 = arg2;
    gHangarCurrentBayCraft = 0;
    D_menu_overlay_800CD600 = 0;
    if (craft == CRAFT_TIEINTER) {
        gHangarCurrentBayCraft = 0;
    }
    for (i = 0; i < 8; i++) {
        if (hangarMap1ToCraftIdMap[i + 1] == craft) {
            gHangarCurrentBayCraft = i + 1;
            break;
        }
    }
    for (i = 0; i < 8; i++) {
        if (hangarBaytoMap1Map[i] == gHangarCurrentBayCraft) {
            hangarSettledBay = i;
            hangarDesiredBay = i;
            break;
        }
    }
    hangarMilleniumFalconAvailable = ((u32)getAvailablePlayerCraftFlagsConsiderUnlocks(level) >> 5) & 1;
    hangarTieInterceptorAvailable = ((u32)getAvailablePlayerCraftFlagsConsiderUnlocks(level) >> 6) & 1;
    if ((hangarNabooStarfighterAvailable = (D_main_bss_80130B68 != 0)) && (dDefaultCraftForLevel[level] != CRAFT_SNOWSPEEDER)) {
        D_menu_overlay_800CD6D8 |= 0x100;
    }
    D_main_bss_8013889C = 0;
    D_menu_overlay_800CD608 = 0.0f;
    HANGAR_VIEW.unk10 = 0x200;
    HANGAR_VIEW.unk14 = 0x154;
    HANGAR_VIEW.unk18 = 0x100;
    HANGAR_VIEW.unk1C = 0xAA;
    HANGAR_VIEW.unk4 = 0;
    HANGAR_VIEW.unk8 = NULL;
    HANGAR_VIEW.unkC = 0;
    D_menu_overlay_800CD6E0 = 1.0f;
    HANGAR_VIEW.unk20 = 45.0f;
    HANGAR_VIEW.unk24 = 0.1171875f;
    HANGAR_VIEW.unk28 = 93.75f;
    clearVec4QuadStruct(HANGAR_VIEW.unk2C);
    setRenderStateFlagByteOne(0);
    selectRenderPresetByIndex(1);
    selectSecondaryPresetByIndex(1);
    D_menu_overlay_800CD668 = allocateSlotTable(8);
    for (i = 0; i < 1; i++) {
        cam = &D_menu_overlay_800CD610[i];
        if (i != 0) {
            cam->prev = &D_menu_overlay_800CD610[i - 1];
        } else {
            cam->prev = NULL;
        }
        D_menu_overlay_800CD610[i].unk0 = 0;
        D_menu_overlay_800CD610[i].unk8 = 0;
        D_menu_overlay_800CD610[i].unkC = 0;
        D_menu_overlay_800CD610[i].unk10 = 0;
        D_menu_overlay_800CD610[i].unk14 = 0;
        D_menu_overlay_800CD610[i].unk18 = 0;
        D_menu_overlay_800CD610[i].unk1C = 0;
        D_menu_overlay_800CD610[i].unk20 = 0;
        D_menu_overlay_800CD610[i].unk24 = 0;
        D_menu_overlay_800CD610[i].unk28 = 0;
        D_menu_overlay_800CD610[i].unk2C = 0;
        D_menu_overlay_800CD610[i].unk30 = 0;
        D_menu_overlay_800CD610[i].unk34 = 0;
    }
    D_menu_overlay_800CD610[0].unk8 = 0;
    D_menu_overlay_800CD610[0].unk24 = 3.9f;
    D_menu_overlay_800CD610[0].unk28 = 3.5f;
    D_menu_overlay_800CD610[0].unk2C = 3.1f;
    hangarDatFilePointer = loadDatFile((s32)"frontend/hangar");
    D_menu_overlay_800CDA40 = 0;
    gHangarBayDescriptorArrayPtr = rs_malloc(0x38 * sizeof(struct HangarBayDescriptor), 0);
    D_menu_overlay_800CDA42 = 0x30;
    D_menu_overlay_800CDA50 = D_menu_overlay_800CDA40;
    D_menu_overlay_800CDA46 = hangarAddBay(0xE, "+hangar");
    D_menu_overlay_800CDA58 = hangarAddBay(0x621, "+snowspeeder");
    D_menu_overlay_800CDA46 = hangarAddBay(0x621, "+xwing");
    D_menu_overlay_800CDA46 = hangarAddBay(0x621, "+awing");
    D_menu_overlay_800CDA46 = hangarAddBay(0x621, "+ywing");
    D_menu_overlay_800CDA46 = hangarAddBay(0x621, "+vwing");
    D_menu_overlay_800CDA52 = hangarAddBay(0x221, "+falcon");
    D_menu_overlay_800CDA56 = hangarAddBay(0x421, "+tie_inter");
    D_menu_overlay_800CDA46 = hangarAddBay(0x621, "+koelsch");
    D_menu_overlay_800CDA46 = hangarAddBay(0x180, "-r2d2*1");
    D_menu_overlay_800CDA46 = hangarAddBay(0x180, "-r2d2*2");
    D_menu_overlay_800CDA46 = hangarAddBay(0x1080, "-gt_rprun*1");
    D_menu_overlay_800CDA46 = hangarAddBay(0x1080, "-gt_rprun*2");
    D_menu_overlay_800CDA46 = hangarAddBay(0x1080, "-gt_rprun*3");
    D_menu_overlay_800CDA46 = hangarAddBay(0x1080, "-gt_rprun*4");
    D_menu_overlay_800CDA46 = hangarAddBay(0x1080, "-gt_rprun*5");
    D_menu_overlay_800CDA46 = hangarAddBay(0x1080, "-gt_rprun*6");
    D_menu_overlay_800CDA46 = hangarAddBay(0x1080, "-gt_rprun*7");
    D_menu_overlay_800CDA46 = hangarAddBay(0x42, "-platform#1");
    D_menu_overlay_800CDA46 = hangarAddBay(0x42, "-platform#2");
    D_menu_overlay_800CDA46 = hangarAddBay(0x42, "-platform#3");
    D_menu_overlay_800CDA46 = hangarAddBay(0x42, "-platform#4");
    D_menu_overlay_800CDA46 = hangarAddBay(0x42, "-platform#6");
    D_menu_overlay_800CDA46 = hangarAddBay(2, "-redbox#1");
    D_menu_overlay_800CDA46 = hangarAddBay(2, "-redbox#2");
    D_menu_overlay_800CDA46 = hangarAddBay(2, "-redbox#3");
    D_menu_overlay_800CDA46 = hangarAddBay(2, "-redbox#4");
    D_menu_overlay_800CDA46 = hangarAddBay(2, "-redbox#5");
    D_menu_overlay_800CDA46 = hangarAddBay(2, "-redbox#6");
    D_menu_overlay_800CDA46 = hangarAddBay(2, "-container#1");
    D_menu_overlay_800CDA46 = hangarAddBay(2, "-container#2");
    D_menu_overlay_800CDA46 = hangarAddBay(2, "-container#3");
    D_menu_overlay_800CDA48 = hangarAddBay(2, "-container#4");
    D_menu_overlay_800CDA46 = hangarAddBay(0, "-roof");
    D_menu_overlay_800CDA46 = hangarAddBay(0x16, "-floor_fl");
    D_menu_overlay_800CDA46 = hangarAddBay(0x16, "-floor_fr");
    D_menu_overlay_800CDA46 = hangarAddBay(0x16, "-floor_bl");
    D_menu_overlay_800CDA46 = hangarAddBay(0x16, "-floor_br");
    D_menu_overlay_800CDA46 = hangarAddBay(0x16, "-ceiling");
    D_menu_overlay_800CDA46 = hangarAddBay(0x12, "-int_ceiling");
    D_menu_overlay_800CDA46 = hangarAddBay(0x12, "-int_front");
    D_menu_overlay_800CDA46 = hangarAddBay(0x12, "-int_west");
    D_menu_overlay_800CDA46 = hangarAddBay(0x12, "-int_east");
    D_menu_overlay_800CDA4A = hangarAddBay(0x12, "-int_south");
    D_menu_overlay_800CDA4C = hangarAddBay(0x820, "-transport*1");
    D_menu_overlay_800CDA4E = hangarAddBay(0x820, "-transport*2");
    D_menu_overlay_800CDA54 = hangarAddBay(0x26, "-stars");
    planet = D_menu_overlay_800CC59C[level];
    do {
    } while (0); // needed to match: scheduling barrier between the planet name load and its bay entry
    n = D_menu_overlay_800CDA40;
    gHangarBayDescriptorArrayPtr[n].flags.h = 0x822;
    D_menu_overlay_800CDA40 = n + 1;
    gHangarBayDescriptorArrayPtr[n].unk0 = (s32)planet;
    allocAnimationPhasePool(0x10);
    load_full_header_image("frontend/ref_TM");
    hangarLoadShadows();
    initNpcBookkeepingTables();
    load_hmt_and_hob("frontend/hangar/hangar", NULL, 0, 0);
    load_hmt_and_hob("pl_crafts/snowspeeder", NULL, 0, 0);
    load_hmt_and_hob("pl_crafts/falcon", NULL, 0, 0);
    load_hmt_and_hob((D_main_bss_80130B58 & 2) ? "pl_crafts/rmobil" : "pl_crafts/vwing", NULL, 0, 0);
    load_hmt_and_hob("pl_crafts/xwing", NULL, 0, 0);
    load_hmt_and_hob("pl_crafts/ywing", NULL, 0, 0);
    load_hmt_and_hob("imp_stuff/tieinter", NULL, 0, 0);
    if (hangarNabooStarfighterAvailable) {
        load_hmt_and_hob("pl_crafts/koelsch", (void *)D_main_bss_80130B68, 0x8000, 0);
    }
    load_hmt_and_hob("pl_crafts/awing", NULL, 0, 0);
    if (strlen(D_menu_overlay_800CC59C[level]) != 0) {
        sprintf(buf, "frontend/%s/%s", D_menu_overlay_800CC59C[level] + 1, D_menu_overlay_800CC59C[level] + 1);
        load_hmt_and_hob(buf, NULL, 0, 0);
    } else {
        D_menu_overlay_800CDA42--;
    }
    load_hmt_and_hob("reb_stuff/r_pilot", NULL, 0, 0);
    D_menu_overlay_800CDA44 = loadAssetIntoNewSlot("rp_run", "reb_stuff/r_pilot_anm");
    setPoolEntryPhaseAndMarkActive(D_menu_overlay_800CDA44, 12.0f, 0);
    base = 0;
    for (i = 0; i < D_menu_overlay_800CDA42; i++) {
        u8 c;
        {
            struct HangarBayDescriptor *d = (struct HangarBayDescriptor *)(i * 0x278 + (u32)gHangarBayDescriptorArrayPtr); // needed to match: integer sum (stride 0x278) keeps the offset-first addu
            c = ((char *)d->unk0)[strlen((char *)d->unk0) - 1];
        }
        if (c >= '2' && c <= '9') {
            gHangarBayDescriptorArrayPtr[i].pad270 = 1;
            gHangarBayDescriptorArrayPtr[i].pad274[0] = base;
        } else if (c == '1') {
            base = i;
        }
        gHangarBayDescriptorArrayPtr[i].model = (struct HangarModel *)walkMeshdef0List((u8 *)(
            ((i != D_menu_overlay_800CDA56) || hangarNabooStarfighterAvailable)
                ? hangarExtractName((char *)gHangarBayDescriptorArrayPtr[i].unk0)
                : "xwing"));
        gHangarBayDescriptorArrayPtr[i].model->unk4 = D_menu_overlay_800CC3E0;
        item = (struct HangarDatItem *)(gHangarBayDescriptorArrayPtr[i].unk8 = getDatItemByName(hangarDatFilePointer, (i == D_menu_overlay_800CDA54)
                                                          ? "planet"
                                                          : (char *)gHangarBayDescriptorArrayPtr[i].unk0 + 1));
        gHangarBayDescriptorArrayPtr[i].pos = item->pos;
        gHangarBayDescriptorArrayPtr[i].rot = item->rot;
        gHangarBayDescriptorArrayPtr[i].scale = item->scale;
        gHangarBayDescriptorArrayPtr[i].vel.v[0] = 0.0f;
        gHangarBayDescriptorArrayPtr[i].vel.v[1] = 0.0f;
        gHangarBayDescriptorArrayPtr[i].vel.v[2] = 0.0f;
        if (i == D_menu_overlay_800CDA54) {
            gHangarBayDescriptorArrayPtr[i].pos.v[0] = !D_menu_overlay_800CC5E8[level] ? -18.0f : 18.0f;
            gHangarBayDescriptorArrayPtr[i].pos.v[1] = 22.0f;
            gHangarBayDescriptorArrayPtr[i].pos.v[2] = 55.0f;
            gHangarBayDescriptorArrayPtr[i].scale = D_menu_overlay_800CC5FC[level];
        }
        gHangarBayDescriptorArrayPtr[i].direction = 0;
        sprintf(buf, "%s_route", (char *)gHangarBayDescriptorArrayPtr[i].unk0 + 1);
        route = findDatItemInTableByName(hangarDatFilePointer, (u32 *)gHangarBayDescriptorArrayPtr[i].anchor, buf);
        if (route != NULL) {
            if ((D_main_bss_80130B58 & 2) && (i == 5)) {
                route->pos.v[1] += 0.9f;
            }
            item->pos = route->pos;
            setupActorAnchorTransformType1(gHangarBayDescriptorArrayPtr[i].anchor, &item->pos,
                                           &gHangarBayDescriptorArrayPtr[i].pos,
                                           (struct UnkAnchorTransform *)gHangarBayDescriptorArrayPtr[i].rot.v, 0.0f);
        }
        gHangarBayDescriptorArrayPtr[i].period = (route != NULL) ? route->unk40 : 0.0f;
        gHangarBayDescriptorArrayPtr[i].unk224 = (route != NULL) ? route->unk44 : 1.0f;
        gHangarBayDescriptorArrayPtr[i].timer = 0.0f;
        if (gHangarBayDescriptorArrayPtr[i].flags.h & 4) {
            applyFlagsToMeshTreeOrList((struct UnkMeshTree *)gHangarBayDescriptorArrayPtr[i].model, NULL, 0x40000, 0);
        }
        if (gHangarBayDescriptorArrayPtr[i].flags.h & 2) {
            initVec4TripletFromArgs((void *)gHangarBayDescriptorArrayPtr[i].model->unk28, gHangarBayDescriptorArrayPtr[i].scale,
                                    gHangarBayDescriptorArrayPtr[i].scale, gHangarBayDescriptorArrayPtr[i].scale);
            composeRotationMatrixSlot0((void *)gHangarBayDescriptorArrayPtr[i].model->unk28, gHangarBayDescriptorArrayPtr[i].rot.v[0]);
            composeRotationMatrixSlot1((void *)gHangarBayDescriptorArrayPtr[i].model->unk28, gHangarBayDescriptorArrayPtr[i].rot.v[1]);
            composeRotationMatrixSlot2((void *)gHangarBayDescriptorArrayPtr[i].model->unk28, gHangarBayDescriptorArrayPtr[i].rot.v[2]);
            addVec3At0x24((void *)gHangarBayDescriptorArrayPtr[i].model->unk28, gHangarBayDescriptorArrayPtr[i].pos.v[0],
                          gHangarBayDescriptorArrayPtr[i].pos.v[1], gHangarBayDescriptorArrayPtr[i].pos.v[2]);
        }
        if (gHangarBayDescriptorArrayPtr[i].flags.h & 0xC0) {
            hangarInitializeShipShadowHob((struct ShadowHob *)&gHangarBayDescriptorArrayPtr[i].node,
                                          D_main_bss_8013A528[(gHangarBayDescriptorArrayPtr[i].flags.h & 0x80) ? 10 : 11],
                                          hangarRedColor);
        }
    }
    applyFlagsToMeshTreeOrList((struct UnkMeshTree *)gHangarBayDescriptorArrayPtr[D_menu_overlay_800CDA4A].model, NULL, 0x60000, 0);
    applyFlagsToMeshTreeOrList((struct UnkMeshTree *)gHangarBayDescriptorArrayPtr[D_menu_overlay_800CDA4C].model, NULL, 0x60000, 0);
    if (D_menu_overlay_800CDA42 == 0x30) {
        applyFlagsToMeshTreeOrList((struct UnkMeshTree *)gHangarBayDescriptorArrayPtr[D_menu_overlay_800CDA54].model, NULL, 0x60000, 0);
    }
    for (i = 0; i < 6; i++) {
        sprintf(buf, "camroute_%ld", i);
        {
            struct HangarDatItem *r = findDatItemInTableByName(hangarDatFilePointer, (u32 *)D_menu_overlay_800CD890[i].anchor, buf);
            applyDatItemWorldOffset(&D_menu_overlay_800CD890[i], &(D_menu_overlay_800CD890[i].pos = &r->pos)->v[0], D_menu_overlay_800CD890[i].offset);
            D_menu_overlay_800CD890[i].unk1C = r->unk40;
            D_menu_overlay_800CD890[i].unk20 = r->unk44;
        }
    }
    for (i = 0; i < 9; i++) {
        if (i < 8) {
            sprintf(buf, "camstart_%ld", i);
            D_menu_overlay_800CD720[i] = ((struct HangarDatItem *)getDatItemByName(hangarDatFilePointer, buf))->pos;
        }
        if (i < 9) {
            sprintf(buf, "camwatch_%ld", i);
            D_menu_overlay_800CD780[i] = ((struct HangarDatItem *)getDatItemByName(hangarDatFilePointer, buf))->pos;
        }
    }
    parseLoadedSndSection(3);
    loadSongAssetByName(D_main_bss_80138920, 3);
    loadSongAssetByName(D_main_bss_80138920, 4);
    D_menu_overlay_800CD96C = playSongById(3, 3, (struct SNG_file_header *)findAudioChannelById(3), NULL);
    playSimpleAudioCmd(0x7A, 0xFA, 0xFE);
    playSimpleAudioCmd(0x7A, 0x1964, 0xFD);
    D_menu_overlay_800CD974 = bsearchFactor5TableByU16Key(0x15, 0x50, 0x40);
    for (i = 1; i < 9; i++) {
        switch (hangarMap1ToCraftIdMap[i]) {
            case CRAFT_AWING:
                play3DSoundEvent((struct Unk3DAudioNode *)gHangarBayDescriptorArrayPtr[i].audio,
                                 (struct Unk3DVecCopy *)&gHangarBayDescriptorArrayPtr[i].pos,
                                 (struct Unk3DVecCopy *)&gHangarBayDescriptorArrayPtr[i].vel, 10.0f, 0.7f, 0xF, 0xF, 0x5A, 0);
                gHangarBayDescriptorArrayPtr[i].unk273 = 0x5A;
                break;
            case CRAFT_SNOWSPEEDER:
                play3DSoundEvent((struct Unk3DAudioNode *)gHangarBayDescriptorArrayPtr[i].audio,
                                 (struct Unk3DVecCopy *)&gHangarBayDescriptorArrayPtr[i].pos,
                                 (struct Unk3DVecCopy *)&gHangarBayDescriptorArrayPtr[i].vel, 10.0f, 0.7f, 0xF, 0x13, 0x5A, 0);
                gHangarBayDescriptorArrayPtr[i].unk273 = 0x5A;
                break;
            case CRAFT_VWING:
                play3DSoundEvent((struct Unk3DAudioNode *)gHangarBayDescriptorArrayPtr[i].audio,
                                 (struct Unk3DVecCopy *)&gHangarBayDescriptorArrayPtr[i].pos,
                                 (struct Unk3DVecCopy *)&gHangarBayDescriptorArrayPtr[i].vel, 10.0f, 0.7f, 0xF, 0x12, 0x5A, 0);
                gHangarBayDescriptorArrayPtr[i].unk273 = 0x5A;
                break;
            case CRAFT_XWING:
                play3DSoundEvent((struct Unk3DAudioNode *)gHangarBayDescriptorArrayPtr[i].audio,
                                 (struct Unk3DVecCopy *)&gHangarBayDescriptorArrayPtr[i].pos,
                                 (struct Unk3DVecCopy *)&gHangarBayDescriptorArrayPtr[i].vel, 10.0f, 0.7f, 0xF, 0xE, 0x5A, 0);
                gHangarBayDescriptorArrayPtr[i].unk273 = 0x5A;
                break;
            case CRAFT_YWING:
                play3DSoundEvent((struct Unk3DAudioNode *)gHangarBayDescriptorArrayPtr[i].audio,
                                 (struct Unk3DVecCopy *)&gHangarBayDescriptorArrayPtr[i].pos,
                                 (struct Unk3DVecCopy *)&gHangarBayDescriptorArrayPtr[i].vel, 10.0f, 0.7f, 0xF, 0x11, 0x5A, 0);
                gHangarBayDescriptorArrayPtr[i].unk273 = 0x5A;
                break;
            case CRAFT_FALCON:
                play3DSoundEvent((struct Unk3DAudioNode *)gHangarBayDescriptorArrayPtr[i].audio,
                                 (struct Unk3DVecCopy *)&gHangarBayDescriptorArrayPtr[i].pos,
                                 (struct Unk3DVecCopy *)&gHangarBayDescriptorArrayPtr[i].vel, 10.0f, 0.7f, 0xF, 0x2E, 0x5A, 0);
                gHangarBayDescriptorArrayPtr[i].unk273 = 0x5A;
                break;
            case CRAFT_KOELSCH:
                play3DSoundEvent((struct Unk3DAudioNode *)gHangarBayDescriptorArrayPtr[i].audio,
                                 (struct Unk3DVecCopy *)&gHangarBayDescriptorArrayPtr[i].pos,
                                 (struct Unk3DVecCopy *)&gHangarBayDescriptorArrayPtr[i].vel, 10.0f, 0.7f, 0xF, 0x6F, 0x5A, 0);
                gHangarBayDescriptorArrayPtr[i].unk273 = 0x5A;
                break;
            case CRAFT_TIEINTER:
                play3DSoundEvent((struct Unk3DAudioNode *)gHangarBayDescriptorArrayPtr[i].audio,
                                 (struct Unk3DVecCopy *)&gHangarBayDescriptorArrayPtr[i].pos,
                                 (struct Unk3DVecCopy *)&gHangarBayDescriptorArrayPtr[i].vel, 10.0f, 0.7f, 0xF, 7, 0x5A, 0);
                gHangarBayDescriptorArrayPtr[i].unk273 = 0x5A;
                break;
            case CRAFT_T16:
            default:
                gHangarBayDescriptorArrayPtr[i].unk230 = 0;
                break;
        }
        gHangarBayDescriptorArrayPtr[i].soundId = 0x100;
    }
    D_menu_overlay_800CD968 = 0;
    hangarCameraState = 0;
    updateHangarBayScene(level);
    for (i = 1; i < 9; i++) {
        if (gHangarBayDescriptorArrayPtr[i].flags.h & 0x200) {
            gHangarBayDescriptorArrayPtr[i].unk20C = (s32)allocAndSetupModelInstance(gHangarBayDescriptorArrayPtr[i].model);
        }
        hangarInitializeShipShadowHob((struct ShadowHob *)&gHangarBayDescriptorArrayPtr[i].node,
                                      D_main_bss_8013A528[D_menu_overlay_800CC520[i]], hangarRedColor);
        D_menu_overlay_800CDA20[i - 1] = 0.0f;
    }
    loadFontAsset(0);
    loadCharTextureSet((u32)D_menu_overlay_800CD668, 0, 3, 0x80);
    loadCharTextureSet((u32)D_menu_overlay_800CD668, 2, 3, 0x80);
    resetPlayerSlotAllChannels(0, 0xA);
    resetPlayerSlotAllChannels(2, 0xA);
    setMenuOverlayHeaderState(2, 0x200, 0);
    setPlayerSlotEntryRGB(0, 0, &hangarYellowColor);
    setPlayerSlotEntryRGB(0, 1, &hangarWhiteColor);
    setPlayerSlotEntryRGB(0, 2, &hangarWhiteColor);
    setPlayerSlotAnimationFlag(0, getGameOrFrontText(0x38), 0, -0x100, -0xA3);
    D_menu_overlay_800CD66C = (s32)startPlayerSlotAnimationChannelExt(0, getGameOrFrontText(hangarMap1ToCraftIdMap[gHangarCurrentBayCraft] + 0x18), 0x10, 1, -0x100, 0x75);
    setPlayerSlotEntryRGB(2, 0, &hangarWhiteColor);
    setPlayerSlotAnimationFlag(2, getGameOrFrontText(0x34), 0, -0x100, -0x82);
    hangarSetSecondaryWeaponDisplay(level, hangarMap1ToCraftIdMap[gHangarCurrentBayCraft]);
}

s32 pollControllerInputs(void);
void setNewAndPreviousButtonsPressed(void);
void hangarUpdateSecWeaponIfChanged(u8, u8, f32);
void updateHangarBayScene(u8);
void composeNpcOrientationMatrix(void);
void hangarTickCameraOrbit(void);
extern f32 D_menu_overlay_800CD608;
extern s32 D_menu_overlay_800CD66C;
extern s32 D_menu_overlay_800CD6D4;
extern f32 D_menu_overlay_800CD6E0;
extern u16 D_menu_overlay_800CDA42;
extern u16 D_menu_overlay_800CDA4A;
extern u16 D_menu_overlay_800CDA4C;
extern u16 D_menu_overlay_800CDA54;
extern u8 hangarBaytoCraftNameMap[];

s32 runHangarSelectionFrame(u8 arg0) {
    s32 i;

    D_menu_overlay_800CD604 = advanceWrappingPhaseAccumulator();
    pollControllerInputs();
    setNewAndPreviousButtonsPressed();
    D_menu_overlay_800CD608 += D_menu_overlay_800CD604 * 30.0f;
    waitForPrevFrameDone();
    frameStartReset();
    advancePlayerAnimationPhase(D_menu_overlay_800CD66C, D_menu_overlay_800CD6DC, D_menu_overlay_800CD604);
    activateAnimationKeyframe(0, 0, D_menu_overlay_800CD6DC * 255.0f);
    activateAnimationKeyframe(2, 0, D_menu_overlay_800CD6E0 * D_menu_overlay_800CD6DC * 255.0f);
    if ((D_menu_overlay_800CDA18 != NULL) && (tickMultiPartVoiceLine(D_menu_overlay_800CDA18, D_menu_overlay_800CD604) == 1)) {
        D_menu_overlay_800CDA18 = NULL;
        if (hangarBaytoMap1Map[hangarDesiredBay] != D_menu_overlay_800CDA11) {
            D_menu_overlay_800CDA14 = (D_menu_overlay_800CDA10 != 0) ? 5.0f : 3.0f;
            D_menu_overlay_800CDA10 = 0;
        }
    }
    tickWrappingTimerAccumulatorList(D_menu_overlay_800CD604);
    hangarUpdateSecWeaponIfChanged(arg0, hangarBaytoCraftNameMap[hangarDesiredBay], D_menu_overlay_800CD604);
    updateHangarBayScene(arg0);
    HANGAR_DRAW_LIST.head = NULL;
    HANGAR_DRAW_LIST.unk8 = NULL;
    composeNpcOrientationMatrix();
    loadCutsceneAssetsByIndex(D_menu_overlay_800CDA4A);
    loadCutsceneAssetsByIndex(D_menu_overlay_800CDA4C);
    if (D_menu_overlay_800CDA42 == 0x30) {
        loadCutsceneAssetsByIndex(D_menu_overlay_800CDA54);
    }
    for (i = 0; i < D_menu_overlay_800CDA42; i++) {
        if ((gHangarBayDescriptorArrayPtr[i].flags.w & 0x08040000) == 0x40000) {
            loadCutsceneAssetsByIndex(i);
        }
    }
    setupCameraMatrices((struct CameraSetup *)&HANGAR_DRAW_LIST);
    initRenderStateArrays();
    HANGAR_DRAW_LIST.head = NULL;
    HANGAR_DRAW_LIST.unk8 = rebuildActiveDisplayObjectList(D_menu_overlay_800CD668);
    hangarTickCameraOrbit();
    for (i = 0; i < D_menu_overlay_800CDA42; i++) {
        if ((gHangarBayDescriptorArrayPtr[i].flags.w & 0x08060000) == 0x20000) {
            loadCutsceneAssetsByIndex(i);
        }
    }
    setupCameraMatrices((struct CameraSetup *)&HANGAR_DRAW_LIST);
    drawFrameProfilerBars();
    submitGfxFrame();
    if ((getControllerNewButtonsPressed(gAvailableCraftBitsForLevel) & 0x4000) && !isPlayerShipActive()) {
        playSimpleAudioCmd(0, 0x190, 0xFD);
        playSimpleAudioCmd(0, 0x190, 0xFE);
        D_menu_overlay_800CD6D4 = 0xFFFFFE;
        if (D_menu_overlay_800CDA18 != NULL) {
            setVoiceLineLoopFlag(D_menu_overlay_800CDA18);
        }
        updateTextOverlayLookupEntry(D_menu_overlay_800CD668, &HANGAR_DRAW_LIST, 24.0f);
    }
    if (accumulateShipThrottleCharge(D_menu_overlay_800CD668, &HANGAR_DRAW_LIST, D_menu_overlay_800CD604)) {
        return D_menu_overlay_800CD6D4;
    }
    return 0xFFFFFF;
}

void setByteAcrossEntryList(struct UnkByteList *, u8);
extern u8 D_menu_overlay_800CC518[8];
extern Vec3f D_menu_overlay_800CC52C[8];
extern f32 D_menu_overlay_800CDA20[8];
extern u8 hangarMap1ToCraftIdMap[];
extern u8 hangarNabooStarfighterAvailable;
extern u8 hangarTieInterceptorAvailable;

static inline f32 fabsfAsm(f32 x) { f32 r; __asm__ volatile("abs.s %0,%1" : "=f"(r) : "f"(x)); return r; }

void composeNpcOrientationMatrix(void) {
    struct HangarVec3 pos;
    f32 sp28[2];
    struct HangarBayDescriptor *desc;
    struct HangarNode *node;
    f32 sx;
    f32 sz;
    u8 *bounds;
    u8 bay;
    u8 i;

    for (i = 0; i < 8; i++) {
        bay = D_menu_overlay_800CC518[i];
        { // needed to match: a block-local pointer, not the loop-2 desc (shared pseudo changes regalloc)
            struct HangarBayDescriptor *d = &gHangarBayDescriptorArrayPtr[bay];
            pos = d->pos;
            node = &d->node;
        }
        if (D_menu_overlay_800CDA20[i] != pos.v[1]) {
            setByteAcrossEntryList(&gHangarBayDescriptorArrayPtr[bay].entries, ((pos.v[1] - 26.0f) / 3.3500004f) * 128.0f + 130.0f);
            D_menu_overlay_800CDA20[i] = pos.v[1];
        }
        sx = D_menu_overlay_800CC52C[i][0];
        sz = D_menu_overlay_800CC52C[i][2];
        pos.v[1] = 29.35f;
        initVec4TripletFromArgs(node->mtx, sx, 1.0f, sz);
        composeRotationMatrixSlot2(node->mtx, -gHangarBayDescriptorArrayPtr[bay].rot.v[2]);
        composeRotationMatrixSlot1(node->mtx, gHangarBayDescriptorArrayPtr[bay].rot.v[1] + 180.0f);
        addVec3At0x24(node->mtx, pos.v[0], pos.v[1], pos.v[2]);
        // needed to match: the ?: inside the call makes gcc precompute &D_670 (hoisted into fp)
        if (transformVec3ToNpcLocalWithScale(&D_menu_overlay_800CD670, 0, &pos, (sz < sx) ? sx : sz, sp28) &&
            ((hangarMap1ToCraftIdMap[bay] != 6) || hangarTieInterceptorAvailable) &&
            ((hangarMap1ToCraftIdMap[bay] != 8) || hangarNabooStarfighterAvailable)) {
            node->link.next = D_menu_overlay_800CD670;
            if (D_menu_overlay_800CD670 != NULL) {
                D_menu_overlay_800CD670->prev = &node->link;
            }
            node->link.prev = NULL;
            D_menu_overlay_800CD670 = &node->link;
        }
    }
    for (i = 0; i < D_menu_overlay_800CDA42; i++) {
        if (gHangarBayDescriptorArrayPtr[i].flags.h & 0xC0) {
            pos = gHangarBayDescriptorArrayPtr[i].pos;
            // needed to match: integer sum keeps the offset-first addu
            desc = (struct HangarBayDescriptor *)(i * sizeof(struct HangarBayDescriptor) + (u32)gHangarBayDescriptorArrayPtr);
            bounds = desc->model->unk0;
            sx = fabsfAsm(*(f32 *)(bounds + 0x68) - *(f32 *)(bounds + 0x5C));
            sz = fabsfAsm(*(f32 *)(bounds + 0x70) - *(f32 *)(bounds + 0x64));
            node = &desc->node;
            if (desc->flags.h & 0x100) {
                sx *= 2.5f;
                sz *= 2.5f;
            }
            if (desc->flags.h & 0x1000) {
                sx *= 0.35f;
                sz *= 0.35f;
            }
            initVec4TripletFromArgs(desc->node.mtx, sx, 1.0f, sz);
            composeRotationMatrixSlot0(desc->node.mtx, gHangarBayDescriptorArrayPtr[i].rot.v[0]);
            composeRotationMatrixSlot1(desc->node.mtx, gHangarBayDescriptorArrayPtr[i].rot.v[1]);
            composeRotationMatrixSlot2(desc->node.mtx, gHangarBayDescriptorArrayPtr[i].rot.v[2]);
            addVec3At0x24(desc->node.mtx, pos.v[0], 29.35f, pos.v[2]);
            // needed to match: model->unk0 written twice, not through the bounds local (target loads it into a3)
            if (projectModelBoundsToScreen(&D_menu_overlay_800CD670, desc->node.mtx, gHangarBayDescriptorArrayPtr[i].model->unk0 + 0x5C, gHangarBayDescriptorArrayPtr[i].model->unk0 + 0x68, 0, 0)) {
                desc->node.link.next = D_menu_overlay_800CD670;
                if (D_menu_overlay_800CD670 != NULL) {
                    D_menu_overlay_800CD670->prev = &node->link;
                }
                node->link.prev = NULL;
                D_menu_overlay_800CD670 = &node->link;
            }
        }
    }
}

struct Unk3DListener;
struct HangarSongCmd {
    s32 unk0;
    u8 pad04[0xC];
    s32 unk10;
};
struct HangarMaterialLink {
    u8 pad00[8];
    struct meshdef1 *unk8;
};
struct HangarMaterial {
    u8 pad00[0x10];
    struct HangarMaterialLink *unk10;
};
void evalCubicSplineAtTime(struct HangarCamRoute *, f32, f32 *);
void releaseSceneObjectMeshTree(void *);
void queueAudioVoiceCmd(u8, u16, s32, u8);
s32 beginSceneRenderFrame(s32);
s32 requestViFeatureChange(s32);
void rs_memset(u8 *, u8, u32);
void transformVec3ByMat34(Mat4x3, Vec3f, Vec3f);
void craftSelectionVoiceLineHelper(void);
s32 tickEasedCameraKeyframeBlend(Vec3f, Vec3f, f32);
struct UnkCraftVec3Words;
void initCraftSelectVectors(struct UnkCraftVec3Words *, struct UnkCraftVec3Words *);
void buildPositionAndCallTransformHelper(void *, void *, void *, void *, f32, f32, f32);
f32 sinf(f32);
extern u8 D_main_bss_80130B60;
extern f32 D_menu_overlay_800CC3E8;
extern Vec3f D_menu_overlay_800CC3EC;
extern f32 D_menu_overlay_800CC414[];
extern f32 D_menu_overlay_800CC430[];
extern f32 D_menu_overlay_800CC44C[];
extern struct HangarSongCmd D_menu_overlay_800CC46C;
extern Vec3f D_menu_overlay_800CC494;
extern Vec3f D_menu_overlay_800CC4A0;
extern Vec3f D_menu_overlay_800CC4AC;
extern Mat4x3 D_menu_overlay_800CD69C;
extern u8 D_menu_overlay_800CD6CC;
extern s32 D_menu_overlay_800CD6D4;
extern u8 D_menu_overlay_800CD6E5;
extern u8 D_menu_overlay_800CD6E6;
extern u8 D_menu_overlay_800CD6E9;
extern f32 D_menu_overlay_800CD6EC;
extern f32 D_menu_overlay_800CD6F0;
extern f32 gHangarCameraOrbitAccum;
extern f32 D_menu_overlay_800CD6F8;
extern f32 D_menu_overlay_800CD6FC;
extern f32 D_menu_overlay_800CD700;
extern f32 D_menu_overlay_800CD70C;
extern f32 gHangarCameraOrbitTargetCache;
extern f32 D_menu_overlay_800CD714;
extern struct HangarVec3 D_menu_overlay_800CD774[];
extern Vec3f D_menu_overlay_800CD7F0;
extern Vec3f D_menu_overlay_800CD820;
extern Vec3f D_menu_overlay_800CD830;
extern Vec3f D_menu_overlay_800CD840;
extern Vec3f D_menu_overlay_800CD850;
extern Vec3f D_menu_overlay_800CD860;
extern Vec3f D_menu_overlay_800CD870;
extern Vec3f D_menu_overlay_800CD880;
extern s32 D_menu_overlay_800CD970;
extern struct Unk3DListener D_menu_overlay_800CD980;
extern u16 D_menu_overlay_800CDA58;

#define ABSDIFF(a, b) (((a) < (b)) ? ((b) - (a)) : ((a) - (b)))
#define V3(v) (*(struct HangarVec3 *)(v))
#define HBAY(i) gHangarBayDescriptorArrayPtr[i]
#define HDAT(i) ((struct HangarDatItem *)gHangarBayDescriptorArrayPtr[i].unk8)

// Used by updateHangarBayScene: the anchor copy goes through an inline so the destination
// address is evaluated before the route index (case 5).
static inline void hangarCopyVec3(void *dst, void *src) {
    *(struct HangarVec3 *)dst = *(struct HangarVec3 *)src;
}

void updateHangarBayScene(u8 level) {
    struct HangarVec3 diff;
    struct HangarVec3 dir;
    struct HangarVec3 pos;
    struct HangarVec3 rot;
    Mat4x3 mtx;
    Mat4x3 rotY;
    f32 delta;
    f32 dist;
    f32 speed;
    f32 step;
    f32 prevYaw;
    f32 roll;
    f32 t;
    u8 firstFrame;
    u16 i;
    u8 back;
    u16 render;
    u16 vi;

    rs_memset((u8 *)&rot, 0, sizeof(rot));
    if (hangarCameraState == 2) {
        if ((ABSDIFF(gHangarCameraOrbitAccum, D_menu_overlay_800CC414[hangarDesiredBay]) < 0.0002f) &&
            (ABSDIFF(D_menu_overlay_800CD6F8, D_menu_overlay_800CC430[hangarDesiredBay]) < 0.0002f)) {
            hangarCameraState = 3;
            hangarSettledBay = hangarDesiredBay;
            gHangarCurrentBayCraft = hangarBaytoMap1Map[hangarSettledBay];
            gHangarCameraOrbitTargetCache = HDAT(gHangarCurrentBayCraft)->pos.v[1];
        }
        delta = D_menu_overlay_800CC414[hangarDesiredBay] - gHangarCameraOrbitAccum;
        dist = ABSDIFF(D_menu_overlay_800CC414[hangarDesiredBay], gHangarCameraOrbitAccum);
        if (dist > 0.5f) {
            delta = -delta;
            dist = 1.0f - dist;
        }
        speed = dist + 0.005f;
        if (speed > 0.13f) {
            speed = 0.13f;
        }
        if (delta < 0.0f) {
            speed = -speed;
        }
        if (!(ABSDIFF(D_menu_overlay_800CD6EC, speed) > 0.004f)) {
            step = ABSDIFF(D_menu_overlay_800CD6EC, speed) * 0.5f;
        } else {
            step = 0.004f;
        }
        if (D_menu_overlay_800CD6EC < speed) {
            D_menu_overlay_800CD6EC += step;
        }
        if (speed < D_menu_overlay_800CD6EC) {
            D_menu_overlay_800CD6EC -= step;
        }
        if (ABSDIFF(gHangarCameraOrbitAccum, D_menu_overlay_800CC414[hangarDesiredBay]) < 0.0002f) {
            D_menu_overlay_800CD6EC = 0.0f;
        }
        delta = D_menu_overlay_800CC430[hangarDesiredBay] - D_menu_overlay_800CD6F8;
        dist = ABSDIFF(D_menu_overlay_800CC430[hangarDesiredBay], D_menu_overlay_800CD6F8);
        if (dist > 0.5f) {
            delta = -delta;
            dist = 1.0f - dist;
        }
        speed = dist + 0.005f;
        if (speed > 0.17f) {
            speed = 0.17f;
        }
        if (delta < 0.0f) {
            speed = -speed;
        }
        if (!(ABSDIFF(D_menu_overlay_800CD6F0, speed) > 0.007f)) {
            step = ABSDIFF(D_menu_overlay_800CD6F0, speed) * 0.5f;
        } else {
            step = 0.007f;
        }
        if (D_menu_overlay_800CD6F0 < speed) {
            D_menu_overlay_800CD6F0 += step;
        }
        if (speed < D_menu_overlay_800CD6F0) {
            D_menu_overlay_800CD6F0 -= step;
        }
        if (ABSDIFF(D_menu_overlay_800CD6F8, D_menu_overlay_800CC430[hangarDesiredBay]) < 0.0002f) {
            D_menu_overlay_800CD6F0 = 0.0f;
        }
    }
    firstFrame = 0;
    craftSelectionVoiceLineHelper();
    switch (hangarCameraState) {
        case 0:
            gHangarCameraOrbitAccum = 0.0f;
            hangarCameraState = 1;
            firstFrame = 1;
            D_menu_overlay_800CD6CC = 0;
            D_menu_overlay_800CDA14 = 0.0f;
            D_menu_overlay_800CDA11 = 0;
            D_menu_overlay_800CD6DC = 0.0f;
            D_menu_overlay_800CD6E5 = 0;
            D_menu_overlay_800CD6E6 = 1;
            D_menu_overlay_800CD70C = 3.0f;
            D_menu_overlay_800CC3E8 = 0.5f;
            gHangarCameraOrbitTargetCache = HDAT(gHangarCurrentBayCraft)->pos.v[1];
        case 1:
            gHangarCameraOrbitAccum += D_menu_overlay_800CD604 / 3.0f;
            for (i = 0; i < 8; i++) {
                if (hangarBaytoMap1Map[i] == gHangarCurrentBayCraft) {
                    break;
                }
            }
            if (gHangarCameraOrbitAccum >= 1.0f) {
                hangarDesiredBay = i;
                hangarSettledBay = i;
                D_menu_overlay_800CD6DC = 1.0f;
                gHangarCameraOrbitAccum = D_menu_overlay_800CC414[i];
                hangarCameraState = 3;
                D_menu_overlay_800CD6F8 = D_menu_overlay_800CC430[i];
                break;
            }
            D_menu_overlay_800CD6DC = quadraticEaseInOut(gHangarCameraOrbitAccum);
            evalCubicSplineAtTime(&D_menu_overlay_800CD890[D_menu_overlay_800CD6E6], D_menu_overlay_800CC430[i], D_menu_overlay_800CD800);
            D_menu_overlay_800CD800[0] += D_menu_overlay_800CD890[D_menu_overlay_800CD6E6].pos->v[0];
            D_menu_overlay_800CD800[1] += D_menu_overlay_800CD890[D_menu_overlay_800CD6E6].pos->v[1];
            D_menu_overlay_800CD800[2] += D_menu_overlay_800CD890[D_menu_overlay_800CD6E6].pos->v[2];
            evalCubicSplineAtTime(&D_menu_overlay_800CD890[D_menu_overlay_800CD6E5], D_menu_overlay_800CC414[i], D_menu_overlay_800CD810);
            D_menu_overlay_800CD810[0] += D_menu_overlay_800CD890[D_menu_overlay_800CD6E5].pos->v[0];
            D_menu_overlay_800CD810[1] += D_menu_overlay_800CD890[D_menu_overlay_800CD6E5].pos->v[1];
            D_menu_overlay_800CD810[2] += D_menu_overlay_800CD890[D_menu_overlay_800CD6E5].pos->v[2];
            if (hangarCameraState != 3) {
                lerpVec3(D_menu_overlay_800CD810, (f32 *)&((struct HangarVec3 *)&D_menu_overlay_800CD714)[gHangarCurrentBayCraft],
                         D_menu_overlay_800CD810, quadraticEaseInOut(gHangarCameraOrbitAccum));
            }
            break;
        case 2:
            gHangarCameraOrbitAccum += D_menu_overlay_800CD6EC * D_menu_overlay_800CD604;
            D_menu_overlay_800CD6F8 += D_menu_overlay_800CD6F0 * D_menu_overlay_800CD604;
            if (gHangarCameraOrbitAccum < 0.0f) {
                gHangarCameraOrbitAccum += 1.0f;
            }
            if (gHangarCameraOrbitAccum >= 1.0f) {
                gHangarCameraOrbitAccum -= 1.0f;
            }
            if (D_menu_overlay_800CD6F8 < 0.0f) {
                D_menu_overlay_800CD6F8 += 1.0f;
            }
            if (D_menu_overlay_800CD6F8 >= 1.0f) {
                D_menu_overlay_800CD6F8 -= 1.0f;
            }
            evalCubicSplineAtTime(&D_menu_overlay_800CD890[D_menu_overlay_800CD6E6], D_menu_overlay_800CD6F8, D_menu_overlay_800CD800);
            D_menu_overlay_800CD800[0] += D_menu_overlay_800CD890[D_menu_overlay_800CD6E6].pos->v[0];
            D_menu_overlay_800CD800[1] += D_menu_overlay_800CD890[D_menu_overlay_800CD6E6].pos->v[1];
            D_menu_overlay_800CD800[2] += D_menu_overlay_800CD890[D_menu_overlay_800CD6E6].pos->v[2];
            evalCubicSplineAtTime(&D_menu_overlay_800CD890[D_menu_overlay_800CD6E5], gHangarCameraOrbitAccum, D_menu_overlay_800CD810);
            D_menu_overlay_800CD810[0] += D_menu_overlay_800CD890[D_menu_overlay_800CD6E5].pos->v[0];
            D_menu_overlay_800CD810[1] += D_menu_overlay_800CD890[D_menu_overlay_800CD6E5].pos->v[1];
            D_menu_overlay_800CD810[2] += D_menu_overlay_800CD890[D_menu_overlay_800CD6E5].pos->v[2];
        case 3:
            D_menu_overlay_800CD6E0 += (hangarMap1ToCraftIdMap[gHangarCurrentBayCraft] == 8) ? D_menu_overlay_800CD604 * -1.0f : D_menu_overlay_800CD604;
            if (D_menu_overlay_800CD6E0 > 1.0f) {
                D_menu_overlay_800CD6E0 = 1.0f;
            }
            if (D_menu_overlay_800CD6E0 < 0.0f) {
                D_menu_overlay_800CD6E0 = 0.0f;
            }
            if ((hangarCameraState == 3) && (D_menu_overlay_800CD6CC != 0)) {
                goto startSelect;
            }
            if (D_menu_overlay_800CD6CC != 0) {
                break;
            }
            if (getControllerNewButtonsPressed(gAvailableCraftBitsForLevel) & 0x9000) {
                if (!(D_menu_overlay_800CD6D8 & (1 << hangarBaytoCraftNameMap[hangarDesiredBay]))) {
                    bsearchFactor5TableByU16Key(0x19, 0x5F, 0x40);
                } else if (hangarCameraState == 3) {
                select:
                    bsearchFactor5TableByU16Key(0x18, 0x5F, 0x40);
                startSelect:
                    initCraftSelectVectors((struct UnkCraftVec3Words *)D_menu_overlay_800CD810, (struct UnkCraftVec3Words *)D_menu_overlay_800CD800);
                    D_menu_overlay_800CD714 = 0.0f;
                    applyFlagsToMeshTreeOrList((struct UnkMeshTree *)HBAY(D_menu_overlay_800CDA58).model, NULL, 0x10000000, 0x20000000);
                    hangarCameraState = 5;
                    if (D_menu_overlay_800CDA18 != NULL) {
                        setVoiceLineLoopFlag(D_menu_overlay_800CDA18);
                    }
                    D_menu_overlay_800CC46C.unk0 = D_menu_overlay_800CD96C;
                    D_menu_overlay_800CC46C.unk10 = findAudioChannelById(4);
                    playSongIfMusyXActive((struct SongCmd *)&D_menu_overlay_800CC46C, &D_menu_overlay_800CD970);
                    if (D_main_bss_80130B60 >= 0x6F) {
                        stopVoiceByHandleLocked(D_menu_overlay_800CD974);
                    }
                    for (i = 1; i < 9; i++) {
                        if ((HBAY(i).unk230 != 0) && (i != gHangarCurrentBayCraft)) {
                            factor5RemoveListNode((struct factor5_list_node *)HBAY(i).audio);
                        }
                    }
                } else {
                    bsearchFactor5TableByU16Key(0x18, 0x5F, 0x40);
                    D_menu_overlay_800CD6CC = 1;
                }
            }
            if (D_menu_overlay_800CD6CC != 0) {
                break;
            }
            if (getControllerNewButtonsPressed(gAvailableCraftBitsForLevel) & 0x800200) {
                do {
                    hangarDesiredBay = (hangarDesiredBay == 6) ? 0 : hangarDesiredBay + 1;
                } while (((hangarBaytoCraftNameMap[hangarDesiredBay] == 5) && !hangarMilleniumFalconAvailable) ||
                         ((hangarBaytoCraftNameMap[hangarDesiredBay] == 8) && !hangarNabooStarfighterAvailable));
                goto moveSound;
            } else if (getControllerNewButtonsPressed(gAvailableCraftBitsForLevel) & 0x400100) {
                do {
                    hangarDesiredBay = (hangarDesiredBay == 0) ? 6 : hangarDesiredBay - 1;
                } while (((hangarBaytoCraftNameMap[hangarDesiredBay] == 5) && !hangarMilleniumFalconAvailable) ||
                         ((hangarBaytoCraftNameMap[hangarDesiredBay] == 8) && !hangarNabooStarfighterAvailable));
            moveSound:
                bsearchFactor5TableByU16Key(0x17, 0x64, 0x40);
            setState2:
                hangarCameraState = 2;
                D_menu_overlay_800CDA14 = 0.0f;
                startPlayerSlotAnimationChannel((struct AnimPhaseState *)D_menu_overlay_800CD66C,
                                                getGameOrFrontText(hangarBaytoCraftNameMap[hangarDesiredBay] + 0x18));
            } else if (getControllerNewButtonsPressed(gAvailableCraftBitsForLevel) & 0x200800) {
                if ((hangarBaytoCraftNameMap[hangarSettledBay] == 5) && hangarTieInterceptorAvailable) {
                    V3(D_menu_overlay_800CD870) = V3(D_menu_overlay_800CD810);
                    V3(D_menu_overlay_800CD880) = V3(D_menu_overlay_800CD800);
                    D_menu_overlay_800CD6E9 = hangarSettledBay;
                    evalCubicSplineAtTime(&D_menu_overlay_800CD890[4], 0.0f, D_menu_overlay_800CD850);
                    D_menu_overlay_800CD850[0] += D_menu_overlay_800CD890[4].pos->v[0];
                    D_menu_overlay_800CD850[1] += D_menu_overlay_800CD890[4].pos->v[1];
                    D_menu_overlay_800CD850[2] += D_menu_overlay_800CD890[4].pos->v[2];
                    evalCubicSplineAtTime(&D_menu_overlay_800CD890[5], 0.0f, D_menu_overlay_800CD860);
                    D_menu_overlay_800CD860[0] += D_menu_overlay_800CD890[5].pos->v[0];
                    D_menu_overlay_800CD860[1] += D_menu_overlay_800CD890[5].pos->v[1];
                    D_menu_overlay_800CD860[2] += D_menu_overlay_800CD890[5].pos->v[2];
                    bsearchFactor5TableByU16Key(0x17, 0x64, 0x40);
                    hangarDesiredBay = 7;
                    hangarSettledBay = 7;
                    D_menu_overlay_800CD6FC = 0.0f;
                    D_menu_overlay_800CD700 = 1.0f;
                    initCraftSelectVectors((struct UnkCraftVec3Words *)D_menu_overlay_800CD810, (struct UnkCraftVec3Words *)D_menu_overlay_800CD800);
                    if (D_menu_overlay_800CDA18 != NULL) {
                        D_menu_overlay_800CDA11 = hangarBaytoMap1Map[6];
                        setVoiceLineLoopFlag(D_menu_overlay_800CDA18);
                    }
                    hangarCameraState = 4;
                    D_menu_overlay_800CDA14 = 9.0f;
                }
            }
            break;
        case 4:
            back = 0;
            if ((D_menu_overlay_800CD700 < 0.0f) && (D_menu_overlay_800CD6FC == 0.0f)) {
                back = 1;
            }
            if ((u8)tickEasedCameraKeyframeBlend(!back ? D_menu_overlay_800CD850 : D_menu_overlay_800CD870,
                                                 !back ? D_menu_overlay_800CD860 : D_menu_overlay_800CD880,
                                                 D_menu_overlay_800CD604 * 3.5f)) {
                f32 e = quadraticEaseInOut(D_menu_overlay_800CD6FC); // block-local (set once): orders mov.s $f20 after move a0,s1
                evalCubicSplineAtTime(&D_menu_overlay_800CD890[4], e, D_menu_overlay_800CD850);
                D_menu_overlay_800CD850[0] += D_menu_overlay_800CD890[4].pos->v[0];
                D_menu_overlay_800CD850[1] += D_menu_overlay_800CD890[4].pos->v[1];
                D_menu_overlay_800CD850[2] += D_menu_overlay_800CD890[4].pos->v[2];
                evalCubicSplineAtTime(&D_menu_overlay_800CD890[5], e, D_menu_overlay_800CD860);
                D_menu_overlay_800CD860[0] += D_menu_overlay_800CD890[5].pos->v[0];
                D_menu_overlay_800CD860[1] += D_menu_overlay_800CD890[5].pos->v[1];
                D_menu_overlay_800CD860[2] += D_menu_overlay_800CD890[5].pos->v[2];
                if (D_menu_overlay_800CD700 > 0.0f) {
                    if (D_menu_overlay_800CD6FC < 1.0f) {
                        D_menu_overlay_800CD6FC += D_menu_overlay_800CD604 / 5.0f;
                        if (D_menu_overlay_800CD6FC > 1.0f) {
                            D_menu_overlay_800CD6FC = 1.0f;
                            startPlayerSlotAnimationChannel((struct AnimPhaseState *)D_menu_overlay_800CD66C, getGameOrFrontText(0x1E));
                            gHangarCurrentBayCraft = 7;
                            gHangarCameraOrbitTargetCache = HDAT(7)->pos.v[1];
                            D_menu_overlay_800CDA14 = 4.0f;
                        }
                    } else if (getControllerNewButtonsPressed(gAvailableCraftBitsForLevel) & 0x9000) {
                        goto select;
                    } else if (getControllerNewButtonsPressed(gAvailableCraftBitsForLevel) & 0x100400) {
                        bsearchFactor5TableByU16Key(0x17, 0x64, 0x40);
                        D_menu_overlay_800CD700 = -1.0f;
                    }
                } else if (D_menu_overlay_800CD6FC == 0.0f) {
                    hangarDesiredBay = D_menu_overlay_800CD6E9;
                    hangarSettledBay = D_menu_overlay_800CD6E9;
                    goto setState2;
                } else {
                    D_menu_overlay_800CD6FC -= D_menu_overlay_800CD604 / 5.0f;
                    if (D_menu_overlay_800CD6FC < 0.0f) {
                        D_menu_overlay_800CD6FC = 0.0f;
                        initCraftSelectVectors((struct UnkCraftVec3Words *)D_menu_overlay_800CD810, (struct UnkCraftVec3Words *)D_menu_overlay_800CD800);
                    }
                }
            }
            break;
        case 5:
            if (getControllerNewButtonsPressed(gAvailableCraftBitsForLevel) & 0x9000) {
            launch:
                if (!isPlayerShipActive()) {
                    D_menu_overlay_800CD6D4 = hangarMap1ToCraftIdMap[gHangarCurrentBayCraft];
                    updateTextOverlayLookupEntry(D_menu_overlay_800CD668, (struct TextOverlayDims *)&D_menu_overlay_800CD670, 24.0f);
                    queueAudioVoiceCmd(0, 0x15E, D_menu_overlay_800CD970, 1);
                    playSimpleAudioCmd(0, 0x15E, 0xFE);
                    hangarCameraState = 8;
                    break;
                }
            }
            if (D_menu_overlay_800CD6DC > 0.0f) {
                D_menu_overlay_800CD6DC -= D_menu_overlay_800CD604 * 200.0f / 255.0f;
                if (D_menu_overlay_800CD6DC <= 0.0f) {
                    D_menu_overlay_800CD6DC = 0.0f;
                }
            }
            if (hangarMap1ToCraftIdMap[gHangarCurrentBayCraft] == 6) {
                lerpVec3(D_menu_overlay_800CD7F0, (f32 *)&D_menu_overlay_800CD774[gHangarCurrentBayCraft], (f32 *)&D_menu_overlay_800CD774[9],
                         quadraticEaseInOut(HBAY(gHangarCurrentBayCraft).timer / HBAY(gHangarCurrentBayCraft).period));
            } else {
                V3(D_menu_overlay_800CD7F0) = D_menu_overlay_800CD780[gHangarCurrentBayCraft - 1];
            }
            tickEasedCameraKeyframeBlend(D_menu_overlay_800CD7F0, HBAY(gHangarCurrentBayCraft).pos.v, D_menu_overlay_800CD604);
            D_menu_overlay_800CD714 += D_menu_overlay_800CD604 / 3.4953814f;
            if (D_menu_overlay_800CD714 > 1.0f) {
                D_menu_overlay_800CD714 = 1.0f;
            }
            if (HDAT(gHangarCurrentBayCraft)->pos.v[1] != 26.0f) {
                HDAT(gHangarCurrentBayCraft)->pos.v[1] =
                    quadraticEaseInOut(1.0f - D_menu_overlay_800CD714) * (gHangarCameraOrbitTargetCache - 26.0f) + 26.0f;
                HBAY(gHangarCurrentBayCraft).soundId = D_menu_overlay_800CD714 * 12032.0f + 256.0f;
            }
            if (HBAY(gHangarCurrentBayCraft).timer < HBAY(gHangarCurrentBayCraft).period) {
                if (HDAT(gHangarCurrentBayCraft)->pos.v[1] < 26.5f) {
                    HBAY(gHangarCurrentBayCraft).timer += D_menu_overlay_800CD604 * 4.5f;
                }
                t = HBAY(gHangarCurrentBayCraft).timer / HBAY(gHangarCurrentBayCraft).period;
                t = (t > 1.0f) ? 1.0f : quadraticEaseInOut(t);
                {
                    struct HangarBayDescriptor *d = &HBAY(gHangarCurrentBayCraft);
                    buildPositionAndCallTransformHelper(d->anchor, d->unk8 + 0x10, &d->pos, d->rot.v, d->unk224, d->scale, t);
                }
                if (t == 1.0f) {
                    u8 *tbl;
                    u8 *lp;
                    struct HangarCamRoute *rb;
                    struct HangarBayDescriptor *d;
                    struct HangarCamRoute *r;
                    s32 k;
                    D_menu_overlay_800CD714 = 0.0f;
                    tbl = D_menu_overlay_800CC5E8;
                    lp = &tbl[level];
                    // Integer address arithmetic (not &HBAY(...)): it puts the scaled index first in the
                    // addu, as in the target.
                    d = (struct HangarBayDescriptor *)(gHangarCurrentBayCraft * sizeof(struct HangarBayDescriptor) + (u32)gHangarBayDescriptorArrayPtr);
                    rb = D_menu_overlay_800CD890;
                    k = *lp + 2;
                    r = &rb[k];
                    hangarCopyVec3(d->anchor, r->anchor);
                    HDAT(gHangarCurrentBayCraft)->pos = *r->pos;
                    V3(D_menu_overlay_800CD830) = HBAY(gHangarCurrentBayCraft).pos;
                    V3(D_menu_overlay_800CD840) = HBAY(gHangarCurrentBayCraft).rot;
                    if (D_menu_overlay_800CD840[1] < -180.0f) {
                        D_menu_overlay_800CD840[1] += 360.0f;
                    }
                    if (D_menu_overlay_800CD840[1] > 180.0f) {
                        D_menu_overlay_800CD840[1] -= 360.0f;
                    }
                    hangarCameraState = 6;
                }
            }
            break;
        case 6:
            if (getControllerNewButtonsPressed(gAvailableCraftBitsForLevel) & 0x9000) {
                goto launch;
            }
            D_menu_overlay_800CD714 += D_menu_overlay_800CD604 * D_menu_overlay_800CC44C[gHangarCurrentBayCraft - 1];
            if (D_menu_overlay_800CD714 > 1.0f) {
                D_menu_overlay_800CD714 = 1.0f;
            }
            setupActorAnchorTransformType1(HBAY(gHangarCurrentBayCraft).anchor, HBAY(gHangarCurrentBayCraft).unk8 + 0x10, &pos,
                                           (struct UnkAnchorTransform *)&rot, 0.0f);
            lerpVec3(HBAY(gHangarCurrentBayCraft).pos.v, D_menu_overlay_800CD830, pos.v, quadraticEaseInOut(D_menu_overlay_800CD714));
            lerpVec3(HBAY(gHangarCurrentBayCraft).rot.v, D_menu_overlay_800CD840, rot.v, quadraticEaseInOut(D_menu_overlay_800CD714));
            if (D_menu_overlay_800CD714 == 1.0f) {
                D_menu_overlay_800CD714 = 0.0f;
                hangarCameraState = 7;
            }
            V3(D_menu_overlay_800CD800) = HBAY(gHangarCurrentBayCraft).pos;
            break;
        case 7:
            if (getControllerNewButtonsPressed(gAvailableCraftBitsForLevel) & 0x9000) {
                goto launch;
            }
            D_menu_overlay_800CD714 += D_menu_overlay_800CD604 / 4.2129f;
            if (D_menu_overlay_800CD714 > 1.0f) {
                D_menu_overlay_800CD714 = 1.0f;
            }
            if ((D_menu_overlay_800CD714 > 0.95f) && !isPlayerShipActive()) {
                D_menu_overlay_800CD6D4 = hangarMap1ToCraftIdMap[gHangarCurrentBayCraft];
                updateTextOverlayLookupEntry(D_menu_overlay_800CD668, (struct TextOverlayDims *)&D_menu_overlay_800CD670, 24.0f);
                queueAudioVoiceCmd(0, 0x190, D_menu_overlay_800CD970, 1);
                playSimpleAudioCmd(0, 0x190, 0xFE);
            }
            if (D_menu_overlay_800CC3E8 < 3.0f) {
                D_menu_overlay_800CC3E8 += D_menu_overlay_800CD604 / 3.0f;
            }
            D_menu_overlay_800CD70C = 8.0f;
            D_menu_overlay_800CD810[0] = D_menu_overlay_800CD7F0[0];
            D_menu_overlay_800CD810[1] = D_menu_overlay_800CD7F0[1] + quadraticEaseInOut(D_menu_overlay_800CD714);
            D_menu_overlay_800CD810[2] = D_menu_overlay_800CD7F0[2] + quadraticEaseInOut(D_menu_overlay_800CD714);
            V3(D_menu_overlay_800CD800) = HBAY(gHangarCurrentBayCraft).pos;
            buildPositionAndCallTransformHelper(HBAY(gHangarCurrentBayCraft).anchor, HBAY(gHangarCurrentBayCraft).unk8 + 0x10,
                                                &HBAY(gHangarCurrentBayCraft).pos, HBAY(gHangarCurrentBayCraft).rot.v,
                                                HBAY(gHangarCurrentBayCraft).unk224, HBAY(gHangarCurrentBayCraft).scale,
                                                2.0f * quadraticEaseInOut(D_menu_overlay_800CD714 * 0.5f));
            break;
        case 8:
            break;
    }
    diff.v[0] = D_menu_overlay_800CD800[0] - D_menu_overlay_800CD810[0];
    diff.v[1] = D_menu_overlay_800CD800[1] - D_menu_overlay_800CD810[1];
    diff.v[2] = D_menu_overlay_800CD800[2] - D_menu_overlay_800CD810[2];
    dir = diff;
    dir.v[1] = 0.0f;
    prevYaw = D_menu_overlay_800CD820[1];
    normalize_vector(dir.v);
    if ((dir.v[0] < 0.0f) && (dir.v[2] < 0.0f)) {
        D_menu_overlay_800CD820[1] = fabsfAsm(sinfApprox(-dir.v[0]) * 57.29578f) - 180.0f;
    }
    if ((dir.v[0] >= 0.0f) && (dir.v[2] < 0.0f)) {
        D_menu_overlay_800CD820[1] = -fabsfAsm(sinfApprox(dir.v[0]) * 57.29578f) - 180.0f;
    }
    if ((dir.v[0] < 0.0f) && (dir.v[2] >= 0.0f)) {
        D_menu_overlay_800CD820[1] = -fabsfAsm(sinfApprox(-dir.v[0]) * 57.29578f);
    }
    if ((dir.v[0] >= 0.0f) && (dir.v[2] >= 0.0f)) {
        D_menu_overlay_800CD820[1] = fabsfAsm(sinfApprox(dir.v[0]) * 57.29578f);
    }
    if (D_menu_overlay_800CD820[1] < 0.0f) {
        D_menu_overlay_800CD820[1] += 360.0f;
    }
    buildRotationMatrixSlot1(rotY, -D_menu_overlay_800CD820[1]);
    transformVec3ByMat34(rotY, diff.v, dir.v);
    dir.v[0] = 0.0f;
    normalize_vector(dir.v);
    if ((dir.v[1] < 0.0f) && (dir.v[2] < 0.0f)) {
        D_menu_overlay_800CD820[0] = fabsfAsm(sinfApprox(-dir.v[2]) * 57.29578f) - 270.0f;
    }
    if ((dir.v[1] >= 0.0f) && (dir.v[2] < 0.0f)) {
        D_menu_overlay_800CD820[0] = -fabsfAsm(sinfApprox(-dir.v[2]) * 57.29578f) - 90.0f;
    }
    if ((dir.v[1] < 0.0f) && (dir.v[2] >= 0.0f)) {
        D_menu_overlay_800CD820[0] = -fabsfAsm(sinfApprox(dir.v[2]) * 57.29578f) - 270.0f;
    }
    if ((dir.v[1] >= 0.0f) && (dir.v[2] >= 0.0f)) {
        D_menu_overlay_800CD820[0] = fabsfAsm(sinfApprox(dir.v[2]) * 57.29578f) - 90.0f;
    }
    roll = D_menu_overlay_800CD820[1] - prevYaw;
    if (roll > 180.0f) {
        roll -= 360.0f;
    }
    if (roll < -180.0f) {
        roll += 360.0f;
    }
    if (hangarCameraState != 1) {
        roll = D_menu_overlay_800CD820[2] + roll * 0.5f;
    } else {
        roll = 0.0f;
    }
    D_menu_overlay_800CD820[2] = firstFrame ? 0.0f : roll * 337.5f / 360.0f;
    clearVec4QuadStruct(mtx);
    composeRotationMatrixSlot2(mtx, D_menu_overlay_800CD820[2]);
    composeRotationMatrixSlot0(mtx, D_menu_overlay_800CD820[0]);
    composeRotationMatrixSlot1(mtx, D_menu_overlay_800CD820[1]);
    D_menu_overlay_800CC3EC[0] = D_menu_overlay_800CD810[0] + sinf(D_menu_overlay_800CD608 / 21.0f) * 0.11f;
    D_menu_overlay_800CC3EC[1] = D_menu_overlay_800CD810[1];
    D_menu_overlay_800CC3EC[2] = D_menu_overlay_800CD810[2] + sinf(D_menu_overlay_800CD608 / 27.0f) * 0.09f;
    addVec3At0x24(mtx, D_menu_overlay_800CC3EC[0], D_menu_overlay_800CC3EC[1], D_menu_overlay_800CC3EC[2]);
    D_menu_overlay_800CC494[0] = D_menu_overlay_800CC3EC[0];
    D_menu_overlay_800CC494[1] = D_menu_overlay_800CC3EC[1];
    D_menu_overlay_800CC494[2] = D_menu_overlay_800CC3EC[2];
    D_menu_overlay_800CC4AC[0] = mtx[0][2];
    D_menu_overlay_800CC4AC[1] = mtx[1][2];
    D_menu_overlay_800CC4AC[2] = mtx[2][2];
    D_menu_overlay_800CC4A0[0] = -mtx[0][1];
    D_menu_overlay_800CC4A0[1] = -mtx[1][1];
    D_menu_overlay_800CC4A0[2] = -mtx[2][1];
    if (D_menu_overlay_800CD968 == 0) {
        register3DAudioListenerNode(&D_menu_overlay_800CD980, D_menu_overlay_800CC494, D_menu_overlay_800CC4AC, D_menu_overlay_800CC4AC,
                                    D_menu_overlay_800CC4A0, 2.0f, 2.0f, 200.0f, 0, 0x7F);
        D_menu_overlay_800CD968 = 1;
    }
    setMusyX3DProperties(&D_menu_overlay_800CD980, D_menu_overlay_800CC494, D_menu_overlay_800CC4AC, D_menu_overlay_800CC4AC,
                         D_menu_overlay_800CC4A0, 0x7F);
    mat3x3InverseInto(D_menu_overlay_800CD69C, mtx);
    render = 0;
    vi = 0;
    if ((D_menu_overlay_800CD6EC == 0.0f) && (D_menu_overlay_800CD6F0 == 0.0f) && (hangarCameraState == 3)) {
        vi = 1;
        if (D_menu_overlay_800CD600 != gHangarCurrentBayCraft) {
            if (hangarMap1ToCraftIdMap[gHangarCurrentBayCraft] != 0) {
                applyFlagsToMeshTreeOrList((struct UnkMeshTree *)HBAY(gHangarCurrentBayCraft).model, NULL, 0x20000000, 0x10000000);
                releaseSceneObjectMeshTree(HBAY(gHangarCurrentBayCraft).model);
                D_menu_overlay_800CD600 = gHangarCurrentBayCraft;
            } else {
                applyFlagsToMeshTreeOrList(NULL, HANGAR_HMT(HBAY(D_menu_overlay_800CDA58).model, "wngrot_a")->unk10->unk8,
                                           0x20000000, 0x10000000);
                applyFlagsToMeshTreeOrList(NULL, HANGAR_HMT(HBAY(D_menu_overlay_800CDA58).model, "wngrot_b")->unk10->unk8,
                                           0x20000000, 0x10000000);
                releaseSceneObjectMeshTree(HBAY(D_menu_overlay_800CDA58).model);
            }
        }
    } else {
        render |= 1;
        if (D_menu_overlay_800CD600 != 0) {
            if (hangarMap1ToCraftIdMap[D_menu_overlay_800CD600] != 0) {
                applyFlagsToMeshTreeOrList((struct UnkMeshTree *)HBAY(D_menu_overlay_800CD600).model, NULL, 0x10000000, 0x20000000);
                releaseSceneObjectMeshTree(HBAY(D_menu_overlay_800CD600).model);
                D_menu_overlay_800CD600 = 0;
            } else {
                applyFlagsToMeshTreeOrList(NULL, HANGAR_HMT(HBAY(D_menu_overlay_800CDA58).model, "wngrot_a")->unk10->unk8,
                                           0x10000000, 0x20000000);
                applyFlagsToMeshTreeOrList(NULL, HANGAR_HMT(HBAY(D_menu_overlay_800CDA58).model, "wngrot_b")->unk10->unk8,
                                           0x10000000, 0x20000000);
                releaseSceneObjectMeshTree(HBAY(D_menu_overlay_800CDA58).model);
                D_menu_overlay_800CD600 = 0;
            }
        }
    }
    beginSceneRenderFrame(render);
    requestViFeatureChange(vi);
}

void buildPositionAndCallTransformHelper(void *, void *, void *, void *, f32, f32, f32);
s32 mostlyMusyxFlagGatedHelper(void *);
f32 sinf(f32);
extern f32 D_menu_overlay_800CC3E8;
extern f32 D_menu_overlay_800CD70C;
extern u16 D_menu_overlay_800CDA48;
extern u16 D_menu_overlay_800CDA52;
extern u16 D_menu_overlay_800CDA56;
extern u8 gHangarCurrentBayCraft;

static inline void hangarSubVec3(struct HangarVec3 *out, struct HangarVec3 *a, struct HangarVec3 *b) {
    out->v[0] = a->v[0] - b->v[0];
    out->v[1] = a->v[1] - b->v[1];
    out->v[2] = a->v[2] - b->v[2];
}

#define BAY(i) gHangarBayDescriptorArrayPtr[i]

static inline void hangarUpdateBayAudio(struct HangarBayDescriptor *d) {
    hangarSubVec3(&d->vel, &d->pos, &d->prevPos);
    updateActive3DAudioSource(d->audio, d->pos.v, d->vel.v, d->unk273);
}

void hangarTickCameraOrbit(void) {
    f32 period;
    f32 t;
    f32 amp;
    u32 i;

    for (i = 0; i < D_menu_overlay_800CDA42; i++) {
        if (BAY(i).flags.h & 2) {
            continue;
        }
        BAY(i).prevPos = BAY(i).pos;
        initVec4TripletFromArgs((void *)BAY(i).model->unk28, BAY(i).scale, BAY(i).scale, BAY(i).scale);
        period = BAY(i).period;
        if (period > 0.0f) {
            if (!(BAY(i).flags.h & 1)) {
                t = BAY(i).timer / period;
                BAY(i).timer += D_menu_overlay_800CD604;
                if (t >= 1.0f) {
                    BAY(i).timer -= BAY(i).period;
                    t = BAY(i).timer / BAY(i).period;
                    setupActorAnchorTransformType1(BAY(i).anchor, BAY(i).unk8 + 0x10, &BAY(i).pos, BAY(i).rot.v, t);
                }
                { struct HangarBayDescriptor *d1 = &gHangarBayDescriptorArrayPtr[i];
                buildPositionAndCallTransformHelper(d1->anchor, d1->unk8 + 0x10, &d1->pos, d1->rot.v, d1->unk224,
                                                    d1->scale, t); }
            } else {
                if (i == gHangarCurrentBayCraft) {
                    amp = D_menu_overlay_800CC3E8;
                } else {
                    amp = 0.5f;
                }
                if (BAY(i).flags.h & 0x400) {
                    composeRotationMatrixSlot2((void *)BAY(i).model->unk28, amp * sinf(D_menu_overlay_800CD608 / 9.0f));
                    composeRotationMatrixSlot0((void *)BAY(i).model->unk28, amp * sinf(D_menu_overlay_800CD608 / 11.0f));
                }
            }
            composeRotationMatrixSlot2((void *)BAY(i).model->unk28, BAY(i).rot.v[2]);
            composeRotationMatrixSlot0((void *)BAY(i).model->unk28, BAY(i).rot.v[0]);
            composeRotationMatrixSlot1((void *)BAY(i).model->unk28, BAY(i).rot.v[1]);
        } else {
            if (i == D_menu_overlay_800CDA48) {
                struct HangarBayDescriptor *d2 = &BAY(i);
                d2->pos.v[0] += 2.0f * ((d2->direction != 0) ? -D_menu_overlay_800CD604 : D_menu_overlay_800CD604);
                if (((BAY(i).pos.v[0] < -14.0f) && (BAY(i).direction != 0)) ||
                    ((BAY(i).pos.v[0] > 14.0f) && (BAY(i).direction == 0))) {
                    BAY(i).direction = ~BAY(i).direction;
                }
            } else if ((i == D_menu_overlay_800CDA4A) || (i == D_menu_overlay_800CDA4C)) {
                BAY(i).pos.v[0] -= D_menu_overlay_800CD604 / 1.2717f;
                if (BAY(i).pos.v[0] < -50.0f) {
                    BAY(i).pos.v[0] = 50.0f;
                }
            }
            composeRotationMatrixSlot0((void *)BAY(i).model->unk28, BAY(i).rot.v[0]);
            composeRotationMatrixSlot1((void *)BAY(i).model->unk28, BAY(i).rot.v[1]);
            composeRotationMatrixSlot2((void *)BAY(i).model->unk28, BAY(i).rot.v[2]);
        }
        addVec3At0x24((void *)BAY(i).model->unk28, BAY(i).pos.v[0], BAY(i).pos.v[1], BAY(i).pos.v[2]);
        if (BAY(i).flags.h & 1) {
            if (BAY(i).flags.h & 0x200) {
                updateAnimatedTextureStreaming((struct AnimTexState *)BAY(i).unk20C, D_menu_overlay_800CC3EC,
                                               (i == gHangarCurrentBayCraft) ? D_menu_overlay_800CD70C : 3.0f);
            }
            if (BAY(i).unk230 != 0) {
                safeLookup3DSoundEntry(mostlyMusyxFlagGatedHelper(BAY(i).audio), BAY(i).soundId);
                hangarUpdateBayAudio(&BAY(i));
            }
        }
        if (((i != D_menu_overlay_800CDA52) || hangarTieInterceptorAvailable) &&
            ((i != D_menu_overlay_800CDA56) || hangarNabooStarfighterAvailable) &&
            !(BAY(i).flags.h & 0x800)) {
            loadCutsceneAssetsByIndex(i);
        }
    }
}

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/hangar_scene", D_menu_overlay_800A5804);

struct ShadowFace {
    s32 unk00;
    s32 unk04;
    s32 unk08;
    u8 pad0C[8];
    s16 unk14;
    s16 pad16;
    s16 unk18;
    s16 pad1A;
    s16 unk1C;
    s16 pad1E;
    s16 unk20;
    s16 pad22;
    u8 col[4];
}; // size 0x28

struct ShadowHob {
    s32 unk00;
    s32 unk04;
    s32 unk08;
    s32 unk0C;
    void *unk10;
    s32 unk14;
    u8 pad18[0x34];
    s32 unk4C; // meshdef1
    s32 unk50;
    s32 unk54;
    s32 unk58;
    s32 unk5C;
    s32 unk60;
    s32 unk64;
    s32 unk68;
    void *unk6C;
    Vec3f *unk70;
    s32 unk74;
    u8 pad78[0x30];
    s32 unkA8; // facegroup
    s32 unkAC;
    struct ShadowFace *unkB0;
    s32 unkB4;
    Vec3f verts[9];
    struct ShadowFace faces[4];
};

void zmemcpy(u8 *, u8 *, u32);
extern u8 hangarShipShadowFaces[];

void hangarInitializeShipShadowHob(struct ShadowHob *hob, u16 texture, u8 *color) {
    s32 i;
    s32 j;
    s32 v;
    struct ShadowFace *face;
    Vec3f *vert;

    hob->unk58 = 0x02860021;
    hob->unk60 = 9;
    hob->unk6C = &hob->unkA8;
    hob->unk0C = 0;
    hob->unk08 = 0;
    hob->unk04 = 0;
    hob->unk00 = 0;
    hob->unk10 = &hob->unk4C;
    hob->unk14 = 0;
    hob->unk50 = 0;
    hob->unk4C = 0;
    hob->unk54 = 0;
    hob->unk68 = 0;
    hob->unk5C = 0;
    hob->unk64 = 0;
    hob->unk70 = hob->verts;
    hob->unk74 = 0;
    clearStructPair2C30((struct meshdef1 *)&hob->unk4C);
    hob->unkAC = 0;
    hob->unkA8 = 0;
    hob->unkB0 = hob->faces;
    hob->unkB4 = 4;
    zmemcpy((u8 *)hob->faces, hangarShipShadowFaces, sizeof(hob->faces));
    v = texture << 16;
    hob->faces[3].unk08 = v;
    hob->faces[2].unk08 = v;
    hob->faces[1].unk08 = v;
    hob->faces[0].unk08 = v;
    if (texture == D_main_bss_8013A528[5] || texture == D_main_bss_8013A528[12]) {
        hob->faces[3].unk18 = 0x800;
        hob->faces[3].unk14 = 0x800;
        hob->faces[2].unk20 = 0x800;
        hob->faces[2].unk1C = 0x800;
        hob->faces[1].unk18 = 0x800;
        hob->faces[1].unk14 = 0x800;
        hob->faces[0].unk20 = 0x800;
        hob->faces[0].unk1C = 0x800;
        hob->faces[3].unk20 = 0x1000;
        hob->faces[3].unk1C = 0x1000;
        hob->faces[1].unk20 = 0x1000;
        hob->faces[1].unk1C = 0x1000;
    }
    face = hob->faces;
    for (i = 0; i < 2; i++) {
        for (j = 0; j < 2; j++) {
            face->col[0] = 0;
            face->col[1] = 0;
            face->col[2] = 0;
            face->col[3] = color[3];
            face++;
        }
    }
    vert = hob->unk70;
    for (i = 0; i < 3; i++) {
        for (j = 0; j < 3; j++) {
            (*vert)[0] = (j - 1) * 0.5f;
            (*vert)[1] = 0.0f;
            (*vert)[2] = (i - 1) * 0.5f;
            vert++;
        }
    }
}


void craftSelectionVoiceLineHelper(void) {
    f32 temp_fv1;

    u8 craft;
    u8 craft2;

    if (getControllerNewButtonsPressed(gAvailableCraftBitsForLevel) & 0xF) {
        craft = hangarBaytoMap1Map[hangarDesiredBay];
        D_menu_overlay_800CDA08[craft - 1] = 0;
        if (D_menu_overlay_800CDA18 == NULL) {
            D_menu_overlay_800CDA14 = 5.0f;
        } else if (craft != D_menu_overlay_800CDA11) {
            setVoiceLineLoopFlag(D_menu_overlay_800CDA18);
            D_menu_overlay_800CDA10 = 1;
        }
    }
    if (hangarCameraState < 5) {
        D_menu_overlay_800CDA14 += D_menu_overlay_800CD604;
        if ((D_menu_overlay_800CDA14 > 5.0f) && (D_menu_overlay_800CDA14 < 6.0f)) {
            craft2 = hangarBaytoMap1Map[hangarDesiredBay];
            if (D_menu_overlay_800CDA18 == NULL) {
                if (D_menu_overlay_800CDA08[craft2 - 1] == 0) {
                    D_menu_overlay_800CDA18 = mallocVoiceLineStruct(gCraftVoiceLineLists[craft2 - 1], 0.7f, 0x78);
                    D_menu_overlay_800CDA08[craft2 - 1] = 1;
                    D_menu_overlay_800CDA14 = 6.0f;
                    D_menu_overlay_800CDA11 = craft2;
                }
            }
        }
    }
}

s32 tickEasedCameraKeyframeBlend(Vec3f arg0, Vec3f arg1, f32 arg2) {
    f32 temp_fv0;
    f32 temp_fv0_2;
    s32 var_v0;

    if (D_menu_overlay_800CD708 < 1.0f) {
        D_menu_overlay_800CD708 += (arg2 / 7.5f);
        if (D_menu_overlay_800CD708 > 1.0f) {
            D_menu_overlay_800CD708 = 1.0f;
        }
    }
    if (D_menu_overlay_800CD704 < 1.0f) {
        D_menu_overlay_800CD704 += (arg2 / 5.0f);
        if (D_menu_overlay_800CD704 >= 1.0f) {
            D_menu_overlay_800CD704 = 1.0f;
        }
    }
    lerpVec3(D_menu_overlay_800CD810, D_menu_overlay_800CDA60, arg0, quadraticEaseInOut(D_menu_overlay_800CD708));
    lerpVec3(D_menu_overlay_800CD800, D_menu_overlay_800CDA70, arg1, quadraticEaseInOut(D_menu_overlay_800CD704));
    var_v0 = 0;
    if ((D_menu_overlay_800CD704 >= 1.0f) && (D_menu_overlay_800CD708 >= 1.0f)) {
        var_v0 = 1;
    }
    return var_v0;
}

struct BridgeSecWeaponTextIds {
    u16 ids[10];
};

const struct BridgeSecWeaponTextIds bridgeSecondaryWeaponTextIds = {
    { 0x0000, 0x004E, 0x0050, 0x0051, 0x0052, 0x0053, 0x004F, 0x0054, 0x0055, 0x0056 }
};
const char D_menu_overlay_800A5854[] = "%s%s%s";
// "%s%s" followed by junk bytes that sit at the end of this file's .rodata in the ROM
const char strMenuWngrotB[20] = "%s%s\x00\x04\x18\x80\x00\x62\x18\x21\x00\x03\x21\x00\x00\x82\x20\x21";

extern char D_menu_overlay_800A514C[]; // ""
// gGameSettings.unlockAndSettingsFlags[0]; the asm refers to it by this symbol
extern u32 D_main_bss_80130B4C;

char *hangarGenerateSecondaryWeaponString(enum Level level, enum PlayerCraft craft) {
    struct BridgeSecWeaponTextIds textIds = bridgeSecondaryWeaponTextIds;
    u8 isAdvanced;
    char *temp_s3;
    char *var_s1_2;
    u8 temp_s0;
    u8 temp_s2;
    u8 why;

    isAdvanced = 0;
    temp_s2 = hangarActiveSecondaryWeaponString;
    temp_s0 = getSecondaryWeaponForLevelAndCraft(level, craft, gAvailableCraftBitsForLevel);
    if (temp_s0 != SECONDARY_WEAPON_NONE) {
        why = temp_s0 - 2;
        if ((why < 2U) && (D_main_bss_80130B4C & GAME_SETTING_MASK(GAME_SETTINGS_ADVANCED_MISSILES))) isAdvanced = 1;
        if ((temp_s0 == SECONDARY_WEAPON_BOMBS) && (D_main_bss_80130B4C & GAME_SETTING_MASK(GAME_SETTINGS_ADVANCED_BOMBS))) isAdvanced = 1;
        if ((temp_s0 == SECONDARY_WEAPON_PROTON_TORPEDOS) && (D_main_bss_80130B4C & GAME_SETTING_MASK(GAME_SETTINGS_ADVANCED_TORPEDOS))) isAdvanced = 1;
        temp_s0 = textIds.ids[temp_s0];
        temp_s3 = getGameOrFrontText(0x49);
        if (isAdvanced) {
            var_s1_2 = getGameOrFrontText(0x4B);
        } else {
            var_s1_2 = D_menu_overlay_800A514C;
        }
        sprintf(hangarSecondaryWeaponStrings[temp_s2], D_menu_overlay_800A5854, temp_s3, var_s1_2, getGameOrFrontText(temp_s0));
    } else {
        sprintf(hangarSecondaryWeaponStrings[temp_s2], strMenuWngrotB, getGameOrFrontText(0x49), getGameOrFrontText(0x57));
    }
    hangarActiveSecondaryWeaponString++;
    hangarActiveSecondaryWeaponString &= 3;
    return hangarSecondaryWeaponStrings[temp_s2];
}


void gracefulMenuShutdown(void) {
    s32 var_v0;

    tickMusyXIfActive();
    do {

    } while (!(anyAudioSlotActive()));
    bufferArbiterProducerScanWait();
    destroyPlayerShipRecord(D_menu_overlay_800CD668, &D_menu_overlay_800CD670);
    for (var_v0 = 7; var_v0 >= 0; var_v0--) {}
    finalizeCurrentSpeechBuffer();
}

char *extractTextBeforeFmtChar(char *s) {
    s32 i = 0;
    s32 j = 1;

    while (s[j] != 0 && s[j] != '#' && s[j] != '*') {
        D_menu_overlay_800CD520[i++] = s[j++];
    }
    D_menu_overlay_800CD520[i] = 0;
    return (char *)D_menu_overlay_800CD520;
}

struct HmtNodeTransform {
    u8 pad00[0x4C];
    u32 flags;   /* 0x4C */
    Vec3f pivot; /* 0x50 */
    Vec3f scale; /* 0x5C */
    Vec4f rot;   /* 0x68 */
    Vec3f pos;   /* 0x78 */
};

// Same code as composeInterpolatedNodeMatricesAlt in cinematic_overlay/cutscene_player.c
void composeInterpolatedNodeMatrices(u8 *arg0, u8 *arg1, s32 arg2, s32 arg3, f32 angle) {
    f32 (*mtx)[3];
    struct HmtNodeTransform *node;
    u16 i;

    if (arg0 == NULL || arg1 == NULL) {
        return;
    }
    for (i = 0; i < 2; i++) {
        mtx = (i == 0) ? (f32 (*)[3])(arg0 + 0x1C) : (f32 (*)[3])(arg1 + 0x1C);
        node = (i != 0) ? (struct HmtNodeTransform *)arg3 : (struct HmtNodeTransform *)arg2;
        clearVec4QuadStruct(mtx);
        if (node->flags & 1) {
            addVec3At0x24(mtx, -node->pivot[0], -node->pivot[1], -node->pivot[2]);
        }
        if (node->flags & 2) {
            applyScaleToMat3x4(mtx, node->scale[0], node->scale[1], node->scale[2]);
        }
        if (node->flags & 4) {
            composeQuatToMat3x4(mtx, node->rot);
        }
        composeRotationMatrixSlot2(mtx, (i == 0) ? angle : -angle);
        if ((node->flags & 9) == 9) {
            addVec3At0x24(mtx, node->pos[0] + node->pivot[0], node->pos[1] + node->pivot[1], node->pos[2] + node->pivot[2]);
        } else if ((node->flags & 9) == 8) {
            addVec3At0x24(mtx, node->pos[0], node->pos[1], node->pos[2]);
        } else if (node->flags & 1) {
            addVec3At0x24(mtx, node->pivot[0], node->pivot[1], node->pivot[2]);
        }
    }
}

// "pl_crafts/shadows_TM"; stays in INCLUDE_RODATA because of its odd placement in .rodata
extern char D_menu_overlay_800A5804[];
void hangarLoadShadows(void) {
    struct material_entry sp10;
    struct full_image_header *temp_s4;
    struct full_image_header *var_s1;
    s32 var_s2;
    s32 var_v1;

    temp_s4 = load_asset(D_menu_overlay_800A5804);
    for (var_s2 = 0; var_s2 < 14; var_s2++) {
        var_s1 = temp_s4;
        // I really, really do not like this loop. Its the wrong way to solve the problem
        for (var_v1 = 0; var_v1 < var_s2; var_v1++) {
            var_s1 = (struct full_image_header*)(((u32)var_s1 + var_s1->image_size + 7) & ~3);
        }
        full_header_image_offset_convert(&var_s1->ent, (u32)&var_s1->ent);
        var_s1->ent.flags_type |= 0x2000;
        sp10.material_type = 1;
        D_main_bss_8013A528[var_s2] = registerHmtTextureInTable(&sp10, &var_s1->ent, 1U);
    }
    rs_free(temp_s4);
}

void setByteAcrossEntryList(struct UnkByteList *arg0, u8 arg1) {
    struct UnkByteListEntry *entry = arg0->entries;
    u32 i;

    for (i = 0; i < arg0->count; entry++, i++) {
        entry->unk27 = arg1;
    }
}

struct UnkCraftVec3Words {
    s32 v[3];
};

void initCraftSelectVectors(struct UnkCraftVec3Words *arg0, struct UnkCraftVec3Words *arg1) {
    D_menu_overlay_800CD704 = 0.0f;
    D_menu_overlay_800CD708 = 0.0f;
    *(struct UnkCraftVec3Words *)D_menu_overlay_800CDA60 = *arg0;
    *(struct UnkCraftVec3Words *)D_menu_overlay_800CDA70 = *arg1;
}

extern u8 D_menu_overlay_800CDA80;
extern s32 D_menu_overlay_800CDA7C;
extern struct rgba hangarWhiteColor;

void hangarSetSecondaryWeaponDisplay(u8 arg0, u8 arg1) {
    char *str = hangarGenerateSecondaryWeaponString(arg0, arg1);

    D_menu_overlay_800CDA7C = startPlayerSlotAnimationChannelExt(2, str, 0x10, 1, -0x100, 0x97);
    setPlayerSlotEntryRGB(2, 1, &hangarWhiteColor);
    setPlayerSlotEntryRGB(2, 2, &hangarWhiteColor);
    D_menu_overlay_800CDA80 = arg1;
}


void hangarUpdateSecWeaponIfChanged(u8 arg0, u8 arg1, f32 arg2) {
    if (arg1 != D_menu_overlay_800CDA80) {
        startPlayerSlotAnimationChannel(D_menu_overlay_800CDA7C, hangarGenerateSecondaryWeaponString(arg0, arg1));
        D_menu_overlay_800CDA80 = arg1;
    }
    advancePlayerAnimationPhase(D_menu_overlay_800CDA7C, D_menu_overlay_800CD6DC, arg2);
}

INCLUDE_ASM("asm/nonmatchings/menu_overlay/hangar_scene", fake_func_800AEC54);
