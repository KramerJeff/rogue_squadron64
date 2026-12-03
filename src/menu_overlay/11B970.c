#include "common.h"

#include "cheat_codes.h"
#include "game_settings.h"

#include "main/bss_80130BD0.h"

#include "main/02420.h"
#include "main/07800.h"
#include "main/08120.h"
#include "main/192E0.h"
#include "main/1D000.h"
#include "main/562A0.h"
#include "main/61FC0.h"
#include "main/64EA0.h"
#include "main/66FB0.h"
#include "main/7A8E0.h"
#include "main/6E500.h"
#include "menu_overlay/1331E0.h"
#include "mission_state.h"
#include "main/84830.h"
#include "main/82E70.h"
#include "menu_overlay/1197D0.h"
#include "menu_overlay/11B970.h"
#include "main/04030.h"
#include "main/3F160.h"
#include "main/56F50.h"
#include "main/08510.h"
#include "main/67690.h"
#include "main/40F10.h"
#include "main/55250.h"
#include "main/66660.h"
#include "main/544B0.h"
#include "main/97D20.h"
#include "main/94F50.h"
#include "main/033C0.h"
#include "menu_overlay/12CA40.h"
#include "main/1A410.h"
#include "main/700B0.h"
#include "save.h"

// Interim BSS externs
extern struct some_ui_list_root *D_menu_overlay_800CF078;
extern struct some_ui_list_root *D_menu_overlay_800CF07C;
extern struct some_texture_context *D_menu_overlay_800CF104;
extern struct some_texture_context *D_menu_overlay_800CF110;
extern struct ui_element D_menu_overlay_800CF120;
extern s8 D_menu_overlay_800CF150;
extern struct ui_element *D_menu_overlay_800CFE2C;
extern struct ui_element *D_menu_overlay_800CFE30;
extern struct some_texture_context *D_menu_overlay_800CFE38;

struct UnkMenuScreenAudioCue {
    u16 unk0;
    u16 unk2;
    u8 pad4[0xE];
    u8 unk12;
    u8 pad13[7];
    u8 unk1A;
    u8 unk1B;
    u8 unk1C;
    u8 pad1D;
    u16 unk1E;
    u16 unk20;
    u16 unk22;
    u16 unk24;
};

extern struct UnkMenuScreenAudioCue D_menu_overlay_800CE700;
extern struct UnkMenuScreenAudioCue D_menu_overlay_800CEFF0;
extern struct UnkMenuScreenAudioCue D_menu_overlay_800CF020;
extern void *D_menu_overlay_800CF0EC;

struct UnkHelmetMatInner {
    u8 pad0[0xC];
    u32 unkC;
};

struct UnkHelmetMatData {
    u8 pad0[8];
    struct UnkHelmetMatInner *unk8;
};

struct UnkHelmetMat {
    u8 pad0[0x10];
    struct UnkHelmetMatData *unk10;
};

extern char D_menu_overlay_800A699C[];
extern char D_menu_overlay_800A69BC[];
extern char D_menu_overlay_800A69F4[];
extern char D_menu_overlay_800A6A0C[];
extern char D_menu_overlay_800A6A14[];
extern void *D_menu_overlay_800CF100;
void *walkMeshdef0List(char *);
struct UnkHelmetMat *lookupHmtMaterialByName(void *, char *, s32 *);

struct UnkMenuViewPos {
    s16 x;
    s16 y;
};

struct UnkMenuView {
    char *title;
    u8 unk04;
    u8 unk05;
    u8 pad06[2];
    char *text[8];
    u8 kind[8];
    struct UnkMenuViewPos pos[9];
    f32 scale[8];
    u32 entry[8];
    u8 unk94;
    u8 count;
    s16 baseY; // setupMenuData stores negative values (li -35); its two lhu reads cast to u16
    u16 unk98;
    u8 pad9A[2];
    f32 unk9C;
    f32 unkA0;
    f32 unkA4;
    u8 padA8[4];
    char *unkAC;
    f32 animX[8];
    f32 animY[8];
    f32 unkF0;
    f32 unkF4;
}; // size 0xF8

struct UnkSettingsMenuEntry {
    u16 textA;
    u16 textB;
    u8 unk4;
    u8 pad5;
    u16 unk6;
    u16 unk8;
    u8 padA;
    u8 unkB;
}; // size 0xC

extern struct UnkSettingsMenuEntry D_menu_overlay_800CC974[];
s32 cycleAccountLabelText(struct UnkMenuView *);
void animateCraftSelectFlags(struct UnkMenuView *, u32, u8);

f32 sinf(f32);
f32 cosf(f32);

extern char D_menu_overlay_800A6A1C[];
extern u32 D_main_bss_8013889C;

void applyTieInterceptorAnimState(struct UnkMenuView *, u16, u8);

// Interim Data externs
extern struct rgba mainMenuBlackColor;
extern struct rgba mainMenuGreyColor;
extern struct rgba mainMenuBrightYellowColor;
extern struct some_biography_thing D_menu_overlay_800CC89C[6];
extern OSId D_menu_overlay_800CCE18;

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuBKasan);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuBJanson);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuBZev);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuBHobbie);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuBDack);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuBWedge);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", D_menu_overlay_800A5E08);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuTopTr2);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuSTARWARSROGUESQUADRON);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuExpansionPakEnhanced);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", D_menu_overlay_800A5E94);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuPresentedInMOsysSurround);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", D_menu_overlay_800A5EB8);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuUsedUnderAuthorizationN);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", D_menu_overlay_800A5F04);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuUsedUnderAuthorization);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", D_menu_overlay_800A5F64);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", D_menu_overlay_800A5F90);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", D_menu_overlay_800A5FB8);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", D_menu_overlay_800A5FD4);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuCREDITS);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuGlwa);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuSANDCRAWLERSHORTCUT);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuBEGGARSCANYONRACE);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuMISSIONSUCCESSFUL);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuANEWTHREAT2);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuANEWTHREAT1);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuROGUEJINGLE);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuPRISONERSAVEDJINGLE);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", D_menu_overlay_800A6084);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuALLCLEARJINGLE);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuTHELOSTLIFEJINGLE);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuGAMEOVERJINGLE);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuTrl);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuBLASTIT);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuSNOWBATTLEREMIX);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuTHETRENCHRUN);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuFIGHTFORTHEGALAXY);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuROGUETHEMEREPRISE);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuTHEWORLDDEVASTATOR);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuIMPERIALMARCH);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuSAVETHEBACTA);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuVOLCANOBATTLE);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuKoelsch);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuSNOWSPEEDERTHEME);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuTHEFUTURESEQ);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuTATOOINEMORNINGSEQ);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuC3L2);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuC2L3);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuUPCOMINGSEQ);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuSTANDINGBYSEQ);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuTALORAANSKYSEQ);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuMISSIONAHEADSEQ);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuCITYINTHECLOUDS);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuSUSPENSE);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuOvOvFalcon);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuOvOvSpdr);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuASSAULTRUN);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuHITRUN);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuWALKERFACTORY);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuKASANMOORTHEME);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuClust);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuSHADOWSOVERJADEMOON);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuINTOTHETRAP2);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuINTOTHETRAP1);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuSAVETHECITY);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuCRIXMADINE);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuUPANDAWAY);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuWHEREISTHESHIP);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuBARKHESHCARGODELIVERY);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuTIEFIGHTERATTACK);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuSILENCE);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuLUKESKYWALKER);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuPROBEDROIDS);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuTATOOINEWASTELANDS);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuMAYTHEFORCEBEWITHYOU);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuCkpN1);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuTHEBRIEFINGROOM);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuGnrcStuffRLogoRef);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuLOGOS);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuRLogoRef);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuTieFighter);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuImpStuffTiefighter);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuVTccHi);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuGnrcStuffCloudcar);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuImpShuttle);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuImpStuffShuttle);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", D_menu_overlay_800A6484);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuPlCraftsYwing);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuProbeDroid);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuImpStuffPrbdroid);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuTieInter);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuImpStuffTieinter);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuAssaultBoat);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuImpStuffAssboat);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", D_menu_overlay_800A6500);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuPlCraftsXwing);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuTieD);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuImpStuffTieD);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuRaptor);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuImpStuffRaptor);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", D_menu_overlay_800A654C);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuPlCraftsAwing);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuRebTransport);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuRebStuffRTransp);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", D_menu_overlay_800A6588);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuPlCraftsT16);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuRCombat);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuRebStuffRCombat);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", D_menu_overlay_800A65BC);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuPlCraftsFalcon);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuWaveskimmer);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuImpStuffWskimmer);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", D_menu_overlay_800A65F8);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuPlCraftsVwing);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuSnowspeeder);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuPlCraftsSnowspeeder);

struct UnkMaterialTextureEffectSlot {
    s32 unk00;
    s16 unk04;
    s16 unk06;
    f32 unk08;
    s32 unk0C;
    u8 name[4]; // account name, 3 chars + NUL
    u8 unk14;
    u8 unk15;
    u8 unk16;
    u8 pad17;
    f32 unk18;
    f32 unk1C;
    u8 unk20;
    u8 unk21;
    u8 pad22[0x1F];
    u8 unk41;
    u8 pad42[2];
    f32 unk44;
};

struct UnkFourBytes {
    u8 a;
    u8 b;
    u8 c;
    u8 d;
};

struct UnkMenuRenderCtx {
    s32 unk00;
    s32 unk04;
    s32 unk08;
    s32 unk0C;
    s32 unk10;
    s32 unk14;
    s32 unk18;
    s32 unk1C;
    f32 unk20;
    f32 unk24;
    f32 unk28;
    Mat4x3 unk2C;
};

struct MenuDashString {
    char c[9];
}; // "--------" (D_menu_overlay_800A6658), copied by value

struct NabooT16Entry {
    s32 unk00;
    s32 unk04;
    s32 unk08;
    s16 unk0C;
    s16 unk0E;
    s16 unk10;
    s16 unk12;
    u8 pad14[4];
    s16 unk18;
    s16 unk1A;
    s16 unk1C;
    s16 unk1E;
    s16 unk20;
    s16 unk22;
    struct rgba c24;
    struct rgba c28;
    struct rgba c2C;
    struct rgba c30;
    s16 unk34;
    u8 pad36[2];
}; // size 0x38

struct NabooListNode {
    struct NabooListNode *next;
    struct NabooListNode *prev;
};

struct NabooT16Group {
    u8 pad00[8];
    struct NabooT16Entry *entries; /* 0x08 */
    s32 count;                     /* 0x0C */
}; // size 0x10

struct NabooT16Mesh {
    u8 pad00[0xC];
    s32 flags;                     /* 0x0C */
    u8 pad10[4];
    s32 numVerts;                  /* 0x14 */
    s32 numNormals;                /* 0x18 */
    u8 pad1C[4];
    struct NabooT16Group *group;   /* 0x20 */
    Vec3f *verts;                  /* 0x24 */
    Vec3f *normals;                /* 0x28 */
    u8 pad2C[0x30];
}; // size 0x5C

struct NabooT16Ctx {
    struct NabooListNode link;         /* 0x0000 */
    u8 pad0008[8];
    struct NabooT16Mesh *mesh0;        /* 0x0010 */
    u8 pad0014[8];
    Mat4x3 mat0;                       /* 0x001C */
    struct NabooListNode link2;        /* 0x004C */
    u8 pad0054[8];
    struct NabooT16Mesh *mesh1;        /* 0x005C */
    u8 pad0060[8];
    Mat4x3 mat1;                       /* 0x0068 */
    struct NabooT16Mesh meshA;         /* 0x0098 */
    struct NabooT16Mesh meshB;         /* 0x00F4 */
    struct NabooT16Group groupA;       /* 0x0150 */
    struct NabooT16Group groupB;       /* 0x0160 */
    struct NabooT16Entry front[29];    /* 0x0170 */
    struct NabooT16Entry back[29];     /* 0x07C8 */
    Vec3f verts[116];                  /* 0x0E20 */
    Vec3f normals[29];                 /* 0x1390 */
    f32 rollVel;                       /* 0x14EC */
    f32 angle;                         /* 0x14F0 */
    f32 timer;                         /* 0x14F4 */
    f32 height;                        /* 0x14F8 */
    f32 pitch;                         /* 0x14FC */
    u8 slot;                           /* 0x1500 */
    u8 pad1501[3];
}; // size 0x1504

struct UnkCraftPreviewEffect {
    u8 pad00[0x14];
    s32 unk14;
};

INCLUDE_ASM("asm/nonmatchings/menu_overlay/11B970", menuControllerInput);

#if 0
// NON_MATCHING: score 127 (after the wave 15 gate relocs) - reload spill-reg rotation (t1..t4) differs from 0xa24 on, plus 3 small orders (CC974 base, CC89C/CF150 lui, CF090 vs preview load); to enable delete INCLUDE_RODATA 6644..684C (keep 6850/6854); the CF180+0x10 and gGameSettings+0x20 relocs are in
struct UnkTieSwapObj;

struct MciLink {
    s32 next;
    s32 prev;
};

struct MciTextCtx {
    u8 pad00[0x30];
    u16 unk30;
    u16 unk32;
};

struct UnkMenuElementInput;
struct UnkCraftPreviewState;
struct UnkMaterialFade;
struct EliteRoguesState;
struct EliteRogueData;

extern struct UnkMaterialTextureEffectSlot D_menu_overlay_800CF180[];
extern struct UnkMenuRenderCtx D_menu_overlay_800CF090;
extern struct some_texture_context *D_menu_overlay_800CF108;
extern struct some_texture_context *D_menu_overlay_800CF10C;
extern struct some_texture_context *D_menu_overlay_800CF114;
extern struct some_texture_context *D_menu_overlay_800CF15C;
extern struct NabooT16Ctx *D_menu_overlay_800CF258;
extern struct some_ui_list_root *D_menu_overlay_800CF080;
extern struct UnkVoiceLine *D_menu_overlay_800CF154;
extern struct AnimChannelFull *D_menu_overlay_800CF158;
extern struct UnkVwingTrailNode *D_menu_overlay_800CF174;
extern s32 D_menu_overlay_800CF070;
extern f32 D_menu_overlay_800CF074;
extern u8 D_menu_overlay_800CF046;
extern u8 D_menu_overlay_800CF047;
extern u8 D_menu_overlay_800CF048;
extern char D_menu_overlay_800CF050[];
extern s8 D_menu_overlay_800CF151;
extern u8 D_menu_overlay_800CF160;
extern s8 D_menu_overlay_800CF161;
extern s8 D_menu_overlay_800CF162;
extern f32 D_menu_overlay_800CF164;
extern f32 D_menu_overlay_800CF168;
extern f32 D_menu_overlay_800CF16C;
extern f32 D_menu_overlay_800CF170;
extern f32 D_menu_overlay_800CFA60;
extern f32 D_menu_overlay_800CFA64;
extern f32 D_menu_overlay_800CCC4C;
extern s32 D_menu_overlay_800CCC50;
extern s8 D_menu_overlay_800CCC54;
extern s8 D_menu_overlay_800CCC55;
extern s8 D_menu_overlay_800CCC56;
extern s8 D_menu_overlay_800CCC57;
extern u8 *D_menu_overlay_800CCBF0;
extern u16 D_menu_overlay_800CC9D4;
extern u16 D_menu_overlay_800CCD08[];
extern struct UnkMenuSelectionState D_menu_overlay_800CEF40;

void updateMenuPerFrame(struct UnkMenuView *, f32, f32, u8, u8);
u8 handleNabooFlightInput(void **, struct NabooT16Ctx *, u8, f32, f32, u8, u16, u8);
struct UnkMenuView *setupMenuData(u8, u8, u8);
void setupCameraMatrices(void *);
void playMenuElementTransitionAnim(f32, u8, u8, u8, u8);
void updateUiSpriteScrollAndAlpha(struct some_ui_list_root *, f32, f32, s32);
void updateTieInterceptorAnimFlag(struct UnkMenuView *, u8);
void setMaterialFadeTargetIfIdle(struct UnkMaterialFade *, s32);
void resetMenuElementInputState(struct UnkMenuElementInput *);
void resetMenuSelectionGlobalState(void);
void initMenuElementScrollAnimParams(struct NabooT16Ctx *, f32, f32);
u16 handleNabooActionButtons(u8, s32, f32, struct UnkMenuView *, f32, u8);
void controllerSettingsScreen(u8 *, u8);
void updateShipPartAnimation(struct UnkMenuView *, f32);
void spawnMenuListItemSprite(struct some_ui_list_root *, u8);
void resetMaterialTextureEffectSlots(void);
void readAccountForSelectionScreen(void);
void playerVwingMainUpdate(void *, f32);
void loadControllerModel(struct UnkMenuRenderCtx *);
s32 integrateTieInterceptorPhysics(struct UnkTieSwapObj *, f32);
void initVwingHudAndSlotState(void);
void initCraftPreviewEffectWithRandom(struct UnkCraftPreviewState *, s32, s32, s32);
void *initControllerSettingsStructs(void);
void eliteRoguesMenuHandler(struct EliteRogueData *, struct EliteRoguesState *, u8, f32, f32);
void easeT16AnimationKeyframe(void **, u8 *, f32);
void easeAnimationKeyframe(struct UnkMenuView *, f32);
void driveFalconAnimationKeyframes(struct UnkMenuView *, f32);
void cueMenuScreenAudioA(void);
struct UnkMenuView *copyTieInterceptorAnimBuffer(struct UnkMenuView *);
void applyTieInterceptorSlotAnim(struct UnkMenuView *);
void animateVwingThrusterMaterial(void **, f32, f32, f32);
struct NabooT16Ctx *allocT16EffectContext(void);
struct UnkCraftPreviewEffect *allocCraftPreviewEffectObject(void);
void setVoiceLineLoopFlag(void *);
void applySaveSlotToMissionState(u8);
void createAccountProfile(u8 *, u8);
void initIdleDemoTimersAndSave(void);
struct UnkVoiceLine *mallocVoiceLineStruct(u16 *, f32, u8);
u8 tickMultiPartVoiceLine(struct UnkVoiceLine *, f32);

