#include "common.h"

#include "PR/gu.h"

#include "game_settings.h"
#include "levels.h"
#include "mission_state.h"
#include "player.h"
#include "secondary_weapons.h"

#include "main/bss_80130B10.h"
#include "main/bss_80130BD0.h"

#include "main/04080.h"
#include "main/08510.h"
#include "main/1D000.h"
#include "main/3F160.h"
#include "main/67690.h"
#include "main/6E500.h"
#include "main/84830.h"
#include "mission_overlay/0BF800.h"
#include "mission_overlay/0FAE50.h"
#include "mission_overlay/0C0390.h"
#include "mission_overlay/0C4DB0.h"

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

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0C0390", D_mission_overlay_800A6250);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0C0390", D_mission_overlay_800A6260);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0C0390", D_mission_overlay_800A626C);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0C0390", D_mission_overlay_800A627C);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0C0390", D_mission_overlay_800A628C);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0C0390", D_mission_overlay_800A6298);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0C0390", D_mission_overlay_800A62A4);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0C0390", D_mission_overlay_800A62B0);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0C0390", D_mission_overlay_800A62BC);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0C0390", D_mission_overlay_800A62C8);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0C0390", D_mission_overlay_800A62D0);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0C0390", D_mission_overlay_800A62D8);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0C0390", D_mission_overlay_800A62E0);

void updateHudHealthIndicator(struct func_800C0084_type *arg0, f32 arg1) {
    f32 temp_fa0;
    f32 temp_fv0;
    f32 temp_fv1;
    f32 var_fs0;
    f32 permuter;
    f32 magic;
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
        permuter = (2.0f * arg0->unk23C);
        magic = (cosf(2.0f * (permuter * 3.1415927f)) + 1.0f);
        arg0->upperHealthIndicatorColor.a *= (magic * 0.5f);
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


INCLUDE_ASM("asm/nonmatchings/mission_overlay/0C0390", handleHUD);

// !! NOTE !! This function required making changes to modern-asn64 to match properly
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

struct PauseScreenHud {
    /* 0x000 */ u8 pad000[0x234];
    /* 0x234 */ s32 player;
    /* 0x238 */ u8 pad238[0x20];
    /* 0x258 */ u8 dimState;
    /* 0x25C */ f32 dimFade;
    /* 0x260 */ f32 dimPhase;
    /* 0x264 */ u8 pad264[0x7BC - 0x264];
    /* 0x7BC */ u16 savedBFA8[4];
    /* 0x7C4 */ u8 objectiveSpeechIdx;
    /* 0x7C5 */ u8 objectiveSpoken;
    /* 0x7C6 */ u8 pad7C6[0xC78 - 0x7C6];
    struct {
        /* 0xC78 */ void *next_meshdef0_pointer;
        /* 0xC7C */ void *prev_meshdef0_pointer;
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

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0C0390", runPauseMenuStateMachine);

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

struct UnkRenderTargetObject {
    u8 pad00[0x20];
    u32 unk20;
    u8 pad24[4];
    s32 unk28;
    u8 pad2C[0x18];
    struct rgba unk44;
};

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
    var_s0 = arg0;
    for (var_a0 = 0; arg0[var_a0] != '\0'; var_a0++) {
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

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0C0390", fake_func_800C41AC);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0C0390", D_mission_overlay_800A6724);
