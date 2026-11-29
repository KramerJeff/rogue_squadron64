#include "common.h"
#include "main/98960.h"
#include "common_variables.h"

#include "main/08120.h"
#include "main/08510.h"
#include "main/1D000.h"
#include "main/61FC0.h"
#include "main/64EA0.h"
#include "main/66FB0.h"
#include "main/84830.h"
#include "main/bss_80130BD0.h"
#include "hob.h"

// Interim BSS externs
extern Mat4x3 D_menu_overlay_800CFFB0;
extern Mat4x3 D_menu_overlay_800D039C;

/* RO/Data, uncomment when ro/data matching is possible
s8 *gPostIntroCrawlCraftObjectNames[4][4] = {
    { "xwing", "xwing", "xwing", NULL },
    { "xwing", "xwing", "xwing", "xwing" },
    { "awing", "awing", "awing", "awing" },
    { "vwing", "vwing", "vwing", "vwing" },
};
s8 *gPostIntroCrawlHobFiles[4][4] = {
    { (s8 *) "pl_crafts/xwing", NULL, NULL, NULL },
    { (s8 *) "pl_crafts/xwing", NULL, NULL, NULL },
    { (s8 *) "pl_crafts/awing", NULL, NULL, NULL },
    { (s8 *) "pl_crafts/vwing", NULL, NULL, NULL },
};
*/

// Interim ro/data externs
extern char *gPostIntroCrawlCraftObjectNames[4][4];
extern char *gPostIntroCrawlHobFiles[4][4];

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/intro_crawl_handling", D_menu_overlay_800A78B0);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/intro_crawl_handling", D_menu_overlay_800A78B8);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/intro_crawl_handling", D_menu_overlay_800A78C0);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/intro_crawl_handling", D_menu_overlay_800A78C8);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/intro_crawl_handling", D_menu_overlay_800A78D8);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/intro_crawl_handling", D_menu_overlay_800A78E8);

INCLUDE_ASM("asm/nonmatchings/menu_overlay/intro_crawl_handling", runModelViewerLoop);

struct UnkModelViewerView {
    u8 pad00[4];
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
};

extern struct UnkModelViewerView D_menu_overlay_800D0370;
extern void *D_menu_overlay_800D0360;
extern void *D_menu_overlay_800D0364;
extern void *D_menu_overlay_800D03CC;
void *loadDatFile(char *);
s32 setViewStateTripletBytes(s32, s32, s32);

void initModelViewer(void) {
    D_menu_overlay_800D0370.unk10 = 0x280;
    D_menu_overlay_800D0370.unk14 = 0x12C;
    D_menu_overlay_800D0370.unk18 = 0x140;
    D_menu_overlay_800D0370.unk04 = 0;
    D_menu_overlay_800D0370.unk08 = 0;
    D_menu_overlay_800D0370.unk0C = 0;
    D_menu_overlay_800D0370.unk1C = 0x96;
    D_menu_overlay_800D0370.unk20 = 45.0f;
    D_menu_overlay_800D0370.unk24 = 0.1171875f;
    D_menu_overlay_800D0370.unk28 = 78.125f;
    selectRenderPresetByIndex(0);
    setViewStateTripletBytes(0, 0, 0);
    setMissionLevelInitByte(1);
    D_menu_overlay_800D0360 = allocateSlotTable(8);
    D_menu_overlay_800D0364 = allocateSlotTable(8);
    loadCharTextureSet((u32)D_menu_overlay_800D0360, 3, 1, 0x10);
    D_menu_overlay_800D03CC = loadDatFile("frontend/starwars");
}

INCLUDE_ASM("asm/nonmatchings/menu_overlay/intro_crawl_handling", buildModelViewerTextPage);

