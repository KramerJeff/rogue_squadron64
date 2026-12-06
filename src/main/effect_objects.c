#include "common.h"
#include "player.h"
#include "levels.h"
#include "controller_settings.h"
#include "game_settings.h"

#include "main/random_numbers.h"
#include "main/display_list_builder.h"
#include "main/192E0.h"
#include "main/math_vec_trig.h"
#include "main/npc_slots.h"
#include "main/effect_objects.h"
#include "main/terrain_sampling.h"
#include "mission_overlay/vector_angle_helpers.h"
#include "main/audio_listener_snd_load.h"
#include "main/level_config.h"
#include "main/bss_80130B10.h"
#include "main/dat_file_loading.h"
#include "mission_overlay/player_craft_physics.h"
#include "mission_overlay/craft_animation_slots.h"
#include "main/object_collision.h"

void resetEffectObjectVecQuads(s32);
void buildEffectObjectWorldTransform(struct UnkEffectObject *, f32);
void updateEffectObjectMotionOnTerrain(struct UnkEffectObject *, f32);
extern s32 D_8010CA20;
// The analog stick of each player: an x/y float pair.
struct UnkStickXY {
    f32 x;
    f32 y;
};
extern struct UnkStickXY D_8010BDD8[];
extern u16 D_8010BE1E;
extern u16 D_8010BE38;
extern u16 D_main_bss_8013957C;
extern s32 D_main_8009DEE0[][4];
extern u32 D_8010C9E0;
extern s32 D_main_8009EC10;

// A float triple, an array so that the vector helpers may read all three.
struct UnkEffVec3 {
    Vec3f f;
};

// A vector with an integer view of its bits.
union UnkEffectVec3Bits {
    struct UnkEffVec3 v;
    s32 bits[3];
};

// Cleared as a float, but initEffectObjectFromLevelData stores its level.dat item name here.
union UnkEffectF0 {
    f32 f;
    char *name;
};

struct UnkEffectObject {
    u16 unk00;
    u16 unk02;
    u16 unk04;
    u16 unk06;
    s32 unk08;
    s32 unk0C;
    struct UnkEffVec3 unk10;
    struct UnkEffVec3 unk1C;
    struct PlayerMtx unk28;
    union UnkEffectVec3Bits unk58;
    struct UnkEffVec3 unk64;
    void *unk70;
    void *unk74;
    union UnkEffectVec3Bits unk78;
    struct UnkEffVec3 unk84;
    struct UnkEffVec3 *unk90;
    f32 unk94;
    f32 unk98;
    f32 unk9C;
    f32 unkA0;
    f32 unkA4;
    f32 unkA8;
    f32 unkAC;
    f32 unkB0;
    f32 unkB4;
    f32 unkB8;
    struct UnkEffectObject *unkBC;
    struct UnkEffectObject *unkC0;
    f32 unkC4;
    f32 unkC8;
    f32 unkCC;
    f32 unkD0;
    f32 unkD4;
    f32 unkD8;
    f32 unkDC;
    f32 unkE0;
    f32 unkE4;
    f32 unkE8;
    f32 unkEC;
    union UnkEffectF0 unkF0;
    u16 unkF4;
    u16 unkF6;
}; // size 0xF8

struct UnkCinematicNodeState {
    u16 unk0;
    u8 pad2[6];
    s32 unk8;
};

// The camera block at UnkSceneNode+8 (its 4x3 matrix is at +0x2C).
struct UnkSceneCam {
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
};

struct UnkSceneNode {
    u8 pad000[4];
    struct UnkCinematicNodeState *unk04;
    s32 unk08;
    s32 unk0C;
    s32 unk10;
    s32 unk14;
    s32 unk18;
    s32 unk1C;
    s32 unk20;
    s32 unk24;
    f32 unk28;
    f32 unk2C;
    f32 unk30;
    struct PlayerMtx unk34;
    s32 unk64;
    s32 unk68;
    s32 unk6C;
    s32 unk70;
    s32 unk74;
    u8 pad078[0xCC];
};

extern struct UnkSceneNode D_main_bss_80138D18[];
extern s32 D_main_bss_80138260;
extern struct UnkSceneNode *D_main_bss_80138894;
extern struct UnkEffectObject D_main_bss_80138268[][6];
extern struct UnkEffectObject D_main_bss_80138930[][4];
extern void *D_main_8009EB98[];
extern u8 D_main_8009EBBC;

void updatePlayerVehicleByControlMode(struct UnkEffectObject *, f32);
void updateEffectObjectOrientationQuat(struct UnkSceneNode *, struct UnkEffectObject *, f32);
struct UnkEffectPieceDef;
void updateEffectObjectTransformPieces(struct UnkEffectPieceDef *, s32, void *, f32, s32);
void getConfigFloatPair(f32 *, f32 *);
f32 sinf(f32);
f32 cosf(f32);
s32 sampleTerrainAtNpcPosition(f32 *, f32 *, void *, f32 *);
extern u8 D_main_bss_80138058[];

static inline f32 fabsfAsm(f32 x) { f32 r; __asm__ volatile("abs.s %0,%1" : "=f"(r) : "f"(x)); return r; }

extern struct {
    struct UnkEffectObject obj;
    u8 padF8[0x3E0 - 0xF8];
} D_main_bss_80138C18[];
extern struct {
    u8 pad00[0x24];
    struct UnkEffVec3 pos;
} D_main_bss_80137A80;
extern struct {
    struct PlayerMtx mtx;
    u8 pad30[0x2A0 - 0x30];
} D_main_bss_8013800C[];
extern struct {
    struct UnkEffectObject obj;
    u8 padF8[0x3E0 - 0xF8];
} D_main_bss_80138A28[];
extern u8 D_main_8009EC14[];
extern u16 D_main_8009EBC4;


// Body of setupSceneNodeTransitionBetweenNodes. initEffectObjectDefaults contains an inline copy of it.
static inline void startSceneNodeTransitionInline(s32 idx, struct UnkEffectObject *a, struct UnkEffectObject *b,
                                                  void *arg3, f32 arg4, f32 arg5) {
    struct UnkEffectObject *t;

    if (a != b) {
        t = &D_main_bss_80138930[idx][0];
        t->unk02 = 4;
        t->unkBC = a;
        t->unkC0 = b;
        t->unkC4 = 0;
        t->unkC8 = arg4;
        t->unk00 |= 1;
        t->unkCC = arg5;
        t->unk74 = arg3;
        if (D_main_bss_80138260 == 1) {
            D_main_bss_80138894->unk04 = (struct UnkCinematicNodeState *)t;
            D_main_bss_80138D18[idx].unk04 = (struct UnkCinematicNodeState *)t;
        } else {
            D_main_bss_80138D18[idx].unk04 = (struct UnkCinematicNodeState *)t;
        }
        t->unk28 = a->unk28;
        t->unk10 = a->unk10;
        t->unk1C = a->unk1C;
        a->unk00 |= 1;
        b->unk00 |= 1;
        b->unk28 = a->unk28;
        b->unk10.f[0] = b->unk28.m[3][0];
        b->unk10.f[1] = b->unk28.m[3][1];
        b->unk10.f[2] = b->unk28.m[3][2];
        b->unk98 = b->unkA0;
        b->unk9C = b->unkA0;
        D_main_bss_80138D18[idx].unk04 = (struct UnkCinematicNodeState *)t;
        updateAudioListenerPosFromPlayer();
    }
}

// buf is one scratch block (the match depends on this stack layout and on q being based on it):
// [0] terrain hit, [10] probe vector, [14] four 3-float corners, [26] ground sample, [36] delta.
void applyPlayerVehicleStateUpdate(struct UnkEffectObject *obj) {
    f32 buf[40];
    struct UnkSceneNode *node;
    struct UnkEffectObject *cur;
    f32 f;
    f32 *q;
    s32 i;

    node = &D_main_bss_80138D18[obj->unk0C];
    cur = (struct UnkEffectObject *)node->unk04;
    if (cur->unk04 == 3) {
        return;
    }
    if (obj->unk00 & 0x20) {
        if (obj->unk04 == 3) {
            return;
        }
    } else {
        if (obj == cur) {
            buf[10] = (f32)(-node->unk18) * 0.5 * (240.0 / node->unk1C);
            buf[11] = (f32)(-node->unk1C) * 0.5 * (240.0 / node->unk1C);
            f = (node->unk28 + 2.0f) * 0.5f * 3.1415927f / 180.0f;
            f = sinf(f) / cosf(f);
            buf[12] = 120.0f / f;
            f = node->unk2C + node->unk2C;
            normalize_vector(&buf[10]);
            buf[10] = buf[10] * f;
            buf[11] = buf[11] * f;
            buf[12] = buf[12] * f;
            transformVec3ByMat34(obj->unk28.m, &buf[10], &buf[14]);
            buf[10] = -buf[10];
            transformVec3ByMat34(obj->unk28.m, &buf[10], &buf[17]);
            buf[11] = -buf[11];
            transformVec3ByMat34(obj->unk28.m, &buf[10], &buf[20]);
            buf[10] = -buf[10];
            transformVec3ByMat34(obj->unk28.m, &buf[10], &buf[23]);
            for (i = 0; i < 3; i++) {
                q = &buf[i * 3] + 14;
                buf[10] = q[0] - obj->unk10.f[0];
                buf[11] = q[1] - obj->unk10.f[1];
                buf[12] = q[2] - obj->unk10.f[2];
                if (sampleTerrainAtNpcPosition(obj->unk10.f, &buf[10], D_main_bss_80138058, buf)) {
                    clampVec3ToUnitIfLongerThan(&buf[10]);
                    buf[10] = -buf[10];
                    buf[11] = -buf[11];
                    buf[12] = -buf[12];
                    addScaledVec3ToVec3(obj->unk10.f, buf, f, &buf[10]);
                    obj->unk28.m[3][0] = obj->unk10.f[0];
                    obj->unk28.m[3][1] = obj->unk10.f[1];
                    obj->unk28.m[3][2] = obj->unk10.f[2];
                }
            }
        }
        if (obj->unk04 == 3) {
            return;
        }
    }
    f = wrapAngleToCyclicRange(obj->unk28.m[3][0], obj->unk28.m[3][2], D_main_bss_80138058, &buf[26]) -
        obj->unk28.m[3][1];
    buf[36] = obj->unk10.f[0] - buf[26];
    buf[37] = obj->unk10.f[1] - buf[27];
    {
        // buf[28] must be loaded before obj->unk10.f[2] for the match.
        f32 groundZ = buf[28];

        buf[38] = obj->unk10.f[2] - groundZ;
    }
    vec3Length(&buf[36]);
    if (f < obj->unkB8) {
        obj->unk10.f[1] = obj->unk28.m[3][1] = buf[27] - obj->unkB8;
    }
}

void rotateObjectMatrixAboutStoredAxis(struct UnkEffectObject *obj, f32 dt) {
    struct PlayerMtx m;
    f32 w[4];
    f32 v[4];
    f32 pos[4];
    f32 q2[4];
    f32 q3[4];
    f32 q1[4];

    m = *(struct PlayerMtx *)obj->unk74;
    *(struct UnkEffVec3 *)v = obj->unk58.v;
    if (v[0] != 0.0f || v[1] != 0.0f || v[2] != 0.0f) {
        transformVec3ByMat34(m.m, v, w);
        m.m[3][0] = w[0];
        m.m[3][1] = w[1];
        m.m[3][2] = w[2];
    } else {
        w[0] = m.m[3][0];
        w[1] = m.m[3][1];
        w[2] = m.m[3][2];
    }
    quatFromCardinalAxis(q2, 1, obj->unkD0);
    quatFromCardinalAxis(q3, 0, obj->unkE0);
    quatMultiply(q2, q3, q1);
    quatToRotationMatrix(q1, m.m);
    obj->unk94 = obj->unk94 + obj->unkDC * dt;
    if (obj->unk94 < 1.5f) {
        obj->unk94 = 1.5f;
        obj->unkDC = 0.0f;
    }
    v[0] = 0.0f;
    v[1] = 0.0f;
    v[2] = obj->unk94;
    rotateVec3ByMat3x3(m.m, v, v);
    pos[0] = ((struct PlayerMtx *)obj->unk74)->m[3][0];
    pos[1] = ((struct PlayerMtx *)obj->unk74)->m[3][1];
    pos[2] = ((struct PlayerMtx *)obj->unk74)->m[3][2];
    v[0] += pos[0];
    v[1] += pos[1];
    v[2] += pos[2];
    obj->unk28.m[3][0] = v[0];
    obj->unk28.m[3][1] = v[1];
    obj->unk28.m[3][2] = v[2];
    obj->unk10 = *(struct UnkEffVec3 *)v;
    obj->unkD0 = obj->unkD0 + obj->unkD8 * dt;
    floatModulo(obj->unkD0, 180.0f);
}

extern u8 D_main_bss_80138838;
extern u8 D_main_bss_80137CF4;

