#include "common.h"

#include "controller_settings.h"
#include "game_settings.h"
#include "hmp.h"
#include "levels.h"
#include "player.h"

#include "main/033C0.h"
#include "main/1D000.h"
#include "main/3F160.h"
#include "main/98960.h"
#include "mission_overlay/0AEFF0.h"
#include "mission_overlay/0BF800.h"

// Interim BSS externs
extern u32 D_mission_overlay_8010B740[];
extern u8  D_mission_overlay_8010B780[];
extern f32 D_mission_overlay_8010B7A0;

u32 D_mission_overlay_80109680[] = {
    0x0000010F,
    0x00000110,
    0x00000111,
    0x00000113,
    0x00000114,
    0x00000115,
};

u32 D_mission_overlay_80109698[] = {
    0x000001E4,
    0x000001F7,
    0x000001E8,
    0x00000221,
    0x000001EE,
    0x00000222,
};

f32 D_mission_overlay_801096B0 = 0.0f;

u32 D_mission_overlay_801096B4 = 0xFFFFFFFF;

u8  D_mission_overlay_801096B8 = 0x01;

u8  D_mission_overlay_801096B9 = 0x00;

u16 D_mission_overlay_801096BC[] = {
    0x00FA,
    0x00C8,
    0x012C,
    0x0190,
    0x0064,
    0x00FA,
    0x00FA,
    0x00FA,
    0x03E8,
    0x00FA,
    0x00FA,
    0x0FA0,
    0x07D0,
    0x0000,
};

u16 D_mission_overlay_801096D8[] = {
    0x0014,
    0x0014,
    0x0014,
    0x0014,
    0x0014,
    0x0014,
    0x0014,
    0x0014,
    0x0014,
    0x0014,
    0x0014,
    0x0014,
    0x0014,
    0x0000,
};

u16 D_mission_overlay_801096F4[] = {
    0x001E,
    0x000A,
    0x0014,
    0x001E,
    0x000A,
    0x0014,
    0x001E,
    0x0014,
    0x003C,
    0x0014,
    0x001E,
    0x012C,
    0x0028,
    0x0000,
};

u16 D_mission_overlay_80109710[] = {
    0x0014,
    0x0028,
    0x001E,
    0x0014,
    0x0028,
    0x001E,
    0x0014,
    0x0028,
    0x000A,
    0x0014,
    0x0014,
    0x012C,
    0x0014,
    // DO NOT DELETE US WE ARE REQUIRED FOR MATCHING
    0x96A8,
    0x4602,
    0x0002,
};

struct RumbleTrailEntry {
    u16 unk0;
    u16 unk2;
    u16 *unk4;
    u16 *unk8;
};

extern u8 D_mission_overlay_8010BBD0[][12];
extern u16 D_mission_overlay_8010B7B0[13][20];
extern u16 D_mission_overlay_8010B9C0[13][20];
extern u32 D_main_bss_80130B50;
extern u32 D_mission_overlay_8010CA20;
f32 vec3Length(Vec3f);
void playSpeechClip(u32, s32, f32, s32);
u16 rand(void);

#define INNER_VEL(p) ((f32 *)&(p)->unk178[8])
#define INNER_FLAGS180(p) (*(u16 *)&(p)->unk178[2])

static inline void scheduleSceneFormatMessageTimedInline(struct inner_player_struct *arg0, s32 arg1) {
    if (D_main_bss_80130B50 & 0x60) {
        return;
    }
    if (D_mission_overlay_8010CA20 != 0) {
        return;
    }
    if (arg1 < arg0->unk1C4 && isRumbleSlotActive(((u8 *)&arg0->unk0B8)[3])) {
        return;
    }
    if (arg0->unk1C0 != -1) {
        stopRumbleEffect(arg0->unk1C0);
    }
    arg0->unk1C0 = startRumbleEffect(((u8 *)&arg0->unk0B8)[3], (UNIDENTIFIED_TYPE *)D_mission_overlay_8010BBD0[arg1]);
    if (arg0->unk1C0 != -1) {
        arg0->unk1C4 = arg1;
    }
}

void initPlayerCraftTrailBuffers(struct inner_player_struct *arg0) {
    struct RumbleTrailEntry *entry;
    s32 i;
    s32 j;
    f32 a;
    f32 b;

    serviceRumblePakMotors();
    clearControllerPakPresence(((u8 *)&arg0->unk0B8)[3]);
    arg0->unk1C4 = 0;
    arg0->unk1C0 = -1;
    for (i = 0; i < 13; i++) {
        entry = &((struct RumbleTrailEntry *)D_mission_overlay_8010BBD0)[i];
        entry->unk0 = D_mission_overlay_801096BC[arg0->unk0B8];
        entry->unk2 = D_mission_overlay_801096D8[arg0->unk0B8];
        entry->unk4 = D_mission_overlay_8010B7B0[i];
        entry->unk8 = D_mission_overlay_8010B9C0[i];
        a = D_mission_overlay_801096F4[i];
        b = D_mission_overlay_80109710[i];
        for (j = 0; j < D_mission_overlay_801096D8[arg0->unk0B8]; j++) {
            D_mission_overlay_8010B7B0[i][j] = a;
            D_mission_overlay_8010B9C0[i][j] = b;
            a *= 1.1f;
            b *= 0.9f;
        }
    }
}

struct UnkVec3f {
    f32 x, y, z;
};

struct UnkPlayerMtx {
    f32 m[0xA8];
};

extern struct UnkPlayerMtx D_main_bss_8013800C[];
extern Vec3f D_main_bss_80137CE8;
extern f32 D_mission_overlay_8010B790;
extern f32 D_mission_overlay_8010B794;
extern f32 D_mission_overlay_8010B798;
extern f32 D_mission_overlay_8010B79C;
void clampVec3ToUnitIfLongerThan(Vec3f);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0AEFF0", computeCraftSelectTurnFromInput);

#if 0
// NON_MATCHING: score 4 - scheduling only: target keeps abs.s before the dist>0 branch, C moves it into the bc1f delay slot
void computeCraftSelectTurnFromInput(struct inner_player_struct *arg0, f32 arg1) {
    Vec3f a;
    struct UnkVec3f b;
    f32 *pos;
    struct UnkPlayerMtx *mtx;
    f32 dist;
    f32 tilt;
    f32 dot;
    f32 ang;

    pos = &arg0->posX;
    dist = 0.0f;
    if (pos[0] < D_mission_overlay_8010B790) {
        dist = D_mission_overlay_8010B790 - pos[0];
    }
    if (D_mission_overlay_8010B794 < pos[0]) {
        dist = pos[0] - D_mission_overlay_8010B794;
    }
    if (pos[2] < D_mission_overlay_8010B798) {
        dist = D_mission_overlay_8010B798 - pos[2];
    }
    if (D_mission_overlay_8010B79C < pos[2]) {
        dist = pos[2] - D_mission_overlay_8010B79C;
    }
    mtx = &D_main_bss_8013800C[arg0->unk0B8];
    a[0] = mtx->m[0];
    a[1] = mtx->m[3];
    a[2] = mtx->m[6];
    b.x = 0.0f;
    b.y = -1.0f;
    b.z = 0.0f;
    tilt = fabsf(sinfApprox(vec3Dot(a, (f32 *)&b)) * 57.29578f);
    if (dist > 0.0f) {
        INNER_FLAGS180(arg0) |= 2;
        a[0] = D_main_bss_80137CE8[0] - pos[0];
        a[1] = D_main_bss_80137CE8[1] - pos[1];
        a[2] = D_main_bss_80137CE8[2] - pos[2];
        a[1] = 0.0f;
        clampVec3ToUnitIfLongerThan(a);
        b = *(struct UnkVec3f *)&arg0->unk010;
        b.y = 0.0f;
        clampVec3ToUnitIfLongerThan((f32 *)&b);
        dot = vec3Dot((f32 *)&b, a);
        dist = a[0] * b.z - a[2] * b.x;
        if (dot < 0.9961946f && tilt < 10.0f) {
            ang = 90.0f - sinfApprox(dot) * 57.29578f;
            if (dist < 0.0f) {
                arg0->unk0CC[3] = ang * arg1;
            } else {
                arg0->unk0CC[3] = -(ang * arg1);
            }
        }
    } else {
        INNER_FLAGS180(arg0) &= ~2;
    }
}
#endif

