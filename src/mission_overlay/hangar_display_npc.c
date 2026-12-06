#include "common.h"

#include "PR/ultratypes.h"

#include "player.h"
#include "main/192E0.h"
#include "main/math_vec_trig.h"
#include "main/npc_slots.h"
#include "mission_overlay/hangar_display_npc.h"
#include "mission_overlay/hud_and_pause_menu.h"
#include "main/main_heap.h"
#include "main/craft_npc_spawning.h"
#include "main/mesh_objects.h"
#include "mission_overlay/vector_angle_helpers.h"
#include "mission_overlay/hud_targeting.h"
#include "controller_settings.h"
#include "game_settings.h"
#include "PR/os_cont.h"

void *findNamedEntryInCurrentObject(char *arg0);

struct HangarDisplayItem {
    char *name;
    u8 type;
};

struct HangarDisplayElement {
    u8 pad00[0x48];
};

struct HangarDisplayState {
    u8 pad00[0x18];
    struct HangarDisplayElement elements[6]; /* 0x18 */
    f32 timers[6];                           /* 0x1C8 */
    u8 count;                                /* 0x1E0 */
    u8 phase[6];                             /* 0x1E1 */
};

extern struct HangarDisplayItem *D_mission_overlay_8010A420[];
extern f32 D_mission_overlay_8010A204[][4];

void initHangarDisplayItemTimers(struct HangarDisplayState *state, u8 idx) {
    u8 i;
    void *entry;

    if (D_mission_overlay_8010A420[idx] != NULL) {
        state->count = 0;
        for (i = 0; D_mission_overlay_8010A420[idx][i].name != NULL; i++) {
            entry = findNamedEntryInCurrentObject(D_mission_overlay_8010A420[idx][i].name);
            if (entry != NULL) {
                findHudElementExtremes(&state->elements[state->count], entry, 1);
                state->timers[state->count] = D_mission_overlay_8010A204[D_mission_overlay_8010A420[idx][state->count].type][0];
                state->phase[state->count] = 0;
                state->count++;
            }
        }
    }
}

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/hangar_display_npc", D_mission_overlay_800A6880);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/hangar_display_npc", D_mission_overlay_800A688C);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/hangar_display_npc", D_mission_overlay_800A6894);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/hangar_display_npc", D_mission_overlay_800A689C);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/hangar_display_npc", D_mission_overlay_800A68A4);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/hangar_display_npc", D_mission_overlay_800A68AC);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/hangar_display_npc", D_mission_overlay_800A68B4);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/hangar_display_npc", D_mission_overlay_800A68BC);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/hangar_display_npc", D_mission_overlay_800A68C4);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/hangar_display_npc", D_mission_overlay_800A68CC);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/hangar_display_npc", D_mission_overlay_800A68D4);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/hangar_display_npc", D_mission_overlay_800A68DC);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/hangar_display_npc", D_mission_overlay_800A68E4);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/hangar_display_npc", D_mission_overlay_800A68EC);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/hangar_display_npc", D_mission_overlay_800A68F4);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/hangar_display_npc", D_mission_overlay_800A68FC);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/hangar_display_npc", D_mission_overlay_800A6904);

extern struct rgba D_mission_overlay_8010A414;
extern struct rgba D_mission_overlay_8010A418;
extern struct rgba D_mission_overlay_8010A41C;
extern u8 *D_main_bss_80130C08;