void updatePlayerVehicleByControlMode(struct UnkEffectObject *obj, f32 dt) {
    struct UnkEffVec3 v;
    f32 w[3];
    f32 u[3];
    struct PlayerMtx m;
    f32 d[3];
    f32 a[3];
    f32 b[3];
    struct UnkEffVec3 saved;
    f32 speed = 0.0f;
    f32 f;
    f32 cur;
    f32 diff;
    f32 step;
    f32 t;
    f32 len;
    struct UnkEffectObject *node;

    if (D_main_bss_80137CF4 != 0) {
        return;
    }
    if (D_main_bss_80138838 != 0 && obj->unk02 != 4) {
        return;
    }
    saved = obj->unk10;
    switch (obj->unk02) {
    case 0:
        buildOrientationFromPosAndAngles(obj->unk28.m, obj->unk10.f, obj->unk1C.f);
        break;
    case 2:
        v = obj->unk58.v;
        buildOrientationFromPosAndAngles(obj->unk28.m, obj->unk10.f, obj->unk1C.f);
        if (v.f[0] != 0.0f || v.f[1] != 0.0f || v.f[2] != 0.0f) {
            transformVec3ByMat34(obj->unk28.m, v.f, w);
            obj->unk28.m[3][0] = w[0];
            obj->unk28.m[3][1] = w[1];
            obj->unk28.m[3][2] = w[2];
        }
        break;
    case 1:
        if (obj->unk00 & 0x200) {
            computeAngleToTargetFromTransform(obj->unk70, obj->unk10.f, obj->unk1C.f);
            obj->unk1C.f[1] = 0.0f;
            obj->unk1C.f[2] = 0.0f;
            buildOrientationFromPosAndAngles(obj->unk28.m, obj->unk10.f, obj->unk1C.f);
        } else {
            obj->unk28 = *(struct PlayerMtx *)obj->unk70;
        }
        if (obj->unk90 != NULL) {
            obj->unk1C = *obj->unk90;
            obj->unk10.f[0] = ((struct PlayerMtx *)obj->unk70)->m[3][0];
            obj->unk10.f[1] = ((struct PlayerMtx *)obj->unk70)->m[3][1];
            obj->unk10.f[2] = ((struct PlayerMtx *)obj->unk70)->m[3][2];
        } else {
            computeAngleToTargetFromTransform(obj->unk28.m, obj->unk10.f, obj->unk1C.f);
        }
        v = obj->unk58.v;
        if (v.f[0] != 0.0f || v.f[1] != 0.0f || v.f[2] != 0.0f) {
            transformVec3ByMat34(obj->unk28.m, v.f, w);
            obj->unk28.m[3][0] = w[0];
            obj->unk28.m[3][1] = w[1];
            obj->unk28.m[3][2] = w[2];
        }
        break;
    case 3:
        m = *(struct PlayerMtx *)obj->unk70;
        v = obj->unk58.v;
        if (v.f[0] != 0.0f || v.f[1] != 0.0f || v.f[2] != 0.0f) {
            transformVec3ByMat34(m.m, v.f, w);
            m.m[3][0] = w[0];
            m.m[3][1] = w[1];
            m.m[3][2] = w[2];
        } else {
            w[0] = m.m[3][0];
            w[1] = m.m[3][1];
            w[2] = m.m[3][2];
        }
        if (obj->unkA4 < dt && obj->unkA4 != 0.0f) {
            v.f[0] = w[0] - obj->unk10.f[0];
            v.f[1] = w[1] - obj->unk10.f[1];
            v.f[2] = w[2] - obj->unk10.f[2];
            clampVec3ToUnitIfLongerThan(v.f);
            obj->unk10.f[0] = obj->unk10.f[0] + obj->unk98 * (dt - obj->unkA4) * v.f[0];
            obj->unk10.f[1] = obj->unk10.f[1] + obj->unk98 * (dt - obj->unkA4) * v.f[1];
            obj->unk10.f[2] = obj->unk10.f[2] + obj->unk98 * (dt - obj->unkA4) * v.f[2];
            dt = obj->unkA4;
            obj->unk28.m[3][1] = obj->unk10.f[1];
            obj->unk28.m[3][0] = obj->unk10.f[0];
            obj->unk28.m[3][2] = obj->unk10.f[2];
        }
        obj->unkA4 = dt;
        d[0] = w[0] - obj->unk10.f[0];
        d[1] = w[1] - obj->unk10.f[1];
        d[2] = w[2] - obj->unk10.f[2];
        len = vec3Length(d);
        if (len > 0.01f) {
            f = fabsfAsm(len - obj->unk94);
            if (f > 1.0f) {
                f = 1.0f;
            }
            // step and f are each assigned more than once: that keeps sched1 and the register choices
            // (unk9C reused for step, |diff| in f's register) as in the target.
            step = obj->unk9C;
            speed = f * step;
            cur = obj->unk98;
            diff = speed - cur;
            f = fabsfAsm(diff);
            step = step * dt;
            f = f * dt;
            if (f < step) {
                step = f;
            }
            if (step < 0.01f) {
                step = 0.0f;
            }
            if (diff > 0.0f) {
                obj->unk98 = cur + step;
            } else {
                obj->unk98 = cur - step;
            }
            if (speed < obj->unk98) {
                obj->unk98 = speed;
            }
            clampVec3ToUnitIfLongerThan(d);
            obj->unk10.f[0] = obj->unk10.f[0] + obj->unk98 * dt * d[0];
            obj->unk10.f[1] = obj->unk10.f[1] + obj->unk98 * dt * d[1];
            obj->unk10.f[2] = obj->unk10.f[2] + obj->unk98 * dt * d[2];
            obj->unk28.m[3][1] = obj->unk10.f[1];
            obj->unk28.m[3][0] = obj->unk10.f[0];
            obj->unk28.m[3][2] = obj->unk10.f[2];
        } else {
            obj->unk28.m[3][0] = m.m[3][0];
            obj->unk28.m[3][1] = m.m[3][1];
            obj->unk28.m[3][2] = m.m[3][2];
            obj->unk10.f[1] = obj->unk28.m[3][1];
            obj->unk10.f[0] = obj->unk28.m[3][0];
            obj->unk10.f[2] = obj->unk28.m[3][2];
        }
        node = (struct UnkEffectObject *)D_main_bss_80138D18[obj->unk0C].unk04;
        if (node->unk02 == 4 && node->unkC0 == obj) {
            obj->unk98 = speed;
        }
        break;
    case 4:
        if (obj->unkCC > 0.0f) {
            break;
        }
        t = obj->unkC4 / obj->unkC8;
        if (t > 1.0) {
            t = 1.0f;
        }
        a[0] = obj->unkBC->unk28.m[3][0];
        a[1] = obj->unkBC->unk28.m[3][1];
        a[2] = obj->unkBC->unk28.m[3][2];
        b[0] = obj->unkC0->unk28.m[3][0];
        b[1] = obj->unkC0->unk28.m[3][1];
        b[2] = obj->unkC0->unk28.m[3][2];
        obj->unk10.f[0] = b[0] - a[0];
        obj->unk10.f[1] = b[1] - a[1];
        obj->unk10.f[2] = b[2] - a[2];
        addScaledVec3ToVec3(obj->unk10.f, a, t, obj->unk10.f);
        obj->unk28.m[3][0] = obj->unk10.f[0];
        obj->unk28.m[3][1] = obj->unk10.f[1];
        obj->unk28.m[3][2] = obj->unk10.f[2];
        if (obj == (struct UnkEffectObject *)D_main_bss_80138D18[obj->unk0C].unk04) {
            updateAudioListenerPosFromPlayer();
        }
        break;
    }
    if (obj->unk04 == 4) {
        rotateObjectMatrixAboutStoredAxis(obj, dt);
    }
    if (obj->unk00 & 8) {
        v.f[0] = ((struct PlayerMtx *)obj->unk74)->m[0][2];
        v.f[1] = ((struct PlayerMtx *)obj->unk74)->m[1][2];
        v.f[2] = ((struct PlayerMtx *)obj->unk74)->m[2][2];
        v.f[1] = 0.0f;
        clampVec3ToUnitIfLongerThan(v.f);
        u[0] = obj->unk28.m[0][2];
        u[1] = obj->unk28.m[1][2];
        u[2] = obj->unk28.m[2][2];
        u[1] = 0.0f;
        clampVec3ToUnitIfLongerThan(u);
        if (vec3Dot(v.f, u) < 0.0f) {
            obj->unk10 = saved;
        } else {
            transformVec3ByMat34(obj->unk74, obj->unk78.v.f, w);
            d[0] = obj->unk10.f[0] - w[0];
            d[1] = obj->unk10.f[1] - w[1];
            d[2] = obj->unk10.f[2] - w[2];
            // The target's block order needs the shared position update below (goto, not a nested if).
            if (!(vec3Length(d) >= 2.5f)) {
                goto skip;
            }
            clampVec3ToUnitIfLongerThan(d);
            addScaledVec3ToVec3(obj->unk10.f, w, 2.5f, d);
        }
        obj->unk28.m[3][0] = obj->unk10.f[0];
        obj->unk28.m[3][1] = obj->unk10.f[1];
        obj->unk28.m[3][2] = obj->unk10.f[2];
    }
skip:
    // fold merges the two tests into one word test (lw; and 0x04100000), as in the target.
    if (obj->unk04 == 0 && !(obj->unk00 & 0x400) && !(obj->unk00 & 0x10)) {
        transformVec3ByMat34(obj->unk74, obj->unk78.v.f, w);
        d[0] = obj->unk10.f[0] - w[0];
        d[1] = obj->unk10.f[1] - w[1];
        d[2] = obj->unk10.f[2] - w[2];
        if (vec3Length(d) >= 8.75f) {
            obj->unk28 = *(struct PlayerMtx *)obj->unk74;
            obj->unk10.f[0] = obj->unk28.m[3][0];
            obj->unk10.f[1] = obj->unk28.m[3][1];
            obj->unk10.f[2] = obj->unk28.m[3][2];
            updateAudioListenerPosFromPlayer();
        }
    }
    applyPlayerVehicleStateUpdate(obj);
}

// Returns the first NPC (other than the player's own craft) whose segment object the probe p->q hits.
static inline u16 findNpcSegmentHitInline(s32 player, u16 chain, f32 *p, f32 *q, f32 *hit) {
    f32 pad[6];
    struct findActiveNpcInSlotChain_arg1 it;
    u16 self;
    u16 idx;
    u32 ctx;

    if (D_8010CA20 == 5) {
        return 0xFFFF;
    }
    self = gPlayers[player].unk002;
    for (idx = findActiveNpcInSlotChain(chain, &it); idx != 0xFFFF; idx = revalidateNpcSlotIterator(&it)) {
        ctx = getNpcContextByIndex(idx)->unk0C;
        if (ctx != 0 && idx != self && findSegmentObjectSphereHit((struct D_main_bss_801394E8_type *)ctx, (struct Struct3f *)p, q, (struct SegmentSphereHit *)hit)) {
            return idx;
        }
    }
    return 0xFFFF;
}

void updateEffectObjectMotionOnTerrain(struct UnkEffectObject *obj, f32 dt) {
    f32 p[4];
    f32 q[4];
    f32 r[4];
    f32 hit[4];
    u16 found;
    f32 *pos;

    if (D_8010CA20 != 5 && obj->unk74 != NULL) {
        *(struct UnkEffVec3 *)q = obj->unk78.v;
        transformVec3ByMat34(obj->unk74, q, p);
        q[0] = obj->unk10.f[0] - p[0];
        q[1] = obj->unk10.f[1] - p[1];
        q[2] = obj->unk10.f[2] - p[2];
        if (sampleTerrainAtNpcPosition(p, q, D_main_bss_80138058, hit)) {
            obj->unkB4 = obj->unkB4 + dt;
            if (obj->unkB4 > 0.5f) {
                obj->unk10 = *(struct UnkEffVec3 *)hit;
                obj->unk28.m[3][0] = obj->unk10.f[0];
                obj->unk28.m[3][1] = obj->unk10.f[1];
                obj->unk28.m[3][2] = obj->unk10.f[2];
                applyPlayerVehicleStateUpdate(obj);
                updateAudioListenerPosFromPlayer();
                obj->unkB4 = 0.0f;
            }
        } else {
            found = findNpcSegmentHitInline(obj->unk0C, D_main_bss_8013957C, p, q, hit);
            if (found != 0xFFFF) {
                obj->unkB4 = obj->unkB4 + dt;
                if (obj->unkB4 > 0.5f) {
                    pos = getNpcContextField8(found);
                    r[0] = p[0] - pos[0];
                    r[1] = p[1] - pos[1];
                    r[2] = p[2] - pos[2];
                    obj->unk10.f[1] = obj->unk10.f[1] - dt;
                    obj->unk28.m[3][1] = obj->unk10.f[1];
                    applyPlayerVehicleStateUpdate(obj);
                    updateAudioListenerPosFromPlayer();
                }
            } else {
                obj->unkB4 = 0.0f;
            }
        }
    }
}

void applyObjectLocalToWorldTransform(struct UnkEffectObject *obj, f32 dt) {
    Mat4x3 m;
    f32 saved[3];
    f32 yaw;
    f32 pitch;
    f32 roll;
    f32 fwd;
    f32 f;
    f32 (*mtx)[3];

    if (obj->unk04 == 0) {
        fwd = 0.0f;
        roll = 0.0f;
        pitch = 0.0f;
        yaw = 0.0f;
        if (D_main_bss_80130B88[0].button & D_8010BE1E) {
            if (fabsfAsm(D_8010BDD8[0].x) > 0.1f || fabsfAsm(D_8010BDD8[0].y) > 0.1f) {
                if (fabsfAsm(D_8010BDD8[0].x) > 0.1f) {
                    yaw = D_8010BDD8[0].x * -90.0f * dt;
                }
                if (fabsfAsm(D_8010BDD8[0].y) > 0.1f) {
                    pitch = D_8010BDD8[0].y * 90.0f * dt;
                }
                goto after;
            }
        }
        if (D_main_bss_80130B88[0].button & D_8010BE38) {
            if (fabsfAsm(D_8010BDD8[0].x) > 0.1f) {
                roll = D_8010BDD8[0].x * -90.0f * dt;
            }
        } else {
            if (fabsfAsm(D_8010BDD8[0].y) > 0.1f) {
                fwd = D_8010BDD8[0].y * 2.5;
            }
            if (fabsfAsm(D_8010BDD8[0].x) > 0.1f) {
                yaw = D_8010BDD8[0].x * -90.0f * dt;
            }
        }
    after:
        if (D_main_bss_80130B88[0].button & 0x2000) {
            fwd = fwd * 10.0f;
        }
        if (D_main_bss_80130B88[0].button & 2) {
            fwd = fwd / 10.0f;
        }
        buildTransformMatrixFromEulerAngles(m, yaw, pitch, roll);
        mtx = obj->unk28.m;
        saved[0] = obj->unk28.m[3][0];
        saved[1] = obj->unk28.m[3][1];
        saved[2] = obj->unk28.m[3][2];
        mat3x4Multiply(mtx, m, mtx);
        obj->unk28.m[3][0] = saved[0];
        obj->unk28.m[3][1] = saved[1];
        obj->unk28.m[3][2] = saved[2];
        computeAngleToTargetFromTransform(mtx, obj->unk10.f, obj->unk1C.f);
        if (fwd != 0.0f) {
            f = fwd * dt;
            saved[0] = obj->unk28.m[0][2];
            saved[1] = obj->unk28.m[1][2];
            saved[2] = obj->unk28.m[2][2];
            obj->unk10.f[0] = obj->unk10.f[0] + f * saved[0];
            obj->unk10.f[1] = obj->unk10.f[1] + f * saved[1];
            obj->unk10.f[2] = obj->unk10.f[2] + f * saved[2];
            obj->unk28.m[3][1] = obj->unk10.f[1];
            obj->unk28.m[3][0] = obj->unk10.f[0];
            obj->unk28.m[3][2] = obj->unk10.f[2];
        }
        applyPlayerVehicleStateUpdate(obj);
    }
}

extern u8 D_main_bss_80138925;
extern u8 D_main_bss_80138926;
void destroyEffectObjectAndAssets(s32, char *);

// Sets angles to the pitch and yaw of the translation from dst to src, and the roll to roll. The callers then
// rebuild the matrix themselves (the roll-0 caller passes the constant).
static inline void orientTowardMatrixInline(struct PlayerMtx *dst, struct PlayerMtx *src, f32 *angles, f32 roll) {
    f32 d[3];
    f32 len;
    f32 inv;

    d[0] = src->m[3][0] - dst->m[3][0];
    d[1] = src->m[3][1] - dst->m[3][1];
    d[2] = src->m[3][2] - dst->m[3][2];
    len = vec3Length(d);
    angles[2] = roll;
    if (len > 0.0001f) {
        inv = 1.0f / len;
        d[0] = inv * d[0];
        d[1] = inv * d[1];
        d[2] = inv * d[2];
        angles[1] = sinfApprox(d[1]) * 57.29578f;
        angles[0] = atan2Approx(-d[0], d[2]) * 57.29578f;
    }
}