void menuControllerInput(u8 arg0, u8 flags) {
    char buf[64];
    struct rgba from;
    struct rgba color;
    u8 msg0;
    u8 msg1;
    u8 newGame;
    u8 bioBack;
    u8 titleIn;
    u8 done;
    u8 ctrlTitle;
    u8 loadSlot;
    u8 bg;
    u8 nameLen;
    u8 wipeStep;
    u8 bioStep;
    u8 bioCmd;
    u8 next;
    u8 delStep;
    u8 nameLen2;
    u8 sfxVol;
    u8 speechVol;
    u8 optItem;
    u8 optStep;
    u8 volStep;
    u8 volSel;
    u8 optSel;
    f32 prevFade;
    f32 thruster;
    f32 wipe;
    f32 volT;
    f32 idle;
    f32 ctrlT;
    f32 ctrlDir;
    f32 nameT;
    f32 loadT;
    f32 bioT;
    f32 demoWait;
    f32 titleFade;
    struct UnkCraftPreviewEffect *preview;
    struct UnkMenuView *saved;
    u8 *ctrl;
    struct EliteRoguesState *elite;
    struct UnkMenuView *view;
    struct ui_element *e;
    struct ui_element *w;
    struct UnkSettingsMenuEntry *ent;
    struct some_biography_thing *bio;
    struct UnkMaterialTextureEffectSlot *slot;
    u8 *vol;
    char *txt;
    struct EliteRogueData *scores;
    u32 state;
    u8 old;
    u8 c;
    u16 i;
    u32 n;
    s32 keep;
    f32 dt;
    f32 fade;
    f32 colorT;
    f32 t;
    f32 y;

    newGame = 0;
    bioBack = 0;
    done = 0;
    loadSlot = 1;
    nameLen = 0;
    wipeStep = 0;
    bioStep = 0;
    bioCmd = 0;
    next = 0;
    delStep = 2;
    nameLen2 = 0;
    sfxVol = 0;
    speechVol = 0;
    optItem = 0;
    optStep = 0;
    volStep = 0;
    volSel = 0;
    optSel = 0;
    saved = NULL;
    elite = NULL;
    initVwingHudAndSlotState();
    cueMenuScreenAudioA();
    n = 0;
    loadControllerModel(&D_menu_overlay_800CF090);
    resetMaterialTextureEffectSlots();
    D_menu_overlay_800CF258 = allocT16EffectContext();
    thruster = 0.0f;
    prevFade = thruster;
    wipe = thruster;
    colorT = thruster;
    volT = thruster;
    nameT = thruster;
    loadT = thruster;
    bioT = thruster;
    spawnMenuListItemSprite(D_menu_overlay_800CF078, 0xF);
    preview = allocCraftPreviewEffectObject();
    ctrl = initControllerSettingsStructs();
    bg = (s16)rand() % 7;
    D_menu_overlay_800CF10C = spawnProjectileObject(2, 0x40, 0x20, 0);
    D_menu_overlay_800CF15C = allocFormatTextElement(D_menu_overlay_800CF10C, 0xC0, 0xA0, 0, 0, 0);
    insertLookupEntry(D_menu_overlay_800CF078, (struct ui_element_mk2 *)getStructField0xC(D_menu_overlay_800CF15C), 0x14);
    spawnHudReticleAtMeshBounds(D_menu_overlay_800CF078, (struct UnkReticleMesh *)D_menu_overlay_800CF15C, 8.0f, 0x14);

    slot = D_menu_overlay_800CF180;
    do {
        slot->unk00 = (s32)allocFormatTextElement(D_menu_overlay_800CF10C, 0x100, 0xA0, 0, 0x100, 0xA0);
        spawnHudReticleAtMeshBounds(D_menu_overlay_800CF078, (struct UnkReticleMesh *)slot->unk00, 12.0f, 0x14);
        w = getStructField0xC((struct some_texture_context *)slot->unk00);
        slot++;
        w->flags |= 0x20;
        insertLookupEntry(D_menu_overlay_800CF078, (struct ui_element_mk2 *)w, 0x14);
    } while (++n < 3);
    D_menu_overlay_800CF114 = loadNamedTextureDescriptor("hilite", 0x80, 0x20, 1);
    insertLookupEntry(D_menu_overlay_800CF078, (struct ui_element_mk2 *)getStructField0xC(D_menu_overlay_800CF114), 0x2D);
    strcpy(buf, "title");
    if (flags) {
        sprintf(buf, "back%d", bg + 1);
    }
    D_menu_overlay_800CF108 = buildScaledFormatTextElement(buf, 2, 0x40, 0x20, 0, D_main_bss_80138920);
    setChildPosFromI16Pair(D_menu_overlay_800CF108, -0x100, -0xE0);
    buildHudAmmoReadout();
    if (!(flags & 0xB)) {
        D_menu_overlay_800CF070 = playSongById(1, 1, (struct SNG_file_header *)findAudioChannelById(1), NULL);
    }
    state = 0;
    view = setupMenuData(state, arg0, flags);
    D_menu_overlay_800CF162 = 0;
    D_menu_overlay_800CF161 = 0;
    D_menu_overlay_800CF046 = 0;
    D_menu_overlay_800CF047 = 0;
    ctrlT = 0.0f;
    fade = ctrlT;
    ctrlTitle = 0;
    titleIn = 0;
    D_menu_overlay_800CF048 = 0;
    demoWait = 30.0f;
    idle = 23.2717f;
    D_menu_overlay_800CF164 = fade;
    D_menu_overlay_800CF168 = fade;
    D_menu_overlay_800CF074 = fade;
    D_menu_overlay_800CF16C = 1.0f;
    ctrlDir = fade;
    titleFade = fade;
    D_menu_overlay_800CFA60 = fade;
    D_menu_overlay_800CFA64 = fade;
    D_menu_overlay_800CF170 = fade;
    if (flags & 4) {
        state = 0xF;
        // original game bug, kept to match: resetMenuSelectionGlobalState returns nothing, its v0 is read as the state
        elite = ((struct EliteRoguesState * (*)(void))resetMenuSelectionGlobalState)();
        D_menu_overlay_800CFA64 = 1.0f;
        D_menu_overlay_800CFA60 = ctrlT;
        resetMenuElementInputState((struct UnkMenuElementInput *)view);
        setupMenuData(4, arg0, flags);
        flags &= ~4;
        updateMenuPerFrame(view, ctrlT, ctrlT, 1, 1);
        view->unk05 = 1;
    }
    if (flags & 8) {
        resetMenuElementInputState((struct UnkMenuElementInput *)view);
        setupMenuData(9, arg0, flags);
        updateMenuPerFrame(view, ctrlT, ctrlT, 1, 1);
        state = 0;
    }
    for (;;) {
        dt = advanceWrappingPhaseAccumulator();
        pollControllerInputs();
        setNewAndPreviousButtonsPressed();
        D_menu_overlay_800CF074 += dt * 30.0f;
        rand();
        if (titleIn == 0) {
            titleFade += dt * 3.0f;
            if (titleFade > 1.0f) {
                titleFade = 1.0f;
            }
            e = getStructField0xC(D_menu_overlay_800CF108);
            e->flags |= 2;
            e->rgba.r = (u32)(titleFade * 255.0f);
            e->rgba.g = (u32)(titleFade * 255.0f);
            e->rgba.b = (u32)(titleFade * 255.0f);
            e->rgba.a = 0xFF;
            if (titleFade == 1.0f) {
                titleIn = 1;
            }
        }
        D_menu_overlay_800CF174 = NULL;
        D_menu_overlay_800CF090.unk00 = 0;
        D_menu_overlay_800CF090.unk04 = 0;
        D_menu_overlay_800CF090.unk08 = 0;
        waitForPrevFrameDone();
        frameStartReset();
        D_menu_overlay_800CF090.unk0C = (s32)getStructField0xC(D_menu_overlay_800CF108);
        setupCameraMatrices(&D_menu_overlay_800CF090);
        initRenderStateArrays();
        D_menu_overlay_800CF090.unk0C = 0;
        switch (state) {
        case 0:
            if (view->unk04 == 0) {
                idle -= dt;
                if (idle < 0.0f) {
                    flags |= 2;
                    gGameSettings.unlockAndSettingsFlags[1] |= 0x20;
                    goto startTransition;
                }
            }
            if (flags & 1) {
                demoWait -= dt;
                if (demoWait < 0.0f) {
                    gGameSettings.languageSelect = 0;
                    goto back;
                }
            }
        menu:
            prevFade = fade;
            fade += dt;
            if (fade > 1.0f) {
                fade = 1.0f;
                old = view->unk94;
                if ((getControllerNewButtonsPressed(arg0) & 0xC00300) && view->kind[view->unk94] == 5) {
                    goto toggle;
                }
                if (getControllerNewButtonsPressed(arg0) & 0x500500) {
                    do {
                    down:
                        view->unk94++;
                        if (view->unk94 == view->count) {
                            view->unk94 = 0;
                        }
                        if (D_menu_overlay_800CF048 != 0 && view->kind[view->unk94] == 5) {
                            ent = &D_menu_overlay_800CC974[view->entry[view->unk94]];
                            if (ent->unk4 != 0 && ent->unk6 == 4) {
                                goto down;
                            }
                        }
                    } while (!((view->unk98 >> view->unk94) & 1) || view->kind[view->unk94] == 0 || view->kind[view->unk94] == 0xD);
                }
                if (getControllerNewButtonsPressed(arg0) & 0xA00A00) {
                    do {
                    up:
                        view->unk94--;
                        if (view->unk94 == 0xFF) {
                            view->unk94 = view->count - 1;
                        }
                        if (D_menu_overlay_800CF048 != 0 && view->kind[view->unk94] == 5) {
                            ent = &D_menu_overlay_800CC974[view->entry[view->unk94]];
                            if (ent->unk4 != 0 && ent->unk6 == 4) {
                                goto up;
                            }
                        }
                    } while (!((view->unk98 >> view->unk94) & 1) || view->kind[view->unk94] == 0 || view->kind[view->unk94] == 0xD);
                }
                if (view->unk94 != old) {
                    bsearchFactor5TableByU16Key(0x17, 0x7F, 0x40);
                    view->unk9C = 0.0f;
                    view->unkA0 = 0.5f;
                }
                if (flags & 8) {
                    unsetControllerNewButtonsPressed(arg0, 0x4000);
                }
                if ((getControllerNewButtonsPressed(arg0) & 0x4000) && view->unk05 != view->unk04) {
                back:
                    bsearchFactor5TableByU16Key(0x6D, 0x64, 0x40);
                    serializeSettingsToSaveAndPersist();
                    if (view->unk04 == 7) {
                        state = 0xE;
                        nameT = 1.0f;
                        break;
                    }
                    state = 0xE;
                    goto previous;
                } else if (getControllerNewButtonsPressed(arg0) & 0x9000) {
                    switch (view->kind[view->unk94]) {
                    case 25:
                        bsearchFactor5TableByU16Key(0x6D, 0x64, 0x40);
                        next = view->unk05;
                        serializeSettingsToSaveAndPersist();
                        goto startTransition;
                    case 6:
                    case 7:
                    case 8:
                        bioCmd = view->kind[view->unk94];
                        break;
                    case 1:
                        bsearchFactor5TableByU16Key(0x18, 0x6E, 0x40);
                        next = view->entry[view->unk94];
                        if (next == 8) {
                            D_menu_overlay_800CF151 = -1;
                            D_menu_overlay_800CF150 = 0;
                        }
                    startTransition:
                        if (D_menu_overlay_800CF046 == 0) {
                            bg = (bg + (rand() & 3) + 1) % 7;
                        }
                        sprintf(buf, "back%d", bg + 1);
                        if (next == 0) {
                            strcpy(buf, "title");
                        }
                        if (flags & 2) {
                            strcpy(buf, "black");
                        }
                        if (D_menu_overlay_800CF046 == 0) {
                            enqueueFormatMessage(D_menu_overlay_800CF10C, buf);
                        }
                        state = 1;
                        break;
                    case 26:
                    demo:
                        bsearchFactor5TableByU16Key(0x18, 0x5F, 0x40);
                        flags |= 2;
                        gGameSettings.unlockAndSettingsFlags[1] |= 0x200;
                        goto startTransition;
                    case 3:
                        if (D_menu_overlay_800CF180[D_menu_overlay_800CF162].unk0C == 0) {
                            bsearchFactor5TableByU16Key(0x7B, 0x3C, 0x40);
                            state = 7;
                            nameLen = 0;
                            delStep = 0;
                            D_menu_overlay_800CCC4C = 1.0f;
                            initMenuElementScrollAnimParams(D_menu_overlay_800CF258, 0.65f, -14.0f);
                            setMaterialFadeTargetIfIdle((struct UnkMaterialFade *)view, (s32)getGameOrFrontText(0xAA));
                            D_menu_overlay_800CF170 = 0.0f;
                        } else {
                            bsearchFactor5TableByU16Key(0x18, 0x5F, 0x40);
                            loadSlot = 1;
                            applySaveSlotToMissionState(D_menu_overlay_800CF162);
                        startGame:
                            newGame = 1;
                            loadT = 1.0f;
                            state = 0xA;
                        }
                        break;
                    case 2:
                    launch:
                        if (!isPlayerShipActive()) {
                            updateTextOverlayLookupEntry(D_menu_overlay_800CF07C, (struct TextOverlayDims *)&D_menu_overlay_800CF090, 16.0f);
                            state = 3;
                            queueAudioVoiceCmd(0, 0x190, D_menu_overlay_800CF070, 1);
                        }
                        break;
                    case 5:
                    toggle:
                        ent = &D_menu_overlay_800CC974[(u16)view->entry[view->unk94]];
                        if (ent->unk4 == 1) {
                            gGameSettings.unlockAndSettingsFlags[1] ^= 1 << ent->unk6;
                        } else {
                            gGameSettings.unlockAndSettingsFlags[arg0] ^= 1 << ent->unk6;
                        }
                        bsearchFactor5TableByU16Key(0x6A, 0x64, 0x40);
                        updateTieInterceptorAnimFlag(view, arg0);
                        view->unk9C = 4.99f;
                        applyVolumeSettingsToMixer();
                        break;
                    case 11:
                        bsearchFactor5TableByU16Key(0x18, 0x5F, 0x40);
                        loadSlot = 0;
                        createAccountProfile((u8 *)view->text[0], D_menu_overlay_800CF162);
                        goto startGame;
                    case 12:
                        bsearchFactor5TableByU16Key(0x19, 0x64, 0x40);
                        D_menu_overlay_800CCC54 = 0;
                        wipeStep = 1;
                        wipe = 0.0f;
                        *(struct UnkFourBytes *)D_menu_overlay_800CF180[D_menu_overlay_800CF162].name = *(struct UnkFourBytes *)"---";
                        state = 9;
                        break;
                    case 9:
                        if (D_menu_overlay_800CF180[D_menu_overlay_800CF162].unk0C != 0) {
                            bsearchFactor5TableByU16Key(0x6A, 0x64, 0x40);
                            setMaterialFadeTargetIfIdle((struct UnkMaterialFade *)view, (s32)getGameOrFrontText(0xA9));
                            handleNabooActionButtons(1, state, dt, view, fade, arg0);
                            state = 0xB;
                        } else {
                            bsearchFactor5TableByU16Key(0x19, 0x64, 0x40);
                        }
                        break;
                    case 14:
                        bsearchFactor5TableByU16Key(0x18, 0x6E, 0x40);
                        optItem = 0;
                        optStep = 0;
                        colorT = 0.0f;
                        optSel = view->unk94;
                        from = getPlayerSlotFieldAt34(5, optSel)->rgba;
                        state = 0x10;
                        break;
                    case 15:
                        bsearchFactor5TableByU16Key(0x18, 0x6E, 0x40);
                        optItem = 1;
                        optStep = 0;
                        colorT = 0.0f;
                        optSel = view->unk94;
                        from = getPlayerSlotFieldAt34(5, optSel)->rgba;
                        state = 0x10;
                        break;
                    case 18:
                        applyMenuCheatCode(view->text[0]);
                        *(struct MenuDashString *)view->text[0] = *(struct MenuDashString *)"--------";
                        animateCraftSelectFlags(view, 1, 0);
                        nameLen2 = 0;
                        if (gGameSettings.cheatCodeFlags[0] & 0x20) {
                            goto demo;
                        }
                        if (gGameSettings.cheatCodeFlags[0] & 0x200000) {
                            bsearchFactor5TableByU16Key(0x18, 0x5F, 0x40);
                            flags |= 2;
                            goto startTransition;
                        }
                        if (gGameSettings.cheatCodeFlags[0] & 0x02000000) {
                            bsearchFactor5TableByU16Key(0x18, 0x5F, 0x40);
                            flags |= 2;
                            goto startTransition;
                        }
                        break;
                    case 21:
                        bsearchFactor5TableByU16Key(0x6A, 0x64, 0x40);
                        state = 0x11;
                        volSel = 0;
                        volStep = 0;
                        break;
                    case 22:
                        bsearchFactor5TableByU16Key(0x6A, 0x64, 0x40);
                        state = 0x11;
                        volSel = 1;
                        volStep = 0;
                        break;
                    case 23:
                        bsearchFactor5TableByU16Key(0x6A, 0x64, 0x40);
                        state = 0x11;
                        volSel = 2;
                        volStep = 0;
                        break;
                    case 24:
                        bsearchFactor5TableByU16Key(0x18, 0x6E, 0x40);
                        freeTxtFile();
                        gGameSettings.languageSelect = view->entry[view->unk94];
                        loadGameOrFrontTxtFile("front_TXT");
                        if (gGameSettings.languageSelect != 0) {
                            gGameSettings.unlockAndSettingsFlags[1] &= ~0x10;
                        }
                        goto previous;
                    case 16:
                        switch (optItem) {
                        case 0:
                            keep = (u8)gGameSettings.unlockAndSettingsFlags[1] & 0x80;
                            initIdleDemoTimersAndSave();
                            serializeSettingsToSaveAndPersist();
                            if (keep) {
                                gGameSettings.unlockAndSettingsFlags[1] |= 0x80;
                            }
                            applyVolumeSettingsToMixer();
                            break;
                        case 1:
                            resetMixerVolumesAndFlags();
                            serializeSettingsToSaveAndPersist();
                            applyVolumeSettingsToMixer();
                            break;
                        }
                        bsearchFactor5TableByU16Key(0x18, 0x5F, 0x40);
                        optStep = 3;
                        break;
                    case 17:
                        bsearchFactor5TableByU16Key(0x19, 0x64, 0x40);
                        optStep = 3;
                        break;
                    case 19:
                        bsearchFactor5TableByU16Key(0x6D, 0x64, 0x40);
                        nameT = 1.0f;
                        state = 0xE;
                        break;
                    }
                }
            }
            updateMenuPerFrame(view, dt, fade, fade != prevFade, 1);
            break;
        case 1:
            if (fade > 0.0f) {
                fade -= dt;
                if (fade < 0.0f) {
                    fade = 0.0f;
                }
                updateMenuPerFrame(view, dt, fade, 1, 1);
                break;
            }
            if ((u8)pollServiceMessageByte(&msg0) || D_menu_overlay_800CF046 != 0) {
                initCraftPreviewEffectWithRandom((struct UnkCraftPreviewState *)preview, rand() & 3, (s32)D_menu_overlay_800CF108, (s32)D_menu_overlay_800CF10C);
                if (flags & 2) {
                    queueAudioVoiceCmd(0, 0x1F4, D_menu_overlay_800CF070, 1);
                }
                state = 2;
            }
            break;
        case 2:
            if ((u8)integrateTieInterceptorPhysics((struct UnkTieSwapObj *)preview, dt) || D_menu_overlay_800CF046 != 0) {
                if (flags & 2) {
                    done = 1;
                } else {
                    D_menu_overlay_800CF046 = 0;
                    switch (next) {
                    case 0:
                        state = 0;
                        idle = 23.2717f;
                        break;
                    case 5:
                        state = 4;
                        ctrlT = 0.0f;
                        ctrlDir = ctrlT;
                        thruster = ctrlT;
                        controllerSettingsScreen(ctrl, gGameSettings.controllerSetting);
                        break;
                    case 8:
                        state = 5;
                        bioBack = 0;
                        bioStep = 0;
                        break;
                    case 1:
                        state = 6;
                        readAccountForSelectionScreen();
                        D_menu_overlay_800CF164 = 0.0f;
                        break;
                    case 7:
                        bsearchFactor5TableByU16Key(0x7B, 0x3C, 0x40);
                        state = 0xD;
                        nameLen2 = 0;
                        nameT = 0.0f;
                        initMenuElementScrollAnimParams(D_menu_overlay_800CF258, 0.14f, -2.7f);
                        break;
                    case 4:
                        state = 0xF;
                        // original game bug, kept to match: resetMenuSelectionGlobalState returns nothing
                        elite = ((struct EliteRoguesState * (*)(void))resetMenuSelectionGlobalState)();
                        D_menu_overlay_800CFA60 = 0.0f;
                        D_menu_overlay_800CFA64 = 1.0f;
                        break;
                    default:
                        state = 0;
                        break;
                    }
                    resetMenuElementInputState((struct UnkMenuElementInput *)view);
                    setupMenuData(next, arg0, flags);
                    fade = 0.0f;
                }
            }
            break;
        case 3:
            fade -= dt;
            if (fade < 0.0f) {
                fade = 0.0f;
                if (accumulateShipThrottleCharge(D_menu_overlay_800CF07C, &D_menu_overlay_800CF090, dt)) {
                    done = 1;
                }
            }
            updateMenuPerFrame(view, dt, fade, 1, 1);
            break;
        case 4:
            if (ctrlDir != 0.0f) {
                ctrlT += ctrlDir * dt;
                if (ctrlT <= 0.0f) {
                    ctrlT = 0.0f;
                    ctrlDir = 0.0f;
                } else if (ctrlT >= 1.0f) {
                    ctrlDir = ctrlT = 0.0f;
                }
                if (ctrlTitle == 0 && ((ctrlT > 0.5f && ctrlDir > 0.0f) || (ctrlT < 0.5f && ctrlDir < 0.0f))) {
                    getControllerSettingsTitle(D_menu_overlay_800CF050);
                    view->title = D_menu_overlay_800CF050;
                    setPlayerSlotAnimationFlag(5, view->title, 9, (u16)view->pos[8].x - 0x100,
                                               (u16)view->pos[8].y + (view->baseY - 0x48 - view->count * 18));
                    ctrlTitle = 1;
                    view->unk9C = 0.0f;
                    controllerSettingsScreen(ctrl, gGameSettings.controllerSetting);
                }
            }
            if (ctrlDir == 0.0f) {
                if (getControllerNewButtonsPressed(arg0) & 0x800200) {
                    gGameSettings.controllerSetting = gGameSettings.controllerSetting == 0 ? 3 : gGameSettings.controllerSetting - 1;
                    bsearchFactor5TableByU16Key(0x7B, 0x41, 0x40);
                    ctrlTitle = 0;
                    ctrlT = 1.0f;
                    ctrlDir = -1.0f;
                }
                if (getControllerNewButtonsPressed(arg0) & 0x400100) {
                    gGameSettings.controllerSetting = gGameSettings.controllerSetting == 3 ? 0 : gGameSettings.controllerSetting + 1;
                    bsearchFactor5TableByU16Key(0x7B, 0x41, 0x40);
                    ctrlTitle = 0;
                    ctrlDir = 1.0f;
                }
            }
            goto menu;
        case 5:
            e = getStructField0xC(D_menu_overlay_800CF15C);
            positionHudSpriteOffset(D_menu_overlay_800CF078, D_menu_overlay_800CF078, (u8 *)D_menu_overlay_800CF15C, 0.0f);
            startPlayerSlotAnimationChannelLooping(D_menu_overlay_800CF158, dt);
            switch (bioStep) {
            case 0:
                e = getStructField0xC(D_menu_overlay_800CF15C);
                bio = &D_menu_overlay_800CC89C[D_menu_overlay_800CF150];
                e->texture_count = bio->unk08 >> 6;
                e->unknown0A = bio->unk0A >> 5;
                ((struct MciTextCtx *)D_menu_overlay_800CF15C)->unk30 = bio->unk08;
                ((struct MciTextCtx *)D_menu_overlay_800CF15C)->unk32 = bio->unk0A;
                copyMorphTargetVertices(D_menu_overlay_800CF15C, D_menu_overlay_800CF10C, 0);
                bioStep = 1;
                enqueueFormatMessage(D_menu_overlay_800CF15C, D_menu_overlay_800CC89C[D_menu_overlay_800CF150].unk04);
                setChildPosFromI16Pair(D_menu_overlay_800CF15C, D_menu_overlay_800CC89C[D_menu_overlay_800CF150].unk0C + 0xFF00,
                                       D_menu_overlay_800CC89C[D_menu_overlay_800CF150].unk0E + 0xFF20);
                queueAudioVoiceCmd(0x3C, 0x1F4, D_menu_overlay_800CF070, 0);
                break;
            case 1:
                if ((u8)pollServiceMessageByte(&msg1)) {
                    D_menu_overlay_800CF154 = mallocVoiceLineStruct(D_menu_overlay_800CC89C[D_menu_overlay_800CF150].unk18, 0.7f, 0x7D);
                    setMenuOverlayHeaderState(0xD, 0, 0x1A1);
                    bioT = 0.0f;
                    startPlayerSlotAnimationChannelFlagged(D_menu_overlay_800CF158, getGameOrFrontText(D_menu_overlay_800CC89C[D_menu_overlay_800CF150].unk12), 8);
                    setMenuOverlayHeaderState(2, 0x200, 0);
                    setLookupEntryField5ByKey(D_menu_overlay_800CF078, (struct ui_element_mk2 *)e, 1);
                    bioStep = 2;
                    e->rgba.a = 0;
                    e->flags |= 3;
                }
                break;
            case 2:
                bioT += dt;
                if (bioT > 1.0f) {
                    bioT = 1.0f;
                }
                e->rgba.a = (u32)(bioT * 255.0f);
                if (bioT == 1.0f) {
                    bioCmd = 0;
                    bioStep = 3;
                    e->flags &= 3;
                }
                break;
            case 3:
                if (getControllerNewButtonsPressed(arg0) & 0x4000) {
                    bioCmd = 6;
                }
                switch (bioCmd) {
                case 6:
                    bioBack = 1;
                    D_menu_overlay_800CF047 = 0;
                    bsearchFactor5TableByU16Key(0x6D, 0x64, 0x40);
                    goto bioLeave;
                case 8:
                    D_menu_overlay_800CF046 = 1;
                    D_menu_overlay_800CF047 = 1;
                    D_menu_overlay_800CF151 = 2;
                    D_menu_overlay_800CF150++;
                    bsearchFactor5TableByU16Key(0x18, 0x6E, 0x40);
                    goto bioLeave;
                case 7:
                    D_menu_overlay_800CF046 = 1;
                    D_menu_overlay_800CF047 = 1;
                    D_menu_overlay_800CF151 = 0;
                    D_menu_overlay_800CF150--;
                    bsearchFactor5TableByU16Key(0x18, 0x6E, 0x40);
                bioLeave:
                    markStructInitializedOnce((struct UnkInitOnceStruct *)D_menu_overlay_800CF158);
                    e->flags |= 3;
                    if (D_menu_overlay_800CF154 != NULL) {
                        setVoiceLineLoopFlag(D_menu_overlay_800CF154);
                    }
                    bioT = 0.0f;
                    bioStep = 4;
                    bioCmd = 0;
                    break;
                }
                unsetControllerNewButtonsPressed(arg0, 0x4000);
                goto menu;
            case 4:
                bioT += dt;
                if (bioT > 1.0f) {
                    bioT = 1.0f;
                }
                e->rgba.a = (u32)((1.0f - bioT) * 255.0f);
                if (bioT == 1.0f && isStructUninitialized((struct UnkInitOnceStruct *)D_menu_overlay_800CF158)) {
                    setLookupEntryField5ByKey(D_menu_overlay_800CF078, (struct ui_element_mk2 *)e, 0);
                    if (bioBack == 0) {
                        goto startTransition;
                    }
                    goto previous;
                }
                break;
            }
            break;
        case 6:
            easeAnimationKeyframe(view, dt);
            if (D_menu_overlay_800CF168 == 0.0f) {
                if (getControllerNewButtonsPressed(arg0) & 0x400100) {
                    bsearchFactor5TableByU16Key(0x17, 0x7F, 0x40);
                    D_menu_overlay_800CF168 = -1.0f;
                    D_menu_overlay_800CF161--;
                    D_menu_overlay_800CF164 = 1.0f - dt;
                    if (D_menu_overlay_800CF161 < 0) {
                        D_menu_overlay_800CF161 = 2;
                    }
                    D_menu_overlay_800CF160 = 0;
                }
                if (getControllerNewButtonsPressed(arg0) & 0x800200) {
                    bsearchFactor5TableByU16Key(0x17, 0x7F, 0x40);
                    D_menu_overlay_800CF168 = 1.0f;
                    D_menu_overlay_800CF161++;
                    if (D_menu_overlay_800CF161 == 3) {
                        D_menu_overlay_800CF161 = 0;
                    }
                    D_menu_overlay_800CF160 = 0;
                }
            }
            animateBannerOscillation(quadraticEaseInOut(floatModulo(D_menu_overlay_800CF164, 1.0f)) / 3.0f + (f32)D_menu_overlay_800CF161 / 3.0f);
            unsetControllerNewButtonsPressed(arg0, 0xC00300);
            if (D_menu_overlay_800CF164 != 0.0f && D_menu_overlay_800CF164 != 1.0f) {
                unsetControllerNewButtonsPressed(arg0, 0x9000);
                unsetControllerNewButtonsPressed(arg0, 0xF00);
                unsetControllerNewButtonsPressed(arg0, 0xF00000);
            }
            if (D_menu_overlay_800CF180[0].unk16 == 0 || D_menu_overlay_800CF180[1].unk16 == 0 || D_menu_overlay_800CF180[2].unk16 == 0) {
                unsetControllerNewButtonsPressed(arg0, 0x4000);
            } else if (getControllerNewButtonsPressed(arg0) & 0x4000) {
                bsearchFactor5TableByU16Key(0x6D, 0x64, 0x40);
                newGame = 0;
                loadT = 1.0f;
                state = 0xA;
                break;
            }
            goto menu;
        case 7:
            if (D_menu_overlay_800CCC4C > 0.0f) {
                D_menu_overlay_800CCC4C -= dt;
                if (D_menu_overlay_800CCC4C < 0.0f) {
                    D_menu_overlay_800CCC4C = 0.0f;
                }
            }
            t = (D_menu_overlay_800CCC4C < 0.5f) ? 0.5f : D_menu_overlay_800CCC4C;
            playMenuElementTransitionAnim(2.0f * (t - 0.5f), 1, 1, 0, 0);
            e = getStructField0xC((struct some_texture_context *)D_menu_overlay_800CF180[D_menu_overlay_800CF162].unk00);
            switch (delStep) {
            case 0:
                e->flags |= 1;
                e->rgba.a = (u32)(D_menu_overlay_800CCC4C * 255.0f);
                if (D_menu_overlay_800CCC4C == 0.0f) {
                    setLookupEntryField5ByKey(D_menu_overlay_800CF078, (struct ui_element_mk2 *)e, 0);
                    delStep = 1;
                    setCraftMaterialTextureByName(D_menu_overlay_800CF162, "level0");
                }
                break;
            case 1:
                if (D_menu_overlay_800CF180[D_menu_overlay_800CF162].unk16 != 0 && D_menu_overlay_800CF180[D_menu_overlay_800CF162].unk18 == 1.0f) {
                    delStep = 2;
                }
                break;
            case 2:
                if (nameLen == 3) {
                    applyTieInterceptorAnimState(view, 0, 1);
                    updateMenuPerFrame(view, dt, fade, 0, 1);
                    state = 8;
                    setMaterialFadeTargetIfIdle((struct UnkMaterialFade *)view, (s32)getGameOrFrontText(0xA8));
                }
                break;
            }
            if (D_menu_overlay_800CCC4C <= 0.0f) {
                D_menu_overlay_800CF170 += dt;
                if (D_menu_overlay_800CF170 > 1.0f) {
                    D_menu_overlay_800CF170 = 1.0f;
                }
                c = handleNabooFlightInput((void **)&D_menu_overlay_800CF090, D_menu_overlay_800CF258, arg0, quadraticEaseInOut(D_menu_overlay_800CF170), dt, 1, state, 1);
                if (D_menu_overlay_800CF258->rollVel == 0.0f) {
                    if (getControllerNewButtonsPressed(arg0) & 0x9000) {
                        if (nameLen < 3) {
                            view->text[0][nameLen++] = D_menu_overlay_800CCBF0[c];
                            bsearchFactor5TableByU16Key(0x31, 0x50, 0x40);
                            animateCraftSelectFlags(view, 1, 0);
                        } else {
                            bsearchFactor5TableByU16Key(0x19, 0x64, 0x40);
                        }
                    }
                    if (getControllerNewButtonsPressed(arg0) & 0x4000) {
                        if (nameLen != 0) {
                            bsearchFactor5TableByU16Key(0x7C, 0x7F, 0x40);
                            view->text[0][--nameLen] = '-';
                            animateCraftSelectFlags(view, 1, 0);
                        } else {
                            bsearchFactor5TableByU16Key(0x19, 0x64, 0x40);
                        }
                    }
                }
            }
            break;
        case 8:
            if (D_menu_overlay_800CCC4C < 1.0f) {
                D_menu_overlay_800CCC4C += dt;
                if (D_menu_overlay_800CCC4C > 1.0f) {
                    D_menu_overlay_800CCC4C = 1.0f;
                }
                handleNabooFlightInput((void **)&D_menu_overlay_800CF090, D_menu_overlay_800CF258, arg0, quadraticEaseInOut(1.0f - D_menu_overlay_800CCC4C), dt, 0, state, 0);
                playMenuElementTransitionAnim(D_menu_overlay_800CCC4C, 0, 1, 0, 0);
                break;
            }
            goto menu;
        case 9:
            getStructField0xC((struct some_texture_context *)D_menu_overlay_800CF180[D_menu_overlay_800CF162].unk00);
            switch (wipeStep) {
            case 1:
                wipe += 2.0f * dt;
                if (wipe > 1.0f) {
                    wipe = 1.0f;
                    setCraftMaterialTextureByName(D_menu_overlay_800CF162, "empty");
                    wipeStep = 2;
                }
                break;
            case 2:
                if (D_menu_overlay_800CF180[D_menu_overlay_800CF162].unk16 != 0 && D_menu_overlay_800CF180[D_menu_overlay_800CF162].unk18 == 1.0f) {
                    wipeStep = 3;
                }
                break;
            }
            if (D_menu_overlay_800CCC4C > 0.0f) {
                D_menu_overlay_800CCC4C -= dt;
                if (D_menu_overlay_800CCC4C < 0.0f) {
                    D_menu_overlay_800CCC4C = 0.0f;
                }
                t = (D_menu_overlay_800CCC4C > 0.5f) ? 1.0f - D_menu_overlay_800CCC4C : D_menu_overlay_800CCC4C;
                t = 1.0f - 2.0f * t;
                for (i = (*(u8 *)&D_menu_overlay_800CCC56 != 0) * 2; i < 5; i++) {
                    activateAnimationKeyframe(5, i, (u32)(t * 254.0f));
                }
                playMenuElementTransitionAnim(1.0f - D_menu_overlay_800CCC4C, 1, 0, 0, 0);
                activateAnimationKeyframe(5, 8, (u32)(fade * 85.0f * ((f32)getPlayerSlotFieldAt34(5, view->unk94)->rgba.a / 255.0f)));
                if (D_menu_overlay_800CCC4C < 0.5f && *(u8 *)&D_menu_overlay_800CCC54 == 0) {
                    applyTieInterceptorSlotAnim(view);
                    updateMenuPerFrame(view, dt, fade, 0, 1);
                    D_menu_overlay_800CCC54 = 1;
                }
            }
            if (D_menu_overlay_800CCC4C == 0.0f && (wipeStep == 0 || wipeStep == 3)) {
                state = 6;
                wipeStep = 0;
                D_menu_overlay_800CCC56 = 0;
                if (*(u8 *)&D_menu_overlay_800CCC55 != 0) {
                    state = 0xC;
                }
                D_menu_overlay_800CCC55 = 0;
            }
            break;
        case 10:
            loadT -= dt * 3.0f;
            if (loadT < 0.0f) {
                loadT = 0.0f;
            }
            playMenuElementTransitionAnim(loadT, 1, 0, 1, loadSlot ^ 1);
            if (loadT == 0.0f) {
                if (newGame == 0) {
                    view->unk05 = 0;
                    goto previous;
                }
                goto launch;
            }
            break;
        case 11:
            keep = handleNabooActionButtons(0, state, dt, view, fade, arg0);
            if (keep != 0xFFFF) {
                state = keep;
                break;
            }
            goto menu;
        case 12:
            switch (*(u8 *)&D_menu_overlay_800CCC57) {
            case 0:
                *(f32 *)&D_menu_overlay_800CCC50 += 2.0 * dt;
                if (*(f32 *)&D_menu_overlay_800CCC50 > 1.0f) {
                    *(f32 *)&D_menu_overlay_800CCC50 = 1.0f;
                }
                e = getStructField0xC((struct some_texture_context *)D_menu_overlay_800CF180[D_menu_overlay_800CF162].unk00);
                e->flags |= 1;
                e->rgba.a = (u32)((1.0f - *(f32 *)&D_menu_overlay_800CCC50) * 255.0f);
                if (*(f32 *)&D_menu_overlay_800CCC50 == 1.0f) {
                    setCraftMaterialTextureByName(D_menu_overlay_800CF162, "empty");
                    D_menu_overlay_800CCC57 = 1;
                }
                break;
            case 1:
                if (D_menu_overlay_800CF180[D_menu_overlay_800CF162].unk16 != 0 && D_menu_overlay_800CF180[D_menu_overlay_800CF162].unk18 == 1.0f) {
                    state = 6;
                }
                break;
            }
            break;
        case 13:
            nameT += dt;
            if (nameT > 1.0f) {
                nameT = 1.0f;
            }
            if (view->unk94 == 0) {
                c = handleNabooFlightInput((void **)&D_menu_overlay_800CF090, D_menu_overlay_800CF258, arg0, quadraticEaseInOut(nameT), dt, 1, state, 1);
                if (D_menu_overlay_800CF258->rollVel == 0.0f) {
                    if (getControllerNewButtonsPressed(arg0) & 0x9000) {
                        if (nameLen2 < 8) {
                            view->text[0][nameLen2++] = D_menu_overlay_800CCBF0[c];
                            bsearchFactor5TableByU16Key(0x31, 0x50, 0x40);
                            animateCraftSelectFlags(view, 1, 0);
                        } else {
                            bsearchFactor5TableByU16Key(0x19, 0x64, 0x40);
                        }
                    }
                    if (getControllerNewButtonsPressed(arg0) & 0x4000) {
                        if (nameLen2 != 0) {
                            bsearchFactor5TableByU16Key(0x7C, 0x7F, 0x40);
                            view->text[0][--nameLen2] = '-';
                            animateCraftSelectFlags(view, 1, 0);
                        } else {
                            bsearchFactor5TableByU16Key(0x19, 0x64, 0x40);
                        }
                    }
                }
                unsetControllerNewButtonsPressed(arg0, 0xC04300);
            } else {
                unsetControllerNewButtonsPressed(arg0, 0xC00300);
                handleNabooFlightInput((void **)&D_menu_overlay_800CF090, D_menu_overlay_800CF258, arg0, quadraticEaseInOut(nameT), dt, 0, state, 0);
                D_menu_overlay_800CF258->timer = 0.0f;
            }
            goto menu;
        case 14:
            nameT -= dt;
            if (nameT < 0.0f) {
                nameT = 0.0f;
            }
            handleNabooFlightInput((void **)&D_menu_overlay_800CF090, D_menu_overlay_800CF258, arg0, quadraticEaseInOut(nameT), dt, 0, state, 0);
            if (nameT != 0.0f) {
                break;
            }
            goto previous;
        case 15:
            scores = getSaveScratchBufferPtr();
            D_menu_overlay_800CFA60 += D_menu_overlay_800CFA64 * dt;
            if (D_menu_overlay_800CFA60 > 1.0f) {
                D_menu_overlay_800CFA60 = 1.0f;
            }
            if (D_menu_overlay_800CFA60 < 0.0f) {
                D_menu_overlay_800CFA60 = 0.0f;
            }
            eliteRoguesMenuHandler(scores, elite, arg0, dt, D_menu_overlay_800CFA60);
            if ((getControllerNewButtonsPressed(arg0) & 0xD000) && D_menu_overlay_800CFA60 == 1.0f) {
                D_menu_overlay_800CFA64 = -1.0f;
                bsearchFactor5TableByU16Key(0x6D, 0x64, 0x40);
            }
            if (D_menu_overlay_800CFA60 == 0.0f && D_menu_overlay_800CFA64 < 0.0f) {
                setLookupEntryField5ByKey(D_menu_overlay_800CF078, (struct ui_element_mk2 *)getStructField0xC(D_menu_overlay_800CF114), 0);
            previous:
                next = view->unk05;
                goto startTransition;
            }
            unsetControllerNewButtonsPressed(arg0, 0xD000);
            if (D_menu_overlay_800CFA64 < 0.0f) {
                fade = D_menu_overlay_800CFA60;
            }
            goto menu;
        case 16:
            switch (optStep) {
            case 0:
                colorT += dt;
                if (colorT > 1.0f) {
                    colorT = 1.0f;
                }
                updateMenuPerFrame(view, dt, 1.0f - colorT, 1, 0);
                color.r = (u32)(from.r * (1.0f - colorT) + mainMenuBrightYellowColor.r * colorT);
                color.g = (u32)(from.g * (1.0f - colorT) + mainMenuBrightYellowColor.g * colorT);
                color.b = (u32)(from.b * (1.0f - colorT) + mainMenuBrightYellowColor.b * colorT);
                color.a = (u32)(from.a * (1.0f - colorT) + mainMenuBrightYellowColor.a * colorT);
                setPlayerSlotEntryRGB(5, optSel, &color);
                activateAnimationKeyframe(5, optSel, color.a);
                activateAnimationKeyframe(5, 0xA, 0x55);
                activateAnimationKeyframe(5, 9, 0xFE);
                if (colorT == 1.0f) {
                    saved = copyTieInterceptorAnimBuffer(view);
                    optStep = 1;
                    view->unk98 |= 1 << optSel;
                    view->kind[optSel] = 0;
                }
                break;
            case 1:
                colorT -= dt;
                if (colorT < 0.0f) {
                    colorT = 0.0f;
                }
                updateMenuPerFrame(view, dt, 1.0f - colorT, 1, 0);
                activateAnimationKeyframe(5, optSel, 0xFE);
                activateAnimationKeyframe(5, 0xA, 0x55);
                activateAnimationKeyframe(5, 9, 0xFE);
                if (colorT == 0.0f) {
                    colorT = 0.0f;
                    optStep = 2;
                }
                break;
            case 2:
                goto menu;
            case 3:
                colorT += dt;
                if (colorT > 1.0f) {
                    colorT = 1.0f;
                }
                updateMenuPerFrame(view, dt, 1.0f - colorT, 1, 0);
                activateAnimationKeyframe(5, optSel, 0xFE);
                activateAnimationKeyframe(5, 0xA, 0x55);
                activateAnimationKeyframe(5, 9, 0xFE);
                if (colorT == 1.0f) {
                    zmemcpy((u8 *)view, (u8 *)saved, 0xF8);
                    colorT = 0.0f;
                    animateCraftSelectFlags(view, view->unk98, 0);
                    optStep = 4;
                    updateTieInterceptorAnimFlag(view, arg0);
                }
                break;
            case 4:
                colorT += dt;
                if (colorT > 1.0f) {
                    colorT = 1.0f;
                }
                updateMenuPerFrame(view, dt, colorT, 1, 0);
                activateAnimationKeyframe(5, optSel, 0xFE);
                activateAnimationKeyframe(5, 0xA, 0x55);
                activateAnimationKeyframe(5, 9, 0xFE);
                if (colorT == 1.0f) {
                    view->unkA0 = 0.0f;
                    state = 0;
                }
                break;
            }
            break;
        case 17:
            vol = &gGameSettings.musicVolume;
            y = view->unk94 * 0x24 - view->count * 18 + view->baseY + view->pos[view->unk94].y + 7;
            switch (volStep) {
            case 0:
                sfxVol = gGameSettings.soundFxVolume;
                speechVol = gGameSettings.speechVolume;
                txt = getGameOrFrontText(0xB7);
                volT = 0.0f;
                setPlayerSlotAnimationFlag(8, txt, 1, -0x155, y + 2.0f);
                volStep = 1;
                setPlayerSlotAnimationFlag(8, getGameOrFrontText(0xB8), 2, -0xA8, y + 2.0f);
                setPlayerSlotEntryRGB(8, 1, &mainMenuGreyColor);
                samplePlayerAnimChannel(8, 1, 1.0f);
                setPlayerSlotEntryRGB(8, 2, &mainMenuGreyColor);
                samplePlayerAnimChannel(8, 2, 1.0f);
            case 1:
                volT += dt * 3.0f;
                if (volT > 1.0f) {
                    volT = 1.0f;
                }
                updateUiSpriteScrollAndAlpha(D_menu_overlay_800CF078, volT, y, vol[volSel]);
                activateAnimationKeyframe(5, view->unk94, (u32)((1.0f - volT * 0.75f) * 254.0f));
                activateAnimationKeyframe(8, 1, (u32)(volT * 254.0f));
                activateAnimationKeyframe(8, 2, (u32)(volT * 254.0f));
                if (volT == 1.0f) {
                    volStep = 2;
                }
                break;
            case 2:
                if (sfxVol != vol[1] && !(readControllerInputs(arg0) & 0xC00300)) {
                    bsearchFactor5TableByU16Key((rand() & 1) ? 0x1A : 0xB, 0x7F, 0x40);
                    sfxVol = vol[1];
                }
                if (speechVol != vol[2] && !(readControllerInputs(arg0) & 0xC00300) && D_menu_overlay_800CF154 == NULL) {
                    keep = rand();
                    D_menu_overlay_800CC9D4 = D_menu_overlay_800CCD08[keep & 3];
                    D_menu_overlay_800CF154 = mallocVoiceLineStruct(&D_menu_overlay_800CC9D4, 0.7f, 0x7F);
                    speechVol = vol[2];
                }
                if (readControllerInputs(arg0) & 0x800200) {
                    if (vol[volSel] != 0) {
                        vol[volSel]--;
                        applyVolumeSettingsToMixer();
                    }
                }
                if (readControllerInputs(arg0) & 0x400100) {
                    if ((s8)vol[volSel] >= 0) {
                        vol[volSel]++;
                        applyVolumeSettingsToMixer();
                    }
                }
                updateUiSpriteScrollAndAlpha(D_menu_overlay_800CF078, volT, y, vol[volSel]);
                D_menu_overlay_800CF048 = vol[2] == 0;
                updateTieInterceptorAnimFlag(view, arg0);
                if (getControllerNewButtonsPressed(arg0) & 0xD000) {
                    bsearchFactor5TableByU16Key(0x18, 0x6E, 0x40);
                    volT = 0.0f;
                    volStep = 3;
                }
                break;
            case 3:
                volT += dt * 3.0f;
                if (volT > 1.0f) {
                    volT = 1.0f;
                }
                t = 1.0f - volT;
                updateUiSpriteScrollAndAlpha(D_menu_overlay_800CF078, t, y, vol[volSel]);
                activateAnimationKeyframe(5, view->unk94, (u32)((1.0f - t * 0.75f) * 254.0f));
                activateAnimationKeyframe(8, 1, (u32)((1.0f - volT) * 254.0f));
                activateAnimationKeyframe(8, 2, (u32)((1.0f - volT) * 254.0f));
                if (volT == 1.0f) {
                    state = 0;
                }
                break;
            }
            unsetControllerNewButtonsPressed(arg0, 0xD000);
            unsetControllerNewButtonsPressed(arg0, 0xC00300);
            unsetControllerNewButtonsPressed(arg0, 0x300C00);
            goto menu;
        }
        setMaterialTextureByName(0, NULL, dt);
        // original game bug, kept to match: called with an extra argument, so arg1 is always 1.0f
        ((void (*)(void *, f32, f32))playerVwingMainUpdate)(&D_menu_overlay_800CF090, 1.0f, D_menu_overlay_800CF074);
        tickMenuOptionEntry(0);
        driveFalconAnimationKeyframes(view, dt);
        e = getStructField0xC((struct some_texture_context *)D_menu_overlay_800CF180[D_menu_overlay_800CF162].unk00);
        if (getLookupEntryField5(D_menu_overlay_800CF078, (struct ui_element_mk2 *)e) & 0xFF) {
            applyCraftSlotAnimations(((struct ui_element_mk2 *)e)->rgba.a / 255.0f * D_menu_overlay_800CF16C);
        }
        for (i = 0; i < 3; i++) {
            positionHudSpriteOffset(D_menu_overlay_800CF078, D_menu_overlay_800CF078, (u8 *)D_menu_overlay_800CF180[i].unk00, -2.0f);
        }
        if (D_menu_overlay_800CF154 != NULL && tickMultiPartVoiceLine(D_menu_overlay_800CF154, dt) == 1) {
            queueAudioVoiceCmd(0x78, 0x1F4, D_menu_overlay_800CF070, 0);
            D_menu_overlay_800CF154 = NULL;
        }
        if (state == 2) {
            initVec4TripletFromArgs((f32 (*)[3])((u8 *)preview->unk14 + 0x20), 0.35664f, 0.14275f, 1.0f);
            addVec3At0x24((f32 (*)[3])((u8 *)preview->unk14 + 0x20), -0.00168f, -0.00081f, 2.41421f);
            if ((*(s32 *)((u8 *)preview->unk14 + 4) = D_menu_overlay_800CF090.unk00) != 0) {
                *(s32 *)(*(u8 **)((u8 *)preview->unk14 + 4) + 4) = preview->unk14 + 4;
            }
            *(s32 *)((u8 *)preview->unk14 + 8) = 0;
            D_menu_overlay_800CF090.unk00 = preview->unk14 + 4;
        }
        if (!(flags & 2) || idle < 0.0f) {
            e = getStructField0xC(D_menu_overlay_800CF104);
            ((struct ui_element_mk2 *)e)->rgba.a = (u32)(fade * 255.0f);
            setLookupEntryField5ByKey(D_menu_overlay_800CF078, (struct ui_element_mk2 *)e, view->unk04 == 0);
            D_menu_overlay_800CF120.rgba.a = (u32)(fade * 128.0f);
            setLookupEntryField5ByKey(D_menu_overlay_800CF078, (struct ui_element_mk2 *)&D_menu_overlay_800CF120, view->unk04 == 0);
            e = getStructField0xC(D_menu_overlay_800CF110);
            ((struct ui_element_mk2 *)e)->rgba.a = (u32)(fade * 255.0f);
            setLookupEntryField5ByKey(D_menu_overlay_800CF078, (struct ui_element_mk2 *)e, view->unk04 == 0);
            updateShipPartAnimation(view, fade);
        }
        if (state == 4) {
            thruster += dt;
            if (thruster > 1.0f) {
                thruster = 1.0f;
            }
        } else {
            thruster -= dt;
            if (thruster < 0.0f) {
                thruster = 0.0f;
            }
        }
        t = ctrlT;
        if (t > 0.5f) {
            t = 1.0f - t;
        }
        if (thruster > 0.025f) {
            animateVwingThrusterMaterial((void **)&D_menu_overlay_800CF090, thruster, D_menu_overlay_800CF074, ctrlT);
            easeT16AnimationKeyframe((void **)&D_menu_overlay_800CF090, ctrl, thruster * (1.0f - 2.0f * t));
        }
        if (done == 1) {
            break;
        }
        D_menu_overlay_800CF090.unk08 = (s32)rebuildActiveDisplayObjectList(D_menu_overlay_800CF07C);
        D_menu_overlay_800CF090.unk0C = (s32)rebuildActiveDisplayObjectList(D_menu_overlay_800CF078);
        setupCameraMatrices(&D_menu_overlay_800CF090);
        if (D_menu_overlay_800CF174 != NULL) {
            initRenderStateArrays();
            D_menu_overlay_800CF090.unk08 = 0;
            D_menu_overlay_800CF090.unk0C = 0;
            D_menu_overlay_800CF090.unk00 = (s32)D_menu_overlay_800CF174;
            setupCameraMatrices(&D_menu_overlay_800CF090);
        }
        initRenderStateArrays();
        D_menu_overlay_800CF090.unk08 = (s32)rebuildActiveDisplayObjectList(D_menu_overlay_800CF080);
        D_menu_overlay_800CF090.unk0C = 0;
        D_menu_overlay_800CF090.unk00 = 0;
        setupCameraMatrices(&D_menu_overlay_800CF090);
        drawFrameProfilerBars();
        submitGfxFrame();
    }
    shutdownMenuMessagingAndSpeech(1);
    bufferArbiterProducerScanWait();
    destroyPlayerShipRecord(D_menu_overlay_800CF07C, &D_menu_overlay_800CF090);
    tickMusyXIfActive();
    while (!anyAudioSlotActive()) {
    }
    runMusyXTaskLocked();
}
#endif

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", D_menu_overlay_800A6644);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", D_menu_overlay_800A664C);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", D_menu_overlay_800A6654);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", D_menu_overlay_800A6658);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", D_menu_overlay_800A6664);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", D_menu_overlay_800A6670);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", D_menu_overlay_800A6678);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", D_menu_overlay_800A6680);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", D_menu_overlay_800A6684);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", D_menu_overlay_800A6688);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", D_menu_overlay_800A668C);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", D_menu_overlay_800A6690);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", D_menu_overlay_800A6694);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", D_menu_overlay_800A6698);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", D_menu_overlay_800A669C);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", D_menu_overlay_800A66A0);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", jtbl_menu_overlay_800A66A8);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", D_menu_overlay_800A66F0);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", D_menu_overlay_800A66F4);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", jtbl_menu_overlay_800A66F8);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", D_menu_overlay_800A6760);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", D_menu_overlay_800A6764);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", D_menu_overlay_800A6768);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", jtbl_menu_overlay_800A6770);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", D_menu_overlay_800A6794);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", D_menu_overlay_800A6798);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", D_menu_overlay_800A679C);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", D_menu_overlay_800A67A0);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", D_menu_overlay_800A67A4);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", jtbl_menu_overlay_800A67A8);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", D_menu_overlay_800A67BC);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", D_menu_overlay_800A67C0);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", D_menu_overlay_800A67C4);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", D_menu_overlay_800A67C8);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", D_menu_overlay_800A67CC);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", D_menu_overlay_800A67D0);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", D_menu_overlay_800A67D4);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", D_menu_overlay_800A67D8);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", D_menu_overlay_800A67DC);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", D_menu_overlay_800A67E0);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", D_menu_overlay_800A67E4);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", D_menu_overlay_800A67E8);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", D_menu_overlay_800A67EC);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", D_menu_overlay_800A67F0);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", D_menu_overlay_800A67F4);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", jtbl_menu_overlay_800A67F8);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", D_menu_overlay_800A680C);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", D_menu_overlay_800A6810);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", D_menu_overlay_800A6814);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", D_menu_overlay_800A6818);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", D_menu_overlay_800A681C);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", D_menu_overlay_800A6820);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", D_menu_overlay_800A6824);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", D_menu_overlay_800A6828);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", D_menu_overlay_800A682C);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", D_menu_overlay_800A6830);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", D_menu_overlay_800A6834);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", D_menu_overlay_800A6838);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", D_menu_overlay_800A683C);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", D_menu_overlay_800A6840);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", D_menu_overlay_800A6844);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", D_menu_overlay_800A6848);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", D_menu_overlay_800A684C);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", D_menu_overlay_800A6850);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", D_menu_overlay_800A6854);

extern char D_menu_overlay_800A6850[];
extern char D_menu_overlay_800A6854[];

