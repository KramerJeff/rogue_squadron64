#include "common.h"

#include "main/main_heap.h"
#include "main/192E0.h"
#include "main/math_vec_trig.h"
#include "main/mesh_objects.h"
#include "main/terrain_sampling.h"
#include "mission_overlay/cinematic_camera.h"
#include "main/bss_80130B10.h"
#include "main/scene_slots.h"

// Interim BSS externs
extern struct D_mission_overlay_8010B6E0_type *D_mission_overlay_8010B6E0;
extern struct D_mission_overlay_8010B6E8_type  D_mission_overlay_8010B6E8;

void computeTrackedObjectWorldAnchor(struct D_mission_overlay_8010B6E8_type *arg0) { 
    if (D_mission_overlay_8010B6E0[arg0->unk01].unkF4 != 0) {
        arg0->unk44[0] = D_mission_overlay_8010B6E0[arg0->unk01].unk00[0] + D_mission_overlay_8010B6E0[arg0->unk01].unk10[0][2];
        arg0->unk44[1] = D_mission_overlay_8010B6E0[arg0->unk01].unk00[1] + D_mission_overlay_8010B6E0[arg0->unk01].unk10[1][2];
        arg0->unk44[2] = D_mission_overlay_8010B6E0[arg0->unk01].unk00[2] + D_mission_overlay_8010B6E0[arg0->unk01].unk10[2][2];
    } else {
        arg0->unk44[0] = arg0->unk44[1] = arg0->unk44[2] = 0.0f;
    }
}

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/cinematic_camera", D_mission_overlay_800A53E0);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/cinematic_camera", D_mission_overlay_800A53F8);

extern f32 D_mission_overlay_80109670[3];
extern u8 D_main_bss_80138058[];

typedef struct { f32 x, y, z; } CamV3;

/* Builds the orientation matrix of a tracked point from its direction and multiplies it into dest. */
static inline void buildTrackedPointMatrix(f32 *dir, f32 *pos, f32 len, struct D_mission_overlay_8010B6E0_type *dst) {
    Mat4x3 m;
    Mat4x3 scale;
    Vec3f right;
    Vec3f up;

    m[3][0] = pos[0];
    m[3][1] = pos[1];
    m[3][2] = pos[2];
    m[0][2] = dir[0];
    m[1][2] = dir[1];
    m[2][2] = dir[2];
    vec3Cross(right, D_mission_overlay_80109670, dir);
    normalize_vector(right);
    m[0][0] = right[0];
    m[1][0] = right[1];
    m[2][0] = right[2];
    vec3Cross(up, dir, right);
    m[0][1] = up[0];
    m[1][1] = up[1];
    m[2][1] = up[2];
    initVec4TripletFromArgs(scale, 0.00065f, 0.00065f, len);
    mat3x4Multiply(m, scale, dst->unk10);
}

