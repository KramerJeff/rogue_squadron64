#include "common.h"
#include "main/streamed_voices_3d_audio.h"
#include "common_variables.h"

#include "main/string_utils.h"
#include "compiler/gcc/string.h"
#include "main/display_list_builder.h"
#include "main/math_vec_trig.h"
#include "main/font_and_player_anim.h"
#include "main/lookup_tables_asset_load.h"
#include "main/audio_listener_snd_load.h"
#include "main/musyx_synth.h"
#include "main/bss_80130BD0.h"
#include "hob.h"
#include "main/mesh_objects.h"
#include "main/snd_file_parsing.h"
#include "main/dat_file_loading.h"
#include "main/model_projection_helpers.h"
#include "main/bss_80139020.h"
#include "menu_overlay/hangar_scene.h"
#include "main/main_heap.h"
#include "main/192E0.h"
#include "main/text_files.h"
#include "menu_overlay/model_viewer.h"
#include "menu_overlay/format_text_elements.h"

struct D_main_bss_801394E8_type *walkMeshdef0List(char *);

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

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/model_viewer", D_menu_overlay_800A78B0);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/model_viewer", D_menu_overlay_800A78B8);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/model_viewer", D_menu_overlay_800A78C0);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/model_viewer", D_menu_overlay_800A78C8);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/model_viewer", D_menu_overlay_800A78D8);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/model_viewer", D_menu_overlay_800A78E8);

struct UnkModelViewerView {
    struct meshdef0_inner *head; /* draw list */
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
    struct D_main_bss_801394E8_type *unk00;
    f32 unk04;
    u8 unk08[0x44]; /* 3D audio source node */
    u8 unk4C;
    u8 pad4D[3];
    struct Struct3f unk50;
    f32 unk5C[3];
    struct Struct3f unk68;
    u32 unk74[3];
    struct Struct3f unk80;
    void *unk8C;
}; // size 0x90

extern struct UnkModelViewerCraft D_menu_overlay_800D0120[];
extern u8 gPostIntroCrawlNumCraft[];
extern struct UnkModelViewerSndCfg D_menu_overlay_800CFFE0;
extern s32 D_menu_overlay_800D00A8;
extern u8 D_menu_overlay_800D0020[];

struct UnkModelViewerDatXform {
    u8 pad00[0x10];
    struct Struct3f pos;   /* 0x10 */
    struct Struct3f rot;   /* 0x1C */
    struct Struct3f scale; /* 0x28 */
};

struct UnkModelViewerModel {
    char *unk00;
    struct D_main_bss_801394E8_type *unk04;
    struct UnkModelViewerDatXform *unk08;
    struct Struct3f pos;   /* 0x0C */
    struct Struct3f rot;   /* 0x18 */
    struct Struct3f scale; /* 0x24 */
}; // size 0x30

extern struct UnkModelViewerModel D_menu_overlay_800D00B0[];
extern u8 D_menu_overlay_800CD4FC[];

void *allocAndSetupModelInstance(void *);
int sprintf(char *, const char *, ...);

struct UnkMeshListOwner;
struct UnkModelViewer;

void initModelViewer(void);
f32 buildModelViewerTextPage(u8 textIdx, struct meshdef0_inner *page);
void runModelViewerSoundDemo(u8 craft);
void updateModelViewerAudioSource(f32 dt, f32 spin, u8 craft);
void loadModelViewerModels(u8 craft);
void shutdownModelViewer(void);
void releaseMeshLinkedList(struct UnkMeshListOwner *arg0);
void freeModelViewerMeshChain(struct UnkModelViewer *arg0);
void releaseModelViewerModelAssets(u8 arg0);

void buildPositionAndCallTransformHelper(void *, void *, void *, void *, f32, f32, f32);
void setupCameraMatrices(void *);
void updateAnimatedTextureStreaming(void *, f32 *, f32);
f32 advanceWrappingPhaseAccumulator(void);
void allocAnimationPhasePool(s32);
u16 load_full_header_image(char *);
s32 pollControllerInputs(void);
void setNewAndPreviousButtonsPressed(void);
u32 getControllerNewButtonsPressed(u8);
s32 isUnlockBitSet(u8);
void setUnlockBitAndPersist(u8);
void queueAudioVoiceCmd(u8 arg0, u16 arg1, s32 arg2, u8 arg3);