void updateShipPartAnimation(struct UnkMenuView *arg0, f32 arg1) {
    u8 pal;
    struct ui_element_mk2 *a;
    struct ui_element_mk2 *b;
    f32 fv;

    pal = isViModeTypePal();
    if (arg0->unk04 == 0) {
        setPlayerSlotAnimationFlag(8, pal ? D_menu_overlay_800A6850 : D_menu_overlay_800A6854, 1, pal ? -0x41 : -0x4B, pal ? -0xBE : -0xC1);
        setPlayerSlotAnimationFlag(8, D_menu_overlay_800A6850, 2, -0x46, -0x93);
        a = getPlayerSlotFieldAt34(8, 1);
        b = getPlayerSlotFieldAt34(8, 2);
        a->rgba = mainMenuBlackColor;
        b->rgba = mainMenuGreyColor;
        fv = 0.6f;
        if (pal) {
            fv = 0.75f;
        }
        samplePlayerAnimChannel(8, 1, fv);
        samplePlayerAnimChannel(8, 2, 0.6f);
        a->height_scale = 0.625f;
        b->height_scale = 0.55f;
        activateAnimationKeyframe(8, 1, (u8)(arg1 * 254.0f));
        activateAnimationKeyframe(8, 2, (u8)(arg1 * 254.0f));
        a->width_scale = a->width_scale * 0.8f;
        b->width_scale = b->width_scale * 0.8f;
    }
}

void buildHudAmmoReadout(void) {
    char sp10[0x10];
    u16 var_a3;
    u16 var_a2;
    s32 var_a2_2;
    struct ui_element *temp_v0_2;

    D_menu_overlay_800CF104 = loadNamedTextureDescriptor("logo", 0x40U, 0x20U, 0U);
    temp_v0_2 = getStructField0xC(D_menu_overlay_800CF104);
    temp_v0_2->flags |= 3;
    temp_v0_2->width_scale = temp_v0_2->height_scale = 1.075f;
    setChildPosFromI16Pair(D_menu_overlay_800CF104, -0xD0, -0xC5);
    insertLookupEntry(D_menu_overlay_800CF078, temp_v0_2, 0x23U);
    zmemcpy(&D_menu_overlay_800CF120, temp_v0_2, sizeof(struct ui_element));
    D_menu_overlay_800CF120.xpos = temp_v0_2->xpos + 5.0f;
    D_menu_overlay_800CF120.ypos = temp_v0_2->ypos + 5.0f;
    D_menu_overlay_800CF120.rgba.r = 0;
    D_menu_overlay_800CF120.rgba.g = 0;
    D_menu_overlay_800CF120.rgba.b = 0;
    D_menu_overlay_800CF120.rgba.a = 0;
    D_menu_overlay_800CF120.texture_id_pointer = rs_malloc(temp_v0_2->texture_count * 2 * temp_v0_2->unknown0A, 0U);
    zmemcpy(D_menu_overlay_800CF120.texture_id_pointer, temp_v0_2->texture_id_pointer, temp_v0_2->texture_count * 2 * temp_v0_2->unknown0A);
    for (var_a3 = 0; var_a3 < temp_v0_2->unknown0A - 1; var_a3++) {
        for (var_a2 = 0; var_a2 < temp_v0_2->texture_count - 1; var_a2++) {
            D_menu_overlay_800CF120.texture_id_pointer[(var_a3 * temp_v0_2->texture_count) + var_a2] = 0xFFFF;
        }
    }
    insertLookupEntry(D_menu_overlay_800CF078, &D_menu_overlay_800CF120, 0x25U);
    // I wish it was written like this
    // var_a2_2 = 0;
    // if (gGameSettings.cheatCodeFlags[0] & CHEAT_MASK_ICHHELD) {
    //     var_a2_2 = 1;
    // }
    var_a2_2 = (gGameSettings.cheatCodeFlags[0] >> 7) & 1;
    if (gGameSettings.cheatCodeFlags[0] & CHEAT_MASK_PSYLOCK) {
        var_a2_2 = 2;
    }
    if (gGameSettings.cheatCodeFlags[0] & CHEAT_MASK_WUTZI) {
        var_a2_2 = 3;
    }
    if (gGameSettings.cheatCodeFlags[0] & CHEAT_MASK_BERGLOWE) {
        var_a2_2 = 4;
    }
    if (gGameSettings.cheatCodeFlags[0] & CHEAT_MASK_TIECK) {
        var_a2_2 = 5;
    }
    if (gGameSettings.cheatCodeFlags[0] & CHEAT_MASK_RUDIBUBI) {
        var_a2_2 = 6;
    }
    if (gGameSettings.cheatCodeFlags[0] & CHEAT_MASK_CHIPPIE) {
        var_a2_2 = 7;
    }
    if (gGameSettings.cheatCodeFlags[0] & CHEAT_MASK_TOBIASS) {
        var_a2_2 = 8;
    }
    if (gGameSettings.cheatCodeFlags[0] & CHEAT_MASK_SIRHISS) {
        var_a2_2 = 9;
    }
    if (gGameSettings.cheatCodeFlags[0] & CHEAT_MASK_HARDROCK) {
        var_a2_2 = 0xA;
    }
    if (gGameSettings.cheatCodeFlags[0] & CHEAT_MASK_THBPILOT) {
        var_a2_2 = 0xB;
    }
    if (gGameSettings.cheatCodeFlags[0] & CHEAT_MASK_FLYDODGE) {
        var_a2_2 = 0xC;
    }
    sprintf(&sp10, "the_head%d", var_a2_2);
    D_menu_overlay_800CF110 = loadNamedTextureDescriptor(&sp10, 0x20U, 0x20U, 0U);
    temp_v0_2 = getStructField0xC(D_menu_overlay_800CF110);
    temp_v0_2->flags |= 3;
    temp_v0_2->width_scale = 0.8f;
    setChildPosFromI16Pair(D_menu_overlay_800CF110, 0x83, -0x86);
    insertLookupEntry(D_menu_overlay_800CF078, temp_v0_2, 0x22U);
}


extern struct UnkMaterialTextureEffectSlot D_menu_overlay_800CF180[];


extern struct UnkFourBytes D_menu_overlay_800A6654;
extern struct some_texture_context *D_menu_overlay_800CF10C;
extern char D_menu_overlay_800A6678[];
s32 strlen(char *);
extern s8 D_menu_overlay_800CF161;
extern s8 D_menu_overlay_800CF162;

void readAccountForSelectionScreen(void) {
    u8 sp10[0x20];
    u8 sp30[0x18];
    u8 mask;
    s32 k;
    u32 i;
    u8 *acct;
    u8 lvl;
    u8 *arg;

    mask = getActiveAccountsBitmask();
    k = getAccountUnk51();
    D_menu_overlay_800CF162 = k;
    D_menu_overlay_800CF161 = (3 - (s8)k) % 3;
    i = 0;
    do {
        if ((mask >> i) & 1) {
            acct = (u8 *)getAccountDataPtr(i);
            D_menu_overlay_800CF180[i].unk0C = (s32)acct;
            lvl = acct[5];
            if (lvl > 0xF) {
                lvl = 0xF;
            }
            sprintf((char *)sp10, "level%d", lvl);
            rs_strcpy(D_menu_overlay_800CF180[i].name, (u8 *)D_menu_overlay_800CF180[i].unk0C);
            if (strlen((char *)D_menu_overlay_800CF180[i].name) != 3) {
                *(struct UnkFourBytes *)D_menu_overlay_800CF180[i].name = D_menu_overlay_800A6654;
            }
            D_menu_overlay_800CF180[i].unk14 = ((u8 *)D_menu_overlay_800CF180[i].unk0C)[4];
            parseAccountDataBytes((struct account_data *)D_menu_overlay_800CF180[i].unk0C, sp30);
            arg = sp30;
        } else {
            D_menu_overlay_800CF180[i].unk0C = 0;
            D_menu_overlay_800CF180[i].unk14 = 0;
            *(struct UnkFourBytes *)D_menu_overlay_800CF180[i].name = D_menu_overlay_800A6654;
            sprintf((char *)sp10, D_menu_overlay_800A6678);
            arg = NULL;
        }
        setupCraftAnimationFlagSet(arg);
        copyMorphTargetVertices((struct some_texture_context *)D_menu_overlay_800CF180[i].unk00, D_menu_overlay_800CF10C, i * 20);
        setCraftMaterialTextureByName(i, (char *)sp10);
        D_menu_overlay_800CF180[i].unk18 = 0;
        D_menu_overlay_800CF180[i].unk1C = 1.0f;
        i++;
    } while (i < 3);
    animateBannerOscillation((f32)D_menu_overlay_800CF161 / 3.0f);
}

void resetMaterialTextureEffectSlots(void) {
    u8 i;

    for (i = 0; i < 3; i++) {
        D_menu_overlay_800CF180[i].unk00 = 0;
        D_menu_overlay_800CF180[i].unk04 = 0;
        D_menu_overlay_800CF180[i].unk06 = 0;
        D_menu_overlay_800CF180[i].unk08 = 1.0f;
        D_menu_overlay_800CF180[i].unk0C = 0;
        D_menu_overlay_800CF180[i].unk14 = 0;
        D_menu_overlay_800CF180[i].unk16 = 0;
        D_menu_overlay_800CF180[i].unk18 = 0;
        D_menu_overlay_800CF180[i].unk20 = 0;
        D_menu_overlay_800CF180[i].unk21 = 0;
        D_menu_overlay_800CF180[i].unk41 = 3;
        D_menu_overlay_800CF180[i].unk1C = 1.0f;
        D_menu_overlay_800CF180[i].unk15 = 1;
        D_menu_overlay_800CF180[i].unk44 = 0;
    }
}

extern char D_menu_overlay_800A6678[];
s32 strlen(char *);
extern char D_menu_overlay_800CF1A1[];
extern s8 D_menu_overlay_800CF162;

void setMaterialTextureByName(u8 a, char *b, f32 c) {
    u8 sp10;
    u8 i;
    s32 j;
    s32 k;
    s32 m;
    u32 s4;
    struct UnkMaterialTextureEffectSlot *s0;
    struct UnkMaterialTextureEffectSlot *sl;
    struct UnkMaterialTextureEffectSlot *v1;
    struct ui_element *dst;
    f32 f;
    f32 g;
    u32 q;

    if (b != 0) {
        rs_strcpy((u8 *)&D_menu_overlay_800CF1A1[a * 0x48], (u8 *)b);
        (D_menu_overlay_800CF1A1 + a * 0x48)[0x20] = 4;
        return;
    }
    s4 = 0;
    i = 0;
    do {
        if (D_menu_overlay_800CF180[(u8)i].unk41 == 0) {
            s4 = pollServiceMessageByte(&sp10);
            break;
        }
        i++;
    } while ((u8)i < 3);
    j = 0;
    do {
        k = (D_menu_overlay_800CF162 + (u8)j);
        k %= 3;
        i = k;
        switch (D_menu_overlay_800CF180[(u8)i].unk41) {
        case 4:
            s0 = &D_menu_overlay_800CF180[(u8)i];
            if (0.0f < s0->unk18) {
                s0->unk18 = s0->unk18 - c;
            }
            if (s0->unk18 <= 0.0f) {
                s0->unk18 = 0.0f;
                s0->unk20 = enqueueFormatMessage(s0->unk00, (u8 *)D_menu_overlay_800CF180 + 0x21 + (u8)i * 0x48);
                s0->unk16 = 0;
                s0->unk41 = 0;
            }
            break;
        case 0:
            if ((u8)s4 == 1) {
                m = 0;
                do {
                    s0 = &D_menu_overlay_800CF180[(u8)m];
                    if (s0->unk20 == sp10) {
                        goto found;
                    }
                    m++;
                } while ((u8)m < 3);
            }
            break;
        case 1:
            v1 = &D_menu_overlay_800CF180[(u8)i];
            g = v1->unk18 - c;
            v1->unk18 = g;
            if (g < 0.0f) {
                v1->unk18 = 0.0f;
                v1->unk41 = 3;
            }
            break;
        // reached only from case 0; the label sits here to match the target block order
        found:
            s0->unk16 = 1;
            s0->unk41 = 2;
            s0->unk15 = rs_strcmp((u8 *)D_menu_overlay_800CF180 + 0x21 + (u8)m * 0x48, (u8 *)D_menu_overlay_800A6678) == 0;
            break;
        case 2:
            v1 = &D_menu_overlay_800CF180[(u8)i];
            g = v1->unk18 + c;
            v1->unk18 = g;
            if (1.0f < g) {
                v1->unk18 = 1.0f;
                v1->unk41 = 3;
            }
            break;
        case 3:
        default:
            break;
        }
        j++;
    } while ((u8)j < 3);
    i = 0;
    do {
        sl = &D_menu_overlay_800CF180[(u8)i];
        dst = getStructField0xC((struct some_texture_context *)sl->unk00);
        dst->flags &= ~3;
        f = sl->unk18 * sl->unk1C;
        if (0.0f < f) {
            if (f < 1.0f) {
                dst->flags |= 3;
            }
        }
        q = (u32)(f * 255.0f);
        i++;
        dst->rgba.a = q;
        setLookupEntryField5ByKey(D_menu_overlay_800CF078, (struct ui_element_mk2 *)dst, (q & 0xFF) != 0);
    } while ((u8)i < 3);
}

extern u8 D_menu_overlay_800CF160;
extern f32 D_menu_overlay_800CF164;
extern f32 D_menu_overlay_800CF168;
extern f32 D_menu_overlay_800CF16C;
extern s8 D_menu_overlay_800CF162;

void easeAnimationKeyframe(struct UnkMenuView *arg0, f32 arg1) {
    f32 temp_fs0;
    f32 temp_ft0;
    f32 var_fa0;
    f32 var_fs2;
    u8 i;

    var_fs2 = 1.0f;
    if (D_menu_overlay_800CF168 != 0.0f) {
        temp_ft0 = D_menu_overlay_800CF164 + ((D_menu_overlay_800CF168 * arg1) / 1.2717f);
        D_menu_overlay_800CF164 = temp_ft0;
        if ((temp_ft0 <= 0.0f) || (temp_ft0 >= 1.0f)) {
            D_menu_overlay_800CF168 = 0.0f;
            D_menu_overlay_800CF164 = 0.0f;
        }
        if (D_menu_overlay_800CF164 > 0.5f) {
            var_fa0 = 1.0f - (2.0f * (1.0f - D_menu_overlay_800CF164));
        } else {
            var_fa0 = 1.0f - (2.0f * D_menu_overlay_800CF164);
        }
        i = 0;
        var_fs2 = quadraticEaseInOut(var_fa0);
        temp_fs0 = var_fs2 * 254.0f;
        do {
            activateAnimationKeyframe(5, i, (u8)temp_fs0);
            i++;
        } while (i < 4);
        if ((((D_menu_overlay_800CF164 > 0.5f) && (D_menu_overlay_800CF168 > 0.0f)) || ((D_menu_overlay_800CF164 < 0.5f) && (D_menu_overlay_800CF168 < 0.0f))) && (D_menu_overlay_800CF160 == 0)) {
            D_menu_overlay_800CF162 = cycleAccountLabelText(arg0);
            animateCraftSelectFlags(arg0, 0xF, 0);
            D_menu_overlay_800CF160 = 1;
        }
    }
    D_menu_overlay_800CF16C = var_fs2;
}

extern s8 D_menu_overlay_800CF161;
extern u8 D_menu_overlay_800CF190[];
void setupCraftAnimationFlagSet(u8 *);

s32 cycleAccountLabelText(struct UnkMenuView *arg0) {
    u8 sp10[0x18];
    s8 k;
    u8 *e;
    s32 a0;
    u8 *p;

    k = (3 - D_menu_overlay_800CF161) % 3;
    arg0->text[0] = (char *)(D_menu_overlay_800CF190 + k * 0x48);
    e = D_menu_overlay_800CF190 + k * 0x48 - 0x10;
    arg0->text[1] = getGameOrFrontText(e[0x14] + 0x92);
    arg0->text[2] = (char *)(D_menu_overlay_800CF190 + ((k + 1) % 3) * 0x48);
    arg0->text[3] = (char *)(D_menu_overlay_800CF190 + ((k + 2) % 3) * 0x48);
    a0 = *(s32 *)(e + 0xC);
    if (a0 != 0) {
        parseAccountDataBytes((struct account_data *)a0, sp10);
        p = sp10;
    } else {
        p = NULL;
    }
    setupCraftAnimationFlagSet(p);
    return k & 0xFF;
}

void animateBannerOscillation(f32 arg0) {
    struct UnkMaterialTextureEffectSlot *s0;
    f32 fs0;
    f32 fs1;
    u32 i;
    struct ui_element *e;

    fs1 = arg0;
    if (D_menu_overlay_800CF168 > 0.0f) {
        fs1 -= 0.33333334f;
    }
    i = 0;
    do {
        s0 = &D_menu_overlay_800CF180[i];
        e = getStructField0xC((struct some_texture_context *)s0->unk00);
        fs0 = 2.0f * (fs1 + 0.5f) * 3.1415927f;
        s0->unk04 = (s16)(s32)(sinf(fs0 + (f32)i * 2.0944057f) * 180.0f - 128.0f);
        s0->unk06 = (s16)(s32)(cosf(fs0 + (f32)i * 2.0944057f) * 140.0f - 20.0f);
        s0->unk08 = (cosf(2.0f * fs1 * 3.1415927f + (f32)i * 2.0944057f) * 0.37f + 1.0f) - 0.37f;
        e->xpos = (f32)s0->unk04 + (1.0f - s0->unk08 * 512.0f / 640.0f) * 0.5f * 256.0f;
        e->ypos = (f32)s0->unk06 + (1.0f - s0->unk08) * 0.5f * 160.0f;
        e->width_scale = s0->unk08 * 512.0f / 640.0f;
        e->height_scale = s0->unk08;
        i++;
    } while (i < 3U);
}

void setupCraftAnimationFlagSet(u8 *arg0) {
    char sp18[0x40];
    u8 sp58[4];
    u8 var_a1;

    sp58[0] = sp58[1] = sp58[2] = sp58[3] = 0;
    if (arg0 != NULL) {
        for (var_a1 = 0; var_a1 < 0x13; var_a1++) {
            sp58[arg0[var_a1]]++;
        }
    }
    sprintf(&sp18, "~%d\n\n~~~~~~~~~%d\n\n~~~~~~~~%d", sp58[3], sp58[2], sp58[1]);
    // wtf is up with this string?
    setPlayerSlotAnimationFlag(8U, "\04\n\n\n\03\n\n\n\02", 1U, -0x74, -0x7F);
    setPlayerSlotAnimationFlag(8U, sp18, 2U, -0x7C, -0x7F);
    setPlayerSlotAnimationFlag(8U, sp18, 3U, -0x7B, -0x7D);
    relocateLookupEntryToNewKey(D_menu_overlay_800CF078, getPlayerSlotFieldAt34(8U, 1U), 0xFU);
    relocateLookupEntryToNewKey(D_menu_overlay_800CF078, getPlayerSlotFieldAt34(8U, 2U), 0xAU);
    relocateLookupEntryToNewKey(D_menu_overlay_800CF078, getPlayerSlotFieldAt34(8U, 3U), 0xCU);
    setPlayerSlotEntryRGB(8U, 1U, &mainMenuGreyColor);
    setPlayerSlotEntryRGB(8U, 2U, &mainMenuGreyColor);
    setPlayerSlotEntryRGB(8U, 3U, &mainMenuBlackColor);
    samplePlayerAnimChannel(8U, 1U, 1.0f);
    samplePlayerAnimChannel(8U, 2U, 1.2f);
    samplePlayerAnimChannel(8U, 3U, 1.2f);
    applyCraftSlotAnimations(0.0f);
}


extern struct UnkMenuRenderCtx D_menu_overlay_800CF090;

extern struct some_ui_list_root *D_menu_overlay_800CF080;
struct UnkVoiceLine;
extern struct UnkVoiceLine *D_menu_overlay_800CF154;
struct AnimChannelFull;
extern struct AnimChannelFull *D_menu_overlay_800CF158;
extern u8 D_main_bss_80130B62;
extern u16 D_menu_overlay_800CFA6C;

void initVwingHudAndSlotState(void) {
    D_menu_overlay_800CF090.unk10 = 0x200;
    D_menu_overlay_800CF090.unk14 = 0x1C0;
    D_menu_overlay_800CF090.unk18 = 0x100;
    D_menu_overlay_800CF090.unk04 = 0;
    D_menu_overlay_800CF090.unk08 = 0;
    D_menu_overlay_800CF090.unk0C = 0;
    D_menu_overlay_800CF090.unk1C = 0xE0;
    D_menu_overlay_800CF090.unk20 = 45.0f;
    D_menu_overlay_800CF090.unk24 = 0.1171875f;
    D_menu_overlay_800CF090.unk28 = 93.75f;
    setRenderStateFlagByteOne(0);
    selectRenderPresetByIndex(0);
    selectSecondaryPresetByIndex(0);
    clearVec4QuadStruct(D_menu_overlay_800CF090.unk2C);
    D_menu_overlay_800CF078 = allocateSlotTable(0x40);
    D_menu_overlay_800CF07C = allocateSlotTable(8);
    D_menu_overlay_800CF080 = allocateSlotTable(8);
    D_main_bss_8013889C = 0;
    allocAnimationPhasePool(4);
    D_menu_overlay_800CFA6C = load_full_header_image("frontend/gold_TM");
    loadFontAsset(1);
    loadCharTextureSet((u32)D_menu_overlay_800CF078, 5, 0xD, 0x20);
    loadCharTextureSet((u32)D_menu_overlay_800CF078, 8, 0x11, 0x400);
    loadCharTextureSet((u32)D_menu_overlay_800CF080, 0xB, 8, 0x200);
    resetPlayerSlotAllChannels(0xB, 0x14);
    setPlayerSlotEntryRGB(5, 8, &mainMenuBlackColor);
    setPlayerSlotEntryRGB(5, 0xA, &mainMenuBlackColor);
    setPlayerSlotEntryRGB(5, 0xC, &mainMenuBlackColor);
    resetPlayerSlotAllChannels(8, 0x14);
    resetPlayerSlotAllChannels(5, 0x14);
    relocateLookupEntryToNewKey(D_menu_overlay_800CF078, getPlayerSlotFieldAt34(5, 8), 0x19);
    relocateLookupEntryToNewKey(D_menu_overlay_800CF078, getPlayerSlotFieldAt34(5, 0xA), 0x19);
    relocateLookupEntryToNewKey(D_menu_overlay_800CF078, getPlayerSlotFieldAt34(5, 0xC), 0x19);
    setMenuOverlayHeaderCallback(getCraftStatIfThresholdMet);
    D_menu_overlay_800CF158 = initPlayerSlotAnimationChannelFull(8, 0x28, 0xE, -0xC8, -0x80, 0xB4, 1.35f);
    setPlayerSlotEntryRGB(8, 0xE, &mainMenuGreyColor);
    setMenuOverlayHeaderState(2, 0x200, 0);
    initNpcBookkeepingTables();
    initSpeechSubsystem(0, D_main_bss_80130B62);
    D_menu_overlay_800CF154 = 0;
    buildLevelSelectTextTextures(150.0f);
    initFormatMessageWorker(5);
}

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", D_menu_overlay_800A699C);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", D_menu_overlay_800A69BC);

struct UnkVwingTrailObj;
extern struct UnkVwingTrailObj *D_menu_overlay_800CF0F0[];
struct UnkVwingWndNode {
    struct meshdef1 *mesh;
};

struct UnkModelChildOwner;
struct UnkVwingWndNode *findModelChildNodeByName(struct UnkModelChildOwner *, u8 *);
extern struct UnkVwingWndNode *D_menu_overlay_800CFE10;
extern u16 D_menu_overlay_800CFA6C;

void loadVwingMeshAssets(u8 arg0, u8 arg1) {
    u8 i;
    struct UnkVwingWndNode *node;

    load_hmt_and_hob("gnrc_stuff/r_logo_ref", NULL, 0, 0);
    for (i = 0; i < (arg0 ? 3 : 1); i++) {
        D_menu_overlay_800CF0F0[i] = walkMeshdef0List("r_logo_ref");
        applyFlagsToMeshTreeOrList((void *)D_menu_overlay_800CF0F0[i], NULL, 0x460008, 0);
        if (arg0) {
            applyFlagsToMeshTreeOrList((void *)D_menu_overlay_800CF0F0[i], NULL, 0x200000, 0);
        }
    }
    if (arg1) {
        node = findModelChildNodeByName((void *)D_menu_overlay_800CF0F0[0], "wnd_a");
        node->mesh->unk0C &= ~8;
        node->mesh->unk0C |= 0x1000000;
        D_menu_overlay_800CFE10 = node;
        setMaterialFlagByIdInMeshTree(node->mesh, 0xFFFF, D_menu_overlay_800CFA6C);
    } else {
        D_menu_overlay_800CFE10 = NULL;
    }
}

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", D_menu_overlay_800A69F4);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", D_menu_overlay_800A6A0C);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", D_menu_overlay_800A6A14);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", D_menu_overlay_800A6A1C);

struct UnkMenuMat {
    f32 m[12];
};

extern f32 D_menu_overlay_800CF074;
void setupCameraMatrices(void *);

void buildVwingRenderMatrices(void **arg0, f32 arg1) {
    char buf[16];
    struct UnkMenuMat mat;
    f32 fx;
    u8 i;
    u8 *m;
    u8 *prev;

    setupCameraMatrices(arg0);
    initRenderStateArrays();
    *arg0 = NULL;
    if (arg1 > 0.05f) {
        fx = arg1 * 0.12f;
        arg1 = arg1 * 0.11f;
        initVec4TripletFromArgs((f32 (*)[3])&mat, fx, arg1, fx);
        composeRotationMatrixSlot0((f32 (*)[3])&mat, (sinf(D_menu_overlay_800CF074 / 45.0f) * 2.0f) + 2.5f);
        composeRotationMatrixSlot1((f32 (*)[3])&mat, sinf(D_menu_overlay_800CF074 / 35.0f) * 4.5f);
        addVec3At0x24((f32 (*)[3])&mat, 0, 0.1f, 2.41421f);
        i = 0;
        do {
            sprintf(buf, D_menu_overlay_800A6A1C, 1 - (i & 0xFF));
            m = (u8 *)lookupHmtMaterialByName(D_menu_overlay_800CF100, buf, NULL);
            do {
                *((struct UnkMenuMat *)(m + 0x1C)) = mat;
                prev = *arg0;
                *((u8 **)m) = prev;
                if (prev != 0) {
                    *((u8 **)(prev + 4)) = m;
                }
                *((s32 *)(m + 4)) = 0;
                *arg0 = m;
            } while (0);
            i += 1;
        } while (i < 2U);
        setupCameraMatrices(arg0);
        initRenderStateArrays();
        i = 0;
        *arg0 = NULL;
        do {
            sprintf(buf, D_menu_overlay_800A6A1C, 3 - (i & 0xFF));
            m = (u8 *)lookupHmtMaterialByName(D_menu_overlay_800CF100, buf, NULL);
            do {
                *((struct UnkMenuMat *)(m + 0x1C)) = mat;
                prev = *arg0;
                *((u8 **)m) = prev;
                if (prev != 0) {
                    *((u8 **)(prev + 4)) = m;
                }
                *((s32 *)(m + 4)) = 0;
                *arg0 = m;
            } while (0);
            i += 1;
        } while (i < 2U);
    }
}

void animateVwingThrusterMaterial(void **arg0, f32 arg1, f32 arg2, f32 arg3) {
    char buf[16];
    struct UnkMenuMat mat;
    f32 fv;
    f32 ft;
    s32 i;
    u8 *m;
    u8 *prev;

    if (arg1 > 0.05f) {
        fv = arg1 * 0.75f;
        initVec4TripletFromArgs((f32 (*)[3])&mat, fv, fv, fv);
        ft = quadraticEaseInOut(arg3);
        if (ft > 0.5f) {
            ft = 1.0f - ft;
        }
        ft = 1.0f - (ft / 1.4f);
        applyScaleToMat3x4((f32 (*)[3])&mat, ft, ft, ft);
        composeRotationMatrixSlot0((f32 (*)[3])&mat, (sinf(arg2 / 29.0f) * 3.5f) + 90.0f);
        composeRotationMatrixSlot1((f32 (*)[3])&mat, sinf(arg2 / 37.0f) * 3.5f);
        i = 0;
        composeRotationMatrixSlot2((f32 (*)[3])&mat, quadraticEaseInOut(arg1) * 360.0f);
        composeRotationMatrixSlot2((f32 (*)[3])&mat, quadraticEaseInOut(arg3) * 360.0f);
        addVec3At0x24((f32 (*)[3])&mat, 0, 0.5f, 15.0f);
        do {
            sprintf(buf, D_menu_overlay_800A6A1C, 4 - (i & 0xFF));
            m = (u8 *)lookupHmtMaterialByName(D_menu_overlay_800CF0EC, buf, NULL);
            do {
                *((struct UnkMenuMat *)(m + 0x1C)) = mat;
                prev = *arg0;
                *((u8 **)m) = prev;
                if (prev != 0) {
                    *((u8 **)(prev + 4)) = m;
                }
                *((s32 *)(m + 4)) = 0;
                *arg0 = m;
            } while (0);
            i += 1;
        } while (((u32)(i & 0xFF)) < 5U);
    }
}


struct UnkVwingTrailNode {
    struct UnkVwingTrailNode *next;
    struct UnkVwingTrailNode *prev;
};

struct UnkVwingTrailObj {
    u8 pad0[0xC];
    struct UnkVwingTrailNode link;
    u8 pad14[0x14];
    Mat4x3 mat; /* 0x28: the model transform */
};

extern struct UnkVwingTrailObj *D_menu_overlay_800CF0F0[];
extern struct UnkVwingTrailNode *D_menu_overlay_800CF174;

struct UnkVwingTrailList {
    struct UnkVwingTrailNode *head;
    void *unk4;
};

// A menu light: two light directions, each followed by its colour (setMenuObjectColorPreset sets the colours).
struct UnkMenuObjColor {
    u8 pad0[0x18];
    Vec3f dir0;
    f32 unk24;
    f32 unk28;
    f32 unk2C;
    u8 pad30[0x40];
    Vec3f dir1;
    f32 unk7C;
    f32 unk80;
    f32 unk84;
};
extern struct UnkMenuObjColor D_menu_overlay_800CCC58;
#define VWING_MAT (D_menu_overlay_800CF0F0[0]->mat)
#define VWING_MAT_OF(o) ((o)->mat)

void updateVwingTrailGeometry(struct UnkVwingTrailList *arg0, f32 arg1, f32 arg2) {
    f32 sp10[3];
    f32 temp_fs0;
    f32 temp_fv0;
    f32 s39;
    f32 s47;
    f32 s67;
    f32 s53;
    struct UnkVwingTrailNode *head;

    if (arg1 > 0.05f) {
        temp_fs0 = arg2 / 45.0f;
        temp_fv0 = sinf(temp_fs0); // temp needed: keeps the 800CCC58 address load after the call
        D_menu_overlay_800CCC58.dir1[0] = temp_fv0;
        D_menu_overlay_800CCC58.dir1[1] = cosf(temp_fs0);
        D_menu_overlay_800CCC58.dir1[2] = 0;
        normalize_vector(D_menu_overlay_800CCC58.dir1);
        sp10[0] = cosf((arg2 * 1.1f * 3.1415927f) / 180.0f) * 0.4f;
        sp10[1] = sinf((arg2 * 1.3f * 3.1415927f) / 180.0f) * 0.4f;
        sp10[2] = (sinf((arg2 * 3.1415927f) / 180.0f) * 0.1f) + 8.0f;
        trackResourceListWithMappingTables((struct OverlayMeshModel *)D_menu_overlay_800CFE10->mesh, D_menu_overlay_800CF0F0[0]->mat[0], sp10);
        temp_fv0 = arg1 * 1.65f * 1.075f;
        initVec4TripletFromArgs(VWING_MAT, temp_fv0, temp_fv0, temp_fv0);
        s39 = sinf(arg2 / 39.0f);
        s67 = sinf(arg2 / 67.0f); // both sinf calls before the multiplies, as in the target
        composeRotationMatrixSlot0(VWING_MAT, (s39 * 2.5f) + 180.0f + (s67 * 1.2f));
        s47 = sinf(arg2 / 47.0f);
        s53 = sinf(arg2 / 53.0f); // both sinf calls before the multiplies, as in the target
        composeRotationMatrixSlot1(VWING_MAT, (s47 * 2.5f) + (s53 * 1.1f));
        composeRotationMatrixSlot2(VWING_MAT, (quadraticEaseInOut(arg1) * 360.0f) + 180.0f);
        addVec3At0x24(VWING_MAT, 0.0f, -0.099999994f, 15.0f);
        arg0->unk4 = &D_menu_overlay_800CCC58;
        applyFlagsToMeshTreeOrList((void *)D_menu_overlay_800CF0F0[0], NULL, 0x20, 0x100000);
        D_menu_overlay_800CF0F0[0]->link.next = head = arg0->head; // chained form needed to match (load order)
        if (head != NULL) {
            D_menu_overlay_800CF0F0[0]->link.next->prev = &D_menu_overlay_800CF0F0[0]->link;
        }
        D_menu_overlay_800CF0F0[0]->link.prev = NULL;
        arg0->head = &D_menu_overlay_800CF0F0[0]->link;
    }
}

static inline f32 fabsfAsm(f32 x) { f32 r; __asm__ volatile("abs.s %0,%1" : "=f"(r) : "f"(x)); return r; }

static inline void linkVwingTrailNode(struct UnkVwingTrailObj *o, struct UnkVwingTrailNode *n) {
    o->link.next = D_menu_overlay_800CF174;
    if (D_menu_overlay_800CF174 != 0) {
        D_menu_overlay_800CF174->prev = n;
    }
    n->prev = 0;
    D_menu_overlay_800CF174 = n;
}

void playerVwingMainUpdate(void *arg0, f32 arg1) {
    u8 i;
    struct UnkMaterialTextureEffectSlot *slot;
    struct UnkVwingTrailObj *obj;
    u8 *mat;
    struct UnkVwingTrailNode *node;
    f32 fx;
    f32 ang;
    f32 fy;
    f32 sc;
    f32 av;

    if (arg1 > 0.05f) {
        i = 0;
        do {
            slot = &D_menu_overlay_800CF180[i];
            if (slot->unk15 != 0) {
                sc = arg1 * 0.4f * slot->unk08 * slot->unk18 * slot->unk1C;
                if (sc > 0.005f) {
                    fx = ((f32)slot->unk04 + 128.0f) * 0.0352f;
                    fy = ((f32)slot->unk06 + 160.0f) * 0.02842f - 2.3f;
                    obj = D_menu_overlay_800CF0F0[i];
                    mat = (u8 *)obj + 0x28;
                    initVec4TripletFromArgs((f32 (*)[3])mat, sc, sc, sc);
                    composeRotationMatrixSlot0((f32 (*)[3])mat, 180.0f);
                    slot->unk44 = slot->unk44 + (slot->unk08 * 0.5f + 2.0f);
                    ang = floatModulo(slot->unk44, 180.0f) - 90.0f;
                    node = &obj->link;
                    av = fabsfAsm(ang);
                    slot->unk44 = slot->unk44 + quadraticEaseInOut(av / 90.0f) * 3.5f;
                    composeRotationMatrixSlot1((f32 (*)[3])mat, ang);
                    composeRotationMatrixSlot2((f32 (*)[3])mat, 180.0f);
                    addVec3At0x24((f32 (*)[3])mat, fx, fy, 15.0f);
                    linkVwingTrailNode(obj, node);
                }
            }
            i++;
        } while (i < 3);
    }
}


struct ConcertHallEntry {
    char *name;
    s32 song; // song id, looked up in D_menu_overlay_800CD00C by menuSubtype02Handler
};

extern struct UnkMenuView gCurrentMenuData;
extern char D_menu_overlay_800A5FD4[];
extern struct MenuDashString D_menu_overlay_800A6658;
extern char D_menu_overlay_800CF050[];
extern s8 D_menu_overlay_800CF151;
extern struct ConcertHallEntry D_menu_overlay_800CCE1C[];
extern u16 languageTextIds[];
extern u8 gConcertHallDisplayIndex;
extern u8 D_main_bss_80130B2F;
extern u8 D_main_bss_80130B46;
extern s32 D_main_bss_80130B58;
u8 handleGameSettingsMenu(u8, struct UnkMenuView *, u8, u8, u8);
s32 strlen(char *);

struct UnkMenuView *setupMenuData(u8 kind, u8 port, u8 flags) {
    u8 n;
    struct ui_element_mk2 *v;

