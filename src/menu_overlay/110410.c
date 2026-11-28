#include "common.h"

#include "PR/ultratypes.h"
#include "game_settings.h"
#include "secondary_weapons.h"
#include "textures.h"

#include "main/1D000.h"
#include "main/1EE30.h"
#include "main/55AF0.h"
#include "main/61FC0.h"
#include "main/562A0.h"
#include "main/64EA0.h"
#include "main/66660.h"
#include "main/67690.h"
#include "main/6C310.h"
#include "main/84830.h"
// the header declares extractTextBeforeFmtChar as returning void; it returns the buffer (see menu_overlay/115E00.c)
#define extractTextBeforeFmtChar extractTextBeforeFmtChar_hdr
#include "menu_overlay/110410.h"
#undef extractTextBeforeFmtChar
#include "menu_overlay/1197D0.h"
#include "menu_overlay/12CA40.h"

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
void *mallocVoiceLineStruct(void *, f32, s32);
void setVoiceLineLoopFlag(void *);
void advancePlayerAnimationPhase(s32, f32, f32);

struct HangarModelLink {
    struct HangarModelLink *next;
    struct HangarModelLink *prev;
};

struct HangarModel {
    u8 *unk0;
    u8 pad04[8];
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
    f32 x, y, z;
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
    f32 rotX;              // 0x18
    f32 rotY;              // 0x1C
    f32 rotZ;              // 0x20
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
u8 projectModelBoundsToScreen(void *, void *, void *, void *, s32, s32);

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

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/110410", D_menu_overlay_800A5130);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/110410", strMenuEDread);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/110410", D_menu_overlay_800A514C);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/110410", strMenuECalamari);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/110410", strMenuEBacta);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/110410", strMenuEVolcano);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/110410", strMenuEChandrila);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/110410", strMenuEResearch);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/110410", strMenuETaloraan);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/110410", strMenuEKessel);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/110410", strMenuEKile);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/110410", strMenuECon);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/110410", strMenuEJade);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/110410", strMenuEKasan);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/110410", strMenuECorellia);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/110410", strMenuEChorax);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/110410", strMenuEBarkesh);

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/110410", strMenuETatooine);

INCLUDE_ASM("asm/nonmatchings/menu_overlay/110410", hangarInitialize);

s32 pollControllerInputs(void);
void setNewAndPreviousButtonsPressed(void);
s32 waitForPrevFrameDone(void);
s32 frameStartReset(void);
u8 tickMultiPartVoiceLine(void *, f32);
void tickWrappingTimerAccumulatorList(f32);
void setupCameraMatrices(void *);
s32 initRenderStateArrays(void);
s32 drawFrameProfilerBars(void);
s32 submitGfxFrame(void);
void updateTextOverlayLookupEntry(struct some_ui_list_root *, void *, f32);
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
    setupCameraMatrices(&HANGAR_DRAW_LIST);
    initRenderStateArrays();
    HANGAR_DRAW_LIST.head = NULL;
    HANGAR_DRAW_LIST.unk8 = rebuildActiveDisplayObjectList(D_menu_overlay_800CD668);
    hangarTickCameraOrbit();
    for (i = 0; i < D_menu_overlay_800CDA42; i++) {
        if ((gHangarBayDescriptorArrayPtr[i].flags.w & 0x08060000) == 0x20000) {
            loadCutsceneAssetsByIndex(i);
        }
    }
    setupCameraMatrices(&HANGAR_DRAW_LIST);
    drawFrameProfilerBars();
    submitGfxFrame();
    if ((getControllerNewButtonsPressed(gAvailableCraftBitsForLevel) & 0x4000) && !(u8)isPlayerShipActive()) {
        playSimpleAudioCmd(0, 0x190, 0xFD);
        playSimpleAudioCmd(0, 0x190, 0xFE);
        D_menu_overlay_800CD6D4 = 0xFFFFFE;
        if (D_menu_overlay_800CDA18 != NULL) {
            setVoiceLineLoopFlag(D_menu_overlay_800CDA18);
        }
        updateTextOverlayLookupEntry(D_menu_overlay_800CD668, &HANGAR_DRAW_LIST, 24.0f);
    }
    if ((u8)accumulateShipThrottleCharge(D_menu_overlay_800CD668, &HANGAR_DRAW_LIST, D_menu_overlay_800CD604)) {
        return D_menu_overlay_800CD6D4;
    }
    return 0xFFFFFF;
}

void setByteAcrossEntryList(struct UnkByteList *, u8);
u8 transformVec3ToNpcLocalWithScale(void *, s32, struct HangarVec3 *, f32, void *);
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
        if (D_menu_overlay_800CDA20[i] != pos.y) {
            setByteAcrossEntryList(&gHangarBayDescriptorArrayPtr[bay].entries, ((pos.y - 26.0f) / 3.3500004f) * 128.0f + 130.0f);
            D_menu_overlay_800CDA20[i] = pos.y;
        }
        sx = D_menu_overlay_800CC52C[i][0];
        sz = D_menu_overlay_800CC52C[i][2];
        pos.y = 29.35f;
        initVec4TripletFromArgs(node->mtx, sx, 1.0f, sz);
        composeRotationMatrixSlot2(node->mtx, -gHangarBayDescriptorArrayPtr[bay].rotZ);
        composeRotationMatrixSlot1(node->mtx, gHangarBayDescriptorArrayPtr[bay].rotY + 180.0f);
        addVec3At0x24(node->mtx, pos.x, pos.y, pos.z);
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
            composeRotationMatrixSlot0(desc->node.mtx, gHangarBayDescriptorArrayPtr[i].rotX);
            composeRotationMatrixSlot1(desc->node.mtx, gHangarBayDescriptorArrayPtr[i].rotY);
            composeRotationMatrixSlot2(desc->node.mtx, gHangarBayDescriptorArrayPtr[i].rotZ);
            addVec3At0x24(desc->node.mtx, pos.x, 29.35f, pos.z);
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