void updateEffectObjectOrientationQuat(struct UnkSceneNode *node, struct UnkEffectObject *obj, f32 dt) {
    struct PlayerMtx m;
    struct PlayerMtx r;
    struct UnkEffVec3 a;
    struct UnkEffVec3 b;
    struct UnkEffVec3 axis;
    f32 pos[4];
    f32 ang[4];
    f32 angA[4];
    f32 angB[4];
    f32 q[4];
    f32 t;
    f32 f;
    struct UnkEffectObject *o;

    if (D_main_bss_80137CF4 != 0) {
        return;
    }
    t = obj->unkC4 / obj->unkC8;
    if (t > 1.0) {
        t = 1.0f;
    }
    if (obj->unk00 & 0x20) {
        obj->unkEC = obj->unkEC - dt;
        if (obj->unkEC <= 0.0f) {
            if (D_main_8009EBBC != 0 && obj->unk08 == 3) {
                D_main_8009EBBC = 0;
                destroyEffectObjectAndAssets(obj->unk0C, NULL);
            } else {
                destroyEffectObjectAndAssets(obj->unk0C, obj->unkF0.name);
            }
            obj->unkEC = 1000.0f;
        }
    }
    if ((D_main_bss_80138925 != 0 || D_main_bss_80138926 != 0) && D_main_bss_80138838 != 0 && (obj->unk00 & 0x80)) {
        applyObjectLocalToWorldTransform(obj, dt);
        return;
    }
    switch (obj->unk02) {
    case 2:
    case 3:
        m = *(struct PlayerMtx *)obj->unk74;
        a = obj->unk78.v;
        transformVec3ByMat34(m.m, a.f, b.f);
        m.m[3][0] = b.f[0];
        m.m[3][1] = b.f[1];
        m.m[3][2] = b.f[2];
        if (obj->unk04 == 1) {
            a.f[0] = obj->unk28.m[0][2];
            a.f[1] = obj->unk28.m[1][2];
            a.f[2] = obj->unk28.m[2][2];
            clampVec3ToUnitIfLongerThan(a.f);
            b.f[0] = obj->unk28.m[3][0];
            b.f[1] = obj->unk28.m[3][1];
            b.f[2] = obj->unk28.m[3][2];
            axis.f[0] = m.m[3][0];
            axis.f[1] = m.m[3][1];
            axis.f[2] = m.m[3][2];
            b.f[0] = axis.f[0] - b.f[0];
            b.f[1] = axis.f[1] - b.f[1];
            b.f[2] = axis.f[2] - b.f[2];
            clampVec3ToUnitIfLongerThan(b.f);
            vec3Cross(axis.f, a.f, b.f);
            clampVec3ToUnitIfLongerThan(axis.f);
            f = 90.0f - sinfApprox(vec3Dot(a.f, b.f)) * 57.29578f;
            if (fabsfAsm(f) > 0.01f) {
                quatFromAxisAngleSafe(q, axis.f, f);
                quatToRotationMatrix(q, r.m);
                r.m[3][0] = 0.0f;
                r.m[3][1] = 0.0f;
                r.m[3][2] = 0.0f;
                a.f[0] = obj->unk28.m[3][0];
                a.f[1] = obj->unk28.m[3][1];
                a.f[2] = obj->unk28.m[3][2];
                mat3x4Multiply(r.m, obj->unk28.m, obj->unk28.m);
                obj->unk28.m[3][0] = a.f[0];
                obj->unk28.m[3][1] = a.f[1];
                obj->unk28.m[3][2] = a.f[2];
            }
            a.f[0] = obj->unk28.m[0][2];
            a.f[1] = obj->unk28.m[1][2];
            a.f[2] = obj->unk28.m[2][2];
            clampVec3ToUnitIfLongerThan(a.f);
            b.f[0] = m.m[0][2];
            b.f[1] = m.m[1][2];
            b.f[2] = m.m[2][2];
            clampVec3ToUnitIfLongerThan(b.f);
            vec3Cross(axis.f, b.f, a.f);
            clampVec3ToUnitIfLongerThan(axis.f);
            f = 90.0f - sinfApprox(vec3Dot(a.f, b.f)) * 57.29578f;
            quatFromAxisAngleSafe(q, axis.f, -f);
            b.f[0] = obj->unk28.m[0][1];
            b.f[1] = obj->unk28.m[1][1];
            b.f[2] = obj->unk28.m[2][1];
            clampVec3ToUnitIfLongerThan(b.f);
            rotateVec3ByQuat(q, b.f, a.f);
            clampVec3ToUnitIfLongerThan(a.f);
            b.f[0] = m.m[0][1];
            b.f[1] = m.m[1][1];
            b.f[2] = m.m[2][1];
            clampVec3ToUnitIfLongerThan(b.f);
            f = 90.0f - sinfApprox(vec3Dot(a.f, b.f)) * 57.29578f;
            vec3Cross(a.f, a.f, b.f);
            b.f[0] = m.m[0][2];
            b.f[1] = m.m[1][2];
            b.f[2] = m.m[2][2];
            clampVec3ToUnitIfLongerThan(b.f);
            if (vec3Dot(a.f, b.f) < 0.0f) {
                f = -f;
            }
            if (!(gGameSettings.unlockAndSettingsFlags[obj->unk0C] & 0x1000000) ||
                (!(D_main_bss_80130B88[obj->unk0C].button & D_8010BE18[obj->unk0C].asStruct.roll) &&
                 obj->unkA8 == 0.0f)) {
                f = f * obj->unkAC;
            }
            if ((gGameSettings.unlockAndSettingsFlags[obj->unk0C] & 0x1000000) &&
                (D_main_bss_80130B88[obj->unk0C].button & D_8010BE18[obj->unk0C].asStruct.roll) &&
                obj->unkA8 != 0.0f && !(gPlayers[obj->unk0C].inner.unk180.flags & 2)) {
                f = f * obj->unkA8;
            }
            if (fabsfAsm(f) > 0.01f) {
                axis.f[0] = obj->unk28.m[0][2];
                axis.f[1] = obj->unk28.m[1][2];
                axis.f[2] = obj->unk28.m[2][2];
                clampVec3ToUnitIfLongerThan(axis.f);
                quatFromAxisAngleSafe(q, axis.f, f);
                quatToRotationMatrix(q, m.m);
                m.m[3][0] = 0.0f;
                m.m[3][1] = 0.0f;
                m.m[3][2] = 0.0f;
                a.f[0] = obj->unk28.m[3][0];
                a.f[1] = obj->unk28.m[3][1];
                a.f[2] = obj->unk28.m[3][2];
                mat3x4Multiply(m.m, obj->unk28.m, obj->unk28.m);
                obj->unk28.m[3][0] = a.f[0];
                obj->unk28.m[3][1] = a.f[1];
                obj->unk28.m[3][2] = a.f[2];
            }
        } else {
            orientTowardMatrixInline(&obj->unk28, &m, obj->unk1C.f, 0.0f);
            buildRotationMatrixFromEulerAngles(obj->unk28.m, obj->unk1C.f[0], obj->unk1C.f[1], 0.0f);
        }
        if (obj->unk90 != NULL && obj->unk04 == 2) {
            obj->unk28.m[0][0] = m.m[0][0];
            obj->unk28.m[0][1] = m.m[0][1];
            obj->unk28.m[0][2] = m.m[0][2];
            obj->unk28.m[1][0] = m.m[1][0];
            obj->unk28.m[1][1] = m.m[1][1];
            obj->unk28.m[1][2] = m.m[1][2];
            obj->unk28.m[2][0] = m.m[2][0];
            obj->unk28.m[2][1] = m.m[2][1];
            obj->unk28.m[2][2] = m.m[2][2];
            computeAngleToTargetFromTransform(obj->unk28.m, obj->unk10.f, obj->unk1C.f);
        }
        break;
    case 1:
        if (obj->unk74 == NULL) {
            break;
        }
        m = *(struct PlayerMtx *)obj->unk74;
        a = obj->unk78.v;
        if (a.f[0] != 0.0f || a.f[1] != 0.0f || a.f[2] != 0.0f) {
            transformVec3ByMat34(m.m, a.f, b.f);
            m.m[3][0] = b.f[0];
            m.m[3][1] = b.f[1];
            m.m[3][2] = b.f[2];
        }
        computeAngleToTargetFromTransform(m.m, pos, ang);
        orientTowardMatrixInline(&obj->unk28, &m, obj->unk1C.f, ang[2]);
        buildRotationMatrixFromEulerAngles(obj->unk28.m, obj->unk1C.f[0], obj->unk1C.f[1], obj->unk1C.f[2]);
        break;
    case 4:
        if (obj->unkCC > 0.0f) {
            obj->unk28 = obj->unkBC->unk28;
        } else if (t >= 1.0f) {
            obj->unk00 &= ~1;
            if (obj->unkF4 != 0xFFFF) {
                destroyNpcSlotChain(obj->unkF4);
                obj->unkF4 = 0xFFFF;
            }
            node->unk04 = (struct UnkCinematicNodeState *)obj->unkC0;
            obj->unkBC->unk00 &= ~1;
            o = obj->unkBC;
            if (o->unkF4 != 0xFFFF) {
                destroyNpcSlotChain(o->unkF4);
                o->unkF4 = 0xFFFF;
            }
        } else if (obj->unkBC->unk02 == 2 && obj->unkC0->unk02 == obj->unkBC->unk02 &&
                   obj->unkBC->unk74 == obj->unkC0->unk74) {
            m = *(struct PlayerMtx *)obj->unkBC->unk74;
            a = obj->unkBC->unk78.v;
            if (a.f[0] != 0.0f || a.f[1] != 0.0f || a.f[2] != 0.0f) {
                transformVec3ByMat34(m.m, a.f, b.f);
                m.m[3][0] = b.f[0];
                m.m[3][1] = b.f[1];
                m.m[3][2] = b.f[2];
            }
            orientTowardMatrixInline(&obj->unk28, &m, obj->unk1C.f, obj->unk1C.f[2]);
            buildRotationMatrixFromEulerAngles(obj->unk28.m, obj->unk1C.f[0], obj->unk1C.f[1], obj->unk1C.f[2]);
        } else {
            computeAngleToTargetFromTransform(obj->unkBC->unk28.m, a.f, angA);
            computeAngleToTargetFromTransform(obj->unkC0->unk28.m, a.f, angB);
            stepAngleTowardTarget(angA, angB, t, obj->unk1C.f);
            buildRotationMatrixFromEulerAngles(obj->unk28.m, obj->unk1C.f[0], obj->unk1C.f[1], obj->unk1C.f[2]);
        }
        break;
    default:
        buildOrientationFromPosAndAngles(obj->unk28.m, obj->unk10.f, obj->unk1C.f);
        break;
    }
    computeAngleToTargetFromTransform(obj->unk28.m, obj->unk10.f, obj->unk1C.f);
    if ((obj->unk00 & 2) || ((gGameSettings.unlockAndSettingsFlags[obj->unk0C] & 0x20) && obj->unk04 != 3)) {
        obj->unk1C.f[2] = 0.0f;
        buildRotationMatrixFromEulerAngles(obj->unk28.m, obj->unk1C.f[0], obj->unk1C.f[1], obj->unk1C.f[2]);
    }
}

void releaseEffectObjectNpcSlots(s32 idx, s32 view, u8 copy) {
    struct UnkEffectObject *cur;
    struct UnkEffectObject *nw;
    struct UnkEffectObject *t;
    f32 dt;

    cur = (struct UnkEffectObject *)D_main_bss_80138D18[idx].unk04;
    nw = &D_main_bss_80138268[idx][view];
    if (cur != nw) {
        cur->unk00 &= ~1;
        if (cur->unk02 == 4) {
            t = cur->unkBC;
            if (t->unkF4 != 0xFFFF) {
                destroyNpcSlotChain(t->unkF4);
                t->unkF4 = 0xFFFF;
            }
            cur->unkBC->unk00 &= ~1;
            t = cur->unkC0;
            if (t->unkF4 != 0xFFFF) {
                destroyNpcSlotChain(t->unkF4);
                t->unkF4 = 0xFFFF;
            }
            cur->unkC0->unk00 &= ~1;
        }
        if (cur->unkF4 != 0xFFFF) {
            destroyNpcSlotChain(cur->unkF4);
            cur->unkF4 = 0xFFFF;
        }
        D_main_bss_80138D18[idx].unk04 = (struct UnkCinematicNodeState *)nw;
        nw->unk00 |= 1;
        if (copy) {
            nw->unk28 = cur->unk28;
            nw->unk10.f[0] = nw->unk28.m[3][0];
            nw->unk10.f[1] = nw->unk28.m[3][1];
            nw->unk10.f[2] = nw->unk28.m[3][2];
        }
        nw->unk98 = nw->unkA0;
        nw->unk9C = nw->unkA0;
        dt = 0.033333335f;
        updatePlayerVehicleByControlMode(nw, dt);
        updateEffectObjectOrientationQuat(&D_main_bss_80138D18[nw->unk0C], nw, dt);
        updateAudioListenerPosFromPlayer();
    }
}

void releaseEffectObjectNpcSlotsVariant(s32 idx, s32 view, u8 copy) {
    struct UnkEffectObject *cur;
    struct UnkEffectObject *nw;
    struct UnkEffectObject *t;
    f32 dt;

    cur = (struct UnkEffectObject *)D_main_bss_80138D18[idx].unk04;
    nw = &D_main_bss_80138930[idx][view];
    if (cur != nw) {
        cur->unk00 &= ~1;
        if (cur->unk02 == 4) {
            t = cur->unkBC;
            if (t->unkF4 != 0xFFFF) {
                destroyNpcSlotChain(t->unkF4);
                t->unkF4 = 0xFFFF;
            }
            cur->unkBC->unk00 &= ~1;
            t = cur->unkC0;
            if (t->unkF4 != 0xFFFF) {
                destroyNpcSlotChain(t->unkF4);
                t->unkF4 = 0xFFFF;
            }
            cur->unkC0->unk00 &= ~1;
        }
        if (cur->unkF4 != 0xFFFF) {
            destroyNpcSlotChain(cur->unkF4);
            cur->unkF4 = 0xFFFF;
        }
        D_main_bss_80138D18[idx].unk04 = (struct UnkCinematicNodeState *)nw;
        nw->unk00 |= 1;
        if (!(nw->unk00 & 0x20) && copy) {
            nw->unk28 = cur->unk28;
            nw->unk10.f[0] = nw->unk28.m[3][0];
            nw->unk10.f[1] = nw->unk28.m[3][1];
            nw->unk10.f[2] = nw->unk28.m[3][2];
            nw->unk98 = nw->unkA0;
            nw->unk9C = nw->unkA0;
        }
        dt = 0.033333335f;
        updatePlayerVehicleByControlMode(nw, dt);
        updateEffectObjectOrientationQuat(&D_main_bss_80138D18[nw->unk0C], nw, dt);
        updateAudioListenerPosFromPlayer();
    }
}