void updateCinematicCameraStateMachine(f32 *arg0, Mat4x3 *arg1, f32 dt) {
    Vec3f d;
    Vec3f best;
    f32 len;
    f32 bestLen;
    f32 scaled;
    f32 w;
    s32 i;
    s32 j;
    s32 idx;
    s32 c;
    s32 anyUnset;
    u8 flag;
    struct D_mission_overlay_8010B6E0_type *base;
    struct D_mission_overlay_8010B6E8_type *st = &D_mission_overlay_8010B6E8;

    switch (st->unk00) {
    case 1:
        if (st->unk03 != 0) {
            st->unk03 = 0;
        }
        d[0] = st->unk04[0][0] - arg0[0];
        d[1] = st->unk04[0][1] - arg0[1];
        d[2] = st->unk04[0][2] - arg0[2];
        len = vec3Length(d);
        if (len != 0.0f) {
            base = D_mission_overlay_8010B6E0;
            d[0] /= len;
            d[1] /= len;
            d[2] /= len;
            buildTrackedPointMatrix(d, arg0, len, base);
            *(CamV3 *)D_mission_overlay_8010B6E0->unk00 = *(CamV3 *)arg0;
            D_mission_overlay_8010B6E0->unk0C = 0.0f;
            D_mission_overlay_8010B6E0->unkF5 = 0;
            D_mission_overlay_8010B6E0->unkF4 = 1;
            st->unk02 = 1;
            st->unk00 = 2;
        }
        return;
    case 2:
        if (st->unk03 != 0) {
            st->unk03 = 0;
        }
        d[0] = D_mission_overlay_8010B6E0[st->unk01].unk00[0] - arg0[0];
        d[1] = D_mission_overlay_8010B6E0[st->unk01].unk00[1] - arg0[1];
        d[2] = D_mission_overlay_8010B6E0[st->unk01].unk00[2] - arg0[2];
        len = vec3Length(d);
        if (len != 0.0f) {
            D_mission_overlay_8010B6E0[st->unk01].unkF4 = 1;
            d[0] /= len;
            d[1] /= len;
            d[2] /= len;
        }
        if (D_mission_overlay_8010B6E0[st->unk01].unkF4 != 0) {
            struct D_mission_overlay_8010B6E0_type *cur = &D_mission_overlay_8010B6E0[st->unk01];
            buildTrackedPointMatrix(d, arg0, len, cur);
            if (0.33f <= len) {
                st->unk01 = (st->unk01 + 1) % 60;
                if (st->unk02 < 0x3C) {
                    st->unk02 += 1;
                }
                *(CamV3 *)D_mission_overlay_8010B6E0[st->unk01].unk00 = *(CamV3 *)arg0;
                D_mission_overlay_8010B6E0[st->unk01].unk0C = 0.0f;
                D_mission_overlay_8010B6E0[st->unk01].unkF5 = 0;
                D_mission_overlay_8010B6E0[st->unk01].unkF4 = 0;
            }
        }
        /* fallthrough */
    case 3:
        if (arg1 == NULL) {
            return;
        }
        i = 2;
        scaled = dt * 0.42f;
        if (i < st->unk02) {
            do {
                idx = st->unk01 - i;
                if (idx < 0) {
                    idx += 60;
                }
                if (D_mission_overlay_8010B6E0[idx].unkF4 != 0) {
                    bestLen = 1000.0f;
                    c = 0;
                    do {
                        d[0] = arg1[c][0][0] - D_mission_overlay_8010B6E0[idx].unk00[0];
                        d[1] = arg1[c][0][1] - D_mission_overlay_8010B6E0[idx].unk00[1];
                        d[2] = arg1[c][0][2] - D_mission_overlay_8010B6E0[idx].unk00[2];
                        len = vec3Length(d);
                        if (len < bestLen) {
                            bestLen = len;
                            *(CamV3 *)best = *(CamV3 *)d;
                        }
                        c++;
                    } while (c < 4);
                    // original game bug, kept to match: if all four frames are 1000 or more away, best was never
                    // set in this call and the stale (or, on the first pass, unset) vector is applied.
                    if (0.17f < bestLen) {
                        f32 k = scaled / bestLen;
                        D_mission_overlay_8010B6E0[idx].unk00[0] += best[0] * k;
                        D_mission_overlay_8010B6E0[idx].unk00[1] += best[1] * k;
                        D_mission_overlay_8010B6E0[idx].unk00[2] += best[2] * k;
                    }
                }
                i++;
            } while (i < st->unk02);
        }
        i = 1;
        computeTrackedObjectWorldAnchor(st);
        flag = 0;
        break;
    case 4:
        i = 0;
        if (st->unk02 != 0) {
            do {
                idx = st->unk01 - i;
                if (idx < 0) {
                    idx += 60;
                }
                if (D_mission_overlay_8010B6E0[idx].unkF4 != 0) {
                    struct D_mission_overlay_8010B6E0_type *cur = &D_mission_overlay_8010B6E0[idx];
                    cur->unk00[1] += cur->unk0C * dt;
                    cur->unk0C += dt * 0.22f;
                    w = wrapAngleToCyclicRange(cur->unk00[0], cur->unk00[2], D_main_bss_80138058, 0);
                    if (w < cur->unk00[1]) {
                        D_mission_overlay_8010B6E0[idx].unk00[1] = w;
                        D_mission_overlay_8010B6E0[idx].unkF5 = 1;
                    }
                }
                i++;
            } while (i < st->unk02);
        }
        st->unk44[1] += *(f32 *)&st->unk4C * dt;
        *(f32 *)&st->unk4C += dt * 0.22f;
        w = wrapAngleToCyclicRange(st->unk44[0], st->unk44[2], D_main_bss_80138058, 0);
        if (w < st->unk44[1]) {
            st->unk44[1] = w;
        }
        i = 0;
        flag = 1;
        break;
    default:
        return;
    }
    anyUnset = 0;
    for (; i < st->unk02; i++) {
        idx = st->unk01 - i;
        if (idx < 0) {
            idx += 60;
        }
        if (D_mission_overlay_8010B6E0[idx].unkF4 != 0) {
            if (i != 0) {
                j = st->unk01 - (i - 1);
                if (j < 0) {
                    j += 60;
                }
                d[0] = D_mission_overlay_8010B6E0[j].unk00[0] - D_mission_overlay_8010B6E0[idx].unk00[0];
                d[1] = D_mission_overlay_8010B6E0[j].unk00[1] - D_mission_overlay_8010B6E0[idx].unk00[1];
                d[2] = D_mission_overlay_8010B6E0[j].unk00[2] - D_mission_overlay_8010B6E0[idx].unk00[2];
            } else {
                d[0] = st->unk44[0] - D_mission_overlay_8010B6E0[idx].unk00[0];
                d[1] = st->unk44[1] - D_mission_overlay_8010B6E0[idx].unk00[1];
                d[2] = st->unk44[2] - D_mission_overlay_8010B6E0[idx].unk00[2];
            }
            anyUnset |= D_mission_overlay_8010B6E0[idx].unkF5 == 0;
            len = normalize_vector(d);
            buildTrackedPointMatrix(d, D_mission_overlay_8010B6E0[idx].unk00, len, &D_mission_overlay_8010B6E0[idx]);
        }
    }
    if (anyUnset == 0 && flag != 0) {
        st->unk00 = 0;
    }
}