void tickHangarDisplayItemAnimations(struct HangarDisplayState *state, u8 idx, f32 dt) {
    u8 i;
    f32 t;
    u8 alpha;
    struct rgba *color;

    if (D_mission_overlay_8010A420[idx] != NULL && state->count != 0) {
        i = 0;
        do {
            state->timers[i] -= dt;
            if (state->timers[i] <= 0.0f) {
                state->phase[i] = (state->phase[i] + 1) & 3;
                state->timers[i] = D_mission_overlay_8010A204[D_mission_overlay_8010A420[idx][i].type][state->phase[i]];
            }
            t = state->timers[i] / D_mission_overlay_8010A204[D_mission_overlay_8010A420[idx][i].type][state->phase[i]];
            switch (state->phase[i]) {
            case 0:
                alpha = 0;
                break;
            case 1:
                alpha = (1.0f - t) * 255.0f;
                break;
            case 2:
                alpha = 255;
                break;
            case 3:
                alpha = t * 255;
                break;
            }
            // No default, as in the original: color is left unset if name[5] is not 'r', 'g' or 'w'. The hangar
            // item names are expected to always have one of these (not yet checked against the data). alpha is
            // always set, since phase is masked to 0-3.
            switch (D_mission_overlay_8010A420[idx][i].name[5]) {
            case 'r':
                color = &D_mission_overlay_8010A41C;
                break;
            case 'g':
                color = &D_mission_overlay_8010A418;
                break;
            case 'w':
                color = &D_mission_overlay_8010A414;
                break;
            }
            color->a = alpha;
            if (state->phase[i] == 0) {
                setRenderObjectTargetOrClear((void *)&state->elements[i], 0xFFFF, color);
            } else {
                setRenderObjectTargetOrClear((void *)&state->elements[i], *(u16 *)(D_main_bss_80130C08 + 0x24), color);
            }
            i++;
        } while (i < state->count);
    }
}

void *walkMeshdef0List(char *);
struct UnkMat4x3Copy {
    f32 m[4][3];
};

struct UnkCurrentObject {
    u8 pad00[0x28];
    struct UnkMat4x3Copy unk28;
};

extern struct UnkCurrentObject **D_mission_overlay_8010C090;

struct HangarNode {
    struct HangarNode *next;
    struct HangarNode *prev;
};

struct HangarMesh {
    u8 pad00[0xC];
    struct HangarNode node; /* 0x0C */
};

struct HangarNpc {
    struct UnkCurrentObject *obj; /* 0x00 */
    s32 player;                   /* 0x04 */
    f32 unk08;
    f32 unk0C;
    f32 unk10;
    f32 timer;                    /* 0x14 */
    u8 pad18[0x1E8 - 0x18];
};

struct HangarMsg {
    f32 dt;                  /* 0x00 */
    u8 pad04[0xC - 4];
    struct HangarNode **head; /* 0x0C */
};

struct HangarPlayerView {
    u8 pad00[0x58];
    f32 unk58;
    f32 unk5C;
    f32 unk60;
    f32 unk64;
    f32 unk68;
    f32 unk6C;
    u8 pad70[0x5D0 - 0x70];
};

struct HangarPlayerMtx {
    Mat4x3 m;
    u8 pad30[0x2A0 - 0x30];
};

extern struct HangarPlayerMtx D_main_bss_8013800C[];
extern struct HangarPlayerView D_main_bss_80138268[];
extern OSContPad D_main_bss_80130B88[];
extern u16 D_main_bss_80139560[];
extern union ControllerSettings D_mission_overlay_8010BE18[4];
extern f32 D_mission_overlay_8010BDD8[4][2];
extern char *D_mission_overlay_8010A0FC[];
extern f32 D_mission_overlay_8010A090[][3];
extern f32 D_mission_overlay_8010A120[];
extern f32 D_mission_overlay_8010A1B0[];
extern f32 D_mission_overlay_8010A1D4[];
extern f32 D_mission_overlay_8010A200;
extern f32 D_mission_overlay_8010A1F8;
extern f32 D_mission_overlay_8010A1FC;

struct HangarCamSlot {
    u8 pad00[4];
    struct HangarCamInfo *info;
    u8 pad08[0x144 - 8];
};
struct HangarCamInfo {
    u8 pad00[4];
    u16 type;
};
extern struct HangarCamSlot D_main_bss_80138D18[];

static inline f32 fabsfAsm(f32 x) { f32 r; __asm__ volatile("abs.s %0,%1" : "=f"(r) : "f"(x)); return r; }