    n = 0;
    gCurrentMenuData.unk05 = kind;
    gCurrentMenuData.unk04 = kind;
    gCurrentMenuData.baseY = 0x28;
    gCurrentMenuData.unkA4 = 0.0f;
    gCurrentMenuData.unkAC = NULL;
    do {
        gCurrentMenuData.pos[n].x = 0;
        gCurrentMenuData.pos[n].y = 0;
        gCurrentMenuData.scale[n] = 1.0f;
        n++;
    } while (n < 8);
    gCurrentMenuData.pos[8].y = 0;
    gCurrentMenuData.pos[8].x = 0;
    gCurrentMenuData.unk94 = 0;
    n = 0;
    switch (kind) {
    case 0:
        gCurrentMenuData.title = D_menu_overlay_800A5FD4;
        gCurrentMenuData.baseY = 0xA5;
        gCurrentMenuData.text[n] = getGameOrFrontText(0xA2);
        gCurrentMenuData.kind[n] = 1;
        gCurrentMenuData.entry[n] = 1;
        n++;
        gCurrentMenuData.text[n] = getGameOrFrontText(0xA3);
        gCurrentMenuData.kind[n] = 1;
        gCurrentMenuData.entry[n] = 2;
        n++;
        gCurrentMenuData.pos[0].x = -0x9C;
        gCurrentMenuData.pos[1].x = -0x8F;
        break;
    case 1:
        gCurrentMenuData.title = getGameOrFrontText(0xA8);
        gCurrentMenuData.baseY = -0x23;
        gCurrentMenuData.text[n] = D_menu_overlay_800A5FD4;
        gCurrentMenuData.kind[n] = 3;
        n++;
        gCurrentMenuData.text[n] = D_menu_overlay_800A5FD4;
        gCurrentMenuData.kind[n] = 0;
        n++;
        gCurrentMenuData.text[n] = D_menu_overlay_800A5FD4;
        gCurrentMenuData.kind[n] = 0;
        n++;
        gCurrentMenuData.text[n] = D_menu_overlay_800A5FD4;
        gCurrentMenuData.kind[n] = 0;
        n++;
        gCurrentMenuData.text[n] = getGameOrFrontText(0xA9);
        gCurrentMenuData.kind[n] = 9;
        n++;
        cycleAccountLabelText(&gCurrentMenuData);
        gCurrentMenuData.pos[2].x = -0x46;
        gCurrentMenuData.pos[3].x = 0x46;
        gCurrentMenuData.pos[0].y = 0x8C;
        gCurrentMenuData.pos[1].y = 0x87;
        gCurrentMenuData.pos[2].y = 0xBB;
        gCurrentMenuData.pos[3].y = 0x97;
        gCurrentMenuData.pos[4].y = 0x9F;
        gCurrentMenuData.scale[0] = 0.9f;
        gCurrentMenuData.scale[1] = 0.6f;
        gCurrentMenuData.scale[2] = 0.6f;
        gCurrentMenuData.scale[3] = 0.6f;
        break;
    case 2:
        gCurrentMenuData.unk05 = 0;
        gCurrentMenuData.title = getGameOrFrontText(0xA3);
        if (D_main_bss_80130B58 & 0x180000) {
            gCurrentMenuData.text[n] = getGameOrFrontText(0xAB);
            gCurrentMenuData.kind[n] = 1;
            gCurrentMenuData.entry[n] = 8;
            n++;
            gCurrentMenuData.text[n] = getGameOrFrontText(0xAC);
            gCurrentMenuData.kind[n] = 1;
            gCurrentMenuData.entry[n] = 4;
            n++;
            gCurrentMenuData.text[n] = getGameOrFrontText(0xDB);
            gCurrentMenuData.kind[n] = 0x1A;
            n++;
            gCurrentMenuData.text[n] = getGameOrFrontText(0xAD);
            gCurrentMenuData.kind[n] = 1;
            gCurrentMenuData.entry[n] = 7;
            n++;
            gCurrentMenuData.text[n] = getGameOrFrontText(0xAE);
            gCurrentMenuData.kind[n] = 1;
            gCurrentMenuData.entry[n] = 3;
            n++;
            gCurrentMenuData.text[n] = getGameOrFrontText(0xAF);
            gCurrentMenuData.kind[n] = 1;
            gCurrentMenuData.entry[n] = 6;
            n++;
            gCurrentMenuData.text[n] = getGameOrFrontText(0xB0);
            gCurrentMenuData.kind[n] = 1;
            gCurrentMenuData.entry[n] = 5;
            n++;
            gCurrentMenuData.text[n] = getGameOrFrontText(0xA4);
            gCurrentMenuData.kind[n] = 0x19;
            n++;
            gCurrentMenuData.baseY = 0x14;
            gCurrentMenuData.pos[8].y = 0xA;
            gCurrentMenuData.pos[7].y = 0x14;
            gCurrentMenuData.pos[6].y = 0x14;
            gCurrentMenuData.pos[5].y = 0x14;
            gCurrentMenuData.pos[4].y = 0x14;
        } else {
            gCurrentMenuData.text[n] = getGameOrFrontText(0xAB);
            gCurrentMenuData.kind[n] = 1;
            gCurrentMenuData.entry[n] = 8;
            n++;
            gCurrentMenuData.text[n] = getGameOrFrontText(0xAC);
            gCurrentMenuData.kind[n] = 1;
            gCurrentMenuData.entry[n] = 4;
            n++;
            gCurrentMenuData.text[n] = getGameOrFrontText(0xAD);
            gCurrentMenuData.kind[n] = 1;
            gCurrentMenuData.entry[n] = 7;
            n++;
            gCurrentMenuData.text[n] = D_menu_overlay_800A5FD4;
            n++;
            gCurrentMenuData.text[n] = getGameOrFrontText(0xAE);
            gCurrentMenuData.kind[n] = 1;
            gCurrentMenuData.entry[n] = 3;
            n++;
            gCurrentMenuData.text[n] = getGameOrFrontText(0xAF);
            gCurrentMenuData.kind[n] = 1;
            gCurrentMenuData.entry[n] = 6;
            n++;
            gCurrentMenuData.text[n] = getGameOrFrontText(0xB0);
            gCurrentMenuData.kind[n] = 1;
            gCurrentMenuData.entry[n] = 5;
            n++;
            gCurrentMenuData.text[n] = getGameOrFrontText(0xA4);
            gCurrentMenuData.kind[n] = 0x19;
            n++;
            gCurrentMenuData.baseY = 0x1E;
            gCurrentMenuData.pos[8].y = 0xA;
            gCurrentMenuData.pos[7].y = -0xA;
            gCurrentMenuData.pos[6].y = -0xA;
            gCurrentMenuData.pos[5].y = -0xA;
            gCurrentMenuData.pos[4].y = -0xA;
        }
        break;
    case 3:
        gCurrentMenuData.unk05 = 2;
        gCurrentMenuData.title = getGameOrFrontText(0xAE);
        n = handleGameSettingsMenu(port, &gCurrentMenuData, 3, n, 0);
        sprintf(D_menu_overlay_800CF050, "%s: %s", getGameOrFrontText(0xB2),
                getGameOrFrontText(languageTextIds[D_main_bss_80130B46]));
        if ((u8)isViModeTypePal()) { // the caller masks the s32 result to u8
            gCurrentMenuData.text[n] = getGameOrFrontText(0xB2);
            gCurrentMenuData.kind[n] = 1;
            gCurrentMenuData.entry[n] = 9;
            n++;
        } else {
            gCurrentMenuData.text[n] = D_menu_overlay_800A5FD4;
            n++;
        }
        gCurrentMenuData.text[n] = getGameOrFrontText(0xB3);
        gCurrentMenuData.kind[n] = 0xE;
        n++;
        gCurrentMenuData.text[n] = getGameOrFrontText(0xA4);
        gCurrentMenuData.kind[n] = 0x19;
        n++;
        break;
    case 4:
        gCurrentMenuData.unk05 = 2;
        gCurrentMenuData.title = getGameOrFrontText(0xAC);
        gCurrentMenuData.baseY = -0x5A;
        gCurrentMenuData.text[n] = getGameOrFrontText(0xA4);
        gCurrentMenuData.kind[n] = 0x19;
        n++;
        gCurrentMenuData.pos[0].y = 0xFA;
        break;
    case 8:
        gCurrentMenuData.unk05 = 2;
        gCurrentMenuData.title = getGameOrFrontText(D_menu_overlay_800CC89C[D_menu_overlay_800CF150].unk00);
        gCurrentMenuData.baseY = -0x28;
        if (D_menu_overlay_800CF150 > 0) {
            gCurrentMenuData.text[n] = "<<<";
            gCurrentMenuData.kind[n] = 7;
            n++;
        } else {
            gCurrentMenuData.text[n] = D_menu_overlay_800A5FD4;
            gCurrentMenuData.kind[n] = 0;
            n++;
        }
        gCurrentMenuData.text[n] = getGameOrFrontText(0xA4);
        gCurrentMenuData.kind[n] = 6;
        n++;
        if (D_menu_overlay_800CF150 < (u8)hasKasanMoorDefected(D_main_bss_80130B2F)) { // masked to u8 by the caller
            gCurrentMenuData.text[n] = ">>>";
            gCurrentMenuData.kind[n] = 8;
            n++;
        } else {
            gCurrentMenuData.text[n] = D_menu_overlay_800A5FD4;
            gCurrentMenuData.kind[n] = 0;
            n++;
        }
        gCurrentMenuData.pos[0].x = -0x80;
        gCurrentMenuData.pos[2].x = 0x80;
        gCurrentMenuData.pos[0].y = 0x10B;
        gCurrentMenuData.pos[1].y = 0xE7;
        gCurrentMenuData.pos[2].y = 0xC3;
        gCurrentMenuData.pos[8].x = D_menu_overlay_800CC89C[D_menu_overlay_800CF150].unk10 + 0x80;
        gCurrentMenuData.pos[8].y = -0xA;
        {
            struct UnkMenuView *m = &gCurrentMenuData;
            u8 sel;

            if (D_menu_overlay_800CF151 != -1 && strlen(m->text[D_menu_overlay_800CF151]) != 0) {
                sel = D_menu_overlay_800CF151;
            } else {
                sel = 1;
            }
            m->unk94 = sel;
        }
        break;
    case 5:
        gCurrentMenuData.unk05 = 2;
        getControllerSettingsTitle(D_menu_overlay_800CF050);
        gCurrentMenuData.title = D_menu_overlay_800CF050;
        gCurrentMenuData.baseY = -0x5A;
        gCurrentMenuData.text[n] = getGameOrFrontText(0xA4);
        gCurrentMenuData.kind[n] = 0x19;
        n++;
        gCurrentMenuData.pos[0].y = 0x109;
        break;
    case 6:
        gCurrentMenuData.unk05 = 2;
        gCurrentMenuData.title = getGameOrFrontText(0xAF);
        gCurrentMenuData.text[n] = getGameOrFrontText(0xB4);
        gCurrentMenuData.kind[n] = 0x15;
        n++;
        gCurrentMenuData.text[n] = getGameOrFrontText(0xB5);
        gCurrentMenuData.kind[n] = 0x16;
        n++;
        gCurrentMenuData.text[n] = getGameOrFrontText(0xB6);
        gCurrentMenuData.kind[n] = 0x17;
        n++;
        n = handleGameSettingsMenu(port, &gCurrentMenuData, 6, n, 0);
        gCurrentMenuData.text[n] = D_menu_overlay_800A5FD4;
        n++;
        gCurrentMenuData.text[n] = getGameOrFrontText(0xB3);
        gCurrentMenuData.kind[n] = 0xF;
        n++;
        gCurrentMenuData.text[n] = getGameOrFrontText(0xA4);
        gCurrentMenuData.kind[n] = 0x19;
        n++;
        break;
    case 7:
        gCurrentMenuData.unk05 = 2;
        gCurrentMenuData.title = getGameOrFrontText(0xAD);
        gCurrentMenuData.baseY = -0x19;
        gCurrentMenuData.text[n] = "12345678";
        gCurrentMenuData.kind[n] = 0x14;
        n++;
        *(struct MenuDashString *)gCurrentMenuData.text[0] = D_menu_overlay_800A6658;
        gCurrentMenuData.text[n] = D_menu_overlay_800A5FD4;
        n++;
        gCurrentMenuData.text[n] = getGameOrFrontText(0xB9);
        gCurrentMenuData.kind[n] = 0x12;
        n++;
        gCurrentMenuData.text[n] = getGameOrFrontText(0xA4);
        gCurrentMenuData.kind[n] = 0x13;
        n++;
        gCurrentMenuData.pos[2].y = 0x8E;
        gCurrentMenuData.pos[3].x = -4;
        gCurrentMenuData.pos[3].y = 0xA5;
        gCurrentMenuData.scale[0] = 1.4f;
        break;
    case 9:
        gCurrentMenuData.unk05 = 3;
        gCurrentMenuData.title = getGameOrFrontText(0xB2);
        gCurrentMenuData.text[n] = getGameOrFrontText(0x7A);
        gCurrentMenuData.kind[n] = 0x18;
        gCurrentMenuData.entry[n] = 0;
        n++;
        gCurrentMenuData.text[n] = getGameOrFrontText(0x7B);
        gCurrentMenuData.kind[n] = 0x18;
        gCurrentMenuData.entry[n] = 1;
        n++;
        gCurrentMenuData.text[n] = getGameOrFrontText(0x7C);
        gCurrentMenuData.kind[n] = 0x18;
        gCurrentMenuData.entry[n] = 2;
        n++;
        if (!(flags & 8)) {
            gCurrentMenuData.text[n] = getGameOrFrontText(0xA4);
            gCurrentMenuData.kind[n] = 0x19;
            n++;
        }
        break;
    case 10:
        gCurrentMenuData.title = getGameOrFrontText(0xDB);
        gCurrentMenuData.text[n] = getGameOrFrontText(0xDC);
        gCurrentMenuData.kind[n] = 1;
        gCurrentMenuData.entry[n] = 0xB;
        n++;
        gCurrentMenuData.text[n] = getGameOrFrontText(0xDD);
        gCurrentMenuData.kind[n] = 1;
        gCurrentMenuData.entry[n] = 0xC;
        n++;
        gCurrentMenuData.text[n] = getGameOrFrontText(0xA4);
        gCurrentMenuData.kind[n] = 0x19;
        n++;
        gCurrentMenuData.scale[0] = 0.9f;
        gCurrentMenuData.scale[1] = 0.9f;
        gCurrentMenuData.scale[2] = 0.9f;
        break;
    case 11:
        gCurrentMenuData.title = D_menu_overlay_800A5FD4;
        gCurrentMenuData.unk05 = 0xA;
        gCurrentMenuData.text[n] = "<<<";
        gCurrentMenuData.kind[n] = 0x1B;
        n++;
        gCurrentMenuData.text[n] = "MAY THE FORCE BE WITH YOU!!!!";
        gCurrentMenuData.kind[n] = 0x1D;
        n++;
        gCurrentMenuData.text[n] = ">>>";
        gCurrentMenuData.kind[n] = 0x1C;
        n++;
        rs_strcpy((u8 *)gCurrentMenuData.text[1], (u8 *)D_menu_overlay_800CCE1C[gConcertHallDisplayIndex].name);
        gCurrentMenuData.pos[0].x = -0xC8;
        gCurrentMenuData.pos[0].y = 0x7D;
        gCurrentMenuData.pos[1].y = 0x59;
        gCurrentMenuData.pos[2].x = 0xC8;
        gCurrentMenuData.pos[2].y = 0x35;
        gCurrentMenuData.unk94 = 2;
        gCurrentMenuData.scale[0] = 0.9f;
        gCurrentMenuData.scale[1] = 0.9f;
        gCurrentMenuData.scale[2] = 0.9f;
        break;
    case 12:
        gCurrentMenuData.title = D_menu_overlay_800A5FD4;
        gCurrentMenuData.text[n] = getGameOrFrontText(0xA4);
        gCurrentMenuData.kind[n] = 1;
        gCurrentMenuData.entry[n] = 0xA;
        n++;
        break;
    }
    gCurrentMenuData.count = n;
    gCurrentMenuData.unk98 = 0;
    n = 0;
    if (gCurrentMenuData.count != 0) {
        do {
            if (strlen(gCurrentMenuData.text[n]) != 0) {
                gCurrentMenuData.unk98 |= 1 << n;
            }
            n++;
        } while (n < gCurrentMenuData.count);
    }
    while (!((gCurrentMenuData.unk98 >> gCurrentMenuData.unk94) & 1) ||
           gCurrentMenuData.kind[gCurrentMenuData.unk94] == 0) {
        gCurrentMenuData.unk94++;
    }
    n = 0;
    if (gCurrentMenuData.count != 0) {
        do {
            if ((gCurrentMenuData.unk98 >> n) & 1) {
                s32 y = gCurrentMenuData.pos[n].y;

                if (gCurrentMenuData.kind[n] == 0x19) {
                    y += 0x12;
                }
                gCurrentMenuData.pos[n].y = y;
            }
            n++;
        } while (n < gCurrentMenuData.count);
    }
    animateCraftSelectFlags(&gCurrentMenuData, (1 << gCurrentMenuData.count) - 1, 1);
    setPlayerSlotAnimationFlag(5, gCurrentMenuData.title, 9, (s16)(gCurrentMenuData.pos[8].x - 0x100),
                               (s16)(gCurrentMenuData.pos[8].y +
                                     ((u16)gCurrentMenuData.baseY - 0x48 - gCurrentMenuData.count * 0x12)));
    setPlayerSlotEntryRGB(5, 9, &mainMenuBrightYellowColor);
    v = getPlayerSlotFieldAt34(5, 9);
    gCurrentMenuData.unkF0 = v->xpos;
    gCurrentMenuData.unkF4 = v->ypos;
    gCurrentMenuData.unk9C = 0.0f;
    setPlayerSlotAnimationFlag(5, gCurrentMenuData.text[0], 8,
                               (s16)((f32)gCurrentMenuData.pos[0].x + -256.0f),
                               (s16)((f32)(gCurrentMenuData.baseY - gCurrentMenuData.count * 0x12) +
                                          gCurrentMenuData.unk9C + (f32)gCurrentMenuData.pos[0].y));
    activateAnimationKeyframe(5, 8, 0);
    setPlayerSlotAnimationFlag(5, gCurrentMenuData.title, 0xA, (s16)(gCurrentMenuData.pos[8].x - 0x100),
                               (s16)(gCurrentMenuData.pos[8].y +
                                     ((u16)gCurrentMenuData.baseY - 0x48 - gCurrentMenuData.count * 0x12)));
    activateAnimationKeyframe(5, 0xA, 0);
    return &gCurrentMenuData;
}

u8 handleGameSettingsMenu(u8 arg0, struct UnkMenuView *arg1, u8 arg2, u8 arg3, u8 arg4) {
    u32 i;
    struct UnkSettingsMenuEntry *e;
    u16 text;
    char *t;
    s32 slot;

    i = 0;
    do {
        e = &D_menu_overlay_800CC974[i];
        if ((e->unk6 != 0 || e->unk4 == 0 || gGameSettings.unk23 != 0) && e->unk8 == arg2 && arg4 == e->unkB) {
            if (e->unk4 == 0) {
                if (gGameSettings.unlockAndSettingsFlags[arg0] & (1 << e->unk6)) {
                    text = e->textB;
                } else {
                    text = e->textA;
                }
            } else {
                if (gGameSettings.unlockAndSettingsFlags[1] & (1 << e->unk6)) {
                    text = e->textB;
                } else {
                    text = e->textA;
                }
            }
            t = getGameOrFrontText(text);
            slot = arg3;
            arg3++;
            arg1->text[slot] = t;
            arg1->kind[slot] = 5;
            arg1->entry[slot] = i;
        }
        i++;
    } while (i < 7);
    return arg3;
}

extern u8 D_menu_overlay_800CF047;
extern struct rgba mainMenuDimYellowColor;
extern struct some_texture_context *D_menu_overlay_800CF108;

#define CLAMP_BYTE(x) (((x) >= 0) ? (((x) > 255) ? 255 : (x)) : 0)

void updateMenuPerFrame(struct UnkMenuView *arg0, f32 arg1, f32 arg2, u8 arg3, u8 arg4) {
    struct rgba color;
    struct rgba *c;
    struct ui_element_mk2 *e;
    struct ui_element_mk2 *src;
    struct ui_element *t;
    s16 r;
    s16 g;
    s16 b;
    u8 alpha;
    u8 flip;
    u16 i;
    f32 off;
    f32 p;
    f32 q;
    f32 v;

    arg0->unkA0 += arg1 + arg1;
    p = sinf(arg0->unkA0 * 3.1415927f + 3.1415927f);
    r = mainMenuBrightYellowColor.r + arg2 * p * 20.0f - 20.0f;
    p = sinf(arg0->unkA0 * 3.1415927f + 3.1415927f);
    g = mainMenuBrightYellowColor.g + arg2 * p * 55.0f - 55.0f;
    p = sinf(arg0->unkA0 * 3.1415927f + 3.1415927f);
    b = mainMenuBrightYellowColor.b + arg2 * p * 10.0f;
    r = CLAMP_BYTE(r);
    g = CLAMP_BYTE(g);
    b = CLAMP_BYTE(b);
    color.r = r;
    color.g = g;
    color.b = b;
    off = 250.0f;
    flip = 0;
    alpha = quadraticEaseInOut(arg2) * 254.0f;
    if (arg4 == 1) {
        // needed to match: the do/while(0) raises e's global-alloc priority (one loop-depth weight) above
        // src's, so e takes s1 and src s2 in the drop-shadow copies below
        do {
            e = getPlayerSlotFieldAt34(5, 9);
            q = quadraticEaseInOut(1.0f - arg2);
            e->xpos = arg0->unkF0 + (flip ? -q : q) * off;
        } while (0);
        flip ^= 1;
        off += 50.0f;
        if (arg0->unk04 == 8) {
            v = (1.0f - quadraticEaseInOut(D_menu_overlay_800CF047 ? 1.0f : arg2) / 1.75f) * 255.0f;
            t = getStructField0xC(D_menu_overlay_800CF108);
            t->flags |= 2;
            t->rgba.r = v;
            t->rgba.g = v;
            t->rgba.b = v;
            t->rgba.a = 255;
        }
    }
    for (i = 0; i < arg0->count; i++) {
        if ((arg0->unk98 >> i) & 1) {
            c = &mainMenuDimYellowColor;
            if (i == arg0->unk94) {
                c = &color;
            }
            if (arg0->kind[i] == 0) {
                c = &mainMenuBrightYellowColor;
            }
            if (arg0->unk04 == 1 && arg0->unk94 == 0 && i == 1) {
                c = &color;
            }
            setPlayerSlotEntryRGB(5, i, c);
            if (arg3 == 1) {
                activateAnimationKeyframe(5, i, alpha);
                if (arg4 == 1) {
                    e = getPlayerSlotFieldAt34(5, i);
                    q = quadraticEaseInOut(1.0f - arg2);
                    e->xpos = arg0->animX[i] + (flip ? -q : q) * off;
                    flip ^= 1;
                    off += 50.0f;
                }
            }
        }
    }
    if (arg0->unk9C < 5.0f || arg2 < 1.0f) {
        arg0->unk9C += arg1 * 14.0f;
        if (arg0->unk9C >= 5.0f) {
            arg0->unk9C = 5.0f;
        }
        e = getPlayerSlotFieldAt34(5, 10);
        src = getPlayerSlotFieldAt34(5, 9);
        zmemcpy((u8 *)e, (u8 *)src, 0x30);
        p = arg2 * 5.0f;
        e->xpos = src->xpos + p;
        e->ypos = src->ypos + p;
        e->rgba = mainMenuBlackColor;
        e = getPlayerSlotFieldAt34(5, 8);
        src = getPlayerSlotFieldAt34(5, arg0->unk94);
        zmemcpy((u8 *)e, (u8 *)src, 0x30);
        e->xpos = src->xpos + arg0->unk9C;
        e->ypos = src->ypos + arg0->unk9C;
        e->rgba = mainMenuBlackColor;
    }
    activateAnimationKeyframe(5, 8, arg2 * 85.0f * (getPlayerSlotFieldAt34(5, arg0->unk94)->rgba.a / 255.0f));
    activateAnimationKeyframe(5, 10, arg2 * 85.0f);
    activateAnimationKeyframe(5, 9, alpha);
}

// Both label pairs go through this helper: the inlined copy of the call result is what lets the
// scheduler put `li a0,5` before `move s0,v0` as the target has it.
static inline void setFalconLabelPair(struct UnkMenuView *arg0, u16 a, u16 b) {
    struct ui_element_mk2 *q = getPlayerSlotFieldAt34(5, 9);

    setPlayerSlotAnimationFlag(5, arg0->unkAC, a, -0x100, q->ypos);
    setPlayerSlotAnimationFlag(5, arg0->unkAC, b, -0xFB, q->ypos + 5.0f);
}

void driveFalconAnimationKeyframes(struct UnkMenuView *arg0, f32 arg1) {
    if (arg0->unkAC != NULL && arg0->unkA4 == 0.0f) {
        setFalconLabelPair(arg0, 0xB, 0xC);
        samplePlayerAnimChannel(5, 0xB, 1.0f);
        setPlayerSlotEntryRGB(5, 0xB, &mainMenuBrightYellowColor);
        arg0->unkA4 = 1.0f;
    }
    if (arg0->unkA4 > 0.0f) {
        arg0->unkA4 -= arg1;
        if (arg0->unkA4 < 0.0f) {
            arg0->unkA4 = 0.0f;
        }
        activateAnimationKeyframe(5, 9, arg0->unkA4 * 254.0f);
        activateAnimationKeyframe(5, 10, arg0->unkA4 * 85.0f);
        activateAnimationKeyframe(5, 11, (1.0f - arg0->unkA4) * 254.0f);
        activateAnimationKeyframe(5, 12, (1.0f - arg0->unkA4) * 85.0f);
        if (arg0->unkA4 == 0.0f) {
            setFalconLabelPair(arg0, 9, 10);
            activateAnimationKeyframe(5, 9, 0xFE);
            activateAnimationKeyframe(5, 10, 0x55);
            activateAnimationKeyframe(5, 11, 0);
            activateAnimationKeyframe(5, 12, 0);
            arg0->unkAC = NULL;
        }
    }
}

void applyTieInterceptorAnimState(struct UnkMenuView *arg0, u16 arg1, u8 arg2) {
    u32 i;
    u16 idx;
    struct ui_element_mk2 *q;
    s32 bit;

    arg0->text[2] = getGameOrFrontText(0xBA);
    arg0->text[3] = getGameOrFrontText(0xBC);
    arg0->text[4] = getGameOrFrontText(0xBD);
    arg0->kind[3] = 0xB;
    arg0->kind[4] = 0xC;
    arg0->pos[3].x = -0x34;
    arg0->pos[4].x = 0x34;
    arg0->pos[2].y = 0x98;
    arg0->pos[3].y = 0xA2;
    arg0->kind[0] = arg1;
    arg0->kind[2] = 0;
    arg0->pos[2].x = 0;
    arg0->pos[4].y = 0x7E;
    arg0->scale[2] = 1.0f;
    arg0->scale[3] = 0.8f;
    arg0->scale[4] = 0.8f;
    arg0->unk94 = arg2 ? 3 : 4;
    arg0->unk98 |= 0x1C;
    for (i = 0; i < arg0->count; i++) {
        bit = 1 << i;
        if (bit & 0x1C) {
            idx = i;
            setPlayerSlotAnimationFlag(5, arg0->text[i], idx, (s16)((u16)arg0->pos[i].x - 0x100), (s16)((u16)arg0->pos[i].y + (arg0->baseY + (i * 0x24 - arg0->count * 0x12))));
            samplePlayerAnimChannel(5, idx, arg0->scale[i]);
            q = getPlayerSlotFieldAt34(5, idx);
            arg0->animX[i] = q->xpos;
            arg0->animY[i] = q->ypos;
        }
    }
    arg0->unk9C = 0;
}

extern struct UnkMenuView D_menu_overlay_800CE830;

struct UnkMenuView *copyTieInterceptorAnimBuffer(struct UnkMenuView *arg0) {
    u32 i;
    s32 mask;
    s32 p;
    struct ui_element_mk2 *v;

    zmemcpy((u8 *)&D_menu_overlay_800CE830, (u8 *)arg0, 0xF8);
    arg0->text[0] = getGameOrFrontText(0xBA);
    arg0->text[1] = getGameOrFrontText(0xBC);
    arg0->text[2] = getGameOrFrontText(0xBD);
    arg0->kind[1] = 0x10;
    arg0->kind[2] = 0x11;
    arg0->pos[1].x = -0x34;
    arg0->pos[2].x = 0x34;
    arg0->pos[0].y = 0x25;
    arg0->pos[1].y = 0x2F;
    arg0->pos[2].y = 0xB;
    arg0->unk94 = 2;
    arg0->kind[0] = 0;
    arg0->pos[0].x = 0;
    arg0->unk98 = 7;
    arg0->scale[0] = 1.1f;
    arg0->scale[1] = 0.9f;
    arg0->scale[2] = 0.9f;
    mask = 7;
    for (i = 0; i < arg0->count; i++) {
        if (mask & (1 << i)) {
            setPlayerSlotAnimationFlag(5, arg0->text[i], (u16)i, (s16)((u16)arg0->pos[i].x - 0x100), (s16)((u16)arg0->pos[i].y + (arg0->baseY + (i * 0x24 - arg0->count * 0x12))));
            samplePlayerAnimChannel(5, (u16)i, arg0->scale[i]);
            activateAnimationKeyframe(5, (u16)i, 0);
            v = getPlayerSlotFieldAt34(5, (u16)i);
            arg0->animX[i] = v->xpos;
            arg0->animY[i] = v->ypos;
        }
    }
    arg0->unk9C = 0;
    return &D_menu_overlay_800CE830;
}

void applyTieInterceptorSlotAnim(struct UnkMenuView *arg0) {
    u32 s3;
    u16 s0;
    struct ui_element_mk2 *f;
    u32 bit;

    arg0->text[4] = getGameOrFrontText(0xA9);
    cycleAccountLabelText(arg0);
    arg0->kind[0] = 3;
    arg0->kind[4] = 9;
    arg0->pos[2].x = -0x46;
    arg0->pos[3].x = 0x46;
    arg0->pos[2].y = 0xBB;
    arg0->pos[3].y = 0x97;
    arg0->kind[2] = 0;
    arg0->kind[3] = 0;
    arg0->pos[4].x = 0;
    arg0->pos[4].y = 0x9F;
    arg0->unk94 = 0;
    arg0->scale[2] = 0.6f;
    arg0->scale[3] = 0.6f;
    arg0->scale[4] = 1.0f;
    for (s3 = 0; s3 < arg0->count; s3++) {
        bit = 1 << s3;
        if (bit & 0x1F) {
            s0 = s3;
            setPlayerSlotAnimationFlag(5, arg0->text[s3], s0, (s16)((u16)arg0->pos[s3].x - 0x100), (s16)((u16)arg0->pos[s3].y + (arg0->baseY + (s3 * 0x24 - arg0->count * 0x12))));
            samplePlayerAnimChannel(5, s0, arg0->scale[s3]);
            f = getPlayerSlotFieldAt34(5, s0);
            arg0->animX[s3] = f->xpos;
            arg0->animY[s3] = f->ypos;
        }
    }
    arg0->unk9C = 0;
}

extern u8 D_menu_overlay_800CF048;

void updateTieInterceptorAnimFlag(struct UnkMenuView *arg0, u8 arg1) {
    u32 i;
    u32 idx;
    s32 text;
    u8 b;

    for (i = 0; i < 8; i++) {
        if (arg0->kind[i] == 5) {
            idx = arg0->entry[i];
            if (D_menu_overlay_800CC974[idx].unk4 == 1) {
                b = gGameSettings.unlockAndSettingsFlags[1] & (1 << D_menu_overlay_800CC974[idx].unk6);
                if (D_menu_overlay_800CC974[idx].unk6 == 4) {
                    if (D_menu_overlay_800CF048 != 0) {
                        b = 1;
                    }
                }
                if (b) {
                    text = D_menu_overlay_800CC974[idx].textB;
                } else {
                    text = D_menu_overlay_800CC974[idx].textA;
                }
            } else {
                if (gGameSettings.unlockAndSettingsFlags[arg1] & (1 << D_menu_overlay_800CC974[idx].unk6)) {
                    text = D_menu_overlay_800CC974[idx].textB;
                } else {
                    text = D_menu_overlay_800CC974[idx].textA;
                }
            }
            arg0->text[i] = getGameOrFrontText(text);
            setPlayerSlotAnimationFlag(5, arg0->text[i], (u16)i, -0x100, (s16)(arg0->baseY + (i * 0x24 - arg0->count * 0x12)));
        }
    }
}

struct UnkTieSwapHdr {
    u8 pad0[8];
    u16 n;
    u16 cnt;
    u16 *arr;
};

struct UnkTieSwapNode {
    u8 pad0[0xC];
    struct UnkTieSwapHdr *hdr;
    u8 pad10[4];
    u16 *a14;
};

struct UnkTieSwapObj {
    f32 t;
    struct UnkTieSwapNode *p4;
    struct UnkTieSwapNode *p8;
    u8 bC;
    u8 padD[3];
    s32 w10;
};

struct UnkCraftPreviewState;
void playerTieInterceptorMainUpdate(struct UnkCraftPreviewState *);

s32 integrateTieInterceptorPhysics(struct UnkTieSwapObj *o, f32 dt) {
    s32 n;
    u8 ret;
    s32 k;
    u16 i;
    u16 t;

    n = o->p4->hdr->n;
    ret = 0;
    playerTieInterceptorMainUpdate((struct UnkCraftPreviewState *)o);
    o->t += dt * 10.5f;
    switch (o->bC) {
    case 0:
        k = (s32)o->t - 2;
        if (k != o->w10 && k >= 0 && k < n) {
            for (i = 0; i < o->p4->hdr->cnt; i++) {
                t = o->p4->hdr->arr[i * n + k];
                o->p4->hdr->arr[i * n + k] = o->p8->hdr->arr[i * n + k];
                o->p8->hdr->arr[i * n + k] = t;
                t = o->p4->a14[i * n + k];
                o->p4->a14[i * n + k] = o->p8->a14[i * n + k];
                o->p8->a14[i * n + k] = t;
            }
            o->w10 = k;
        }
        if (k >= o->p4->hdr->n) {
            ret = 1;
        }
        break;
    case 1:
        { s32 m = n + 1; k = m - (s32)o->t; }
        if (k != o->w10 && k >= 0 && k < n) {
            for (i = 0; i < o->p4->hdr->cnt; i++) {
                t = o->p4->hdr->arr[i * n + k];
                o->p4->hdr->arr[i * n + k] = o->p8->hdr->arr[i * n + k];
                o->p8->hdr->arr[i * n + k] = t;
                t = o->p4->a14[i * n + k];
                o->p4->a14[i * n + k] = o->p8->a14[i * n + k];
                o->p8->a14[i * n + k] = t;
            }
            o->w10 = k;
        }
        if (k < 0) {
            ret = 1;
        }
        break;
    }
    return ret;
}

struct UnkTieParticle {
    s32 w0;
    s32 w4;
    s32 w8;
    s16 hC, hE, h10, h12, h14, h16, h18, h1A, h1C, h1E, h20, h22;
    struct rgba c24, c28, c2C, c30;
};

extern struct rgba mainMenuWhiteColor;

s32 spawnTieInterceptorParticles(void) {
    u8 *obj;
    struct UnkTieParticle *p;
    u32 i;

    obj = rs_malloc(0x137C, 0);
    rs_memset(obj, 0, 0x137C);
    clearVec4QuadStruct((f32 (*)[3])(obj + 0x20));
    *(u8 **)(obj + 0x14) = obj + 0x50;
    *(u8 **)(obj + 0x70) = obj + 0xAC;
    *(u8 **)(obj + 0x74) = obj + 0xA7C;
    *(s32 *)(obj + 0x64) = 0xC0;
    *(u8 **)(obj + 0xB4) = obj + 0xBC;
    *(s32 *)(obj + 0x5C) = 0x08260001;
    *(s32 *)(obj + 0xB8) = 0x30;
    for (i = 0; i < 0x30; i++) {
        p = (struct UnkTieParticle *)(obj + 0xBC) + i;
        p->hE = i * 4 + 1;
        p->h10 = i * 4 + 3;
        p->h12 = i * 4 + 2;
        p->w0 = 0x9E;
        p->w4 = 0x0D0C9005;
        p->w8 = 0xFFFF0000;
        p->hC = i * 4;
        p->h16 = 0;
        p->h1A = 0;
        p->h1E = 0x1000;
        p->h22 = 0x1000;
        p->c24 = p->c28 = p->c2C = p->c30 = mainMenuWhiteColor;
    }
    return (s32)obj;
}

struct UnkTieVec3 {
    f32 x;
    f32 y;
    f32 z;
};

struct UnkTieMesh {
    u8 pad[0xA7C];
    struct UnkTieVec3 verts[1];
};