/* Push a mesh node onto the front of the view's draw list. */
#define VIEW_PUSH(node)                                                                              \
    do {                                                                                             \
        if (((node)->next_meshdef0_pointer = (struct meshdef0 *)D_menu_overlay_800D0370.head) != NULL) { \
            (node)->next_meshdef0_pointer->inner.prev_meshdef0_pointer = (struct meshdef0 *)(node);  \
        }                                                                                            \
        (node)->prev_meshdef0_pointer = NULL;                                                        \
        D_menu_overlay_800D0370.head = (node);                                                       \
    } while (0)

void runModelViewerLoop(u8 ctrl, u8 craft) {
    char name[0x20];
    struct meshdef0_inner page;
    f32 vec[3];
    u8 showLogo;
    u8 done;
    u8 soundPlayed;
    u8 state;
    s32 counter;
    f32 logoY;
    f32 logoZ;
    f32 fogNear;
    f32 fogScale;
    f32 speed;
    f32 time;
    f32 timer;
    struct some_texture_context *textElem;
    f32 dt;
    f32 spin;
    f32 fade;
    f32 t;
    f32 r;
    f32 textY;
    f32 (*mtx)[3];
    f32 (*lmtx)[3];
    struct UnkModelViewerModel *m;
    struct meshdef0_inner *head;
    u8 skip;
    u8 res;
    u8 i;

    initModelViewer();
    sprintf(name, "planet_%d", craft);
    logoY = -5.0f;
    fogScale = 1.1f;
    fogNear = 15.0f;
    logoZ = 10.6f;
    textElem = buildScaledFormatTextElement(name, 2, 0x40, 0x20, 0, D_main_bss_80138920);
    showLogo = 1;
    counter = 0;
    soundPlayed = 0;
    state = 0;
    setChildPosFromI16Pair(textElem, -320, 150);
    spin = 0.0f;
    insertLookupEntry(D_menu_overlay_800D0360, getStructField0xC(textElem), 10);
    time = 0.0f;
    timer = 0.0f;
    fade = 0.0f;
    initNpcBookkeepingTables();
    load_hmt_and_hob("frontend/starwars/starwars", NULL, 0, 0);
    selectPostCrawlCraft(craft);
    loadModelViewerModels(craft);
    runModelViewerSoundDemo(craft);
    allocAnimationPhasePool(4);
    load_full_header_image("frontend/ref_TM");
    speed = buildModelViewerTextPage(craft, &page) / 28.8f * 1.05f;
    while (TRUE) {
        dt = advanceWrappingPhaseAccumulator();
        pollControllerInputs();
        setNewAndPreviousButtonsPressed();
        done = 0;
        waitForPrevFrameDone();
        frameStartReset();
        D_menu_overlay_800D0370.head = NULL;
        time += dt;
        D_menu_overlay_800D0370.unk08 = (s32)rebuildActiveDisplayObjectList(D_menu_overlay_800D0360);
        setModelViewerObjectTransform(spin);
        updateModelViewerAudioSource(dt, spin, craft);
        VIEW_PUSH(D_menu_overlay_800D00B0[0].unk04->meshdef0);
        setRenderStateFlagByteOne(1);
        setupCameraMatrices(&D_menu_overlay_800D0370);
        initRenderStateArrays();
        D_menu_overlay_800D0370.head = NULL;
        D_menu_overlay_800D0370.unk08 = (s32)rebuildActiveDisplayObjectList(D_menu_overlay_800D0364);
        switch (state) {
        case 0:
            setVec3At0x24(page.mtx, 0.6f, logoY, 4.2f);
            composeRotationMatrixSlot0(page.mtx, -72.0f);
            addVec3At0x24(page.mtx, 0.0f, -0.12f, 0.0f);
            VIEW_PUSH(&page);
            state = 1;
            /* fallthrough */
        case 1:
            logoZ += dt * 10.0f;
            if (logoZ > 140.0f) {
                showLogo = 0;
                state = 2;
                fogNear = 15.0f;
                fogScale = 1.5f;
            }
            if (logoZ > 90.0f) {
                logoY -= dt * speed / 1.65f;
                goto scroll;
            }
            break;
        case 2:
            logoY -= dt * speed / 1.65f;
            if (time > 82.5f) {
                fogScale += dt * 0.5f;
                if (fogScale >= 2.5f) {
                    state = 3;
                    break;
                }
            }
        scroll:
            setVec3At0x24(page.mtx, 0.2f, logoY, 4.2f);
            composeRotationMatrixSlot0(page.mtx, -72.0f);
            addVec3At0x24(page.mtx, 0.0f, -0.12f, 0.0f);
            VIEW_PUSH(&page);
            break;
        case 3:
            fade += dt * 0.25f;
            if (fade > 1.0f) {
                fade = 1.0f;
            }
            spin = quadraticEaseInOut(fade) * 5.0f;
            textY = 150.0f;
            if (spin > 2.1f) {
                textY = 150.0f - (spin - 2.1f) * 128.0f / 2.9f;
            }
            setChildPosFromI16Pair(textElem, -320, textY);
            if (fade == 1.0f) {
                releaseMeshLinkedList((struct UnkMeshListOwner *)&page);
                fogScale = 1.5f;
                state = 4;
                fogNear = 20.0f;
            }
            break;
        case 4:
            timer += dt;
            if (timer > 0.3f && !soundPlayed) {
                bsearchFactor5TableByU16Key(0x25, 0x73, 0x40);
                soundPlayed = 1;
            }
            for (i = 0; i < gPostIntroCrawlNumCraft[craft]; i++) {
                D_menu_overlay_800D0120[i].unk04 += dt / 7.0f;
                mtx = D_menu_overlay_800D0120[i].unk00->meshdef0[0].mtx;
                if (D_menu_overlay_800D0120[i].unk04 > 0.98f) {
                    done = 1;
                }
                t = D_menu_overlay_800D0120[i].unk04;
                if (t < 0.0f) {
                    r = 0.0f;
                } else if (t > 1.0f) {
                    r = 1.0f;
                    /* Dead store (t = r follows), needed to match: with two sets in this arm jump.c does not turn
                       the inner if/else into `r = t; if (t > 1) r = 1;`, so the target's plain if/else layout stays. */
                    t = 1.0f;
                } else {
                    r = t;
                }
                t = r;
                initVec4TripletFromArgs(mtx, 0.0125f, 0.0125f, 0.0125f);
                buildPositionAndCallTransformHelper(D_menu_overlay_800D0120[i].unk74, &D_menu_overlay_800D0120[i].unk80,
                                                    &D_menu_overlay_800D0120[i].unk50, D_menu_overlay_800D0120[i].unk5C,
                                                    4.0f, 0.0125f, t);
                composeRotationMatrixSlot2(mtx, D_menu_overlay_800D0120[i].unk5C[2]);
                composeRotationMatrixSlot0(mtx, D_menu_overlay_800D0120[i].unk5C[0]);
                composeRotationMatrixSlot1(mtx, D_menu_overlay_800D0120[i].unk5C[1]);
                D_menu_overlay_800D0120[i].unk50.x += 0.625f;
                D_menu_overlay_800D0120[i].unk50.y += 1.375f;
                addVec3At0x24(mtx, D_menu_overlay_800D0120[i].unk50.x, D_menu_overlay_800D0120[i].unk50.y,
                              D_menu_overlay_800D0120[i].unk50.z);
                addNpcToVisibilityBucket((struct UnkRenderCtx *)&D_menu_overlay_800D0370, D_menu_overlay_800D0120[i].unk00,
                                         (f32 *)&D_menu_overlay_800D0120[i].unk50,
                                         D_menu_overlay_800D0120[i].unk00->object_entry->afloat_list[2] * 0.0125f);
                vec[0] = 0.0f;
                vec[1] = spin;
                vec[2] = 0.0f;
                updateAnimatedTextureStreaming(D_menu_overlay_800D0120[i].unk8C, vec, 6.0f);
            }
            break;
        }
        if (showLogo == 1) {
            D_menu_overlay_800D00B0[showLogo].pos.z = logoZ;
            lmtx = D_menu_overlay_800D00B0[1].unk04->meshdef0[0].mtx;
            initVec4TripletFromArgs(lmtx, D_menu_overlay_800D00B0[showLogo].scale.x * 0.2f, D_menu_overlay_800D00B0[showLogo].scale.y * 0.2f, D_menu_overlay_800D00B0[showLogo].scale.z * 0.2f);
            composeRotationMatrixSlot0(lmtx, D_menu_overlay_800D00B0[showLogo].rot.x);
            composeRotationMatrixSlot1(lmtx, D_menu_overlay_800D00B0[showLogo].rot.y);
            composeRotationMatrixSlot2(lmtx, D_menu_overlay_800D00B0[showLogo].rot.z);
            addVec3At0x24(lmtx, D_menu_overlay_800D00B0[showLogo].pos.x, D_menu_overlay_800D00B0[showLogo].pos.y, D_menu_overlay_800D00B0[showLogo].pos.z * 0.2f);
            VIEW_PUSH(D_menu_overlay_800D00B0[1].unk04->meshdef0);
        } else {
            if (++counter == 4) {
                releaseMeshAsset(D_menu_overlay_800D00B0[1].unk04);
                D_menu_overlay_800D00B0[1].unk04 = NULL;
            }
            if (counter == 8) {
                setLookupEntryField5ByKey(D_menu_overlay_800D0360, getStructField0xC(textElem), 1);
            }
        }
        setViewStateBytesAndFadeScale(0, 0, 0, fogNear, fogScale);
        setRenderStateFlagByteOne(0);
        setupCameraMatrices(&D_menu_overlay_800D0370);
        drawFrameProfilerBars();
        submitGfxFrame();
        skip = isUnlockBitSet(craft + 1);
        res = 0;
        if (skip) {
            res = (getControllerNewButtonsPressed(ctrl) & 0x9000) != 0;
        }
        skip = res;
        if (accumulateShipThrottleCharge(D_menu_overlay_800D0364, &D_menu_overlay_800D0370, dt)) {
            break;
        }
        if ((skip || done) && !isPlayerShipActive()) {
            queueAudioVoiceCmd(0, 300, D_menu_overlay_800D00A8, 1);
            playSimpleAudioCmd(0, 300, 0xFE);
            updateTextOverlayLookupEntry(D_menu_overlay_800D0364, &D_menu_overlay_800D0370, 16.0f);
        }
    }
    tickMusyXIfActive();
    while (!anyAudioSlotActive()) {
    }
    bufferArbiterProducerScanWait();
    destroyPlayerShipRecord(D_menu_overlay_800D0364, &D_menu_overlay_800D0370);
    decrementTextTextureRefcount(textElem);
    runMusyXTaskWrapper(craft);
    releaseModelViewerModelAssets(craft);
    freeModelViewerMeshChain((struct UnkModelViewer *)&page);
    shutdownModelViewer();
    setUnlockBitAndPersist(craft + 1);
}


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