void populateCutsceneSubtitleTextIds(void) {
    s32 var_v1;
    s32 why;
    u32 temp;

    for (var_v1 = 0xD; var_v1 >= 0; var_v1--) {
        do {why = var_v1;} while(0); // Permuter magic
        D_mission_overlay_8010B780[why] = 0;
    }
    D_mission_overlay_8010B740[0]  = gGameSettings.currentLevel != LEVEL_CALAMARI ? 0x104 : 0x28C;
    D_mission_overlay_8010B740[1]  = gGameSettings.currentLevel != LEVEL_CALAMARI ? 0x272 : 0x28C;
    D_mission_overlay_8010B740[2]  = gGameSettings.currentLevel != LEVEL_CALAMARI ? 0x134 : 0x28C;
    D_mission_overlay_8010B740[3]  = gGameSettings.currentLevel != LEVEL_CALAMARI ? 0x122 : 0x206;
    D_mission_overlay_8010B740[4]  = gGameSettings.currentLevel != LEVEL_CALAMARI ? 0x123 : 0x207;
    D_mission_overlay_8010B740[5]  = gGameSettings.currentLevel != LEVEL_CALAMARI ? 0x124 : 0x208;
    D_mission_overlay_8010B740[6]  = gGameSettings.currentLevel != LEVEL_CALAMARI ? 0x12B : 0x20F;
    D_mission_overlay_8010B740[7]  = gGameSettings.currentLevel != LEVEL_CALAMARI ? 0x12E : 0x212;
    D_mission_overlay_8010B740[8]  = gGameSettings.currentLevel != LEVEL_CALAMARI ? 0x12F : 0x213;
    D_mission_overlay_8010B740[9]  = gGameSettings.currentLevel != LEVEL_CALAMARI ? 0x12D : 0x211;
    D_mission_overlay_8010B740[10] = gGameSettings.currentLevel != LEVEL_CALAMARI ? 0x130 : 0x214;
    D_mission_overlay_8010B740[11] = gGameSettings.currentLevel != LEVEL_CALAMARI ? 0x131 : 0x28C;
    D_mission_overlay_8010B740[12] = gGameSettings.currentLevel != LEVEL_CALAMARI ? 0x132 : 0x28C;
    D_mission_overlay_8010B740[13] = gGameSettings.currentLevel != LEVEL_CALAMARI ? 0x133 : 0x28C;
}

void playRandomCutsceneVoiceLine(struct inner_player_struct *arg0) {
    s32 clip;
    f32 t;

    clip = D_mission_overlay_801096B4;
    if (D_mission_overlay_801096B0 > 0.0f) {
        return;
    }
    if ((f32)(rand() & 0x3F) * 0.015625f >= 0.5f) {
        return;
    }
    if (clip == D_mission_overlay_801096B4) {
        do {
            if (gGameSettings.currentLevel != LEVEL_CALAMARI) {
                clip = D_mission_overlay_80109680[(s32)((f32)(rand() & 0x3F) / 10.666667f)];
            } else {
                clip = D_mission_overlay_80109698[(s32)((f32)(rand() & 0x3F) / 10.666667f)];
            }
        } while (clip == D_mission_overlay_801096B4);
    }
    switch (arg0->unk0B4) {
        case 0:
        case 1:
        case 8:
            if (D_mission_overlay_801096B8 != 1) {
                break;
            }
            if ((f32)(rand() & 0x3F) * 0.015625f < 0.2f && D_mission_overlay_801096B4 != 0x112 &&
                arg0->currentHealth / arg0->maxHealth > 0.25f) {
                clip = 0x112;
                D_mission_overlay_801096B4 = clip;
                goto play;
            }
            if ((f32)(rand() & 0x3F) * 0.015625f < 0.1f) {
                do {
                    t = (f32)(rand() & 0x3F) * 0.03125f;
                    clip = gGameSettings.currentLevel != LEVEL_CALAMARI ? t + 265.0f : t + 652.0f;
                } while (clip == D_mission_overlay_801096B4);
                if (clip != D_mission_overlay_801096B4 && clip != 0x28C) {
                    playSpeechClip(clip, 0x73, 0.0f, 0);
                    D_mission_overlay_801096B4 = clip;
                    D_mission_overlay_801096B0 = 5.0f;
                }
                D_mission_overlay_801096B4 = clip;
                clip = (f32)(rand() & 0x3F) * 0.03125f + (gGameSettings.currentLevel != LEVEL_CALAMARI ? 620.0f : 652.0f);
                goto play;
            }
            if ((f32)(rand() & 0x3F) * 0.015625f < 0.1f) {
                clip = gGameSettings.currentLevel != LEVEL_CALAMARI ? 0x102 : 0x28C;
                break;
            }
            goto play;
    }
    D_mission_overlay_801096B4 = clip;
play:
    playSpeechClip(clip, 0x73, 0.0f, 1);
    D_mission_overlay_801096B0 = 5.0f;
}

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0AEFF0", integrateCraftVelocityAndCollide);

#if 0
// NON_MATCHING: score 1 - code is byte-identical; only diff is the target .s writing lw v0,0xB50(v0) as a literal (unpaired %hi) where C emits a %lo reloc, so the final ROM bytes match
void integrateCraftVelocityAndCollide(struct inner_player_struct *arg0, f32 arg1) {
    f32 speed;

    arg0->posX += INNER_VEL(arg0)[0] * arg1;
    arg0->posY += INNER_VEL(arg0)[1] * arg1;
    arg0->posZ += INNER_VEL(arg0)[2] * arg1;
    if (INNER_VEL(arg0)[0] != 0.0f || INNER_VEL(arg0)[1] != 0.0f || INNER_VEL(arg0)[2] != 0.0f) {
        speed = vec3Length(INNER_VEL(arg0));
        if (speed < 10.0f) {
            scheduleSceneFormatMessageTimedInline(arg0, 3);
        } else if (speed < 20.0f) {
            scheduleSceneFormatMessageTimedInline(arg0, 2);
        } else {
            scheduleSceneFormatMessageTimedInline(arg0, 1);
        }
    }
    INNER_VEL(arg0)[0] = INNER_VEL(arg0)[1] = INNER_VEL(arg0)[2] = 0.0f;
}
#endif

extern u32 D_mission_overlay_8010CA20;

struct UnkPlayerFlags184 {
    u8 pad000[0x184];
    u16 unk184;
    u8 pad186[0x11A];
};
s32 isTerrainCellBlockedAtWorldXz(f32, f32, void *);
s32 play3DSoundEvent(void *, f32 *, f32 *, f32, f32, s32, s32, s32, s32);
extern u8 D_main_bss_80138058[];