// Per-craft view limits (see buildEffectObjectWorldTransform): a = yaw limit, b = minimum pitch, c = maximum pitch.
extern struct {
    f32 a;
    f32 b;
    f32 c;
} D_mission_overlay_8010A144[];
u8 getHudSecondaryWeponCount(void);
u8 isHudSecondaryWeaponActive(void);
f32 getConfigFloatValue(void);


void buildEffectObjectWorldTransform(struct UnkEffectObject *obj, f32 dt) {
    struct PlayerMtx m;
    f32 pos[3];
    s32 type;
    f32 z;

    if (obj->unk04 == 3) {
        obj->unkD4 = D_mission_overlay_8010A144[gPlayers[obj->unk0C].inner.unk0B4].a;
        obj->unkE4 = D_mission_overlay_8010A144[gPlayers[obj->unk0C].inner.unk0B4].b;
        obj->unkE8 = D_mission_overlay_8010A144[gPlayers[obj->unk0C].inner.unk0B4].c;
    } else {
        obj->unkD4 = 80.0f;
        obj->unkE4 = -45.0f;
        obj->unkE8 = 45.0f;
    }
    if (obj->unk00 & 0x10) {
        return;
    }
    if (D_main_bss_80138838 != 0) {
        return;
    }
    if (!(gPlayers[obj->unk0C].inner.unk180.flags & 1)) {
        return;
    }
    // An s32 copy of the u16 type: the target compares it signed (slti); a direct u16 compare gives sltiu.
    if (D_8010CA20 == 0 && (type = obj->unk04) < 4 && type != 0) {
        if (D_main_bss_80130B88[obj->unk0C].button & D_8010BE18[obj->unk0C].asStruct.look_around) {
            if (D_8010BDD8[obj->unk0C].x != 0.0f || D_8010BDD8[obj->unk0C].y != 0.0f) {
                if (D_8010BDD8[obj->unk0C].x != 0.0f) {
                    obj->unkD0 += -D_8010BDD8[obj->unk0C].x * 90.0f * dt;
                }
                if (D_8010BDD8[obj->unk0C].y != 0.0f) {
                    obj->unkE0 += D_8010BDD8[obj->unk0C].y * 90.0f * dt;
                }
            }
            if ((D_main_bss_80130B88[obj->unk0C].button & D_8010BE18[obj->unk0C].asStruct.look_around) &&
                (D_8010BDD8[obj->unk0C].x != 0.0f || D_8010BDD8[obj->unk0C].y != 0.0f)) {
                if (((struct UnkEffectObject *)D_main_bss_80138D18[obj->unk0C].unk04)->unk04 == 3) {
                    if (obj->unkE0 < obj->unkE4) {
                        obj->unkE0 = obj->unkE4;
                    }
                } else if (fabsfAsm(obj->unkE0) > fabsfAsm(obj->unkE4)) {
                    if (obj->unkE0 < 0.0f) {
                        obj->unkE0 = obj->unkE4;
                    } else {
                        obj->unkE0 = -obj->unkE4;
                    }
                }
                if (fabsfAsm(obj->unkD0) > obj->unkD4) {
                    if (obj->unkD0 > 0.0f) {
                        obj->unkD0 = obj->unkD4;
                    } else {
                        obj->unkD0 = -obj->unkD4;
                    }
                }
            }
        }
        if (obj->unkE0 > obj->unkE8) {
            obj->unkE0 = obj->unkE8;
        }
        if ((gGameSettings.unlockAndSettingsFlags[obj->unk0C] & 0x100) ||
            ((struct UnkEffectObject *)D_main_bss_80138D18[obj->unk0C].unk04)->unk04 != 3) {
            if (!(D_main_bss_80130B88[obj->unk0C].button & D_8010BE18[obj->unk0C].asStruct.look_around) ||
                D_8010BDD8[obj->unk0C].x == 0.0f) {
                if (obj->unkD0 > 0.0f) {
                    obj->unkD0 = obj->unkD0 - dt * 90.0f;
                    if (obj->unkD0 < 0.0f) {
                        obj->unkD0 = 0.0f;
                    }
                } else {
                    obj->unkD0 = obj->unkD0 + dt * 90.0f;
                    if (obj->unkD0 > 0.0f) {
                        obj->unkD0 = 0.0f;
                    }
                }
            }
            if (!(D_main_bss_80130B88[obj->unk0C].button & D_8010BE18[obj->unk0C].asStruct.look_around) ||
                D_8010BDD8[obj->unk0C].y == 0.0f) {
                if (obj->unkE0 > 0.0f) {
                    obj->unkE0 = obj->unkE0 - dt * 90.0f;
                    if (obj->unkE0 < 0.0f) {
                        obj->unkE0 = 0.0f;
                    }
                } else {
                    obj->unkE0 = obj->unkE0 + dt * 90.0f;
                    if (obj->unkE0 > 0.0f) {
                        obj->unkE0 = 0.0f;
                    }
                }
            }
        }
        if (gPlayers[obj->unk0C].inner.unk0B4 == 1 && getHudSecondaryWeponCount() &&
            ((struct UnkEffectObject *)D_main_bss_80138D18[obj->unk0C].unk04)->unk04 == 3 &&
            (getConfigFloatValue() > 0.0f || isHudSecondaryWeaponActive())) {
            obj->unkE0 = 45.0f;
        }
    }
    pos[0] = obj->unk28.m[3][0];
    pos[1] = obj->unk28.m[3][1];
    pos[2] = obj->unk28.m[3][2];
    obj->unk28.m[3][0] = 0.0f;
    obj->unk28.m[3][1] = 0.0f;
    obj->unk28.m[3][2] = 0.0f;
    if (((struct UnkEffectObject *)D_main_bss_80138D18[obj->unk0C].unk04)->unk04 == 3) {
        buildTransformMatrixFromEulerAngles(m.m, obj->unkD0, obj->unkE0, obj->unk28.m[3][2]);
        mat3x4Multiply(((struct PlayerMtx *)obj->unk70)->m, m.m, obj->unk28.m);
    } else if (D_main_bss_80137CF4 == 0) {
        // The target reads the just-cleared m[3][2] back (once, into an FPR) for both angles.
        z = obj->unk28.m[3][2];
        buildTransformMatrixFromEulerAngles(m.m, obj->unkD0, z, z);
        mat3x4Multiply(obj->unk28.m, m.m, obj->unk28.m);
    }
    obj->unk28.m[3][0] = pos[0];
    obj->unk28.m[3][1] = pos[1];
    obj->unk28.m[3][2] = pos[2];
}

void destroyEffectObjectTypeNpcSlots(f32 dt) {
    struct UnkSceneNode *node;
    struct UnkEffectObject *obj;
    struct UnkEffectObject *cur;
    s32 i;
    s32 j;
    f32 t;
    struct UnkCinematicNodeState *st;
    u16 old;


    for (i = 0; i < 1; i++) {
        node = &D_main_bss_80138D18[i];
        if (D_main_bss_80138D18[i].pad000[0] != 0) {
            if (D_8010CA20 == 5) {
                cur = (struct UnkEffectObject *)node->unk04;
                if (cur->unkF4 != 0xFFFF && getNextSlotNpcTypeId(cur->unkF4) == 0xFFFF) {
                    cur->unk02 = 0;
                    cur->unk04 = 0;
                    if (cur->unkF4 != 0xFFFF) {
                        destroyNpcSlotChain(cur->unkF4);
                        cur->unkF4 = 0xFFFF;
                    }
                }
                updatePlayerVehicleByControlMode((struct UnkEffectObject *)node->unk04, dt);
                updateEffectObjectOrientationQuat(node, (struct UnkEffectObject *)node->unk04, dt);
            } else {
                for (j = 0; j < 6; j++) {
                    obj = &D_main_bss_80138268[i][j];
                    if (obj->unk00 & 1) {
                        if (obj->unkCC > 0.0f) {
                            t = obj->unkCC - dt;
                            obj->unkCC = t;
                            if (t < 0.0f) {
                                obj->unkC4 = -t;
                                obj->unkCC = 0.0f;
                            }
                        } else {
                            obj->unkC4 += dt;
                        }
                        if (obj->unkF4 != 0xFFFF && getNextSlotNpcTypeId(obj->unkF4) == 0xFFFF) {
                            obj->unk02 = 0;
                            obj->unk04 = 0;
                            if (obj->unkF4 != 0xFFFF) {
                                destroyNpcSlotChain(obj->unkF4);
                                obj->unkF4 = 0xFFFF;
                            }
                        }
                        updatePlayerVehicleByControlMode(obj, dt);
                        updateEffectObjectOrientationQuat(node, obj, dt);
                    }
                }
                for (j = 0; j < 4; j++) {
                    obj = &D_main_bss_80138930[i][j];
                    if (obj->unk00 & 1) {
                        if (obj->unkCC > 0.0f) {
                            t = obj->unkCC - dt;
                            obj->unkCC = t;
                            if (t < 0.0f) {
                                obj->unkC4 = -t;
                                obj->unkCC = 0.0f;
                            }
                        } else {
                            obj->unkC4 += dt;
                        }
                        if (obj->unkF4 != 0xFFFF) {
                            s32 id = getNextSlotNpcTypeId(obj->unkF4) & 0xFFFF;

                            if (id == 0xFFFF) {
                                obj->unk02 = 0;
                                obj->unk04 = 0;
                                if (obj->unkF4 != 0xFFFF) {
                                    destroyNpcSlotChain(obj->unkF4);
                                    obj->unkF4 = 0xFFFF;
                                }
                            }
                        }
                        updatePlayerVehicleByControlMode(obj, dt);
                        updateEffectObjectOrientationQuat(node, obj, dt);
                    }
                }
            }
        }
        buildEffectObjectWorldTransform((struct UnkEffectObject *)D_main_bss_80138D18[i].unk04, dt);
        st = node->unk04;
        if (st->unk0 & 0x40) {
            updateEffectObjectMotionOnTerrain((struct UnkEffectObject *)st, dt);
        }
    }
}

// Moves pos by f along (target - vel). The parameter order sets the order of the pointer setup in the target.
static inline void approachVec3Inline(f32 *target, f32 f, f32 *vel, f32 *pos) {
    f32 d[3];

    d[0] = target[0] - vel[0];
    d[1] = target[1] - vel[1];
    d[2] = target[2] - vel[2];
    addScaledVec3ToVec3(pos, vel, f, d);
}

void computeBootConfigScaledVec4(s32 idx, f32 a, f32 b, void *mtx, f32 scale, f32 dt) {
    f32 t1[4];
    f32 t2[4];
    struct UnkEffectObject *obj;
    s32 i;
    s32 j;

    if (D_main_bss_80138925 != 0 || D_main_bss_80138926 != 0) {
        return;
    }
    if (D_main_bss_80137CF4 != 0) {
        return;
    }
    for (i = 0; i < 6; i++) {
        obj = &D_main_bss_80138268[idx][i];
        if (!(obj->unk00 & 1)) {
            continue;
        }
        if (obj->unk02 != 3) {
            continue;
        }
        if (obj->unk74 != mtx) {
            continue;
        }
        switch (obj->unk04) {
        case 2:
            obj->unk94 = b / 5.0f;
            break;
        case 3:
            obj->unk94 = b;
            break;
        default:
            obj->unk94 = a;
            obj->unk9C = scale * obj->unkA0;
            break;
        }
        if (gGameSettings.unlockAndSettingsFlags[idx] & 0x1000000 &&
            (D_main_bss_80130B88[idx].button & D_8010BE18[idx].asStruct.roll) &&
            !(gPlayers[idx].inner.unk180.flags & 2) && !(D_main_bss_80138D18[idx].unk04->unk0 & 0x10)) {
            obj->unkA8 = obj->unkA8 + dt;
            if (obj->unkA8 > 1.0f) {
                obj->unkA8 = 1.0f;
            }
        } else {
            obj->unkA8 = obj->unkA8 - dt;
            if (obj->unkA8 < 0.0f) {
                obj->unkA8 = 0.0f;
            }
        }
        j = obj->unk0C;
        if (gPlayers[j].inner.unk0B4 == 8 && obj->unk08 < 2 &&
            (D_main_bss_80130B88[j].button & D_8010BE18[j].asStruct.roll)) {
            obj->unk94 = b * 0.5f;
            // needed to match: obj->unk0C read again here (j gives one shared address, the target recomputes it),
            // and two ifs (one || test swaps the f24/f26 registers of a and scale).
            if (D_main_bss_80130B88[obj->unk0C].button & D_8010BE18[obj->unk0C].asStruct.brakes2) {
                obj->unk94 = b;
            } else if (D_main_bss_80130B88[obj->unk0C].button & D_8010BE18[obj->unk0C].asStruct.brakes3) {
                obj->unk94 = b;
            }
        }
        t1[0] = 0.0f;
        t1[1] = 0.0f;
        t1[2] = obj->unk64.f[2];
        // needed to match: the do/while(0) is a sched1/sched2 block boundary that keeps the t1[0] reload below
        // these two stores, as in the target (a permuter find; no plain-statement order gives that schedule).
        do {
            t2[0] = 0.0f;
            t2[1] = 0.0f;
        } while (0);
        t2[2] = obj->unk84.f[2];
        approachVec3Inline(t1, obj->unkA8, obj->unk64.f, obj->unk58.v.f);
        approachVec3Inline(t2, obj->unkA8, obj->unk84.f, obj->unk78.v.f);
    }
}

void initPlayerVehicleStateTables(void) {
    struct UnkSceneNode *node;
    s32 *src;
    s32 i;
    struct UnkSceneCam *cam;
    s32 mode;

    D_main_bss_80138260 = 1;

    for (i = 0; i < 1; i++) {
        resetEffectObjectVecQuads(i);
        node = &D_main_bss_80138D18[i];
        src = D_main_8009DEE0[i];
        cam = (struct UnkSceneCam *)&node->unk08;
        node->pad000[0] = 0;
        node->unk04 = (struct UnkCinematicNodeState *)D_main_bss_80138268[i];
        cam->unk00 = 0;
        cam->unk04 = 0;
        cam->unk0C = 0;
        cam->unk08 = 0;
        cam->unk10 = src[0];
        cam->unk14 = src[1];
        cam->unk18 = src[2];
        cam->unk1C = src[3];
        cam->unk20 = 65.0f;
        cam->unk24 = 0.1171875f;
        cam->unk28 = 93.75f;
        clearVec4QuadStruct(node->unk34.m);
    }
    D_main_bss_80138894 = D_main_bss_80138D18;
    mode = D_main_bss_80138260;
    if (mode == 1) {
        cam = (struct UnkSceneCam *)&D_main_bss_80138D18[0].unk08;
        D_main_bss_80138D18[0].pad000[0] = mode;
        cam->unk10 = getBootConfigField12();
        cam->unk14 = getBootConfigField14();
        cam->unk1C = (u32)cam->unk14 >> 1;
        cam->unk18 = cam->unk10 / 2;
    } else {
        for (i = 0; i < 1; i++) {
            D_main_bss_80138D18[i].pad000[0] = 1;
        }
    }
}

