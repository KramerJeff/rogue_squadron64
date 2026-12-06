#include "common.h"

#include "PR/gu.h"

#include "game_settings.h"
#include "levels.h"
#include "mission_state.h"
#include "player.h"
#include "secondary_weapons.h"

#include "main/bss_80130B10.h"
#include "main/bss_80130BD0.h"

#include "main/main_heap.h"
#include "main/random_numbers.h"
#include "main/asset_dma_manifest.h"
#include "main/string_utils.h"
#include "main/display_list_builder.h"
#include "main/math_vec_trig.h"
#include "main/npc_slots.h"
#include "main/resource_tracking.h"
#include "main/asset_subchunk_loading.h"
#include "main/text_files.h"
#include "main/mesh_objects.h"
#include "main/matrix_frame_math.h"
#include "main/speech_playback.h"
#include "main/level_config.h"
#include "main/craft_npc_spawning.h"
#include "main/game_settings_save.h"
#include "main/musyx_synth.h"
#include "mission_overlay/player_hud_tracking.h"
#include "mission_overlay/mission_flow.h"
#include "mission_overlay/hud_and_pause_menu.h"
#include "mission_overlay/radar_display.h"
#include "mission_overlay/hud_targeting.h"

u16 D_mission_overlay_8010BFD0;
u16 bss_pad0_0C0390;
u32 bss_pad1_0C0390;
struct rgba D_mission_overlay_8010BFD8;
f32 D_mission_overlay_8010BFDC;

// Interim Data externs
// One table of 6 entries at 0x80109CFC; updateHudHealthIndicator blends entry [n] into [n + 1]:
//   [0]     advanced shield (blends into [1], full-health green)
//   [1..3]  standard health, indexed by (1 - health) * 4, so [1 + 0..2] (reads up to [4])
//   [3]     critical health (health < 0.25; reads [3] and [4])
// The symbol files still split it into advancedShieldColors (0x8), standardHealthColors (0x10) and
// criticalHealthColors (0x18), so the latter two are offsets into this array.
extern struct healthIndicatorColors advancedShieldColors[6];
extern u8 missionObjectiveTextIds[0x14][4];

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/hud_and_pause_menu", D_mission_overlay_800A6250);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/hud_and_pause_menu", D_mission_overlay_800A6260);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/hud_and_pause_menu", D_mission_overlay_800A626C);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/hud_and_pause_menu", D_mission_overlay_800A627C);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/hud_and_pause_menu", D_mission_overlay_800A628C);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/hud_and_pause_menu", D_mission_overlay_800A6298);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/hud_and_pause_menu", D_mission_overlay_800A62A4);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/hud_and_pause_menu", D_mission_overlay_800A62B0);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/hud_and_pause_menu", D_mission_overlay_800A62BC);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/hud_and_pause_menu", D_mission_overlay_800A62C8);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/hud_and_pause_menu", D_mission_overlay_800A62D0);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/hud_and_pause_menu", D_mission_overlay_800A62D8);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/hud_and_pause_menu", D_mission_overlay_800A62E0);

void updateHudHealthIndicator(struct func_800C0084_type *arg0, f32 arg1) {
    f32 temp_fa0;
    f32 temp_fv0;
    f32 temp_fv1;
    f32 var_fs0;
    f32 flashPhase;
    f32 flashPulse;
    s32 temp_ft2;
    struct healthIndicatorColors *var_a1;

    temp_fv0 = getPlayerHealthPercentage(arg0->unk234);
    if (temp_fv0 < 0.25f) {
        var_fs0 = (0.25f - temp_fv0) * 4.0f;
        var_a1 = &advancedShieldColors[3];
    } else {
        temp_fv1 = gPlayers[arg0->unk234].inner.advancedShieldTimer;
        if (temp_fv1 > 0.0f) {
            var_a1 = &advancedShieldColors[0];
            arg0->playerHealthPercentage = temp_fv0;
            var_fs0 = 1.0f - temp_fv1;
        } else {
            var_fs0 = (1.0f - temp_fv0) * 4.0f;
            temp_ft2 = (s32) var_fs0;
            var_a1 = &advancedShieldColors[1 + temp_ft2];
            var_fs0 -= (f32) temp_ft2;
        }
    }
    if (temp_fv0 < arg0->playerHealthPercentage) {
        arg0->unk23C = 1.0f;
    }
    arg0->playerHealthPercentage = temp_fv0;
    arg0->upperHealthIndicatorColor.r = var_a1->upper.r + ((var_a1[1].upper.r - var_a1->upper.r) * var_fs0);
    arg0->upperHealthIndicatorColor.g = var_a1->upper.g + ((var_a1[1].upper.g - var_a1->upper.g) * var_fs0);
    arg0->upperHealthIndicatorColor.b = var_a1->upper.b + ((var_a1[1].upper.b - var_a1->upper.b) * var_fs0);
    arg0->upperHealthIndicatorColor.a = 0xB9;
    arg0->lowerHealthIndicatorColor.r = var_a1->lower.r + ((var_a1[1].lower.r - var_a1->lower.r) * var_fs0);
    arg0->lowerHealthIndicatorColor.g = var_a1->lower.g + ((var_a1[1].lower.g - var_a1->lower.g) * var_fs0);
    arg0->lowerHealthIndicatorColor.b = var_a1->lower.b + ((var_a1[1].lower.b - var_a1->lower.b) * var_fs0);
    arg0->lowerHealthIndicatorColor.a = 0x5C;
    if (temp_fv0 < 0.25f) {
        temp_fa0 = (cosf(2.0f * (arg0->unk238 * 3.1415927f)) + 1.0f) * 0.5f;
        arg0->upperHealthIndicatorColor.a *= temp_fa0;
        var_fs0 = (2.0f * var_fs0) * arg1;
        arg0->unk238 += (var_fs0) + arg1;
    }
    if (arg0->unk23C > 0.0f) {
        var_fs0 = (sinf((2.0f * (2.0f * arg0->unk23C * 3.1415927f)) - 1.5707964f) + 1.0f) * 0.5f;
        arg0->upperHealthIndicatorColor.r += (0xFF - arg0->upperHealthIndicatorColor.r) * var_fs0;
        arg0->upperHealthIndicatorColor.g += (0xFF - arg0->upperHealthIndicatorColor.g) * var_fs0;
        arg0->upperHealthIndicatorColor.b += (0xFF - arg0->upperHealthIndicatorColor.b) * var_fs0;
        flashPhase = (2.0f * arg0->unk23C);
        flashPulse = (cosf(2.0f * (flashPhase * 3.1415927f)) + 1.0f);
        arg0->upperHealthIndicatorColor.a *= (flashPulse * 0.5f);
        arg0->unk23C -= arg1;
        if (arg0->unk23C < 0.0f) {
            arg0->unk23C = 0.0f;
        }
    }
}

void setHudSecondaryWeaponInfo(struct func_800C0084_type *arg0) {
    u8 secondaryWeaponLevel;
    u8 secondaryWeaponType;

    switch (gMissionState.secondaryWeapon) {
    case SECONDARY_WEAPON_MISSLES:
        secondaryWeaponType  = SECONDARY_WEAPON_TYPE_MISSLE;
        secondaryWeaponLevel = (gGameSettings.unlockAndSettingsFlags[0] >> GAME_SETTINGS_ADVANCED_MISSILES) & 1;
        break;
    case SECONDARY_WEAPON_SEEKER_MISSILES:
        secondaryWeaponType  = SECONDARY_WEAPON_TYPE_MISSLE;
        secondaryWeaponLevel = SECONDARY_WEAPON_LEVEL_SEEKER;
        break;
    case SECONDARY_WEAPON_CLUSTER_MISSILES:
        secondaryWeaponType  = SECONDARY_WEAPON_TYPE_CLUSTER_MISSLE;
        secondaryWeaponLevel = (gGameSettings.unlockAndSettingsFlags[0] >> GAME_SETTINGS_SEEKER_CLUSTER_MISSILES) & 1;
        break;
    case SECONDARY_WEAPON_SEEKER_CLUSTER_MISSILES:
        secondaryWeaponType  = SECONDARY_WEAPON_TYPE_CLUSTER_MISSLE;
        secondaryWeaponLevel = SECONDARY_WEAPON_LEVEL_SEEKER;
        break;
    case SECONDARY_WEAPON_PROTON_TORPEDOS:
        secondaryWeaponType = SECONDARY_WEAPON_TYPE_TORPEDO;
        if (!ADVANCED_TORPEDOS_UNLOCKED) {
            secondaryWeaponLevel = ((gGameSettings.unlockAndSettingsFlags[0] & GAME_SETTING_MASK(GAME_SETTINGS_SEEKER_TORPEDOS)) != 0) * 2;
        } else {
            secondaryWeaponLevel = SECONDARY_WEAPON_LEVEL_ADVANCED;
        }
        break;
    case SECONDARY_WEAPON_SEEKER_TORPEDOS:
        secondaryWeaponType  = SECONDARY_WEAPON_TYPE_TORPEDO;
        secondaryWeaponLevel = SECONDARY_WEAPON_LEVEL_SEEKER;
        break;
    case SECONDARY_WEAPON_BOMBS:
        secondaryWeaponType  = SECONDARY_WEAPON_TYPE_BOMB;
        secondaryWeaponLevel = (gGameSettings.unlockAndSettingsFlags[0] >> GAME_SETTINGS_ADVANCED_BOMBS) & 1;
        break;
    default:
        secondaryWeaponType  = SECONDARY_WEAPON_TYPE_MISSLE;
        secondaryWeaponLevel = SECONDARY_WEAPON_LEVEL_NORMAL;
        break;
    }
    arg0->secondaryWeaponType  = secondaryWeaponType;
    arg0->secondaryWeaponLevel = secondaryWeaponLevel;
}

typedef struct {
    s16 x;
    s16 y;
    s16 z;
    s16 w;
} HudPt;

