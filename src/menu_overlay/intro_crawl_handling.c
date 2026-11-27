#include "common.h"
#include "common_variables.h"

#include "main/08120.h"
#include "main/1D000.h"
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

INCLUDE_ASM("asm/nonmatchings/menu_overlay/intro_crawl_handling", initModelViewer);

INCLUDE_ASM("asm/nonmatchings/menu_overlay/intro_crawl_handling", buildModelViewerTextPage);

INCLUDE_ASM("asm/nonmatchings/menu_overlay/intro_crawl_handling", runModelViewerSoundDemo);

INCLUDE_ASM("asm/nonmatchings/menu_overlay/intro_crawl_handling", updateModelViewerAudioSource);

INCLUDE_ASM("asm/nonmatchings/menu_overlay/intro_crawl_handling", loadModelViewerModels);

#ifdef NONMATCHING_DATA
// This probably can't be matched until the ro/data for this entire file is figured out.
void selectPostCrawlCraft(u8 arg0) {
    u8 var_s0;
    char *var_a1;
    char *var_s1;

    switch (gGameSettings.vehicleId) {
    case XWING_CRAFT:
        var_s1 = "pl_crafts/xwing";
        var_a1 = "xwing";
        break;
    case YWING_CRAFT:
        var_s1 = "pl_crafts/ywing";
        var_a1 = "ywing";
        break;
    case AWING_CRAFT:
        var_s1 = "pl_crafts/awing";
        var_a1 = "awing";
        break;
    case VWING_CRAFT:
        var_s1 = "pl_crafts/vwing";
        var_a1 = "vwing";
        break;
    case SNOWSPEEDER_CRAFT:
        var_s1 = "pl_crafts/snowspeeder";
        var_a1 = "snowspeeder";
        break;
    case FALCON_CRAFT:
        var_s1 = "pl_crafts/falcon";
        var_a1 = "falcon";
        break;
    case TIEINTER_CRAFT:
        var_s1 = "imp_stuff/tieinter";
        var_a1 = "tie_inter";
        break;
    case T16_CRAFT:
        var_s1 = "pl_crafts/t16";
        var_a1 = "t16";
        break;
    case KOELSCH_CRAFT:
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
        if (rs_strcmp(gPostIntroCrawlHobFiles[arg0][var_s0], var_s1) == 0) break;
    }
    return;
}
#else
INCLUDE_ASM("asm/nonmatchings/menu_overlay/intro_crawl_handling", selectPostCrawlCraft);
#endif

extern void *D_menu_overlay_800D03CC;
extern void *D_menu_overlay_800D0364;
extern void *D_menu_overlay_800D0360;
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

struct UnkModelViewerCraft {
    void *unk00;
    u8 pad04[0x8C];
};

extern struct UnkModelViewerModel D_menu_overlay_800D00B0[];
extern struct UnkModelViewerCraft D_menu_overlay_800D0120[];
extern u8 gPostIntroCrawlNumCraft[];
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