extern s32 D_8010CA1C;
extern s32 D_8010BEA8[][16];
// Slot 1 of D_main_bss_80138268 under its own symbol.
extern struct UnkEffectObject D_main_bss_80138360[][6];
s32 countTrailingZeros16(u16);
// &gPlayers[i].inner.unk250 as an integer address (matching trick for updateMultiNodeAudioListeners): loop.c then
// makes it a giv from a hoisted gPlayers+4+592, as in the target.
#define MTX(i) ((struct PlayerMtx *)((u8 *)&gPlayers[0].inner.unk250 + (i) * sizeof(struct player_struct)))

void updateMultiNodeAudioListeners(void) {
    struct UnkEffectObject *cur;
    struct UnkEffectObject *obj;
    u16 buttons;
    s32 i;
    struct inner_player_struct *pl;
    struct player_struct *p;
    struct PlayerMtx *mtx;

    for (i = 0; i < 1; i++) {
        pl = &gPlayers[i].inner;
        cur = (struct UnkEffectObject *)D_main_bss_80138D18[i].unk04;
        if (cur->unk00 & 0x10) {
            if (cur->unk08 != 3) {
                continue;
            }
            if (cur->unk00 & 0x20) {
                continue;
            }
        }
        p = &gPlayers[i];
        // set after p: the gPlayers+4+592 add is then the last use of gPlayers+4, so loop.c does not force the
        // gPlayers+4-4 of p out of the loop (p is rebuilt from the spilled i*672 as in the target)
        mtx = MTX(i);
        if (p->unk000 == 0) {
            continue;
        }
        if (p->inner.unk180.flags & 2) {
            continue;
        }
        if (D_main_bss_80137CF4 != 0) {
            continue;
        }
        if (D_main_bss_80138838 != 0) {
            continue;
        }
        if (!(p->inner.unk180.flags & 1)) {
            continue;
        }
        buttons = D_main_bss_80130B88[i].button;
        if (buttons & D_8010BE18[i].asStruct.drop_camera) {
            obj = &D_main_bss_80138268[i][5];
            obj->unk00 &= ~0x400;
            obj->unk10.f[0] = p->inner.unk250.m[3][0];
            obj->unk10.f[1] = p->inner.unk250.m[3][1];
            obj->unk10.f[2] = p->inner.unk250.m[3][2];
            obj->unk28 = *mtx;
            if (cur != obj) {
                releaseEffectObjectNpcSlots(i, obj->unk08, 0);
                D_8010CA1C |= 0x100;
            }
            updateAudioListenerPosFromPlayer();
            D_8010BEA8[i][countTrailingZeros16(D_8010BE18[i].asStruct.drop_camera)] = 0;
        } else if (buttons & D_8010BE18[i].asStruct.switch_view) {
            if (cur->unk04 == 0) {
                D_8010CA1C &= ~0x100;
            }
            if (cur->unk00 & 0x10) {
                if (cur->unk08 != 3) {
                    continue;
                }
                obj = &D_main_bss_80138268[i][pl->unk1C8];
                releaseEffectObjectNpcSlots(i, obj->unk08, 1);
                continue;
            }
            if (gCurrentLevel == LEVEL_ATST) {
                if (cur->unk08 >= 4) {
                    obj = &D_main_bss_80138268[i][2];
                    startSceneNodeTransitionInline(i, cur, obj, mtx, 0.75f, 0.0f);
                    pl->unk1C8 = obj->unk08;
                    return;
                }
            } else if (cur->unk08 >= 4) {
                obj = &D_main_bss_80138268[i][0];
                obj->unk10.f[0] = p->inner.unk250.m[3][0];
                obj->unk10.f[1] = p->inner.unk250.m[3][1];
                obj->unk10.f[2] = p->inner.unk250.m[3][2];
                obj->unk28 = *mtx;
                releaseEffectObjectNpcSlots(i, obj->unk08, 0);
                // shared store (jump2 merges the two copies anyway): one fewer pl reference puts pl below i in
                // global-alloc priority, so i/pl get s6/s7 as in the target
                goto setView;
            }
            obj = &D_main_bss_80138268[i][(cur->unk08 + 1) % 5];
            // MTX(i) again, not mtx: CSE cannot reuse mtx after this join, so the address is a fresh i*672 giv
            // here, which makes loop.c reduce the i*672 giv before the i*3 one (their spill slots as in the target)
            startSceneNodeTransitionInline(i, cur, obj, MTX(i), 0.75f, 0.0f);
        setView:
            pl->unk1C8 = obj->unk08;
        } else if (buttons & D_8010BE18[i].asStruct.cockpit_view) {
            obj = &D_main_bss_80138268[i][0];
            obj->unk10.f[0] = p->inner.unk250.m[3][0];
            obj->unk10.f[1] = p->inner.unk250.m[3][1];
            obj->unk10.f[2] = p->inner.unk250.m[3][2];
            obj->unk28 = *mtx;
            releaseEffectObjectNpcSlots(i, 0, 0);
            pl->unk1C8 = 0;
            D_8010CA1C &= ~0x100;
        } else if (buttons & D_8010BE18[i].asStruct.close_view) {
            obj = &D_main_bss_80138360[i][0];
            startSceneNodeTransitionInline(i, cur, obj, mtx, 0.75f, 0.0f);
            pl->unk1C8 = 1;
            D_8010CA1C &= ~0x100;
        } else if (buttons & D_8010BE18[i].asStruct.standard_view) {
            obj = &D_main_bss_80138268[i][2];
            // TODO(revisit): integer address arithmetic with a negated offset (same address as mtx). Needed to
            // match: CSE does not recognise it as mtx, so this is the last occurrence of the &unk250 giv and
            // loop.c reduces it right after the D_main_bss_80138930 one (s3 between s1 and s4 as in the target).
            // Spelled MTX(i) or mtx it is CSE'd into mtx (score 303); (i << 5) * 21 also matches.
            startSceneNodeTransitionInline(i, cur, obj,
                                           (struct PlayerMtx *)((u8 *)&gPlayers[0].inner.unk250 -
                                                                -i * sizeof(struct player_struct)),
                                           0.75f, 0.0f);
            pl->unk1C8 = 2;
            D_8010CA1C &= ~0x100;
        }
    }
}

void resetEffectObjectVecQuads(s32 arg0) {
    struct UnkEffectObject *obj;
    s32 i;

    D_main_bss_80138D18[arg0].unk04 = (struct UnkCinematicNodeState *)&D_main_bss_80138268[arg0][2];
    for (i = 0; i < 6; i++) {
        obj = &D_main_bss_80138268[arg0][i];
        obj->unk08 = i;
        obj->unk0C = arg0;
        obj->unk02 = 0;
        obj->unk04 = 0;
        obj->unk00 = 0;
        clearVec4QuadStruct(obj->unk28.m);
        obj->unkC8 = 1.0f;
        obj->unk58.v.f[0] = 0.0f;
        obj->unk58.v.f[1] = 0.0f;
        obj->unk58.v.f[2] = 0.0f;
        obj->unk64.f[0] = 0.0f;
        obj->unk64.f[1] = 0.0f;
        obj->unk64.f[2] = 0.0f;
        obj->unk78.v.f[0] = 0.0f;
        obj->unk78.v.f[1] = 0.0f;
        obj->unk78.v.f[2] = 0.0f;
        obj->unk84.f[0] = 0.0f;
        obj->unk84.f[1] = 0.0f;
        obj->unk84.f[2] = 0.0f;
        obj->unk10.f[0] = 0.0f;
        obj->unk10.f[1] = 0.0f;
        obj->unk10.f[2] = 0.0f;
        obj->unk1C.f[0] = 0.0f;
        obj->unk1C.f[1] = 0.0f;
        obj->unk1C.f[2] = 0.0f;
        obj->unk70 = D_main_8009EC14;
        obj->unk74 = D_main_8009EC14;
        obj->unk90 = 0;
        obj->unk94 = 0.0f;
        obj->unk98 = 0.0f;
        obj->unk9C = 0.0f;
        obj->unkA0 = 0.0f;
        obj->unkBC = D_main_bss_80138268[0];
        obj->unkC0 = D_main_bss_80138268[0];
        obj->unkC4 = 0.0f;
        obj->unkCC = 0.0f;
        obj->unkD0 = 0.0f;
        obj->unkD8 = 0.0f;
        obj->unkE0 = 0.0f;
        obj->unkDC = 0.0f;
        obj->unkD4 = 80.0f;
        obj->unkE4 = -45.0f;
        obj->unkE8 = 45.0f;
        obj->unkA4 = 0.033333335f;
        obj->unkA8 = 0.0f;
        obj->unkAC = 0.075f;
        obj->unkB0 = 10.0f;
        obj->unkEC = 0.0f;
        obj->unkF4 = 0xFFFF;
        obj->unkF0.f = 0.0f;
        obj->unkB4 = 0.0f;
        obj->unkB8 = 0.3515625f;
    }
    for (i = 0; i < 4; i++) {
        obj = &D_main_bss_80138930[arg0][i];
        obj->unk08 = i;
        obj->unk0C = arg0;
        obj->unk02 = 0;
        obj->unk04 = 0;
        obj->unk00 = 0;
        clearVec4QuadStruct(obj->unk28.m);
        obj->unkC8 = 1.0f;
        obj->unk58.v.f[0] = 0.0f;
        obj->unk58.v.f[1] = 0.0f;
        obj->unk58.v.f[2] = 0.0f;
        obj->unk64.f[0] = 0.0f;
        obj->unk64.f[1] = 0.0f;
        obj->unk64.f[2] = 0.0f;
        obj->unk78.v.f[0] = 0.0f;
        obj->unk78.v.f[1] = 0.0f;
        obj->unk78.v.f[2] = 0.0f;
        obj->unk84.f[0] = 0.0f;
        obj->unk84.f[1] = 0.0f;
        obj->unk84.f[2] = 0.0f;
        obj->unk10.f[0] = 0.0f;
        obj->unk10.f[1] = 0.0f;
        obj->unk10.f[2] = 0.0f;
        obj->unk1C.f[0] = 0.0f;
        obj->unk1C.f[1] = 0.0f;
        obj->unk1C.f[2] = 0.0f;
        obj->unk70 = D_main_8009EC14;
        obj->unk74 = D_main_8009EC14;
        obj->unk90 = 0;
        obj->unk94 = 0.0f;
        obj->unk98 = 0.0f;
        obj->unk9C = 0.0f;
        obj->unkA0 = 0.0f;
        obj->unkBC = D_main_bss_80138268[0];
        obj->unkC0 = D_main_bss_80138268[0];
        obj->unkC4 = 0.0f;
        obj->unkCC = 0.0f;
        obj->unkD0 = 0.0f;
        obj->unkD8 = 0.0f;
        obj->unkE0 = 0.0f;
        obj->unkDC = 0.0f;
        obj->unkD4 = 80.0f;
        obj->unkE4 = -45.0f;
        obj->unkE8 = 45.0f;
        obj->unkA4 = 0.033333335f;
        obj->unkA8 = 0.0f;
        obj->unkAC = 0.075f;
        obj->unkB0 = 10.0f;
        obj->unkEC = 0.0f;
        obj->unkF4 = 0xFFFF;
        obj->unk00 = 0x10;
        obj->unkF0.f = 0.0f;
        obj->unkB4 = 0.0f;
        obj->unkB8 = 0.3515625f;
    }
    updateAudioListenerPosFromPlayer();
    D_main_8009EBBC = 0;
    D_main_8009EBC4 = 0xFFFF;
    clearVec4QuadStruct((void *)&D_main_bss_80137A80);
}

void activateSceneNodeAndAudioListener(s32 arg0) {
    struct UnkSceneNode *node;
    struct UnkEffectObject *a;
    struct UnkSceneNode *nodes;

    a = &D_main_bss_80138268[arg0][5];
    nodes = D_main_bss_80138D18;
    a->unk00 |= 0x400;
    node = &nodes[arg0];
    node->unk04 = (struct UnkCinematicNodeState *)a;
    updateEffectObjectOrientationQuat(node, a, 0.0f);
    // needed to match: the same variable holds both objects (a second pointer variable ends up in s2)
    a = &D_main_bss_80138268[arg0][gPlayers[arg0].inner.unk1C8];
    startSceneNodeTransitionInline(arg0, (struct UnkEffectObject *)node->unk04,
                                   a,
                                   &gPlayers[arg0].inner.unk250, 1.0f, 1.0f);
}

// One entry of a D_main_8009EB98 table: the starting state of one effect object.
struct UnkEffectPieceDef {
    u16 unk00;
    u16 unk02;
    u16 unk04;
    u16 pad06;
    f32 unk08;
    f32 pos[3];
    f32 ang[3];
    f32 vel[3];
    f32 acc[3];
}; // size 0x3C


// D_main_bss_8013800C[i] is gPlayers[i].inner.unk250 (0x254 bytes into gPlayers[i]). The draft below takes the
// matrix, the player and unk250[12] all from gPlayers: CSE then derives the player from the matrix address and
// unk250[12] from the player, as the target does. Its only difference is the name of the first %hi/%lo pair
// (gPlayers+0x254 here, D_main_bss_8013800C in the target), which needs a reloc_addrs.txt entry.