void findHudElementExtremes(u8 *out, u8 **objp, s32 flag) {
    HudPt *base;
    u32 idx;
    u32 i;
    s32 f;

    *(s32 *)(*objp + 0xC) &= ~8;
    *(s32 *)(*objp + 0xC) |= 0x20000;
    *(s32 *)(out + 0x20) = 0xC;
    *(s32 *)(out + 0x24) = 0x0A0C9005;
    *(s32 *)(out + 0x28) = 0;
    base = *(HudPt **)(*objp + 0x24);

    idx = 0;
    for (i = 1; i < 4; i++) {
        if (base[i].x <= base[idx].x && base[i].y <= base[idx].y) {
            idx = i;
        }
    }
    *(u16 *)(out + 0x2C) = idx;

    idx = 0;
    for (i = 1; i < 4; i++) {
        if (base[i].x >= base[idx].x && base[i].y <= base[idx].y) {
            idx = i;
        }
    }
    *(u16 *)(out + 0x2E) = idx;

    idx = 0;
    for (i = 1; i < 4; i++) {
        if (base[i].x >= base[idx].x && base[i].y >= base[idx].y) {
            idx = i;
        }
    }
    *(u16 *)(out + 0x30) = idx;

    idx = 0;
    for (i = 1; i < 4; i++) {
        if (base[i].x <= base[idx].x && base[i].y >= base[idx].y) {
            idx = i;
        }
    }
    f = *(s32 *)(out + 0x20);
    *(u16 *)(out + 0x32) = idx;
    *(u16 *)(out + 0x34) = 0;
    *(u16 *)(out + 0x36) = 0;
    *(u16 *)(out + 0x38) = 0x1000;
    *(u16 *)(out + 0x3A) = 0;
    *(u16 *)(out + 0x3C) = 0x1000;
    *(u16 *)(out + 0x3E) = 0x1000;
    *(u16 *)(out + 0x40) = 0;
    *(u16 *)(out + 0x42) = 0x1000;
    *(s32 *)(out + 0x20) = f | 0x180;
    if (flag & 0xFF) {
        *(s32 *)(out + 0x20) = f | 0x182;
    }
    *(u8 **)(*(u8 **)(*objp + 0x20) + 8) = out + 0x20;
}


/*
 * A HUD text/sprite element (hud.h's struct ui_element, 0x30 bytes). The menu code links them through 0x00 as the
 * forward link and 0x04 as the back link, the reverse of hud.h's prev/next names, so this view names them by use.
 */
struct PauseMenuElem {
    /* 0x00 */ struct PauseMenuElem *next;
    /* 0x04 */ struct PauseMenuElem *prev;
    /* 0x08 */ u16 count;
    /* 0x0A */ u16 unk0A;
    /* 0x0C */ u16 *texIds;
    /* 0x10 */ struct xy_offset *xy;
    /* 0x14 */ u32 flags;
    /* 0x18 */ f32 xpos;
    /* 0x1C */ f32 ypos;
    /* 0x20 */ f32 zpos;
    /* 0x24 */ f32 xscale;
    /* 0x28 */ f32 yscale;
    /* 0x2C */ struct rgba rgba;
}; // size = 0x30

/* Render context handed to handleHUD (message 4) and on to the pause menu. */
struct PauseRenderTarget {
    /* 0x00 */ u8 pad00[4];
    /* 0x04 */ void *unk04;
    /* 0x08 */ struct PauseMenuElem *uiHead;
    /* 0x0C */ u8 pad0C[4];
    /* 0x10 */ s32 width;
    /* 0x14 */ s32 height;
    /* 0x18 */ u8 pad18[0xC];
    /* 0x24 */ f32 depth;
};

struct PauseRenderCtx {
    /* 0x00 */ struct PauseRenderTarget *ui;
    /* 0x04 */ u8 pad04[8];
    /* 0x0C */ struct meshdef0_inner **meshList;
    /* 0x10 */ struct meshdef0_inner **overlayList;
};

/* One of the seven cockpit display parts (HUD + 0xD84, stride 0x48); see findHudElementExtremes. */
struct UnkRenderTargetObject {
    u8 pad00[0x20];
    u32 unk20;
    u8 pad24[4];
    s32 unk28;
    u8 pad2C[0x18];
    struct rgba unk44;
};

/*
 * The HUD object (hud.h's struct func_800C0084_type, 0xF80 bytes), as handleHUD uses it. Several hud.h fields have
 * the wrong type or are buried in rest01/rest02, so this is a local view with hud.h's names where they agree.
 */
struct HudState {
    /* 0x000 */ u16 texIds[0xC];
    /* 0x018 */ u16 fontTexIds[0x10];
    /* 0x038 */ u16 barTexIds[2]; // ov_wb, ov_wp
    /* 0x03C */ struct PauseMenuElem elems[9];
    /* 0x1EC */ struct xy_offset countXy[2];
    /* 0x1F4 */ struct xy_offset radarXy[4];
    /* 0x204 */ struct rgba colors[9];
    /* 0x228 */ u16 livesCountTimer;
    /* 0x22A */ u16 unk22A;
    /* 0x22C */ struct meshdef0_inner *radarMesh;
    /* 0x230 */ struct Radar *radar;
    /* 0x234 */ s32 player;
    /* 0x238 */ f32 unk238;
    /* 0x23C */ f32 unk23C;
    /* 0x240 */ f32 playerHealthPercentage;
    /* 0x244 */ f32 unk244;
    /* 0x248 */ f32 fadeRate;
    /* 0x24C */ f32 fade;
    /* 0x250 */ struct D_main_bss_801394E8_type *medal;
    /* 0x254 */ void *medalModel;
    /* 0x258 */ u8 dimState;
    /* 0x259 */ u8 pad259[0xD84 - 0x259];
    /* 0xD84 */ struct UnkRenderTargetObject cockpit[7];
    /* 0xF7C */ u8 hasCockpit;
    /* 0xF7D */ u8 secondaryWeaponType;
    /* 0xF7E */ u8 secondaryWeaponLevel;
    /* 0xF7F */ u8 unkF7F;
}; // size = 0xF80

struct HudCamState {
    /* 0x0 */ u8 pad0[4];
    /* 0x4 */ u16 mode;
};

extern struct HudCamState *D_main_bss_80138D1C;
extern u32 D_main_bss_80130B4C; /* gGameSettings.unlockAndSettingsFlags[0] */
extern s32 D_main_bss_80130B50; /* gGameSettings.unlockAndSettingsFlags[1] */
extern s16 D_main_bss_80137D00;
// D_main_bss_80139560[11] (the NPC slot pool, see symbol_files). Read as an array element: as a plain scalar the
// load is scheduled above the preceding texture-id store.
extern u16 D_main_bss_80139576[];
extern char *gPlayerCraftAssetPaths[];
extern char *gSecondaryWeaponAssetPaths[];
extern struct rgba secondaryWeaponRingColors[];
extern struct rgba secondaryWeaponSymbolColors[];
void *findNamedEntryInCurrentObject(char *);
struct D_main_bss_801394E8_type *walkMeshdef0List(u8 *);
void *findModelChildNodeByName(void *, char *);
struct Radar *initializeRadar(struct meshdef0_inner **outMesh, Mat4x3 **outMtx);
void renderRadarMinimap(struct Radar *radar);
void loadSpriteSheetTextureFrames(char *assetName, char *prefix, u16 frameHeight, u16 *out, s32 maxFrames, s32 flags);
struct PauseScreenHud;
void initOrUpdatePauseScreenDim(struct PauseScreenHud *s, f32 dt);
void runPauseMenuStateMachine(struct PauseRenderCtx *ctx, struct PauseScreenHud *s);
int sprintf(char *, const char *, ...);

/*
 * handleHUD expands setRenderObjectTargetOrClear and probeNumberedAssetFilename (defined at the end of the file)
 * inline. These are the same bodies as static inline copies, since gcc can only inline a function defined before
 * the call. (Making the originals `inline` here instead would move their out-of-line copies after
 * fake_func_800C41AC.)
 */
static inline void setRenderObjectTargetOrClearInline(struct UnkRenderTargetObject *arg0, u16 arg1,
                                                      struct rgba *arg2) {
    if (arg1 != 0xFFFF) {
        arg0->unk28 = arg1 << 16;
        arg0->unk20 &= ~0x100;
        arg0->unk44 = *arg2;
    } else {
        arg0->unk20 |= 0x100;
    }
}

static inline s32 probeNumberedAssetFilenameInline(char *arg0, char *arg1, s32 arg2) {
    s32 var_a0;
    char *var_s0;
    char temp_s2;

    if (arg1 != NULL) {
        rs_strcpy(arg0, arg1);
    }
    var_a0 = 0;
    var_s0 = arg0;
    for (; arg0[var_a0] != '\0'; var_a0++) {
        if (arg0[var_a0] == '/') var_s0 = &arg0[var_a0 + 1];
    }
    temp_s2 = *var_s0;
    *var_s0 = arg2 + '0';
    if (get_manifest_entry_type(D_main_bss_80137CFC, arg0) != 1) {
        *var_s0 = temp_s2;
        return 0;
    }
    return 1;
}

/*
 * Sets up one HUD element at (x, y) in 320x224 screen units; fl & 1 keeps the scale, fl & 2 keeps the position.
 * x and y are s16: with f32 parameters a 0.0 argument is substituted into the stores (sw zero) and the scaling
 * reloads it, where the target keeps 0.0 in a register (elems[0]). The comparison has its own statement so it stays
 * an sltu instead of a branch. e is computed before the two calls: for the elements with a variable fl the target
 * keeps it in a saved register.
 */
static inline void initHudElement(struct HudState *hud, s32 idx, u16 *tex, struct xy_offset *xy, s16 x, s16 y,
                                  f32 scale, s32 fl) {
    struct PauseMenuElem *e = &hud->elems[idx];
    f32 sx = getBootConfigField12() / 320.0f;
    f32 sy = getBootConfigField14() / 224.0f;
    s32 hasXy;

    e->next = e->prev = NULL;
    e->count = e->unk0A = 1;
    e->texIds = tex;
    e->xy = xy;
    hasXy = xy != NULL;
    e->flags = hasXy << 4;
    e->xpos = x;
    e->ypos = y;
    e->zpos = 0.0f;
    e->xscale = e->yscale = scale;
    if (!(fl & 1)) {
        e->xscale *= sx;
        e->yscale *= sy;
    }
    if (!(fl & 2)) {
        e->xpos *= sx;
        e->ypos *= sy;
    }
    hud->colors[idx].r = hud->colors[idx].g = hud->colors[idx].b = hud->colors[idx].a = 0xFF;
}