void playerTieInterceptorMainUpdate(struct UnkCraftPreviewState *arg) {
    u8 *obj = (u8 *)arg;
    u32 start;
    u32 count;
    f32 rowY;
    f32 colX;
    s32 step;
    struct UnkTieMesh *tie;
    u8 *grid;
    u8 *src;
    u32 n;
    s32 vi;
    s32 mode;

    start = 0;
    rowY = 0.0f;
    step = 0;
    count = 0;
    tie = *(struct UnkTieMesh **)(obj + 0x14);
    grid = *(u8 **)(*(u8 **)(obj + 4) + 0xC);
    colX = rowY;
    src = *(u8 **)(*(u8 **)(obj + 8) + 0xC);
    mode = obj[0xC];
    if (mode != 1) {
        if (mode < 2) {
            if (mode == 0) {
                u16 h = *(u16 *)(grid + 0xA);
                rowY = -(f32)h * 0.5f;
                step = 1;
                count = h * 3;
                start = (s32)*(f32 *)obj;
                start -= 1;
                colX = ((-(f32) * (u16 *)(grid + 8) * 0.5f) + *(f32 *)obj) - 1.0f;
            }
        }
    } else {
        u16 h = *(u16 *)(grid + 0xA);
        u16 w = *(u16 *)(grid + 8);
        rowY = -(f32)h * 0.5f;
        step = -1;
        colX = ((f32)w * 0.5f) - *(f32 *)obj;
        count = h * 3;
        start = (s32)*(f32 *)obj;
        start = w - start;
    }
    vi = 0;
    n = vi;
    *(s16 *)tie = count;
    *(s32 *)((u8 *)tie + 0x64) = count * 4;
    *(s32 *)((u8 *)tie + 0xB8) = count;
    if (count != 0) {
        u8 *rec;
        do {
            u32 idx = start;
            u32 q = n / 3;
            u16 w;
            s32 i;
            s32 k;
            f32 fr;
            s16 x;
            u8 y;

            rec = (u8 *)tie + (n * 0x34 + 0xBC);
            if (n % 3 == 1) {
                idx += step;
            }
            w = *(u16 *)(grid + 8);
            if (idx >= w) {
                idx = w - 1;
            }
            idx += q * w;
            *(s32 *)(rec + 8) = (*(u16 *)(*(u8 **)(src + 0xC) + idx * 2)) << 16;
            for (i = 0; i < 2; i++) {
                for (k = 0; k < 2; k++) {
                    tie->verts[vi + k + i * 2].y = rowY + (f32)i;
                    tie->verts[vi + k + i * 2].z = 0.0f;
                    tie->verts[vi + k + i * 2].x = colX + (f32)k;
                }
            }
            if (colX < 0.0f) {
                k = (s32)colX;
            } else {
                k = (s32)(colX + 1.0f);
            }
            fr = (colX - (f32)k) + 1.0f;
            switch (((u8 *)arg)[0xC]) {
            case 0:
                x = (u32)(fr * 4096.0f);
                y = (u32)(fr * 255.0f);
                switch (n % 3) {
                case 2:
                    tie->verts[vi].x = (f32)(k - 1);
                    tie->verts[vi + 2].x = (f32)(k - 1);
                    tie->verts[vi + 1].x -= 1.0f;
                    tie->verts[vi + 3].x -= 1.0f;
                    *(s16 *)(rec + 0x14) = 0;
                    *(s16 *)(rec + 0x18) = x;
                    *(s16 *)(rec + 0x1C) = x;
                    *(s16 *)(rec + 0x20) = 0;
                    rec[0x33] = 0xFF;
                    rec[0x2F] = 0xFF;
                    rec[0x2B] = 0xFF;
                    rec[0x27] = 0xFF;
                    break;
                case 0:
                    tie->verts[vi + 1].x = (f32)k;
                    tie->verts[vi + 3].x = (f32)k;
                    *(s16 *)(rec + 0x14) = x;
                    *(s16 *)(rec + 0x18) = 0x1000;
                    *(s16 *)(rec + 0x1C) = 0x1000;
                    *(s16 *)(rec + 0x20) = x;
                    rec[0x27] = 0xFF;
                    rec[0x2B] = y;
                    rec[0x2F] = y;
                    rec[0x33] = 0xFF;
                    break;
                case 1:
                    tie->verts[vi].x = (f32)k;
                    tie->verts[vi + 2].x = (f32)k;
                    *(s16 *)(rec + 0x14) = 0;
                    *(s16 *)(rec + 0x18) = x;
                    *(s16 *)(rec + 0x1C) = x;
                    *(s16 *)(rec + 0x20) = 0;
                    rec[0x27] = y;
                    rec[0x2B] = 0;
                    rec[0x2F] = 0;
                    rec[0x33] = y;
                    break;
                }
                break;
            case 1:
                x = (u32)((1.0f - fr) * 4096.0f);
                y = (u32)((1.0f - fr) * 255.0f);
                switch (n % 3) {
                case 2:
                    tie->verts[vi + 1].x = (f32)(k + 1);
                    tie->verts[vi + 3].x = (f32)(k + 1);
                    tie->verts[vi].x += 1.0f;
                    tie->verts[vi + 2].x += 1.0f;
                    *(s16 *)(rec + 0x14) = 0x1000 - x;
                    *(s16 *)(rec + 0x18) = 0x1000;
                    *(s16 *)(rec + 0x1C) = 0x1000;
                    *(s16 *)(rec + 0x20) = 0x1000 - x;
                    rec[0x33] = 0xFF;
                    rec[0x2F] = 0xFF;
                    rec[0x2B] = 0xFF;
                    rec[0x27] = 0xFF;
                    break;
                case 0:
                    tie->verts[vi].x = (f32)k;
                    tie->verts[vi + 2].x = (f32)k;
                    *(s16 *)(rec + 0x14) = 0;
                    *(s16 *)(rec + 0x18) = 0x1000 - x;
                    *(s16 *)(rec + 0x1C) = 0x1000 - x;
                    *(s16 *)(rec + 0x20) = 0;
                    rec[0x27] = y;
                    rec[0x2B] = 0xFF;
                    rec[0x2F] = 0xFF;
                    rec[0x33] = y;
                    break;
                case 1:
                    tie->verts[vi + 1].x = (f32)k;
                    tie->verts[vi + 3].x = (f32)k;
                    *(s16 *)(rec + 0x14) = 0x1000 - x;
                    *(s16 *)(rec + 0x18) = 0x1000;
                    *(s16 *)(rec + 0x1C) = 0x1000;
                    *(s16 *)(rec + 0x20) = 0x1000 - x;
                    rec[0x27] = 0;
                    rec[0x2B] = y;
                    rec[0x2F] = y;
                    rec[0x33] = 0;
                    break;
                }
                break;
            }
            if (n % 3 == 2) {
                colX += 0.0f; // matching artifact: no effect, but the target has the add
                rowY += 1.0f;
            }
            vi += 4;
            n++;
        } while (n < count);
    }
}

extern u8 D_menu_overlay_800CCAA0[];

void *initControllerSettingsStructs(void) {
    f32 sp10[4];
    f32 sp20[4];
    f32 sp30[4];
    f32 sp40[4];
    f32 sp50[4];
    u8 *base;
    u8 *p;
    u8 *src;
    u8 *s1;
    u8 *s0;
    u8 *q;
    u32 n;
    s32 i;
    f32 zero = 0.0f;
    s32 k9e;

    base = rs_malloc(0x1810, 0);
    rs_memset(base, 0, 0x1810);
    n = 0;
    do {
        src = D_menu_overlay_800CCAA0 + n * 0x18;
        s1 = (base + n * 0x1B8) + 0x54;
        clearVec4QuadStruct((f32 (*)[3])s1);
        *(u8 **)((base + n * 0x1B8) + 0x48) = (base + n * 0x1B8) + 0x84;
        s0 = (base + n * 0x1B8) + 0x158;
        *(u8 **)((base + n * 0x1B8) + 0xA4) = (base + n * 0x1B8) + 0xE0;
        *(u8 **)((base + n * 0x1B8) + 0xA8) = s0;
        *(s32 *)((base + n * 0x1B8) + 0x98) = 8;
        *(u8 **)((base + n * 0x1B8) + 0xE8) = (base + n * 0x1B8) + 0xF0;
        *(s32 *)((base + n * 0x1B8) + 0x90) = 0x60009;
        *(s32 *)((base + n * 0x1B8) + 0xEC) = 2;
        *(f32 *)((base + n * 0x1B8) + 0x30) = *(f32 *)(src + 0);
        p = (base + n * 0x1B8);
        *(f32 *)(p + 0x34) = *(f32 *)(src + 4) - 224.0f + 64.0f;
        *(f32 *)(p + 0x28) = *(f32 *)(src + 8);
        *(f32 *)(p + 0x2C) = *(f32 *)(src + 0xC);
        *(f32 *)(p + 0x20) = *(f32 *)(src + 0x10);
        *(f32 *)(p + 0x24) = *(f32 *)(src + 0x14);
        sp40[0] = *(f32 *)(p + 0x20);
        sp40[1] = *(f32 *)(p + 0x24);
        sp40[2] = 0;
        sp50[0] = *(f32 *)(p + 0x30) * 0.015625f + *(f32 *)(p + 0x28);
        sp50[1] = *(f32 *)(p + 0x34) * 0.03125f + *(f32 *)(p + 0x2C);
        sp50[2] = 0;
        sp20[0] = sp50[0] - sp40[0];
        sp20[1] = sp50[1] - sp40[1];
        sp20[2] = zero;
        sp20[0] = sp20[0] * 0.35664f;
        sp20[1] = sp20[1] * 0.14275f;
        normalize_vector(sp20);
        sp30[0] = zero;
        sp30[1] = zero;
        sp30[2] = 1.0f;
        vec3Cross(sp10, sp20, sp30);
        sp10[0] = sp10[0] * 0.005f;
        sp10[1] = sp10[1] * 0.005f;
        sp10[2] = sp10[2] * 0.005f;
        sp10[0] = sp10[0] * 2.803948f;
        sp10[1] = sp10[1] * 7.0052543f;
        *(f32 *)(p + 0x188) = sp40[0] - sp10[0];
        {
            u8 *r = p + 0x188;

            *(f32 *)(r + 4) = sp40[1] - sp10[1];
            *(f32 *)(r + 0xC) = sp40[0] + sp10[0];
            *(f32 *)(r + 0x10) = sp40[1] + sp10[1];
            *(f32 *)(r + 0x18) = sp50[0] - sp10[0];
            *(f32 *)(r + 0x1C) = sp50[1] - sp10[1];
            *(f32 *)(r + 0x24) = sp50[0] + sp10[0];
            *(f32 *)(r + 0x28) = sp50[1] + sp10[1];
        }
        *(f32 *)(p + 0x158) = *(f32 *)(p + 0x20) - 0.04f;
        *(f32 *)(s0 + 4) = *(f32 *)(p + 0x24) - 0.08f;
        *(f32 *)(s0 + 0xC) = *(f32 *)(p + 0x20) + 0.04f;
        *(f32 *)(s0 + 0x10) = *(f32 *)(p + 0x24) - 0.08f;
        *(f32 *)(s0 + 0x18) = *(f32 *)(p + 0x20) - 0.04f;
        *(f32 *)(s0 + 0x1C) = *(f32 *)(p + 0x24) + 0.08f;
        *(f32 *)(s0 + 0x24) = *(f32 *)(p + 0x20) + 0.04f;
        *(f32 *)(s0 + 0x28) = *(f32 *)(p + 0x24) + 0.08f;
        initVec4TripletFromArgs((f32 (*)[3])s1, 0.35664f, 0.14275f, 1.0f);
        addVec3At0x24((f32 (*)[3])s1, zero, 0.083333336f, 2.41421f);
        for (i = 0; (u32)i < 2; i++) {
            k9e = 0x9E;
            q = &p[i * 0x34 + 0xF0];
            *(s16 *)(q + 0xE) = i * 4 + 1;
            *(s16 *)(q + 0x10) = i * 4 + 3;
            *(s16 *)(q + 0x12) = i * 4 + 2;
            *(s32 *)(q + 0) = k9e;
            *(s32 *)(q + 4) = 0x0D0C9005;
            *(f32 *)(q + 8) = 0.0f; // matching artifact: dead store, overwritten on the next line
            *(s32 *)(q + 8) = 0;
            *(s16 *)(q + 0xC) = i * 4;
            *(s32 *)(q + 0) &= ~0x14;
            *(struct rgba *)(q + 0x30) = mainMenuGreyColor;
            *(struct rgba *)(q + 0x2C) = *(struct rgba *)(q + 0x30);
            *(struct rgba *)(q + 0x28) = *(struct rgba *)(q + 0x2C);
            *(struct rgba *)(q + 0x24) = *(struct rgba *)(q + 0x28);
        }
        n++;
    } while (n < 0xE);
    return base;
}

struct UnkControllerMapEntry {
    u16 pad0;
    u16 f2;
    s32 f4;
};

extern u16 *D_menu_overlay_800CC9D8[];
extern u16 D_menu_overlay_800CC9E8[];
extern struct UnkControllerMapEntry D_menu_overlay_800CCA30[];
extern u16 controllerActionTextIds[];
extern s16 D_menu_overlay_800CE930[];
extern s16 D_menu_overlay_800CEB30[];
s32 strlen(char *);

void controllerSettingsScreen(u8 *arg0, u8 arg1) {
    s32 sp18[14];
    u32 i;
    s32 *p;
    u8 *q;
    u8 *base0;
    u16 *tbl;
    u32 n;
    u16 t0;
    u16 v1;
    u16 a3;
    s32 s3;
    u32 j;
    struct UnkControllerMapEntry *e;
    s32 *s2;
    s32 s4;
    char *s1;
    s32 s0;
    u16 id;
    s32 a0v;
    s16 acc;
    struct ui_element_mk2 *base;
    struct ui_element_mk2 *cur;
    s32 k;
    f32 d0;
    f32 e0;
    f32 e1;
    f32 d1;
    s16 *w;
    u32 a2;
    s32 idx;

    base0 = arg0;
    tbl = D_menu_overlay_800CC9D8[arg1];
    i = 0;
    p = sp18;
    do {
        *p = 0;
        *arg0 = 0;
        arg0 += 0x1B8;
        i++;
        p++;
    } while (i < 14);
    setMenuOverlayHeaderState(1, 0, 0);

    n = 0;
    while (1) {
        t0 = D_menu_overlay_800CC9E8[n];
        n++;
        if (t0 == 0xFFFF) {
            break;
        }
        v1 = 0xFFFF;
        a3 = tbl[t0];
        for (j = 0; j < 14; j++) {
            e = &D_menu_overlay_800CCA30[j];
            if (e->f4 == a3) {
                v1 = e->f2;
                break;
            }
        }
        s3 = t0;
        s4 = 1 << s3;
        s2 = &sp18[v1];
        if (s4 & *s2) {
            continue;
        }
        s1 = (char *)(base0 + v1 * 0x1B8);
        s0 = strlen(s1);
        if (s0 != 0) {
            s1[s0] = '/';
            s0++;
        }
        rs_strcpy((u8 *)(s1 + s0), (u8 *)getGameOrFrontText(controllerActionTextIds[s3]));
        a0v = *s2 | s4;
        *s2 = a0v;
        if ((0xE00 >> s3) & 1) {
            *s2 = a0v | 0xE00;
        }
    }
    i = 0;
    do {
        id = i;
        q = base0 + i * 0x1B8;
        e1 = *(f32 *)(q + 0x30);
        e0 = *(f32 *)(q + 0x34) + 16.0f;
        setPlayerSlotAnimationFlag(8, (char *)q, id, (s16)(s32)e1, (s16)(s32)e0);
        setPlayerSlotEntryRGB(8, id, &mainMenuGreyColor);
        activateAnimationKeyframe(8, id, 0);
        samplePlayerAnimChannel(8, id, 1.0f);
        i++;
    } while (i < 14);
    acc = 0;
    base = getPlayerSlotFieldAt34(8, 0);

    i = 0;
    do {
        cur = getPlayerSlotFieldAt34(8, i);
        idx = (u16)acc;
        a2 = cur->texture_count;
        zmemcpy((u8 *)D_menu_overlay_800CE930 + idx * 2, (u8 *)cur->texture_id_pointer, a2 * 2);
        zmemcpy((u8 *)D_menu_overlay_800CEB30 + idx * 4, (u8 *)cur->xy_offset_pointer, cur->texture_count * 4);
        if (i != 0) {
            d1 = cur->xpos - base->xpos;
            d0 = cur->ypos - base->ypos;
            a2 = 0;
            if (cur->texture_count != 0) {
                k = idx;
                do {
                    w = D_menu_overlay_800CEB30 + (k + a2) * 2;
                    w[0] = (s32)((f32)w[0] + d1);
                    w[1] = (s32)((f32)w[1] + d0);
                    a2++;
                } while (a2 < cur->texture_count);
            }
        }
        i++;
        acc = acc + cur->texture_count;
    } while (i < 14);
    base->texture_id_pointer = (u16 *)D_menu_overlay_800CE930;
    base->xy_offset_pointer = (struct xy_offset *)D_menu_overlay_800CEB30;
    base->texture_count = acc;
    setMenuOverlayHeaderState(2, 0x200, 0);
}

void easeT16AnimationKeyframe(void **arg0, u8 *arg1, f32 arg2) {
    u8 v;
    u8 w;
    u32 i;
    u8 *p;
    u8 *q;
    u8 *n;
    void *head;

    if (arg2 > 0.05f) {
        if (arg2 < 1.0f) {
            v = (u32)(quadraticEaseInOut(arg2) * 0.35f * 255.0f);
            w = (u32)(quadraticEaseInOut(arg2) * 0.65f * 255.0f);
            i = 0;
            do {
                p = arg1 + i * 0x1B8;
                q = p + 0x124;
                q[0x33] = v;
                q[0x2F] = v;
                q[0x2B] = v;
                q[0x27] = v;
                q = p + 0xF0;
                q[0x33] = w;
                q[0x2F] = w;
                q[0x2B] = w;
                q[0x27] = w;
                if ((D_main_bss_8013889C + i) & 1) {
                    *(u32 *)(p + 0x90) |= 0x20;
                }
                i++;
            } while (i < 0xE);
        }
    }
    i = 0;
    if (arg2 > 0.05f) {
        do {
            p = arg1 + i * 0x1B8;
            head = *arg0;
            n = p + 0x38;
            *(void **)(p + 0x38) = head;
            if (head != 0) {
                *(u8 **)((u8 *)head + 4) = n;
                *(s32 *)(n + 4) = 0;
                *arg0 = n;
            } else {
                *(s32 *)(n + 4) = 0;
                *arg0 = n;
            }
            i++;
        } while (i < 0xE);
    }
    activateAnimationKeyframe(8, 0, (u8)(u32)(arg2 * 254.0f));
}

// One cockpit-panel segment of the T16 craft preview (allocT16EffectContext fills them in).


// A group header: points at one of the two entry arrays.

// A mesh header: the shared vertex and normal arrays and one group.

// The 0x1504-byte context allocT16EffectContext returns.

void initMenuElementScrollAnimParams(struct NabooT16Ctx *, f32, f32);
void computeNabooBankingOrientation(u8 *, u8, f32);
extern u8 *D_menu_overlay_800CCBF0;
extern struct rgba mainMenuLightBlueColor;
extern struct rgba mainMenuDarkBlueColor;

struct NabooT16Ctx *allocT16EffectContext(void) {
    struct NabooT16Ctx *ctx;
    struct NabooT16Entry *e0;
    struct NabooT16Entry *e1;
    s32 i;
    s32 key;

    ctx = rs_malloc(0x1504, 0);
    rs_memset(ctx, 0, 0x1504);
    clearVec4QuadStruct(ctx->mat0);
    clearVec4QuadStruct(ctx->mat1);
    ctx->mesh0 = &ctx->meshA;
    ctx->mesh1 = &ctx->meshB;
    ctx->meshA.group = &ctx->groupA;
    ctx->meshA.verts = ctx->verts;
    ctx->meshA.numVerts = 0x74;
    ctx->meshA.normals = ctx->normals;
    ctx->meshA.numNormals = 0x1D;
    ctx->meshA.flags = 0x06C6000B;
    ctx->meshB.group = &ctx->groupB;
    ctx->meshB.verts = ctx->verts;
    ctx->meshB.numVerts = 0x74;
    ctx->meshB.normals = ctx->normals;
    ctx->meshB.numNormals = 0x1D;
    ctx->meshB.flags = 0x06D6000B;
    ctx->groupA.entries = ctx->front;
    ctx->groupA.count = 0x1D;
    ctx->groupB.entries = ctx->back;
    ctx->groupB.count = 0x1D;
    for (i = 0; i < 29; i++) {
        e0 = &ctx->front[i];
        e1 = &ctx->back[i];
        e0->unk00 = 0x5E;
        e0->unk04 = 0x0E0C9345;
        e0->unk08 = 0;
        e1->unk00 = 0x5E;
        e1->unk04 = 0x0E0C9345;
        e1->unk08 = 0;
        key = findCharEntryAltValueByKey(5, D_menu_overlay_800CCBF0[i]) << 16;
        e0->unk08 = key;
        e1->unk08 = key;
        e0->unk0C = i * 4;
        e0->unk0E = i * 4 + 2;
        e0->unk10 = i * 4 + 3;
        e0->unk12 = i * 4 + 1;
        e1->unk0E = i * 4 + 1;
        e1->unk10 = i * 4 + 3;
        e1->unk12 = i * 4 + 2;
        e1->unk0C = i * 4;
        e1->unk34 = i;
        e0->unk34 = i;
        e0->unk20 = 0x1000;
        e0->unk1E = 0x1000;
        e0->unk1C = 0x1000;
        e0->unk1A = 0x1000;
        e1->unk18 = 0x1000;
        e1->unk1E = 0x1000;
        e1->unk1C = 0x1000;
        e1->unk22 = 0x1000;
        e0->c30 = mainMenuLightBlueColor;
        e0->c24 = e0->c30;
        e0->c2C = mainMenuDarkBlueColor;
        e0->c28 = e0->c2C;
        e1->c30 = mainMenuBlackColor;
        e1->c2C = e1->c30;
        e1->c28 = e1->c2C;
        e1->c24 = e1->c28;
        computeNabooBankingOrientation((u8 *)ctx, i, 1.0f);
    }
    initMenuElementScrollAnimParams(ctx, 0.65f, -14.0f);
    return ctx;
}

extern u8 *D_menu_overlay_800CCBF0;

void computeNabooBankingOrientation(u8 *arg0, u8 arg1, f32 arg2) {
    f32 sp10[3];
    f32 sp20[3];
    f32 sp30[3];
    f32 fs0;
    f32 fs1;
    f32 fs3;
    f32 fs0b;
    f32 fv;
    s32 s0;
    s32 a0;
    s32 a1;
    u8 *t;

    fs0 = ((((f32)arg1) * 6.2831855f) / 29.0f) - 0.108330786f;
    fs1 = findCharEntryByteByKey(5, D_menu_overlay_800CCBF0[arg1]);
    fs3 = 2.0f * cosf(fs0);
    fs0b = 2.0f * sinf(fs0);
    sp20[0] = 0;
    sp20[2] = 0;
    sp10[1] = 0;
    sp20[1] = 1.0f;
    sp10[0] = fs3;
    sp10[2] = fs0b;
    normalize_vector(sp10);
    vec3Cross(sp30, sp10, sp20);
    fs1 = fs1 / 80.0f;
    s0 = arg1 * 4;
    sp30[0] *= fs1;
    sp30[1] *= fs1;
    sp30[2] *= fs1;
    for (a1 = 0; a1 < 2; a1++) {
        for (a0 = 0; a0 < 2; a0++) {
            fv = sp30[0];
            if (a0 == 0) {
                fv = -fv;
            }
            fv = fs3 + (fv * arg2);
            *((f32 *)((arg0 + (s0 * 0xC)) + 0xE20)) = fv;
            fv = a1;
            fv = ((fv + (-0.5f)) * 0.5f) * arg2;
            *((f32 *)((arg0 + (s0 * 0xC)) + 0xE24)) = fv;
            fv = sp30[2];
            if (a0 == 0) {
                fv = -fv;
            }
            fv = fs0b + (fv * arg2);
            do {
                *((f32 *)((arg0 + (s0 * 0xC)) + 0xE28)) = fv;
                s0++;
            } while (0);
        }
    }

    t = arg0 + ((arg1) * 0xC);
    *((f32 *)(t + 0x1390)) = -fs3;
    *((f32 *)(t + 0x1394)) = 0;
    *((f32 *)(t + 0x1398)) = -fs0b;
    normalize_vector((f32 *)(&arg0[((arg1) * 0xC) + 0x1390]));
    *((s32 *)(arg0 + 0xA4)) |= 0x40;
}

struct NabooLight {
    u8 pad00[0xC];
    Vec3f dir;  /* 0x0C */
    u8 pad18[0xC];
    f32 unk24;
    f32 unk28;
    f32 unk2C;
    f32 unk30;
};

extern struct NabooLight D_menu_overlay_800CCBF4;

u8 handleNabooFlightInput(void **list, struct NabooT16Ctx *ctx, u8 pad, f32 fade, f32 dt, u8 inputOn, u16 craft,
                          u8 wobble) {
    f32 v;
    f32 w;
    f32 y;
    f32 d;
    s16 x;
    f32 a;
    f32 t;
    f32 k;
    f32 ph;
    u8 slot;
    s32 i;
    u8 c;
    struct NabooListNode *head;
    struct NabooListNode *node;
    struct NabooT16Entry *e;

    if (inputOn && (readControllerInputs(pad) & 0x400100)) {
        ctx->rollVel += 7.5f;
        if (ctx->rollVel > 150.0f) {
            ctx->rollVel = 150.0f;
        }
    } else if (inputOn && (readControllerInputs(pad) & 0x800200)) {
        ctx->rollVel -= 7.5f;
        if (ctx->rollVel < -150.0f) {
            ctx->rollVel = -150.0f;
        }
    } else {
        v = ctx->rollVel;
        if (v != 0.0f) {
            if (v < 0.0f) {
                ctx->rollVel = v + fabsfAsm(v) * 5.0f / 25.0f;
                if (ctx->rollVel > -20.0f) {
                    ctx->rollVel = -20.0f;
                }
            } else if (v > 0.0f) {
                ctx->rollVel = v - fabsfAsm(v) * 5.0f / 25.0f;
                if (ctx->rollVel < 20.0f) {
                    ctx->rollVel = 20.0f;
                }
            }
            a = floatModulo(ctx->angle, 12.413794f);
            a = ctx->angle - a;
            t = a + 10.0f;
            if (fabsfAsm(ctx->rollVel) < 25.0f) {
                a = ctx->angle;
                if ((a < t) ? (t - a < 0.5f) : (a - t < 0.5f)) {
                    ctx->angle = t;
                    ctx->rollVel = 0.0f;
                }
            }
        }
    }
    ctx->angle += dt * ctx->rollVel;
    if (ctx->angle < 0.0f) {
        ctx->angle += 360.0f;
    }
    if (ctx->angle >= 360.0f) {
        ctx->angle -= 360.0f;
    }
    if (fade > 0.05f) {
        ph = D_menu_overlay_800CF074 / 30.0f * 3.2f;
        initVec4TripletFromArgs(ctx->mat0, 0.34f, 0.34f, 0.34f);
        k = 1.0f - fade;
        composeRotationMatrixSlot1(ctx->mat0, ctx->angle + k * 69.69f);
        composeRotationMatrixSlot0(ctx->mat0, ctx->pitch);
        addVec3At0x24(ctx->mat0, 0.0f, ctx->height, 2.41421f - k * 0.8172f);
        zmemcpy((u8 *)ctx->mat1, (u8 *)ctx->mat0, 0x30);
        ctx->meshA.flags &= ~0x60;
        ctx->meshB.flags &= ~0x60;
        list[1] = &D_menu_overlay_800CCBF4;
        D_menu_overlay_800CCBF4.dir[0] = 0.0f;
        D_menu_overlay_800CCBF4.dir[1] = ctx->height;
        D_menu_overlay_800CCBF4.dir[2] = 0.41421008f;
        D_menu_overlay_800CCBF4.unk24 = sinf(ph) * 0.35f + 1.1f;
        D_menu_overlay_800CCBF4.unk28 = sinf(ph) * 0.3f + 1.1f;
        D_menu_overlay_800CCBF4.unk2C = sinf(ph) * 0.25f + 1.1f;
        D_menu_overlay_800CCBF4.unk30 = sinf(D_menu_overlay_800CF074 / 30.0f * 7.2f) * 7.5f + 20.0f;
        ctx->meshA.flags |= 0x20;
        if (fade < 1.0f) {
            for (i = 0; i < 29; i++) {
                e = &ctx->front[i];
                c = fade * 255.0f;
                e->c24.a = e->c28.a = e->c2C.a = e->c30.a = c;
                e = &ctx->back[i];
                c = fade * 255.0f;
                e->c24.a = e->c28.a = e->c2C.a = e->c30.a = c;
            }
            ctx->meshA.flags |= 0x20;
            ctx->meshB.flags |= 0x20;
        }
        do { // list insert as a block: keeps the prev = NULL store ahead of the craft test
            head = list[0];
            node = &ctx->link2;
            ctx->link2.next = head;
            if (head != NULL) {
                head->prev = node;
            }
            ctx->link2.prev = NULL;
            list[0] = node;
        } while (0);
        if (craft == 13 || craft == 14) {
            buildVwingRenderMatrices(list, fade);
        }
        do {
            head = list[0];
            node = &ctx->link;
            ctx->link.next = head;
            if (head != NULL) {
                head->prev = node;
            }
            ctx->link.prev = NULL;
            list[0] = node;
        } while (0);
    } else {
        ctx->slot = 0xFF;
        ctx->timer = 0.0f;
    }
    slot = floatModulo(ctx->angle + 270.0f + 0.04027778f, 360.0f) / 360.0f * 29.0f + 0.75f;
    if (slot >= 29) {
        slot -= 29;
    }
    if (slot != ctx->slot) {
        if (ctx->slot != 0xFF) {
            computeNabooBankingOrientation((u8 *)ctx, ctx->slot, 1.0f);
            bsearchFactor5TableByU16Key(0x7A, 0x6E, 0x40);
        }
        ctx->slot = slot;
        ctx->timer = 0.0f;
    }
    computeNabooBankingOrientation((u8 *)ctx, slot, wobble ? (sinf(ctx->timer * 6.2f) * 0.2f + 0.1f) * fade + 1.0f : 1.0f);
    ctx->timer += dt;
    return slot;
}

extern u8 D_menu_overlay_800CEF30; // confirm state
extern u8 D_menu_overlay_800CEF31; // confirm count
extern f32 D_menu_overlay_800CEF34;
extern f32 D_menu_overlay_800CCC4C;
extern s32 D_menu_overlay_800CCC50;
extern s8 D_menu_overlay_800CCC54;
extern s8 D_menu_overlay_800CCC55;
extern s8 D_menu_overlay_800CCC56;
extern s8 D_menu_overlay_800CCC57;
extern struct UnkFourBytes D_menu_overlay_800A6654;
void updateMenuPerFrame(struct UnkMenuView *, f32, f32, u8, u8);

u16 handleNabooActionButtons(u8 arg0, s32 arg1, f32 arg2, struct UnkMenuView *arg3, f32 arg4, u8 arg5) {
    f32 t;
    f32 fs1;
    f32 fs0;
    u8 j;
    s32 mask;
    s32 p;
    u8 flag0;
    u32 i;
    char *txt;
    s32 ret;

    ret = arg1;
    if (arg0 == 1) {
        D_menu_overlay_800CEF31 = 0;
        D_menu_overlay_800CEF30 = 0;
        D_menu_overlay_800CEF34 = 0.0f;
        return 0;
    }
    switch (D_menu_overlay_800CEF30) {
    case 0:
        t = D_menu_overlay_800CEF34 + 2.0f * arg2;
        D_menu_overlay_800CEF34 = t;
        if (t > 1.0f) {
            D_menu_overlay_800CEF34 = 1.0f;
        }
        j = 2;
        fs1 = 1.0f - D_menu_overlay_800CEF34;
        flag0 = D_menu_overlay_800CEF31 == 0;
        fs0 = fs1 * 254.0f;
        do {
            activateAnimationKeyframe(5, j, (u8)fs0);
            j++;
        } while (j < 5);
        if (flag0) {
            j = 0;
            do {
                if (j != D_menu_overlay_800CF162) {
                    D_menu_overlay_800CF180[j].unk1C = fs1;
                }
                j++;
            } while (j < 3);
        }
        t = arg4 * 85.0f * ((f32)getPlayerSlotFieldAt34(5, arg3->unk94)->rgba.a / 255.0f);
        activateAnimationKeyframe(5, 8, (u8)t);
        if (D_menu_overlay_800CEF34 == 1.0f) {
            applyTieInterceptorAnimState(arg3, 0xD, 0);
            if (D_menu_overlay_800CEF31 != 0) {
                arg3->text[2] = getGameOrFrontText(0xBB);
                arg3->scale[2] = 1.2f;
                for (i = 0; i < arg3->count; i++) {
                    mask = 1;
                    if (((mask << i) & 4) != 0) {
                        struct ui_element_mk2 *v;

                        setPlayerSlotAnimationFlag(5, arg3->text[i], (u16)i, (s16)((u16)arg3->pos[i].x - 0x100), (s16)((u16)arg3->pos[i].y + (arg3->baseY + (i * 0x24 - arg3->count * 0x12))));
                        samplePlayerAnimChannel(5, (u16)i, arg3->scale[i]);
                        v = getPlayerSlotFieldAt34(5, (u16)i);
                        arg3->animX[i] = v->xpos;
                        arg3->animY[i] = v->ypos;
                    }
                }
            }
            updateMenuPerFrame(arg3, arg2, arg4, 0, 0);
            D_menu_overlay_800CEF30 = 1;
        }
        break;
    case 1:
        t = D_menu_overlay_800CEF34 - 2.0f * arg2;
        D_menu_overlay_800CEF34 = t;
        if (t < 0.0f) {
            D_menu_overlay_800CEF34 = 0.0f;
            D_menu_overlay_800CEF30 = 2;
        }
        j = 2;
        fs0 = (1.0f - D_menu_overlay_800CEF34) * 254.0f;
        do {
            activateAnimationKeyframe(5, j, (u8)fs0);
            j++;
        } while (j < 5);
        t = arg4 * 85.0f * ((f32)getPlayerSlotFieldAt34(5, arg3->unk94)->rgba.a / 255.0f);
        activateAnimationKeyframe(5, 8, (u8)t);
        break;
    case 2:
        if (getControllerNewButtonsPressed(arg5) & 0x9000) {
            if (arg3->unk94 == 3) {
                if (D_menu_overlay_800CEF31 == 0) {
                    bsearchFactor5TableByU16Key(0x6A, 0x64, 0x40);
                    D_menu_overlay_800CEF30 = 0;
                    D_menu_overlay_800CEF31++;
                    break;
                }
                bsearchFactor5TableByU16Key(0x18, 0x5F, 0x40);
                clearAccountRecordAndMarkInactive(*(u8 *)&D_menu_overlay_800CF162);
                D_menu_overlay_800CF180[D_menu_overlay_800CF162].unk0C = 0;
                D_menu_overlay_800CF180[D_menu_overlay_800CF162].unk14 = 0;
                D_menu_overlay_800CCC50 = 0;
                D_menu_overlay_800CCC57 = 0;
                D_menu_overlay_800CCC55 = 1;
                *(struct UnkFourBytes *)((u8 *)&D_menu_overlay_800CF180[D_menu_overlay_800CF162] + 0x10) = D_menu_overlay_800A6654;
            } else {
                bsearchFactor5TableByU16Key(0x19, 0x64, 0x40);
            }
            D_menu_overlay_800CCC54 = 0;
            D_menu_overlay_800CCC56 = 1;
            D_menu_overlay_800CCC4C = 1.0f;
            txt = getGameOrFrontText(0xA8);
            if (arg3->unkA4 == 0.0f) {
                arg3->unkAC = txt;
            }
            ret = 9;
        } else {
            unsetControllerNewButtonsPressed(arg5, 0xD000);
            ret = 0xFFFF;
        }
        break;
    }
    return ret & 0xFFFF;
}

struct EliteRoguesState {
    u8 state;  /* 0x00 */
    s8 start;  /* 0x01 first table entry on the page (0 or 5) */
    s8 dir;    /* 0x02 page step, 1 or -1 */
    u8 pad03;
    f32 timer; /* 0x04 */
    f32 x[20]; /* 0x08 */
    f32 y[20]; /* 0x58 */
};

extern char D_menu_overlay_800CF260[];
extern struct some_texture_context *D_menu_overlay_800CF114;
extern struct rgba D_menu_overlay_800CC898;
extern struct rgba mainMenuWhiteColor;