void updateEffectObjectTransformPieces(struct UnkEffectPieceDef *def, s32 idx, void *unused, f32 scale, s32 unused2) {
    s32 row;
    f32 v[4];
    f32 w[4];
    struct UnkEffectObject *obj;
    struct PlayerMtx *mtx;
    struct player_struct *pl;
    s32 i;

    resetEffectObjectVecQuads(idx);
    for (i = 0, row = idx * 3; i < 6; def++, i++) {
        // matching trick: the matrix and unk280 addresses in bytes (gPlayers + idx * size + 0x254 / 0x284), so gcc
        // takes gPlayers+0x254 as the first base and derives the player and unk280 from it, as the target does
        mtx = (struct PlayerMtx *)((u8 *)&gPlayers[idx] + 0x254);
        pl = &gPlayers[idx];
        obj = &((struct UnkEffectObject (*)[2])D_main_bss_80138268)[row][i];
        obj->unk04 = def->unk00;
        obj->unk02 = def->unk02;
        obj->unk00 = def->unk04;
        obj->unk9C = def->unk08;
        obj->unkA0 = def->unk08;
        obj->unk98 = def->unk08;
        scaleVec3ByScalar(obj->unk10.f, scale, def->pos);
        obj->unk28.m[3][0] = obj->unk10.f[0];
        obj->unk28.m[3][1] = obj->unk10.f[1];
        obj->unk28.m[3][2] = obj->unk10.f[2];
        scaleVec3ByScalar(obj->unk1C.f, scale, def->ang);
        scaleVec3ByScalar(obj->unk58.v.f, scale, def->vel);
        scaleVec3ByScalar(obj->unk64.f, scale, def->vel);
        scaleVec3ByScalar(obj->unk78.v.f, scale, def->acc);
        scaleVec3ByScalar(obj->unk84.f, scale, def->acc);
        switch (obj->unk02) {
            case 1:
                obj->unk70 = mtx;
                if (obj->unk04 != 3) {
                    obj->unk74 = mtx;
                } else {
                    obj->unk74 = NULL;
                    obj->unkD4 = D_mission_overlay_8010A144[pl->inner.unk0B4].a;
                    obj->unkE4 = D_mission_overlay_8010A144[pl->inner.unk0B4].b;
                    obj->unkE8 = 5.0f;
                }
                obj->unk90 = (struct UnkEffVec3 *)((u8 *)&gPlayers[idx] + 0x284);
                obj->unk28 = *(struct PlayerMtx *)obj->unk70;
                *(struct UnkEffVec3 *)v = obj->unk58.v;
                transformVec3ByMat34(obj->unk28.m, v, w);
                obj->unk28.m[3][0] = w[0];
                obj->unk28.m[3][1] = w[1];
                obj->unk28.m[3][2] = w[2];
                obj->unk10 = *(struct UnkEffVec3 *)w;
                break;
            case 2:
            case 3:
                if (obj->unk04 == 2) {
                    obj->unk90 = (struct UnkEffVec3 *)((u8 *)&gPlayers[idx] + 0x284);
                }
                obj->unk70 = mtx;
                obj->unk74 = mtx;
                obj->unk98 = obj->unk9C;
                obj->unk28 = *mtx;
                scaleVec3ByScalar(v, 0.25f, def->pos);
                transformVec3ByMat34(obj->unk28.m, v, w);
                obj->unk28.m[3][0] = w[0];
                obj->unk28.m[3][1] = w[1];
                obj->unk28.m[3][2] = w[2];
                obj->unk10 = *(struct UnkEffVec3 *)w;
                break;
            default:
                obj->unk74 = D_main_8009EC14;
                break;
        }
        switch (pl->inner.unk0B4) {
            case 4:
                obj->unkAC = 0.065f;
                break;
            case 3:
                obj->unkAC = 0.05f;
                break;
            default:
                obj->unkAC = 0.075f;
                break;
        }
        applyPlayerVehicleStateUpdate(obj);
    }
    activateSceneNodeAndAudioListener(idx);
    updateAudioListenerPosFromPlayer();
    D_main_8009EBBC = 0;
    D_main_8009EBC4 = 0xFFFF;
    clearVec4QuadStruct((void *)&D_main_bss_80137A80);
}

void spawnRandomizedEffectBurst(struct inner_player_struct *arg0) {
    struct UnkEffectObject *obj = &D_main_bss_80138A28[arg0->unk0B8].obj;
    struct PlayerMtx *mtx = &D_main_bss_8013800C[arg0->unk0B8].mtx;
    f32 v[3];
    f32 f;
    f32 g;
    f32 x;
    struct UnkEffectObject *src;

    obj->unk02 = 0;
    obj->unk04 = 0;
    obj->unk00 = 0;
    clearVec4QuadStruct(obj->unk28.m);
    obj->unk70 = D_main_8009EC14;
    obj->unk74 = D_main_8009EC14;
    obj->unk58.v.f[0] = 0.0f;
    obj->unk58.v.f[1] = 0.0f;
    obj->unk58.v.f[2] = 0.0f;
    obj->unk64.f[0] = 0.0f;
    obj->unk64.f[1] = 0.0f;
    obj->unk64.f[2] = 0.0f;
    obj->unk78.v.f[0] = 0.0f;
    obj->unk78.v.f[1] = 0.0f;
    obj->unk78.v.f[2] = 0.0f;
    obj->unk84.f[0] = 0.0f;
    obj->unk84.f[1] = 0.0f;
    obj->unk84.f[2] = 0.0f;
    obj->unk10.f[0] = 0.0f;
    obj->unk10.f[1] = 0.0f;
    obj->unk10.f[2] = 0.0f;
    obj->unk1C.f[0] = 0.0f;
    obj->unk1C.f[1] = 0.0f;
    obj->unk1C.f[2] = 0.0f;
    obj->unk90 = 0;
    obj->unk94 = 0.0f;
    obj->unk98 = 0.0f;
    obj->unk9C = 0.0f;
    obj->unkA0 = 0.0f;
    obj->unkBC = D_main_bss_80138268[0];
    obj->unkC0 = D_main_bss_80138268[0];
    obj->unkC4 = 0.0f;
    obj->unkCC = 0.0f;
    obj->unkD0 = 0.0f;
    obj->unkD8 = 0.0f;
    obj->unkE0 = 0.0f;
    obj->unkC8 = 1.0f;
    obj->unkDC = 0.0f;
    obj->unkD4 = 80.0f;
    obj->unkF4 = 0xFFFF;
    obj->unkB8 = 0.3515625f;
    obj->unkE4 = -45.0f;
    obj->unkE8 = 45.0f;
    obj->unkA4 = 0.033333335f;
    obj->unkA8 = 0.0f;
    obj->unkAC = 0.075f;
    obj->unkB0 = 10.0f;
    obj->unkEC = 0.0f;
    obj->unkF0.f = 0.0f;
    obj->unkB4 = 0.0f;
    obj->unk00 = 0x53;
    obj->unk94 = 1.0f;
    obj->unkB8 = 1.5f;
    // v is written but never read; the target does these stores.
    v[0] = mtx->m[0][2];
    v[1] = mtx->m[1][2];
    v[2] = mtx->m[2][2];
    obj->unk02 = 2;
    obj->unk04 = 0;
    obj->unk9C = 0.0f;
    obj->unk98 = 0.0f;
    x = ((f32)(rand() & 0x7F) - 64.0f) / 6.4f;
    f = fabsfAsm(x);
    f = f + 10.0f;
    obj->unkDC = 0.0f;
    obj->unkAC = 0.075f;
    obj->unk94 = f * 0.25f;
    x = ((f32)(rand() & 0x7F) - 64.0f) / 0.17777778f;
    g = fabsfAsm(x);
    obj->unkD0 = g;
    obj->unkD8 = 0.0f;
    x = ((f32)(rand() & 0x7F) - 64.0f) / 1.0666667f;
    g = fabsfAsm(x);
    obj->unkE0 = g;
    obj->unk58.v.f[0] = 0.0f;
    obj->unk58.v.f[1] = 0.0f;
    obj->unk58.v.f[2] = 0.0f;
    obj->unk64 = obj->unk58.v;
    src = (struct UnkEffectObject *)D_main_bss_80138D18[arg0->unk0B8].unk04;
    obj->unk28 = src->unk28;
    obj->unk10.f[0] = obj->unk28.m[3][0];
    obj->unk10.f[1] = obj->unk28.m[3][1];
    obj->unk10.f[2] = obj->unk28.m[3][2];
    applyPlayerVehicleStateUpdate(obj);
    obj->unk70 = mtx;
    obj->unk74 = mtx;
    obj->unk78.v.f[0] = 0.0f;
    obj->unk78.v.f[1] = 0.0f;
    obj->unk78.v.f[2] = 0.0f;
    obj->unk84.f[0] = 0.0f;
    obj->unk84.f[1] = 0.0f;
    obj->unk84.f[2] = 0.0f;
    rotateObjectMatrixAboutStoredAxis(obj, 0.033333335f);
    releaseEffectObjectNpcSlotsVariant(arg0->unk0B8, 1, 0);
}

void spawnScatteredDebrisParticles(struct inner_player_struct *arg0) {
    f32 v[3];
    f32 pos[3];
    f32 tmp[3];
    f32 q[4];
    struct UnkEffectObject *obj;
    struct PlayerMtx *mtx;
    struct UnkEffectObject *cur;
    u16 type;
    f32 x;

    if (((struct UnkEffectObject *)D_main_bss_80138D18[arg0->unk0B8].unk04)->unk04 == 3 && (rand() & 3)) {
        return;
    }
    obj = &D_main_bss_80138A28[arg0->unk0B8].obj;
    mtx = &D_main_bss_8013800C[arg0->unk0B8].mtx;
    obj->unk02 = 0;
    obj->unk04 = 0;
    obj->unk00 = 0;
    clearVec4QuadStruct(obj->unk28.m);
    obj->unk70 = D_main_8009EC14;
    obj->unk74 = D_main_8009EC14;
    obj->unk58.v.f[0] = 0.0f;
    obj->unk58.v.f[1] = 0.0f;
    obj->unk58.v.f[2] = 0.0f;
    obj->unk64.f[0] = 0.0f;
    obj->unk64.f[1] = 0.0f;
    obj->unk64.f[2] = 0.0f;
    obj->unk78.v.f[0] = 0.0f;
    obj->unk78.v.f[1] = 0.0f;
    obj->unk78.v.f[2] = 0.0f;
    obj->unk84.f[0] = 0.0f;
    obj->unk84.f[1] = 0.0f;
    obj->unk84.f[2] = 0.0f;
    obj->unk10.f[0] = 0.0f;
    obj->unk10.f[1] = 0.0f;
    obj->unk10.f[2] = 0.0f;
    obj->unk1C.f[0] = 0.0f;
    obj->unk1C.f[1] = 0.0f;
    obj->unk1C.f[2] = 0.0f;
    obj->unk90 = 0;
    obj->unk94 = 0.0f;
    obj->unk98 = 0.0f;
    obj->unk9C = 0.0f;
    obj->unkA0 = 0.0f;
    obj->unkBC = D_main_bss_80138268[0];
    obj->unkC0 = D_main_bss_80138268[0];
    obj->unkC4 = 0.0f;
    obj->unkCC = 0.0f;
    obj->unkD0 = 0.0f;
    obj->unkD8 = 0.0f;
    obj->unkE0 = 0.0f;
    obj->unkC8 = 1.0f;
    obj->unkDC = 0.0f;
    obj->unkD4 = 80.0f;
    obj->unkE4 = -45.0f;
    obj->unkE8 = 45.0f;
    obj->unkA4 = 0.033333335f;
    obj->unkA8 = 0.0f;
    obj->unkAC = 0.075f;
    obj->unkB0 = 10.0f;
    obj->unkEC = 0.0f;
    obj->unkF4 = 0xFFFF;
    obj->unkF0.f = 0.0f;
    obj->unkB4 = 0.0f;
    obj->unkB8 = 0.3515625f;
    obj->unk00 |= 0x53;
    obj->unk94 = 1.0f;
    obj->unkB8 = 1.5f;
    type = rand() & 3;
    if (((struct UnkEffectObject *)D_main_bss_80138D18[arg0->unk0B8].unk04)->unk04 == 2) {
        type = 3;
    }
    v[0] = mtx->m[0][2];
    v[1] = mtx->m[1][2];
    v[2] = mtx->m[2][2];
    switch (type) {
    case 0:
    default:
        obj->unk02 = 2;
        obj->unk04 = 0;
        obj->unk00 |= 0x48;
        obj->unk28 = *mtx;
        obj->unk78.v.f[0] = 0.0f;
        obj->unk78.v.f[1] = 0.0f;
        obj->unk78.v.f[2] = 0.0f;
        v[1] = 0.0f;
        clampVec3ToUnitIfLongerThan(v);
        scaleVec3ByScalar(tmp, arg0->unk0CC[7] + arg0->unk0CC[7], v);
        pos[0] = mtx->m[3][0];
        pos[1] = mtx->m[3][1];
        pos[2] = mtx->m[3][2];
        pos[0] = tmp[0] + pos[0];
        pos[1] = tmp[1] + pos[1];
        pos[2] = tmp[2] + pos[2];
        quatFromCardinalAxis(q, 1, ((f32)(rand() & 0x7F) - 64.0f) / 0.7111111f);
        v[1] = 0.0f;
        clampVec3ToUnitIfLongerThan(v);
        scaleVec3ByScalar(v, fabsfAsm(((f32)(rand() & 0x7F) - 64.0f) * 0.015625f) + 1.0f, v);
        rotateVec3ByQuat(q, v, tmp);
        pos[0] = tmp[0] + pos[0];
        pos[1] = tmp[1] + pos[1];
        pos[2] = tmp[2] + pos[2];
        obj->unk28.m[3][0] = pos[0];
        obj->unk28.m[3][1] = pos[1];
        obj->unk28.m[3][2] = pos[2];
        applyPlayerVehicleStateUpdate(obj);
        break;
    case 1:
        obj->unk02 = 2;
        obj->unk04 = 4;
        obj->unk94 = (fabsfAsm(((f32)(rand() & 0x7F) - 64.0f) / 6.4f) + 10.0f) * 0.25f;
        obj->unkDC = -0.125f;
        obj->unkD0 = fabsfAsm(((f32)(rand() & 0x7F) - 64.0f) / 0.17777778f);
        if (fabsfAsm(((f32)(rand() & 0x7F) - 64.0f) * 0.015625f) < 0.5f) {
            obj->unkD8 = 45.0f;
        } else {
            obj->unkD8 = -45.0f;
        }
        obj->unk58.v.f[0] = 0.0f;
        obj->unk58.v.f[1] = 0.0f;
        obj->unk58.v.f[2] = 0.0f;
        obj->unkE0 = 45.0f;
        cur = (struct UnkEffectObject *)D_main_bss_80138D18[arg0->unk0B8].unk04;
        obj->unk28 = cur->unk28;
        break;
    case 2:
        obj->unk02 = 2;
        obj->unk04 = 4;
        obj->unk9C = 5.0f;
        obj->unk98 = 5.0f;
        obj->unk94 = (fabsfAsm(((f32)(rand() & 0x7F) - 64.0f) / 6.4f) + 10.0f) * 0.25f;
        obj->unkDC = 0.0f;
        obj->unkAC = 0.075f;
        obj->unk00 |= 0x40;
        obj->unkD0 = fabsfAsm(((f32)(rand() & 0x7F) - 64.0f) / 0.17777778f);
        obj->unkD8 = 0.0f;
        if (fabsfAsm(((f32)(rand() & 0x7F) - 64.0f) * 0.015625f) < 0.5f) {
            obj->unkD0 = -obj->unkD0;
        }
        obj->unkE0 = fabsfAsm(((f32)(rand() & 0x7F) - 64.0f) / 1.0666667f);
        obj->unk58.v.f[0] = 0.0f;
        obj->unk58.v.f[1] = 0.0f;
        obj->unk58.v.f[2] = 0.0f;
        cur = (struct UnkEffectObject *)D_main_bss_80138D18[arg0->unk0B8].unk04;
        obj->unk28 = cur->unk28;
        break;
    case 3:
        obj->unk02 = 3;
        obj->unk04 = 1;
        obj->unkDC = 0.0f;
        obj->unk9C = 6.0f;
        obj->unk98 = 6.0f;
        obj->unk94 = 0.625f;
        x = ((f32)(rand() & 0x7F) - 64.0f) / 21.333334f * 0.25f;
        obj->unk58.v.f[1] = -0.375f;
        obj->unk58.v.f[2] = -0.75f;
        obj->unkAC = 0.05f;
        obj->unk58.v.f[0] = x;
        cur = (struct UnkEffectObject *)D_main_bss_80138D18[arg0->unk0B8].unk04;
        obj->unk28 = cur->unk28;
        break;
    }
    // TODO(revisit): identical-arms trick, needed to match.
    // Three identical arms: after reload jump2 cross-jumps them and deletes both branches, but the load of the
    // node's type stays (the target has it, unused, before the unk10 copy).
    switch (((struct UnkEffectObject *)D_main_bss_80138D18[arg0->unk0B8].unk04)->unk04) {
    case 3:
        obj->unk10.f[0] = obj->unk28.m[3][0];
        obj->unk10.f[1] = obj->unk28.m[3][1];
        obj->unk10.f[2] = obj->unk28.m[3][2];
        break;
    case 2:
        obj->unk10.f[0] = obj->unk28.m[3][0];
        obj->unk10.f[1] = obj->unk28.m[3][1];
        obj->unk10.f[2] = obj->unk28.m[3][2];
        break;
    default:
        obj->unk10.f[0] = obj->unk28.m[3][0];
        obj->unk10.f[1] = obj->unk28.m[3][1];
        obj->unk10.f[2] = obj->unk28.m[3][2];
    }
    obj->unk64 = obj->unk58.v;
    applyPlayerVehicleStateUpdate(obj);
    obj->unk70 = mtx;
    obj->unk74 = mtx;
    obj->unk78.v.f[0] = 0.0f;
    obj->unk78.v.f[1] = 0.0f;
    obj->unk78.v.f[2] = 0.0f;
    obj->unk84.f[0] = 0.0f;
    obj->unk84.f[1] = 0.0f;
    obj->unk84.f[2] = 0.0f;
    obj->unk90 = 0;
    obj->unkA4 = 0.0f;
    obj->unkB8 = 0.3515625f;
    obj->unkA0 = obj->unk9C;
    releaseEffectObjectNpcSlotsVariant(arg0->unk0B8, 1, 0);
}