/*
 * The HUD NPC handler. msg 1 builds the HUD object, 2 frees it, 3 updates it (arg2 = &dt), 4 links its elements
 * into the render lists (arg2 = render context), 5 starts the fade (arg2 = &rate), 12 resets the lives display.
 * hud_and_pause_menu.h declares msg as s32 while npc_update passes a u16; the (u16) cast gives the target's andi.
 */
s32 handleHUD(struct D_80130BB8_type *self, u16 msg, UNIDENTIFIED_TYPE *arg2) {
    char buf[24];
    struct HudState *hud = (struct HudState *)self->unk04;
    char *name;
    s32 i; // one variable for every probe result, the radar loop, the weapon count and the draw loop (s3)

    switch (msg) {
    case 1: {
        Mat4x3 *mtx;
        s32 y;

        hud = rs_malloc(0xF80, 0);
        self->unk04 = (UNIDENTIFIED_TYPE *)hud;
        initHudElement(hud, 0, &hud->barTexIds[1], NULL, 0, 0, 1.0f, 0);
        hud->elems[0].flags |= 0x2400003;
        D_mission_overlay_8010BFD8.r = D_mission_overlay_8010BFD8.g = D_mission_overlay_8010BFD8.b =
            D_mission_overlay_8010BFD8.a = 0;
        hud->fadeRate = hud->fade = 0.0f;
        i = probeNumberedAssetFilenameInline(buf, "ov/radar", D_main_bss_80137D00);
        loadAssetAndIterateSubchunks(buf, NULL, hud->texIds, 0, 0);
        if (i) {
            initHudElement(hud, 7, &hud->texIds[0], hud->radarXy, 76, -104, 1.0f, 1);
            hud->elems[7].unk0A = 4;
        } else {
            initHudElement(hud, 7, &hud->texIds[0], NULL, 76, -104, 1.0f, 0);
        }
        for (i = 0; i < 4; i++) {
            hud->radarXy[i].x = 0;
            hud->radarXy[i].y = i * 32;
        }
        hud->colors[7].r = 0xBE;
        hud->colors[7].g = 5;
        hud->colors[7].b = 0;
        hud->elems[7].flags |= 0x2400003;
        initHudElement(hud, 8, &hud->texIds[4], NULL, 106, -73, 1.0f, 0);
        if (D_main_bss_80130B50 & 1) {
            hud->elems[8].xpos = 177.0f;
        }
        hud->texIds[4] = loadAndRelocateAsset("ov/ov_player_id", NULL, 0);
        hud->colors[8].r = 0x1F;
        hud->colors[8].g = 0xA5;
        hud->colors[8].b = 0xC;
        hud->elems[8].flags |= 0x2400003;
        hud->radar = initializeRadar(&hud->radarMesh, &mtx);
        initVec4TripletFromArgs(*mtx, 0.13f, 0.13f, 0.2f);
        addVec3At0x24(*mtx, 0.55f, -0.372f, 0.9f);
        rs_strcpy((u8 *)buf, (u8 *)gPlayerCraftAssetPaths[getPlayerVehicleId(0)]);
        i = probeNumberedAssetFilenameInline(buf, NULL, D_main_bss_80137D00);
        hud->texIds[7] = loadAndRelocateAsset(buf, NULL, 0);
        initHudElement(hud, 2, &hud->texIds[7], NULL, -140, -100, 1.0f, i != 0);
        hud->elems[2].flags |= 0x2400003;
        initHudElement(hud, 3, &hud->texIds[7], NULL, -142, -102, 1.125f, i != 0);
        hud->elems[3].flags |= 0x2400003;
        i = probeNumberedAssetFilenameInline(buf, "ov/ov_font", D_main_bss_80137D00);
        loadSpriteSheetTextureFrames(buf, "o_fn", i ? 20 : 10, hud->fontTexIds, 1000, 0);
        initHudElement(hud, 1, hud->fontTexIds, NULL, -128, -88, 1.0f, i != 0);
        hud->colors[1].a = 0x64;
        hud->elems[1].flags |= 0x2400003;
        y = 81;
        if (i) {
            y = 80;
        }
        initHudElement(hud, 4, &hud->texIds[0xA], hud->countXy, -127, y, 1.0f, i != 0);
        hud->countXy[0].x = 0;
        hud->countXy[1].x = 8;
        hud->countXy[1].y = 0;
        hud->countXy[0].y = 0;
        hud->elems[4].flags |= 0x2400003;
        initHudElement(hud, 5, &hud->texIds[8], NULL, -140, 70, 1.0f, 0);
        setHudSecondaryWeaponInfo((struct func_800C0084_type *)hud);
        sprintf(buf, "ov/ov_2_%s", gSecondaryWeaponAssetPaths[hud->secondaryWeaponType]);
        if (probeNumberedAssetFilenameInline(buf, NULL, D_main_bss_80137D00)) {
            hud->elems[5].xscale = hud->elems[5].yscale = 1.0f;
        }
        hud->texIds[8] = loadAndRelocateAsset(buf, NULL, 0);
        hud->elems[5].flags |= 0x2400003;
        hud->colors[5] = secondaryWeaponSymbolColors[hud->secondaryWeaponLevel];
        initHudElement(hud, 6, &hud->texIds[9], NULL, -140, 70, 1.0f, 0);
        sprintf(buf, "ov/ov_2_lv%c", hud->secondaryWeaponLevel + '1');
        if (probeNumberedAssetFilenameInline(buf, NULL, D_main_bss_80137D00)) {
            hud->elems[6].xscale = hud->elems[6].yscale = 1.0f;
        }
        hud->texIds[9] = loadAndRelocateAsset(buf, NULL, 0);
        hud->elems[6].flags |= 0x2400003;
        hud->colors[6] = secondaryWeaponRingColors[hud->secondaryWeaponLevel];
        hud->livesCountTimer = 0;
        hud->unk238 = 0.0f;
        hud->unk244 = 1.0f;
        {
            void *p = findNamedEntryInCurrentObject("ckp_sy");

            if (p != NULL) {
                findHudElementExtremes((u8 *)&hud->cockpit[0], p, 1);
                p = findNamedEntryInCurrentObject("ckp_kr");
                if (p != NULL) {
                    findHudElementExtremes((u8 *)&hud->cockpit[6], p, 1);
                    findHudElementExtremes((u8 *)&hud->cockpit[1], findNamedEntryInCurrentObject("ckp_n0"), 1);
                    findHudElementExtremes((u8 *)&hud->cockpit[2], findNamedEntryInCurrentObject("ckp_n1"), 1);
                    findHudElementExtremes((u8 *)&hud->cockpit[3], findNamedEntryInCurrentObject("ckp_n3"), 1);
                    findHudElementExtremes((u8 *)&hud->cockpit[4], findNamedEntryInCurrentObject("ckp_li"), 1);
                    findHudElementExtremes((u8 *)&hud->cockpit[5], findNamedEntryInCurrentObject("ckp_sh"), 1);
                    hud->hasCockpit = 1;
                }
            } else {
                hud->hasCockpit = 0;
            }
        }
        load_hmt_and_hob("gnrc_stuff/r_logo_ref", NULL, 0, 0);
        hud->medal = walkMeshdef0List((u8 *)"r_logo_ref");
        name = "gnrc_stuff/r_logo"; // dead store: its string is in the target's .rodata here
        applyFlagsToMeshTreeOrList((struct UnkMeshTree *)hud->medal, NULL, 0x30440000, 0x100008);
        if (D_main_bss_80130B50 & 1) {
            applyFlagsToMeshTreeOrList((struct UnkMeshTree *)hud->medal, NULL, 0x10420000, 0x31C00000);
        }
        hud->medalModel = findModelChildNodeByName(hud->medal, "wnd_a");
        hud->dimState = 0;
        hud->barTexIds[0] = loadAndRelocateAsset("ov/ov_wb", NULL, 0);
        hud->barTexIds[1] = loadAndRelocateAsset("ov/ov_wp", NULL, 0);
        name = ""; // dead store: its string is in the target's .rodata here
        D_mission_overlay_8010BFDC = 1.0f;
        popNpcSlotFromTail(D_main_bss_80139576[0], self);
        hud->player = 0;
        break;
    }
    case 12:
        hud->elems[1].texIds = &hud->fontTexIds[((s8 *)gMissionState.numLives)[0]];
        hud->livesCountTimer = 0;
        hud->unk238 = 0.0f;
        hud->unk23C = 0.0f;
        hud->playerHealthPercentage = 0.0f;
        break;
    case 5:
        hud->fade = 1.0f;
        hud->fadeRate = *(f32 *)arg2;
        hud->unkF7F = rand() & 1;
        break;
    case 2:
        releaseMeshAsset(hud->medal);
        rs_free(hud->radar);
        break;
    case 3: {
        f32 *dt = (f32 *)arg2;
        u16 step = *dt * 256.0f; // u16: the target converts into v1 and copies to a1

        if (D_mission_overlay_8010CA1C & 0x180) {
            D_mission_overlay_8010BFDC -= *dt * 2.0f;
            if (D_mission_overlay_8010BFDC < 0.0f) {
                D_mission_overlay_8010BFDC = 0.0f;
            }
        } else {
            D_mission_overlay_8010BFDC += *dt * 2.0f;
            if (D_mission_overlay_8010BFDC > 1.0f) {
                D_mission_overlay_8010BFDC = 1.0f;
            }
        }
        if (hud->livesCountTimer < 0xFFFF) {
            hud->livesCountTimer += step;
            if (hud->livesCountTimer < 0x100) {
                hud->colors[1].a = 0;
            } else if (hud->livesCountTimer < 0x180) {
                hud->colors[1].a = (hud->livesCountTimer - 0x100) * 255 / 128;
            } else {
                hud->livesCountTimer += step;
                if (hud->livesCountTimer < 0x680) {
                    hud->colors[1].a = 0xFF;
                } else if (hud->livesCountTimer < 0x780) {
                    hud->colors[1].a = (0x780 - hud->livesCountTimer) * 255 / 256;
                } else {
                    hud->colors[1].a = 0;
                    hud->livesCountTimer = 0xFFFF;
                }
            }
        }
        updateHudHealthIndicator((struct func_800C0084_type *)hud, *dt);
        initOrUpdatePauseScreenDim((struct PauseScreenHud *)hud, *dt);
        i = getHudSecondaryWeponCount();
        if (i >= 100) {
            i = 99;
        }
        hud->texIds[0xA] = hud->fontTexIds[i / 10];
        hud->texIds[0xB] = hud->fontTexIds[i % 10];
        hud->elems[4].texIds = (i < 10) ? &hud->texIds[0xB] : &hud->texIds[0xA];
        // the assignment inside the test gives the target's reload plus andi
        if ((hud->elems[4].count = (i < 10) ? 1 : 2) == 1) {
            hud->elems[4].xpos = getBootConfigField12() * -127.0f / 320.0f;
        } else if (D_main_bss_80130B50 & 1) {
            hud->elems[4].xpos = getBootConfigField12() * -129.0f / 320.0f;
        } else {
            hud->elems[4].xpos = getBootConfigField12() * -131.0f / 320.0f;
        }
        accumulateClampedFloatField(hud->radar, *dt);
        if (hud->fade > 0.0f) {
            hud->fade -= hud->fadeRate * *dt;
            if (hud->fade <= 0.0f) {
                hud->fade = (D_mission_overlay_8010BFD8.a != 0) ? 0.001f : 0.0f;
            }
        }
        break;
    }
    case 4: {
        struct PauseRenderCtx *ctx = (struct PauseRenderCtx *)arg2;
        s32 drawn = 0;
        s32 idx;

        if (gCurrentLevel != 0x14) {
            renderRadarMinimap(hud->radar);
            if (D_main_bss_80138D1C->mode == 3 && (D_main_bss_80130B4C & 0x10) && getDisplayItemStateByte(hud->radar)) {
                struct meshdef0_inner *m = hud->radarMesh;

                if ((m->next_meshdef0_pointer = (struct meshdef0 *)*ctx->meshList) != NULL) {
                    m->next_meshdef0_pointer->inner.prev_meshdef0_pointer = (struct meshdef0 *)m;
                }
                m->prev_meshdef0_pointer = NULL;
                drawn = 1;
                *ctx->meshList = m;
            }
            if (!(D_mission_overlay_8010CA1C & 0x180) || !(D_mission_overlay_8010BFDC <= 0.0f) ||
                D_main_bss_80138D1C->mode == 3) {
                if (!drawn) {
                    struct meshdef0_inner *m = hud->radarMesh;

                    if ((m->next_meshdef0_pointer = (struct meshdef0 *)*ctx->overlayList) != NULL) {
                        m->next_meshdef0_pointer->inner.prev_meshdef0_pointer = (struct meshdef0 *)m;
                    }
                    m->prev_meshdef0_pointer = NULL;
                    *ctx->overlayList = m;
                }
                for (i = 8; i >= 0; i--) {
                    switch (i) {
                    case 1:
                        idx = -1;
                        if (!drawn && hud->livesCountTimer < 0xFFFF) {
                            idx = i;
                        }
                        break;
                    case 4:
                    case 5:
                    case 6:
                        if (getPlayerVehicleId(0) == 0 && gMissionState.secondaryWeapon == 1) {
                            idx = -1;
                        } else if (getPlayerVehicleId(0) == 4 || gMissionState.secondaryWeapon == 0xFF) {
                            idx = -1;
                        } else {
                            idx = i;
                            // needed to match: the target branches to case 0's code here, which jump2 would
                            // otherwise merge into this arm (an if/else or ?: here gives a different layout)
                            if (!drawn) {
                                break;
                            }
                            goto noDraw;
                        }
                        break;
                    case 2:
                    case 3:
                    case 7:
                    case 8:
                        idx = -1;
                        if (!drawn) {
                            idx = i;
                        }
                        break;
                    case 0:
                    noDraw:
                        idx = -1;
                        break;
                    default:
                        idx = i;
                        break;
                    }
                    if (idx >= 0) {
                        struct PauseMenuElem *head;

                        hud->elems[i].rgba.r = hud->colors[i].r;
                        hud->elems[i].rgba.g = hud->colors[i].g;
                        hud->elems[i].rgba.b = hud->colors[i].b;
                        hud->elems[i].rgba.a = hud->colors[i].a * D_mission_overlay_8010BFDC;
                        head = ctx->ui->uiHead;
                        hud->elems[idx].next = head;
                        if (head != NULL) {
                            head->prev = &hud->elems[idx];
                        }
                        hud->elems[idx].prev = NULL;
                        ctx->ui->uiHead = &hud->elems[idx];
                    }
                    if (hud->hasCockpit && D_main_bss_80138D1C->mode == 3) {
                        switch (i) {
                        case 5:
                            if (getPlayerVehicleId(0) != 4 && gMissionState.secondaryWeapon != 0xFF) {
                                setRenderObjectTargetOrClearInline(&hud->cockpit[0], hud->elems[i].texIds[0],
                                                                   &hud->colors[i]);
                            } else {
                                setRenderObjectTargetOrClearInline(&hud->cockpit[0], 0xFFFF, NULL);
                            }
                            break;
                        case 4:
                            if (getPlayerVehicleId(0) != 4 && gMissionState.secondaryWeapon != 0xFF) {
                                if (hud->elems[i].count >= 2) {
                                    setRenderObjectTargetOrClearInline(&hud->cockpit[1], hud->elems[i].texIds[0],
                                                                       &hud->colors[i]);
                                    setRenderObjectTargetOrClearInline(&hud->cockpit[2], hud->elems[i].texIds[1],
                                                                       &hud->colors[i]);
                                    setRenderObjectTargetOrClearInline(&hud->cockpit[3], 0xFFFF, NULL);
                                } else {
                                    setRenderObjectTargetOrClearInline(&hud->cockpit[1], 0xFFFF, NULL);
                                    setRenderObjectTargetOrClearInline(&hud->cockpit[2], 0xFFFF, NULL);
                                    setRenderObjectTargetOrClearInline(&hud->cockpit[3], hud->elems[i].texIds[0],
                                                                       &hud->colors[i]);
                                }
                            } else {
                                setRenderObjectTargetOrClearInline(&hud->cockpit[1], 0xFFFF, NULL);
                                setRenderObjectTargetOrClearInline(&hud->cockpit[2], 0xFFFF, NULL);
                                setRenderObjectTargetOrClearInline(&hud->cockpit[3], 0xFFFF, NULL);
                            }
                            break;
                        case 6:
                            if (getPlayerVehicleId(0) != 4 && gMissionState.secondaryWeapon != 0xFF) {
                                setRenderObjectTargetOrClearInline(&hud->cockpit[6], hud->elems[i].texIds[0],
                                                                   &hud->colors[i]);
                            } else {
                                setRenderObjectTargetOrClearInline(&hud->cockpit[6], 0xFFFF, NULL);
                            }
                            break;
                        case 1:
                            setRenderObjectTargetOrClearInline(&hud->cockpit[4], hud->elems[i].texIds[0],
                                                               &hud->colors[i]);
                            break;
                        case 2:
                            setRenderObjectTargetOrClearInline(&hud->cockpit[5], hud->elems[i].texIds[0],
                                                               &hud->colors[i]);
                            break;
                        }
                    }
                }
            }
        }
        if (hud->dimState != 0) {
            runPauseMenuStateMachine(ctx, (struct PauseScreenHud *)hud);
        }
        if (hud->fade > 0.0f) {
            struct PauseMenuElem *head;
            s32 w;

            hud->elems[0].rgba = D_mission_overlay_8010BFD8;
            hud->elems[0].rgba.a = 0xFF;
            hud->elems[0].xpos = -ctx->ui->width / 2;
            hud->elems[0].ypos = -ctx->ui->height / 2;
            w = ctx->ui->width;
            hud->elems[0].xpos =
                w / 2 - w * ((D_mission_overlay_8010BFD8.a == 0) ? hud->fade : 1.0f - hud->fade);
            hud->elems[0].texIds = (hud->elems[0].xpos <= -ctx->ui->width / 2 + 1) ? &hud->barTexIds[0]
                                                                                     : &hud->barTexIds[1];
            hud->elems[0].xscale = ctx->ui->width / 14.0f;
            hud->elems[0].yscale = ctx->ui->height / 5.0f;
            head = ctx->ui->uiHead;
            hud->elems[0].next = head;
            if (head != NULL) {
                head->prev = &hud->elems[0];
            }
            hud->elems[0].prev = NULL;
            ctx->ui->uiHead = &hud->elems[0];
        }
        break;
    }
    }
    return 1;
}