void playCutsceneObjectImpactSound(struct inner_player_struct *arg0) {
    s32 r;

    if (arg0->unk24C == 0 && D_mission_overlay_8010CA20 == 0 &&
        (((struct UnkPlayerFlags184 *)gPlayers)[arg0->unk0B8].unk184 & 1)) {
        arg0->unk24C = 1;
        r = isTerrainCellBlockedAtWorldXz(arg0->posX, arg0->posZ, D_main_bss_80138058);
        switch (r) {
            case 0:
            default:
                play3DSoundEvent(&arg0->unk208, &arg0->posX, &arg0->unk028, 18.0f, 0.6f, 15, 0x7E, 0x7D, 0x50);
                break;
            case 1:
                play3DSoundEvent(&arg0->unk208, &arg0->posX, &arg0->unk028, 18.0f, 0.6f, 15, 0x7F, 0x7D, 0x50);
                break;
        }
    }
}

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0AEFF0", tickCutsceneObject);

struct SceneObjectEntry {
    u16 type;          /* 0x00 */
    u8  pad02[0xE];
    Vec3f pos;         /* 0x10 */
    u8  pad1C[0x44];
    s32 booleanIndex;  /* 0x60 */
    s32 countIndex;    /* 0x64 */
    s32 countMin;      /* 0x68 */
};

struct SceneObjectList {
    u32 count;
    struct SceneObjectEntry **items;
};

extern struct SceneObjectList *D_main_bss_801375D8;
extern s32 gObjectiveCounts[0x80];
extern u8  gObjectiveBooleans[0x80];
f32 vec3Length(Vec3f);

struct SceneObjectEntry *findNearestSceneObjectToPoint(f32 *arg0) {
    struct SceneObjectEntry *obj;
    struct SceneObjectEntry *best;
    u32 i;
    f32 bestDist;
    f32 dist;
    Vec3f delta;

    bestDist = 1e7f;
    best = NULL;
    for (i = 0; i < D_main_bss_801375D8->count; i++) {
        obj = D_main_bss_801375D8->items[i];
        if (obj->type != 2) {
            continue;
        }
        if (obj->booleanIndex != 0 && gObjectiveBooleans[obj->booleanIndex - 1] == 0) {
            continue;
        }
        if (obj->countIndex != 0 && gObjectiveCounts[obj->countIndex - 1] < obj->countMin) {
            continue;
        }
        delta[0] = arg0[0] - obj->pos[0];
        delta[1] = arg0[1] - obj->pos[1];
        delta[2] = arg0[2] - obj->pos[2];
        dist = vec3Length(delta);
        if (dist < bestDist) {
            bestDist = dist;
            best = obj;
        }
    }
    return best;
}

struct LevelStartItem {
    u8 pad00[0x10];
    struct UnkVec3f pos;  /* 0x10 */
    struct UnkVec3f rot;  /* 0x1C */
    u8 pad28[0x5C];
    f32 rangeMin;         /* 0x84 */
    f32 rangeMax;         /* 0x88 */
    f32 margin;           /* 0x8C */
};

extern struct hmp_context D_main_bss_80136DC0;
extern f32 D_mission_overlay_8010B7A4;
void *getLevelDatItemByName(char *);
f32 wrapAngleToCyclicRange(f32, f32, void *, s32);
void buildTransformMatrixFromEulerAngles(Mat4x3, f32, f32, f32);
void extractOrthonormalFrameFromStruct(Mat4x3, Mat4x3);
void computeAngleToTargetFromTransform(Mat4x3, Vec3f, Vec3f);
void clearObjectFlagBit4(struct D_80130BB8_type *);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0AEFF0", loadPlayerStartPosition);

#if 0
// NON_MATCHING: score 3 - only diff: target loads item->margin twice (lwc1 140(a0) x2), C CSEs the second into mov.s
void loadPlayerStartPosition(struct inner_player_struct *arg0, f32 *arg1) {
    struct UnkVec3f rot;
    struct SceneObjectEntry *obj;
    struct LevelStartItem *item;
    f32 margin;

    if (arg1 == NULL || (obj = findNearestSceneObjectToPoint(arg1)) == NULL) {
        item = getLevelDatItemByName("player_StartPosition");
        if (item != NULL) {
            arg0->posX = item->pos.x;
            arg0->posY = item->pos.y;
            arg0->posZ = item->pos.z;
            rot = item->rot;
            D_mission_overlay_8010B790 = D_main_bss_80136DC0.unk20[0] + item->margin;
            margin = ((f32 *)&item->rangeMin)[2];
            D_mission_overlay_8010B794 = D_main_bss_80136DC0.unk20[1] - margin;
            D_mission_overlay_8010B798 = D_main_bss_80136DC0.unk2C[0] + margin;
            D_mission_overlay_8010B79C = D_main_bss_80136DC0.unk2C[1] - margin;
            if (item->rangeMin < item->rangeMax) {
                D_mission_overlay_8010B7A0 = item->rangeMin;
                D_mission_overlay_8010B7A4 = item->rangeMax;
            } else {
                D_mission_overlay_8010B7A0 = -15.0f;
                D_mission_overlay_8010B7A4 = 15.0f;
            }
        } else {
            arg0->posX = D_main_bss_80136DC0.unk20[0] + (D_main_bss_80136DC0.unk20[1] - D_main_bss_80136DC0.unk20[0]) * 0.5f;
            arg0->posZ = D_main_bss_80136DC0.unk2C[0] + (D_main_bss_80136DC0.unk2C[1] - D_main_bss_80136DC0.unk2C[0]) * 0.5f;
            arg0->posY = wrapAngleToCyclicRange(arg0->posX, arg0->posZ, D_main_bss_80138058, 0) - 10.0f;
            D_mission_overlay_8010B7A0 = -15.0f;
            D_mission_overlay_8010B7A4 = 15.0f;
            rot.x = 0.0f;
            rot.y = 0.0f;
            rot.z = 1.0f;
            D_mission_overlay_8010B790 = D_main_bss_80136DC0.unk20[0] + 15.0f;
            D_mission_overlay_8010B794 = D_main_bss_80136DC0.unk20[1] - 15.0f;
            D_mission_overlay_8010B798 = D_main_bss_80136DC0.unk2C[0] + 15.0f;
            D_mission_overlay_8010B79C = D_main_bss_80136DC0.unk2C[1] - 15.0f;
        }
    } else {
        arg0->posX = obj->pos[0];
        arg0->posY = obj->pos[1];
        arg0->posZ = obj->pos[2];
        rot = *(struct UnkVec3f *)&obj->pad1C;
    }
    buildTransformMatrixFromEulerAngles((void *)&D_main_bss_8013800C[arg0->unk0B8], 0.0f, 0.0f, 0.0f);
    composeRotationMatrixSlot0((void *)&D_main_bss_8013800C[arg0->unk0B8], rot.x);
    composeRotationMatrixSlot1((void *)&D_main_bss_8013800C[arg0->unk0B8], rot.y);
    composeRotationMatrixSlot2((void *)&D_main_bss_8013800C[arg0->unk0B8], rot.z);
    D_main_bss_8013800C[arg0->unk0B8].m[9] = arg0->posX;
    D_main_bss_8013800C[arg0->unk0B8].m[10] = arg0->posY;
    D_main_bss_8013800C[arg0->unk0B8].m[11] = arg0->posZ;
    extractOrthonormalFrameFromStruct((void *)&arg0->posX, (void *)&D_main_bss_8013800C[arg0->unk0B8]);
    computeAngleToTargetFromTransform((void *)&D_main_bss_8013800C[arg0->unk0B8], (f32 *)&rot, arg0->unk0CC);
    clearObjectFlagBit4(getNpcContextByIndex(arg0->unk0B6));
}
#endif


#define INNER_TIMER184(p) (*(f32 *)&(p)->unk178[3])