s32 hangarVehicleDisplayNpcHandler(struct D_80130BB8_type *arg0, u16 arg1, void *arg2) {
    struct HangarNpc *npc = (struct HangarNpc *)arg0->unk04;
    struct HangarMsg *msg = arg2;
    struct HangarMsg *msg4;
    struct HangarNode *node;
    Vec3f v10;
    Vec3f v20;
    Vec3f v30;
    Mat4x3 mtx;
    Mat4x3 scale;
    f32 fs;
    s32 id;
    s32 p;

    switch (arg1) {
    case 1:
        npc = rs_malloc(0x1E8, 0);
        arg0->unk04 = (void *)npc;
        npc->player = (s32)*(f32 *)arg2;
        npc->obj = walkMeshdef0List(D_mission_overlay_8010A0FC[getPlayerVehicleId(npc->player)]);
        clearVec4QuadStruct(npc->obj->unk28.m);
        popNpcSlotFromTail(D_main_bss_80139560[10], arg0);
        applyFlagsToMeshTreeOrList((void *)npc->obj, 0, 0x10008, 0);
        npc->timer = 0.0f;
        D_mission_overlay_8010C090 = (struct UnkCurrentObject **)npc;
        npc->unk08 = 0.0f;
        npc->unk0C = 0.0f;
        npc->unk10 = 0.0f;
        D_mission_overlay_8010A200 = npc->timer;
        clearVec4QuadStruct(npc->obj->unk28.m);
        initHangarDisplayItemTimers((struct HangarDisplayState *)npc, getPlayerVehicleId(npc->player));
        break;
    case 2:
        releaseMeshAsset((void *)npc->obj);
        break;
    case 3:
        D_mission_overlay_8010A200 = npc->timer;
        fs = D_mission_overlay_8010A120[getPlayerVehicleId(npc->player)];
        scaleVec3ByScalar(v10, fs, D_mission_overlay_8010A090[getPlayerVehicleId(npc->player)]);
        *(struct UnkMat4x3Copy *)mtx = *(struct UnkMat4x3Copy *)D_main_bss_8013800C[npc->player].m;
        id = getPlayerVehicleId(npc->player);
        if (id != 1) {
            if (id == 5) {
                v20[0] = v10[0];
                v20[1] = 0.0f;
                v20[2] = 0.0f;
                transformVec3ByMat34(mtx, v20, v30);
                mtx[3][0] = v30[0];
                mtx[3][1] = v30[1];
                mtx[3][2] = v30[2];
            }
        }
        p = npc->player;
        if (gPlayers[p].inner.unk180.flags & 1) {
            if (!(D_main_bss_80130B88[p].button & D_mission_overlay_8010BE18[p].asStruct.roll) &&
                !(D_main_bss_80130B88[p].button & D_mission_overlay_8010BE18[p].asStruct.look_around) &&
                fabsfAsm(D_mission_overlay_8010BDD8[p][0]) > 0.1f) {
                if (fabsfAsm(npc->unk08) < 0.024999999f) {
                    npc->unk08 += D_mission_overlay_8010BDD8[p][0] * -0.005f;
                    if (fabsfAsm(npc->unk08) > 0.024999999f) {
                        npc->unk08 = (npc->unk08 > 0.0f) ? 0.024999999f : -0.024999999f;
                    }
                }
                npc->unk0C += D_mission_overlay_8010BDD8[npc->player][1] * 0.005f;
                if (fabsfAsm(npc->unk0C) > 0.015f) {
                    npc->unk0C = (npc->unk0C > 0.0f) ? 0.015f : -0.015f;
                }
            }
            npc->unk10 = D_mission_overlay_8010BDD8[npc->player][1] * 0.005f;
            if (npc->unk08 > 0.0f) {
                npc->unk08 -= 0.00125f;
                if (npc->unk08 < 0.0f) {
                    npc->unk08 = 0.0f;
                }
            } else {
                npc->unk08 += 0.00125f;
                if (npc->unk08 > 0.0f) {
                    npc->unk08 = 0.0f;
                }
            }
            if (npc->unk0C > 0.0f) {
                npc->unk0C -= 0.00125f;
                if (npc->unk0C < 0.0f) {
                    npc->unk0C = 0.0f;
                }
            } else {
                npc->unk0C += 0.00125f;
                if (npc->unk0C > 0.0f) {
                    npc->unk0C = 0.0f;
                }
            }
            npc->timer -= msg->dt;
            if (npc->timer < 0.0f) {
                npc->timer = 0.0f;
            }
        } else {
            npc->timer = 0.0f;
        }
        // both arms are the same on purpose: this keeps the store ahead of the player index load, as in the original
        if (npc) {
            D_mission_overlay_8010A200 = npc->timer;
        } else {
            D_mission_overlay_8010A200 = npc->timer;
        }
        {
            struct HangarPlayerView *pv = &D_main_bss_80138268[npc->player];

            pv->unk58 = v10[0];
            pv->unk5C = pv->unk68 - v10[1];
            pv->unk60 = pv->unk6C - v10[2];
        }
        v10[0] = npc->unk08;
        v10[1] = npc->unk0C;
        v10[2] = npc->unk10;
        transformVec3ByMat34(mtx, v10, v20);
        initVec4TripletFromArgs(scale, fs, fs, fs);
        mat3x4Multiply(mtx, scale, mtx);
        mtx[3][0] = v20[0];
        mtx[3][1] = v20[1];
        mtx[3][2] = v20[2];
        npc->obj->unk28 = *(struct UnkMat4x3Copy *)mtx;
        tickHangarDisplayItemAnimations((struct HangarDisplayState *)npc, getPlayerVehicleId(npc->player), msg->dt);
        break;
    case 4:
        msg4 = arg2;
        if (D_main_bss_80138D18[npc->player].info->type == 3 &&
            (((struct GameSettings *)((u8 *)&gGameSettings + npc->player * 4))->unlockAndSettingsFlags[0] & 0x10) &&
            !(gPlayers[npc->player].inner.unk180.flags & 0x100) && npc->timer == 0.0f &&
            (!isHudSecondaryWeaponActive() || !getHudSecondaryWeponCount() || !(gPlayers[npc->player].inner.unk180.flags & 1))) {
            D_mission_overlay_8010A1FC = D_mission_overlay_8010A1D4[getPlayerVehicleId(npc->player)];
            D_mission_overlay_8010A1F8 = D_mission_overlay_8010A1B0[getPlayerVehicleId(npc->player)];
            // reading next back through a pointer taken before the store keeps the original's load order
            node = &((struct HangarMesh *)npc->obj)->node;
            ((struct HangarMesh *)npc->obj)->node.next = *msg4->head;
            if (node->next != NULL) {
                ((struct HangarMesh *)npc->obj)->node.next->prev = &((struct HangarMesh *)npc->obj)->node;
            }
            *msg4->head = &((struct HangarMesh *)npc->obj)->node;
        }
        break;
    }
    return 1;
}