// Matching this function needed a fix in tools/modern-asn64.py: a cop1 compare followed by a branch label and then a
// bc1t/bc1f needs the asn64 hazard nop, which gcc does not emit there (commit 05c9860). The C itself is plain.
s32 evalPauseMenuInputMode(s32 arg0, s32 arg1) {
    s32 var_a2;

    var_a2 = 0;
    switch (arg1) {
    case 0:
        var_a2 = (D_main_bss_80130B88[arg0].button & U_JPAD) | (D_mission_overlay_8010BDD8[arg0][1] > 0.4f);
        break;
    case 1:
        var_a2 = (D_main_bss_80130B88[arg0].button & D_JPAD) | (D_mission_overlay_8010BDD8[arg0][1] < -0.4f);
        break;
    case 2:
        var_a2 = (D_main_bss_80130B88[arg0].button & L_JPAD) | (D_mission_overlay_8010BDD8[arg0][0] < -0.4f);
        break;
    case 3:
        var_a2 = (D_main_bss_80130B88[arg0].button & R_JPAD) | (D_mission_overlay_8010BDD8[arg0][0] > 0.4f);
        break;
    case 4:
        var_a2 = D_main_bss_80130B88[arg0].button & B_BUTTON;
        break;
    case 5:
        var_a2 = D_main_bss_80130B88[arg0].button & START_BUTTON;
        break;
    case 6:
        var_a2 = D_main_bss_80130B88[arg0].button & A_BUTTON;
        break;
    }
    return var_a2 != 0;
}