/* One glyph quad of the text mesh: a face group with a single textured quad face. */
struct UnkGlyphQuad {
    u32 flags;   /* 0x00 */
    u32 stuffed; /* 0x04 */
    u32 tex;     /* 0x08 */
    u16 idx[4];  /* 0x0C */
    u16 uv[8];   /* 0x14 */
}; // size 0x24

struct UnkGlyphFace {
    struct facegroup grp;     /* 0x00 */
    struct UnkGlyphQuad face; /* 0x10 */
    struct rgba color;        /* 0x34 */
}; // size 0x38

/* A text line: a meshdef1 followed by the pointer to its vertex block. */
struct UnkTextMesh {
    struct meshdef1 m;
    f32 (*verts)[3]; /* 0x5C */
}; // size 0x60

struct UnkCrawlNode;
struct UnkCrawlLists;

extern struct UnkGlyphFace *D_menu_overlay_800D0110;
extern u8 gIntroCrawlTextId[];
extern u8 introCrawlYellowColor[4];

void appendNodeToListTail(struct UnkCrawlLists *arg0, struct UnkCrawlNode *arg1);
void appendNodeToListHead(struct UnkCrawlLists *arg0, struct UnkCrawlNode *arg1);

f32 buildModelViewerTextPage(u8 textIdx, struct meshdef0_inner *page) {
    struct {
        u8 spaces[16];
        f32 verts[0x200][3];
    } work;
    u8 centered;
    char *savedP;
    s32 savedFace;
    char *text;
    char *p;
    char *stop;
    struct UnkTextMesh *mesh;
    struct UnkGlyphFace *g;

    void *buf;
    struct UnkGlyphQuad *f;
    f32 x;
    f32 sx;
    f32 sy;
    f32 y;
    f32 w;
    f32 gap;
    u32 nverts;
    u32 vbytes;
    f32 (*v)[3];
    s32 face;
    u16 i;
    u16 j;
    u16 count;
    u8 c;
    u8 nspaces;
    u16 alt;
    u16 tex;
    s32 row;
    s32 col;
    s32 k;
    struct rgba *yellow;

    text = getGameOrFrontText(gIntroCrawlTextId[textIdx]);
    count = 0;
    for (i = 0; i < strlen(text); i++) {
        if (text[i] == '\n') {
            continue;
        }
        if (text[i] != '*') {
            count++;
        }
    }
    D_menu_overlay_800D0110 = rs_malloc(count * sizeof(struct UnkGlyphFace), 0);
    p = text;
    stop = NULL;
    face = 0;
    rs_memset((u8 *)page, 0, sizeof(struct meshdef0_inner));
    y = 0.0f;
    do {
        mesh = rs_malloc(sizeof(struct UnkTextMesh), 0);
    retry:
        mesh->verts = NULL;
        rs_memset((u8 *)mesh, 0, sizeof(struct meshdef1));
        mesh->m.unk0C = 0x60009;
        nspaces = 0;
        nverts = 0;
        vbytes = 0;
        x = 0.0f;
        sx = 1.0f;
        centered = 0;
        savedP = p;
        savedFace = face;
        sy = 1.0f;
        while (TRUE) {
            c = *p++;
            // TODO(revisit): owner-approved dead-code trick (2026-12-03); replace it if the original source shape turns up.
            /* Dead store plus the dead clamp below (every loop resets i before reading it, so gcc deletes the
               clamp), needed to match: the clamp keeps this i = 0 alive until jump2, which is the target's
               `move s0,zero` in the delay slot of the c == '\n' beq (p++ stays before the compare). */
            i = 0;
            if (c == '\n' || c == '\0' || stop == p || (x > 7.7f && c == ' ')) {
                stop = NULL;
                if (nverts != 0) {
                    buf = rs_malloc(vbytes, 0);
                    mesh->m.vertex_pointers[0] = buf;
                    mesh->verts = buf;
                    zmemcpy(buf, (u8 *)work.verts, vbytes);
                }
                mesh->m.vertex_counts[0] = nverts;
                clearStructPair2C30(&mesh->m);
                // TODO(revisit): dead clamp, see the i = 0 above.
                if (i > nverts) {
                    i = nverts;
                }
                if (nverts != 0) {
                    w = ((f32(*)[3])(vbytes + (s32)mesh->verts))[-4][0] +
                        findCharEntryByteByKey(3, 0) * 0.015625f * sx;
                    if (centered) {
                        gap = (8.7f - w) * 0.5f;
                        for (i = 0; i < nverts; i++) {
                            mesh->verts[i][0] += gap;
                        }
                    } else {
                        gap = (8.7f - w) / nspaces;
                        if (gap < -0.1f) {
                            stop = p - 2;
                            rs_free(mesh->verts);
                            while (*stop != ' ') {
                                stop--;
                            }
                            p = savedP;
                            face = savedFace;
                            stop++;
                            goto retry;
                        }
                        if (c != '\n' && c != '\0') {
                            for (i = 0; i < nspaces; i++) {
                                for (j = work.spaces[i]; j < nverts; j++) {
                                    mesh->verts[j][0] += gap;
                                }
                            }
                        }
                    }
                    for (i = 0; i < nverts; i++) {
                        mesh->verts[i][0] -= 4.35f;
                    }
                }
                appendNodeToListHead((struct UnkCrawlLists *)page, (struct UnkCrawlNode *)mesh);
                y += 1.2f;
                break;
            }
            switch (c) {
            case ' ':
                work.spaces[nspaces++] = nverts;
                x += 0.28f;
                break;
            case '*':
                centered = 1;
                break;
            case '{':
                sx = 1.2f;
                sy = 1.8f;
                x = 0.10000002384185791f; /* (1.2f - 1.0f) / 2 */
                break;
            case '}':
                sx = 0.86956524848937988f;  /* 1 / 1.15 */
                sy = 0.76923078298568726f;  /* 1 / 1.3 */
                x = -0.065217375755310059f; /* (sx - 1.0f) / 2 */
                break;
            default:
                yellow = (struct rgba *)introCrawlYellowColor;
                alt = findCharEntryAltValueByKey(3, c);
                tex = findCharEntryValueByKey(3, c);
                if (alt != 0xFFFF) {
                    tex = alt;
                }
                g = (struct UnkGlyphFace *)(face * 0x38 + (u32)D_menu_overlay_800D0110); /* integer add: index first in the addu */
                g->grp.prev_facegroup = NULL;
                g->grp.next_facegroup = NULL;
                f = &g->face;
                g->grp.face_offset = (struct face *)f;
                g->grp.face_count = 1;
                f->flags = 0xC;
                f->stuffed = 0x0A0C9005;
                f->tex = 0;
                f->flags |= 0x82;
                f->tex = tex << 16;
                f->idx[0] = nverts;
                f->idx[1] = nverts + 1;
                f->idx[2] = nverts + 3;
                f->idx[3] = nverts + 2;
                f->uv[6] = 0;
                f->uv[3] = 0;
                f->uv[1] = 0;
                f->uv[0] = 0;
                f->uv[7] = 0xFC0;
                f->uv[5] = 0xFC0;
                f->uv[4] = 0xFC0;
                f->uv[2] = 0xFC0;
                g->color = *yellow;
                v = (f32(*)[3])(vbytes + (s32)&work);
                v = (f32(*)[3])((u8 *)v + 16);
                k = 0;
                for (row = 0; row < 2; row++) {
                    for (col = 0; col < 2; col++) {
                        v[k][0] = sx * (col + -0.5f) + x;
                        v[k][1] = sy * (row + -0.5f) + y;
                        v[k][2] = 0.0f;
                        k++;
                    }
                }
                appendNodeToListTail((struct UnkCrawlLists *)mesh,
                                     (struct UnkCrawlNode *)&D_menu_overlay_800D0110[face]);
                vbytes += 0x30;
                nverts += 4;
                face++;
                x += findCharEntryByteByKey(3, c) * 0.015625f * sx;
                break;
            }
        }
    } while (c != '\0');
    page->two_floats[0] = 0.0f;
    clearVec4QuadStruct(page->mtx);
    return y;
}



