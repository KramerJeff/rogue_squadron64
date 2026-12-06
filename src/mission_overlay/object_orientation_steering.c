#include "common.h"

#include "PR/ultratypes.h"
#include "common_types.h"
#include "player.h"

#include "main/192E0.h"
#include "main/math_vec_trig.h"
#include "main/npc_slots.h"
#include "main/mesh_objects.h"
#include "main/matrix_frame_math.h"
#include "main/object_collision.h"
#include "main/craft_npc_spawning.h"
#include "main/bss_80139020.h"
#include "mission_overlay/player_craft_physics.h"

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/object_orientation_steering", D_mission_overlay_800A9430);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/object_orientation_steering", D_mission_overlay_800A9434);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/object_orientation_steering", D_mission_overlay_800A9438);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/object_orientation_steering", D_mission_overlay_800A943C);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/object_orientation_steering", D_mission_overlay_800A9440);

// One probe point: a position followed by three more vectors, the same 0x30-byte layout as
// inner_player_struct from posX to unk030 (lookupHmtTextureByName fills the same shape).
struct ProbeFrame {
    f32 pos[3]; /* 0x00 */
    f32 fwd[3]; /* 0x0C */
    f32 up[3];  /* 0x18 */
    f32 vel[3]; /* 0x24 */
};

// One recorded hit: type 0 = NPC segment object, 1 = terrain; idx = probe index.
struct ProbeHit {
    u8 type;                    /* 0x00 */
    u8 idx;                     /* 0x01 */
    u16 npc;                    /* 0x02 */
    struct SegmentSphereHit hit; /* 0x04 */
}; // size 0x2C

struct ProbeQueryMsg {
    u16 unk0;
    s16 type;
};

struct ProbeOwnerMsg {
    u16 owner;
    u8 flag;
};

struct ProbeDamageMsg {
    u16 unk0;
    u16 unk2;
    u16 unk4;
    u16 unk6;
    void *hit;
};

extern struct {
    u8 pad0[4];
    u16 unk4;
} *D_main_bss_80138D1C;
extern struct {
    Mat4x3 m;
    u8 pad30[0x2A0 - 0x30];
} D_main_bss_8013800C[];
extern u8 D_main_bss_80138058[];
extern u16 D_mission_overlay_8010B4EC[];
extern u8 *D_mission_overlay_8010B4F0[];

s32 sampleTerrainAtNpcPosition(f32 *, f32 *, void *, f32 *);
f32 wrapAngleToCyclicRange(f32, f32, void *, f32 *);
static inline f32 fabsfAsm(f32 x) { f32 r; __asm__ volatile("abs.s %0,%1" : "=f"(r) : "f"(x)); return r; }

static inline u16 findProbeNpcHit(u16 chain, u16 self, struct Struct3f *p, f32 *d, struct SegmentSphereHit *hit) {
    struct findActiveNpcInSlotChain_arg1 it;
    // original game bug, kept to match: a type-20 building answers this 4-byte query with an s32 health at +4,
    // past q, into a stack word nothing reads
    struct ProbeQueryMsg q;
    struct D_80130BB8_type *ctx;
    u16 idx;

    for (idx = findActiveNpcInSlotChain(chain, &it); idx != 0xFFFF; idx = revalidateNpcSlotIterator(&it)) {
        if (self != idx) {
            ctx = getNpcContextByIndex(idx);
            if (ctx->unk0C != 0) {
                q.type = -1;
                slotDispatcherIter(idx, 0xB, (UNIDENTIFIED_TYPE *)&q);
                if (q.type < 0x1000 &&
                    findSegmentObjectSphereHit((struct D_main_bss_801394E8_type *)ctx->unk0C, p, d, hit)) {
                    return idx;
                }
            }
        }
    }
    return 0xFFFF;
}

