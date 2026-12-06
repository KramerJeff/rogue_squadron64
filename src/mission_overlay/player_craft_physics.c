#include "common.h"

#include "controller_settings.h"
#include "game_settings.h"
#include "hmp.h"
#include "levels.h"
#include "player.h"
#include "main/bss_80139020.h"

#include "main/controller_si_polling.h"
#include "main/math_vec_trig.h"
#include "main/npc_slots.h"
#include "main/streamed_voices_3d_audio.h"
#include "mission_overlay/player_craft_physics.h"
#include "mission_overlay/player_hud_tracking.h"
#include "mission_overlay/hangar_display_npc.h"
#include "main/craft_npc_spawning.h"
#include "main/random_numbers.h"
#include "main/explosion_effects.h"
#include "main/dat_file_loading.h"
#include "mission_overlay/npc_actor_helpers.h"
#include "main/debris_npcs.h"
#include "main/speech_playback.h"
#include "main/effect_objects.h"
#include "main/random_effect_npcs.h"
#include "mission_overlay/craft_animation_slots.h"
#include "mission_overlay/song_slots_cues.h"
#include "main/terrain_sampling.h"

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

static inline f32 fabsfAsm(f32 x) { f32 r; __asm__ volatile("abs.s %0,%1" : "=f"(r) : "f"(x)); return r; }

void computeCraftSelectTurnFromInput(struct inner_player_struct *arg0, f32 arg1) {
    Vec3f a;
    struct UnkVec3f b;
    f32 *pos;
    struct UnkPlayerMtx *mtx;
    f32 dist;
    f32 tilt;
    f32 dot;
    f32 ang;

    pos = arg0->frame.v.pos;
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
    tilt = fabsfAsm(sinfApprox(vec3Dot(a, (f32 *)&b)) * 57.29578f);
    if (dist > 0.0f) {
        arg0->unk180.flags |= 2;
        a[0] = D_main_bss_80137CE8[0] - pos[0];
        a[1] = D_main_bss_80137CE8[1] - pos[1];
        a[2] = D_main_bss_80137CE8[2] - pos[2];
        a[1] = 0.0f;
        clampVec3ToUnitIfLongerThan(a);
        b = *(struct UnkVec3f *)arg0->frame.v.fwd;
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
        arg0->unk180.flags &= ~2;
    }
}