/* Same body as setModelViewerObjectTransform below, which is defined too late to be inlined here. */
static inline f32 *setModelViewerObjectTransformInline(f32 y) {
    initVec4TripletFromArgs(D_menu_overlay_800CFFB0, 0.625f, 0.625f, 1.0f);
    addVec3At0x24(D_menu_overlay_800CFFB0, 0.0f, y, 0.0f);
    mat3x3InverseInto(D_menu_overlay_800D039C, D_menu_overlay_800CFFB0);
    return &D_menu_overlay_800CFFB0[0][0];
}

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
    /* Original game bug, kept to match. The original does not test this: with a craft count of zero it reads the matrix through the NULL m.
     * The target (beqz at 800CAEC4 with m = 0 in the delay slot, branching to the reads at 800CB23C) has the same
     * path. The counts in gPostIntroCrawlNumCraft are all non-zero. */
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

extern f32 D_menu_overlay_800CD508;
extern struct Struct3f D_menu_overlay_800D0010;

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


void loadModelViewerModels(u8 craft) {
    char name[0x40];
    f32 color[3];
    struct UnkModelViewerModel *m;
    struct UnkModelViewerModel *logo;
    struct UnkModelViewerDatXform *x;
    f32 (*mtx)[3];
    u16 i;

    D_menu_overlay_800D00B0[0].unk00 = "+starwars";
    D_menu_overlay_800D00B0[1].unk00 = "-starwars_logo";
    for (i = 0; i < 2; i++) {
        m = &D_menu_overlay_800D00B0[i];
        m->unk04 = walkMeshdef0List(extractTextBeforeFmtChar(m->unk00));
        if (i == 1) {
            color[0] = introCrawlYellowColor[0] * 0.00390625f;
            color[1] = introCrawlYellowColor[1] * 0.00390625f;
            color[2] = introCrawlYellowColor[2] * 0.00390625f;
            logo = &D_menu_overlay_800D00B0[1]; // needed to match: hoisted into s8 as base + 0x30
            applyMeshdef1AnimColors(logo->unk04->object_entry->meshdef0->inner.meshdef1_pointer,
                                    color);
        }
        x = getDatItemByName(D_menu_overlay_800D03CC, m->unk00 + 1);
        m->unk08 = x;
        m->pos = x->pos;
        m->rot = x->rot;
        m->scale = x->scale;
        mtx = m->unk04->meshdef0[0].mtx;
        initVec4TripletFromArgs(mtx, m->scale.x, m->scale.y, m->scale.z);
        composeRotationMatrixSlot0(mtx, m->rot.x);
        composeRotationMatrixSlot1(mtx, m->rot.y);
        composeRotationMatrixSlot2(mtx, m->rot.z);
        addVec3At0x24(mtx, m->pos.x, m->pos.y, m->pos.z);
    }
    applyFlagsToMeshTreeOrList((struct UnkMeshTree *)D_menu_overlay_800D00B0[0].unk04, NULL, 0x60000, 0);
    applyFlagsToMeshTreeOrList((struct UnkMeshTree *)D_menu_overlay_800D00B0[1].unk04, NULL, 0x60000, 0);
    for (i = 0; i < 4; i++) {
        if (gPostIntroCrawlHobFiles[craft][i] == NULL) {
            break;
        }
        load_hmt_and_hob(gPostIntroCrawlHobFiles[craft][i], NULL, 1, 0x10000);
    }
    for (i = 0; i < gPostIntroCrawlNumCraft[craft]; i++) {
        D_menu_overlay_800D0120[i].unk00 = walkMeshdef0List(gPostIntroCrawlCraftObjectNames[craft][i]);
        D_menu_overlay_800D0120[i].unk00->unk04 = (void *)D_menu_overlay_800CD4FC;
        D_menu_overlay_800D0120[i].unk04 = i * -0.05f;
        D_menu_overlay_800D0120[i].unk8C = allocAndSetupModelInstance(D_menu_overlay_800D0120[i].unk00);
        sprintf(name, "route_%d", i % 3);
        x = findDatItemInTableByName(D_menu_overlay_800D03CC, D_menu_overlay_800D0120[i].unk74, name);
        D_menu_overlay_800D0120[i].unk80 = x->pos;
        setupActorAnchorTransformType1(D_menu_overlay_800D0120[i].unk74, &D_menu_overlay_800D0120[i].unk80,
                                       &D_menu_overlay_800D0120[i].unk50,
                                       (struct UnkAnchorTransform *)D_menu_overlay_800D0120[i].unk5C, 0.0f);
        D_menu_overlay_800D0120[i].unk68.x = 0.0f;
        D_menu_overlay_800D0120[i].unk68.y = 0.0f;
        D_menu_overlay_800D0120[i].unk68.z = 0.0f;
    }
}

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

void runMusyXTaskWrapper(u8 craft) {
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