struct UnkPlayerVec2A0 {
    struct UnkVec3f v;
    u8 pad0C[0x294];
};

struct UnkSceneSlotTarget {
    u16 unk0;
    u16 unk2;
    u16 unk4;
    u8 pad06[0xA];
    f32 pos[3];     /* 0x10 */
    u8 pad1C[0xA4];
    void *unkC0;    /* 0xC0 */
    u8 padC4[0x14];
    f32 unkD8;      /* 0xD8 */
};

struct UnkSceneSlot144 {
    u8 pad00[4];
    struct UnkSceneSlotTarget *unk4;
    u8 pad08[0x13C];
};

extern struct UnkPlayerVec2A0 D_main_bss_8013803C[];
extern struct UnkSceneSlot144 D_main_bss_80138D18[];
extern u8 D_mission_overlay_8010CA18;
extern u32 D_mission_overlay_8010C9E0;
void orthonormalizeFrame(Mat4x3);
void scaleVec3ByScalar(Vec3f, f32, Vec3f);
void mat34CrossRowsAndCopyPos(Mat4x3, Mat4x3, f32);
void mat3x4Multiply(Mat4x3, Mat4x3, Mat4x3);

static inline void updateCraftScaledMatrix(struct inner_player_struct *arg0) {
    struct UnkPlayerMtx *m;
    Mat4x3 scaleMtx;

    m = &D_main_bss_8013800C[arg0->unk0B8];
    m->m[9] = arg0->posX;
    m->m[10] = arg0->posY;
    m->m[11] = arg0->posZ;
    if (arg0->unk0B4 == 5) {
        initVec4TripletFromArgs(scaleMtx, 0.021875f, 0.021875f, 0.021875f);
    } else {
        initVec4TripletFromArgs(scaleMtx, 0.0125f, 0.0125f, 0.0125f);
    }
    mat3x4Multiply((void *)m, (void *)scaleMtx, (void *)((u8 *)arg0->object + 0x28));
    D_main_bss_8013803C[arg0->unk0B8].v = *(struct UnkVec3f *)arg0->unk0CC;
}

static inline void destroySceneNpcsAndUnlinkInline(struct inner_player_struct *arg0) {
    u16 temp_a0;

    if (arg0->unk1CC != 0xFFFF) {
        while ((temp_a0 = getNextSlotNpcTypeId(arg0->unk1CC)) != 0xFFFF) {
            destroyNpcSlotByIndex(temp_a0);
        }
        destroyNpcSlotChain(arg0->unk1CC);
        arg0->unk1CC = 0xFFFFU;
    }
    if (arg0->unk24C != 0) {
        arg0->unk24C = 0U;
        factor5RemoveListNode(&arg0->unk208);
    }
}

struct UnkSlot3E0 {
    u8 pad[0x3E0];
};

extern struct UnkSlot3E0 D_main_bss_80138A28[];
void spawnRandomizedEffectBurst(struct inner_player_struct *);
void spawnWaterSprayDebrisAndBurst(f32 *, f32, f32, f32, f32, f32);
u16 spawnEffectNpcWithRampedScale(f32 *, u16, f32, f32, f32);
void spawnOrientedNpc(s32, f32 *, s32, u8 *, f32, f32, f32, f32);
void composeRandomRotationMatrix(Vec3f, Vec3f, f32, s32, s32, s32);
void scaleVec3ByRandomRange(Vec3f, f32, f32);
void spawnDebris1Npc(f32 *, f32 *, f32, f32, f32);
extern u32 D_mission_overlay_8010CA1C;
void resetHudInstancesAndUnbindNpcs(void);
void triggerPlayerVehicleSpecialSlotEffect(void);
void setObjectFlagBit4(struct D_80130BB8_type *);
void spawnNpcType0xAFromTemplate(f32 *, f32);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0AEFF0", D_mission_overlay_800A55C0);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0AEFF0", spawnSceneDebrisAndEffectCluster);

#if 0
// NON_MATCHING: score 39 - (delete the INCLUDE_RODATA D_800A55C0 line above when enabling) loop i++ hoisted into first rand delay slot, abs.s temps allocated differently, CurrentHealth=0 store scheduled later
void spawnSceneDebrisAndEffectCluster(struct inner_player_struct *arg0, u8 arg1) {
    Vec3f d;
    Vec3f dir;
    f32 rot[4];
    u8 color[4] = { 0x9C, 0x52, 0x10, 0xFF };
    f32 ground[10];
    struct UnkSceneSlotTarget *tgt;
    void *self;
    u16 flags;
    u16 f2;
    s32 i;
    s32 n;
    f32 len;
    f32 a;
    f32 b;

    flags = ((struct UnkPlayerFlags184 *)gPlayers)[arg0->unk0B8].unk184;
    if (flags & 0x10) {
        return;
    }
    if (flags & 0x20) {
        return;
    }
    resetHudInstancesAndUnbindNpcs();
    triggerPlayerVehicleSpecialSlotEffect();
    destroySceneNpcsAndUnlinkInline(arg0);
    arg0->unk1CC = allocateNpcSlot(NULL);
    wrapAngleToCyclicRange(arg0->posX, arg0->posZ, D_main_bss_80138058, (s32)ground);
    if (ground[1] <= arg0->posY) {
        arg0->posY = ground[1] - 0.125f;
    }
    f2 = INNER_FLAGS180(arg0);
    D_mission_overlay_8010CA1C |= 0x100;
    INNER_FLAGS180(arg0) = (f2 & 0xFFF6) | 0x190;
    arg0->unk02C = 0.0f;
    INNER_TIMER184(arg0) = 0.5f;
    setObjectFlagBit4(getNpcContextByIndex(arg0->unk0B6));
    arg0->unk0CC[29] = 0.0f;
    tgt = D_main_bss_80138D18[arg0->unk0B8].unk4;
    d[0] = arg0->posX - tgt->pos[0];
    d[1] = arg0->posY - tgt->pos[1];
    d[2] = arg0->posZ - tgt->pos[2];
    len = vec3Length(d);
    if (D_main_bss_80138D18[arg0->unk0B8].unk4->unk4 == 3) {
        goto burst;
    }
    if (!(tgt->unk0 & 0x10) && tgt->unk4 == 2 && len < 0.75f) {
        goto burst;
    }
    self = &D_main_bss_80138A28[arg0->unk0B8];
    if (tgt == self) {
        goto skip;
    }
    if (!(tgt->unk0 & 0x10)) {
        goto burst;
    }
    if (tgt->unk2 != 4) {
        goto burst;
    }
    if (tgt->unkC0 == self) {
        goto skip;
    }
burst:
    spawnRandomizedEffectBurst(arg0);
skip:
    arg0->currentHealth = 0.0f;
    scheduleSceneFormatMessageTimedInline(arg0, 12);
    wrapAngleToCyclicRange(arg0->posX, arg0->posZ, D_main_bss_80138058, (s32)ground);
    if (ground[1] <= arg0->posY) {
        arg0->posY = ground[1] - 0.125f;
    }
    if (arg0->unk24C != 0) {
        arg0->unk24C = 0;
        factor5RemoveListNode(&arg0->unk208);
    }
    if (arg1 == 1 && isTerrainCellBlockedAtWorldXz(arg0->posX, arg0->posZ, D_main_bss_80138058) == 1) {
        spawnWaterSprayDebrisAndBurst(&arg0->posX, 0.2f, 2.0f, 2.0f, 4.0f, 1.0f);
    } else {
        spawnEffectNpcWithRampedScale(&arg0->posX, arg0->unk0B6, 1.875f, 5.625f, 0.2f);
        spawnOrientedNpc(0x8002, &arg0->posX, 0, NULL, 0.1875f, 1.875f, 1.0f, 0.6f);
        spawnOrientedNpc(0x8001, &arg0->posX, 0, color, 0.1875f, 1.875f, 1.0f, 0.4f);
        n = (s16)((s16)rand() % 3) + 2;
        for (i = 0; i < n; i++) {
            a = fabsf(((f32)(rand() & 0x7F) - 64.0f) / 21.333334f + 1.0f);
            spawnNpcType0xAFromTemplate(&arg0->posX, a);
        }
    }
    n = (s16)((s16)rand() % 5) + 10;
    for (i = 0; i < n; i++) {
        composeRandomRotationMatrix(rot, dir, 2.0f, 60, 0, 0);
        scaleVec3ByRandomRange(dir, 3.0f, 4.0f);
        a = fabsf(((f32)(rand() & 0x7F) - 64.0f) / 12.8f) + 12.0f;
        b = fabsf(((f32)(rand() & 0x7F) - 64.0f) * 0.0078125f) + 0.5f;
        spawnDebris1Npc(&arg0->posX, dir, a, b, fabsf(((f32)(rand() & 0x7F) - 64.0f) / 320.0f) + 0.2f);
    }
}
#endif