/*
 * The pause screen state lives in the HUD object, struct func_800C0084_type (include/hud.h). Several of that
 * header's fields used here have the wrong width or type (0x258..0x260 are inside rest01, 0x7BC..0x7C5 inside
 * rest02, current_entry is signed, unkD6C is a u8, unkD78/unkD7C are floats), so this function uses a local view
 * of the same object, with the hud.h names where they agree.
 */
struct PauseMenuEntry {
    /* 0x0 */ u16 flags;
    /* 0x2 */ s16 action;
    /* 0x4 */ s16 arg;
}; // size = 0x6

/* The rotating medal model shown on the pause screen (HUD + 0x250). */
struct PauseMedalObj {
    /* 0x00 */ u8 pad00[0xC];
    /* 0x0C */ struct meshdef0_inner mesh;
};

/* HUD + 0x254 points at this model's pointer; +0x10 is its light. */
struct PauseMedalModel {
    /* 0x00 */ u8 pad00[0x10];
    /* 0x10 */ void *light;
};

struct PauseScreenHud {
    /* 0x000 */ u8 pad000[0x38];
    /* 0x038 */ u16 barTexId; // hud_texture_ids[0x1C]
    /* 0x03A */ u8 pad03A[0x234 - 0x3A];
    /* 0x234 */ s32 player;
    /* 0x238 */ u8 pad238[0x250 - 0x238];
    /* 0x250 */ struct PauseMedalObj *medal;
    /* 0x254 */ struct PauseMedalModel **medalModel;
    /* 0x258 */ u8 dimState;
    /* 0x25C */ f32 dimFade;
    /* 0x260 */ f32 dimPhase;
    /* 0x264 */ struct PauseMenuElem menu_elements[16];
    /* 0x564 */ u16 menu_texture_ids[0x12C];
    /* 0x7BC */ u16 savedBFA8[4];
    /* 0x7C4 */ u8 objectiveSpeechIdx;
    /* 0x7C5 */ u8 objectiveSpoken;
    /* 0x7C6 */ struct xy_offset menu_xy[0x12C];
    /* 0xC76 */ u8 padC76[2];
    struct {
        /* 0xC78 */ struct meshdef0_inner *next_meshdef0_pointer;
        /* 0xC7C */ struct meshdef0_inner *prev_meshdef0_pointer;
        /* 0xC80 */ void *unknown_meshdef0_pointer0;
        /* 0xC84 */ void *unknown_meshdef0_pointer1;
        /* 0xC88 */ struct meshdef1 *meshdef1_pointer;
        /* 0xC8C */ u32 unk14;
        /* 0xC90 */ u32 unk18;
        /* 0xC94 */ Mat4x3 mtx;
    } mini_meshdef0;
    /* 0xCC4 */ struct meshdef1 mini_meshdef1;
    struct {
        /* 0xD20 */ void *next_facegroup;
        /* 0xD24 */ void *prev_facegroup;
        /* 0xD28 */ void *face_offset;
        /* 0xD2C */ u32 face_count;
    } facegroup;
    struct {
        /* 0xD30 */ u32 flags;
        /* 0xD34 */ u32 stuffed_data;
        /* 0xD38 */ u32 material_index;
        /* 0xD3C */ u16 vertex_indices[4];
        /* 0xD44 */ struct rgba vertex_colors;
    } face;
    /* 0xD48 */ struct {
        s16 x;
        s16 y;
        s16 z;
        s16 padding;
    } vertices[4];
    /* 0xD68 */ s16 current_entry;
    /* 0xD6A */ u8 current_menu;
    /* 0xD6B */ u8 inputLatch;
    /* 0xD6C */ u8 saveDelay;
    /* 0xD70 */ f32 text_highlight_timer;
    /* 0xD74 */ f32 medal_timer;
    /* 0xD78 */ f32 repeatTimer;
    /* 0xD7C */ f32 unkD7C;
    /* 0xD80 */ f32 objective_highlight_countdown;
};

extern u8 D_mission_overlay_8010C9F1;
extern u8 D_mission_overlay_80109D80[];
extern s32 D_main_bss_80130B50; // gGameSettings.unlockAndSettingsFlags[1]
extern u8 D_main_bss_80130B60;  // gGameSettings.musicVolume
extern u8 D_main_bss_80130B61;  // gGameSettings.soundFxVolume
extern u8 D_main_bss_80130B62;  // gGameSettings.speechVolume
extern u8 D_main_bss_80130B14;
extern s32 D_main_bss_80138898;
extern s32 D_main_bss_80138928;
extern u8 D_main_bss_80138838;
extern u8 D_main_bss_80138926;
extern struct PauseMenuEntry pauseMenuMissionObjectives[];
extern struct PauseMenuEntry pauseMenuGameSettings[];
extern struct PauseMenuEntry pauseMenuAudioSettings[];
extern struct PauseMenuEntry pauseMenuAbortLevel[];
s32 getSpeechPlaybackElapsedTime(f32 *arg0);