// The second argument is never read, but initEffectObjectDefaults passes one in a1.
void submitActiveEffectObjectRender(s32 idx, f32 unused) {
    f32 p[3];
    f32 q[3];
    f32 r[3];
    struct UnkEffectObject *obj;

    if (D_main_8009EBBC == 0) {
        obj = &D_main_bss_80138C18[idx].obj;
        if (obj->unk00 & 1) {
            *(struct PlayerMtx *)obj->unk70 = D_main_bss_8013800C[idx].mtx;
            p[0] = 0;
            p[1] = -1.0f;
            p[2] = 0.75f;
            transformVec3ByMat34(obj->unk70, p, p);
            q[0] = ((struct PlayerMtx *)obj->unk74)->m[3][0];
            q[1] = ((struct PlayerMtx *)obj->unk74)->m[3][1];
            q[2] = ((struct PlayerMtx *)obj->unk74)->m[3][2];
            p[0] = p[0] - q[0];
            p[1] = p[1] - q[1];
            p[2] = p[2] - q[2];
            *(struct UnkEffVec3 *)r = *(struct UnkEffVec3 *)p;
            r[1] = 0;
            clampVec3ToUnitIfLongerThan(r);
            scaleVec3ByScalar(r, 2.0f, r);
            r[0] = p[0] + r[0];
            r[1] = p[1] + r[1];
            r[2] = p[2] + r[2];
            p[0] = q[0] + r[0];
            p[1] = q[1] + r[1];
            p[2] = q[2] + r[2];
            D_main_bss_80137A80.pos.f[0] = p[0];
            D_main_bss_80137A80.pos.f[2] = p[2];
            p[1] = p[1] - 0.25f;
            D_main_bss_80137A80.pos.f[1] = p[1];
        }
    }
}

void initEffectObjectDefaults(s32 arg0, u16 arg1) {
    struct UnkEffectObject *obj;
    struct PlayerMtx *mtx;
    u8 *ctx;
    struct UnkEffectObject *cur;

    obj = &D_main_bss_80138C18[arg0].obj;
    mtx = &obj->unk28;
    obj->unk02 = 0;
    obj->unk04 = 0;
    obj->unk00 = 0;
    clearVec4QuadStruct(mtx->m);
    obj->unk70 = D_main_8009EC14;
    obj->unk74 = D_main_8009EC14;
    obj->unkBC = D_main_bss_80138268[0];
    obj->unkC0 = D_main_bss_80138268[0];
    obj->unk58.v.f[0] = 0.0f;
    obj->unk58.v.f[1] = 0.0f;
    obj->unk58.v.f[2] = 0.0f;
    obj->unk64.f[0] = 0.0f;
    obj->unk64.f[1] = 0.0f;
    obj->unk64.f[2] = 0.0f;
    obj->unk78.v.f[0] = 0.0f;
    obj->unk78.v.f[1] = 0.0f;
    obj->unk78.v.f[2] = 0.0f;
    obj->unk84.f[0] = 0.0f;
    obj->unk84.f[1] = 0.0f;
    obj->unk84.f[2] = 0.0f;
    obj->unk10.f[0] = 0.0f;
    obj->unk10.f[1] = 0.0f;
    obj->unk10.f[2] = 0.0f;
    obj->unk1C.f[0] = 0.0f;
    obj->unk1C.f[1] = 0.0f;
    obj->unk1C.f[2] = 0.0f;
    obj->unk90 = 0;
    obj->unk94 = 0.0f;
    obj->unk98 = 0.0f;
    obj->unk9C = 0.0f;
    obj->unkA0 = 0.0f;
    obj->unkC4 = 0.0f;
    obj->unkCC = 0.0f;
    obj->unkD0 = 0.0f;
    obj->unkD8 = 0.0f;
    obj->unkE0 = 0.0f;
    obj->unkC8 = 1.0f;
    obj->unkDC = 0.0f;
    obj->unkD4 = 80.0f;
    obj->unkE4 = -45.0f;
    obj->unkE8 = 45.0f;
    obj->unkA4 = 0.033333335f;
    obj->unkA8 = 0.0f;
    obj->unkAC = 0.075f;
    obj->unkB0 = 10.0f;
    obj->unkEC = 0.0f;
    obj->unkF4 = 0xFFFF;
    obj->unkF0.f = 0.0f;
    obj->unkB4 = 0.0f;
    obj->unkB8 = 0.3515625f;
    ctx = (u8 *)getNpcContextByIndex(arg1)->unk0C;
    if (ctx != NULL) {
        f32 z = 0.0f;

        obj->unkF4 = findFreeNpcSlotByKey(0xFFFF, arg1);
        obj->unk00 = 0x13;
        obj->unk74 = ctx + 0x28;
        obj->unk70 = &D_main_bss_80137A80;
        D_main_8009EBBC = 0;
        // +0.0f is stored through the union's integer view: with float stores gcc reuses the register that holds
        // z, which the target does not.
        obj->unk58.bits[0] = 0;
        obj->unk58.bits[1] = 0;
        obj->unk58.bits[2] = 0;
        obj->unk64 = obj->unk58.v;
        obj->unk78.bits[0] = 0;
        obj->unk78.bits[2] = 0;
        D_main_8009EBC4 = arg1;
        obj->unk78.v.f[1] = -7.5f;
        obj->unk84 = obj->unk78.v;
        obj->unk90 = 0;
        obj->unkA8 = z;
        obj->unkA4 = z;
        obj->unkEC = z;
        submitActiveEffectObjectRender(arg0, z);
        obj->unk02 = 3;
        obj->unk04 = 1;
        obj->unkDC = z;
        obj->unk98 = z;
        obj->unkB8 = 0.3515625f;
        obj->unk94 = 0.5f;
        obj->unk9C = 3.5f;
        obj->unkA0 = 3.5f;
        *mtx = ((struct UnkEffectObject *)D_main_bss_80138D18[arg0].unk04)->unk28;
        computeAngleToTargetFromTransform(obj->unk28.m, (f32 *)&obj->unk10, (f32 *)&obj->unk1C);
        cur = (struct UnkEffectObject *)D_main_bss_80138D18[arg0].unk04;
        if (cur->unk02 == 4) {
            releaseEffectObjectNpcSlotsVariant(arg0, 3, 1);
            return;
        }
        // Re-reading unk04 here (rather than passing cur) gives the target's register copy.
        startSceneNodeTransitionInline(arg0, (struct UnkEffectObject *)D_main_bss_80138D18[arg0].unk04, obj, NULL,
                                       1.0f, 0.0f);
    }
}

void spawnEffectObjectAtNpc(s32 arg0, struct UnkEffectObject *arg1) {
    f32 v[3];
    f32 x;
    u8 *ctx;
    struct UnkEffectObject *cur;

    cur = (struct UnkEffectObject *)D_main_bss_80138D18[arg0].unk04;
    if ((cur->unk00 & 0x10) && cur->unk08 != 3) {
        D_main_8009EBBC = 0;
        return;
    }
    *arg1 = *(struct UnkEffectObject *)D_main_bss_80138D18[arg0].unk04;
    ((struct UnkEffectObject *)D_main_bss_80138D18[arg0].unk04)->unkF4 = 0xFFFF;
    arg1->unk08 = 2;
    arg1->unk02 = 2;
    arg1->unk04 = 0;
    arg1->unkEC = 7.0f;
    arg1->unk98 = 0.0f;
    arg1->unk9C = 0.0f;
    if (fabsfAsm(((f32)(rand() & 0x7F) - 64.0f) * 0.015625f) > 0.5f) {
        x = 37.5f;
        if (fabsfAsm(((f32)(rand() & 0x7F) - 64.0f) * 0.015625f) > 0.5f) {
            x = -37.5f;
        }
        v[0] = x;
        v[1] = -100.0f;
        v[2] = 150.0f;
        arg1->unk78.v.f[0] = 0.0f;
        arg1->unk78.v.f[1] = 0.0f;
        arg1->unk78.v.f[2] = 0.0f;
    } else {
        x = 50.0f;
        if (fabsfAsm(((f32)(rand() & 0x7F) - 64.0f) * 0.015625f) > 0.5f) {
            x = -50.0f;
        }
        v[0] = x;
        v[1] = 0.0f;
        v[2] = 112.5f;
        arg1->unk78.v.f[0] = 0.0f;
        arg1->unk78.v.f[1] = -12.5f;
        arg1->unk78.v.f[2] = 50.0f;
    }
    if ((u16)D_main_8009EBC4 != 0xFFFF) {
        ctx = (u8 *)getNpcContextByIndex(D_main_8009EBC4)->unk0C;
        if (ctx != NULL) {
            arg1->unk00 = 0x33;
            arg1->unk74 = ctx + 0x28;
            transformVec3ByMat34((void *)(ctx + 0x28), v, arg1->unk10.f);
            arg1->unk84 = arg1->unk78.v;
            arg1->unk70 = NULL;
            arg1->unk90 = 0;
            arg1->unk28.m[3][0] = arg1->unk10.f[0];
            arg1->unk28.m[3][1] = arg1->unk10.f[1];
            arg1->unk28.m[3][2] = arg1->unk10.f[2];
            applyPlayerVehicleStateUpdate(arg1);
        }
    }
}

// Level.dat item: a type at +0, an NPC index at +6, a position at +0x10, rotation angles at +0x1C, a float at +0x60
// and the offsets of two name strings at +0x64 and +0x68.
struct UnkLevelDatItem {
    u16 type;
    u8 pad02[4];
    u16 npc;
    u8 pad08[8];
    struct UnkEffVec3 pos;
    f32 rot[3];
    u8 pad28[0x38];
    f32 unk60;
    s32 targetOffset;
    s32 nameOffset;
};

extern struct {
    struct UnkEffectObject obj;
    u8 padF8[0x3E0 - 0xF8];
} D_main_bss_80138B20[];
void resetHudInstancesAndUnbindNpcs(void);

void initEffectObjectFromLevelData(s32 arg0, char *arg1) {
    f32 angles[3];
    struct UnkLevelDatItem *item;
    struct UnkLevelDatItem *item2;
    struct UnkEffectObject *obj;
    struct PlayerMtx *mtx;
    char *name;
    u16 npc;
    u8 *ctx;

    resetHudInstancesAndUnbindNpcs();
    if (D_8010CA20 == 0 || D_8010CA20 == 7) {
        obj = &D_main_bss_80138B20[arg0].obj;
        if (D_main_bss_80138D18[arg0].unk04->unk0 & 0x20) {
            D_main_8009EBBC = 0;
        }
        mtx = &obj->unk28;
        obj->unk02 = 0;
        obj->unk04 = 0;
        obj->unk00 = 0;
        clearVec4QuadStruct(mtx->m);
        obj->unk70 = D_main_8009EC14;
        obj->unk74 = D_main_8009EC14;
        obj->unkBC = D_main_bss_80138268[0];
        obj->unkC0 = D_main_bss_80138268[0];
        obj->unk58.v.f[0] = 0.0f;
        obj->unk58.v.f[1] = 0.0f;
        obj->unk58.v.f[2] = 0.0f;
        obj->unk64.f[0] = 0.0f;
        obj->unk64.f[1] = 0.0f;
        obj->unk64.f[2] = 0.0f;
        obj->unk78.v.f[0] = 0.0f;
        obj->unk78.v.f[1] = 0.0f;
        obj->unk78.v.f[2] = 0.0f;
        obj->unk84.f[0] = 0.0f;
        obj->unk84.f[1] = 0.0f;
        obj->unk84.f[2] = 0.0f;
        obj->unk10.f[0] = 0.0f;
        obj->unk10.f[1] = 0.0f;
        obj->unk10.f[2] = 0.0f;
        obj->unk1C.f[0] = 0.0f;
        obj->unk1C.f[1] = 0.0f;
        obj->unk1C.f[2] = 0.0f;
        obj->unk90 = 0;
        obj->unk94 = 0.0f;
        obj->unk98 = 0.0f;
        obj->unk9C = 0.0f;
        obj->unkA0 = 0.0f;
        obj->unkC4 = 0.0f;
        obj->unkCC = 0.0f;
        obj->unkD0 = 0.0f;
        obj->unkD8 = 0.0f;
        obj->unkE0 = 0.0f;
        obj->unkC8 = 1.0f;
        obj->unkDC = 0.0f;
        obj->unkD4 = 80.0f;
        obj->unkE4 = -45.0f;
        obj->unkE8 = 45.0f;
        obj->unkA4 = 0.033333335f;
        obj->unkA8 = 0.0f;
        obj->unkAC = 0.075f;
        obj->unkB0 = 10.0f;
        obj->unkEC = 0.0f;
        obj->unkF4 = 0xFFFF;
        obj->unkF0.f = 0.0f;
        obj->unkB4 = 0.0f;
        obj->unk00 = 0x33;
        obj->unkB8 = 0.3515625f;
        if (D_main_8009EBBC == 0) {
            item = getLevelDatItemByName(arg1);
            obj->unk10 = item->pos;
            buildTransformMatrixFromEulerAngles(mtx->m, 0.0f, 0.0f, 0.0f);
            composeRotationMatrixSlot0(mtx->m, item->rot[0]);
            composeRotationMatrixSlot1(mtx->m, item->rot[1]);
            composeRotationMatrixSlot2(mtx->m, item->rot[2]);
            obj->unk28.m[3][0] = obj->unk10.f[0];
            obj->unk28.m[3][1] = obj->unk10.f[1];
            obj->unk28.m[3][2] = obj->unk10.f[2];
            computeAngleToTargetFromTransform(mtx->m, angles, obj->unk1C.f);
            applyPlayerVehicleStateUpdate(obj);
            obj->unkEC = item->unk60;
            name = (char *)(item->targetOffset + (s32)item);
            if (name[0] != '-') {
                item2 = getLevelDatItemByName(name);
                if (item2 != NULL) {
                    npc = item2->npc;
                    if (npc != 0xFFFF) {
                        ctx = (u8 *)getNpcContextByIndex(npc)->unk0C;
                        if (ctx != NULL) {
                            obj->unk74 = ctx + 0x28;
                            obj->unk58.v.f[0] = 0.0f;
                            obj->unk58.v.f[1] = 0.0f;
                            obj->unk58.v.f[2] = 0.0f;
                            obj->unk78.v.f[0] = 0.0f;
                            obj->unk78.v.f[1] = 0.0f;
                            obj->unk78.v.f[2] = 0.0f;
                            obj->unk84.f[0] = 0.0f;
                            obj->unk84.f[1] = 0.0f;
                            obj->unk84.f[2] = 0.0f;
                            obj->unk02 = 2;
                            obj->unk04 = 0;
                            obj->unkF4 = findFreeNpcSlotByKey(0xFFFF, npc);
                        }
                    }
                }
            }
        } else {
            spawnEffectObjectAtNpc(arg0, obj);
        }
        releaseEffectObjectNpcSlotsVariant(arg0, 2, 0);
        obj->unkF0.name = arg1;
    }
}