extern u32 D_mission_overlay_8010CA1C;
void resetHudInstancesAndUnbindNpcs(void);
void triggerPlayerVehicleSpecialSlotEffect(void);
void spawnScatteredDebrisParticles(struct inner_player_struct *);
u16 spawnDestructionDebris(u16, f32 *, f32, f32, f32);
void setObjectFlagBit4(struct D_80130BB8_type *);
u16 rand(void);
void playSpeechClip(u32, s32, f32, s32);

void spawnNpcDestructionDebris(struct inner_player_struct *arg0) {
    u16 flags;
    s32 r;
    u16 npc;
    u16 f2;

    flags = ((struct UnkPlayerFlags184 *)gPlayers)[arg0->unk0B8].unk184;
    if (flags & 8) {
        return;
    }
    if (flags & 0x10) {
        return;
    }
    if (flags & 0x20) {
        return;
    }
    resetHudInstancesAndUnbindNpcs();
    triggerPlayerVehicleSpecialSlotEffect();
    f2 = INNER_FLAGS180(arg0);
    D_mission_overlay_8010CA1C |= 0x100;
    INNER_FLAGS180(arg0) = (f2 & 0xFFFE) | 8;
    if ((f32)(rand() & 0x3F) * 0.015625f < 0.5f) {
        arg0->unk0CC[29] = -60.0f;
    } else {
        arg0->unk0CC[29] = 60.0f;
    }
    arg0->currentHealth = 0;
    r = rand() & 3;
    if (r >= 3) {
        r = 2;
    }
    playSpeechClip(gGameSettings.currentLevel != LEVEL_CALAMARI ? r + 0x116 : r + 0x1FE, 0x73, 0.0f, 0x30);
    *(f32 *)&arg0->unk178[5] = 6.0f;
    spawnScatteredDebrisParticles(arg0);
    npc = spawnDestructionDebris(arg0->unk0B6, &arg0->posX, 1.0f, 20.0f, 3.0f);
    if (npc != 0xFFFF) {
        popNpcSlotFromTail(arg0->unk1CC, getNpcContextByIndex(npc));
    }
    setObjectFlagBit4(getNpcContextByIndex(arg0->unk0B6));
    scheduleSceneFormatMessageTimedInline(arg0, 11);
    if (arg0->unk24C != 0) {
        arg0->unk24C = 0;
        factor5RemoveListNode(&arg0->unk208);
    }
}

#define INNER_F18C(p) (*(f32 *)&(p)->unk178[5])

void integrateCraftVelocityAndCollide(struct inner_player_struct *, f32);
void spawnSceneDebrisAndEffectCluster(struct inner_player_struct *, u8);
u8 stepObjectOrientationTowardTarget(struct inner_player_struct *, f32, f32 *, f32 *, f32 *, u8 *);
void spawnSplineWalkerCraft(f32 *, f32, f32, s16);
void addScaledVec3ToVec3(Vec3f, Vec3f, f32, Vec3f);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0AEFF0", updateSplineCraftTransform);

#if 0
// NON_MATCHING: score 10 - target stores unk014 then reloads it before the 0.5 clamp (and uses bc1tl); C reuses the register
void updateSplineCraftTransform(struct inner_player_struct *arg0, f32 arg1) {
    struct UnkPlayerMtx *mtx;
    f32 accel;
    Vec4f q;
    Vec3f angles;
    u8 hit;
    u8 r;

    mtx = &D_main_bss_8013800C[arg0->unk0B8];
    arg0->unk014 += arg1 * (arg0->unk014 < 0.0f ? 0.5f : 0.25f);
    if (arg0->unk014 > 0.5f) {
        arg0->unk014 = 0.5f;
    }
    clampVec3ToUnitIfLongerThan(&arg0->unk010);
    quatFromAxisAngleSafe(q, &arg0->unk010, arg0->unk0CC[29] * arg1);
    rotateVec3ByQuat(q, &arg0->unk01C, &arg0->unk01C);
    clampVec3ToUnitIfLongerThan(&arg0->unk01C);
    orthonormalizeFrame((void *)&arg0->posX);
    mat34CrossRowsAndCopyPos((void *)mtx, (void *)&arg0->posX, 1.0f);
    arg0->unk028 = arg0->unk0CC[7] * arg0->unk010;
    arg0->unk02C = arg0->unk0CC[7] * arg0->unk014;
    arg0->unk030 = arg0->unk0CC[7] * arg0->unk018;
    arg0->unk0CC[7] *= 1.01f;
    addScaledVec3ToVec3(&arg0->posX, &arg0->posX, arg1, &arg0->unk028);
    mtx->m[9] = arg0->posX;
    mtx->m[10] = arg0->posY;
    mtx->m[11] = arg0->posZ;
    computeAngleToTargetFromTransform((void *)mtx, angles, arg0->unk0CC);
    extractOrthonormalFrameFromStruct((void *)&arg0->posX, (void *)mtx);
    if (INNER_F18C(arg0) > 0.0f) {
        INNER_F18C(arg0) -= arg1;
        if (INNER_F18C(arg0) < 0.0f) {
            INNER_F18C(arg0) = 0.0f;
            spawnSceneDebrisAndEffectCluster(arg0, 0);
        }
    }
    integrateCraftVelocityAndCollide(arg0, arg1);
    r = stepObjectOrientationTowardTarget(arg0, arg1, &arg0->unk0CC[0], &arg0->unk0CC[1], &arg0->unk0CC[2], &hit);
    switch (r) {
        case 1:
            if (hit == 0) {
                play3DSoundEvent(NULL, &arg0->posX, &arg0->unk028, 20.0f, 0.2f, 0, 0x3E, 0x7A, 0x28);
            } else {
                play3DSoundEvent(NULL, &arg0->posX, &arg0->unk028, 24.0f, 0.2f, 0, 0xC, 0x73, 0x28);
                if (isTerrainCellBlockedAtWorldXz(arg0->posX, arg0->posZ, D_main_bss_80138058) != 1) {
                    arg0->unk014 = 0.0f;
                    normalize_vector(&arg0->unk010);
                    arg0->unk01C = 0.0f;
                    arg0->unk024 = 0.0f;
                    arg0->unk020 = 1.0f;
                    orthonormalizeFrame((void *)&arg0->posX);
                    mat34CrossRowsAndCopyPos((void *)&D_main_bss_8013800C[arg0->unk0B8], (void *)&arg0->posX, 1.0f);
                    spawnSplineWalkerCraft(&arg0->posX, 0.375f, 0.46875f, 12);
                }
            }
            spawnSceneDebrisAndEffectCluster(arg0, hit);
            break;
        case 2:
            if (hit == 0) {
                play3DSoundEvent(NULL, &arg0->posX, &arg0->unk028, 20.0f, 0.2f, 0, 0x3E, 0x7A, 0x28);
            } else {
                play3DSoundEvent(NULL, &arg0->posX, &arg0->unk028, 24.0f, 0.2f, 0, 0xC, 0x73, 0x28);
                if (isTerrainCellBlockedAtWorldXz(arg0->posX, arg0->posZ, D_main_bss_80138058) != 1) {
                    arg0->unk014 = 0.0f;
                    normalize_vector(&arg0->unk010);
                    arg0->unk01C = 0.0f;
                    arg0->unk024 = 0.0f;
                    arg0->unk020 = 1.0f;
                    orthonormalizeFrame((void *)&arg0->posX);
                    mat34CrossRowsAndCopyPos((void *)&D_main_bss_8013800C[arg0->unk0B8], (void *)&arg0->posX, 1.0f);
                    spawnSplineWalkerCraft(&arg0->posX, 0.375f, 0.46875f, 12);
                }
            }
            spawnSceneDebrisAndEffectCluster(arg0, hit);
            orthonormalizeFrame((void *)&arg0->posX);
            break;
        default:
            if (arg0->unk0CC[29] > 0.0f) {
                arg0->unk0CC[29] += 2.0f;
                if (arg0->unk0CC[29] > 180.0f) {
                    arg0->unk0CC[29] = 180.0f;
                }
            } else {
                arg0->unk0CC[29] -= 2.0f;
                if (arg0->unk0CC[29] < -180.0f) {
                    arg0->unk0CC[29] = -180.0f;
                }
            }
            break;
    }
    orthonormalizeFrame((void *)&arg0->posX);
    mat34CrossRowsAndCopyPos((void *)mtx, (void *)&arg0->posX, 1.0f);
    updateCraftScaledMatrix(arg0);
}
#endif