void applyNpcPositionDrift(struct inner_player_struct *player, f32 *dir, f32 scale) {
    f32 *npc = (f32 *)getNpcContextByIndex(gPlayers[player->unk0B8].inner.unk28A)->unk04;

    if (vec3Dot(dir, player->frame.v.fwd) > 0.0f) {
        npc[2] -= 0.005f;
    } else {
        npc[2] += 0.005f;
    }
    if ((dir[1] > 0.0f && player->frame.v.up[1] > 0.0f) || (dir[1] < 0.0f && player->frame.v.up[1] < 0.0f)) {
        npc[3] += 0.005f;
    } else {
        npc[3] -= 0.005f;
    }
}

extern f32 D_mission_overlay_8010A1F8;
extern f32 D_mission_overlay_8010A1FC;

void getConfigFloatPair(f32 *arg0, f32 *arg1) {
    *arg0 = D_mission_overlay_8010A1F8;
    *arg1 = D_mission_overlay_8010A1FC;
}

void accumulateVectorInObjectFrame(f32 *out, f32 *local, f32 *frame) {
    Vec3f side;

    vec3Cross(side, frame + 7, frame + 4);
    out[0] = out[0] + (side[0] * local[0] + frame[7] * local[1] + frame[4] * local[2]);
    out[1] = out[1] + (side[1] * local[0] + frame[8] * local[1] + frame[5] * local[2]);
    out[2] = out[2] + (side[2] * local[0] + frame[9] * local[1] + frame[6] * local[2]);
}

extern f32 D_mission_overlay_8010A200;

f32 getConfigFloatValue(void) {
    return D_mission_overlay_8010A200;
}

void *findModelChildNodeByName(void *, char *);

void *findNamedEntryInCurrentObject(char *arg0) {
    return findModelChildNodeByName(*D_mission_overlay_8010C090, arg0);
}

void copyCurrentObjectMatrix(struct UnkMat4x3Copy *arg0) {
    *arg0 = (*D_mission_overlay_8010C090)->unk28;
}

const u32 D_mission_overlay_800A695C = 0x8FC30014;