void destroyEffectObjectAndAssets(s32 arg0, char *arg1) {
    struct UnkLevelDatItem *item2;
    struct UnkEffectObject *cur;
    struct inner_player_struct *p;
    struct UnkLevelDatItem *item;
    char *name;
    s32 flags;
    f32 z;

    p = (struct inner_player_struct *)((u8 *)&gPlayers[0].inner + arg0 * sizeof(struct player_struct));
    cur = (struct UnkEffectObject *)D_main_bss_80138D18[arg0].unk04;
    if (cur->unkF4 != 0xFFFF) {
        destroyNpcSlotChain(cur->unkF4);
        cur->unkF4 = 0xFFFF;
    }
    if (arg1 != NULL) {
        item = getLevelDatItemByName(arg1);
        name = (char *)(item->nameOffset + (s32)item);
        if (name[0] != '-' && name[0] != 0) {
            item2 = getLevelDatItemByName(name);
            switch (item2->type) {
            case 2:
                p->frame.v.pos[0] = item2->pos.f[0];
                p->frame.v.pos[1] = item2->pos.f[1];
                // TODO(revisit): identical-arms trick, needed to match. The NULL check below has identical arms,
                // which jump2 cross-jumps away (no code). The block split makes the case-2 %hi(D_8010C9E0) span
                // blocks, so global-alloc (not local-alloc) assigns it a0 after item2 takes v1. The
                // do { } while (0) gives item2's uses one loop-depth weight, so item2 outranks the switch index
                // and gets v1 first. Without the do/while, or with plain statements, item2 and the index swap.
                flags = D_8010C9E0;
                do {
                    if (item2 != NULL) {
                        z = item2->pos.f[2];
                        D_8010C9E0 = flags | 0x80;
                    } else {
                        z = item2->pos.f[2];
                        D_8010C9E0 = flags | 0x80;
                    }
                } while (0);
                p->frame.v.pos[2] = z;
                return;
            case 1:
                despawnCraftAnimationSlotNpcs(0);
                loadPlayerStartPosition(p, 0);
                break;
            case 0x26:
                D_main_8009EC10 = (s32)name;
                D_8010C9E0 |= 0x40;
                return;
            }
        }
    }
    D_8010C9E0 |= 0x80;
}

void deactivateEffectObject(s32 idx) {
    struct UnkEffectObject *obj;

    D_main_bss_80138D18[idx].unk04->unk0 &= ~1;
    obj = (struct UnkEffectObject *)D_main_bss_80138D18[idx].unk04;
    if (obj->unkF4 != 0xFFFF) {
        destroyNpcSlotChain(obj->unkF4);
        obj->unkF4 = 0xFFFF;
    }
    updateEffectObjectTransformPieces(D_main_8009EB98[gPlayers[idx].inner.unk0B4], idx, (u8 *)&gPlayers[0].inner.frame + idx * sizeof(struct player_struct),
                                      0.046875f, gPlayers[idx].inner.unk1C8);
}

void refreshEffectObjectCamerasAndState(void) {
    struct PlayerMtx save;
    struct UnkSceneNode *node;
    s32 i;
    s32 *camp;
    s32 cam;
    s32 s10;
    s32 s14;
    void *p;
    f32 a;
    f32 b;

    for (i = 0; i < 1; i++) {
        node = &D_main_bss_80138D18[i];
        if (node->pad000[0] == 0) {
            continue;
        }
        p = NULL;
        if (gCurrentLevel == 10) {
            goto done;
        }
        if (node->unk74 == 0) {
            if (gCurrentLevel != 7) {
                goto done;
            }
        } else {
            p = &node->unk74;
        }
        setActiveRenderListPtr(p);
        p = (void *)1;
    done:
        setRenderStateFlagByteOne((s32)p);
        camp = &node->unk08;
        cam = node->unk08;
        node->unk08 = node->unk64;
        s10 = node->unk10;
        s14 = node->unk14;
        node->unk10 = node->unk14 = 0;
        setupCameraMatrices((struct CameraSetup *)camp);
        initRenderStateArrays();
        setRenderStateFlagByteOne(0);
        node->unk08 = node->unk68;
        node->unk10 = node->unk14 = 0;
        setupCameraMatrices((struct CameraSetup *)camp);
        initRenderStateArrays();
        setRenderStateFlagByteOne(0);
        node->unk08 = cam;
        setupCameraMatrices((struct CameraSetup *)camp);
        node->unk08 = node->unk6C;
        if (node->unk08 != 0) {
            initRenderStateArrays();
            a = node->unk2C;
            b = node->unk30;
            getConfigFloatPair(&node->unk2C, &node->unk30);
            setRenderStateFlagByteOne(1);
            setRenderStateFlagByteThree(0);
            setRenderStateFlagByteTwo(1);
            setActiveRenderListPtr(NULL);
            setupCameraMatrices((struct CameraSetup *)camp);
            setRenderStateFlagByteThree(1);
            setRenderStateFlagByteOne(0);
            node->unk2C = a;
            node->unk30 = b;
        }
        initRenderStateArrays();
        node->unk10 = s10;
        node->unk14 = s14;
        node->unk08 = node->unk70;
        save = node->unk34;
        clearVec4QuadStruct((void *)&node->unk34);
        setupCameraMatrices((struct CameraSetup *)&node->unk08);
        node->unk34 = save;
    }
}

void dispatchEffectObjectBehavior(s32 arg0, s32 arg1, s32 arg2) {
    updateEffectObjectTransformPieces(D_main_8009EB98[arg1], arg0, (void *)arg2, 0.046875f, gPlayers[arg0].inner.unk1C8);
}

struct UnkSceneShakeState {
    s32 unk00;
    s32 unk04;
    u8 unk08;
    u8 pad09[3];
    s32 unk0C;
    s32 unk10;
    s32 unk14;
    s32 unk18;
    s32 unk1C;
    s32 unk20;
    f32 unk24;
    f32 unk28;
    f32 unk2C;
    s32 unk30;
    f32 unk34;
    u8 pad38[0x20];
};

extern s32 D_8010CA20;
extern struct UnkStickXY D_8010BDD8[];
extern u16 D_8010BE1E;
extern u16 D_8010BE38;
extern u16 D_main_bss_8013957C;
extern s32 D_main_8009EBC0;
extern struct UnkSceneShakeState D_main_bss_80137D08[][2];

struct UnkSceneVec3Words {
    s32 v[3];
};

struct UnkSceneRegistrant {
    u8 pad00[0xC];
    s32 unkC;
    u8 pad10[0x18];
    u8 unk28[0x30];
};

struct UnkTransformNode {
    u8 pad00[0x10];
    struct UnkSceneVec3Words unk10;
    struct UnkSceneVec3Words unk1C;
    u8 unk28[0x30];
};

static inline void registerSceneNodeInline(u8 *arg0, struct UnkSceneRegistrant *arg1) {
    if (D_main_bss_80138260 == 1) {
        D_main_bss_80138894->unk04 = (struct UnkCinematicNodeState *)arg1;
    } else {
        D_main_bss_80138D18[arg1->unkC].unk04 = (struct UnkCinematicNodeState *)arg1;
    }
    mat3x3InverseInto((void *)(arg0 + 0x2C), (void *)arg1->unk28);
}

void registerSceneNodeAndInvertRotation(u8 *arg0, struct UnkSceneRegistrant *arg1) {
    if (D_main_bss_80138260 == 1) {
        D_main_bss_80138894->unk04 = (struct UnkCinematicNodeState *)arg1;
    } else {
        D_main_bss_80138D18[arg1->unkC].unk04 = (struct UnkCinematicNodeState *)arg1;
    }
    mat3x3InverseInto((void *)(arg0 + 0x2C), (void *)arg1->unk28);
}

void initTransformNodeFromVectors(struct UnkTransformNode *arg0, struct UnkSceneVec3Words *arg1, struct UnkSceneVec3Words *arg2) {
    buildOrientationFromPosAndAngles((void *)arg0->unk28, (f32 *)arg1, (f32 *)arg2);
    arg0->unk10 = *arg1;
    arg0->unk1C = *arg2;
}

// The argument types for `arg0` and `arg1` are almost certainly wrong, but function isn't called anywhere so who cares
void computeAimAnglesFromObjectPositions(Mat4x3 arg0, Mat4x3 arg1, Vec3f arg2, f32 arg3) {
    Vec3f sp10;
    f32 temp_fa0;
    f32 temp_ft1;
    f32 temp_fv0;

    sp10[0] = arg1[3][0] - arg0[3][0];
    sp10[1] = arg1[3][1] - arg0[3][1];
    sp10[2] = arg1[3][2] - arg0[3][2];
    temp_ft1 = vec3Length(sp10);
    arg2[2] = arg3;
    if (temp_ft1 > 0.0001f) {
        temp_fv0 = 1.0f / temp_ft1;
        sp10[0] = temp_fv0 * sp10[0];
        sp10[1] = temp_fv0 * sp10[1];
        sp10[2] = temp_fv0 * sp10[2];
        arg2[1] = RADIAN_TO_DEGREE_F(sinfApprox(sp10[1]));
        arg2[0] = RADIAN_TO_DEGREE_F(atan2Approx(-sp10[0], sp10[2]));
    }
}

void setupSceneNodeTransitionBetweenNodes(s32 idx, struct UnkEffectObject *a, struct UnkEffectObject *b, void *arg3,
                                          f32 arg4, f32 arg5) {
    startSceneNodeTransitionInline(idx, a, b, arg3, arg4, arg5);
}

void requestCinematicNodeEvent(s32 arg0) {
    struct UnkCinematicNodeState *state;

    if (D_8010CA20 == 0) {
        state = D_main_bss_80138D18[arg0].unk04;
        if (!(state->unk0 & 0x10) || state->unk8 == 3) {
            D_main_8009EBBC = 1;
            D_main_8009EC10 = D_main_8009EBC0;
            D_8010C9E0 |= 0x40;
        }
    }
}

void resetSceneNodeShakeStateArray(void) {
    s32 i;
    s32 j;
    struct UnkSceneShakeState *state;

    for (i = 0; i < 1; i++) {
        for (j = 0; j < 2; j++) {
            state = &D_main_bss_80137D08[i][j];
            state->unk00 = 0;
            state->unk04 = 0;
            state->unk08 = 0;
            state->unk0C = 0;
            state->unk10 = 0;
            state->unk14 = 0;
            state->unk18 = 0;
            state->unk1C = 0;
            state->unk20 = 0;
            state->unk24 = state->unk28 = state->unk2C = 1.0f;
            state->unk30 = 0;
            state->unk34 = 1.0f;
        }
    }
}

void clearSceneNodeMotionFields(void) {
    struct UnkSceneNode *node;
    s32 i;

    if (D_main_bss_80138260 == 1) {
        node = D_main_bss_80138894;
        node->unk08 = 0;
        node->unk14 = 0;
        node->unk10 = 0;
        node->unk70 = 0;
        node->unk6C = 0;
        node->unk68 = 0;
        node->unk64 = 0;
    } else {
        for (i = 0; i < 1; i++) {
            node = &D_main_bss_80138D18[i];
            node->unk08 = 0;
            node->unk14 = 0;
            node->unk10 = 0;
            node->unk70 = 0;
            node->unk6C = 0;
            node->unk68 = 0;
            node->unk64 = 0;
        }
    }
}

void refreshAllSceneNodeInverseTransforms(f32 dt) {
    struct UnkSceneNode *node;
    s32 i;

    destroyEffectObjectTypeNpcSlots(dt);
    for (i = 0; i < 1; i++) {
        node = &D_main_bss_80138D18[i];
        if (node->pad000[0] != 0) {
            registerSceneNodeInline((u8 *)&node->unk08, (struct UnkSceneRegistrant *)node->unk04);
        }
    }
}

// The argument types for `arg0` and `arg1` are probably wrong, but this function is unused so who cares
void computeAimAnglesFromPoints(Vec3f arg0, Vec3f arg1, Vec3f arg2, f32 arg3) {
    Vec3f sp10;
    f32 temp_fv0;
    f32 temp_fv0_2;
    f32 temp_fv0_3;

    sp10[0] = arg1[0] - arg0[0];
    sp10[1] = arg1[1] - arg0[1];
    sp10[2] = arg1[2] - arg0[2];
    temp_fv0 = vec3Length(sp10);
    if (temp_fv0 > 0.0001f) {
        temp_fv0_2 = 1.0f / temp_fv0;
        sp10[0] = temp_fv0_2 * sp10[0];
        sp10[1] = temp_fv0_2 * sp10[1];
        sp10[2] = temp_fv0_2 * sp10[2];
        temp_fv0_3 = RADIAN_TO_DEGREE_F(sinfApprox(sp10[1]));
        arg2[2] = arg3;
        arg2[1] = temp_fv0_3;
        arg2[0] = RADIAN_TO_DEGREE_F(atan2Approx(-sp10[0], sp10[2]));
    }
}

const u32 rodata_pad_4D900[] = {
    0x000F1880,
    0x00431021,
    0x02A2102B,
};

INCLUDE_ASM("asm/nonmatchings/main/effect_objects", fake_func_800538AC);