void submitCameraTrackedObjectToRender(s32 *arg0) {
    Mat4x3 m;
    Vec3f d;
    Vec3f pos;
    f32 f;
    s32 i;
    struct D_mission_overlay_8010B6E0_type *inst;
    s32 idx;
    struct D_mission_overlay_8010B6E8_type *st = &D_mission_overlay_8010B6E8;

    if (st->unk00 != 0 && st->unk02 != 0) {
        i = 0;
        do {
            idx = st->unk01 - i;
            if (idx < 0) {
                idx += 60;
            }
            if (D_mission_overlay_8010B6E0[idx].unkF4 != 0) {
                struct UnkEffectObject *cam;
                inst = &D_mission_overlay_8010B6E0[idx];
                cam = D_main_bss_80138D18[0].camera;
                d[0] = inst->unk00[0] - cam->unk10.f[0];
                d[1] = inst->unk00[1] - cam->unk10.f[1];
                d[2] = inst->unk00[2] - cam->unk10.f[2];
                f = (vec3Length(d) - 1.2f) * 6.2f;
                if (f < 1.0f) {
                    f = 1.0f;
                } else if (15.0f < f) {
                    f = 15.0f;
                }
                pos[0] = inst->unk00[0] + inst->unk10[2][0] * 0.165f;
                pos[1] = inst->unk00[1] + inst->unk10[2][1] * 0.165f;
                pos[2] = inst->unk00[2] + inst->unk10[2][2] * 0.165f;
                initVec4TripletFromArgs(m, f, f, 1.0f);
                /* the destination is the matrix at 0x28 inside the mesh instance unk40 */
                mat3x4Multiply(inst->unk10, m, (f32 (*)[3])((u8 *)inst + 0x68));
                addNpcToVisibilityBucket(*(struct UnkRenderCtx **)arg0, &inst->unk40, pos, 0.33f);
            }
            i++;
        } while (i < st->unk02);
    }
}

/* Bug in the original: idx ($s1) is only written when a point is closer than 1000. With all four points that
 * far away and maxDist >= 1000 the game compares and stores the caller's $s1. The only caller passes 3.2f, so
 * the game returns before reading it. This version leaves it unset too. i is also reused for the expected next point. */