void initOrUpdatePauseScreenDim(struct PauseScreenHud *s, f32 dt) {
    struct PauseMenuEntry *cur;
    struct PauseMenuEntry *p;
    s32 cnt;
    s32 i;

    if (s->dimState == 0) {
        struct meshdef1 *mesh1;
        f32 zero;

        if (D_mission_overlay_8010CA20 != 5) {
            return;
        }
        mesh1 = &s->mini_meshdef1;
        s->dimState = 1;
        s->current_entry = 0;
        s->current_menu = 0;
        s->inputLatch = 1;
        s->saveDelay = 0;
        s->mini_meshdef0.unknown_meshdef0_pointer1 = NULL;
        s->mini_meshdef0.unknown_meshdef0_pointer0 = NULL;
        s->mini_meshdef0.prev_meshdef0_pointer = NULL;
        s->mini_meshdef0.next_meshdef0_pointer = NULL;
        s->mini_meshdef0.meshdef1_pointer = mesh1;
        s->mini_meshdef0.unk14 = 0;
        zero = 0.0f;
        s->dimFade = zero;
        s->dimPhase = zero;
        s->text_highlight_timer = zero;
        s->medal_timer = zero;
        s->repeatTimer = zero;
        s->unkD7C = zero;
        setVec3At0x24(s->mini_meshdef0.mtx, zero, zero, 1.0f);
        s->mini_meshdef1.unk0C = 0x02560000;
        s->mini_meshdef1.vertex_counts[0] = 4;
        s->mini_meshdef1.facegroup_pointer = (struct facegroup *)&s->facegroup;
        s->mini_meshdef1.prev_meshdef1_pointer = NULL;
        s->mini_meshdef1.next_meshdef1_pointer = NULL;
        s->mini_meshdef1.unk08 = 0;
        s->mini_meshdef1.some_float = zero;
        s->mini_meshdef1.unk10 = 0;
        s->mini_meshdef1.vertex_counts[1] = 0;
        s->mini_meshdef1.vertex_pointers[0] = (struct vertex *)s->vertices;
        s->mini_meshdef1.vertex_pointers[1] = NULL;
        clearStructPair2C30(mesh1);
        s->facegroup.face_offset = &s->face;
        s->facegroup.face_count = 1;
        s->face.flags = 8;
        s->face.vertex_indices[2] = 1;
        s->face.vertex_indices[0] = 3;
        s->face.vertex_indices[1] = 2;
        s->vertices[3].x = -0x100;
        s->vertices[1].y = -0x100;
        s->vertices[0].y = -0x100;
        s->vertices[0].x = -0x100;
        s->facegroup.prev_facegroup = NULL;
        s->facegroup.next_facegroup = NULL;
        s->face.stuffed_data = 0x060C5140;
        s->face.material_index = 0;
        s->face.vertex_indices[3] = 0;
        s->face.vertex_colors.r = 0;
        s->face.vertex_colors.g = 0;
        s->face.vertex_colors.b = 0;
        s->face.vertex_colors.a = 0;
        s->vertices[3].y = 0x100;
        s->vertices[2].y = 0x100;
        s->vertices[2].x = 0x100;
        s->vertices[1].x = 0x100;
        s->vertices[3].z = 0;
        s->vertices[2].z = 0;
        s->vertices[1].z = 0;
        s->vertices[0].z = 0;
        s->face.flags |= 2;
        musyxSetSequenceParamLocked(0x18, 0xA);
        musyxSetSequenceParamLocked(0x17, 0xA);
        playSimpleAudioCmd(0x7F, 0, 0xA);
        s->objectiveSpeechIdx = 0;
        s->objective_highlight_countdown = 8.0f;
        for (i = 0; i < 4; i++) {
            s->savedBFA8[i] = D_mission_overlay_8010BFA8[i];
            D_mission_overlay_8010BFA8[i] = 0;
        }
        if (!(D_main_bss_80130B50 & 1)) {
            D_main_bss_80138898 = (D_main_bss_80138898 & ~0x11) | 4;
            D_main_bss_80138928 = (D_main_bss_80138928 | 0x11) & ~4;
        } else {
            D_main_bss_80138898 |= 0xC;
            D_main_bss_80138928 |= ~0xC;
        }
    }
    s->dimPhase = s->dimPhase + dt * 0.25f * 3.1415927f;
    if (s->dimState == 1) {
        f32 f = s->dimFade + dt;
        s->dimFade = f;
        if (f >= 1.0f) {
            s->dimState = 3;
            s->dimFade = 1.0f;
        }
        return;
    }
    if (s->dimState == 2) {
        f32 f = s->dimFade - dt;
        s->dimFade = f;
        if (f <= 0.0f) {
            s->dimState = 0;
            D_mission_overlay_8010C9E0 |= 0x20;
            musyxSetSequenceParamLocked(0x18, 0xFE);
            musyxSetSequenceParamLocked(0x17, 0xFE);
            for (i = 0; i < 4; i++) {
                D_mission_overlay_8010BFA8[i] = s->savedBFA8[i];
            }
            if (!(D_main_bss_80130B50 & 1)) {
                D_main_bss_80138898 &= ~0x15;
                D_main_bss_80138928 |= 0x15;
            } else {
                D_main_bss_80138898 &= ~0xC;
                D_main_bss_80138928 |= 0xC;
            }
        }
        if (D_mission_overlay_8010C9F1 != 0 && (D_mission_overlay_8010CA1C & 0x100) && s->dimFade < 0.5f) {
            D_mission_overlay_8010CA1C &= ~0x100;
        }
        return;
    }
    if (s->dimState != 3) {
        return;
    }
    if (s->current_menu != 0) {
        if (s->current_menu != 1) {
            if (s->current_menu == 2) {
                cur = pauseMenuAudioSettings;
            } else {
                cur = pauseMenuAbortLevel;
            }
        } else {
            cur = pauseMenuGameSettings;
        }
    } else {
        cur = pauseMenuMissionObjectives;
    }
    p = cur;
    if (s->current_menu == 0) {
        if (s->saveDelay != 0) {
            if (--s->saveDelay == 0) {
                serializeSettingsToSaveAndPersist();
            }
        }
    }
    cnt = 0;
    for (i = 0; p[i].flags != 0xFFFF; i++) {
        if (p[i].flags & 1) {
            if (cnt++ == s->current_entry) {
                cur = &p[i];
            }
        }
    }
    if (!(D_main_bss_80130B50 & 8) && s->current_menu == 0 && getSpeechPlaybackElapsedTime(NULL) < 0) {
        f32 f = s->objective_highlight_countdown - dt;
        s->objective_highlight_countdown = f;
        if (f <= 0.0f) {
            s32 idx = s->objectiveSpeechIdx;
            u8 *tb = D_mission_overlay_80109D80;
            u8 *e = &tb[idx + gCurrentLevel * 4];
            if (*e != 0xFF && !((gMissionState.hiddenObjectiveFlags >> idx) & 1) &&
                !((gMissionState.completedObjectiveFlags >> idx) & 1)) {
                queueSpeechClipWithPriority(*e + 0x2C0, 0x73, 0.0f, 0x80);
                s->objectiveSpoken = s->objectiveSpeechIdx;
                s->objectiveSpeechIdx = (s->objectiveSpeechIdx + 1) % 4;
                s->objective_highlight_countdown = s->objectiveSpeechIdx == 0 ? 1000.0f : 0.5f;
            } else {
                s->objectiveSpeechIdx = (idx + 1) % 4;
                s->objective_highlight_countdown = s->objectiveSpeechIdx == 0 ? 1000.0f : 0.1f;
                s->objectiveSpoken = 0xFF;
            }
        } else {
            s->objectiveSpoken = 0xFF;
        }
    }
    s->text_highlight_timer = s->text_highlight_timer + dt;
    s->repeatTimer = s->repeatTimer - dt;
    s->unkD7C = s->unkD7C - dt;
    s->medal_timer = s->medal_timer + dt * 0.75f;
    if (D_main_bss_80138838 != 0) {
        D_main_bss_80138898 &= ~0x1D;
        D_main_bss_80138928 |= 0x1D;
        if (D_main_bss_80138926 != 0) {
            D_mission_overlay_8010CA1C &= ~1;
        } else {
            D_mission_overlay_8010CA1C |= 1;
        }
        return;
    }
    // (u8) on evalPauseMenuInputMode: the original callers saw a u8 return; the definition returns s32.
    if ((u8)evalPauseMenuInputMode(s->player, 4) && s->current_menu != 0 && s->inputLatch == 0) {
        cnt = s->inputLatch = 1; // needed to match: the target keeps 1 in the count register too
        s->current_menu = 0;
        s->current_entry = 0;
        s->objectiveSpeechIdx = 0;
        s->objective_highlight_countdown = 8.0f;
    } else if ((u8)evalPauseMenuInputMode(s->player, 6) || (u8)evalPauseMenuInputMode(s->player, 5)) {
        if (s->inputLatch == 0) {
            u16 fl;

            s->inputLatch = 1;
            fl = cur->flags;
            if (fl & 0x20) {
                if (cur->arg != 0) {
                    if (cur->arg != 1) {
                        if (cur->arg == 2) {
                            p = pauseMenuAudioSettings;
                        } else {
                            p = pauseMenuAbortLevel;
                        }
                    } else {
                        p = pauseMenuGameSettings;
                    }
                } else {
                    p = pauseMenuMissionObjectives;
                }
                cnt = 0;
                for (i = 0; p[i].flags != 0xFFFF; i++) {
                    if (p[i].flags & 1) {
                        cnt++;
                        if ((p[i].flags & 0x20) && p[i].arg == s->current_menu) {
                            break;
                        }
                    }
                }
                s->current_menu = cur->arg;
                s->current_entry = cnt - 1;
                s->objectiveSpeechIdx = 0;
                s->objective_highlight_countdown = 8.0f;
            } else if (fl & 0x80) {
                D_main_bss_80130B14 = 0;
                D_mission_overlay_8010C9E0 |= 1;
            } else if (fl & 4) {
                gGameSettings.unlockAndSettingsFlags[s->player] ^= 1 << cur->arg;
                s->saveDelay = 3;
            } else if (fl & 8) {
                gGameSettings.unlockAndSettingsFlags[1] ^= 1 << cur->arg;
                s->saveDelay = 3;
                if (cur->arg == 7) {
                    applyVolumeSettingsToMixer();
                }
            } else if (fl & 2) {
                D_mission_overlay_8010CA1C ^= 1 << cur->arg;
                s->saveDelay = 3;
            } else if (fl & 0x40) {
                s->dimState = 2;
            }
            bsearchFactor5TableByU16Key(0x18, 0x5F, 0x40);
        }
    } else {
        s->inputLatch = 0;
    }
    if (cur->flags & 0x200) {
        s32 changed = 0;
        f32 vol;
        u8 v;

        if (cur->arg == 0) {
            v = D_main_bss_80130B60;
        } else if (cur->arg == 1) {
            v = D_main_bss_80130B61;
        } else {
            v = D_main_bss_80130B62;
        }
        vol = v;
        if ((u8)evalPauseMenuInputMode(s->player, 2)) {
            vol -= dt * 32.0f;
            if (vol < 0.0f) {
                vol = 0.0f;
            }
            changed = 1;
        } else if ((u8)evalPauseMenuInputMode(s->player, 3)) {
            vol += dt * 32.0f;
            if (vol > 127.0f) {
                vol = 127.0f;
            }
            changed = 1;
        }
        if (changed) {
            if (cur->arg == 0) {
                gGameSettings.musicVolume = (u32)vol;
            } else if (cur->arg == 1) {
                gGameSettings.soundFxVolume = (u32)vol;
            } else {
                gGameSettings.speechVolume = (u32)vol;
            }
            s->saveDelay = 3;
            applyVolumeSettingsToMixer();
        }
    }
    if ((u8)evalPauseMenuInputMode(s->player, 0) ||
        (cur->action == 0x32 && (u8)evalPauseMenuInputMode(s->player, 2))) {
        if (s->repeatTimer <= 0.0f) {
            s16 t;

            s->repeatTimer = 0.5f;
            s->text_highlight_timer = 0.25f;
            t = s->current_entry - 1;
            s->current_entry = t;
            if (t < 0) {
                s->current_entry = cnt - 1;
            }
            bsearchFactor5TableByU16Key(0x17, 0x5F, 0x40);
        }
    } else if ((u8)evalPauseMenuInputMode(s->player, 1) ||
               (cur->action == 0x31 && (u8)evalPauseMenuInputMode(s->player, 3))) {
        if (s->repeatTimer <= 0.0f) {
            s16 t;

            s->repeatTimer = 0.5f;
            s->text_highlight_timer = 0.25f;
            t = s->current_entry + 1;
            s->current_entry = t;
            if (t >= cnt) {
                s->current_entry = 0;
            }
            bsearchFactor5TableByU16Key(0x17, 0x5F, 0x40);
        }
    } else {
        s->repeatTimer = 0.0f;
    }
    if (gGameSettings.unlockAndSettingsFlags[s->player] & 8) {
        D_mission_overlay_8010CA1C &= ~0x80;
    } else {
        D_mission_overlay_8010CA1C |= 0x80;
    }
    if (D_mission_overlay_8010CA20 != 5) {
        s->dimState = 2;
    }
}

struct PauseCamera {
    /* 0x00 */ u8 pad00[0x28];
    /* 0x28 */ Mat4x3 mtx;
};

struct PauseLight {
    /* 0x00 */ u8 pad00[0x70];
    /* 0x70 */ Vec3f dir;
};

extern struct {
    void *unk0;
    struct PauseCamera *cam;
} D_main_bss_80138D18;
extern struct PauseLight D_mission_overlay_80109F24;
extern u16 D_main_bss_80139014;
extern u8 D_main_bss_80130B15; // gMissionState.completedObjectiveFlags
extern u8 D_main_bss_80130B16; // gMissionState.hiddenObjectiveFlags
// Defined in main/font_and_player_anim.c; no header declares it yet.
void measurePlayerSlotTextLayout(u16, struct ui_element_mk2 *, u16, char *, s16, s16);
int sprintf(char *, const char *, ...);