void eliteRoguesMenuHandler(struct EliteRogueData *scores, struct EliteRoguesState *st, u8 port, f32 dt, f32 fade) {
    char buf[128];
    char medals[3][48];
    u16 xs[6] = { 0x2D, 0x5A, 0x140, 0x168, 0x190, 0 };
    u16 ys[4] = { 0x13D, 0x165, 0x18D, 0 };
    struct rgba col;
    char name[4];
    f32 level;
    f32 t;
    f32 u;
    f32 off;
    f32 v;
    f32 w;
    f32 y;
    f32 d;
    char *p;
    char *sfx;
    s8 i;
    s8 j; // row counter of the name loop, reused by the bright-yellow loop
    s8 k; // the name loop has its own counter (s4); sharing i puts it in i's register
    s8 dir;
    u32 rank;
    s32 n;
    u32 q;
    struct ui_element_mk2 *el;
    struct ui_element *hl;

    level = 0.0f;
    switch (st->state) {
    case 0:
        setPlayerSlotPointerAndFlag(0xB, xs, 5);
        setPlayerSlotPointerAndFlag(5, xs, 5);
        setMenuOverlayHeaderState(1, 0, 0);
        buf[0] = 0;
        D_menu_overlay_800CF260[0] = 0;
        medals[2][0] = 0;
        medals[1][0] = 0;
        medals[0][0] = 0;
        j = 0;
        for (k = st->start; k < st->start + 5; k++) {
            // rank = (bronze + 2 * silver + 4 * gold) / 4; the (u8) cast gives the target's lbu of the low byte
            rank = (u32)(((u8)scores[k].medals.as_short & 0x1F) + ((scores[k].medals.as_short >> 5) & 0x1F) * 2 +
                    ((scores[k].medals.as_short >> 10) & 0x1F) * 4) >> 2;
            if (rank >= 16) {
                rank = 15;
            }
            sprintf(D_menu_overlay_800CF260 + strlen(D_menu_overlay_800CF260), "\t\t%s\t\t\t\n\t\t%s",
                    getGameOrFrontText(scores[k].current_level), getGameOrFrontText(rank + 0x92) + 1);
            D_menu_overlay_800CF260[strlen(D_menu_overlay_800CF260) - 1] = 0;
            sprintf(D_menu_overlay_800CF260 + strlen(D_menu_overlay_800CF260), "\n\n");
            p = buf + strlen(buf);
            // a call in each arm (cross-jumped into one jal); a plain id variable lets jump2 fold the arms
            if (k == 0) {
                sfx = getGameOrFrontText(0xBF);
            } else if (k == 1) {
                sfx = getGameOrFrontText(0xC0);
            } else if (k == 2) {
                sfx = getGameOrFrontText(0xC1);
            } else {
                sfx = getGameOrFrontText(0xC2);
            }
            sprintf(p, "%d%s\n\n\n", k + 1, sfx);
            sprintf(medals[0] + strlen(medals[0]), "%d\n\n\n", scores[k].medals.as_bit_field.golds);
            sprintf(medals[1] + strlen(medals[1]), "%d\n\n\n", scores[k].medals.as_bit_field.silvers);
            sprintf(medals[2] + strlen(medals[2]), "%d\n\n\n", scores[k].medals.as_bit_field.bronzes);
            name[0] = scores[k].name[0];
            name[1] = scores[k].name[1];
            name[2] = scores[k].name[2];
            name[3] = 0;
            setPlayerSlotAnimationFlag(5, name, j + 1, -0xB4, j * 51 - 110);
            j++;
        }
        setPlayerSlotAnimationFlag(0xB, D_menu_overlay_800CF260, 1, -0xDC, -0x6E);
        setPlayerSlotAnimationFlag(0xB, buf, 2, -0xD1, -0x66);
        setMenuOverlayHeaderState(2, 0x200, 0);
        for (i = 0; i < 3; i++) {
            // the third column sits one pixel further right; `+ (i == 2)` becomes the target's set-then-overwrite
            setPlayerSlotAnimationFlag(0xB, medals[i], i + 3, ys[i] - 0x1C5 + (i == 2), -0x66);
        }
        setMenuOverlayHeaderState(1, 0, 0);
        for (j = 0; j < 5; j++) {
            samplePlayerAnimChannel(5, j + 1, 0.71f);
            setPlayerSlotEntryRGB(5, j + 1, &mainMenuBrightYellowColor);
        }
        for (i = 1; i < 6; i++) {
            setPlayerSlotEntryRGB(0xB, i, &mainMenuGreyColor);
            samplePlayerAnimChannel(0xB, i, 1.0f);
        }
        setPlayerSlotPointerAndFlag(8, ys, 7);
        setPlayerSlotAnimationFlag(8, "\t\4\t\3\t\2\n\n\n\t\4\t\3\t\2\n\n\n\t\4\t\3\t\2\n\n\n\t\4\t\3\t\2\n\n\n\t\4\t\3\t\2",
                                   1, -0xC4, -0x5E);
        relocateLookupEntryToNewKey(D_menu_overlay_800CF078, getPlayerSlotFieldAt34(8, 1), 0x19);
        setPlayerSlotEntryRGB(8, 1, &mainMenuWhiteColor);
        samplePlayerAnimChannel(8, 1, 1.0f);
        setMenuOverlayHeaderState(2, 0x200, 0);
        clearPlayerSlotPointerAndFlag(0xB);
        clearPlayerSlotPointerAndFlag(8);
        clearPlayerSlotPointerAndFlag(5);
        for (i = 0; i < 5; i++) {
            el = getPlayerSlotFieldAt34(0xB, i + 1);
            st->x[i] = el->xpos;
            st->y[i] = el->ypos;
            el = getPlayerSlotFieldAt34(5, i + 1);
            st->x[i + 5] = el->xpos;
            st->y[i + 5] = el->ypos;
            if (i < 1) {
                el = getPlayerSlotFieldAt34(8, i + 1);
                st->x[i + 10] = el->xpos;
                st->y[i + 10] = el->ypos;
            }
        }
        st->state = 1;
    case 1:
        v = st->timer + dt * 1.2717f;
        st->timer = v;
        if (v > 1.0f) {
            st->timer = 1.0f;
        }
        level = st->timer * 254.0f;
        if (st->timer == 1.0f) {
            st->timer = 0.0f;
            st->state = 2;
        }
        break;
    case 2:
        dir = 1;
        st->timer += dt;
        level = 254.0f;
        if (getControllerNewButtonsPressed(port) & 0xA00A00) {
            dir = -1;
            st->timer = 10.0f;
        }
        if (getControllerNewButtonsPressed(port) & 0x500500) {
            st->timer = 10.0f;
        }
        if (st->timer >= 10.0f) {
            bsearchFactor5TableByU16Key(0x7B, 0x3C, 0x40);
            st->dir = dir;
            st->timer = 0.0f;
            st->state = 3;
        }
        break;
    case 3:
        v = st->timer + dt * 1.2717f;
        st->timer = v;
        if (v > 1.0f) {
            st->timer = 1.0f;
        }
        level = (1.0f - st->timer) * 254.0f;
        if (st->timer == 1.0f) {
            st->start += st->dir * 5;
            if (st->start >= 10) {
                st->start = 0;
            }
            if (st->start < 0) {
                st->start = 5;
            }
            st->timer = 0.0f;
            st->state = 0;
        }
        break;
    }
    for (i = 0; i < 8; i++) {
        setLookupEntryField5ByKey(D_menu_overlay_800CF080, getPlayerSlotFieldAt34(0xB, i), 0);
    }
    t = level * fade / 254.0f;
    for (i = 0; i < 5; i++) {
        off = quadraticEaseInOut(1.0f - t) * 350.0f;
        if (st->state == 3) {
            off = -off;
        }
        activateAnimationKeyframe(0xB, i + 1, 0xFF);
        el = getPlayerSlotFieldAt34(0xB, i + 1);
        y = st->y[i];
        if (i < 2) {
            d = -off; // a separate negation: `y + -off` folds to sub.s, the target has neg.s + add.s
            el->ypos = y + d;
        } else {
            el->ypos = y + off;
        }
        activateAnimationKeyframe(5, i + 1, 0xFE);
        getPlayerSlotFieldAt34(5, i + 1)->ypos = st->y[i + 5] + off;
        if (i < 1) {
            activateAnimationKeyframe(8, i + 1, 0xFE);
            getPlayerSlotFieldAt34(8, i + 1)->ypos = st->y[i + 10] + off;
        }
    }
    for (i = 0; i < 5; i++) {
        w = quadraticEaseInOut(sinf(D_menu_overlay_800CF074 / 10.0f + (f32)(4 - i) * 3.1415927f / 3.0f) * 0.5f + 0.5f);
        u = 1.0f - w;
        col.r = mainMenuDimYellowColor.r * w + u * 255.0f;
        col.g = mainMenuDimYellowColor.g * w + u * 255.0f;
        col.b = mainMenuDimYellowColor.b * w + u * 255.0f;
        setPlayerSlotEntryRGB(5, i + 1, &col);
    }
    if (gGameSettings.unk24 != 0) {
        hl = getStructField0xC(D_menu_overlay_800CF114);
        n = gGameSettings.unk24 - 1;
        if (n >= st->start && n < st->start + 5) {
            hl->flags |= 3;
            hl->rgba = D_menu_overlay_800CC898;
            hl->width_scale = 3.9f;
            hl->height_scale = 2.55f;
            hl->xpos = hl->width_scale * -64.0f;
            hl->ypos = hl->height_scale * -16.0f - 93.0f + (f32)(gGameSettings.unk24 - st->start - 1) * 51.0f;
            q = (sinf(D_menu_overlay_800CF074 / 5.5f) * 15.0f + 75.0f) * level / 254.0f * fade;
            hl->rgba.a = q;
            setLookupEntryField5ByKey(D_menu_overlay_800CF078, (struct ui_element_mk2 *)hl, (q & 0xFF) != 0);
        } else {
            setLookupEntryField5ByKey(D_menu_overlay_800CF078, (struct ui_element_mk2 *)hl, 0);
        }
    }
}

void tickMenuOptionEntry(u8 arg0) {
    u8 var_a1;
    u8 var_v1;
    f32 var_fs0;
    f32 var_fs1;
    struct ui_element_mk2 *temp_s3;

    if (arg0 != 0) {
        var_v1 = 9;
    } else {
        var_v1 = 8;
    }
    if (arg0 != 0) {
        var_a1 = 0xA;
    } else {
        var_a1 = 0x10;
    }
    if (arg0 != 0) {
        var_fs1 = 0.48f;
    } else {
        var_fs1 = 1.0f;
    }
    if (arg0 != 0) {
        var_fs0 = 212.0f;
    } else {
        var_fs0 = 160.0f;
    }
    if (gGameSettings.unk16 != 0) {
        temp_s3 = getPlayerSlotFieldAt34(var_v1, var_a1);
        setMenuOverlayHeaderState(2, 0x200, 0);
        setPlayerSlotAnimationFlag(var_v1, getGameOrFrontText(0xBE), var_a1, (var_fs0 + -256.0f), 0xBE);
        setPlayerSlotEntryRGB(var_v1, var_a1, &mainMenuBrightYellowColor);
        samplePlayerAnimChannel(var_v1, var_a1, var_fs1);
        if (arg0 != 0) {
            temp_s3->height_scale *= 1.2f;
        }
        activateAnimationKeyframe(var_v1, var_a1, 0xFE);
    } else {
        activateAnimationKeyframe(var_v1, var_a1, 0);
    }
}

extern char D_menu_overlay_800A6644[];
extern void *D_menu_overlay_800CF0FC;
extern s32 D_menu_overlay_800CF070;
extern struct ui_element *D_menu_overlay_800CFE34;
u8 tickMultiPartVoiceLine(struct UnkVoiceLine *, f32);
void setVoiceLineLoopFlag(void *);
void postLevelSaveInit(u8);
u8 postLevelStatScreen(struct mission_stats *, u8, u8);
void loadMenuSceneModelAndMaterials(void **);
void animateMenuSceneTransform(void **, f32, f32, f32);
void setMenuObjectColorPreset(s32, u8);

void runMenuRandomBackdropScreen(u8 arg0, struct mission_stats *arg1, u8 arg2, u8 arg3) {
    char buf[16];
    s32 tracks[4] = { 0x35, 0x36, 0x36, 0x37 };
    u8 done;
    f32 dir; // a spilled variable: reload re-reads its 1.0 from .rodata at the test, as the target does
    f32 zoom;
    f32 musicWait;
    f32 timer;
    f32 dt;
    f32 scene;
    f32 frame;
    f32 fadeIn;
    f32 e;
    u32 state;
    u8 restarted;
    u8 skip;
    s32 kind;

    done = 0;
    initVwingHudAndSlotState();
    preloadMenuMusicSetA();
    loadMenuSceneModelAndMaterials((void **)&D_menu_overlay_800CF090);
    scene = 0.0f;
    zoom = scene;
    musicWait = 1.0f;
    dir = 1.0f;
    timer = scene;
    sprintf(buf, D_menu_overlay_800A6644, (s16)((s16)rand() % 7) + 1);
    skip = 0;
    restarted = skip;
    state = 0;
    D_menu_overlay_800CF108 = buildScaledFormatTextElement(buf, 2, 0x40, 0x20, 0, D_main_bss_80138920);
    insertLookupEntry(D_menu_overlay_800CF07C, (struct ui_element_mk2 *)getStructField0xC(D_menu_overlay_800CF108), 0xA);
    frame = scene;
    setLookupEntryField5ByKey(D_menu_overlay_800CF07C, (struct ui_element_mk2 *)getStructField0xC(D_menu_overlay_800CF108), 1);
    setChildPosFromI16Pair(D_menu_overlay_800CF108, -0x100, -0xE0);
    fadeIn = scene;
    postLevelSaveInit(arg3);
    loadMedalInfo();
    kind = postLevelStatScreen(arg1, arg2, arg3);
    setMenuObjectColorPreset((s32)D_menu_overlay_800CF0FC, kind);
    createMenuTextLabels(kind == 0);
    setMenuAnimGroupFrame(scene, scene);
    D_menu_overlay_800CF070 = playSongById(0x1D, tracks[arg3], (struct SNG_file_header *)findAudioChannelById(tracks[arg3]), 0);
    D_menu_overlay_800CF074 = scene;
    for (;;) {
        dt = advanceWrappingPhaseAccumulator();
        pollControllerInputs();
        setNewAndPreviousButtonsPressed();
        D_menu_overlay_800CF074 += dt * 30.0f;
        rand();
        D_menu_overlay_800CF090.unk00 = 0;
        switch (state) {
        case 0:
            if (scene == 1.0f) {
                fadeIn += dt;
                if (fadeIn > 1.0f) {
                    fadeIn = 1.0f;
                }
                D_menu_overlay_800CFE34->rgba.a = fadeIn * 255.0f;
                if (fadeIn == 1.0f) {
                    state = 1;
                }
            }
            break;
        case 1:
            if ((getControllerNewButtonsPressed(arg0) & 0x9000) || restarted) {
                state = 2;
            }
            break;
        case 2:
            frame += dt;
            if (frame > 1.0f) {
                frame = 1.0f;
            }
            setMenuAnimGroupFrame(frame, dt);
            D_menu_overlay_800CFE34->rgba.a = (1.0f - frame) * 255.0f;
            if (frame == 1.0f) {
                setLookupEntryField5ByKey(D_menu_overlay_800CF078, (struct ui_element_mk2 *)D_menu_overlay_800CFE34, 0);
                state = 3;
            }
            break;
        case 3:
            timer += dt;
            if (!skip && timer > 1.5f && !arg3) {
                skip = 1;
            }
            if (getControllerNewButtonsPressed(arg0) & 0x9000) {
                if (D_menu_overlay_800CF154 != NULL) {
                    setVoiceLineLoopFlag(D_menu_overlay_800CF154);
                }
                bsearchFactor5TableByU16Key(0x44, 0x6E, 0x40);
                queueAudioVoiceCmd(0, 0x6D6, D_menu_overlay_800CF070, 1);
                state = 5;
                beginSceneRenderFrame(8);
            }
            setMenuAnimGroupFrame(frame, dt);
            break;
        case 5:
            zoom += dt * 0.5f;
            if (zoom > 1.0f) {
                zoom = 1.0f;
                done = 1;
            }
            D_menu_overlay_800CFE30->width_scale = quadraticEaseInOut(zoom) * 3.2f * 512.0f / 640.0f;
            D_menu_overlay_800CFE30->height_scale = quadraticEaseInOut(zoom) * 3.2f;
            D_menu_overlay_800CFE30->xpos = D_menu_overlay_800CFE30->width_scale * -128.0f;
            D_menu_overlay_800CFE30->ypos = D_menu_overlay_800CFE30->height_scale * -128.0f;
            setLookupEntryField5ByKey(D_menu_overlay_800CF078, (struct ui_element_mk2 *)D_menu_overlay_800CFE30, 1);
            break;
        }
        if (!isSongHandleActive(D_menu_overlay_800CF070)) {
            musicWait -= dt;
            if (musicWait < 0.0f) {
                D_menu_overlay_800CF070 = playSongById(0xC, 0x1C, (struct SNG_file_header *)findAudioChannelById(0x1C), 0);
                restarted = 1;
            }
        }
        if (D_menu_overlay_800CF154 != NULL && tickMultiPartVoiceLine(D_menu_overlay_800CF154, dt) == 1) {
            queueAudioVoiceCmd(0x78, 0x1F4, D_menu_overlay_800CF070, 0);
            D_menu_overlay_800CF154 = NULL;
        }
        if (dir > 0.0f) {
            scene += dt * 0.5f;
            if (scene > 1.0f) {
                scene = 1.0f;
            }
        } else {
            scene -= dt;
            if (scene < 0.0f) {
                scene = 0.0f;
            }
        }
        if (kind) {
            f32 t = quadraticEaseInOut(scene); // own variable: puts the a0 setup ahead of the move

            animateMenuSceneTransform((void **)&D_menu_overlay_800CF090, t, D_menu_overlay_800CF074, 0);
            updateMenuElementTimedPosition(t, 0);
        } else {
            e = quadraticEaseInOut(scene);
            updateVwingTrailGeometry((struct UnkVwingTrailList *)&D_menu_overlay_800CF090, e, D_menu_overlay_800CF074);
            updateMenuElementTimedPosition(e, 1);
        }
        if (done == 1) {
            break;
        }
        waitForPrevFrameDone();
        frameStartReset();
        {
            s32 saved = D_menu_overlay_800CF090.unk00;

            D_menu_overlay_800CF090.unk00 = 0;
            D_menu_overlay_800CF090.unk0C = (s32)rebuildActiveDisplayObjectList(D_menu_overlay_800CF07C);
            D_menu_overlay_800CF090.unk08 = 0;
            setupCameraMatrices(&D_menu_overlay_800CF090);
            initRenderStateArrays();
            D_menu_overlay_800CF090.unk08 = (s32)rebuildActiveDisplayObjectList(D_menu_overlay_800CF078);
            D_menu_overlay_800CF090.unk0C = 0;
            D_menu_overlay_800CF090.unk00 = saved;
            setupCameraMatrices(&D_menu_overlay_800CF090);
        }
        drawFrameProfilerBars();
        submitGfxFrame();
    }
    bufferArbiterProducerScanWait();
    shutdownFormatMessageWorker();
    finalizeCurrentSpeechBuffer();
    tickMusyXIfActive();
    while (!anyAudioSlotActive()) {
    }
}

extern struct UnkHelmetMatInner *D_menu_overlay_800CFE20[];
extern u16 D_menu_overlay_800CFA6C;
extern void *D_menu_overlay_800CF0FC;

void loadMenuSceneModelAndMaterials(void **arg0) {
    char buf[12];
    u8 i;
    struct UnkHelmetMatInner *mat;

    load_hmt_and_hob("frontend/medal/medal", NULL, 0, 0);
    D_menu_overlay_800CF0FC = walkMeshdef0List("medal");
    applyFlagsToMeshTreeOrList(D_menu_overlay_800CF0FC, NULL, 0x01060000, 0);
    for (i = 0; i < 3; i++) {
        sprintf(buf, D_menu_overlay_800A6A1C, i);
        mat = lookupHmtMaterialByName(D_menu_overlay_800CF0FC, buf, NULL)->unk10->unk8;
        D_menu_overlay_800CFE20[i] = mat;
        mat->unkC &= ~8;
        setMaterialFlagByIdInMeshTree(D_menu_overlay_800CFE20[i], 0xFFFF, D_menu_overlay_800CFA6C);
    }
    loadVwingMeshAssets(0, 1);
}

extern struct UnkMenuObjColor D_menu_overlay_800CCD10;
#define SCENE_MAT ((f32 (*)[3])((u8 *)D_menu_overlay_800CF0FC + 0x28))
struct EnvMapMesh;
void transformSceneMeshVertices(struct EnvMapMesh *, Mat4x3, Vec3f, f32);

void animateMenuSceneTransform(void **arg0, f32 arg1, f32 arg2, f32 arg3) {
    char buf[16];
    Vec3f eye;
    struct UnkMenuMat mat;
    f32 t;
    f32 ft;
    f32 sc;
    s32 i;
    u8 *m;
    u8 *prev;

    if (arg1 > 0.05f) {
        t = arg2 / 45.0f;
        D_menu_overlay_800CCD10.dir0[2] = 0.5f;
        D_menu_overlay_800CCD10.dir1[0] = sinf(t);
        D_menu_overlay_800CCD10.dir1[1] = cosf(t);
        D_menu_overlay_800CCD10.dir1[2] = 0.5f;
        normalize_vector(D_menu_overlay_800CCD10.dir0);
        normalize_vector(D_menu_overlay_800CCD10.dir1);
        arg0[1] = &D_menu_overlay_800CCD10;
        applyFlagsToMeshTreeOrList(D_menu_overlay_800CF0FC, NULL, 0x20, 0x100000);
        eye[0] = cosf((arg2 * 1.1f * 3.1415927f) / 180.0f) * 0.9f;
        eye[1] = sinf((arg2 * 1.3f * 3.1415927f) / 180.0f) * 0.8f;
        eye[2] = (sinf((arg2 * 3.1415927f) / 180.0f) * 0.5f) + 6.0f;
        transformSceneMeshVertices((struct EnvMapMesh *)D_menu_overlay_800CFE20[0], SCENE_MAT, eye, 0.5f);
        transformSceneMeshVertices((struct EnvMapMesh *)D_menu_overlay_800CFE20[1], SCENE_MAT, eye, 2.5f);
        transformSceneMeshVertices((struct EnvMapMesh *)D_menu_overlay_800CFE20[2], SCENE_MAT, eye, 1.0f);
        sc = arg1 * 1.54f; // own variable: reusing t costs arg1 its callee-saved register
        initVec4TripletFromArgs((f32 (*)[3])&mat, sc, sc, sc);
        ft = quadraticEaseInOut(arg3);
        if (ft > 0.5f) {
            ft = 1.0f - ft;
        }
        ft = 1.0f - (ft / 1.4f);
        applyScaleToMat3x4((f32 (*)[3])&mat, ft, ft, ft);
        composeRotationMatrixSlot0((f32 (*)[3])&mat, (sinf(arg2 / 29.0f) * 2.5f) + 180.0f);
        composeRotationMatrixSlot1((f32 (*)[3])&mat, sinf(arg2 / 37.0f) * 2.5f);
        composeRotationMatrixSlot2((f32 (*)[3])&mat, (quadraticEaseInOut(arg1) * 360.0f) + 180.0f);
        i = 0;
        composeRotationMatrixSlot2((f32 (*)[3])&mat, quadraticEaseInOut(arg3) * 360.0f);
        addVec3At0x24((f32 (*)[3])&mat, 0, 0, 15.0f);
        do {
            sprintf(buf, D_menu_overlay_800A6A1C, 2 - (i & 0xFF));
            m = (u8 *)lookupHmtMaterialByName(D_menu_overlay_800CF0FC, buf, NULL);
            do {
                *((struct UnkMenuMat *)(m + 0x1C)) = mat;
                prev = *arg0;
                *((u8 **)m) = prev;
                if (prev != 0) {
                    *((u8 **)(prev + 4)) = m;
                }
                *((s32 *)(m + 4)) = 0;
                *arg0 = m;
            } while (0);
            i += 1;
        } while (((u32)(i & 0xFF)) < 3U);
    }
}

extern struct UnkMenuObjColor D_menu_overlay_800CCC58;
extern struct UnkMenuObjColor D_menu_overlay_800CCD10;

void setMenuObjectColorPreset(s32 arg0, u8 arg1) {
    switch (arg1) {
    case 0:
        D_menu_overlay_800CCC58.unk24 = 0.20769233f;
        D_menu_overlay_800CCC58.unk28 = 0.2f;
        D_menu_overlay_800CCC58.unk2C = 0.1923077f;
        D_menu_overlay_800CCC58.unk7C = 1.4f;
        D_menu_overlay_800CCC58.unk80 = 1.344f;
        D_menu_overlay_800CCC58.unk84 = 1.316f;
        return;
    case 1:
        D_menu_overlay_800CCD10.unk24 = 0.1f;
        D_menu_overlay_800CCD10.unk28 = 0.078f;
        D_menu_overlay_800CCD10.unk2C = 0.078f;
        D_menu_overlay_800CCD10.unk7C = 1.17f;
        D_menu_overlay_800CCD10.unk80 = 0.7f;
        D_menu_overlay_800CCD10.unk84 = 0.49f;
        return;
    case 2:
        D_menu_overlay_800CCD10.unk24 = 0.1f;
        D_menu_overlay_800CCD10.unk28 = 0.1f;
        D_menu_overlay_800CCD10.unk2C = 0.1f;
        D_menu_overlay_800CCD10.unk7C = 1.4f;
        D_menu_overlay_800CCD10.unk80 = 1.4f;
        D_menu_overlay_800CCD10.unk84 = 1.4f;
        return;
    case 3:
        D_menu_overlay_800CCD10.unk24 = 0;
        D_menu_overlay_800CCD10.unk28 = 0;
        D_menu_overlay_800CCD10.unk2C = 0;
        D_menu_overlay_800CCD10.unk84 = 0;
        D_menu_overlay_800CCD10.unk7C = 1.7f;
        D_menu_overlay_800CCD10.unk80 = 1.19f;
        return;
    }
}

extern char strMenuMedalSh[];
void createMenuTextLabels(u8 arg0) {
    char *var_a0;
    struct some_texture_context *temp_v0;
    struct ui_element *temp_v0_2;
    struct ui_element *temp_v0_3;
    struct ui_element *why;
    u8 why2_son_of_why;
    s8 var_v0;

    if (arg0) {
        var_a0 = "rebel_sh";
    } else {
        var_a0 = strMenuMedalSh;
    }
    D_menu_overlay_800CFE38 = loadNamedTextureDescriptor(var_a0, 0x40U, 0x40U, 1U);
    D_menu_overlay_800CFE2C = getStructField0xC(D_menu_overlay_800CFE38);
    D_menu_overlay_800CFE2C->flags |= 0x08C00003;
    D_menu_overlay_800CFE2C->rgba.r = 0xA;
    D_menu_overlay_800CFE2C->rgba.g = 0;
    D_menu_overlay_800CFE2C->rgba.b = 0;
    why = D_menu_overlay_800CFE2C;
    if (!arg0) {
        var_v0 = -0x38U;
    } else {
        // I don't get how this matches and I hate it
        why2_son_of_why = 0x40;
        var_v0 = -1U;
    }
    why->rgba.a = var_v0;
    insertLookupEntry(D_menu_overlay_800CF07C, D_menu_overlay_800CFE2C, 0xFU);
    D_menu_overlay_800CFE30 = getStructField0xC(loadNamedTextureDescriptor(strMenuMedalSh, why2_son_of_why, why2_son_of_why, 1U));
    D_menu_overlay_800CFE30->flags |= 0x02400003;
    D_menu_overlay_800CFE30->rgba.r = 0;
    D_menu_overlay_800CFE30->rgba.g = 0;
    D_menu_overlay_800CFE30->rgba.b = 0;
    D_menu_overlay_800CFE30->rgba.a = 0xFF;
    insertLookupEntry(D_menu_overlay_800CF078, D_menu_overlay_800CFE30, 0xFU);
}

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuMedalSh);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuTyComplete);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuTyFailed);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/11B970", strMenuTyOver);

extern char strMenuTyComplete[];
extern char strMenuTyFailed[];
extern char strMenuTyOver[];
extern struct rgba D_menu_overlay_800CC894;
extern struct ui_element *D_menu_overlay_800CFE34;

void postLevelSaveInit(u8 arg0) {
    char buf[0x20];
    char *names[4] = { strMenuTyComplete, strMenuTyFailed, strMenuTyFailed, strMenuTyOver };
    f32 scales[4] = { 1.0f, 1.0f, 1.0f, 1.0f };

    rs_strcpy((u8 *)buf, (u8 *)names[arg0]);
    if (arg0 != 3) {
        if (gGameSettings.languageSelect == 1) {
            sprintf(buf, "%s_d", names[arg0]);
        }
        if (gGameSettings.languageSelect == 2) {
            sprintf(buf, "%s_f", names[arg0]);
        }
    }
    D_menu_overlay_800CFE34 = getStructField0xC(loadNamedTextureDescriptor(buf, 0x40, 0x40, 1));
    D_menu_overlay_800CFE34->flags |= 0x06C00003;
    D_menu_overlay_800CFE34->rgba = D_menu_overlay_800CC894;
    D_menu_overlay_800CFE34->rgba.a = 0;
    // the global itself (no local copy) and scales[arg0] in place are both needed to match
    D_menu_overlay_800CFE34->width_scale = (scales[arg0] * 512.0f) / 640.0f;
    D_menu_overlay_800CFE34->height_scale = scales[arg0];
    D_menu_overlay_800CFE34->xpos = D_menu_overlay_800CFE34->width_scale * -224.0f;
    D_menu_overlay_800CFE34->ypos = D_menu_overlay_800CFE34->height_scale * -96.0f;
    insertLookupEntry(D_menu_overlay_800CF078, (struct ui_element_mk2 *)D_menu_overlay_800CFE34, 0xF);
    setLookupEntryField5ByKey(D_menu_overlay_800CF078, (struct ui_element_mk2 *)D_menu_overlay_800CFE34, 1);
}

extern u16 missionResultTextIds[];
extern u8 D_main_bss_80130B1C[];
extern u8 D_main_bss_80130B44;
extern struct rgba mainMenuGreenColor;
extern struct rgba mainMenuRedColor;
extern s16 D_menu_overlay_800CFA6E;
extern s16 D_menu_overlay_800CFA70;
extern f32 D_menu_overlay_800CFB00;
char *generateUnlockString(u8);
struct account_data *loadAccountDataIntoStruct(u8);
void registerSaveService(u8);
void stopSaveServiceWorker(void);

u8 postLevelStatScreen(struct mission_stats *stats, u8 level, u8 failed) {
    char buf[256];
    char buf2[256];
    s16 xs[3] = { 0xA0, 0xDC, 0xE6 };
    u8 rank;
    u8 next;
    u8 newBest;
    u8 oldRank;
    u8 acc;
    u8 metMask;
    u8 medal;
    struct game_medal_info *info;
    char *unlock;
    char *fmt;
    char *p;
    u16 i;
    u32 len;
    u32 len2;

    newBest = 0;
    oldRank = gMissionState.playerRank;
    if (failed) {
        stats->completion_time = 0;
    } else {
        medal = getMissionMedal(level, stats);
        if (gMissionState.medalPerLevel[level] < medal) {
            gMissionState.medalPerLevel[level] = medal;
            highScoreBubbleSort(level);
            newBest = 1;
        }
        unlockMissleUpgradeOnLevelCompletion(level);
    }
    next = (gMissionState.medalPerLevel[level] == 3) ? 3 : gMissionState.medalPerLevel[level] + 1;
    info = getMedalInfo(level, next);
    metMask = compareStatstoMedalInfo(info, stats);
    acc = calculateShotAccuracy(stats);
    rank = calculatePlayerRank(D_main_bss_80130B1C);
    if (failed) {
        unlock = NULL;
    } else {
        unlock = generateUnlockString(level);
    }
    gMissionState.playerRank = rank;
    stopSaveServiceWorker();
    unlockLevelsAndCraftsBasedOnMedalsEarned(gMissionState.medalPerLevel);
    loadAccountDataIntoStruct(D_main_bss_80130B44);
    registerSaveService(4);
    setPlayerSlotAnimationFlag(8, getGameOrFrontText(missionResultTextIds[failed]), 0xE, -0x100, -0x64);
    setPlayerSlotAnimationFlag(8, getGameOrFrontText(missionResultTextIds[failed]), 0xF, -0xFF, -0x62);
    setPlayerSlotAnimationFlag(5, getGameOrFrontText(level), 0, -0x100, -0x8C);
    setPlayerSlotAnimationFlag(5, getGameOrFrontText(level), 1, -0xFF, -0x8A);
    if ((s8)gMissionState.numLives[0] <= 0 || !failed) {
        buf[0] = 0;
    } else {
        sprintf(buf, ((s8)gMissionState.numLives[0] != 1) ? getGameOrFrontText(0xD0) : getGameOrFrontText(0xD1), (s8)gMissionState.numLives[0]);
    }
    if (unlock != NULL) {
        rs_strcpy((u8 *)buf, (u8 *)unlock);
    }
    setPlayerSlotAnimationFlag(8, buf, 2, -0x100, -0x48);
    setPlayerSlotAnimationFlag(8, buf, 3, -0xFF, -0x46);
    sprintf(buf, getGameOrFrontText(0xC3), getGameOrFrontText((u8)next + 0x57));
    setPlayerSlotAnimationFlag(8, buf, 4, -0x94, (level == 16) ? -0x16 : -0x32);
    setPlayerSlotAnimationFlag(8, buf, 5, -0x93, (level == 16) ? -0x14 : -0x30);
    setPlayerSlotPointerAndFlag(8, xs, 3);
    setMenuOverlayHeaderState(1, 0, 0);
    // A call in each arm (cross-jumping merges the two jals). A ternary inside the argument becomes a
    // conditional set in jump.c, and CSE then keeps (u8)level and 16 in saved registers across the calls.
    setPlayerSlotAnimationFlag(8, (level == 16) ? getGameOrFrontText(0xC5) : getGameOrFrontText(0xC4), 6, -0x8A, -0xF);
    setPlayerSlotAnimationFlag(8, (level == 16) ? getGameOrFrontText(0xC5) : getGameOrFrontText(0xC4), 7, -0x89, -0xD);
    if (level == 16) {
        u16 medalIds[4] = { 0x63, 0x63, 0x62, 0x61 };

        if (gMissionState.medalPerLevel[level] != 3) {
            sprintf(buf, "\n\n\t\t\t%s", getGameOrFrontText(medalIds[(u8)next]));
            sprintf(buf2, "\n\n\t%s", getGameOrFrontText(medalIds[gMissionState.medalPerLevel[level]]));
        } else {
            fmt = getGameOrFrontText(medalIds[3]);
            sprintf(buf, "\n\n\t%s\t\t%s", fmt, getGameOrFrontText(medalIds[3]));
            buf2[0] = 0;
        }
    } else {
        len2 = 0;
        len = 0;
        buf2[0] = 0;
        buf[0] = 0;
        for (i = 0; i < 5; i++) {
            if ((metMask >> i) & 1) {
                p = buf + (u16)len;
            } else {
                p = buf2 + (u16)len2;
            }
            switch (i) {
            case 0:
                sprintf(p, getGameOrFrontText(0xC6), stats->completion_time / 60, stats->completion_time % 60);
                sprintf(buf + strlen(buf), getGameOrFrontText(0xCB), info->completion_time / 60, info->completion_time % 60);
                break;
            case 1:
                sprintf(p, getGameOrFrontText(0xC7), stats->enemies_destroyed);
                sprintf(buf + strlen(buf), getGameOrFrontText(0xCC), info->enemies_destroyed);
                break;
            case 2:
                sprintf(p, getGameOrFrontText(0xC8), acc);
                sprintf(buf + strlen(buf), getGameOrFrontText(0xCD), info->accuracy);
                break;
            case 3:
                sprintf(p, getGameOrFrontText(0xC9), stats->friendlies_saved);
                sprintf(buf + strlen(buf), getGameOrFrontText(0xCE), info->friendlies_saved);
                break;
            case 4:
                sprintf(p, getGameOrFrontText(0xCA), stats->bonus_collected);
                sprintf(buf + strlen(buf), getGameOrFrontText(0xCF), info->bonus_collected);
                break;
            }
            sprintf(buf2 + strlen(buf2), "\n");
            len = strlen(buf);
            len2 = strlen(buf2);
        }
    }
    setPlayerSlotAnimationFlag(8, buf, 8, -0x8A, -0xF);
    setPlayerSlotAnimationFlag(8, buf, 9, -0x89, -0xD);
    setPlayerSlotAnimationFlag(8, buf2, 0xA, -0x8A, -0xF);
    setPlayerSlotAnimationFlag(8, buf2, 0xB, -0x89, -0xD);
    clearPlayerSlotPointerAndFlag(8);
    setMenuOverlayHeaderState(2, 0x200, 0);
    if (newBest == 1) {
        sprintf(buf2, getGameOrFrontText(0xD4), getGameOrFrontText(gMissionState.medalPerLevel[level] + 0x57));
    } else {
        sprintf(buf2, getGameOrFrontText(0xD5));
    }
    sprintf(buf, (rank != oldRank) ? getGameOrFrontText(0xD6) : getGameOrFrontText(0xD7), buf2);
    setPlayerSlotAnimationFlag(8, buf, 0xC, -0x100, 0x50);
    setPlayerSlotAnimationFlag(8, buf, 0xD, -0xFF, 0x52);
    setPlayerSlotAnimationFlag(5, getGameOrFrontText(rank + 0x92), 2, -0x100, newBest ? 0x96 : 0x84);
    setPlayerSlotAnimationFlag(5, getGameOrFrontText(rank + 0x92), 3, -0xFF, newBest ? 0x98 : 0x86);
    for (i = 2; i < 16; i++) {
        samplePlayerAnimChannel(8, i, 1.0f);
        setPlayerSlotEntryRGB(8, i, &mainMenuBlackColor);
        if (i & 1) {
            relocateLookupEntryToNewKey(D_menu_overlay_800CF078, getPlayerSlotFieldAt34(8, i), 0x19);
        }
    }
    setPlayerSlotEntryRGB(8, 2, &mainMenuGreyColor);
    samplePlayerAnimChannel(8, 2, 1.1f);
    samplePlayerAnimChannel(8, 3, 1.1f);
    setPlayerSlotEntryRGB(8, 4, &mainMenuBrightYellowColor);
    setPlayerSlotEntryRGB(8, 6, &mainMenuBrightYellowColor);
    setPlayerSlotEntryRGB(8, 8, &mainMenuGreenColor);
    setPlayerSlotEntryRGB(8, 0xA, &mainMenuRedColor);
    setPlayerSlotEntryRGB(8, 0xC, &mainMenuGreyColor);
    setPlayerSlotEntryRGB(8, 0xE, &mainMenuBrightYellowColor);
    for (i = 0; i < 4; i++) {
        if (i & 1) {
            setPlayerSlotEntryRGB(5, i, &mainMenuBlackColor);
            relocateLookupEntryToNewKey(D_menu_overlay_800CF078, getPlayerSlotFieldAt34(5, i), 0x19);
        } else {
            setPlayerSlotEntryRGB(5, i, &mainMenuGreyColor);
        }
        samplePlayerAnimChannel(5, i, (i < 2) ? 0.8f : 0.75f);
    }
    D_menu_overlay_800CFA6E = 0;
    D_menu_overlay_800CFA70 = 0;
    D_menu_overlay_800CFB00 = 5.0f;
    return gMissionState.medalPerLevel[level];
}