void computeOrientedTransformFromQuat(struct inner_player_struct *arg0, f32 arg1) {
    struct UnkPlayerMtx *mtx;
    struct UnkSceneSlotTarget *tgt;
    u16 flags;
    Vec4f q;
    f32 ground[10];

    INNER_TIMER184(arg0) -= arg1;
    mtx = &D_main_bss_8013800C[arg0->unk0B8];
    if (INNER_TIMER184(arg0) <= 0.0f) {
        flags = INNER_FLAGS180(arg0) | 0x100;
        INNER_FLAGS180(arg0) = flags;
        if (*(u16 *)((u8 *)&D_main_bss_8013800C[arg0->unk0B8] - 0xD0) & 0x20) {
            return;
        }
        INNER_FLAGS180(arg0) = (flags & 0xFFE6) | 0x20;
        arg0->currentHealth = 0.0f;
        INNER_TIMER184(arg0) = 20.0f;
        orthonormalizeFrame((void *)&arg0->posX);
        wrapAngleToCyclicRange(arg0->posX, arg0->posZ, D_main_bss_80138058, (s32)ground);
        if (ground[1] <= arg0->posY) {
            arg0->posY = ground[1] - 0.125f;
        }
        if (D_mission_overlay_8010CA20 == 0) {
            D_mission_overlay_8010CA18 = ((u8 *)&arg0->unk0B8)[3];
            D_mission_overlay_8010C9E0 |= 2;
        }
        return;
    }
    if (arg0->unk028 > 0.0f || arg0->unk030 > 0.0f) {
        arg0->posX += arg0->unk028 * arg1;
        arg0->posZ += arg0->unk030 * arg1;
        scaleVec3ByScalar(&arg0->unk028, 0.75f, &arg0->unk028);
        if (vec3Length(&arg0->unk028) < 0.025f) {
            arg0->unk028 = 0.0f;
            arg0->unk02C = 0.0f;
            arg0->unk030 = 0.0f;
            arg0->unk0CC[7] = 0.0f;
        }
    }
    wrapAngleToCyclicRange(arg0->posX, arg0->posZ, D_main_bss_80138058, (s32)ground);
    if (ground[1] <= arg0->posY) {
        arg0->posY = ground[1] - 0.125f;
    }
    clampVec3ToUnitIfLongerThan(&arg0->unk010);
    quatFromAxisAngleSafe(q, &arg0->unk010, 0.0f);
    rotateVec3ByQuat(q, &arg0->unk01C, &arg0->unk01C);
    clampVec3ToUnitIfLongerThan(&arg0->unk01C);
    orthonormalizeFrame((void *)&arg0->posX);
    mat34CrossRowsAndCopyPos((void *)mtx, (void *)&arg0->posX, 1.0f);
    updateCraftScaledMatrix(arg0);
    tgt = D_main_bss_80138D18[arg0->unk0B8].unk4;
    if (tgt->unk4 == 4) {
        if (tgt->unkD8 < 0.0f) {
            tgt->unkD8 += 0.5f;
            if (tgt->unkD8 > 0.0f) {
                D_main_bss_80138D18[arg0->unk0B8].unk4->unkD8 = 0.0f;
            }
        } else {
            tgt->unkD8 -= 0.5f;
            if (tgt->unkD8 < 0.0f) {
                D_main_bss_80138D18[arg0->unk0B8].unk4->unkD8 = 0.0f;
            }
        }
    }
}

void despawnCraftAnimationSlotNpcsAndMarkStopping(u8);


static inline u8 playSpeechClipOncePerLevelInline(u32 arg0, u16 arg1) {
    s32 i;

    if (arg0 == 0x28C) {
        return 0;
    }
    for (i = 0; i < 0xE; i++) {
        if (D_mission_overlay_8010B740[i] == arg0) {
            if (D_mission_overlay_8010B780[i] != 0) {
                return 0;
            }
            D_mission_overlay_8010B780[i] = 1;
            i = 0xE;
            break;
        }
    }
    if ((gGameSettings.currentLevel != LEVEL_CALAMARI && arg0 == 0x104) || (gGameSettings.currentLevel == LEVEL_CALAMARI && arg0 == 0x28C)) {
        playSpeechClip(arg0, 0x78, 0.0f, arg1);
    } else {
        playSpeechClip(arg0, 0x73, 0.0f, arg1);
    }
    D_mission_overlay_801096B4 = arg0;
    D_mission_overlay_801096B0 = 5.0f;
    return 1;
}

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0AEFF0", tickCinematicObjectStateMachine);