struct UnkModelViewerSndCfg {
    u16 unk00;
    u16 unk02;
    u8 pad04[0xE];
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

struct UnkModelViewerCraft {
    void *unk00;
    u8 unk04[4];
    u8 unk08[0x44]; /* 3D audio source node */
    u8 unk4C;
    u8 pad4D[3];
    struct Struct3f unk50;
    u8 pad5C[0xC];
    struct Struct3f unk68;
    u8 pad74[0x1C];
}; // size 0x90

extern struct UnkModelViewerCraft D_menu_overlay_800D0120[];
extern u8 gPostIntroCrawlNumCraft[];
extern struct UnkModelViewerSndCfg D_menu_overlay_800CFFE0;
extern s32 D_menu_overlay_800D00A8;
extern u8 D_menu_overlay_800D0020[];

void playSimpleAudioCmd(u8, u16, u8);
s32 findAudioChannelById(s32);
s32 playSongById(s32, s32, s32, s32);
void play3DSoundEventVariant(void *, void *, void *, f32, f32, s32, s32, s32, s32, s32);
void register3DAudioListenerNode(void *, f32 *, f32 *, f32 *, f32 *, f32, f32, f32, s32, s32);

/* Same body as setModelViewerObjectTransform below, which is defined too late to be inlined here. */
static inline f32 *setModelViewerObjectTransformInline(f32 y) {
    initVec4TripletFromArgs(D_menu_overlay_800CFFB0, 0.625f, 0.625f, 1.0f);
    addVec3At0x24(D_menu_overlay_800CFFB0, 0.0f, y, 0.0f);
    mat3x3InverseInto(D_menu_overlay_800D039C, D_menu_overlay_800CFFB0);
    return &D_menu_overlay_800CFFB0[0][0];
}

INCLUDE_ASM("asm/nonmatchings/menu_overlay/intro_crawl_handling", runModelViewerSoundDemo);

#if 0
// NON_MATCHING: score 3 - the added NULL test after the loop (the target dereferences NULL when the craft count is 0)
void runModelViewerSoundDemo(u8 craft) {
    f32 v1[4];
    f32 v2[4];
    f32 v3[4];
    f32 vel[3];
    f32 *m;
    void *pos;
    char *name;
    u8 i;

    rs_memset((u8 *)vel, 0, 0xC);
    parseLoadedSndSection(2);
    loadSongAssetByName(D_main_bss_80138920, 2);
    playSimpleAudioCmd(0x7F, 0x32, 0xFE);
    playSimpleAudioCmd(0x78, 0x32, 0xFD);
    D_menu_overlay_800CFFE0.unk00 = 0xA0;
    D_menu_overlay_800CFFE0.unk1A = 1;
    D_menu_overlay_800CFFE0.unk12 = 0x78;
    D_menu_overlay_800CFFE0.unk1B = 0x32;
    D_menu_overlay_800CFFE0.unk1E = 0x51E;
    D_menu_overlay_800CFFE0.unk20 = 0xF5C;
    D_menu_overlay_800CFFE0.unk02 = 0xA0;
    D_menu_overlay_800CFFE0.unk22 = 0x1999;
    D_menu_overlay_800CFFE0.unk1C = 1;
    D_menu_overlay_800CFFE0.unk24 = 0x800;
    syncMusyXIfActive(&D_menu_overlay_800CFFE0);
    D_menu_overlay_800D00A8 = playSongById(2, 2, findAudioChannelById(2), 0);
    m = NULL;
    for (i = 0; i < gPostIntroCrawlNumCraft[craft]; i++) {
        pos = &D_menu_overlay_800D0120[i].unk50;
        m = setModelViewerObjectTransformInline(0.0f);
        name = gPostIntroCrawlCraftObjectNames[craft][i];
        if (name == NULL) {
            break;
        }
        switch (name[0]) {
        case 'a':
            play3DSoundEvent((struct Unk3DAudioNode *)D_menu_overlay_800D0120[i].unk08, (struct Unk3DVecCopy *)pos, (struct Unk3DVecCopy *)vel, 10.0f, 0.3f, 15, 15, 0, 0);
            D_menu_overlay_800D0120[i].unk4C = 0x78;
            break;
        case 'x':
            play3DSoundEvent((struct Unk3DAudioNode *)D_menu_overlay_800D0120[i].unk08, (struct Unk3DVecCopy *)pos, (struct Unk3DVecCopy *)vel, 10.0f, 0.5f, 15, 0xE, 0, 0);
            D_menu_overlay_800D0120[i].unk4C = 0x78;
            break;
        case 's':
            play3DSoundEvent((struct Unk3DAudioNode *)D_menu_overlay_800D0120[i].unk08, (struct Unk3DVecCopy *)pos, (struct Unk3DVecCopy *)vel, 10.0f, 0.0f, 15, 0x13, 0x78, 0);
            D_menu_overlay_800D0120[i].unk4C = 0x5A;
            break;
        case 'v':
            play3DSoundEvent((struct Unk3DAudioNode *)D_menu_overlay_800D0120[i].unk08, (struct Unk3DVecCopy *)pos, (struct Unk3DVecCopy *)vel, 10.0f, 0.3f, 15, 0x12, 0x78, 0);
            D_menu_overlay_800D0120[i].unk4C = 0x64;
            break;
        case 'y':
            play3DSoundEvent((struct Unk3DAudioNode *)D_menu_overlay_800D0120[i].unk08, (struct Unk3DVecCopy *)pos, (struct Unk3DVecCopy *)vel, 10.0f, 0.3f, 15, 0x11, 0x78, 0);
            D_menu_overlay_800D0120[i].unk4C = 0x64;
            break;
        case 't':
            play3DSoundEventVariant(D_menu_overlay_800D0120[i].unk08, pos, vel, 21.0f, 0.6f, 15, 7, 1, 0x7F, 0x28);
            D_menu_overlay_800D0120[i].unk4C = 0x7F;
            break;
        case 'f':
            play3DSoundEvent((struct Unk3DAudioNode *)D_menu_overlay_800D0120[i].unk08, (struct Unk3DVecCopy *)pos, (struct Unk3DVecCopy *)vel, 12.0f, 0.6f, 15, 0x2E, 0x78, 0);
            D_menu_overlay_800D0120[i].unk4C = 0x78;
            break;
        case 'k':
            play3DSoundEvent((struct Unk3DAudioNode *)D_menu_overlay_800D0120[i].unk08, (struct Unk3DVecCopy *)pos, (struct Unk3DVecCopy *)vel, 10.0f, 0.7f, 15, 0x6F, 0x5A, 0);
            D_menu_overlay_800D0120[i].unk4C = 0x6E;
            break;
        }
    }
    /* The original does not test this: with a craft count of zero it reads the matrix through the NULL m.
     * The target (beqz at 800CAEC4 with m = 0 in the delay slot, branching to the reads at 800CB23C) has the same
     * path. The counts in gPostIntroCrawlNumCraft are all non-zero. */
    if (m == NULL) {
        return;
    }
    v1[0] = m[9];
    v1[1] = m[10];
    v1[2] = m[11];
    v2[0] = m[2];
    v2[1] = m[5];
    v2[2] = m[8];
    v3[0] = -m[1];
    v3[1] = -m[4];
    v3[2] = -m[7];
    register3DAudioListenerNode(D_menu_overlay_800D0020, v1, v2, v2, v3, 2.0f, 2.0f, 50.0f, 0, 0x7F);
}
#endif

extern f32 D_menu_overlay_800CD508;
extern struct Struct3f D_menu_overlay_800D0010;
s32 setMusyX3DProperties(void *, struct Struct3f *, struct Struct3f *, f32 *, f32 *, s32);
void updateActive3DAudioSource(void *, struct Struct3f *, struct Struct3f *, u8);

void updateModelViewerAudioSource(f32 dt, f32 spin, u8 craft) {
    struct Struct3f pos;
    f32 up[3];
    f32 fw[3];
    struct Struct3f vel;
    struct Struct3f d;
    f32 *m;
    u16 i;

    D_menu_overlay_800CD508 = (spin != 0.0f) ? D_menu_overlay_800CD508 + dt / 5.0f : 0.0f;
    if (1.0f <= D_menu_overlay_800CD508) {
        D_menu_overlay_800CD508 = 1.0f;
    }
    m = setModelViewerObjectTransformInline(spin);
    pos.x = m[9];
    pos.y = m[10];
    pos.z = m[11];
    if (0.0f < dt) {
        vel.x = (pos.x - D_menu_overlay_800D0010.x) / dt;
        vel.y = (pos.y - D_menu_overlay_800D0010.y) / dt;
        vel.z = (pos.z - D_menu_overlay_800D0010.z) / dt;
    } else {
        vel.x = vel.y = vel.z = 0.0f;
    }
    D_menu_overlay_800D0010 = pos;
    up[0] = m[2];
    up[1] = m[5];
    up[2] = m[8];
    fw[0] = -m[1];
    fw[1] = -m[4];
    fw[2] = -m[7];
    setMusyX3DProperties(D_menu_overlay_800D0020, &pos, &vel, up, fw, 0x7F);
    for (i = 0; i < gPostIntroCrawlNumCraft[craft]; i++) {
        struct Struct3f *a = &D_menu_overlay_800D0120[i].unk50;
        struct Struct3f *b = &D_menu_overlay_800D0120[i].unk68;

        d.x = a->x - b->x;
        d.y = a->y - b->y;
        d.z = a->z - b->z;
        D_menu_overlay_800D0120[i].unk68 = D_menu_overlay_800D0120[i].unk50;
        updateActive3DAudioSource(D_menu_overlay_800D0120[i].unk08, a, &d,
                                  (u8)(u32)(D_menu_overlay_800D0120[i].unk4C * D_menu_overlay_800CD508));
    }
}

INCLUDE_ASM("asm/nonmatchings/menu_overlay/intro_crawl_handling", loadModelViewerModels);

/* These six are also referenced by the two tables in .data, so they keep their symbols. */
extern char D_menu_overlay_800A78B0[];
extern char D_menu_overlay_800A78B8[];
extern char D_menu_overlay_800A78C0[];
extern char D_menu_overlay_800A78C8[];
extern char D_menu_overlay_800A78D8[];
extern char D_menu_overlay_800A78E8[];

/* gGameSettings.vehicleId; the assembly uses a separate symbol for this byte. */
extern u8 D_main_bss_80130B41;

void selectPostCrawlCraft(u8 arg0) {
    u8 var_s0;
    char *var_a1;
    char *var_s1;

    switch (D_main_bss_80130B41) {
    case CRAFT_XWING:
        var_s1 = D_menu_overlay_800A78E8;
        var_a1 = D_menu_overlay_800A78C0;
        break;
    case CRAFT_YWING:
        var_s1 = "pl_crafts/ywing";
        var_a1 = "ywing";
        break;
    case CRAFT_AWING:
        var_s1 = D_menu_overlay_800A78D8;
        var_a1 = D_menu_overlay_800A78B8;
        break;
    case CRAFT_VWING:
        var_s1 = D_menu_overlay_800A78C8;
        var_a1 = D_menu_overlay_800A78B0;
        break;
    case CRAFT_SNOWSPEEDER:
        var_s1 = "pl_crafts/snowspeeder";
        var_a1 = "snowspeeder";
        break;
    case CRAFT_FALCON:
        var_s1 = "pl_crafts/falcon";
        var_a1 = "falcon";
        break;
    case CRAFT_TIEINTER:
        var_s1 = "imp_stuff/tieinter";
        var_a1 = "tie_inter";
        break;
    case CRAFT_T16:
        var_s1 = "pl_crafts/t16";
        var_a1 = "t16";
        break;
    case CRAFT_KOELSCH:
        var_s1 = "pl_crafts/koelsch";
        var_a1 = "koelsch";
        break;
    default:
        return;
    }
    gPostIntroCrawlCraftObjectNames[arg0][0] = var_a1;
    for (var_s0 = 0; var_s0 < 4; var_s0++) {
        if (gPostIntroCrawlHobFiles[arg0][var_s0] == NULL) {
            gPostIntroCrawlHobFiles[arg0][var_s0] = var_s1;
            break;
        }
        if (rs_strcmp((u8 *)gPostIntroCrawlHobFiles[arg0][var_s0], (u8 *)var_s1) == 0) {
            break;
        }
    }
}

void rs_free(void *);
void resetPlayerSlotChannelTransform(u16);

void shutdownModelViewer(void) {
    rs_free(D_menu_overlay_800D03CC);
    resetPlayerSlotChannelTransform(3);
    rs_free(D_menu_overlay_800D0364);
    rs_free(D_menu_overlay_800D0360);
}

struct UnkMeshListOwner {
    u8 pad00[0x10];
    struct meshdef1 *unk10;
};

void enqueueMeshForDeferredRelease(struct meshdef1 *);

void releaseMeshLinkedList(struct UnkMeshListOwner *arg0) {
    struct meshdef1 *node;

    for (node = arg0->unk10; node != NULL; node = node->next_meshdef1_pointer) {
        enqueueMeshForDeferredRelease(node);
    }
}

struct UnkModelViewerMesh {
    struct UnkModelViewerMesh *next;
    u8 pad04[0x58];
    void *unk5C;
};

struct UnkModelViewer {
    u8 pad00[0x10];
    struct UnkModelViewerMesh *unk10;
};

extern void *D_menu_overlay_800D0110;

void freeModelViewerMeshChain(struct UnkModelViewer *arg0) {
    struct UnkModelViewerMesh *next = arg0->unk10;
    struct UnkModelViewerMesh *node;

    while (next != NULL) {
        node = next;
        next = node->next;
        if (node->unk5C != NULL) {
            rs_free(node->unk5C);
        }
        rs_free(node);
    }
    rs_free(D_menu_overlay_800D0110);
}

struct UnkModelViewerModel {
    u8 pad00[4];
    void *unk04;
    u8 pad08[0x28];
};

extern struct UnkModelViewerModel D_menu_overlay_800D00B0[];
void releaseMeshAsset(void *);

void releaseModelViewerModelAssets(u8 arg0) {
    u8 i;

    for (i = 0; i < 2; i++) {
        if (D_menu_overlay_800D00B0[i].unk04 != NULL) {
            releaseMeshAsset(D_menu_overlay_800D00B0[i].unk04);
        }
    }
    for (i = 0; i < gPostIntroCrawlNumCraft[arg0]; i++) {
        releaseMeshAsset(D_menu_overlay_800D0120[i].unk00);
    }
}

Mat4x3 *setModelViewerObjectTransform(f32 arg0) {
    initVec4TripletFromArgs(D_menu_overlay_800CFFB0, 0.625f, 0.625f, 1.0f);
    addVec3At0x24(D_menu_overlay_800CFFB0, 0.0f, arg0, 0.0f);
    mat3x3InverseInto(D_menu_overlay_800D039C, D_menu_overlay_800CFFB0);
    return D_menu_overlay_800CFFB0;
}

void runMusyXTaskWrapper(void) {
    runMusyXTaskLocked();
}

struct UnkCrawlNode {
    struct UnkCrawlNode *next;
    struct UnkCrawlNode *prev;
};

struct UnkCrawlLists {
    u8 unk00[0x10];
    struct UnkCrawlNode *unk10;
    u8 unk14[0xC];
    struct UnkCrawlNode *unk20;
};

void appendNodeToListTail(struct UnkCrawlLists *arg0, struct UnkCrawlNode *arg1) {
    struct UnkCrawlNode *node;

    if (arg0->unk20 == NULL) {
        arg0->unk20 = arg1;
        return;
    }
    node = arg0->unk20;
    while (node->next != NULL) {
        node = node->next;
    }
    node->next = arg1;
    arg1->prev = node;
}

void appendNodeToListHead(struct UnkCrawlLists *arg0, struct UnkCrawlNode *arg1) {
    struct UnkCrawlNode *node;

    if (arg0->unk10 == NULL) {
        arg0->unk10 = arg1;
        return;
    }
    node = arg0->unk10;
    while (node->next != NULL) {
        node = node->next;
    }
    node->next = arg1;
    arg1->prev = node;
}

// DO NOT DELETE ME I AM REQUIRED FOR MATCHING
const u32 rodata_junk_intro_crawl_handling[] = {
    0x000520C0,
    0x00832021,
};