INCLUDE_ASM("asm/nonmatchings/menu_overlay/110410", updateHangarBayScene);

void buildPositionAndCallTransformHelper(void *, void *, void *, void *, f32, f32, f32);
s32 mostlyMusyxFlagGatedHelper(void *);
void setupActorAnchorTransformType1(void *, void *, void *, void *, f32);
f32 sinf(f32);
s32 updateActive3DAudioSource(void *, f32 *, f32 *, u8);
void updateAnimatedTextureStreaming(s32, void *, f32);
extern f32 D_menu_overlay_800CC3E8;
extern u8 D_menu_overlay_800CC3EC[];
extern f32 D_menu_overlay_800CD70C;
extern u16 D_menu_overlay_800CDA48;
extern u16 D_menu_overlay_800CDA52;
extern u16 D_menu_overlay_800CDA56;
extern u8 gHangarCurrentBayCraft;

static inline void hangarSubVec3(struct HangarVec3 *out, struct HangarVec3 *a, struct HangarVec3 *b) {
    out->x = a->x - b->x;
    out->y = a->y - b->y;
    out->z = a->z - b->z;
}

#define BAY(i) gHangarBayDescriptorArrayPtr[i]

static inline void hangarUpdateBayAudio(struct HangarBayDescriptor *d) {
    hangarSubVec3(&d->vel, &d->pos, &d->prevPos);
    updateActive3DAudioSource(d->audio, &d->pos.x, &d->vel.x, d->unk273);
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
                    setupActorAnchorTransformType1(BAY(i).anchor, BAY(i).unk8 + 0x10, &BAY(i).pos, &BAY(i).rotX, t);
                }
                { struct HangarBayDescriptor *d1 = &gHangarBayDescriptorArrayPtr[i];
                buildPositionAndCallTransformHelper(d1->anchor, d1->unk8 + 0x10, &d1->pos, &d1->rotX, d1->unk224,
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
            composeRotationMatrixSlot2((void *)BAY(i).model->unk28, BAY(i).rotZ);
            composeRotationMatrixSlot0((void *)BAY(i).model->unk28, BAY(i).rotX);
            composeRotationMatrixSlot1((void *)BAY(i).model->unk28, BAY(i).rotY);
        } else {
            if (i == D_menu_overlay_800CDA48) {
                struct HangarBayDescriptor *d2 = &BAY(i);
                d2->pos.x += 2.0f * ((d2->direction != 0) ? -D_menu_overlay_800CD604 : D_menu_overlay_800CD604);
                if (((BAY(i).pos.x < -14.0f) && (BAY(i).direction != 0)) ||
                    ((BAY(i).pos.x > 14.0f) && (BAY(i).direction == 0))) {
                    BAY(i).direction = ~BAY(i).direction;
                }
            } else if ((i == D_menu_overlay_800CDA4A) || (i == D_menu_overlay_800CDA4C)) {
                BAY(i).pos.x -= D_menu_overlay_800CD604 / 1.2717f;
                if (BAY(i).pos.x < -50.0f) {
                    BAY(i).pos.x = 50.0f;
                }
            }
            composeRotationMatrixSlot0((void *)BAY(i).model->unk28, BAY(i).rotX);
            composeRotationMatrixSlot1((void *)BAY(i).model->unk28, BAY(i).rotY);
            composeRotationMatrixSlot2((void *)BAY(i).model->unk28, BAY(i).rotZ);
        }
        addVec3At0x24((void *)BAY(i).model->unk28, BAY(i).pos.x, BAY(i).pos.y, BAY(i).pos.z);
        if (BAY(i).flags.h & 1) {
            if (BAY(i).flags.h & 0x200) {
                updateAnimatedTextureStreaming(BAY(i).unk20C, D_menu_overlay_800CC3EC,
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

INCLUDE_RODATA("asm/nonmatchings/menu_overlay/110410", D_menu_overlay_800A5804);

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

s32 clearStructPair2C30(void *);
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
    clearStructPair2C30(&hob->unk4C);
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

// Same code as composeInterpolatedNodeMatricesAlt in cinematic_overlay/1381D0.c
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
s32 startPlayerSlotAnimationChannelExt(s32, char *, s32, s32, s32, s32);

void hangarSetSecondaryWeaponDisplay(u8 arg0, u8 arg1) {
    char *str = hangarGenerateSecondaryWeaponString(arg0, arg1);

    D_menu_overlay_800CDA7C = startPlayerSlotAnimationChannelExt(2, str, 0x10, 1, -0x100, 0x97);
    setPlayerSlotEntryRGB(2, 1, &hangarWhiteColor);
    setPlayerSlotEntryRGB(2, 2, &hangarWhiteColor);
    D_menu_overlay_800CDA80 = arg1;
}

void startPlayerSlotAnimationChannel(s32, char *);

void hangarUpdateSecWeaponIfChanged(u8 arg0, u8 arg1, f32 arg2) {
    if (arg1 != D_menu_overlay_800CDA80) {
        startPlayerSlotAnimationChannel(D_menu_overlay_800CDA7C, hangarGenerateSecondaryWeaponString(arg0, arg1));
        D_menu_overlay_800CDA80 = arg1;
    }
    advancePlayerAnimationPhase(D_menu_overlay_800CDA7C, D_menu_overlay_800CD6DC, arg2);
}

INCLUDE_ASM("asm/nonmatchings/menu_overlay/110410", fake_func_800AEC54);