#if 0
// NON_MATCHING: score 172 - logic complete; target crossjumps the duplicated inlined playSpeechClipOncePerLevel tails (case 0 into case 1, case 5 into case 2) and drops their 5.0f literals; C keeps both copies (2 extra .rodata floats), hp/timer FPRs swapped
s32 tickCinematicObjectStateMachine(struct inner_player_struct *arg0, f32 arg1) {
    f32 hp;
    u8 shielded;

    hp = arg0->currentHealth;
    shielded = 0;
    if (arg0->advancedShieldTimer > 0.0f) {
        shielded = 1;
        if (arg0->advancedShieldTimer == 1.0f) {
            arg0->advancedShieldTimer -= 0.01f;
        }
    }
    hp -= shielded ? 0.0f : arg1;
    arg0->currentHealth = hp;
    if (hp <= 0.0f) {
        spawnNpcDestructionDebris(arg0);
        despawnCraftAnimationSlotNpcsAndMarkStopping(0);
        return 1;
    }
    switch (arg0->unk0B4) {
        case 0:
        case 8:
            if (D_mission_overlay_801096B8 == 0) {
                break;
            }
            if (!(arg0->currentHealth / arg0->maxHealth < 0.25f)) {
                break;
            }
            playSpeechClipOncePerLevelInline(gGameSettings.currentLevel != LEVEL_CALAMARI ? 0x272 : 0x28C, 0);
            playSpeechClipOncePerLevelInline(gGameSettings.currentLevel != LEVEL_CALAMARI ? 0x104 : 0x28C, 1);
            D_mission_overlay_801096B8 = 0;
            return 0;
        case 1:
            if (playSpeechClipOncePerLevelInline(gGameSettings.currentLevel != LEVEL_CALAMARI ? 0x122 : 0x206, 1)) {
                return 0;
            }
            if (playSpeechClipOncePerLevelInline(gGameSettings.currentLevel != LEVEL_CALAMARI ? 0x123 : 0x207, 1)) {
                return 0;
            }
            if (D_mission_overlay_801096B8 == 0) {
                break;
            }
            if (!(arg0->currentHealth / arg0->maxHealth < 0.25f)) {
                break;
            }
            playSpeechClipOncePerLevelInline(gGameSettings.currentLevel != LEVEL_CALAMARI ? 0x272 : 0x28C, 0);
            playSpeechClipOncePerLevelInline(gGameSettings.currentLevel != LEVEL_CALAMARI ? 0x104 : 0x28C, 1);
            D_mission_overlay_801096B8 = 0;
            return 0;
        case 2:
            if (playSpeechClipOncePerLevelInline(gGameSettings.currentLevel != LEVEL_CALAMARI ? 0x124 : 0x208, 1)) {
                return 0;
            }
            break;
        case 5:
            if (playSpeechClipOncePerLevelInline(gGameSettings.currentLevel != LEVEL_CALAMARI ? 0x132 : 0x28C, 1)) {
                return 0;
            }
            break;
    }
    playRandomCutsceneVoiceLine(arg0);
    return 0;
}
#endif

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0AEFF0", updatePlayerCraftPhysics);

void applyCraftCapabilityFlags(struct inner_player_struct *arg0) {
    D_mission_overlay_8010BFA8[arg0->unk0B8] |= D_mission_overlay_8010BE18[arg0->unk0B8].asStruct.pause;
    D_mission_overlay_8010BFA8[arg0->unk0B8] |= D_mission_overlay_8010BE18[arg0->unk0B8].asStruct.drop_camera;
    D_mission_overlay_8010BFA8[arg0->unk0B8] |= D_mission_overlay_8010BE18[arg0->unk0B8].asStruct.switch_view;
    D_mission_overlay_8010BFA8[arg0->unk0B8] |= D_mission_overlay_8010BE18[arg0->unk0B8].asStruct.fire_mode;
}

extern u32 D_main_bss_80130B18;
extern s32 D_mission_overlay_8010BC6C;
extern s32 D_mission_overlay_8010BC70;
void dispatchEffectObjectBehavior(s32, u16, f32 *);

void initPlayerCraftMovementMode(struct inner_player_struct *arg0) {
    f32 shield;

    D_mission_overlay_801096B0 = 0.0f;
    D_mission_overlay_801096B4 = -1;
    arg0->unk028 = 0.0f;
    arg0->unk02C = 0.0f;
    arg0->unk030 = 0.0f;
    D_mission_overlay_801096B8 = 1;
    if (!(((struct UnkPlayerFlags184 *)gPlayers)[arg0->unk0B8].unk184 & 0x40)) {
        arg0->unk1C8 = 2;
        *(f32 *)&arg0->unk178[3] = 0.0f;
        arg0->fire_mode = 0;
        arg0->unk1CC = 0xFFFF;
    } else {
        *(f32 *)&arg0->unk178[3] = 2.0f;
    }
    destroySceneNpcsAndUnlinkInline(arg0);
    arg0->unk1CC = allocateNpcSlot(NULL);
    if (gGameSettings.unlockAndSettingsFlags[arg0->unk0B8] & 0x200) {
        arg0->blasterDamageMultiplier = 2.0f;
    } else {
        arg0->blasterDamageMultiplier = 1.0f;
    }
    shield = 0.0f;
    if (D_main_bss_80130B18 & 0x10000) {
        shield = 1.0f;
    }
    arg0->advancedShieldTimer = shield;
    arg0->unk178[4] = 0;
    arg0->unk178[5] = 0;
    arg0->unk178[1] = 0;
    dispatchEffectObjectBehavior(arg0->unk0B8, arg0->unk0B4, &arg0->posX);
    D_mission_overlay_8010BC6C = 0;
    D_mission_overlay_8010BC70 = 0;
    arg0->unk178[10] = 0;
    arg0->unk178[9] = 0;
    arg0->unk178[8] = 0;
    D_mission_overlay_8010CA1C &= ~0x100;
    applyCraftCapabilityFlags(arg0);
    populateCutsceneSubtitleTextIds();
    switch (arg0->unk0B4) {
        case 3:
        case 4:
            gGameSettings.unlockAndSettingsFlags[arg0->unk0B8] &= ~0x01000000;
            break;
        default:
            gGameSettings.unlockAndSettingsFlags[arg0->unk0B8] |= 0x01000000;
            break;
    }
    initPlayerCraftTrailBuffers(arg0);
    D_mission_overlay_801096B9 = 0;
    *(u8 *)&arg0->unk178[0x11] = 0;
}

struct UnkSpatialSoundArg {
    u8 pad0[4];
    u16 type;      /* 0x4 */
    u16 strength;  /* 0x6 */
    f32 *src;      /* 0x8 */
};

struct UnkSlotEvent {
    u8 pad00[0x18];
    u8 unk18;
    u8 pad19[7];
};

extern u8 D_main_bss_80138838;
extern u8 D_main_bss_80138926;
extern u16 D_main_bss_8013957E;
s32 tickCinematicObjectStateMachine(struct inner_player_struct *, f32);
void vec3ExtrapolateFirstOrder(f32 *, s32, f32 *, f32);
void spawnNpcType0xAFromTemplate(f32 *, f32);
void spawnRandomParticleWithParent(f32 *, u16, f32, u8);
u16 distanceAndDopplerNpcHelper(f32 *, f32, f32);
void applyNpcPositionDrift(struct inner_player_struct *, f32 *, f32);
void func_mission_overlay_800EFD64();
s32 slotDispatcherIter(u16, s32, void *);