extern s32 D_menu_overlay_800CF070;
extern f32 D_menu_overlay_800CF074;
extern struct some_texture_context *D_menu_overlay_800CF108;
extern struct UnkMenuRenderCtx D_menu_overlay_800CF090;
extern u8 D_menu_overlay_800CFE3C;
struct UnkMenuContent;
struct UnkMenuTextElement;
struct UnkMenuTextElement *createMenuTextElement(void);
void runMenuContentStateMachine(struct UnkMenuContent *arg0, f32 arg1, f32 arg2);
void cueMenuScreenAudioC(void);
void initMenuScreenRenderContext(void);

void runMenuShipSelectScreen(void) {
    struct UnkMenuContent *text;
    f32 dt;
    f32 elapsed;
    f32 alpha;
    f32 scale;
    u32 state;
    u8 musicStarted;
    u8 done;

    initMenuScreenRenderContext();
    musicStarted = 0;
    D_menu_overlay_800CF108 = buildScaledFormatTextElement("credits", 2, 0x40, 0x1E, 0, D_main_bss_80138920);
    cueMenuScreenAudioC();
    alpha = 1.0f;
    insertLookupEntry(D_menu_overlay_800CF078, (struct ui_element_mk2 *)getStructField0xC(D_menu_overlay_800CF108), 0xA);
    scale = 1.0f;
    setLookupEntryField5ByKey(D_menu_overlay_800CF078, (struct ui_element_mk2 *)getStructField0xC(D_menu_overlay_800CF108), 1);
    setChildPosFromI16Pair(D_menu_overlay_800CF108, -0x140, -0x96);
    D_menu_overlay_800CFE30 = getStructField0xC(loadNamedTextureDescriptor(strMenuMedalSh, 0x40, 0x40, 1));
    D_menu_overlay_800CFE30->flags |= 0x02400003;
    D_menu_overlay_800CFE30->rgba.r = 0;
    D_menu_overlay_800CFE30->rgba.g = 0;
    D_menu_overlay_800CFE30->rgba.b = 0;
    D_menu_overlay_800CFE30->rgba.a = 0xFF;
    insertLookupEntry(D_menu_overlay_800CF07C, (struct ui_element_mk2 *)D_menu_overlay_800CFE30, 0xF);
    text = (struct UnkMenuContent *)createMenuTextElement();
    D_menu_overlay_800CF074 = 0.0f;
    elapsed = D_menu_overlay_800CF074;
    D_menu_overlay_800CFE3C = 0;
    done = 0;
    state = 0;
    for (;;) {
        dt = advanceWrappingPhaseAccumulator();
        pollControllerInputs();
        setNewAndPreviousButtonsPressed();
        D_menu_overlay_800CF074 += dt * 30.0f;
        elapsed += dt;
        rand();
        if (elapsed > 0.5f && !musicStarted) {
            D_menu_overlay_800CF070 = playSongById(0x20, 0x5E, (struct SNG_file_header *)findAudioChannelById(0x5E), 0);
            musicStarted = 1;
        }
        D_menu_overlay_800CF090.unk00 = 0;
        switch (state) {
        case 0:
            scale -= dt * 1.5f;
            if (scale < 0.0f) {
                scale = 0.0f;
            }
            runMenuContentStateMachine(text, alpha, dt);
            if (D_menu_overlay_800CFE3C != 0) {
                state = 1;
            }
            break;
        case 1:
            alpha -= dt;
            if (alpha < 0.0f) {
                alpha = 0.0f;
            }
            runMenuContentStateMachine(text, 1.0f, dt);
            if (alpha == 0.0f && !isPlayerShipActive()) {
                updateTextOverlayLookupEntry(D_menu_overlay_800CF07C, (struct TextOverlayDims *)&D_menu_overlay_800CF090, 16.0f);
                state = 2;
                queueAudioVoiceCmd(0, 400, D_menu_overlay_800CF070, 1);
            }
            break;
        case 2:
            if (accumulateShipThrottleCharge(D_menu_overlay_800CF07C, &D_menu_overlay_800CF090, dt)) {
                done = 1;
            }
            break;
        }
        if (scale > 0.05f) {
            D_menu_overlay_800CFE30->width_scale = quadraticEaseInOut(scale) * 3.2f;
            D_menu_overlay_800CFE30->height_scale = quadraticEaseInOut(scale) * 3.2f;
            D_menu_overlay_800CFE30->xpos = D_menu_overlay_800CFE30->width_scale * -128.0f;
            D_menu_overlay_800CFE30->ypos = D_menu_overlay_800CFE30->height_scale * -128.0f;
        }
        setLookupEntryField5ByKey(D_menu_overlay_800CF07C, (struct ui_element_mk2 *)D_menu_overlay_800CFE30, scale > 0.05f);
        if (done == 1) {
            break;
        }
        waitForPrevFrameDone();
        frameStartReset();
        D_menu_overlay_800CF090.unk08 = (s32)rebuildActiveDisplayObjectList(D_menu_overlay_800CF078);
        setupCameraMatrices(&D_menu_overlay_800CF090);
        initRenderStateArrays();
        D_menu_overlay_800CF090.unk08 = (s32)rebuildActiveDisplayObjectList(D_menu_overlay_800CF07C);
        setupCameraMatrices(&D_menu_overlay_800CF090);
        drawFrameProfilerBars();
        submitGfxFrame();
    }
    bufferArbiterProducerScanWait();
    destroyPlayerShipRecord(D_menu_overlay_800CF07C, &D_menu_overlay_800CF090);
    shutdownFormatMessageWorker();
    tickMusyXIfActive();
    while (!anyAudioSlotActive()) {
    }
    runMusyXTaskLocked();
}

void initMenuScreenRenderContext(void) {
    struct UnkMenuRenderCtx *ctx = &D_menu_overlay_800CF090;

    ctx->unk04 = 0;
    ctx->unk08 = 0;
    ctx->unk0C = 0;
    ctx->unk10 = 640;
    ctx->unk14 = 300;
    ctx->unk18 = 320;
    ctx->unk1C = 150;
    ctx->unk20 = 45.0f;
    ctx->unk24 = 0.1171875f;
    ctx->unk28 = 93.75f;
    setRenderStateFlagByteOne(0);
    selectRenderPresetByIndex(0);
    selectSecondaryPresetByIndex(0);
    clearVec4QuadStruct(ctx->unk2C);
    D_menu_overlay_800CF078 = allocateSlotTable(0x40);
    D_menu_overlay_800CF07C = allocateSlotTable(8);
    D_main_bss_8013889C = 0;
    initFormatMessageWorker(5);
}

struct UnkMenuContent {
    u8 *unk0;
    u8 *unk4;
    f32 unk8;
    f32 unkC;
    s32 unk10;
    u8 unk14;
    u8 unk15;
    u8 pad16[2];
    char *unk18;
    char *unk1C;
    char *unk20[14];
    f32 unk58;
    f32 unk5C;
    u8 unk60;
    u8 pad61[3];
};

struct UnkMenuScreenState;
void allocMenuScreenState(struct UnkMenuScreenState *);
void freeMenuScreenState(struct UnkMenuScreenState *);
s32 tickMenuSelectionEnterState(struct UnkMenuContent *);
u8 tickMenuSelectionActiveState(struct UnkMenuContent *, f32);

void runMenuContentStateMachine(struct UnkMenuContent *arg0, f32 arg1, f32 arg2) {
    f32 temp;
    s32 enter;
    u16 key; // u16 (not u32/u8) gives the target's convert-into-a2-then-move sequence
    f32 fk;
    u8 i;
    u8 *p;

    switch (arg0->unk14) {
    case 0:
        enter = tickMenuSelectionEnterState(arg0);
        arg0->unk10 = enter;
        if (enter != 0) {
            for (i = 0; i < 0x10; i++) {
                if (!(arg0->unk10 & (1 << i))) {
                    setLookupEntryField5ByKey(D_menu_overlay_800CF078, getPlayerSlotFieldAt34(9, i), 0);
                }
            }
            arg0->unkC = 0.0f;
            arg0->unk14 = 1;
        } else if (arg0->unk15 == 1) {
            allocMenuScreenState((struct UnkMenuScreenState *)arg0);
            arg0->unkC = 0.0f;
            arg0->unk14 = 4;
            break;
        }
    case 1:
        temp = arg0->unkC + (arg2 * 3.0f);
        arg0->unkC = temp;
        if (temp > 1.0f) {
            arg0->unkC = 1.0f;
            arg0->unk14 = 2;
            arg0->unk8 = 6.0f;
        }
        break;
    case 2:
        arg0->unk8 -= arg2;
        if (arg0->unk8 < 0.0f) {
            if (arg0->unk60 != 0) {
                D_menu_overlay_800CFE3C = 1;
            } else {
                arg0->unk14 = 3;
            }
        }
        break;
    case 3:
        temp = arg0->unkC - (arg2 * 3.0f);
        arg0->unkC = temp;
        if (temp < 0.0f) {
            arg0->unkC = 0.0f;
            arg0->unk14 = 0;
        }
        break;
    case 4:
        temp = arg0->unkC + (arg2 / 3.0f);
        arg0->unkC = temp;
        if (temp > 1.0f) {
            arg0->unkC = 1.0f;
        }
        if (tickMenuSelectionActiveState(arg0, arg2) & 0xFF) {
            while (*arg0->unk0++ != 0x7E) {
            }
            arg0->unkC = 0.0f;
            arg0->unk14 = 0;
        }
        break;
    }
    fk = arg0->unkC * arg1 * 254.0f;
    key = (u32)fk;
    for (i = 0; i < 0x10; i++) {
        if (arg0->unk10 & (1 << i)) {
            activateAnimationKeyframe(9, i, key);
        }
    }
}

s32 tickMenuSelectionEnterState(struct UnkMenuContent *arg0) {
    char buf[128];
    s32 style = 0;
    f32 scales[16] = {0.75f, 0.5f, 0.4f};
    s32 line;
    s32 len;
    s16 cols;
    s16 col;
    s32 prev;
    u8 done;
    u8 c;
    u32 n;
    s32 k;
    s32 mask;
    s32 p;
    u32 i;
    f32 y;
    f32 savedY;
    f32 x;
    f32 r;
    f32 minY;
    f32 maxY;
    f32 b;
    struct ui_element_mk2 *e;

    savedY = 0.0f;
    done = 0;
    line = -1;
    len = -1;
    cols = -1;
    col = 0;
    setMenuOverlayHeaderState(2, 0x280, 0);
    y = savedY;
    while (!done) {
        c = *arg0->unk0++;
        if (c == 0) {
            arg0->unk0 = arg0->unk4;
            arg0->unk8 = 5.0f;
            break;
        }
        if (c == '#') {
            c = *arg0->unk0++;
            switch (c) {
            case 's':
                prev = style;
                // The separator is read into c (then dead): a post-increment keeps the cursor register
                // incremented in place, where a plain arg0->unk0++ lets combine fold both steps into +2.
                c = *arg0->unk0++;
                style = *arg0->unk0++ - '0';
            flush:
                if (line != -1) {
                    x = -320.0f;
                    if (cols == 2) {
                        if (col == 1) {
                            x = -448.0f;
                        }
                        if (col == 2) {
                            x += 128.0f;
                        }
                    }
                    if (cols == 3) {
                        if (col == 1) {
                            x -= 213.0f;
                        }
                        if (col == 3) {
                            x += 213.0f;
                        }
                    }
                    setPlayerSlotAnimationFlag(9, buf, line, x, y);
                    r = samplePlayerAnimChannel(9, line, scales[prev]);
                    e = getPlayerSlotFieldAt34(9, line);
                    e->ypos -= r;
                    y = e->ypos + (f32)(e->xy_offset_pointer[e->texture_count - 1].y + getPlayerSlotEntryBaseShort(9)) * e->height_scale;
                    y += 5.0f;
                }
                line++;
                len = 0;
                break;
            case 'p':
                c = *arg0->unk0++;
                k = *arg0->unk0++ - '0';
                y += (f32)(k * getPlayerSlotEntryBaseShort(9)) * 0.5f;
                break;
            case 'g':
                savedY = y;
                c = *arg0->unk0++;
                cols = *arg0->unk0++ - '0';
                break;
            case 'e':
                y = savedY;
                c = *arg0->unk0++;
                col = *arg0->unk0++ - '0';
                break;
            case 'l':
                setMenuOverlayHeaderState(1, 0x280, 0);
                col = 0;
                break;
            case 'r':
                setMenuOverlayHeaderState(0x10, 0x280, 0);
                col = 0;
                break;
            case 'q':
                arg0->unk60 = 1;
                break;
            case 'c':
                setMenuOverlayHeaderState(2, 0x280, 0);
                col = 0;
                break;
            case 'm':
                c = *arg0->unk0++;
                arg0->unk15 = *arg0->unk0++ - '0';
                if (arg0->unk15 == 1) {
                    return 0;
                }
                break;
            case '#':
                arg0->unk0++;
                n = 0;
                for (;;) {
                    u8 d; // a block-scoped local stops jump.c from moving the exit test to the bottom

                    c = *arg0->unk0++;
                    d = c - '0';
                    if (d >= 10) {
                        break;
                    }
                    n = n * 10 + d;
                }
                arg0->unk0--;
                arg0->unk8 = n;
                done = 1;
                prev = style;
                goto flush;
            }
        } else {
            buf[len++] = c;
            buf[len] = 0;
        }
    }
    if (line != 0) { // nested: `line == 0 || line == -1` is folded into one range test
        if (line != -1) {
            mask = (1 << line) - 1;
        } else {
            mask = 0;
        }
    } else {
        mask = 0;
    }
    minY = 2000.0f;
    maxY = 0.0f;
    for (i = 0; i < 16; i++) {
        if (mask & (1 << i)) {
            e = getPlayerSlotFieldAt34(9, i);
            b = e->ypos;
            minY = (minY < b) ? minY : b;
            b = (f32)(e->xy_offset_pointer[e->texture_count - 1].y + getPlayerSlotEntryBaseShort(9)) * e->height_scale + e->ypos;
            maxY = (b < maxY) ? maxY : b;
        }
    }
    for (i = 0; i < 16; i++) {
        if (mask & (1 << i)) {
            e = getPlayerSlotFieldAt34(9, i);
            e->ypos -= (maxY - minY) * 0.5f;
        }
    }
    return mask;
}

u8 tickMenuSelectionActiveState(struct UnkMenuContent *arg0, f32 arg1) {
    char *lines[16];
    u16 lens[16];
    f32 ypos[16];
    u8 i;
    u8 line;
    u8 count;
    u8 nshown;
    u8 visible;
    u8 done;
    u8 started;
    u8 c;
    u8 *p;
    f32 y;
    f32 firstY;
    struct ui_element_mk2 *e;

    firstY = 0.0f;
    lines[0] = arg0->unk18;
    lines[1] = arg0->unk1C;
    for (i = 2; i < 16; i++) {
        lines[i] = arg0->unk20[i - 2];
    }
    for (i = 0; i < 16; i++) {
        setLookupEntryField5ByKey(D_menu_overlay_800CF078, getPlayerSlotFieldAt34(9, i), 0);
        lines[i][0] = 0;
        lens[i] = 0;
    }
    line = 0;
    nshown = 2;
    count = 2;
    visible = 0;
    started = 0;
    done = 0;
    p = arg0->unk0;
    y = -arg0->unk58 - 170.0f;
    while (!done) {
        c = *p++;
        if (c == 0) {
            break;
        }
        if (c == '~') {
            arg0->unk15 = 0;
            freeMenuScreenState((struct UnkMenuScreenState *)arg0);
            return 1;
        }
        if (c == '\t') {
            line = 1;
        } else if (c == '#') {
            line = count;
            if (visible == 1) {
                count = count + 1;
                nshown = count;
            }
            ypos[line] = y;
        } else if (c == '\n') {
            if (visible == 1) {
                for (i = 0; i < 2; i++) {
                    lines[i][lens[i]++] = '\n';
                    lines[i][lens[i]] = 0;
                }
            }
            line = 0;
            y += getPlayerSlotSpanShort(9) * 0.5f;
            if (y >= -170.0f && y <= 170.0f) {
                if (!started) {
                    firstY = y;
                    started = 1;
                }
                visible = 1;
            } else {
                visible = 0;
                if (y > 170.0f) {
                    done = 1;
                }
            }
        } else if (visible == 1) {
            lines[line][lens[line]++] = c;
            lines[line][lens[line]] = 0;
        }
    }
    setMenuOverlayHeaderState(0x10, 0, 0);
    setPlayerSlotAnimationFlag(9, arg0->unk18, 0, -7, (s16)firstY);
    e = getPlayerSlotFieldAt34(9, 0);
    e->height_scale = 0.5f;
    e->width_scale = 0.5f;
    setMenuOverlayHeaderState(1, 0, 0);
    setPlayerSlotAnimationFlag(9, arg0->unk1C, 1, 7, (s16)firstY);
    e = getPlayerSlotFieldAt34(9, 1);
    e->height_scale = 0.5f;
    e->width_scale = 0.5f;
    setMenuOverlayHeaderState(2, 0x280, 0);
    for (i = 2; i < count; i++) {
        setPlayerSlotAnimationFlag(9, arg0->unk20[i - 2], i, -0x140, (s16)ypos[i]);
        samplePlayerAnimChannel(9, i, 0.6f);
    }
    arg0->unk10 = (1 << nshown) - 1;
    arg0->unk58 += arg1 * arg0->unk5C * 1.007813f;
    return 0;
}

struct EnvMapGroupList {
    u8 pad00[0x8];
    u8 *groups; /* 0x08 */
    s32 count;  /* 0x0C */
};

struct EnvMapMesh {
    u8 pad00[0x20];
    struct EnvMapGroupList *list; /* 0x20 */
    s16 *verts;                   /* 0x24 */
    s16 *normals;                 /* 0x28 */
};

extern u16 D_menu_overlay_800CFA80[64];
extern Vec3f D_menu_overlay_800CFB10[64];

void transformSceneMeshVertices(struct EnvMapMesh *arg0, Mat4x3 mtx, Vec3f eye, f32 scale) {
    s32 i;
    Vec3f tmp;
    Vec3f dir;
    s32 n;
    s32 k;
    u8 *grp;
    u16 *norms;
    u16 *verts;
    u16 *uvs;
    u32 info;
    u16 *cache;
    f32 *nrm;
    s16 *v;
    f32 d;
    s16 x;

    for (i = 0; i < 64; i++) {
        D_menu_overlay_800CFA80[i] = 0xFFFF;
    }
    n = arg0->list->count;
    grp = arg0->list->groups;
    for (; n > 0; n--) {
        info = ((u32 *)grp)[1];
        norms = (u16 *)(grp + ((info & 0xFC0) >> 4));
        verts = (u16 *)(grp + ((info >> 16) & 0xFC));
        uvs = (u16 *)(grp + (info & 0x3F) * 4);
        if (((u32 *)grp)[0] & 4) {
            k = 2;
            if (((u32 *)grp)[0] & 8) {
                k = 3;
            }
            for (; k >= 0; k--) {
                i = *norms++;
                nrm = D_menu_overlay_800CFB10[i & 0x3F];
                if (D_menu_overlay_800CFA80[i & 0x3F] != i) {
                    D_menu_overlay_800CFA80[i & 0x3F] = i;
                    v = &arg0->normals[i * 4];
                    tmp[0] = v[0];
                    tmp[1] = v[1];
                    tmp[2] = v[2];
                    rotateVec3ByMat3x3(mtx, tmp, nrm);
                    normalize_vector(nrm);
                }
                v = &arg0->verts[*verts * 4];
                tmp[0] = v[0] * 0.00390625f;
                tmp[1] = v[1] * 0.00390625f;
                tmp[2] = v[2] * 0.00390625f;
                transformVec3ByMat34(mtx, tmp, dir);
                dir[0] -= eye[0];
                dir[1] -= eye[1];
                dir[2] -= eye[2];
                normalize_vector(dir);
                d = 2.0f * (nrm[0] * dir[0] + nrm[1] * dir[1] + nrm[2] * dir[2]);
                dir[0] -= d * nrm[0];
                dir[1] -= d * nrm[1];
                dir[2] -= d * nrm[2];
                verts++;
                uvs[0] = scale * (1.0f - dir[0]) * 4096.0f;
                uvs[1] = scale * (1.0f - dir[2]) * 4096.0f;
                uvs += 2;
            }
        }
        grp += (((u32 *)grp)[1] >> 22) & 0xFC;
    }
}

void initMenuScreenCameraViewport(void);
void updateMenuItemAnimationState(void);

void runMenuModelViewerScreen(void) {
    struct UnkVwingTrailObj *obj;
    struct UnkVwingTrailNode *node;
    struct UnkVwingTrailNode *head;
    f32 dt;
    f32 fade;
    f32 wobble;
    f32 hold;
    f32 limit;
    f32 s;
    u8 state;
    u8 done;
    u8 i;

    initMenuScreenCameraViewport();
    done = 0;
    state = 0;
    updateMenuItemAnimationState();
    initNpcBookkeepingTables();
    load_hmt_and_hob("frontend/mempak/mempak", NULL, 0, 0);
    obj = walkMeshdef0List("mempak");
    applyFlagsToMeshTreeOrList((void *)obj, NULL, 0x30800000, 0);
    requestViFeatureChange(0x11);
    fade = 0.0f;
    wobble = 1.0f;
    hold = 0.0f;
    limit = 2.0f;
    D_menu_overlay_800CF074 = 0.0f;
    if (gGameSettings.unk23) {
        limit = 3.0f;
    }
    for (;;) {
        dt = advanceWrappingPhaseAccumulator();
        pollControllerInputs();
        setNewAndPreviousButtonsPressed();
        D_menu_overlay_800CF074 += dt;
        D_menu_overlay_800CF090.unk00 = 0;
        switch (state) {
        case 0:
            fade += dt * 2.0f;
            if (fade > 1.0f) {
                fade = 1.0f;
            }
            for (i = 0; i < 10; i++) {
                activateAnimationKeyframe(9, i, (u32)(fade * 254.0f));
            }
            if (fade == 1.0f) {
                state = 1;
            }
            break;
        case 1:
            hold += dt;
            if (hold > limit) {
                hold = limit;
                state = 2;
            }
            break;
        case 2:
            fade -= dt * 2.0f;
            if (fade < 0.0f) {
                fade = 0.0f;
            }
            s = fade; // copy through s (with the in-place product in case 0) keeps loop.c from hoisting obj+0x28 and the constant 1
            s = s * 254.0f;
            for (i = 0; i < 10; i++) {
                activateAnimationKeyframe(9, i, (u32)s);
            }
            if (fade == 0.0f) {
                done = 1;
            }
            break;
        }
        tickMenuOptionEntry(1);
        if (state != 0) {
            if (!gGameSettings.unk23) {
                setLookupEntryField5ByKey(D_menu_overlay_800CF078, getPlayerSlotFieldAt34(9, 9), 0);
            } else {
                s = sinf(D_menu_overlay_800CF074 * 10.0f) * wobble * 0.3f + 1.0f;
                if (D_menu_overlay_800CF074 > 1.0f) {
                    wobble -= dt * 2.0f;
                    if (wobble < 0.0f) {
                        wobble = 0.0f;
                    }
                }
                if (D_menu_overlay_800CF074 >= 0.5f && D_menu_overlay_800CF074 <= 1.0f) {
                    s *= quadraticEaseInOut((D_menu_overlay_800CF074 - 0.5f) * 2.0f) * 0.95f + 0.05f;
                }
                if (state == 2) {
                    s *= fade;
                }
                s *= 0.018f;
                if (s > 0.005f) {
                    initVec4TripletFromArgs(VWING_MAT_OF(obj), s, s, s);
                    composeRotationMatrixSlot0(VWING_MAT_OF(obj), -5.0f);
                    composeRotationMatrixSlot1(VWING_MAT_OF(obj), sinf(D_menu_overlay_800CF074 * 1.2f) * 45.0f + 180.0f);
                    addVec3At0x24(VWING_MAT_OF(obj), 0.0f, 0.5f, 2.41421f);
                    node = &obj->link;
                    do { // block boundary: computes node before the head load
                        head = (struct UnkVwingTrailNode *)D_menu_overlay_800CF090.unk00;
                        obj->link.next = head;
                        if (head != NULL) {
                            head->prev = node;
                        }
                        obj->link.prev = NULL;
                        D_menu_overlay_800CF090.unk00 = (s32)node;
                    } while (0);
                }
            }
        }
        if (done == 1) {
            break;
        }
        waitForPrevFrameDone();
        frameStartReset();
        D_menu_overlay_800CF090.unk08 = (s32)rebuildActiveDisplayObjectList(D_menu_overlay_800CF078);
        D_menu_overlay_800CF090.unk0C = 0;
        setupCameraMatrices(&D_menu_overlay_800CF090);
        drawFrameProfilerBars();
        submitGfxFrame();
    }
    bufferArbiterProducerScanWait();
    tickMusyXIfActive();
    while (!anyAudioSlotActive()) {
    }
}

void initMenuScreenCameraViewport(void) {
    D_menu_overlay_800CF090.unk10 = 0x280;
    D_menu_overlay_800CF090.unk14 = 0x1E0;
    D_menu_overlay_800CF090.unk18 = 0x140;
    D_menu_overlay_800CF090.unk04 = 0;
    D_menu_overlay_800CF090.unk08 = 0;
    D_menu_overlay_800CF090.unk0C = 0;
    D_menu_overlay_800CF090.unk1C = 0xF0;
    D_menu_overlay_800CF090.unk20 = 45.0f;
    D_menu_overlay_800CF090.unk24 = 0.1171875f;
    D_menu_overlay_800CF090.unk28 = 93.75f;
    setRenderStateFlagByteOne(1);
    setRenderStateFlagByteThree(1);
    setRenderStateFlagByteTwo(1);
    setFrameLevelStateBytes(0, 0, 0);
    selectRenderPresetByIndex(0);
    selectSecondaryPresetByIndex(0);
    clearVec4QuadStruct(D_menu_overlay_800CF090.unk2C);
    D_menu_overlay_800CF074 = 0;
    D_main_bss_8013889C = 0;
    D_menu_overlay_800CF078 = allocateSlotTable(0x10);
    loadCharTextureSet((u32)D_menu_overlay_800CF078, 9, 0xB, 0x80);
    resetPlayerSlotAllChannels(9, 0x14);
}

extern char *D_menu_overlay_800CCDC8[2][10];

void updateMenuItemAnimationState(void) {
    f32 sp18[10] = {0.84f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.475f, 0.375f, 0.5f};
    s16 sp40[10] = {-32, 25, 42, 59, 89, 106, 123, 155, 151, 292};
    s32 x;
    u8 pal;
    u8 i;
    s32 a3;

    x = 0x14;
    if (gGameSettings.unk23 != 0) {
        x = 0x64;
    }
    i = 0;
    pal = (u8)isViModeTypePal() > 0;
    setMenuOverlayHeaderState(2, 0x280, 0);
    do {
        a3 = 0;
        if (i == 8) {
            a3 = 0x25;
        }
        setPlayerSlotAnimationFlag(9, D_menu_overlay_800CCDC8[pal][i], i, a3 - 0x140, (s16)(sp40[i] - (s16)(x + 0x14)));
        setPlayerSlotEntryRGB(9, i, &mainMenuGreyColor);
        samplePlayerAnimChannel(9, i, sp18[i]);
        i++;
    } while (i < 10);
}

struct MenuListNode {
    struct MenuListNode *next; /* 0x00 */
    struct MenuListNode *prev; /* 0x04 */
    s32 unk08;                 /* 0x08 */
    s32 unk0C;                 /* 0x0C */
    struct meshdef1 *unk10;    /* 0x10 */
    s32 unk14;                 /* 0x14 */
    s32 unk18;                 /* 0x18 */
    Mat4x3 unk1C;              /* 0x1C */
};

struct UnkSongLoadRequest {
    u8 pad00[0x14];
    s32 unk14;
    s32 unk18;
    OSId unk1C;
};

struct ConcertHallSongBank {
    u16 song;
    u16 bank;
};

extern struct MenuListNode D_menu_overlay_800CFEF0;
extern struct ConcertHallSongBank D_menu_overlay_800CD00C[];
extern u8 gConcertHallPlayingIndex;
struct UnkMenuBackdropState;
struct UnkVwingTrailNode;
struct UnkMenuBackdropState *initMenuBackdropAndPickRandom(void);
void setupCraftPreviewModel(struct UnkVwingTrailNode **, struct UnkMenuBackdropState *, f32, f32);
void initInteractiveSceneContext(void);
void cueMenuScreenAudioB(void);

// The same body as animateCraftSelectFlags (defined further down), inlined into menuSubtype02Handler.
static inline void relayoutMenuRows(struct UnkMenuView *arg0, u32 mask, u8 mode) {
    u32 i;
    struct ui_element_mk2 *v;

    for (i = 0; i < arg0->count; i++) {
        if (mask & (1 << i)) {
            setPlayerSlotAnimationFlag(5, arg0->text[i], (u16)i, (s16)((u16)arg0->pos[i].x - 0x100), (s16)((u16)arg0->pos[i].y + (arg0->baseY + (i * 0x24 - arg0->count * 18))));
            samplePlayerAnimChannel(5, (u16)i, arg0->scale[i]);
            if (mode == 1) {
                activateAnimationKeyframe(5, (u16)i, 0);
            }
            v = getPlayerSlotFieldAt34(5, (u16)i);
            arg0->animX[i] = v->xpos;
            arg0->animY[i] = v->ypos;
        }
    }
}