void runPauseMenuStateMachine(struct PauseRenderCtx *ctx, struct PauseScreenHud *s) {
    char buf[80];
    Mat4x3 frame;
    Vec3f rot;
    s32 tmp = 0;
    s32 sel;
    s32 maxw;
    s32 lineH = 0;
    s32 barW = 0;
    s32 onOffW = 0;
    s32 top = 0;
    struct PauseMenuEntry *menu;
    struct PauseMenuElem *elem;
    s32 n;
    s32 y;
    u16 *ids;
    s32 k;
    s32 col;
    s32 wrap = 27; // a variable, not a literal: the target compares against 27 rematerialised in t8
    u16 fl;

    if (D_main_bss_80138838 != 0) {
        return;
    }
    if (D_main_bss_80130B62 == 0) {
        pauseMenuAudioSettings[17].flags = (pauseMenuAudioSettings[17].flags & 0x1FFE) | 0x4000;
    } else {
        pauseMenuAudioSettings[17].flags = (pauseMenuAudioSettings[17].flags & 0x1FFF) | 0x4001;
    }
    if (s->current_menu != 0) {
        if (s->current_menu != 1) {
            if (s->current_menu == 2) {
                menu = pauseMenuAudioSettings;
            } else {
                menu = pauseMenuAbortLevel;
            }
        } else {
            menu = pauseMenuGameSettings;
        }
    } else {
        menu = pauseMenuMissionObjectives;
    }
    y = 0;
    maxw = 0;
    sel = 0;
    n = 0;
    for (; menu->flags != 0xFFFF; n++, menu++) {
        elem = &s->menu_elements[n];
        if (n != 0) {
            elem->prev = &s->menu_elements[n - 1];
        } else {
            elem->prev = NULL;
        }
        elem->next = &s->menu_elements[n + 1];
        elem->count = elem->unk0A = 1;
        elem->texIds = (n == 0) ? s->menu_texture_ids : elem->prev->texIds + elem->prev->count;
        elem->xy = (n == 0) ? s->menu_xy : elem->prev->xy + elem->prev->count;
        elem->flags = 0x32;
        elem->zpos = ctx->ui->depth;
        elem->rgba.r = 0xE1;
        elem->yscale = 1.0f;
        elem->xscale = 1.0f;
        elem->rgba.g = 0xAF;
        elem->rgba.b = 0;
        elem->rgba.a = 0xFF;
        if (lineH == 0) {
            measurePlayerSlotTextLayout(D_main_bss_80139014, (struct ui_element_mk2 *)elem, 0x50, "A\nA", 0, 0);
            lineH = elem->xy[elem->count - 1].y;
        }
        if (onOffW == 0) {
            sprintf(buf, "%sA", getGameOrFrontText(0x2C));
            measurePlayerSlotTextLayout(D_main_bss_80139014, (struct ui_element_mk2 *)elem, 0x50, buf, 0, 0);
            onOffW = elem->xy[elem->count - 1].x;
            sprintf(buf, "%sA", getGameOrFrontText(0x2D));
            measurePlayerSlotTextLayout(D_main_bss_80139014, (struct ui_element_mk2 *)elem, 0x50, buf, 0, 0);
            if (onOffW < elem->xy[elem->count - 1].x) {
                onOffW = elem->xy[elem->count - 1].x;
            }
        }
        if (barW == 0) {
            barW = 100;
        }
        if (menu->flags & 0x4000) {
            elem->rgba.r = 0xA0;
            elem->rgba.g = 0x7D;
            elem->rgba.b = 0;
        }
        if (menu->flags & 0x8000) {
            elem->rgba.r = 0xFF;
            elem->rgba.g = 0xFF;
            elem->rgba.b = 0xFF;
        }
        if (menu->flags & 1) {
            if (s->current_entry == sel) {
                // One block-local temporary per channel: the call must come before the byte load, and a shared
                // temporary allocates the sum the other way round.
                {
                    f32 w = sinf(2.0f * (s->text_highlight_timer * 3.1415927f)) * 40.0f;
                    elem->rgba.r = elem->rgba.r + w;
                }
                {
                    f32 w = sinf(2.0f * (s->text_highlight_timer * 3.1415927f)) * 40.0f;
                    elem->rgba.g = elem->rgba.g + w;
                }
            }
            sel++;
        }
        fl = menu->flags;
        if (fl & 0x10) {
            if (missionObjectiveTextIds[gCurrentLevel][menu->action] == 0 ||
                ((D_main_bss_80130B16 >> menu->action) & 1)) {
                n--;
                continue;
            }
            if (s->objectiveSpoken == menu->action) {
                elem->rgba.r = cosf(2.0f * (s->text_highlight_timer * 3.1415927f)) * 30.0f + 160.0f;
                elem->rgba.g = cosf(2.0f * (s->text_highlight_timer * 3.1415927f)) * 30.0f + 125.0f;
            }
            sprintf(buf, "# %s", getGameOrFrontText(missionObjectiveTextIds[gCurrentLevel][menu->action]));
            k = 2;
            for (col = 0; buf[k] != '\0'; k++, col++) {
                if (col > wrap) {
                    for (col = k; col > 0; col--) {
                        if (buf[col] == ' ') {
                            // Starting the scan at the space (known non-zero) lets cse drop the loop's
                            // first test; the duplicated test also keeps its buf address out of s3.
                            for (tmp = col; buf[tmp] != '\0'; tmp++) {
                            }
                            while (col < tmp) {
                                buf[tmp + 3] = buf[tmp];
                                tmp--;
                            }
                            buf[col++] = '\n';
                            buf[col++] = ' ';
                            buf[col++] = ' ';
                            buf[col] = ' ';
                            k += 3;
                            col = k - col;
                            break;
                        }
                    }
                }
            }
            buf[k++] = 'A';
            buf[k++] = '\n';
            buf[k] = 'A';
            buf[k + 1] = '\0';
            if ((D_main_bss_80130B15 >> menu->action) & 1) {
                buf[0] = '$';
                elem->rgba.r = 0x46;
                elem->rgba.g = 0xE1;
                elem->rgba.b = 0x46;
            }
            measurePlayerSlotTextLayout(D_main_bss_80139014, (struct ui_element_mk2 *)elem, 0x50, buf, 0, 0);
            elem->ypos = y;
            elem->count -= 2;
            for (k = 0; k <= elem->count; k++) {
                if (maxw < elem->xy[k].x) {
                    maxw = elem->xy[k].x;
                }
            }
            top = y + elem->xy[elem->count + 1].y;
            y += lineH / 3;
        } else if (fl & 0x1000) {
            n--;
            y += menu->action * lineH / 2;
            continue;
        } else if (fl & 0xE) {
            if (fl & 4) {
                tmp = gGameSettings.unlockAndSettingsFlags[s->player] & (1 << menu->arg);
            } else if (fl & 8) {
                tmp = gGameSettings.unlockAndSettingsFlags[1] & (1 << menu->arg);
            } else if (fl & 2) {
                tmp = D_mission_overlay_8010CA1C & (1 << menu->arg);
            } else {
                tmp = 1;
            }
            if (menu->flags & 0x100) {
                tmp = !tmp;
            }
            if ((menu->flags & 8) && menu->arg == 4 && gGameSettings.speechVolume == 0) {
                tmp = 0;
            }
            sprintf(buf, "%s  A", getGameOrFrontText(menu->action));
            measurePlayerSlotTextLayout(D_main_bss_80139014, (struct ui_element_mk2 *)elem, 0x50, buf, 0, 0);
            if (maxw < elem->xy[elem->count - 1].x + onOffW) {
                maxw = elem->xy[elem->count - 1].x + onOffW;
            }
            sprintf(buf, "%s\n%sAAA", getGameOrFrontText(menu->action), getGameOrFrontText(tmp ? 0x2C : 0x2D));
            measurePlayerSlotTextLayout(D_main_bss_80139014, (struct ui_element_mk2 *)elem, 0x50, buf, 0, 0);
            elem->ypos = y;
            elem->count -= 2;
        } else if (fl & 0x400) {
            sprintf(buf, "%sAA\nA%sAA", getGameOrFrontText(0x36), getGameOrFrontText(0x37));
            measurePlayerSlotTextLayout(D_main_bss_80139014, (struct ui_element_mk2 *)elem, 0x50, buf, 0, 0);
            elem->ypos = y;
            elem->count -= 2;
            y -= elem->xy[elem->count + 1].y;
        } else if (fl & 0x800) {
            sprintf(buf, "O\nAA");
            measurePlayerSlotTextLayout(D_main_bss_80139014, (struct ui_element_mk2 *)elem, 0x50, buf, 0, 0);
            *elem->texIds = s->barTexId;
            elem->ypos = y;
            if (menu->arg == 0) {
                if (menu->action == 0) {
                    tmp = gGameSettings.musicVolume;
                } else if (menu->action == 1) {
                    tmp = gGameSettings.soundFxVolume;
                } else {
                    tmp = gGameSettings.speechVolume;
                }
                elem->rgba.a = 0xFF;
                elem->xscale = barW * 0.0625f / 127.0f * tmp;
                if (elem->xscale < 0.01f) {
                    elem->xscale = 1.0f;
                    elem->rgba.a = 0;
                }
                elem->xpos = -barW / 2;
                elem->yscale = 0.8f;
                elem->flags |= 1;
                elem->ypos += 1.0f;
                y -= elem->xy[elem->count - 1].y;
            } else {
                elem->yscale = 1.0f;
                elem->rgba.b = 0;
                elem->rgba.g = 0;
                elem->rgba.r = 0;
                elem->rgba.a = 0x7F;
                elem->xscale = (barW + 2.0f) * 0.0625f;
                elem->xpos = -(barW + 2) / 2;
                elem->flags |= 1;
            }
            elem->count -= 2;
        } else {
            sprintf(buf, "%sA\nA", getGameOrFrontText(menu->action));
            measurePlayerSlotTextLayout(D_main_bss_80139014, (struct ui_element_mk2 *)elem, 0x50, buf, 0, 0);
            elem->count -= 2;
            if (menu->action == 0x31) {
                elem->xpos = -(getBootConfigField12() * 50) / 320;
            } else if (menu->action == 0x32) {
                elem->xpos = getBootConfigField12() * 50 / 320 - elem->xy[elem->count].x;
            } else {
                elem->xpos = -elem->xy[elem->count].x / 2;
            }
            elem->ypos = y;
        }
        y += elem->xy[elem->count + 1].y;
    }
    if (s->current_menu == 0 && top == 0) {
        top = s->menu_elements[1].ypos;
    }
    if (top > 0) {
        y -= top;
        tmp = (ctx->ui->height / 2 - top) / 2 + ctx->ui->height / 10;
        if (tmp < 16) {
            tmp = 16;
        }
        tmp -= ctx->ui->height / 2;
    }
    if (s->current_menu != 0) {
        if (s->current_menu != 1) {
            if (s->current_menu == 2) {
                menu = pauseMenuAudioSettings;
            } else {
                menu = pauseMenuAbortLevel;
            }
        } else {
            menu = pauseMenuGameSettings;
        }
    } else {
        menu = pauseMenuMissionObjectives;
    }
    for (n = 0; menu->flags != 0xFFFF; n++, menu++) {
        elem = &s->menu_elements[n];
        if (menu->flags & 0x1000) {
            n--;
            continue;
        }
        if (menu->flags & 0x10) {
            if (missionObjectiveTextIds[gCurrentLevel][menu->action] == 0 ||
                ((gMissionState.hiddenObjectiveFlags >> menu->action) & 1)) {
                n--;
                continue;
            }
            elem->xpos = -maxw / 2;
        } else if (menu->flags & 0xE) {
            elem->count--;
            for (k = 0; k < elem->count; k++) {
                if (elem->xy[0].y < elem->xy[k].y) {
                    break;
                }
            }
            for (; k < elem->count; k++) {
                elem->xy[k].x = maxw - (elem->xy[elem->count].x - elem->xy[k].x);
                elem->xy[k].y = elem->xy[0].y;
            }
            elem->xpos = -maxw / 2;
        } else if (menu->flags & 0x400) {
            for (k = 0; k < elem->count; k++) {
                if (elem->xy[0].y < elem->xy[k].y) {
                    break;
                }
            }
            ids = elem->texIds;
            ids[k] = 0xFFFF;
            ids[k - 1] = 0xFFFF;
            ids[k - 2] = 0xFFFF;
            elem->xpos = -barW / 2 - elem->xy[k - 1].x;
            tmp = elem->xy[k - 1].x + barW;
            for (; k < elem->count; k++) {
                elem->xy[k].x += tmp;
                elem->xy[k].y = elem->xy[0].y;
            }
        }
        if (top > 0) {
            if (elem->ypos < top) {
                elem->ypos = tmp + elem->ypos;
            } else {
                elem->ypos = ((ctx->ui->height / 2 - y) / 2 - top) + elem->ypos;
            }
        } else {
            elem->ypos += -y / 2;
        }
    }
    if (n > 0 && s->dimState == 3) {
        if ((s->menu_elements[n - 1].next = ctx->ui->uiHead) != NULL) {
            s->menu_elements[n - 1].next->prev = &s->menu_elements[n - 1];
        }
        s->menu_elements[0].prev = NULL;
        ctx->ui->uiHead = s->menu_elements;
    }
    {
        f32 f1;
        f32 f2;
        f32 s1;
        f32 s2;
        f32 s3;
        f32 s4;
        f32 (*m)[3];
        struct meshdef0_inner *mesh;

        extractOrthonormalFrameFromStruct(frame, D_main_bss_80138D18.cam->mtx);
        frame[0][0] += frame[1][0];
        frame[0][1] += frame[1][1];
        frame[0][2] += frame[1][2];
        mat34CrossRowsAndCopyPos(s->mini_meshdef0.mtx, frame, 1.0f);
        zmemcpy((u8 *)s->mini_meshdef0.mtx, (u8 *)D_main_bss_80138D18.cam->mtx, 0x30);
        addVec3At0x24(s->mini_meshdef0.mtx, s->mini_meshdef0.mtx[0][2], s->mini_meshdef0.mtx[1][2],
                      s->mini_meshdef0.mtx[2][2]);
        f1 = 2.0f * s->dimFade;
        if (f1 > 1.0f) {
            f1 = 1.0f;
        }
        s->face.vertex_colors.a = f1 * 128.0f;
        s->mini_meshdef0.next_meshdef0_pointer = *ctx->meshList;
        if (s->mini_meshdef0.next_meshdef0_pointer != NULL) {
            s->mini_meshdef0.next_meshdef0_pointer->prev_meshdef0_pointer =
                (struct meshdef0 *)&s->mini_meshdef0;
        }
        s->mini_meshdef0.prev_meshdef0_pointer = NULL;
        *ctx->meshList = (struct meshdef0_inner *)&s->mini_meshdef0;
        f1 = (1.0f - (cosf(s->dimFade * 3.1415927f) + 1.0f) * 0.5f) * 0.18f;
        f2 = (1.0f - (cosf(s->dimFade * 3.1415927f) + 1.0f) * 0.5f) * 360.0f;
        if (f1 > 0.01f) {
            // needed to match: through a temporary, the light's lui lands in sinf's delay slot, not bc1f's
            {
                f32 t = sinf(s->dimPhase);
                D_mission_overlay_80109F24.dir[0] = t;
            }
            n = 0; // n doubles as the flip flag (the target keeps it in n's register, s6)
            D_mission_overlay_80109F24.dir[1] = cosf(s->dimPhase);
            D_mission_overlay_80109F24.dir[2] = 0.0f;
            normalize_vector(D_mission_overlay_80109F24.dir);
            if (f2 > 90.0f && f2 < 270.0f) {
                n = 1;
            }
            // Both sines of each pair are taken before the products (separate temporaries match the registers).
            s1 = sinf(s->medal_timer * 30.0f / 39.0f);
            s2 = sinf(s->medal_timer * 30.0f / 67.0f);
            rot[0] = (s1 * 2.5f + s2 * 1.2f) * 0.8f;
            s3 = sinf(s->medal_timer * 30.0f / 47.0f);
            s4 = sinf(s->medal_timer * 30.0f / 53.0f);
            rot[1] = f2 + (s3 * 2.5f + s4 * 1.1f) * 0.8f;
            rot[2] = 0.0f;
            m = s->medal->mesh.mtx;
            mesh = &s->medal->mesh;
            initVec4TripletFromArgs(m, f1, f1, f1);
            composeRotationMatrixSlot0(m, rot[0]);
            // needed to match: mesh->mtx (not m) loads a0 before the conditional, as the target does
            composeRotationMatrixSlot1(mesh->mtx, rot[1] + (n ? 0.0f : 180.0f));
            addVec3At0x24(mesh->mtx, 0.0f, 0.0f, 1.0f);
            if ((s->medal->mesh.next_meshdef0_pointer = (struct meshdef0 *)*ctx->overlayList) != NULL) {
                s->medal->mesh.next_meshdef0_pointer->inner.prev_meshdef0_pointer = (struct meshdef0 *)&s->medal->mesh;
            }
            *ctx->overlayList = &s->medal->mesh;
            s->medal->mesh.prev_meshdef0_pointer = NULL;
            if (s->medalModel != NULL) {
                (*s->medalModel)->light = &D_mission_overlay_80109F24;
                rot[0] = cosf(s->medal_timer * 30.0f * 1.1f * 3.1415927f / 180.0f) * 0.1f;
                rot[1] = sinf(s->medal_timer * 30.0f * 1.3f * 3.1415927f / 180.0f) * 0.1f;
                rot[2] = sinf(s->medal_timer * 30.0f * 3.1415927f / 180.0f) * 0.1f - 0.0f; // target subtracts 0.0f
                trackResourceListWithMappingTables((struct OverlayMeshModel *)*s->medalModel,
                                                   (f32 *)s->medal->mesh.mtx, rot);
            }
            ctx->ui->unk04 = NULL;
        }
    }
}