s32 emitEffectParticlesAlongPath(f32 *origin, u8 *state, f32 *pts, f32 maxDist, u8 *lapCount) {
    Vec3f d;
    f32 best = 1000.0f;
    f32 len;
    u8 i;
    u8 idx; /* original game bug, kept to match: unset if all four points are 1000 or more away */

    for (i = 0; i < 4; i++) {
        d[0] = pts[i * 12] - origin[0];
        d[1] = pts[i * 12 + 1] - origin[1];
        d[2] = pts[i * 12 + 2] - origin[2];
        len = vec3Length(d);
        if (len < best) {
            best = len;
            idx = i;
        }
    }

    if (maxDist < best) {
        return 0;
    }
    if (idx == state[1]) {
        return 1;
    }
    switch (state[0]) {
        case 0:
            if (state[1] != 3) i = state[1] + 1; else i = 0;
            if (idx == i) {
                state[1] = idx;
                state[0] = 1;
                return 1;
            }
            if (state[1] != 0) i = state[1] - 1; else i = 3;
            if (idx != i) {
                return 0;
            }
            state[1] = idx;
            state[0] = 2;
            return 1;

        case 1:
            if (state[1] != 3) i = state[1] + 1; else i = 0;
            if (idx != i) {
                return 0;
            }
            if (idx == 0) {
                (*lapCount)++;
            }
            state[1] = i;
            return 1;

        case 2:
            if (state[1] != 0) i = state[1] - 1; else i = 3;
            if (idx != i) {
                return 0;
            }
            if (idx == 3) {
                (*lapCount)++;
            }
            state[1] = i;
            return 1;

        default:
            return 0;
    }
}

extern char D_mission_overlay_800A53E0[];
extern u8 D_mission_overlay_800A53F8[];
extern s32 D_mission_overlay_8010B738;

void loadEffectModelInstancePool(void) {
    struct object_entry *obj;
    u32 i;

    D_mission_overlay_8010B6E0 = rs_malloc(0x3A20, 0);
    load_hmt_and_hob(D_mission_overlay_800A53E0, 0, 0, 0);
    obj = getHobObjectByName(D_mission_overlay_800A53F8);
    for (i = 0; i < 0x3C; i++) {
        createMeshInstanceFromSource(obj, &D_mission_overlay_8010B6E0[i].unk40);
    }
    if (!(D_main_bss_80130B50 & 1)) {
        applyFlagsToMeshTreeOrList(&D_mission_overlay_8010B6E0->unk40, NULL, 0x30000000, 0);
    }
    D_mission_overlay_8010B738 = 0;
}

void resetEffectSequenceState(void) {
    D_mission_overlay_8010B6E8.unk00 = 0;
}

void freeEffectModelInstancePool(void) {
    s32 var_s0;
    u32 var_s1;

    for (var_s1 = 0; var_s1 < 0x3C; var_s1++) {
        releaseMeshAsset(&D_mission_overlay_8010B6E0[var_s1].unk40);
    }
    rs_free(D_mission_overlay_8010B6E0);
}

extern s32 D_mission_overlay_8010B738;

s32 getEffectModelPoolHandle(void) {
    return D_mission_overlay_8010B738;
}

typedef struct CameraXform12 { s32 m[12]; } CameraXform12;
typedef struct CameraVec3 { f32 x, y, z; } CameraVec3;
void beginCameraViewTransition(CameraXform12 *xf, CameraVec3 *target, u8 *flags) {
    u8 *s = (u8 *)&D_mission_overlay_8010B6E8;

    if (target != NULL) {
        *(CameraVec3 *)(s + 0x34) = *target;
        s[3] = 1;
    } else {
        s[3] = 0;
    }
    s[0] = 1;
    *(CameraXform12 *)(s + 4) = *xf;
    s[1] = 0;
    s[2] = 0;
    flags[0] = 0;
    flags[1] = 0;
    *(s32 *)(s + 0x50) += 1;
}

void requestCameraSnapToTrackedAnchor(void) {
    D_mission_overlay_8010B6E8.unk00 = 4;
    computeTrackedObjectWorldAnchor(&D_mission_overlay_8010B6E8);
    D_mission_overlay_8010B6E8.unk4C = 0;
}

void beginCameraTrackedTransition(void) {
    D_mission_overlay_8010B6E8.unk00 = 3;
    computeTrackedObjectWorldAnchor(&D_mission_overlay_8010B6E8);
    D_mission_overlay_8010B6E8.unk4C = 0;
}

void advanceCameraTransitionOnCue(s32 arg0) {
    if ((D_mission_overlay_8010B6E8.unk00 == 3) && (D_mission_overlay_8010B6E8.unk50 == arg0)) {
        D_mission_overlay_8010B6E8.unk00 = 4;
    }
}

u8 isCameraTransitionIdle(void) {
    return ((D_mission_overlay_8010B6E8.unk00 == 0) || (D_mission_overlay_8010B6E8.unk00 == 4));
}

INCLUDE_ASM("asm/nonmatchings/mission_overlay/cinematic_camera", fake_func_800AE3E4);