u8 stepObjectOrientationTowardTarget(struct inner_player_struct *self, f32 dt, f32 *pitch, f32 *yaw, f32 *roll,
                                     u8 *hitType) {
    f32 delta[3];
    f32 axis[3];
    f32 tmp[3];
    f32 dir[3];
    f32 right[3];
    f32 off[3];
    struct ProbeFrame probes[6];
    struct ProbeHit hits[12];
    struct PlayerMtx saved;
    Mat4x3 rot;
    Vec4f q;
    struct SegmentSphereHit gnd;
    struct SegmentSphereHit hitTmp;
    u32 best;
    u32 iter;
    u8 ret;
    struct PlayerMtx *mtx;
    u32 i;
    u32 j;
    u32 count;
    u16 found;
    f32 side;
    f32 ang;
    f32 h;
    struct ProbeHit *rec;
    struct ProbeHit *dn;

    ret = 0;
    if (dt != 0.0f) {
        delta[0] = self->frame.v.vel[0] * dt;
        delta[1] = self->frame.v.vel[1] * dt;
        delta[2] = self->frame.v.vel[2] * dt;
        if (delta[0] != 0.0f || delta[1] != 0.0f || delta[2] != 0.0f) {
            iter = 0;
            mtx = (struct PlayerMtx *)&D_main_bss_8013800C[self->unk0B8];
        again: // a goto loop, not do/while: a real loop hoists 0.0f into a saved register
            probes[0] = *(struct ProbeFrame *)&self->frame;
            for (i = 1; i < 6; i++) {
                lookupHmtTextureByName(self->object, D_mission_overlay_8010B4F0[i - 1], 0, probes[i].pos, NULL, 0);
            }
            if (D_main_bss_80138D1C->unk4 == 3) {
                switch (self->unk0B4) {
                    case 0:
                        off[0] = off[2] = 0.0f;
                        off[1] = -8.2f;
                        break;
                    case 3:
                        off[0] = off[2] = 0.0f;
                        off[1] = -1.0f;
                        break;
                    default:
                        off[0] = off[1] = off[2] = 0.0f;
                        break;
                }
                vec3Cross(right, probes[5].up, probes[5].fwd);
                probes[5].pos[0] += right[0] * off[0] + probes[5].up[0] * off[1] + probes[5].fwd[0] * off[2];
                probes[5].pos[1] += right[1] * off[0] + probes[5].up[1] * off[1] + probes[5].fwd[1] * off[2];
                probes[5].pos[2] += right[2] * off[0] + probes[5].up[2] * off[1] + probes[5].fwd[2] * off[2];
            }
            count = 0;
            for (i = 0; i < 6; i++) {
                for (j = 0; D_mission_overlay_8010B4EC[j] != 0xFFFF; j++) {
                    found = findProbeNpcHit(D_main_bss_80139560[D_mission_overlay_8010B4EC[j]], self->unk0B6,
                                            (struct Struct3f *)probes[i].pos, delta, &hitTmp);
                    if (found != 0xFFFF) {
                        break;
                    }
                }
                if (D_mission_overlay_8010B4EC[j] != 0xFFFF) {
                    hits[count].npc = found;
                    hits[count].hit = hitTmp;
                    hits[count].type = 0;
                    hits[count].idx = i;
                    count++;
                }
            }
            for (i = 0; i < 6; i++) {
                if (sampleTerrainAtNpcPosition(probes[i].pos, delta, D_main_bss_80138058,
                                               (f32 *)&hits[count].hit)) {
                    hits[count].type = 1;
                    hits[count].idx = i;
                    count++;
                }
            }
            if (count == 0) {
                goto ground;
            }
            best = 0;
            for (j = 1; j < count; j++) {
                if (hits[best].hit.t > hits[j].hit.t) { // this operand order puts hits[j] in f0 as the target does
                    best = j;
                }
            }
            switch (hits[best].idx) {
                case 3:
                    buildRotationMatrixSlot1(rot, dt * 120.0f);
                    *yaw -= dt * 120.0f;
                    if (self->unk0CC[3] > 0.0f) {
                        self->unk0CC[3] = 0.0f;
                    }
                    break;
                case 4:
                    buildRotationMatrixSlot1(rot, dt * -120.0f);
                    *yaw += dt * 120.0f;
                    if (self->unk0CC[3] < 0.0f) {
                        self->unk0CC[3] = 0.0f;
                    }
                    break;
                case 1:
                    if (hits[best].type == 1) {
                        goto snap;
                    }
                    buildRotationMatrixSlot0(rot, dt * -180.0f);
                    *pitch += dt * 180.0f;
                    if (self->unk0CC[4] < 0.0f) {
                        self->unk0CC[4] = 0.0f;
                    }
                    break;
                case 2:
                    if (hits[best].type == 1) {
                        goto snap;
                    }
                    buildRotationMatrixSlot0(rot, dt * 180.0f);
                    *pitch -= dt * 180.0f;
                    if (self->unk0CC[4] > 0.0f) {
                        self->unk0CC[4] = 0.0f;
                    }
                    break;
                case 0:
                case 5:
                    rec = &hits[best];
                    side = sinfApprox(vec3Dot(self->frame.v.up, rec->hit.delta)) * 57.295776f;
                    ang = constMinusSinfApprox(vec3Dot(self->frame.v.fwd, rec->hit.delta)) * 57.295776f;
                    if (fabsfAsm(side) < 15.0f) {
                        if (ang < 90.0f) {
                            switch (rec->type) {
                                case 0:
                                    if (rec->hit.unk20 < 0.7f) {
                                        goto steep;
                                    }
                                case 1:
                                    ret = 2;
                                    *(struct Struct3f *)self->frame.v.pos = hits[best].hit.pos;
                                    self->frame.v.vel[0] = self->frame.v.vel[1] = self->frame.v.vel[2] = 0.0f;
                                    self->unk0CC[7] = 0.0f;
                                    goto done;
                            }
                        }
                        clearVec4QuadStruct(rot);
                        break;
                    }
                steep:
                    if (ang > 90.0f) {
                        if (hits[best].type == 1) {
                            goto snap;
                        }
                        buildRotationMatrixSlot0(rot, dt * -180.0f);
                        *pitch += dt * 180.0f;
                        if (self->unk0CC[4] < 0.0f) {
                            self->unk0CC[4] = 0.0f;
                        }
                    } else if (hits[best].type == 1) {
                    snap:
                        if (hits[best].idx == 0) {
                            *(struct Struct3f *)self->frame.v.pos = hits[best].hit.pos;
                            if (ang < 90.0f) {
                                vec3Cross(tmp, self->frame.v.up, hits[best].hit.delta);
                                quatFromAxisAngleSafe(q, tmp, (90.0f - ang) * 1.25f);
                                *(struct Struct3f *)tmp = *(struct Struct3f *)self->frame.v.fwd;
                                rotateVec3ByQuat(q, tmp, self->frame.v.fwd);
                                *(struct Struct3f *)tmp = *(struct Struct3f *)self->frame.v.up;
                                rotateVec3ByQuat(q, tmp, self->frame.v.up);
                            }
                        }
                        buildRotationMatrixSlot0(rot, dt * 180.0f);
                        *pitch -= dt * 180.0f;
                        if (self->unk0CC[4] > 0.0f) {
                            self->unk0CC[4] = 0.0f;
                        }
                    } else {
                        buildRotationMatrixSlot0(rot, dt * 180.0f);
                        *pitch -= dt * 180.0f;
                        if (self->unk0CC[4] > 0.0f) {
                            self->unk0CC[4] = 0.0f;
                        }
                    }
                    break;
            }
            saved = *mtx;
            mat3x4Multiply(saved.m, rot, mtx->m);
            extractOrthonormalFrameFromStruct(self->frame.m, mtx->m);
            delta[0] = (self->frame.v.vel[0] = self->frame.v.fwd[0] * self->unk0CC[7]) * dt;
            delta[1] = (self->frame.v.vel[1] = self->frame.v.fwd[1] * self->unk0CC[7]) * dt;
            delta[2] = (self->frame.v.vel[2] = self->frame.v.fwd[2] * self->unk0CC[7]) * dt;
            ret = 1;
            if (++iter < 5) {
                goto again;
            }
        }
    ground:
        h = wrapAngleToCyclicRange(self->frame.v.pos[0] + delta[0], self->frame.v.pos[2] + delta[2], D_main_bss_80138058, (f32 *)&gnd);
        if (h < getWeaponChargeLevel()) {
            h = getWeaponChargeLevel();
        }
        if (h < self->frame.v.pos[1] + delta[1]) {
            tmp[0] = self->frame.v.pos[0] + delta[0] - gnd.delta[0] * 0.02f;
            tmp[1] = h - gnd.delta[1] * 0.02f;
            tmp[2] = self->frame.v.pos[2] + delta[2] - gnd.delta[2] * 0.02f;
            dir[0] = tmp[0] - self->frame.v.pos[0];
            dir[1] = tmp[1] - self->frame.v.pos[1];
            dir[2] = tmp[2] - self->frame.v.pos[2];
            normalize_vector(dir);
            *(struct Struct3f *)self->frame.v.pos = *(struct Struct3f *)tmp;
            ang = constMinusSinfApprox(vec3Dot(self->frame.v.fwd, dir)) * 57.295776f;
            vec3Cross(axis, self->frame.v.fwd, dir);
            quatFromAxisAngleSafe(q, axis, ang);
            *(struct Struct3f *)tmp = *(struct Struct3f *)self->frame.v.fwd;
            rotateVec3ByQuat(q, tmp, self->frame.v.fwd);
            *(struct Struct3f *)tmp = *(struct Struct3f *)self->frame.v.up;
            rotateVec3ByQuat(q, tmp, self->frame.v.up);
            self->frame.v.vel[0] = self->frame.v.fwd[0] * self->unk0CC[7];
            self->frame.v.vel[1] = self->frame.v.fwd[1] * self->unk0CC[7];
            self->frame.v.vel[2] = self->frame.v.fwd[2] * self->unk0CC[7];
        }
    done:
        if (ret != 0) {
            dn = &hits[best];
            if ((*hitType = dn->type) == 0) {
                struct ProbeOwnerMsg om;
                struct ProbeDamageMsg dm;
                f32 f;

                om.owner = getPlayerField2(0);
                om.flag = 0;
                slotDispatcherIter(dn->npc, 6, (UNIDENTIFIED_TYPE *)&om);
                if (om.flag == 0) {
                    f = (5.0f - dn->hit.unk20) * 8.0f;
                    f = (f < 6.0f) ? 6.0f : (f > 40.0f) ? 40.0f : f;
                    dm.unk0 = 0xFFFF;
                    dm.unk2 = 0xFFFF;
                    dm.unk4 = 0;
                    if (ret != 2) {
                        dm.unk6 = f;
                    } else {
                        dm.unk6 = 500;
                    }
                    dm.hit = NULL;
                    slotDispatcherIter(hits[best].npc, 5, (UNIDENTIFIED_TYPE *)&dm);
                }
            }
        }
        mat34CrossRowsAndCopyPos(D_main_bss_8013800C[self->unk0B8].m, self->frame.m, 1.0f);
    }
    return ret;
}

// Garbage words in the rodata alignment padding after the last literal (2^31 for the float to u16 conversion).
__asm__(".section .rodata\n"
        ".word 0x240300FF\n"
        ".word 0xA0430034\n"
        ".section .text\n");