void spawnHudNpc(void) {
    s32 var_a0;
    s32 var_v0;
    u32 var_a1;

    var_a1 = 0;
    for (var_a0 = 0; var_a0 < 4; var_a0++) {
        if (missionObjectiveTextIds[gCurrentLevel][var_a0] != 0) var_a1++;
    }
    gMissionState.numMissionObjectives = var_a1;
    D_mission_overlay_8010BFD0 = spawnNpcOfType((npc_update)handleHUD, NULL, 4U, 0x64U);
}

void broadcastSceneShutdownAndCleanup(void) {
    slotDispatcherIter(D_mission_overlay_8010BFD0, 0xC, NULL);
    getAvailableShipsForLevel();
}

void broadcastSceneEventWithPayload(struct rgba *arg0, f32 arg1) {
    D_mission_overlay_8010BFD8 = *arg0;
    slotDispatcherIter(D_mission_overlay_8010BFD0, 5, (UNIDENTIFIED_TYPE *)&arg1);
}

void setRenderObjectTargetOrClear(struct UnkRenderTargetObject *arg0, u16 arg1, struct rgba *arg2) {
    if (arg1 != 0xFFFF) {
        arg0->unk28 = arg1 << 16;
        arg0->unk20 &= ~0x100;
        arg0->unk44 = *arg2;
    } else {
        arg0->unk20 |= 0x100;
    }
}

f32 getPlayerHealthPercentage(s32 arg0) {
    if ((gPlayers[arg0].inner.currentHealth <= 0.0f)) {
        return 0.0f;
    } else {
        return gPlayers[arg0].inner.currentHealth / gPlayers[arg0].inner.maxHealth;
    } 
}

s32 probeNumberedAssetFilename(char *arg0, char *arg1, s32 arg2) {
    s32 var_a0;
    char *var_s0;
    char temp_s2;

    if (arg1 != NULL) {
        rs_strcpy(arg0, arg1);
    }
    var_a0 = 0;
    var_s0 = arg0;
    for (; arg0[var_a0] != '\0'; var_a0++) {
        if (arg0[var_a0] == '/') var_s0 = &arg0[var_a0 + 1];
    }
    temp_s2 = *var_s0;
    *var_s0 = arg2 + '0';
    if (get_manifest_entry_type(D_main_bss_80137CFC, arg0) != 1) {
        *var_s0 = temp_s2;
        return 0;
    }
    return 1;
}

INCLUDE_ASM("asm/nonmatchings/mission_overlay/hud_and_pause_menu", fake_func_800C41AC);

// Garbage words in the .rodata alignment padding after runPauseMenuStateMachine's last literal (1.3f).
__asm__(".section .rodata\n"
        ".word 0xA3C20000\n"
        ".word 0x93C20000\n"
        ".section .text\n");