void populateCutsceneSubtitleTextIds(void) {
    s32 i;

    for (i = 0; i < 14; i++) {
        D_mission_overlay_8010B780[i] = 0;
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

void integrateCraftVelocityAndCollide(struct inner_player_struct *arg0, f32 arg1) {
    f32 speed;

    arg0->frame.v.pos[0] += arg0->unk198[0] * arg1;
    arg0->frame.v.pos[1] += arg0->unk198[1] * arg1;
    arg0->frame.v.pos[2] += arg0->unk198[2] * arg1;
    if (arg0->unk198[0] != 0.0f || arg0->unk198[1] != 0.0f || arg0->unk198[2] != 0.0f) {
        speed = vec3Length(arg0->unk198);
        if (speed < 10.0f) {
            scheduleSceneFormatMessageTimedInline(arg0, 3);
        } else if (speed < 20.0f) {
            scheduleSceneFormatMessageTimedInline(arg0, 2);
        } else {
            scheduleSceneFormatMessageTimedInline(arg0, 1);
        }
    }
    arg0->unk198[0] = arg0->unk198[1] = arg0->unk198[2] = 0.0f;
}

extern u32 D_mission_overlay_8010CA20;

struct UnkPlayerFlags184 {
    u8 pad000[0x184];
    u16 unk184;
    u8 pad186[0x11A];
};
extern u8 D_main_bss_80138058[];

void playCutsceneObjectImpactSound(struct inner_player_struct *arg0) {
    s32 r;

    if (arg0->unk24C == 0 && D_mission_overlay_8010CA20 == 0 &&
        (((struct UnkPlayerFlags184 *)gPlayers)[arg0->unk0B8].unk184 & 1)) {
        arg0->unk24C = 1;
        r = isTerrainCellBlockedAtWorldXz(arg0->frame.v.pos[0], arg0->frame.v.pos[2], D_main_bss_80138058);
        switch (r) {
            case 0:
            default:
                play3DSoundEvent((struct Unk3DAudioNode *)&arg0->unk208, (struct Unk3DVecCopy *)arg0->frame.v.pos, (struct Unk3DVecCopy *)arg0->frame.v.vel, 18.0f, 0.6f, 15, 0x7E, 0x7D, 0x50);
                break;
            case 1:
                play3DSoundEvent((struct Unk3DAudioNode *)&arg0->unk208, (struct Unk3DVecCopy *)arg0->frame.v.pos, (struct Unk3DVecCopy *)arg0->frame.v.vel, 18.0f, 0.6f, 15, 0x7F, 0x7D, 0x50);
                break;
        }
    }
}

/* sampleTerrainSurfaceAtWorldXz output: 10 floats, the surface normal at +0xC */
struct TerrainSample {
    f32 unk00[3];
    struct Struct3f normal; /* 0x0C */
    f32 unk18[4];
};

/* inner_player_struct 0x1A4: two smoothed ground normals (u32 unk1A4[6] in player.h) */
struct PlayerNormalView {
    u8 pad000[0x1A4];
    struct Struct3f n[2];
};

struct CutsceneCamSlot {
    u16 unk0;
    u16 unk2;
    u16 unk4;
};

extern struct CutsceneCamSlot *D_main_bss_80138D1C;
extern f32 D_mission_overlay_8010B7A4;
extern f32 D_mission_overlay_8010BC6C;
extern f32 D_mission_overlay_8010BC70;
f32 wrapAngleToCyclicRange(f32, f32, void *, s32);
f32 sampleTerrainSurfaceAtWorldXz(f32, f32, void *, f32 *);
/* the callers saw a u16 first parameter (lhu); defined with s16 in main/explosion_effects.c */
void spawnGatedDistanceEffectPair(u16, void *, f32, f32, f32, f32, f32, s32, f32);
f32 sinf(f32);
f32 cosf(f32);

void tickCutsceneObject(struct inner_player_struct *arg0, f32 dt, f32 *arg2, f32 *arg3, f32 *arg4, u8 *arg5,
                        u8 *arg6) {
    struct TerrainSample ground[2];
    f32 ang[4];
    struct Struct3f tmp;
    f32 p[3];
    f32 axis[3];
    f32 q[4];
    u8 buf[12];
    f32 a;
    f32 b;
    f32 thresh;
    f32 h;
    f32 s;
    f32 depth;
    f32 lo;
    f32 hi;
    f32 lim;
    f32 cur;
    f32 d;
    f32 f;
    f32 t;
    u32 i;

    rs_memset(buf, 0, 0xC);
    if (arg0->unk24C != 0 && D_mission_overlay_8010CA20 == 0 &&
        (((struct UnkPlayerFlags184 *)gPlayers)[arg0->unk0B8].unk184 & 1)) {
        updateActive3DAudioSource((struct Unk3DAudioSource *)&arg0->unk208, (struct Unk3DVec *)arg0->frame.v.pos,
                                  (struct Unk3DVec *)arg0->frame.v.fwd, 0x7D);
    }
    h = wrapAngleToCyclicRange(arg0->frame.v.pos[0], arg0->frame.v.pos[2], D_main_bss_80138058, 0) - arg0->frame.v.pos[1];
    a = 0.4f;
    b = 0.7f;
    thresh = 0.2f;
    switch (arg0->unk0B4) {
        case 0:
        case 1:
            break;
        case 2:
            a = 0.2f;
            break;
        case 3:
            thresh = 0.3f;
            break;
        case 4:
            thresh = 0.25f;
            a = -0.2f;
            b = 0.2f;
            if (h < thresh) {
                if (D_main_bss_80138D1C->unk4 != 3) {
                    spawnGatedDistanceEffectPair(arg0->unk0B6, arg0->frame.v.pos, a, 4.0f, -85.0f, 0.05f, 0.2f, (s32)buf, b);
                }
                playCutsceneObjectImpactSound(arg0);
            } else if (arg0->unk24C != 0) {
                arg0->unk24C = 0;
                factor5RemoveListNode(&arg0->unk208);
            }
            thresh = -10.0f;
            break;
        case 5:
            thresh = 0.4f;
            a = 1.0f;
            b = 1.8f;
            break;
        case 6:
            a = 0.2f;
            b = 0.5f;
            break;
        case 7:
            a = 0.5f;
            thresh = 0.4f;
            b = 1.0f;
            break;
        case 8:
            a = b = 0.2f;
            break;
    }
    if (h < thresh) {
        if (D_main_bss_80138D1C->unk4 != 3) {
            spawnGatedDistanceEffectPair(arg0->unk0B6, arg0->frame.v.pos, a, 10.0f, 60.0f, 0.2f, 0.5f, (s32)buf, b);
        }
        playCutsceneObjectImpactSound(arg0);
    } else if (arg0->unk24C != 0) {
        arg0->unk24C = 0;
        factor5RemoveListNode(&arg0->unk208);
    }
    switch (arg0->unk0B4) {
        case 3:
        case 4:
            f = arg0->unk0CC[7] * dt;
            p[0] = arg0->frame.v.pos[0] + arg0->frame.v.fwd[0] * f;
            p[1] = arg0->frame.v.pos[1] + arg0->frame.v.fwd[1] * f;
            p[2] = arg0->frame.v.pos[2] + arg0->frame.v.fwd[2] * f;
            depth = -sampleTerrainSurfaceAtWorldXz(p[0], p[2], D_main_bss_80138058, (f32 *)&ground[0]);
            lo = arg0->unk0CC[15] + depth;
            hi = -D_mission_overlay_8010B7A4;
            lim = -D_mission_overlay_8010B7A0;
            if (lo > lim) {
                lo = lim;
            }
            arg0->unk0CC[13] = -arg0->frame.v.pos[1];
            f = arg0->unk0CC[7] * dt * 10.0f;
            p[0] = arg0->frame.v.pos[0] + arg0->frame.v.fwd[0] * f;
            p[1] = arg0->frame.v.pos[1] + arg0->frame.v.fwd[1] * f;
            p[2] = arg0->frame.v.pos[2] + arg0->frame.v.fwd[2] * f;
            sampleTerrainSurfaceAtWorldXz(p[0], p[2], D_main_bss_80138058, (f32 *)&ground[1]);
            break;
        default:
            arg0->unk0CC[13] = -arg0->frame.v.pos[1];
            hi = -D_mission_overlay_8010B7A4;
            lo = -D_mission_overlay_8010B7A0;
            break;
    }
    d = lo - 2.5f;
    cur = arg0->unk0CC[13];
    if (d <= cur) {
        if (cur < lo) {
            f = 1.0f - (cur - d) / 2.5f;
        } else {
            f = 0.0f;
        }
        if (arg0->frame.v.fwd[1] < 0.0f && 0.0f < arg0->unk0CC[7]) {
            tmp = *(struct Struct3f *)arg0->frame.v.fwd;
            arg0->frame.v.fwd[1] *= f;
            normalize_vector(arg0->frame.v.fwd);
            vec3Cross(axis, (f32 *)&tmp, arg0->frame.v.fwd);
            quatFromAxisAngleSafe(q, axis, constMinusSinfApprox(vec3Dot((f32 *)&tmp, arg0->frame.v.fwd)) * 57.295776f);
            rotateVec3ByQuat(q, (f32 *)&tmp, arg0->frame.v.fwd);
            tmp = *(struct Struct3f *)arg0->frame.v.up;
            rotateVec3ByQuat(q, (f32 *)&tmp, arg0->frame.v.up);
            *arg2 *= f;
            if (arg0->unk0CC[4] < 0.0f) {
                arg0->unk0CC[4] *= f;
            }
        }
        if (f == 0.0f) {
            arg0->frame.v.pos[1] += (arg0->unk0CC[13] - lo) * 0.5f;
        }
    } else if (arg0->unk0B4 == 3 || arg0->unk0B4 == 4) {
        f32 top;
        f32 bottom;

        depth = -depth - arg0->frame.v.pos[1];
        if (arg0->unk0B4 == 4) {
            top = 0.5f;
            bottom = 0.25f;
        } else {
            top = 0.7f;
            bottom = 0.35f;
        }
        if (depth <= top) {
            if (bottom < depth) {
                f = (top - depth) / (top - bottom);
            } else {
                f = 1.0f;
            }
            if (arg0->unk1BC != 0) {
                for (i = 0; i < 2; i++) {
                    if (((struct PlayerNormalView *)arg0)->n[i].x < ground[i].normal.x) {
                        ((struct PlayerNormalView *)arg0)->n[i].x += dt * 0.5f;
                        if (ground[i].normal.x < ((struct PlayerNormalView *)arg0)->n[i].x) {
                            ((struct PlayerNormalView *)arg0)->n[i].x = ground[i].normal.x;
                        }
                    } else if (ground[i].normal.x < ((struct PlayerNormalView *)arg0)->n[i].x) {
                        ((struct PlayerNormalView *)arg0)->n[i].x -= dt * 0.5f;
                        if (((struct PlayerNormalView *)arg0)->n[i].x < ground[i].normal.x) {
                            ((struct PlayerNormalView *)arg0)->n[i].x = ground[i].normal.x;
                        }
                    }
                    if (((struct PlayerNormalView *)arg0)->n[i].y < ground[i].normal.y) {
                        ((struct PlayerNormalView *)arg0)->n[i].y += dt * 0.5f;
                        if (ground[i].normal.y < ((struct PlayerNormalView *)arg0)->n[i].y) {
                            ((struct PlayerNormalView *)arg0)->n[i].y = ground[i].normal.y;
                        }
                    } else if (ground[i].normal.y < ((struct PlayerNormalView *)arg0)->n[i].y) {
                        ((struct PlayerNormalView *)arg0)->n[i].y -= dt * 0.5f;
                        if (((struct PlayerNormalView *)arg0)->n[i].y < ground[i].normal.y) {
                            ((struct PlayerNormalView *)arg0)->n[i].y = ground[i].normal.y;
                        }
                    }
                    if (((struct PlayerNormalView *)arg0)->n[i].z < ground[i].normal.z) {
                        ((struct PlayerNormalView *)arg0)->n[i].z += dt * 0.5f;
                        if (ground[i].normal.z < ((struct PlayerNormalView *)arg0)->n[i].z) {
                            ((struct PlayerNormalView *)arg0)->n[i].z = ground[i].normal.z;
                        }
                    } else if (ground[i].normal.z < ((struct PlayerNormalView *)arg0)->n[i].z) {
                        ((struct PlayerNormalView *)arg0)->n[i].z -= dt * 0.5f;
                        if (((struct PlayerNormalView *)arg0)->n[i].z < ground[i].normal.z) {
                            ((struct PlayerNormalView *)arg0)->n[i].z = ground[i].normal.z;
                        }
                    }
                    normalize_vector((f32 *)&((struct PlayerNormalView *)arg0)->n[i]);
                }
            } else {
                ((struct Struct3f *)arg0->unk1A4)[0] = ground[0].normal;
                ((struct Struct3f *)arg0->unk1A4)[1] = ground[1].normal;
                arg0->unk1BC = 1;
            }
            tmp.x = sinf(*arg3 * -0.017453292f);
            tmp.y = 0.0f;
            tmp.z = cosf(*arg3 * -0.017453292f);
            ang[0] = -sinfApprox(vec3Dot((f32 *)arg0->unk1A4, (f32 *)&tmp)) * 57.295776f;
            ang[1] = -sinfApprox(vec3Dot((f32 *)&arg0->unk1A4[3], (f32 *)&tmp)) * 57.295776f;
            t = tmp.z;
            tmp.z = -tmp.x;
            tmp.x = t;
            ang[2] = -sinfApprox(vec3Dot((f32 *)arg0->unk1A4, (f32 *)&tmp)) * 57.295776f;
            ang[3] = -sinfApprox(vec3Dot((f32 *)&arg0->unk1A4[3], (f32 *)&tmp)) * 57.295776f;
            ang[0] = ang[0] * 0.6f + ang[1] * 0.4f;
            ang[2] = -(ang[2] * 0.6f + ang[3] * 0.4f);
            if (0.0f < arg0->unk0CC[4]) {
                arg0->unk0CC[4] = 0.0f;
            }
            if (D_mission_overlay_8010BDD8[0][1] < -0.2f) {
                D_mission_overlay_8010BC6C = 0.0f;
            } else {
                if (D_mission_overlay_8010BC6C != f) {
                    if (D_mission_overlay_8010BC6C < f) {
                        D_mission_overlay_8010BC6C += dt * 1.25f;
                        if (f < D_mission_overlay_8010BC6C) {
                            D_mission_overlay_8010BC6C = f;
                        }
                    } else {
                        D_mission_overlay_8010BC6C -= dt * 1.25f;
                        if (D_mission_overlay_8010BC6C < f) {
                            D_mission_overlay_8010BC6C = f;
                        }
                    }
                }
                *arg5 = 0;
                *arg2 = (1.0f - D_mission_overlay_8010BC6C) * *arg2 + ang[0] * D_mission_overlay_8010BC6C;
            }
            if (fabsfAsm(D_mission_overlay_8010BDD8[0][0]) > 0.2f) {
                D_mission_overlay_8010BC70 = 0.0f;
            } else {
                if (D_mission_overlay_8010BC70 != f) {
                    if (D_mission_overlay_8010BC70 < f) {
                        D_mission_overlay_8010BC70 += dt;
                        if (f < D_mission_overlay_8010BC70) {
                            D_mission_overlay_8010BC70 = f;
                        }
                    } else {
                        D_mission_overlay_8010BC70 -= dt;
                        if (D_mission_overlay_8010BC70 < f) {
                            D_mission_overlay_8010BC70 = f;
                        }
                    }
                }
                *arg6 = 0;
                *arg4 = (1.0f - D_mission_overlay_8010BC70) * *arg4 + ang[2] * D_mission_overlay_8010BC70;
            }
            if (f == 1.0f) {
                arg0->frame.v.pos[1] -= (bottom - depth) * 0.5f;
            }
        }
    } else if (cur < hi - 2.5f) {
        if (cur < hi) {
            f = 1.0f - (hi - cur) / 2.5f;
        } else {
            f = 0.0f;
        }
        if (0.0f < arg0->frame.v.fwd[1] && 0.0f < arg0->unk0CC[7]) {
            tmp = *(struct Struct3f *)arg0->frame.v.fwd;
            arg0->frame.v.fwd[1] *= f;
            normalize_vector(arg0->frame.v.fwd);
            vec3Cross(axis, (f32 *)&tmp, arg0->frame.v.fwd);
            quatFromAxisAngleSafe(q, axis, constMinusSinfApprox(vec3Dot((f32 *)&tmp, arg0->frame.v.fwd)) * 57.295776f);
            rotateVec3ByQuat(q, (f32 *)&tmp, arg0->frame.v.fwd);
            tmp = *(struct Struct3f *)arg0->frame.v.up;
            rotateVec3ByQuat(q, (f32 *)&tmp, arg0->frame.v.up);
            *arg2 *= f;
            if (0.0f < arg0->unk0CC[4]) {
                arg0->unk0CC[4] *= f;
            }
        }
        if (f == 0.0f) {
            arg0->frame.v.pos[1] -= (arg0->unk0CC[13] - hi) * 0.5f;
        }
    }
    gPlayers[arg0->unk0B8].inner.unk250.m[3][0] = arg0->frame.v.pos[0];
    gPlayers[arg0->unk0B8].inner.unk250.m[3][1] = arg0->frame.v.pos[1];
    gPlayers[arg0->unk0B8].inner.unk250.m[3][2] = arg0->frame.v.pos[2];
}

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
f32 wrapAngleToCyclicRange(f32, f32, void *, s32);
void buildTransformMatrixFromEulerAngles(Mat4x3, f32, f32, f32);
void extractOrthonormalFrameFromStruct(Mat4x3, Mat4x3);
void computeAngleToTargetFromTransform(Mat4x3, Vec3f, Vec3f);

void loadPlayerStartPosition(struct inner_player_struct *arg0, f32 *arg1) {
    struct UnkVec3f rot;
    struct SceneObjectEntry *obj;
    struct LevelStartItem *item;

    if (arg1 == NULL || (obj = findNearestSceneObjectToPoint(arg1)) == NULL) {
        item = getLevelDatItemByName("player_StartPosition");
        if (item != NULL) {
            arg0->frame.v.pos[0] = item->pos.x;
            arg0->frame.v.pos[1] = item->pos.y;
            arg0->frame.v.pos[2] = item->pos.z;
            rot = item->rot;
            D_mission_overlay_8010B790 = D_main_bss_80136DC0.unk20[0] + item->margin;
            D_mission_overlay_8010B794 = D_main_bss_80136DC0.unk20[1] - item->margin;
            D_mission_overlay_8010B798 = D_main_bss_80136DC0.unk2C[0] + item->margin;
            D_mission_overlay_8010B79C = D_main_bss_80136DC0.unk2C[1] - item->margin;
            if (item->rangeMin < item->rangeMax) {
                D_mission_overlay_8010B7A0 = item->rangeMin;
                D_mission_overlay_8010B7A4 = item->rangeMax;
            } else {
                D_mission_overlay_8010B7A0 = -15.0f;
                D_mission_overlay_8010B7A4 = 15.0f;
            }
        } else {
            arg0->frame.v.pos[0] = D_main_bss_80136DC0.unk20[0] + (D_main_bss_80136DC0.unk20[1] - D_main_bss_80136DC0.unk20[0]) * 0.5f;
            arg0->frame.v.pos[2] = D_main_bss_80136DC0.unk2C[0] + (D_main_bss_80136DC0.unk2C[1] - D_main_bss_80136DC0.unk2C[0]) * 0.5f;
            arg0->frame.v.pos[1] = wrapAngleToCyclicRange(arg0->frame.v.pos[0], arg0->frame.v.pos[2], D_main_bss_80138058, 0) - 10.0f;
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
        arg0->frame.v.pos[0] = obj->pos[0];
        arg0->frame.v.pos[1] = obj->pos[1];
        arg0->frame.v.pos[2] = obj->pos[2];
        rot = *(struct UnkVec3f *)&obj->pad1C;
    }
    buildTransformMatrixFromEulerAngles((void *)&D_main_bss_8013800C[arg0->unk0B8], 0.0f, 0.0f, 0.0f);
    composeRotationMatrixSlot0((void *)&D_main_bss_8013800C[arg0->unk0B8], rot.x);
    composeRotationMatrixSlot1((void *)&D_main_bss_8013800C[arg0->unk0B8], rot.y);
    composeRotationMatrixSlot2((void *)&D_main_bss_8013800C[arg0->unk0B8], rot.z);
    D_main_bss_8013800C[arg0->unk0B8].m[9] = arg0->frame.v.pos[0];
    D_main_bss_8013800C[arg0->unk0B8].m[10] = arg0->frame.v.pos[1];
    D_main_bss_8013800C[arg0->unk0B8].m[11] = arg0->frame.v.pos[2];
    extractOrthonormalFrameFromStruct(arg0->frame.m, (void *)&D_main_bss_8013800C[arg0->unk0B8]);
    computeAngleToTargetFromTransform((void *)&D_main_bss_8013800C[arg0->unk0B8], (f32 *)&rot, arg0->unk0CC);
    clearObjectFlagBit4(getNpcContextByIndex(arg0->unk0B6));
}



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
    m->m[9] = arg0->frame.v.pos[0];
    m->m[10] = arg0->frame.v.pos[1];
    m->m[11] = arg0->frame.v.pos[2];
    if (arg0->unk0B4 == 5) {
        initVec4TripletFromArgs(scaleMtx, 0.021875f, 0.021875f, 0.021875f);
    } else {
        initVec4TripletFromArgs(scaleMtx, 0.0125f, 0.0125f, 0.0125f);
    }
    mat3x4Multiply((void *)m, (void *)scaleMtx, (void *)arg0->object->meshdef0[0].mtx);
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
extern u32 D_mission_overlay_8010CA1C;
void resetHudInstancesAndUnbindNpcs(void);
void triggerPlayerVehicleSpecialSlotEffect(void);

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
    wrapAngleToCyclicRange(arg0->frame.v.pos[0], arg0->frame.v.pos[2], D_main_bss_80138058, (s32)ground);
    if (ground[1] <= arg0->frame.v.pos[1]) {
        arg0->frame.v.pos[1] = ground[1] - 0.125f;
    }
    f2 = arg0->unk180.flags;
    D_mission_overlay_8010CA1C |= 0x100;
    arg0->unk180.flags = (f2 & 0xFFF6) | 0x190;
    arg0->frame.v.vel[1] = 0.0f;
    arg0->unk184 = 0.5f;
    setObjectFlagBit4(getNpcContextByIndex(arg0->unk0B6));
    arg0->unk0CC[29] = 0.0f;
    tgt = D_main_bss_80138D18[arg0->unk0B8].unk4;
    d[0] = arg0->frame.v.pos[0] - tgt->pos[0];
    d[1] = arg0->frame.v.pos[1] - tgt->pos[1];
    d[2] = arg0->frame.v.pos[2] - tgt->pos[2];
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
    *(f32 *)((u8 *)arg0 + 0xC0) = 0.0f;

    scheduleSceneFormatMessageTimedInline(arg0, 12);
    wrapAngleToCyclicRange(arg0->frame.v.pos[0], arg0->frame.v.pos[2], D_main_bss_80138058, (s32)ground);
    if (ground[1] <= arg0->frame.v.pos[1]) {
        arg0->frame.v.pos[1] = ground[1] - 0.125f;
    }
    if (arg0->unk24C != 0) {
        arg0->unk24C = 0;
        factor5RemoveListNode(&arg0->unk208);
    }
    if (arg1 == 1 && isTerrainCellBlockedAtWorldXz(arg0->frame.v.pos[0], arg0->frame.v.pos[2], D_main_bss_80138058) == 1) {
        spawnWaterSprayDebrisAndBurst(arg0->frame.v.pos, 0.2f, 2.0f, 2.0f, 4.0f, 1.0f);
    } else {
        spawnEffectNpcWithRampedScale(arg0->frame.v.pos, arg0->unk0B6, 1.875f, 5.625f, 0.2f);
        spawnOrientedNpc(0x8002, arg0->frame.v.pos, 0, NULL, 0.1875f, 1.875f, 1.0f, 0.6f);
        spawnOrientedNpc(0x8001, arg0->frame.v.pos, 0, color, 0.1875f, 1.875f, 1.0f, 0.4f);
        n = (s16)((s16)rand() % 3) + 2;
        for (i = 0; i < n; i++) {
            spawnNpcType0xAFromTemplate(arg0->frame.v.pos, fabsfAsm(((f32)(rand() & 0x7F) - 64.0f) / 21.333334f + 1.0f));
        }
    }
    n = (s16)((s16)rand() % 5) + 10;
    for (i = 0; i < n; i++) {
        composeRandomRotationMatrix(rot, dir, 2.0f, 60, 0, 0);
        scaleVec3ByRandomRange(dir, 3.0f, 4.0f);
        a = fabsfAsm(((f32)(rand() & 0x7F) - 64.0f) / 12.8f) + 12.0f;
        b = fabsfAsm(((f32)(rand() & 0x7F) - 64.0f) * 0.0078125f) + 0.5f;
        spawnDebris1Npc(arg0->frame.v.pos, dir, a, b, fabsfAsm(((f32)(rand() & 0x7F) - 64.0f) / 320.0f) + 0.2f);
    }
}


extern u32 D_mission_overlay_8010CA1C;
void resetHudInstancesAndUnbindNpcs(void);
void triggerPlayerVehicleSpecialSlotEffect(void);
void spawnScatteredDebrisParticles(struct inner_player_struct *);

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
    f2 = arg0->unk180.flags;
    D_mission_overlay_8010CA1C |= 0x100;
    arg0->unk180.flags = (f2 & 0xFFFE) | 8;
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
    arg0->unk18C = 6.0f;
    spawnScatteredDebrisParticles(arg0);
    npc = spawnDestructionDebris(arg0->unk0B6, arg0->frame.v.pos, 1.0f, 20.0f, 3.0f);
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


void integrateCraftVelocityAndCollide(struct inner_player_struct *, f32);
void spawnSceneDebrisAndEffectCluster(struct inner_player_struct *, u8);
u8 stepObjectOrientationTowardTarget(struct inner_player_struct *, f32, f32 *, f32 *, f32 *, u8 *);
void addScaledVec3ToVec3(Vec3f, Vec3f, f32, Vec3f);

void updateSplineCraftTransform(struct inner_player_struct *arg0, f32 arg1) {
    struct UnkPlayerMtx *mtx;
    Vec4f q;
    Vec3f angles;
    u8 hit;
    u8 r;

    mtx = &D_main_bss_8013800C[arg0->unk0B8];
    if (arg0->frame.v.fwd[1] < 0.0f) {
        arg0->frame.v.fwd[1] += arg1 * 0.5f;
    } else {
        arg0->frame.v.fwd[1] += arg1 * 0.25f;
    }
    if (arg0->frame.v.fwd[1] > 0.5f) {
        arg0->frame.v.fwd[1] = 0.5f;
    }
    clampVec3ToUnitIfLongerThan(arg0->frame.v.fwd);
    quatFromAxisAngleSafe(q, arg0->frame.v.fwd, arg0->unk0CC[29] * arg1);
    rotateVec3ByQuat(q, arg0->frame.v.up, arg0->frame.v.up);
    clampVec3ToUnitIfLongerThan(arg0->frame.v.up);
    orthonormalizeFrame(arg0->frame.m);
    mat34CrossRowsAndCopyPos((void *)mtx, arg0->frame.m, 1.0f);
    arg0->frame.v.vel[0] = arg0->unk0CC[7] * arg0->frame.v.fwd[0];
    arg0->frame.v.vel[1] = arg0->unk0CC[7] * arg0->frame.v.fwd[1];
    arg0->frame.v.vel[2] = arg0->unk0CC[7] * arg0->frame.v.fwd[2];
    arg0->unk0CC[7] *= 1.01f;
    addScaledVec3ToVec3(arg0->frame.v.pos, arg0->frame.v.pos, arg1, arg0->frame.v.vel);
    mtx->m[9] = arg0->frame.v.pos[0];
    mtx->m[10] = arg0->frame.v.pos[1];
    mtx->m[11] = arg0->frame.v.pos[2];
    computeAngleToTargetFromTransform((void *)mtx, angles, arg0->unk0CC);
    extractOrthonormalFrameFromStruct(arg0->frame.m, (void *)mtx);
    if (arg0->unk18C > 0.0f) {
        arg0->unk18C -= arg1;
        if (arg0->unk18C < 0.0f) {
            arg0->unk18C = 0.0f;
            spawnSceneDebrisAndEffectCluster(arg0, 0);
        }
    }
    integrateCraftVelocityAndCollide(arg0, arg1);
    r = stepObjectOrientationTowardTarget(arg0, arg1, &arg0->unk0CC[0], &arg0->unk0CC[1], &arg0->unk0CC[2], &hit);
    switch (r) {
        case 1:
            if (hit == 0) {
                play3DSoundEvent(NULL, (struct Unk3DVecCopy *)arg0->frame.v.pos, (struct Unk3DVecCopy *)arg0->frame.v.vel, 20.0f, 0.2f, 0, 0x3E, 0x7A, 0x28);
            } else {
                play3DSoundEvent(NULL, (struct Unk3DVecCopy *)arg0->frame.v.pos, (struct Unk3DVecCopy *)arg0->frame.v.vel, 24.0f, 0.2f, 0, 0xC, 0x73, 0x28);
                if (isTerrainCellBlockedAtWorldXz(arg0->frame.v.pos[0], arg0->frame.v.pos[2], D_main_bss_80138058) != 1) {
                    arg0->frame.v.fwd[1] = 0.0f;
                    normalize_vector(arg0->frame.v.fwd);
                    arg0->frame.v.up[0] = 0.0f;
                    arg0->frame.v.up[2] = 0.0f;
                    arg0->frame.v.up[1] = 1.0f;
                    orthonormalizeFrame(arg0->frame.m);
                    mat34CrossRowsAndCopyPos((void *)&D_main_bss_8013800C[arg0->unk0B8], arg0->frame.m, 1.0f);
                    spawnSplineWalkerCraft(arg0->frame.v.pos, 0.375f, 0.46875f, 12);
                }
            }
            spawnSceneDebrisAndEffectCluster(arg0, hit);
            break;
        case 2:
            if (hit == 0) {
                play3DSoundEvent(NULL, (struct Unk3DVecCopy *)arg0->frame.v.pos, (struct Unk3DVecCopy *)arg0->frame.v.vel, 20.0f, 0.2f, 0, 0x3E, 0x7A, 0x28);
            } else {
                play3DSoundEvent(NULL, (struct Unk3DVecCopy *)arg0->frame.v.pos, (struct Unk3DVecCopy *)arg0->frame.v.vel, 24.0f, 0.2f, 0, 0xC, 0x73, 0x28);
                if (isTerrainCellBlockedAtWorldXz(arg0->frame.v.pos[0], arg0->frame.v.pos[2], D_main_bss_80138058) != 1) {
                    arg0->frame.v.fwd[1] = 0.0f;
                    normalize_vector(arg0->frame.v.fwd);
                    arg0->frame.v.up[0] = 0.0f;
                    arg0->frame.v.up[2] = 0.0f;
                    arg0->frame.v.up[1] = 1.0f;
                    orthonormalizeFrame(arg0->frame.m);
                    mat34CrossRowsAndCopyPos((void *)&D_main_bss_8013800C[arg0->unk0B8], arg0->frame.m, 1.0f);
                    spawnSplineWalkerCraft(arg0->frame.v.pos, 0.375f, 0.46875f, 12);
                }
            }
            spawnSceneDebrisAndEffectCluster(arg0, hit);
            orthonormalizeFrame(arg0->frame.m);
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
    orthonormalizeFrame(arg0->frame.m);
    mat34CrossRowsAndCopyPos((void *)mtx, arg0->frame.m, 1.0f);
    updateCraftScaledMatrix(arg0);
}

void computeOrientedTransformFromQuat(struct inner_player_struct *arg0, f32 arg1) {
    struct UnkPlayerMtx *mtx;
    struct UnkSceneSlotTarget *tgt;
    u16 flags;
    Vec4f q;
    f32 ground[10];

    arg0->unk184 -= arg1;
    mtx = &D_main_bss_8013800C[arg0->unk0B8];
    if (arg0->unk184 <= 0.0f) {
        flags = arg0->unk180.flags | 0x100;
        arg0->unk180.flags = flags;
        if (*(u16 *)((u8 *)&D_main_bss_8013800C[arg0->unk0B8] - 0xD0) & 0x20) {
            return;
        }
        arg0->unk180.flags = (flags & 0xFFE6) | 0x20;
        arg0->currentHealth = 0.0f;
        arg0->unk184 = 20.0f;
        orthonormalizeFrame(arg0->frame.m);
        wrapAngleToCyclicRange(arg0->frame.v.pos[0], arg0->frame.v.pos[2], D_main_bss_80138058, (s32)ground);
        if (ground[1] <= arg0->frame.v.pos[1]) {
            arg0->frame.v.pos[1] = ground[1] - 0.125f;
        }
        if (D_mission_overlay_8010CA20 == 0) {
            D_mission_overlay_8010CA18 = ((u8 *)&arg0->unk0B8)[3];
            D_mission_overlay_8010C9E0 |= 2;
        }
        return;
    }
    if (arg0->frame.v.vel[0] > 0.0f || arg0->frame.v.vel[2] > 0.0f) {
        arg0->frame.v.pos[0] += arg0->frame.v.vel[0] * arg1;
        arg0->frame.v.pos[2] += arg0->frame.v.vel[2] * arg1;
        scaleVec3ByScalar(arg0->frame.v.vel, 0.75f, arg0->frame.v.vel);
        if (vec3Length(arg0->frame.v.vel) < 0.025f) {
            arg0->frame.v.vel[0] = 0.0f;
            arg0->frame.v.vel[1] = 0.0f;
            arg0->frame.v.vel[2] = 0.0f;
            arg0->unk0CC[7] = 0.0f;
        }
    }
    wrapAngleToCyclicRange(arg0->frame.v.pos[0], arg0->frame.v.pos[2], D_main_bss_80138058, (s32)ground);
    if (ground[1] <= arg0->frame.v.pos[1]) {
        arg0->frame.v.pos[1] = ground[1] - 0.125f;
    }
    clampVec3ToUnitIfLongerThan(arg0->frame.v.fwd);
    quatFromAxisAngleSafe(q, arg0->frame.v.fwd, 0.0f);
    rotateVec3ByQuat(q, arg0->frame.v.up, arg0->frame.v.up);
    clampVec3ToUnitIfLongerThan(arg0->frame.v.up);
    orthonormalizeFrame(arg0->frame.m);
    mat34CrossRowsAndCopyPos((void *)mtx, arg0->frame.m, 1.0f);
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

static inline u8 isShieldActiveInline(struct inner_player_struct *arg0) {
    if (arg0->advancedShieldTimer > 0.0f) {
        if (arg0->advancedShieldTimer == 1.0f) {
            arg0->advancedShieldTimer -= 0.01f;
        }
        return 1;
    }
    return 0;
}

s32 tickCinematicObjectStateMachine(struct inner_player_struct *arg0, f32 arg1) {
    f32 newHp;

    newHp = arg0->currentHealth - (isShieldActiveInline(arg0) ? 0.0f : arg1);
    arg0->currentHealth = newHp;
    if (newHp <= 0.0f) {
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
            goto clear;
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
        clear:
            D_mission_overlay_801096B8 = 0;
            return 0;
        case 2:
            if (playSpeechClipOncePerLevelInline(gGameSettings.currentLevel != LEVEL_CALAMARI ? 0x124 : 0x208, 1)) {
                goto end;
            }
            break;
        case 5:
            if (playSpeechClipOncePerLevelInline(gGameSettings.currentLevel != LEVEL_CALAMARI ? 0x132 : 0x28C, 1)) {
                goto end;
            }
            break;
    }
    playRandomCutsceneVoiceLine(arg0);
end:
    return 0;
}

extern s32 D_main_bss_80137CE4;
extern u8 D_main_bss_80138838;
extern OSContPad D_main_bss_80130B88[];
s32 func_mission_overlay_800AA6D0(struct MovingPoint *, f32, u16 *);
void tickCutsceneObject(struct inner_player_struct *, f32, f32 *, f32 *, f32 *, u8 *, u8 *);

/* advancePitchTowardTarget, inlined */
static inline void advancePitchTowardTargetInline(struct inner_player_struct *arg0, f32 arg1) {
    if (!(arg0->currentHealth <= 0.0f) && D_main_bss_80137CE4 != 3 && arg0->currentHealth != arg0->maxHealth &&
        D_mission_overlay_801096B8 != 0) {
        switch (arg0->unk0B4) {
            case 0:
            case 1:
            case 5:
            case 8:
                arg0->currentHealth += arg0->maxHealth / 180.0f * arg1;
                if (arg0->currentHealth > arg0->maxHealth) {
                    arg0->currentHealth = arg0->maxHealth;
                }
                break;
        }
    }
}

/* rebuilds right and up around fwd */
static inline void orthogonalizeCraftAxesInline(f32 *right, f32 *up, f32 *fwd) {
    vec3Cross(right, up, fwd);
    normalize_vector(right);
    vec3Cross(up, fwd, right);
    normalize_vector(up);
}

/* play3DSoundEvent at the craft's position and velocity. As inline parameters the float constants reach the call
 * directly (lui a3), so the two 24.0f arguments in case 2 are not CSE'd into one call-saved FPR. */
static inline void playCraftSound3DInline(struct inner_player_struct *arg0, f32 vol, f32 range, s32 arg5, u16 id, u8 arg7,
                                          u8 arg8) {
    play3DSoundEvent(NULL, (struct Unk3DVecCopy *)arg0->frame.v.pos, (struct Unk3DVecCopy *)arg0->frame.v.vel, vol, range, arg5, id,
                     arg7, arg8);
}

void updatePlayerCraftPhysics(struct inner_player_struct *arg0, f32 dt) {
    Vec3f a;
    Vec3f b;
    Vec3f c;
    f32 mat[4][4];
    Vec3f fwd;
    Vec3f up;
    Vec3f right;
    Vec3f side;
    struct PlayerFrameRows *frame = &arg0->frame.v;
    struct UnkPlayerMtx *mtx;
    f32 pitch;
    f32 yaw;
    f32 roll;
    u8 level;
    u8 hit;
    u8 inverted;
    u8 r;
    u16 flags;
    s32 n;
    f32 x;
    f32 sx;
    f32 sy;
    f32 damp;
    f32 rotX;
    f32 rotY;
    f32 rotZ;
    f32 bank;
    f32 ang;
    f32 t;
    f32 hp;
    f32 dot;
    f32 cur;
    f32 target = 0.0f;
    f32 step;

    inverted = 0;
    level = 0;
    damp = 0.0f;
    if (D_mission_overlay_8010CA20 == 7) {
        return;
    }
    if (arg0->advancedShieldTimer > 0.0f && arg0->advancedShieldTimer < 1.0f) {
        arg0->advancedShieldTimer -= dt;
        if (arg0->advancedShieldTimer < 0.0f) {
            arg0->advancedShieldTimer = 0.0f;
        }
    }
    if (fabsfAsm(D_mission_overlay_8010BDD8[arg0->unk0B8][0]) > arg0->unk0CC[23]) {
        if (D_mission_overlay_8010BDD8[arg0->unk0B8][0] > 0.0f) {
            sx = D_mission_overlay_8010BDD8[arg0->unk0B8][0] - arg0->unk0CC[23];
        } else {
            sx = D_mission_overlay_8010BDD8[arg0->unk0B8][0] + arg0->unk0CC[23];
        }
    } else {
        sx = 0.0f;
    }
    if (fabsfAsm(D_mission_overlay_8010BDD8[arg0->unk0B8][1]) > arg0->unk0CC[24]) {
        if (D_mission_overlay_8010BDD8[arg0->unk0B8][1] > 0.0f) {
            sy = D_mission_overlay_8010BDD8[arg0->unk0B8][1] - arg0->unk0CC[23];
        } else {
            sy = D_mission_overlay_8010BDD8[arg0->unk0B8][1] + arg0->unk0CC[24];
        }
    } else {
        sy = 0.0f;
    }
    if (D_main_bss_80138D18[arg0->unk0B8].unk4->unk4 == 2 || D_main_bss_80138D18[arg0->unk0B8].unk4->unk4 == 3) {
        sx *= 0.85f;
        sy *= 0.85f;
    }
    if (!(gGameSettings.unlockAndSettingsFlags[arg0->unk0B8] & 0x40)) {
        switch (arg0->unk0B4) {
            case 3:
            case 4:
                break;
            default:
                sx *= fabsfAsm(sx);
                sy *= fabsfAsm(sy);
                break;
        }
    }
    mtx = &D_main_bss_8013800C[arg0->unk0B8];
    if (D_mission_overlay_801096B0 > 0.0f) {
        D_mission_overlay_801096B0 -= dt;
    }
    if (D_main_bss_80138838 != 0 && (D_main_bss_80138D18[arg0->unk0B8].unk4->unk0 & 0x80)) {
        return;
    }
    flags = *(u16 *)((u8 *)&D_main_bss_8013800C[arg0->unk0B8] - 0xD0);
    if (flags & 8) {
        updateSplineCraftTransform(arg0, dt);
        return;
    }
    if (flags & 0x10) {
        computeOrientedTransformFromQuat(arg0, dt);
        return;
    }
    if (flags & 0x20) {
        return;
    }
    if (flags & 0x40) {
        arg0->unk184 -= dt;
        if (arg0->unk184 <= 0.0f) {
            arg0->unk180.flags = 1;
        }
    }
    advancePitchTowardTargetInline(arg0, dt);

    rotY = rotX = rotZ = 0.0f;
    yaw = arg0->unk0CC[0];
    pitch = arg0->unk0CC[1];
    roll = arg0->unk0CC[2];
    a[0] = mtx->m[0];
    a[1] = mtx->m[3];
    a[2] = mtx->m[6];
    b[0] = 0.0f;
    b[1] = -1.0f;
    b[2] = 0.0f;
    if (vec3Dot(a, b) > 0.0f) {
        inverted = 1;
    }
    t = sx * arg0->unk0CC[11];
    if ((gGameSettings.unlockAndSettingsFlags[arg0->unk0B8] & 0x01000000) &&
        (D_main_bss_80130B88[arg0->unk0B8].button & D_mission_overlay_8010BE18[arg0->unk0B8].asStruct.roll)) {
        rotZ = t * arg0->unk0CC[17] * arg0->unk0CC[12];
        if (arg0->unk0B4 == 0 || arg0->unk0B4 == 5) {
            rotZ *= 1.2f;
        }
    } else {
        rotZ -= -t * arg0->unk0CC[17] * arg0->unk0CC[12];
    }
    if (!(gGameSettings.unlockAndSettingsFlags[arg0->unk0B8] & 0x01000000) ||
        !(D_main_bss_80130B88[arg0->unk0B8].button & D_mission_overlay_8010BE18[arg0->unk0B8].asStruct.roll)) {
        t = sx * arg0->unk0CC[11];
        rotX -= t * arg0->unk0CC[19] * arg0->unk0CC[11];
        switch (arg0->unk0B4) {
            case 0:
            case 1:
            case 2:
            case 5:
            case 6:
            case 7:
            case 8:
                up[0] = 0.0f;
                up[1] = 1.0f;
                up[2] = 0.0f;
                fwd[0] = mtx->m[2];
                fwd[1] = mtx->m[5];
                fwd[2] = mtx->m[8];
                {
                    /* the target keeps these three addresses in s0-s2 across the calls */
                    f32 *pr = right;
                    f32 *pu = up;
                    f32 *pf = fwd;

                    orthogonalizeCraftAxesInline(pr, pu, pf);
                    side[0] = mtx->m[0];
                    side[1] = mtx->m[3];
                    side[2] = mtx->m[6];
                    bank = -sinfApprox(vec3Dot(side, pu)) * 180.0f / 3.1415927f;
                }
                if (fabsfAsm(bank) >= arg0->unk0CC[21]) {
                    rotX *= 0.5f;
                }
                damp = fabsfAsm(rotX) * dt;
                damp *= fabsfAsm(sx) * 2.5f * (fabsfAsm(bank) / arg0->unk0CC[21]);
                break;
        }
        if (rotX < 0.0f) {
            if (inverted) {
                rotX *= 0.5f;
                rotZ *= 1.5f;
            }
        } else if (!inverted) {
            rotX *= 0.5f;
            rotZ *= 1.5f;
        }
    }
    if ((inverted && sx > 0.0f) || (!inverted && sx < 0.0f)) {
        damp = 0.0f;
    }
    x = arg0->unk0CC[18] * arg0->unk0CC[11] * -(sy * arg0->unk0CC[11]);
    if (gGameSettings.unlockAndSettingsFlags[arg0->unk0B8] & 4) {
        x = -x;
    }
    rotY += x;
    arg0->unk0CC[2] += arg0->unk0CC[28];
    if (arg0->unk0CC[28] > 0.0f) {
        arg0->unk0CC[28] -= arg0->unk0CC[29];
        if (arg0->unk0CC[28] < 0.0f) {
            arg0->unk0CC[28] = 0.0f;
        }
    } else {
        arg0->unk0CC[28] += arg0->unk0CC[29];
        if (arg0->unk0CC[28] > 0.0f) {
            arg0->unk0CC[28] = 0.0f;
        }
    }
    arg0->unk0CC[1] += arg0->unk0CC[32];
    if (arg0->unk0CC[32] > 0.0f) {
        arg0->unk0CC[32] -= arg0->unk0CC[33];
        if (arg0->unk0CC[32] < 0.0f) {
            arg0->unk0CC[32] = 0.0f;
        }
    } else {
        arg0->unk0CC[32] += arg0->unk0CC[33];
        if (arg0->unk0CC[32] > 0.0f) {
            arg0->unk0CC[32] = 0.0f;
        }
    }
    if (!(gPlayers[arg0->unk0B8].inner.unk180.flags & 2)) {
        arg0->unk0CC[3] = rotX;
        arg0->unk0CC[4] = rotY;
        arg0->unk0CC[5] = rotZ;
    }
    arg0->unk0CC[3] *= dt;
    arg0->unk0CC[4] *= dt;
    arg0->unk0CC[5] *= dt;
    a[0] = mtx->m[2];
    a[1] = mtx->m[5];
    a[2] = mtx->m[8];
    a[1] = 0.0f;
    clampVec3ToUnitIfLongerThan(a);
    b[0] = mtx->m[2];
    b[1] = mtx->m[5];
    b[2] = mtx->m[8];
    ang = 90.0f - sinfApprox(vec3Dot(a, b)) * 57.29578f;
    if ((gGameSettings.unlockAndSettingsFlags[arg0->unk0B8] & 1) && sy == 0.0f && sx == 0.0f &&
        !(D_main_bss_80130B88[arg0->unk0B8].button & D_mission_overlay_8010BE18[arg0->unk0B8].asStruct.roll)) {
        if (fabsfAsm(ang) > 60.0f && (mtx->m[5] < 0.0f || gGameSettings.currentLevel == LEVEL_TALORAAN)) {
            D_mission_overlay_801096B9 = 1;
        }
        if (fabsfAsm(ang) < 0.5f) {
            D_mission_overlay_801096B9 = 0;
        }
    } else {
        D_mission_overlay_801096B9 = 0;
    }
    if ((gGameSettings.unlockAndSettingsFlags[arg0->unk0B8] & 2) && sy == 0.0f && sx == 0.0f) {
        if ((gGameSettings.unlockAndSettingsFlags[arg0->unk0B8] & 0x01000000) &&
            (D_main_bss_80130B88[arg0->unk0B8].button & D_mission_overlay_8010BE18[arg0->unk0B8].asStruct.roll)) {
            level = 0;
        } else {
            level = 1;
        }
    }
    if (!(gGameSettings.unlockAndSettingsFlags[arg0->unk0B8] & 0x01000000)) {
        if (sy == 0.0f && sx == 0.0f) {
            level = 1;
        } else {
            level = 0;
        }
    }
    if (fabsfAsm(ang) >= 75.0f) {
        level = 0;
    }
    if (fabsfAsm(ang) >= 60.0f) {
        arg0->unk0CC[3] = 0.0f;
    }
    if (fabsfAsm(ang) >= 45.0f) {
        damp *= 1.0f - (fabsfAsm(ang) - 45.0f) / 45.0f;
    }
    arg0->unk0CC[4] -= damp;
    computeCraftSelectTurnFromInput(arg0, dt);
    tickCutsceneObject(arg0, dt, &pitch, &yaw, &roll, &D_mission_overlay_801096B9, &level);
    if (gPlayers[arg0->unk0B8].inner.unk180.flags & 2) {
        D_mission_overlay_801096B9 = 1;
        level = 1;
    } else if (D_main_bss_80130B88[arg0->unk0B8].button & D_mission_overlay_8010BE18[arg0->unk0B8].asStruct.look_around) {
        arg0->unk0CC[3] = 0.0f;
        arg0->unk0CC[4] = 0.0f;
        arg0->unk0CC[5] = 0.0f;
    }
    arg0->unk0CC[4] += arg0->unk0CC[32];
    arg0->unk0CC[5] += arg0->unk0CC[28];
    up[0] = 0.0f;
    up[1] = 1.0f;
    up[2] = 0.0f;
    fwd[0] = mtx->m[2];
    fwd[1] = mtx->m[5];
    fwd[2] = mtx->m[8];
    {
        /* the target keeps these three addresses in s0-s2 across the calls */
        f32 *pr = right;
        f32 *pu = up;
        f32 *pf = fwd;

        orthogonalizeCraftAxesInline(pr, pu, pf);
        side[0] = mtx->m[0];
        side[1] = mtx->m[3];
        side[2] = mtx->m[6];
        bank = -sinfApprox(vec3Dot(side, pu)) * 180.0f / 3.1415927f;
    }
    integrateCraftVelocityAndCollide(arg0, dt);
    *(struct UnkVec3f *)a = *(struct UnkVec3f *)arg0->frame.v.fwd;
    r = stepObjectOrientationTowardTarget(arg0, dt, &pitch, &yaw, &roll, &hit);
    switch (r) {
        case 1:
            D_mission_overlay_801096B9 = 0;
            if (gGameSettings.unlockAndSettingsFlags[arg0->unk0B8] & 0x800000) {
                break;
            }
            if (gPlayers[arg0->unk0B8].inner.unk180.flags & 0x78) {
                break;
            }
            hp = arg0->currentHealth - (isShieldActiveInline(arg0) ? 0.0f : 20.0f);
            arg0->currentHealth = hp;
            if (hp <= 0.0f) {
                if (hit == 0) {
                    spawnSceneDebrisAndEffectCluster(arg0, hit);
                    n = rand() & 3;
                    if (n >= 3) {
                        n = 2;
                    }
                    playSpeechClip(gGameSettings.currentLevel != LEVEL_CALAMARI ? n + 0x116 : n + 0x1FE, 0x73, 0.0f, 0x30);
                } else {
                    spawnNpcDestructionDebris(arg0);
                }
                despawnCraftAnimationSlotNpcsAndMarkStopping(0);
            } else if (hit == 0) {
                playCraftSound3DInline(arg0, 20.0f, 0.2f, 0, 0x3E, 0x7A, 0x28);
                scheduleSceneFormatMessageTimedInline(arg0, 7);
            } else {
                dot = vec3Dot(a, arg0->frame.v.fwd);
                if (dot > 0.9961946f) {
                    scheduleSceneFormatMessageTimedInline(arg0, 4);
                } else if (dot > 0.9659258f) {
                    scheduleSceneFormatMessageTimedInline(arg0, 5);
                } else {
                    scheduleSceneFormatMessageTimedInline(arg0, 6);
                }
                playCraftSound3DInline(arg0, 24.0f, 0.2f, 0, 0xC, 0x73, 0x28);
            }
            break;
        case 2:
            D_mission_overlay_801096B9 = 0;
            playCraftSound3DInline(arg0, 24.0f, 0.5f, 0, 0x22, 0x7E, 0x32);
            if (gGameSettings.unlockAndSettingsFlags[arg0->unk0B8] & 0x800000) {
                break;
            }
            if (gPlayers[arg0->unk0B8].inner.unk180.flags & 0x78) {
                break;
            }
            if (hit == 0) {
                playCraftSound3DInline(arg0, 20.0f, 0.2f, 0, 0x3E, 0x7A, 0x28);
            } else {
                playCraftSound3DInline(arg0, 24.0f, 0.2f, 0, 0xC, 0x73, 0x28);
                if (isTerrainCellBlockedAtWorldXz(arg0->frame.v.pos[0], arg0->frame.v.pos[2], D_main_bss_80138058) != 1) {
                    arg0->frame.v.fwd[1] = 0.0f;
                    normalize_vector(arg0->frame.v.fwd);
                    arg0->frame.v.up[0] = 0.0f;
                    arg0->frame.v.up[1] = 1.0f;
                    arg0->frame.v.up[2] = 0.0f;
                    orthonormalizeFrame(arg0->frame.m);
                    mat34CrossRowsAndCopyPos((void *)&((struct UnkPlayerMtx *)&gPlayers[0].inner.unk250)[arg0->unk0B8], arg0->frame.m, 1.0f);
                    spawnSplineWalkerCraft(arg0->frame.v.pos, 0.375f, 0.46875f, 12);
                }
            }
            spawnSceneDebrisAndEffectCluster(arg0, hit);
            n = rand() & 3;
            if (n >= 3) {
                n = 2;
            }
            playSpeechClip(gGameSettings.currentLevel != LEVEL_CALAMARI ? n + 0x116 : n + 0x1FE, 0x73, 0.0f, 0x30);
            despawnCraftAnimationSlotNpcsAndMarkStopping(0);
            orthonormalizeFrame(arg0->frame.m);
            break;
    }
    if (arg0->frame.v.up[1] < 0.0f) {
        bank = (inverted ? 180.0f : -180.0f) - bank;
    }
    t = -bank * arg0->unk0CC[26];
    t *= dt;
    if (level != 0 && fabsfAsm(bank) > 0.1f) {
        arg0->unk0CC[5] = t;
    }
    if (gPlayers[arg0->unk0B8].inner.unk180.flags & 2) {
        arg0->unk0CC[5] = t;
    }
    if (D_mission_overlay_801096B9 != 0) {
        a[0] = mtx->m[2];
        a[1] = mtx->m[5];
        a[2] = mtx->m[8];
        a[1] = 0.0f;
        clampVec3ToUnitIfLongerThan(a);
        b[0] = mtx->m[2];
        b[1] = mtx->m[5];
        b[2] = mtx->m[8];
        ang = 90.0f - sinfApprox(vec3Dot(a, b)) * 57.29578f;
        arg0->unk0CC[4] = (arg0->frame.v.fwd[1] < 0.0f ? ang * arg0->unk0CC[25] : -ang * arg0->unk0CC[25]) * dt;
    }
    cur = arg0->unk0CC[5];
    target = bank + cur;
    if (!(D_main_bss_80130B88[arg0->unk0B8].button & D_mission_overlay_8010BE18[arg0->unk0B8].asStruct.roll) &&
        (gGameSettings.unlockAndSettingsFlags[arg0->unk0B8] & 0x01000000)) {
        if (!(gPlayers[arg0->unk0B8].inner.unk180.flags & 2) &&
            !(D_main_bss_80130B88[arg0->unk0B8].button & D_mission_overlay_8010BE18[arg0->unk0B8].asStruct.look_around)) {
            if (fabsfAsm(mtx->m[5]) < 0.4f) {
                t = 0.0f;
                if (D_mission_overlay_8010BDD8[arg0->unk0B8][1] < 0.5f) {
                    t = 1.0f;
                }
                if (fabsfAsm(t) != 0.0f) {
                    target = -sx * arg0->unk0CC[21] * arg0->unk0CC[12];
                    if (sx != 0.0f) {
                        step = fabsfAsm(target - bank) * dt;
                        if (step < fabsfAsm(cur)) {
                            arg0->unk0CC[5] = step;
                        }
                        arg0->unk0CC[5] = fabsfAsm(arg0->unk0CC[5]);
                        if (target < bank) {
                            arg0->unk0CC[5] = -arg0->unk0CC[5];
                        }
                    }
                }
            }
        }
    }
    if (!(gGameSettings.unlockAndSettingsFlags[arg0->unk0B8] & 0x01000000) ||
        (!(gPlayers[arg0->unk0B8].inner.unk180.flags & 2) &&
         !(D_main_bss_80130B88[arg0->unk0B8].button & D_mission_overlay_8010BE18[arg0->unk0B8].asStruct.roll) &&
         level == 0)) {
        if (fabsfAsm(target) >= arg0->unk0CC[21]) {
            if ((inverted && sx < 0.0f) || (!inverted && sx > 0.0f)) {
                if (!(gGameSettings.unlockAndSettingsFlags[arg0->unk0B8] & 0x01000000) || fabsfAsm(mtx->m[5]) < 0.3f) {
                    if (inverted) {
                        arg0->unk0CC[5] = (arg0->unk0CC[21] - fabsfAsm(bank)) * dt;
                    } else {
                        arg0->unk0CC[5] = -(arg0->unk0CC[21] - fabsfAsm(bank)) * dt;
                    }
                }
            }
        }
    }
    if (fabsfAsm(arg0->unk0CC[3]) < 0.1f) {
        arg0->unk0CC[3] = 0.0f;
    }
    if (fabsfAsm(arg0->unk0CC[4]) < 0.1f) {
        arg0->unk0CC[4] = 0.0f;
    }
    if (fabsfAsm(arg0->unk0CC[5]) < 0.1f) {
        arg0->unk0CC[5] = 0.0f;
    }
    arg0->unk0CC[0] = yaw + arg0->unk0CC[3];
    floatModulo(arg0->unk0CC[0], 180.0f);
    arg0->unk0CC[1] = pitch + arg0->unk0CC[4];
    floatModulo(arg0->unk0CC[1], 180.0f);
    arg0->unk0CC[2] = roll + arg0->unk0CC[5];
    floatModulo(arg0->unk0CC[2], 180.0f);
    a[0] = mtx->m[2];
    a[1] = mtx->m[5];
    a[2] = mtx->m[8];
    b[0] = 0.0f;
    b[1] = -1.0f;
    b[2] = 0.0f;
    ang = sinfApprox(vec3Dot(a, b)) * 57.29578f;
    if (arg0->unk0CC[22] < ang && arg0->unk0CC[4] < 0.0f) {
        arg0->unk0CC[4] = 0.0f;
        arg0->unk0CC[1] = pitch;
    }
    if (ang < -arg0->unk0CC[22] && arg0->unk0CC[4] > 0.0f) {
        arg0->unk0CC[4] = 0.0f;
        arg0->unk0CC[1] = pitch;
    }
    switch (arg0->unk0B4) {
        case 3:
        case 4:
            buildTransformMatrixFromEulerAngles((void *)mtx, arg0->unk0CC[0], arg0->unk0CC[1], 0.0f);
            break;
        case 0:
        case 1:
        case 2:
        case 5:
        case 6:
        case 7:
        case 8:
        default:
            buildTransformMatrixFromEulerAngles((void *)mat, arg0->unk0CC[3], arg0->unk0CC[4], arg0->unk0CC[5]);
            mat3x4Multiply((void *)mtx, (void *)mat, (void *)mtx);
            break;
    }
    switch (arg0->unk0B4) {
        case 3:
        case 4:
            buildTransformMatrixFromEulerAngles((void *)mat, 0.0f, 0.0f, arg0->unk0CC[2]);
            mat3x4Multiply((void *)mtx, (void *)mat, (void *)mtx);
            break;
    }
    c[0] = mtx->m[2];
    c[1] = mtx->m[5];
    c[2] = mtx->m[8];
    clampVec3ToUnitIfLongerThan(c);
    frame->vel[0] = arg0->unk0CC[7] * c[0];
    frame->vel[1] = arg0->unk0CC[7] * c[1];
    frame->vel[2] = arg0->unk0CC[7] * c[2];
    *(struct UnkVec3f *)frame->fwd = *(struct UnkVec3f *)c;
    func_mission_overlay_800AA6D0((struct MovingPoint *)frame, dt, arg0->unk034);
    addScaledVec3ToVec3(frame->pos, frame->pos, dt, frame->vel);
    frame->up[0] = mtx->m[1];
    frame->up[1] = mtx->m[4];
    frame->up[2] = mtx->m[7];
    updateCraftScaledMatrix(arg0);
    {
        /* needed to match: the target frame has 0x60 unused bytes between the inlined scale matrix (sp+0xD8)
         * and pitch/yaw/roll (sp+0x168); an array declared here is placed after the inline's slot */
        f32 unused[0x18];
    }
}

void applyCraftCapabilityFlags(struct inner_player_struct *arg0) {
    D_mission_overlay_8010BFA8[arg0->unk0B8] |= D_mission_overlay_8010BE18[arg0->unk0B8].asStruct.pause;
    D_mission_overlay_8010BFA8[arg0->unk0B8] |= D_mission_overlay_8010BE18[arg0->unk0B8].asStruct.drop_camera;
    D_mission_overlay_8010BFA8[arg0->unk0B8] |= D_mission_overlay_8010BE18[arg0->unk0B8].asStruct.switch_view;
    D_mission_overlay_8010BFA8[arg0->unk0B8] |= D_mission_overlay_8010BE18[arg0->unk0B8].asStruct.fire_mode;
}

extern u32 D_main_bss_80130B18;

void initPlayerCraftMovementMode(struct inner_player_struct *arg0) {
    f32 shield;

    D_mission_overlay_801096B0 = 0.0f;
    D_mission_overlay_801096B4 = -1;
    arg0->frame.v.vel[0] = 0.0f;
    arg0->frame.v.vel[1] = 0.0f;
    arg0->frame.v.vel[2] = 0.0f;
    D_mission_overlay_801096B8 = 1;
    if (!(((struct UnkPlayerFlags184 *)gPlayers)[arg0->unk0B8].unk184 & 0x40)) {
        arg0->unk1C8 = 2;
        arg0->unk184 = 0.0f;
        arg0->fire_mode = 0;
        arg0->unk1CC = 0xFFFF;
    } else {
        arg0->unk184 = 2.0f;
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
    arg0->unk188 = 0;
    arg0->unk18C = 0.0f;
    arg0->unk17C = 0;
    dispatchEffectObjectBehavior(arg0->unk0B8, arg0->unk0B4, arg0->frame.v.pos);
    D_mission_overlay_8010BC6C = 0;
    D_mission_overlay_8010BC70 = 0;
    arg0->unk198[2] = 0.0f;
    arg0->unk198[1] = 0.0f;
    arg0->unk198[0] = 0.0f;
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
    arg0->unk1BC = 0;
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
        play3DSoundEvent(NULL, (struct Unk3DVecCopy *)arg0->frame.v.pos, (struct Unk3DVecCopy *)arg0->frame.v.vel, 24.0f, 0.6f, 0, 0x1B, 0x7F, 0x5A);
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
        // unk0B4 is the craft id (enum PlayerCraft, 0-8), so every value is covered. The target has no default:
        // an id above 8 skips the switch and uses whatever is in $f20 (adding one moves the jump-table branch).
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
        d[0] = arg0->frame.v.pos[0] - src[0];
        d[1] = arg0->frame.v.pos[1] - src[1];
        d[2] = arg0->frame.v.pos[2] - src[2];
        if ((d[1] > 0.0f && arg0->frame.v.up[1] > 0.0f) || (d[1] < 0.0f && arg0->frame.v.up[1] < 0.0f)) {
            arg0->unk0CC[32] += arg0->unk0CC[31] * scale;
        } else {
            arg0->unk0CC[32] -= arg0->unk0CC[31] * scale;
        }
        clampVec3ToUnitIfLongerThan(d);
        if (vec3Dot(d, arg0->frame.v.fwd) > 0.0f) {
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
                D_mission_overlay_8010B780[var_v1] = 0;
                var_v1 = 0xE;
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

INCLUDE_ASM("asm/nonmatchings/mission_overlay/player_craft_physics", fake_func_800B42BC);

const u32 D_mission_overlay_800A5814[] = { 0x27BD0008, 0x03E00008, 0x00000000 };