void tryPlaySpatialSoundWithGates(struct inner_player_struct *arg0, struct UnkSpatialSoundArg *arg1) {
    f32 *src;
    f32 scale;
    Vec3f d;
    struct UnkSlotEvent event;
    Vec3f tmp;

    src = arg1->src;
    if (D_main_bss_80138838 != 0) {
        return;
    }
    if (D_main_bss_80138926 != 0) {
        return;
    }
    if (gGameSettings.unlockAndSettingsFlags[arg0->unk0B8] & 0x800000) {
        return;
    }
    if (((struct UnkPlayerFlags184 *)gPlayers)[arg0->unk0B8].unk184 & 0x78) {
        return;
    }
    if (src != NULL) {
        play3DSoundEvent(NULL, &arg0->posX, &arg0->unk028, 24.0f, 0.6f, 0, 0x1B, 0x7F, 0x5A);
        switch (arg0->unk0B4) {
            case 0:
            case 2:
            case 8:
                scale = 0.2f;
                break;
            case 3:
            case 4:
            case 6:
                scale = 0.3f;
                break;
            case 1:
            case 7:
                scale = 0.55f;
                break;
            case 5:
                scale = 0.8f;
                break;
        }
        switch (arg1->type) {
            case 10:
            case 11:
            case 13:
                vec3ExtrapolateFirstOrder(src, 0, tmp, -0.1f);
                spawnNpcType0xAFromTemplate(tmp, scale * 0.6f);
                break;
            case 12:
                vec3ExtrapolateFirstOrder(src, 0, tmp, -0.1f);
                spawnRandomParticleWithParent(tmp, 0xFFFF, scale * 0.5f, 0);
                break;
            default:
                vec3ExtrapolateFirstOrder(src, 0, tmp, -0.1f);
                distanceAndDopplerNpcHelper(tmp, scale * 0.04f, 0.02f);
                break;
        }
    }
    scheduleSceneFormatMessageTimedInline(arg0, 0);
    tickCinematicObjectStateMachine(arg0, arg1->strength);
    scale = arg1->strength / 20.0f;
    if (scale > 1.0f) {
        scale = 1.0f;
    }
    if (scale < 0.0f) {
        scale = 0.0f;
    }
    if (src != NULL) {
        d[0] = arg0->posX - src[0];
        d[1] = arg0->posY - src[1];
        d[2] = arg0->posZ - src[2];
        if ((d[1] > 0.0f && arg0->unk020 > 0.0f) || (d[1] < 0.0f && arg0->unk020 < 0.0f)) {
            arg0->unk0CC[32] += arg0->unk0CC[31] * scale;
        } else {
            arg0->unk0CC[32] -= arg0->unk0CC[31] * scale;
        }
        clampVec3ToUnitIfLongerThan(d);
        if (vec3Dot(d, &arg0->unk010) > 0.0f) {
            arg0->unk0CC[28] += arg0->unk0CC[27] * scale;
        } else {
            arg0->unk0CC[28] -= arg0->unk0CC[27] * scale;
        }
        applyNpcPositionDrift(arg0, d, scale);
    }
    func_mission_overlay_800EFD64(0, 0);
    event.unk18 = 11;
    slotDispatcherIter(D_main_bss_8013957E, 9, &event);
}

extern u32 D_main_bss_80130B50;
extern u32 D_mission_overlay_8010CA20;
extern u8 D_mission_overlay_8010BBD0[][12];

void scheduleSceneFormatMessageTimed(struct inner_player_struct *arg0, s32 arg1) {
    if (D_main_bss_80130B50 & 0x60) {
        return;
    }
    if (D_mission_overlay_8010CA20 != 0) {
        return;
    }
    if (arg1 < arg0->unk1C4 && isRumbleSlotActive(((u8 *)&arg0->unk0B8)[3])) {
        return;
    }
    if (arg0->unk1C0 != -1) {
        stopRumbleEffect(arg0->unk1C0);
    }
    arg0->unk1C0 = startRumbleEffect(((u8 *)&arg0->unk0B8)[3], (UNIDENTIFIED_TYPE *)D_mission_overlay_8010BBD0[arg1]);
    if (arg0->unk1C0 != -1) {
        arg0->unk1C4 = arg1;
    }
}

void cancelSceneQueueHandle(struct inner_player_struct *arg0) {
    if (arg0->unk1C0 != -1) {
        stopRumbleEffect(arg0->unk1C0);
        arg0->unk1C0 = -1;
    }
}

void playSpeechClip(u32, s32, f32, s32);

void playSpeechClipOncePerChange(u32 arg0, u16 arg1) {
    if (arg0 != D_mission_overlay_801096B4 && arg0 != 0x28C) {
        playSpeechClip(arg0, 0x73, 0.0f, arg1);
        D_mission_overlay_801096B4 = arg0;
        D_mission_overlay_801096B0 = 5.0f;
    }
}

s32 playSpeechClipOncePerLevel(u32 arg0, u16 arg1) {
    s32 i;

    if (arg0 == 0x28C) {
        return 0;
    }
    for (i = 0; i < 0xE; i++) {
        if (D_mission_overlay_8010B740[i] == arg0) {
            if (D_mission_overlay_8010B780[i] != 0) {
                return 0;
            }
            D_mission_overlay_8010B780[i] = 1;
            i = 0xE;
            break;
        }
    }
    if ((gGameSettings.currentLevel != LEVEL_CALAMARI && arg0 == 0x104) || (gGameSettings.currentLevel == LEVEL_CALAMARI && arg0 == 0x28C)) {
        playSpeechClip(arg0, 0x78, 0.0f, arg1);
    } else {
        playSpeechClip(arg0, 0x73, 0.0f, arg1);
    }
    D_mission_overlay_801096B4 = arg0;
    D_mission_overlay_801096B0 = 5.0f;
    return 1;
}

void resetSpeechOncePerLevelFlag(s32 arg0) {
    s32 var_v1;

    if (arg0 != 0x28C) {
        for (var_v1 = 0; var_v1 < 0xE; var_v1++) {
            if (D_mission_overlay_8010B740[var_v1] == arg0) {
                D_mission_overlay_8010B780[var_v1] = var_v1 = 0; // Permuter magic
                break;
            }
        }
    }
}

struct UnkVec3Words {
    s32 v[3];
};

struct UnkPlayerSlotPos {
    u8 pad000[0x19C];
    struct UnkVec3Words pos;
    u8 pad1A8[0xF8];
};

void setPlayerSlotPositionVec3(u8 arg0, struct UnkVec3Words *arg1) {
    struct UnkPlayerSlotPos *players = (struct UnkPlayerSlotPos *)gPlayers;

    players[arg0].pos = *arg1;
}

void destroySceneNpcsAndUnlink(struct inner_player_struct *arg0) {
    u16 temp_a0;

    if (arg0->unk1CC != 0xFFFF) {
        while ((temp_a0 = getNextSlotNpcTypeId(arg0->unk1CC)) != 0xFFFF) {
            destroyNpcSlotByIndex(temp_a0);
        }
        destroyNpcSlotChain(arg0->unk1CC);
        arg0->unk1CC = 0xFFFFU;
    }
    if (arg0->unk24C != 0) {
        arg0->unk24C = 0U;
        factor5RemoveListNode(&arg0->unk208);
    }
}

// This function appears to be unused, so the type of `arg0` is immaterial
// If I had to guess based on other functions in this file, its probably `struct inner_player_struct`
void decayWeaponCooldownTimer(void *arg0, f32 arg1) {
    if (D_mission_overlay_801096B0 > 0.0f) {
        D_mission_overlay_801096B0 -= arg1;
    }
}

f32 getWeaponChargeLevel(void) {
    return D_mission_overlay_8010B7A0;
}

struct UnkPitchState {
    u8 pad00[0xB4];
    u16 unkB4;
    u8 padB6[0xA];
    f32 unkC0;
    f32 unkC4;
};

extern s32 D_main_bss_80137CE4;
extern u8 D_mission_overlay_801096B8;

void advancePitchTowardTarget(struct UnkPitchState *arg0, f32 arg1) {
    if (!(arg0->unkC0 <= 0.0f) && D_main_bss_80137CE4 != 3 && arg0->unkC0 != arg0->unkC4 && D_mission_overlay_801096B8 != 0) {
        switch (arg0->unkB4) {
            case 0:
            case 1:
            case 5:
            case 8:
                arg0->unkC0 += arg0->unkC4 / 180.0f * arg1;
                if (arg0->unkC0 > arg0->unkC4) {
                    arg0->unkC0 = arg0->unkC4;
                }
                break;
        }
    }
}

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0AEFF0", fake_func_800B42BC);

const u32 D_mission_overlay_800A5814[] = { 0x27BD0008, 0x03E00008, 0x00000000 };