void menuSubtype02Handler(u8 port) {
    struct rgba color;
    u8 done;
    u8 musicStarted;
    u8 fadedIn;
    s32 selected;
    s32 next;
    s32 bank;
    f32 wait;
    f32 prevFade;
    struct UnkMenuBackdropState *backdrop;
    struct UnkMenuView *view;
    struct UnkSongLoadRequest *req;
    struct ui_element *e;
    char *title;
    f32 dt;
    f32 fade;
    f32 menuFade;
    f32 titleFade;
    u32 state;
    u32 musicState;
    s32 song;
    u8 old;
    u32 j;
    s32 p;
    s16 r;
    s16 g;
    s16 b;

    gConcertHallPlayingIndex = 0;
    gConcertHallDisplayIndex = 0;
    bank = 0;
    initInteractiveSceneContext();
    song = 0;
    cueMenuScreenAudioB();
    prevFade = 0.0f;
    if (D_main_bss_80130B58 & 0x20) {
        title = "team";
    } else {
        title = "music";
    }
    fade = 1.0f;
    D_menu_overlay_800CF108 = buildScaledFormatTextElement(title, 2, 0x40, 0x1E, 0, D_main_bss_80138920);
    insertLookupEntry(D_menu_overlay_800CF07C, (struct ui_element_mk2 *)getStructField0xC(D_menu_overlay_800CF108), 0xA);
    wait = fade;
    menuFade = 0.0f;
    titleFade = menuFade;
    setLookupEntryField5ByKey(D_menu_overlay_800CF07C, (struct ui_element_mk2 *)getStructField0xC(D_menu_overlay_800CF108), 1);
    setChildPosFromI16Pair(D_menu_overlay_800CF108, -0x100, -0x96);
    D_menu_overlay_800CFE30 = getStructField0xC(loadNamedTextureDescriptor(strMenuMedalSh, 0x40, 0x40, 1));
    D_menu_overlay_800CFE30->flags |= 0x02400003;
    D_menu_overlay_800CFE30->rgba.r = 0;
    D_menu_overlay_800CFE30->rgba.g = 0;
    D_menu_overlay_800CFE30->rgba.b = 0;
    D_menu_overlay_800CFE30->rgba.a = 0xFF;
    insertLookupEntry(D_menu_overlay_800CF078, (struct ui_element_mk2 *)D_menu_overlay_800CFE30, 0xF);
    view = setupMenuData(0xA, port, 0);
    backdrop = initMenuBackdropAndPickRandom();
    D_menu_overlay_800CF070 = playSongById(0x1D, 0x3B, (struct SNG_file_header *)findAudioChannelById(0x3B), 0);
    initSongAssetLoadWorker(5);
    D_menu_overlay_800CF074 = 0.0f;
    selected = -1;
    state = musicState = 0;
    musicStarted = 0;
    done = 0;
    next = 0;
    fadedIn = 0;
    for (;;) {
        dt = advanceWrappingPhaseAccumulator();
        pollControllerInputs();
        setNewAndPreviousButtonsPressed();
        D_menu_overlay_800CF074 += dt;
        if (!fadedIn) {
            titleFade += dt * 3.0f;
            if (titleFade > 1.0f) {
                titleFade = 1.0f;
            }
            e = getStructField0xC(D_menu_overlay_800CF108);
            e->flags |= 2;
            e->rgba.r = titleFade * 255.0f;
            e->rgba.g = titleFade * 255.0f;
            e->rgba.b = titleFade * 255.0f;
            e->rgba.a = 0xFF;
            if (titleFade == 1.0f) {
                fadedIn = 1;
            }
        }
        D_menu_overlay_800CF090.unk00 = 0;
        switch (state) {
        case 0:
            fade -= dt * 0.5f;
            if (fade < 0.0f) {
                fade = 0.0f;
                state = 1;
            }
            break;
        case 1:
            if (gGameSettings.cheatCodeFlags[0] & CHEAT_MASK_BLAMEUS) {
                if (getControllerNewButtonsPressed(port) & 0xD000) {
                    bsearchFactor5TableByU16Key(0x18, 0x6E, 0x40);
                    state = 3;
                }
                break;
            }
            prevFade = menuFade;
            menuFade += dt;
            if (!(menuFade > 1.0f)) {
                break;
            }
            menuFade = 1.0f;
            old = view->unk94;
            if (getControllerNewButtonsPressed(port) & 0x500500) {
                do {
                    view->unk94++;
                    if (view->unk94 == view->count) {
                        view->unk94 = 0;
                    }
                } while (!((view->unk98 >> view->unk94) & 1) || view->kind[view->unk94] == 0 ||
                         view->kind[view->unk94] == 0xD);
            }
            if (getControllerNewButtonsPressed(port) & 0xA00A00) {
                do {
                    view->unk94--;
                    if (view->unk94 == 0xFF) {
                        view->unk94 = view->count - 1;
                    }
                } while (!((view->unk98 >> view->unk94) & 1) || view->kind[view->unk94] == 0 ||
                         view->kind[view->unk94] == 0xD);
            }
            if (view->unk94 != old) {
                bsearchFactor5TableByU16Key(0x17, 0x3F, 0x40);
                view->unk9C = 0.0f;
                view->unkA0 = 0.5f;
            }
            p = port; // an int copy of port, held in s0 across both calls below
            if (getControllerNewButtonsPressed(p) & 0x4000) {
                if (view->unk04 == 0xA) {
                    goto exitMenu; // one copy of the exit code (a duplicate would give %hi(D_menu_overlay_800CF070) a register)
                }
                bsearchFactor5TableByU16Key(0x18, 0x6E, 0x40);
                next = view->unk05;
                state = 2;
            }
            if (getControllerNewButtonsPressed(p) & 0x9000) {
                switch (view->kind[view->unk94]) {
                case 1:
                    next = view->entry[view->unk94];
                    if ((next == 0xB && !(gGameSettings.cheatCodeFlags[0] & CHEAT_MASK_MAESTRO)) ||
                        (next == 0xC && !(gGameSettings.cheatCodeFlags[0] & CHEAT_MASK_DIRECTOR))) {
                        bsearchFactor5TableByU16Key(0x19, 0x64, 0x40);
                    } else if (next == 0xC) {
                        bsearchFactor5TableByU16Key(0x18, 0x6E, 0x40);
                        state = 3;
                        gGameSettings.unlockAndSettingsFlags[1] |= 0x400;
                    } else {
                        bsearchFactor5TableByU16Key(0x18, 0x6E, 0x40);
                        state = 2;
                    }
                    break;
                case 2:
                    bsearchFactor5TableByU16Key(0x44, 0x6E, 0x40);
                    queueAudioVoiceCmd(0, 0x6D6, D_menu_overlay_800CF070, 1);
                    state = 3;
                    beginSceneRenderFrame(8);
                    break;
                case 0x19:
                exitMenu:
                    bsearchFactor5TableByU16Key(0x18, 0x6E, 0x40);
                    queueAudioVoiceCmd(0, 0x3E8, D_menu_overlay_800CF070, 1);
                    state = 3;
                    break;
                case 0x1C:
                    bsearchFactor5TableByU16Key(0x6D, 0x37, 0x40);
                    gConcertHallDisplayIndex++;
                    if (D_menu_overlay_800CCE1C[gConcertHallDisplayIndex].name[0] == 0) {
                        gConcertHallDisplayIndex = 0;
                    }
                    goto relabel;
                case 0x1B:
                    bsearchFactor5TableByU16Key(0x6D, 0x37, 0x40);
                    do { // the extra loop level raises the weight of the index accesses: s6 goes to %hi(gConcertHallDisplayIndex)
                        if (gConcertHallDisplayIndex == 0) {
                            do {
                                gConcertHallDisplayIndex++;
                            } while (D_menu_overlay_800CCE1C[gConcertHallDisplayIndex].name[0] != 0);
                            gConcertHallDisplayIndex--;
                        } else {
                            gConcertHallDisplayIndex--;
                        }
                    } while (0);
                relabel:
                    rs_strcpy((u8 *)view->text[1], (u8 *)D_menu_overlay_800CCE1C[gConcertHallDisplayIndex].name);
                    relayoutMenuRows(view, 2, 0);
                    break;
                case 0x1D:
                    bsearchFactor5TableByU16Key(0x6D, 0x37, 0x40);
                    if (musicState == 0) {
                        selected = gConcertHallDisplayIndex;
                        gConcertHallPlayingIndex = selected;
                    }
                    break;
                }
            }
            break;
        case 2:
            menuFade -= dt;
            if (menuFade < 0.0f) {
                menuFade = 0.0f;
                setupMenuData(next, port, 0);
                state = 1;
            }
            break;
        case 3:
            fade += dt * 0.5f;
            if (fade > 1.0f) {
                fade = 1.0f;
                done = 1;
            }
            break;
        }
        switch (musicState) {
        case 0:
            if (selected != -1) {
                queueAudioVoiceCmd(0, 0x7D0, D_menu_overlay_800CF070, 1);
                musicState = 2;
            }
            if (musicStarted) {
                if (!isSongHandleActive(D_menu_overlay_800CF070)) {
                    tickSongSequenceLocked(D_menu_overlay_800CF070);
                    D_menu_overlay_800CF070 =
                        playSongById(bank, song, (struct SNG_file_header *)findAudioChannelById(song), 0);
                }
            }
            break;
        case 2:
            if (!isSongHandleActive(D_menu_overlay_800CF070)) {
                bank = -1;
                tickSongSequenceLocked(D_menu_overlay_800CF070);
                song = D_menu_overlay_800CCE1C[selected].song;
                for (j = 0; j < 0x5E; j++) {
                    if (D_menu_overlay_800CD00C[j].song == song) {
                        bank = D_menu_overlay_800CD00C[j].bank;
                        break;
                    }
                }
                freeAudioCacheEntry(-1);
                unloadLastSndFileGroup();
                req = rs_malloc(0x20, 0);
                rs_memset((u8 *)req, 0, 0x20);
                req->unk14 = bank;
                req->unk18 = song;
                req->unk1C = D_main_bss_80138920;
                sendServiceMessage(D_main_bss_80138920, D_menu_overlay_800CCE18, (struct D_80111100_type *)req, 0);
                musicState = 1; // after the send: puts the a3 = 0 argument right after a2 = req, as in the target
            }
            break;
        case 1:
            if (tryRecvServiceMessage(D_main_bss_80138920) != NULL) {
                D_menu_overlay_800CF070 =
                    playSongById(bank, song, (struct SNG_file_header *)findAudioChannelById(song), 0);
                queueAudioVoiceCmd(0x78, 0xA, D_menu_overlay_800CF070, 0);
                selected = -1;
                musicState = 0;
            }
            break;
        }
        updateMenuPerFrame(view, dt, (gGameSettings.cheatCodeFlags[0] & CHEAT_MASK_BLAMEUS) ? 0.0f : menuFade,
                           menuFade != prevFade, 1);
        if (view->unk04 == 0xB && view->unk94 != 1 && gConcertHallPlayingIndex == gConcertHallDisplayIndex) {
            f32 s;

            s = sinf(view->unkA0 * 3.1415927f + 3.1415927f);
            r = mainMenuGreyColor.r - 10.0f + s * 10.0f - 10.0f;
            s = sinf(view->unkA0 * 3.1415927f + 3.1415927f);
            g = mainMenuGreyColor.g - 10.0f + s * 10.0f - 10.0f;
            s = sinf(view->unkA0 * 3.1415927f + 3.1415927f);
            b = mainMenuGreyColor.b - 10.0f + s * 25.0f - 25.0f;
            r = CLAMP_BYTE(r);
            g = CLAMP_BYTE(g);
            b = CLAMP_BYTE(b);
            color.r = r;
            color.g = g;
            color.b = b;
            setPlayerSlotEntryRGB(5, 1, &color);
        }
        if (fade > 0.05f) {
            D_menu_overlay_800CFE30->width_scale = quadraticEaseInOut(fade) * 3.2f;
            D_menu_overlay_800CFE30->height_scale = quadraticEaseInOut(fade) * 3.2f;
            D_menu_overlay_800CFE30->xpos = D_menu_overlay_800CFE30->width_scale * -128.0f;
            D_menu_overlay_800CFE30->ypos = D_menu_overlay_800CFE30->height_scale * -128.0f;
        }
        setLookupEntryField5ByKey(D_menu_overlay_800CF078, (struct ui_element_mk2 *)D_menu_overlay_800CFE30, fade > 0.05f);
        if (!musicStarted && !isSongHandleActive(D_menu_overlay_800CF070)) {
            wait -= dt;
            if (wait < 0.0f) {
                selected = 0;
                if (gGameSettings.cheatCodeFlags[0] & CHEAT_MASK_BLAMEUS) {
                    selected = 0x12;
                }
                musicStarted = 1;
            }
        }
        if (!(gGameSettings.cheatCodeFlags[0] & CHEAT_MASK_BLAMEUS)) {
            setupCraftPreviewModel((struct UnkVwingTrailNode **)&D_menu_overlay_800CF090, backdrop, 1.0f - fade, dt);
            do { // needed to match: keeps the %hi(D_menu_overlay_800CFEF0) ahead of the list-head load
                D_menu_overlay_800CFEF0.next = (struct MenuListNode *)D_menu_overlay_800CF090.unk00;
                if (D_menu_overlay_800CFEF0.next != NULL) {
                    D_menu_overlay_800CFEF0.next->prev = &D_menu_overlay_800CFEF0;
                }
                D_menu_overlay_800CFEF0.prev = NULL;
                D_menu_overlay_800CF090.unk00 = (s32)&D_menu_overlay_800CFEF0;
            } while (0);
        }
        if (done == 1) {
            break;
        }
        waitForPrevFrameDone();
        frameStartReset();
        {
            s32 saved = D_menu_overlay_800CF090.unk00;

            D_menu_overlay_800CF090.unk00 = 0;
            D_menu_overlay_800CF090.unk0C = (s32)rebuildActiveDisplayObjectList(D_menu_overlay_800CF07C);
            D_menu_overlay_800CF090.unk08 = 0;
            setupCameraMatrices(&D_menu_overlay_800CF090);
            initRenderStateArrays();
            D_menu_overlay_800CF090.unk08 = (s32)rebuildActiveDisplayObjectList(D_menu_overlay_800CF078);
            D_menu_overlay_800CF090.unk0C = 0;
            D_menu_overlay_800CF090.unk00 = saved;
            setupCameraMatrices(&D_menu_overlay_800CF090);
        }
        drawFrameProfilerBars();
        submitGfxFrame();
    }
    tickMusyXIfActive();
    while (!anyAudioSlotActive()) {
    }
    bufferArbiterProducerScanWait();
    shutdownFormatMessageWorker();
    finalizeCurrentSpeechBuffer();
    shutdownSongAssetLoadWorker();
}

extern u8 D_main_bss_80130B62;
u16 load_full_header_image(char *);
void allocAllInitialNpcSlots(void);

void initInteractiveSceneContext(void) {
    D_menu_overlay_800CF090.unk10 = 0x200;
    D_menu_overlay_800CF090.unk14 = 0x12C;
    D_menu_overlay_800CF090.unk18 = 0x100;
    D_menu_overlay_800CF090.unk04 = 0;
    D_menu_overlay_800CF090.unk08 = 0;
    D_menu_overlay_800CF090.unk0C = 0;
    D_menu_overlay_800CF090.unk1C = 0x96;
    D_menu_overlay_800CF090.unk20 = 45.0f;
    D_menu_overlay_800CF090.unk24 = 0.1171875f;
    D_menu_overlay_800CF090.unk28 = 93.75f;
    setRenderStateFlagByteOne(1);
    setRenderStateFlagByteThree(0);
    setRenderStateFlagByteTwo(1);
    selectRenderPresetByIndex(1);
    selectSecondaryPresetByIndex(3);
    clearVec4QuadStruct(D_menu_overlay_800CF090.unk2C);
    D_menu_overlay_800CF078 = allocateSlotTable(0x10);
    D_menu_overlay_800CF07C = allocateSlotTable(0x10);
    D_main_bss_8013889C = 0;
    loadCharTextureSet((u32)D_menu_overlay_800CF078, 5, 0xD, 0x80);
    setMenuOverlayHeaderState(2, 0x200, 0);
    resetPlayerSlotAllChannels(5, 0x14);
    relocateLookupEntryToNewKey(D_menu_overlay_800CF078, getPlayerSlotFieldAt34(5, 8), 0x19);
    relocateLookupEntryToNewKey(D_menu_overlay_800CF078, getPlayerSlotFieldAt34(5, 0xA), 0x19);
    relocateLookupEntryToNewKey(D_menu_overlay_800CF078, getPlayerSlotFieldAt34(5, 0xC), 0x19);
    initNpcBookkeepingTables();
    initSpeechSubsystem(0, D_main_bss_80130B62);
    initFormatMessageWorker(5);
    allocAnimationPhasePool(0x20);
    load_full_header_image("level/lv_5/ref_TM");
    initNpcSlotList();
    allocNpcContextArrays();
    allocAllInitialNpcSlots();
    allocAndInitParticlePool();
}

struct UnkMenuBackdropAsset {
    char *path;
    char *name;
    f32 scale;
    f32 yoff;
}; // size 0x10

struct AnimTexState {
    u16 unk00;
    s16 unk02;
};

struct UnkMenuBackdropState {
    u8 unk0;
    u8 unk1;
    u8 pad2[2];
    f32 unk4;
    f32 unk8;
    f32 unkC;
    struct UnkVwingTrailObj *unk10;
    struct AnimTexState *unk14;
    u8 unk18;
    u8 pad19[0x37];
}; // size 0x50

extern struct UnkMenuBackdropAsset D_menu_overlay_800CD184[];

struct MenuDispatchCtx {
    struct UnkVwingTrailNode **unk00; /* 0x00 */
    s32 *unk04[4];                    /* 0x04 */
    void *unk14;                      /* 0x14 */
    Mat4x3 unk18;                     /* 0x18 */
    struct meshdef1 *unk48;           /* 0x48 */
};

extern s32 D_menu_overlay_800CFF40[4];
extern struct MenuDispatchCtx D_menu_overlay_800CFE40;
extern struct meshdef1 D_menu_overlay_800CFE90;
extern char strMenuImpShuttle[];
void *allocAndSetupModelInstance(s32);
void updateAnimatedTextureStreaming(struct AnimTexState *, f32 *, f32);
void composeInterpolatedNodeMatrices(u8 *, u8 *, s32, s32, f32);

void setupCraftPreviewModel(struct UnkVwingTrailNode **arg0, struct UnkMenuBackdropState *arg1, f32 arg2, f32 arg3) {
    Mat4x3 frame;
    f32 eye[3];
    s32 keyA;
    s32 keyB;
    f32 (*m)[3];
    struct UnkVwingTrailNode *head;
    f32 sc;
    u8 *matA;
    u8 i;

    for (i = 0; i < 4; i++) {
        D_menu_overlay_800CFF40[i] = 0;
        D_menu_overlay_800CFE40.unk04[i] = &D_menu_overlay_800CFF40[i];
    }
    D_menu_overlay_800CFE40.unk00 = arg0;
    D_menu_overlay_800CFE40.unk48 = &D_menu_overlay_800CFE90;
    clearVec4QuadStruct(frame);
    extractOrthonormalFrameFromStruct(D_menu_overlay_800CFE40.unk18, frame);
    D_menu_overlay_800CFEF0.unk0C = 0;
    D_menu_overlay_800CFEF0.unk08 = 0;
    D_menu_overlay_800CFEF0.prev = NULL;
    D_menu_overlay_800CFEF0.next = NULL;
    D_menu_overlay_800CFEF0.unk14 = 0;
    D_menu_overlay_800CFEF0.unk10 = &D_menu_overlay_800CFE90;
    setVec3At0x24(D_menu_overlay_800CFEF0.unk1C, D_menu_overlay_800CFE40.unk18[0][0],
                  D_menu_overlay_800CFE40.unk18[0][1], D_menu_overlay_800CFE40.unk18[0][2]);
    D_menu_overlay_800CFE90.unk08 = 0;
    D_menu_overlay_800CFE90.prev_meshdef1_pointer = NULL;
    D_menu_overlay_800CFE90.next_meshdef1_pointer = NULL;
    D_menu_overlay_800CFE90.unk0C = 0x49000000;
    D_menu_overlay_800CFE90.unk10 = 0;
    D_menu_overlay_800CFE90.vertex_counts[1] = 0;
    D_menu_overlay_800CFE90.vertex_counts[0] = 0;
    D_menu_overlay_800CFE90.facegroup_pointer = NULL;
    clearStructPair2C30(&D_menu_overlay_800CFE90);
    switch (arg1->unk0) {
    case 0:
        arg1->unk8 += arg3;
        if (arg1->unk8 > 1.0f) {
            arg1->unk8 = 1.0f;
            arg1->unk0 = 1;
        }
        break;
    case 1:
        if (arg1->unk14 != NULL) {
            eye[0] = cosf((D_menu_overlay_800CF074 * 1.1f * 3.1415927f) / 180.0f) * 0.4f;
            eye[1] = sinf((D_menu_overlay_800CF074 * 1.3f * 3.1415927f) / 180.0f) * 0.4f;
            eye[2] = (sinf((D_menu_overlay_800CF074 * 3.1415927f) / 180.0f) * 0.1f) + 8.0f;
            updateAnimatedTextureStreaming(arg1->unk14, eye, 3.0f);
        }
        if (arg1->unk18 != 0xFF) {
            walkDatTreeAndScaleLeafByFloat((struct DatNode *)&arg1->unk18, (s32)arg1->unk10, arg3);
            walkDatTreeAndVisitChildren((struct DatNode *)&arg1->unk18, (struct UnkDatAttachOwner *)arg1->unk10,
                                        (struct UnkDatCamera *)&D_menu_overlay_800CFE40);
        }
        arg1->unk4 += arg3;
        if (arg1->unk4 > 15.0f || (getControllerNewButtonsPressed(0) & 0x2000)) {
            arg1->unk0 = 2;
        }
        break;
    case 2:
        arg1->unk8 -= arg3;
        if (arg1->unk8 < 0.0f) {
            if (arg1->unk10 != NULL) {
                releaseMeshAsset((struct D_main_bss_801394E8_type *)arg1->unk10);
            }
            if (arg1->unk14 != NULL) {
                rs_free(arg1->unk14);
                arg1->unk14 = NULL;
            }
            arg1->unk1 += (u8)((rand() & 1) + 1); // the u8 cast keeps the rand term computed before the unk1 load
            arg1->unk1 %= 18;
            arg1->unk10 = walkMeshdef0List(D_menu_overlay_800CD184[arg1->unk1].name);
            arg1->unk14 = allocAndSetupModelInstance((s32)arg1->unk10);
            if (arg1->unk14->unk02 < 0) {
                rs_free(arg1->unk14);
                arg1->unk14 = NULL;
            }
            dispatchDatSubtypeByRandomIndex((struct DatNode *)&arg1->unk18, (struct UnkDatMesh **)arg1->unk10);
            if (rs_strcmp((u8 *)strMenuImpShuttle, (u8 *)D_menu_overlay_800CD184[arg1->unk1].name) == 0) {
                matA = (u8 *)lookupHmtMaterialByName(arg1->unk10, "wngrot_a", &keyA);
                composeInterpolatedNodeMatrices(matA, (u8 *)lookupHmtMaterialByName(arg1->unk10, "wngrot_b", &keyB),
                                                keyA, keyB, 115.0f);
            }
            arg1->unk8 = 0.0f;
            arg1->unk4 = 0.0f;
            arg1->unk0 = 0;
        }
        break;
    }
    arg1->unkC += arg3 * 30.0f;
    if (arg1->unk8 * arg2 > 0.05f) {
        sc = D_menu_overlay_800CD184[arg1->unk1].scale * quadraticEaseInOut(arg1->unk8) * 0.2f * arg2;
        m = VWING_MAT_OF(arg1->unk10);
        initVec4TripletFromArgs(m, sc, sc, sc);
        composeRotationMatrixSlot1(m, arg1->unkC);
        composeRotationMatrixSlot0(m, sinf(D_menu_overlay_800CF074) * 10.0f + 5.0f);
        composeRotationMatrixSlot2(m, sinf(D_menu_overlay_800CF074 * 0.5f) * 2.5f);
        addVec3At0x24(m, 0.0f, D_menu_overlay_800CD184[arg1->unk1].yoff + 0.1f, 7.0f);
        arg1->unk10->link.next = head = *arg0;
        if (head != NULL) {
            arg1->unk10->link.next->prev = &arg1->unk10->link;
        }
        arg1->unk10->link.prev = NULL;
        *arg0 = &arg1->unk10->link;
    }
}

char *getPlayerRankString(s32 arg0) {
    return getGameOrFrontText(arg0 + 0x92);
}

void shutdownMenuMessagingAndSpeech(u8 arg0) {
    shutdownFormatMessageWorker();
    if (arg0) {
        finalizeCurrentSpeechBuffer();
    }
}

void cueMenuScreenAudioA(void) {
    parseLoadedSndSection(1);
    loadSongAssetByName(D_main_bss_80138920, 1);
    playSimpleAudioCmd(0x7F, 0x32, 0xFE);
    playSimpleAudioCmd(0x78, 0x32, 0xFD);
    D_menu_overlay_800CE700.unk0 = 0xA0;
    D_menu_overlay_800CE700.unk1A = 1;
    D_menu_overlay_800CE700.unk2 = 0x9B;
    D_menu_overlay_800CE700.unk12 = 0x78;
    D_menu_overlay_800CE700.unk1B = 0x41;
    D_menu_overlay_800CE700.unk1E = 0x51E;
    D_menu_overlay_800CE700.unk20 = 0xF5C;
    D_menu_overlay_800CE700.unk22 = 0x1999;
    D_menu_overlay_800CE700.unk1C = 1;
    D_menu_overlay_800CE700.unk24 = 0x800;
    syncMusyXIfActive(&D_menu_overlay_800CE700);
}

void preloadMenuMusicSetA(void) {
    parseLoadedSndSection(0xCU);
    parseLoadedSndSection(0x1DU);
    loadSongAssetByName(D_main_bss_80138920, 0x1C);
    loadSongAssetByName(D_main_bss_80138920, 0x35);
    loadSongAssetByName(D_main_bss_80138920, 0x36);
    loadSongAssetByName(D_main_bss_80138920, 0x37);
    playSimpleAudioCmd(0x7FU, 0x32U, 0xFEU);
    playSimpleAudioCmd(0x78U, 0x32U, 0xFDU);
}

void cueMenuScreenAudioB(void) {
    parseLoadedSndSection(0x1D);
    loadSongAssetByName(D_main_bss_80138920, 0x3B);
    playSimpleAudioCmd(0x7F, 0x32, 0xFE);
    playSimpleAudioCmd(0x78, 0x32, 0xFD);
    D_menu_overlay_800CF020.unk0 = 0xA0;
    D_menu_overlay_800CF020.unk1A = 1;
    D_menu_overlay_800CF020.unk2 = 0x9B;
    D_menu_overlay_800CF020.unk12 = 0x78;
    D_menu_overlay_800CF020.unk1B = 0x41;
    D_menu_overlay_800CF020.unk1E = 0x51E;
    D_menu_overlay_800CF020.unk20 = 0xF5C;
    D_menu_overlay_800CF020.unk22 = 0x1999;
    D_menu_overlay_800CF020.unk1C = 1;
    D_menu_overlay_800CF020.unk24 = 0x800;
    syncMusyXIfActive(&D_menu_overlay_800CF020);
}

void cueMenuScreenAudioC(void) {
    D_menu_overlay_800CEFF0.unk0 = 0xA0;
    D_menu_overlay_800CEFF0.unk1A = 1;
    D_menu_overlay_800CEFF0.unk2 = 0xA0;
    D_menu_overlay_800CEFF0.unk12 = 0x78;
    D_menu_overlay_800CEFF0.unk1B = 0x32;
    D_menu_overlay_800CEFF0.unk1E = 0x51E;
    D_menu_overlay_800CEFF0.unk20 = 0xF5C;
    D_menu_overlay_800CEFF0.unk22 = 0x1999;
    D_menu_overlay_800CEFF0.unk1C = 1;
    D_menu_overlay_800CEFF0.unk24 = 0x800;
    syncMusyXIfActive(&D_menu_overlay_800CEFF0);
    parseLoadedSndSection(0x20);
    loadSongAssetByName(D_main_bss_80138920, 0x5E);
    playSimpleAudioCmd(0x7F, 0x32, 0xFE);
    playSimpleAudioCmd(0x78, 0x32, 0xFD);
}

void getControllerSettingsTitle(char *title) {
    if (gGameSettings.languageSelect == LANGUAGE_FR) {
        sprintf(title, "%s %s", getGameOrFrontText(0xB1), getGameOrFrontText(gGameSettings.controllerSetting + 0x7F));
    } else {
        sprintf(title, "%s %s", getGameOrFrontText(gGameSettings.controllerSetting + 0x7F), getGameOrFrontText(0xB1));
    }
}

extern s8 D_menu_overlay_800CF162;

void playMenuElementTransitionAnim(f32 arg0, u8 a1, u8 a2, u8 a3, u8 a4) {
    u8 i;

    if (a2) {
        for (i = 2; i < 5; i++) {
            activateAnimationKeyframe(5, i, (u8)(arg0 * 254.0f));
        }
    }
    if (a1) {
        i = 0;
        do {
            if (i == D_menu_overlay_800CF162) {
                if (!a3) {
                    goto next;
                }
            } else if (a4) {
                goto next;
            }
            D_menu_overlay_800CF180[i].unk1C = arg0;
next:
            i++;
        } while (i < 3);
    }
}

void loadControllerModel(struct UnkMenuRenderCtx *arg0) {
    load_hmt_and_hob(D_menu_overlay_800A699C, NULL, 0, 0);
    D_menu_overlay_800CF0EC = walkMeshdef0List(D_menu_overlay_800A69BC);
    applyFlagsToMeshTreeOrList(D_menu_overlay_800CF0EC, NULL, 0x01060000, 0);
    loadHelmetModel();
    loadVwingMeshAssets(1, 0);
}

void loadHelmetModel(void) {
    load_hmt_and_hob(D_menu_overlay_800A69F4, NULL, 0, 0);
    D_menu_overlay_800CF100 = walkMeshdef0List(D_menu_overlay_800A6A0C);
    applyFlagsToMeshTreeOrList(D_menu_overlay_800CF100, NULL, 0x60000, 0);
    lookupHmtMaterialByName(D_menu_overlay_800CF100, D_menu_overlay_800A6A14, NULL)->unk10->unk8->unkC |= 0x800000;
}

struct UnkMenuElementInput {
    u8 pad00[0x95];
    u8 unk95;
    u8 pad96[2];
    s16 unk98;
};

void resetMenuElementInputState(struct UnkMenuElementInput *arg0) {
    arg0->unk95 = 0;
    arg0->unk98 = 0;
}

void animateCraftSelectFlags(struct UnkMenuView *arg0, u32 mask, u8 mode) {
    u32 i;
    struct ui_element_mk2 *v;

    for (i = 0; i < arg0->count; i++) {
        if (mask & (1 << i)) {
            setPlayerSlotAnimationFlag(5, arg0->text[i], (u16)i, (s16)((u16)arg0->pos[i].x - 0x100), (s16)((u16)arg0->pos[i].y + (arg0->baseY + (i * 0x24 - arg0->count * 18))));
            samplePlayerAnimChannel(5, (u16)i, arg0->scale[i]);
            if (mode == 1) {
                activateAnimationKeyframe(5, (u16)i, 0);
            }
            v = getPlayerSlotFieldAt34(5, (u16)i);
            arg0->animX[i] = v->xpos;
            arg0->animY[i] = v->ypos;
        }
    }
}


s32 spawnTieInterceptorParticles(void);

struct UnkCraftPreviewEffect *allocCraftPreviewEffectObject(void) {
    struct UnkCraftPreviewEffect *obj = rs_malloc(0x18, 0);

    obj->unk14 = spawnTieInterceptorParticles();
    return obj;
}

struct UnkCraftPreviewState {
    s32 unk00;
    s32 unk04;
    s32 unk08;
    u8 unk0C;
    u8 pad0D[3];
    s32 unk10;
};

void playerTieInterceptorMainUpdate(struct UnkCraftPreviewState *);

void initCraftPreviewEffectWithRandom(struct UnkCraftPreviewState *arg0, s32 arg1, s32 arg2, s32 arg3) {
    arg0->unk0C = rand() & 1;
    arg0->unk00 = 0;
    arg0->unk04 = arg2;
    arg0->unk08 = arg3;
    arg0->unk10 = 0xCDCD;
    playerTieInterceptorMainUpdate(arg0);
}

void initMenuElementScrollAnimParams(struct NabooT16Ctx *arg0, f32 arg1, f32 arg2) {
    arg0->rollVel = 0.0f;
    arg0->height = arg1;
    arg0->pitch = arg2;
    arg0->angle = 86.8997f;
}

void applyMenuCheatCode(char *arg0) {
    u8 sp10;

    sp10 = 0;
    switch (applyCheatCodeFromInput(arg0, 0U, &sp10)) {
        case 0:
            bsearchFactor5TableByU16Key(0x67, 0x6E, 0x40);
            break;
        case 1:
            bsearchFactor5TableByU16Key(0x18, 0x5F, 0x40);
            break;
        default:
            break;
    }
    if (sp10 != 0) {
        serializeSettingsToSaveAndPersist();
    }
}

s16 getCraftStatIfThresholdMet(s16 arg0) {
    s16 var_a2;

    if (D_menu_overlay_800CC89C[D_menu_overlay_800CF150].unk16 > arg0) {
        var_a2 = D_menu_overlay_800CC89C[D_menu_overlay_800CF150].unk14;
    } else {
        var_a2 = 0;
    }
    return var_a2;
}

struct UnkMenuSelectionState {
    u8 unk0;
    u8 unk1;
    u8 pad2[2];
    s32 unk4;
};

extern struct UnkMenuSelectionState D_menu_overlay_800CEF40;

void resetMenuSelectionGlobalState(void) {
    D_menu_overlay_800CEF40.unk0 = 0;
    D_menu_overlay_800CEF40.unk1 = 0;
    D_menu_overlay_800CEF40.unk4 = 0;
}

extern u8 *D_menu_overlay_800CFA68;
u8 *createUiSpriteAt(struct some_texture_context *, s32, s32);

void spawnMenuListItemSprite(struct some_ui_list_root *arg0, u8 arg1) {
    D_menu_overlay_800CFA68 = createUiSpriteAt(allocTextRenderTarget(0x80, 0x10), -0x40, 0x50);
    insertLookupEntry(arg0, (struct ui_element_mk2 *)D_menu_overlay_800CFA68, arg1 - 1);
    insertLookupEntry(arg0, (struct ui_element_mk2 *)(D_menu_overlay_800CFA68 + 0x30), arg1);
    createHudSpritePair(arg0, D_menu_overlay_800CFA68 + 0x60, D_menu_overlay_800CFA68 + 0x30, 0x80, 0x10, 5.0f, arg1);
    D_menu_overlay_800CFA68[0x74] = 0;
}

u8 *createUiSpriteAt(struct some_texture_context *tex, s32 x, s32 y) {
    struct ui_element *s = rs_malloc(0x78, 0);
    struct ui_element *b;
    struct ui_element *src;

    rs_memset((u8 *)s, 0, 0x78);
    src = getStructField0xC(tex);
    b = &s[1];
    s->xpos = b->xpos = (s16)x;
    s->ypos = b->ypos = (s16)y;
    s->height_scale = b->height_scale = 1.0f;
    s->width_scale = b->width_scale = 1.0f;
    s->flags |= 3;
    b->flags |= 3;
    s->texture_id_pointer = b->texture_id_pointer = src->texture_id_pointer;
    s->texture_count = b->texture_count = 2;
    s->unknown0A = b->unknown0A = 1;
    s->rgba.r = 0xFF;
    s->rgba.g = 0x8F;
    s->rgba.b = 0x20;
    b->rgba.r = 0x18;
    b->rgba.g = 0x28;
    b->rgba.b = 0x48;
    return (u8 *)s;
}


void updateUiSpriteScrollAndAlpha(struct some_ui_list_root *arg0, f32 arg1, f32 arg2, s32 arg3) {
    struct ui_element *obj;
    struct ui_element *s0;
    s32 a3;
    f32 t;
    s32 v;
    s32 flag;

    obj = (struct ui_element *)D_menu_overlay_800CFA68;
    a3 = arg3 & 0xFF;
    t = arg1 * 255.0f;
    s0 = obj + 1;
    obj->width_scale = (f32)a3 / 127.0f;
    v = (u32)t;
    flag = 0;
    s0->rgba.a = v;
    obj->rgba.a = v;
    s0->ypos = arg2;
    obj->ypos = arg2;
    if (arg1 != 0.0f && obj->width_scale != 0.0f) {
        flag = 1;
    }
    setLookupEntryField5ByKey(arg0, (struct ui_element_mk2 *)obj, flag);
    flag = 1;
    if (arg1 == 0.0f) {
        flag = 0;
    }
    setLookupEntryField5ByKey(arg0, (struct ui_element_mk2 *)s0, flag);
    layoutHudSpriteScreenRect(arg0, arg0, (void *)(D_menu_overlay_800CFA68 + 0x60), 0.0f);
}

void setMenuAnimGroupFrame(f32 arg0, f32 dt) { // callers pass the frame step too; it is unused
    u8 var_s0;
    u8 var_s1;

    var_s1 = arg0 * 254.0f;
    for (var_s0 = 0; var_s0 < 4; var_s0++) {
        activateAnimationKeyframe(5U, var_s0, var_s1);
    }
    for (var_s0 = 2; var_s0 < 0x10; var_s0++) {
        activateAnimationKeyframe(8U, var_s0, var_s1);
    }
}

struct UnkMenuTextElement {
    s32 unk0;
    s32 unk4;
    u8 pad8[0xC];
    u8 unk14;
    u8 unk15;
    u8 pad16[0x4A];
    u8 unk60;
    u8 pad61[3];
};

extern s32 D_menu_overlay_800CD510;
extern struct rgba mainMenuLightBlueColor;

struct UnkMenuTextElement *createMenuTextElement(void) {
    struct UnkMenuTextElement *e = rs_malloc(0x64, 0);
    u8 i;

    rs_memset((u8 *)e, 0, 0x64);
    loadCharTextureSet((u32)D_menu_overlay_800CF078, 9, 0x12, 0x1000);
    resetPlayerSlotAllChannels(9, 0x14);
    for (i = 0; i < 0x12; i++) {
        getPlayerSlotFieldAt34(9, i);
        setPlayerSlotEntryRGB(9, i, &mainMenuLightBlueColor);
    }
    e->unk4 = D_menu_overlay_800CD510;
    e->unk0 = D_menu_overlay_800CD510;
    e->unk15 = 0;
    e->unk14 = 0;
    e->unk60 = 0;
    return e;
}

struct UnkMenuScreenState {
    u8 pad00[0x18];
    void *unk18;
    void *unk1C;
    void *unk20[14];
    s32 unk58;
    f32 unk5C;
};

void allocMenuScreenState(struct UnkMenuScreenState *arg0) {
    u8 i;

    for (i = 0; i < 16; i++) {
        if (i >= 2) {
            arg0->unk20[i - 2] = rs_malloc(0x80, 0);
        }
    }
    arg0->unk18 = rs_malloc(0x1000, 0);
    arg0->unk1C = rs_malloc(0x1000, 0);
    arg0->unk58 = 0;
    arg0->unk5C = 18.5f;
}


void freeMenuScreenState(struct UnkMenuScreenState *arg0) {
    u8 i;

    rs_free(arg0->unk18);
    rs_free(arg0->unk1C);
    for (i = 2; i < 16; i++) {
        rs_free(arg0->unk20[i - 2]);
    }
}

void updateMenuElementTimedPosition(f32 dt, u8 flag) {
    f32 t;
    f32 f;
    f32 x;
    f32 y;

    if (dt > 0.05f) {
        t = dt * 1.675f;
        f = t * 512.0f / 640.0f;
        D_menu_overlay_800CFE2C->width_scale = f;
        if (flag) {
            D_menu_overlay_800CFE2C->width_scale = f * 1.075f;
        }
        D_menu_overlay_800CFE2C->height_scale = t;
        if (flag) {
            D_menu_overlay_800CFE2C->height_scale = t * 1.075f;
        }
        x = D_menu_overlay_800CFE2C->width_scale * -128.0f + 14.0f;
        y = D_menu_overlay_800CFE2C->height_scale * -128.0f + 18.0f;
        setChildPosFromI16Pair(D_menu_overlay_800CFE38, (s16)x, (s16)y);
    }
    setLookupEntryField5ByKey(D_menu_overlay_800CF07C, (struct ui_element_mk2 *)D_menu_overlay_800CFE2C, dt > 0.05f);
}

void applyCraftSlotAnimations(f32 arg0) {
    f32 temp_fv0;
    s32 var_s0;
    u8 temp_s0;

    temp_s0 = arg0 * 254.0f;
    activateAnimationKeyframe(8U, 1U, temp_s0);
    activateAnimationKeyframe(8U, 2U, temp_s0);
    activateAnimationKeyframe(8U, 3U, temp_s0);
}

struct UnkMaterialFade {
    u8 unk00[0xA4];
    f32 unkA4;
    u8 unkA8[4];
    s32 unkAC;
};

void setMaterialFadeTargetIfIdle(struct UnkMaterialFade *arg0, s32 arg1) {
    if (arg0->unkA4 == 0.0f) {
        arg0->unkAC = arg1;
    }
}

void setCraftMaterialTextureByName(u8 arg0, char *arg1) {
    setMaterialTextureByName(arg0, arg1, 0.0f);
}

void initWaterSprayEffectAndSfx(void);

struct UnkMenuBackdropState *initMenuBackdropAndPickRandom(void) {
    struct UnkMenuBackdropState *s = rs_malloc(0x50, 0);
    u8 i;

    rs_memset((u8 *)s, 0, 0x50);
    for (i = 0; i < 18; i++) {
        load_hmt_and_hob(D_menu_overlay_800CD184[i].path, NULL, 0, 0);
    }
    initWaterSprayEffectAndSfx();
    s->unk0 = 2;
    s->unk1 = (s16)rand() % 18;
    s->unk4 = 0;
    s->unk8 = 0;
    s->unk10 = 0;
    return s;
}

void initSongAssetLoadWorker(u8 arg0) {
    D_menu_overlay_800CCE18 = registerServiceWorker(4U, 0x800, arg0, tickSongAssetLoadWorker);
    startServiceWorker(D_menu_overlay_800CCE18);
}

void shutdownSongAssetLoadWorker(void) {
    if (D_menu_overlay_800CCE18 != -1) {
        unregisterServiceWorker(D_menu_overlay_800CCE18);
    }
}

void tickSongAssetLoadWorker(OSId *arg0) {
    struct UnkSongLoadRequest *req;
    u8 reply[0x18];

    while (1) {
        req = recvServiceMessage(*arg0);
        ((s32 (*)(s32))parseLoadedSndSection)(req->unk14);
        loadSongAssetByName(*arg0, req->unk18);
        sendServiceMessage(*arg0, req->unk1C, (struct D_80111100_type *)reply, 0);
        rs_free(req);
    }
}

INCLUDE_ASM("asm/nonmatchings/menu_overlay/11B970", fake_func_800C5898);

const u32 rodata_junk_11B970[] = {
    0xAC680000,
    0xAC690004,
    0xAC6A0008,
};
