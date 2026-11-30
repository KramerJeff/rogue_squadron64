#include "common.h"
#include "main/3F160.h"

#include "level_objectives.h"
#include "mission_overlay/0F3E90.h"
#include "main/1D000.h"
#include "main/04030.h"
#include "mission_overlay/0F09E0.h"
#include "main/47220.h"
#include "main/08120.h"
#include "main/66660.h"
#include "main/6C310.h"
#include "main/5A750.h"

static inline f32 fabsfAsm(f32 x) { f32 r; __asm__ volatile("abs.s %0,%1" : "=f"(r) : "f"(x)); return r; }

struct UnkType1Vec3 {
    s32 v[3];
};

struct UnkType1Sub {
    struct UnkType1Vec3 unk00;
    f32 unk0C;
    f32 unk10;
    f32 unk14;
    s32 unk18;
    f32 unk1C;
    f32 unk20;
    f32 unk24;
    f32 unk28;
    f32 unk2C;
    s32 unk30;
    u8 unk34;
    u8 unk35;
    u8 pad36[2];
    f32 unk38;
    u8 pad3C[0xC];
    f32 unk48;
    u8 pad4C[0x14];
    f32 unk60;
    u8 pad64[0x18];
    f32 unk7C;
    u8 pad80[0x4C];
    f32 unkCC;
};

struct UnkType1Actor {
    u8 pad000[8];
    struct UnkType1Sub sub;
    u8 pad0D8[0x24];
    s32 unkFC;
    f32 unk100;
    u8 unk104;
    u8 unk105;
    u8 unk106;
    s32 unk108;
    f32 unk10C;
    u16 unk110;
    u8 unk112;
    u8 pad113[0x85];
    u16 unk198;
    u8 pad19A[0xA];
    u8 unk1A4;
};

struct UnkType1RampTarget {
    u8 pad00[0x24];
    f32 unk24;
};

struct UnkType1Ramp {
    u8 pad00[0x24];
    struct UnkType1RampTarget *unk24;
    u8 pad28[4];
    f32 unk2C;
    u8 pad30[0x18];
    f32 unk48;
    f32 unk4C;
    f32 unk50;
    f32 unk54;
    f32 unk58;
    f32 unk5C;
};

struct UnkScriptToken {
    s32 type;
    f32 a;
    f32 b;
    s32 strOffset;
};

struct UnkScriptTokenBlock {
    u8 pad00[0x54];
    struct UnkScriptToken tokens[8];
};

struct UnkScriptOwner {
    u8 pad000[0x1A5];
    u8 unk1A5;
};

struct UnkScriptLevelItem {
    u8 pad00[0x50];
    s32 unk50;
};

struct UnkScriptActor {
    u8 pad000[0x14];
    f32 unk14;
    u8 pad018[0xC];
    char *unk24;
    void *unk28;
    u8 pad02C[8];
    s32 unk34;
    u8 pad038[0xCC];
    f32 unk104;
};


static inline u8 getScriptObjectiveBoolean(struct UnkScriptOwner *owner, s32 idx) {
    if (idx == 0) {
        return 1;
    }
    if (idx <= 0x80) {
        return gObjectiveBooleans[idx - 1] != 0;
    }
    return returnZero_800F3258(owner, idx);
}

s32 resolveScriptedNameTokenList(struct UnkScriptOwner *arg0, struct UnkScriptActor *actor) {
    struct UnkScriptActor *arg1 = actor; // needed to match: the copy puts arg1 in s1 and str in s2
    char *str;
    char buf[0x40];
    s32 i;
    s32 idx;
    struct UnkScriptToken *tok;
    struct UnkScriptLevelItem *item;

    tok = ((struct UnkScriptTokenBlock *)arg1->unk24)->tokens;
    for (i = 0; i < 8; i++) {
        str = arg1->unk24 + tok->strOffset;
        switch (tok->type) {
            case 1:
                if ((s32)tok->a < arg1->unk34) {
                    break;
                }
                goto end;
            case 2:
                if (getScriptObjectiveBoolean(arg0, (s32)tok->a) != (s32)tok->b) {
                    break;
                }
                goto copy;
            case 3:
                idx = (s32)tok->a;
                if (idx > 0) {
                    if (gObjectiveCounts[idx - 1] < (s32)tok->b) {
                        break;
                    }
                    goto copy;
                }
                break;
            case 4:
                copyRandomPipeDelimitedField(str, buf);
                goto lookup;
            case 5:
            copy:
                copyPipeDelimitedField(str, 0, buf);
            lookup:
                arg1->unk28 = getLevelDatItemByName(buf);
                arg1->unk34 = 0;
                return 1;
            case 6:
                if ((s32)tok->a == 1) {
                    arg0->unk1A5 = 1;
                }
                return 0;
            case 7:
                copyPipeDelimitedField(str, 0, buf);
                item = getLevelDatItemByName(buf);
                arg1->unk28 = item;
                arg1->unk34 = 0;
                arg1->unk104 = tok->a;
                if (item->unk50 == 1) {
                    arg1->unk14 += 180.0f;
                }
                return 1;
            default:
                arg1->unk28 = arg1->unk24;
                return 1;
        }
        tok++;
    }
end:
    arg1->unk28 = arg1->unk24;
    return 1;
}

struct UnkVec3f {
    f32 v[3];
};

struct UnkNpcFrame {
    struct UnkVec3f pos;
    struct UnkVec3f fwd;
    struct UnkVec3f up;
    struct UnkVec3f vel;
};

void vec3Cross(Vec3f, Vec3f, Vec3f);
void orthonormalizeFrame(Mat4x3);
f32 wrapAngleToCyclicRange(f32, f32, void *, s32);
extern u8 D_main_bss_80138058[];

struct UnkVec4f {
    f32 v[4];
};

struct UnkOrientState {
    u8 pad00[0x14];
    f32 unk14;
    u8 pad18[0x30];
    f32 unk48;
    u8 pad4C[0x14];
    f32 unk60;
    f32 unk64;
    f32 unk68;
    f32 unk6C;
    f32 unk70;
    f32 unk74;
    f32 unk78;
    f32 unk7C;
    f32 unk80;
    f32 unk84;
    f32 unk88;
    f32 unk8C;
    f32 unk90;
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
    struct UnkVec4f unkBC;
    f32 unkCC;
};

f32 cosf(f32);


void computeRandomizedOrientationFrame(void *arg0, struct UnkOrientState *s, struct UnkNpcFrame *m, f32 dt) {
    struct UnkVec4f q;
    struct UnkVec3f rot;
    struct UnkVec3f off;
    struct UnkVec3f delta;
    struct UnkVec3f p;
    struct UnkVec3f axis;
    struct UnkVec4f q2;
    struct UnkVec4f q3;
    f32 target;
    f32 r;
    f32 ang;
    f32 diff;
    f32 t;

    if (s->unk60 == 0.0f && s->unk64 == 0.0f && s->unk68 == 0.0f) {
        goto reset;
    }
    if (s->unk64 != 0.0f) { // needed to match: gives the target=unk64 mov.s copy
        target = s->unk64;
    } else {
        target = s->unk60;
    }
    if (s->unk68 != target) {
        if (s->unk6C == 0.0f) {
            if (s->unk70 != 0.0f) {
                s->unk6C = fabsf(target - s->unk68) / s->unk70;
            } else {
                s->unk6C = 100000.0f;
            }
        }
        if (s->unk68 < target) {
            s->unk68 = s->unk68 + s->unk6C * dt;
            if (target - 0.01f < s->unk68) {
                s->unk68 = target;
                s->unk6C = 0.0f;
            }
        } else {
            s->unk68 = s->unk68 - s->unk6C * dt;
            if (s->unk68 < target + 0.01f) {
                s->unk68 = target;
                s->unk6C = 0.0f;
            }
        }
    }
    s->unk88 -= dt;
    if (s->unk88 <= 0.0f) {
        s->unk88 = 120.0f;
        {
            f32 x = ((f32)(rand() & 0x7F) - 64.0f) / 160.0f;
            f32 k = 0.1f; // needed to match: 0.1f loaded before the abs.s
            r = fabsfAsm(x) + k;
        }
        if (0.0f < s->unk90) {
            s->unk84 -= r;
            if (s->unk84 < 0.0f) {
                s->unk84 = 0.0f;
            }
        } else {
            s->unk84 += r;
            if (1.0f < s->unk84) {
                s->unk84 = 1.0f;
            }
        }
        s->unk8C = 0.0f;
        s->unk94 = s->unk80;
        s->unk90 = s->unk84 - s->unk94; // needed to match: re-read of unk94 orders the loads
    }
    if (s->unk80 != s->unk84) {
        s->unk8C += s->unk74 * (s->unk48 * 0.25f);
        if (1.0f <= s->unk8C) {
            s->unk88 = 0.0f;
            s->unk80 = s->unk84;
        } else {
            s->unk80 = s->unk94 + (1.0f - cosf(s->unk8C * 3.1415927f)) * 0.5f * s->unk90;
        }
    } else {
        s->unk88 = 0.0f;
    }
    s->unkA0 -= dt;
    if (s->unkA0 <= 0.0f) {
        {
            f32 k = 10.0f; // needed to match: 10.0f loaded after the 120.0f
            s->unkA0 = 120.0f;
            if (s->unkA8 < 0.0f) {
                ang = fabsf(((f32)(rand() & 0x7F) - 64.0f) / 0.3764706f) + k;
            } else {
                ang = -(fabsf(((f32)(rand() & 0x7F) - 64.0f) / 0.3764706f) + k);
            }
        }
        ang *= s->unk48 * 0.25f;
        s->unk9C = floatModulo(s->unk98 + ang + 360.0f, 360.0f);
        s->unkA4 = 0.0f;
        s->unkAC = s->unk98;
        diff = fabsfAsm(s->unk9C - s->unkAC); // needed to match: unkAC, not unk98
        if (180.0f < diff) {
            diff = 360.0f - diff;
        }
        t = floatModulo(s->unkAC + diff, 360.0f);
        if (t < s->unk9C - 1.0f || s->unk9C + 1.0f < t) {
            diff = -diff;
        }
        s->unkA8 = diff;
    }
    if (s->unk98 != s->unk9C) {
        s->unkA4 += s->unk78;
        if (1.0f <= s->unkA4) {
            s->unkA0 = 0.0f;
            s->unk98 = s->unk9C;
        } else {
            s->unk98 = s->unkAC + (1.0f - cosf(s->unkA4 * 3.1415927f)) * 0.5f * s->unkA8;
        }
    } else {
        s->unkA0 = 0.0f;
    }
    s->unk98 = floatModulo(s->unk98, 360.0f);
    off.v[0] = 0.0f;
    off.v[1] = cosf(s->unk80 * 3.1415927f) * s->unk68 * 0.25f;
    if (s->unk14 * (s->unk7C * (s->unk48 * 0.25f)) < 90.0f) {
        off.v[1] *= cosf(s->unk14 * (s->unk7C * (s->unk48 * 0.25f)) * 0.017453292f);
    } else {
        off.v[1] = 0.0f;
    }
    off.v[1] *= s->unk48 * 0.25f;
    off.v[2] = 0.0f;
    quatFromAxisAngle(q.v, m->fwd.v, -s->unk98);
    rotateVec3ByQuat(q.v, off.v, rot.v);
    m->pos.v[0] += rot.v[0];
    m->pos.v[1] += rot.v[1];
    m->pos.v[2] += rot.v[2];
    p.v[0] = m->vel.v[0] + rot.v[0];
    p.v[1] = m->vel.v[1] + rot.v[1];
    p.v[2] = m->vel.v[2] + rot.v[2];
    delta.v[0] = p.v[0] - s->unkB0;
    delta.v[1] = p.v[1] - s->unkB4;
    delta.v[2] = p.v[2] - s->unkB8;
    s->unkB0 = p.v[0];
    s->unkB4 = p.v[1];
    s->unkB8 = p.v[2];
    if (vec3Length(p.v) > 0.00001f && vec3Length(delta.v) > 0.00001f) {
        normalize_vector(p.v);
        normalize_vector(delta.v);
        vec3Cross(axis.v, delta.v, m->fwd.v);
        ang = constMinusSinfApprox(vec3Dot(p.v, m->fwd.v)) * 57.29578f;
        ang *= s->unk48 * 0.25f;
        quatFromAxisAngle(q2.v, axis.v, -ang);
        if (s->unkCC < ang) {
            slerpQuaternions(s->unkBC.v, q2.v, s->unkCC / ang, q3.v);
            q2 = q3;
        }
        s->unkBC = q2;
        rotateVec3ByQuat(q2.v, m->fwd.v, delta.v);
        m->fwd = delta;
        rotateVec3ByQuat(q2.v, m->up.v, delta.v);
        m->up = delta;
        orthonormalizeFrame((void *)m);
    }
    return;
reset:
    quatFromCardinalAxis(s->unkBC.v, 2, 0.0f);
    s->unkB0 = 0.0f;
    s->unkB4 = 0.0f;
    s->unkB8 = 0.0f;
}

union UnkWord {
    s32 i;
    f32 f;
};

struct UnkEffectCmd {
    u16 type;
    u8 pad02[0x26];
    s32 unk28;
    s32 unk2C;
    s32 unk30;
    s32 unk34;
    s32 unk38;
    s32 unk3C;
    s32 unk40;
    union UnkWord p[6];
};

struct UnkEffectEvent {
    union UnkWord u0;
    union UnkWord u4;
    union {
        f32 f;
        struct {
            u8 a;
            u8 b;
            u8 c;
            u8 d;
        } b;
    } u8_;
    f32 u0C;
    f32 u10;
    f32 u14;
    u8 kind;
};

struct UnkEffectActor {
    u8 pad000[8];
    struct UnkType1Ramp ramp;
    f32 unk68;
    u8 pad06C[0xC];
    f32 unk78;
    u8 pad07C[0x80];
    f32 unkFC;
    f32 unk100;
    u8 pad104[0xC];
    u16 unk110;
    u8 pad112[0x12];
    s32 unk124;
    void *unk128;
    u8 unk12C;
    u8 unk12D;
    u8 pad12E[0x6A];
    u16 unk198;
    u8 pad19A[0xB];
    u8 unk1A5;
    u8 unk1A6;
};

struct UnkScriptCursor {
    u8 *unk00;
    u8 pad04[0x14];
    u8 unk18;
};

extern struct UnkScriptCursor D_mission_overlay_8010C480;
struct UnkEffectIntensity;


static inline void applyRampCmd(struct UnkEffectActor *arg0, struct UnkEffectCmd *cmd) {
    struct UnkEffectCmd *c1 = cmd;
    struct UnkType1Ramp *r;

    if (arg0->unk110 & 0x20) {
        return;
    }
    r = &arg0->ramp;

    if (cmd->p[1].i != 0) {
        r->unk50 = r->unk48 * cmd->p[0].f;
    } else {
        r->unk50 = cmd->p[0].f;
    }
    if (r->unk50 <= 0.0f) {
        r->unk50 = 0.1f;
    }
    r->unk4C = r->unk48;
    r->unk54 = r->unk50 - r->unk48;
    if (r->unk54 != 0.0f) {
        r->unk58 = 0.0f;
        if (0.0f < c1->p[2].f) {
            r->unk5C = 1.0f / c1->p[2].f;
        } else {
            r->unk48 = r->unk50;
            r->unk2C = r->unk50 / r->unk24->unk24;
        }
    }
}

static inline void applyScaleCmd(struct UnkEffectActor *arg0, struct UnkEffectCmd *cmd) {
    struct UnkEffectCmd *c1 = cmd;

    if (cmd->p[1].i == 0) {
        arg0->unk68 = cmd->p[0].f * 0.25f;
    } else {
        arg0->unk68 *= cmd->p[0].f * 0.25f;
    }
    arg0->unk78 = c1->p[2].f;
}

s32 updateNpcEffectIntensity(struct UnkEffectActor *arg0, struct UnkEffectCmd *cmd) {
    struct UnkEffectEvent ev;
    u8 *str;
    struct UnkEffectCmd *c = cmd;
    struct UnkEffectCmd *c2;

    if (c->unk28 != 0 && !getScriptObjectiveBoolean((struct UnkScriptOwner *)arg0, c->unk28)) {
        return 0;
    }
    if (c->unk2C != 0 && gObjectiveCounts[c->unk2C - 1] < c->unk30) {
        return 0;
    }
    if (c->unk3C != 0) {
        gObjectiveBooleans[c->unk3C - 1] = c->unk40;
    }
    if (c->unk34 != 0) {
        gObjectiveCounts[c->unk34 - 1] += c->unk38;
    }
    switch (cmd->type) {
        case 0x1A:
            ev.kind = 0;
            ev.u0.i = cmd->p[0].i;
            ev.u4.f = cmd->p[1].f;
            ev.u8_.f = cmd->p[2].f;
            ev.u0C = cmd->p[3].f;
            ev.u10 = cmd->p[4].f;
            ev.u14 = cmd->p[5].f;
            slotDispatcherIter(arg0->unk198, 9, (UNIDENTIFIED_TYPE *)&ev);
            return 0;
        case 0x1B:
            applyRampCmd(arg0, cmd);
            break;
        case 0x1C:
            if (arg0->unk110 & 0x20) {
                return 0;
            }
            applyScaleCmd(arg0, cmd);
            break;
        case 0x1D:
            if (cmd->p[0].i != 0) {
                arg0->unk1A5 = 1;
            }
            arg0->unk1A6 = 1;
            break;
        case 0x20:
            arg0->unk12C = cmd->p[0].i;
            arg0->unk12D = cmd->p[1].i;
            setEffectIntensity((struct UnkEffectIntensity *)arg0, cmd->p[4].f);
            str = (u8 *)(cmd->p[2].i + (s32)cmd);
            if (*str == 0 || *str == '-') {
                arg0->unk128 = NULL;
            } else {
                arg0->unk128 = str;
            }
            arg0->unk124 = 0;
            ev.kind = 4;
            ev.u0.i = cmd->p[3].i;
            ev.u4.f = cmd->p[4].f;
            slotDispatcherIter(arg0->unk198, 9, (UNIDENTIFIED_TYPE *)&ev);
            return 0;
        case 0x22:
            if (arg0->unk110 & 0x20) {
                return 0;
            }
            ev.kind = 1;
            ev.u0.f = cmd->p[0].f;
            c2 = cmd;
            if (c2->p[1].i != 0 && gObjectiveBooleans[c2->p[1].i - 1] == c2->p[2].i) {
                ev.u8_.b.b = 0;
                ev.u8_.b.c = 0;
            } else {
                ev.u8_.b.b = c2->p[1].i;
                ev.u8_.b.c = c2->p[2].i;
            }
            if (c2->p[3].i != 0 && gObjectiveCounts[c2->p[3].i - 1] >= c2->p[4].i) {
                ev.u8_.b.a = 0;
                ev.u4.i = 0;
            } else {
                ev.u8_.b.a = c2->p[3].i;
                ev.u4.i = c2->p[4].i;
            }
            if (ev.u0.f == 0.0f && ev.u8_.b.a == 0 && ev.u8_.b.b == 0) {
                return 0;
            }
            slotDispatcherIter(arg0->unk198, 9, (UNIDENTIFIED_TYPE *)&ev);
            break; // needed to match: break (not return 0) keeps this copy of the call as the cross-jump target
        case 0x23:
            if (cmd->p[0].i != 0) {
                arg0->unkFC = 1.0f / cmd->p[1].f;
                arg0->unk100 = 0.0f;
            } else {
                arg0->unkFC = -1.0f / cmd->p[1].f;
                arg0->unk100 = 1.0f;
            }
            break;
        case 0x4E:
            D_mission_overlay_8010C480.unk18 = 7;
            D_mission_overlay_8010C480.unk00 = (u8 *)(cmd->p[0].i + (s32)cmd);
            return 1;
    }
    return 0;
}

/* One timed event of a type-1 animation: when unk30 reaches `time`, command `cmdIdx` runs. */
struct UnkType1Event {
    f32 time;
    u16 unk4;
    u16 cmdIdx;
};

/* Entry of the table at (u8 *)src + 0xD4 + src->unkD8. */
struct UnkType1CmdRef {
    u16 unk0;
    u16 idx;
};

struct UnkType1Src {
    u8 pad00[0x10];
    u8 unk10[0xC];
    s32 unk1C;
    struct UnkType1Vec3 *unk20;
    f32 unk24;
    s32 unk28;
    struct UnkType1Event *unk2C;
    u8 pad30[0x10];
    s32 unk40;
    s32 unk44;
    s32 unk48;
    s32 unk4C;
    s32 unk50;
    u8 pad54[0x84];
    s32 unkD8;
};

struct UnkType1Anim {
    s32 unk00;
    struct UnkType1Vec3 *unk04;
    struct UnkType1Vec3 *unk08;
    f32 unk0C;
    f32 unk10;
    f32 unk14;
    struct UnkVec3f unk18;
    struct UnkType1Src *unk24;
    struct UnkType1Src *unk28;
    f32 unk2C;
    f32 unk30;
    s32 unk34;
    f32 unk38;
    s32 unk3C;
    f32 unk40;
    f32 unk44;
    f32 unk48;
    f32 unk4C;
    f32 unk50;
    f32 unk54;
    f32 unk58;
    f32 unk5C;
    f32 unk60;
    f32 unk64;
    f32 unk68;
    f32 unk6C;
    f32 unk70;
    f32 unk74;
    f32 unk78;
    f32 unk7C;
    f32 unk80;
    f32 unk84;
    f32 unk88;
    u8 pad8C[4];
    f32 unk90;
    u8 pad94[4];
    f32 unk98;
    f32 unk9C;
    f32 unkA0;
    u8 padA4[4];
    f32 unkA8;
    u8 padAC[4];
    f32 unkB0;
    f32 unkB4;
    f32 unkB8;
    f32 unkBC[4];
    f32 unkCC;
    struct UnkVec3f unkD0;
    f32 unkDC;
    f32 unkE0;
    f32 unkE4;
    f32 unkE8;
    f32 unkEC;
    f32 unkF0;
    f32 unkF4;
    f32 unkF8;
    u8 unkFC;
    u8 unkFD;
    u8 unkFE;
    u8 padFF;
    s32 unk100;
    f32 unk104;
};

struct UnkSlotEvent5 {
    u16 unk00;
    u16 unk02;
    u16 unk04;
    u16 unk06;
    s32 unk08;
};

/* The level DAT header: +0x3C is the type-7 entry table (effect commands). */
struct UnkType1LevelDat {
    u8 pad00[0x3C];
    struct UnkEffectCmd **cmds;
};
extern struct UnkType1LevelDat *D_main_bss_801375D8;

void buildPositionAndCallTransformHelper(void *, void *, void *, void *, f32, f32, f32);
f32 sampleTerrainSurfaceAtWorldXz(f32, f32, void *, f32 *);
f32 sinf(f32);

s32 executeActorType1Effect(struct UnkType1Actor *arg0, f32 dt) {
    Mat4x3 rm;
    struct UnkVec3f prev;
    struct UnkEffectEvent msg;
    struct UnkType1Anim *s;
    struct UnkNpcFrame *m;
    u8 stop;
    u8 fired;
    f32 t;

    s = (struct UnkType1Anim *)&arg0->sub;
    stop = 0;
    m = getNpcContextField8(arg0->unk198);
    prev = s->unkD0;
    fired = 0;
    t = s->unk104;
    if (t != 0.0f || (*(s32 *)&s->unkFC & 0xFF00FF00) != 0) { /* unkFC and unkFE tested as one word */
        if (t > 0.0f) {
            t -= dt;
            s->unk104 = t;
            if (t > 0.0f) {
                goto stopped;
            }
            s->unk104 = 0.0f;
        }
        if (s->unkFC != 0 && gObjectiveBooleans[s->unkFC - 1] != s->unkFD) {
            stop = 1;
            goto anim;
        }
        if (s->unkFE != 0 && gObjectiveCounts[s->unkFE - 1] < s->unk100) {
        stopped:
            stop = 1;
            goto anim;
        }
        if (arg0->unk110 & 2) {
            s->unkFE = 0;
            s->unkFC = 0;
            msg.kind = 3;
            slotDispatcherIter(arg0->unk198, 9, (UNIDENTIFIED_TYPE *)&msg);
        }
    }
    if (s->unk48 != s->unk50) {
        s->unk58 += s->unk5C * dt;
        if (s->unk58 >= 1.0f) {
            s->unk48 = s->unk50;
        } else {
            s->unk48 = s->unk4C + sinf(s->unk58 * 3.1415927f * 0.5f) * s->unk54;
        }
        s->unk2C = s->unk48 / s->unk24->unk24;
        if (arg0->unk110 & 1) {
            msg.kind = 2;
            msg.u0.f = s->unk48;
            slotDispatcherIter(arg0->unk198, 9, (UNIDENTIFIED_TYPE *)&msg);
        }
    }
    s->unk30 += s->unk2C * dt;
    if (s->unk30 > 1.0f) {
        struct UnkType1Src *cur;
        struct UnkType1Src *nx;
        f32 saved;
        s->unk34++;
        cur = s->unk24;
        if (cur->unk40 != 0) {
            gObjectiveCounts[cur->unk40 - 1] += cur->unk44;
        }
        if (cur->unk48 != 0) {
            gObjectiveBooleans[cur->unk48 - 1] = cur->unk4C;
        }
        /* the callers saw a u8 return */
        if (!(u8)resolveScriptedNameTokenList((struct UnkScriptOwner *)arg0, (struct UnkScriptActor *)s)) {
            arg0->unk1A4 = 1;
            return 0;
        }
        nx = s->unk28;
        s->unk30 = (s->unk30 - 1.0f) / s->unk2C * (s->unk48 / nx->unk24);
        saved = s->unk14;
        {
            f32 dd = nx->unk24;
            s->unk2C = s->unk48 / dd;
        }
        s->unk24 = nx;
        s->unk28 = NULL;
        s->unk00 = nx->unk1C;
        s->unk04 = s->unk24->unk20;
        s->unk08 = s->unk24->unk20 + s->unk00;
        setupActorAnchorTransformType1(s, s->unk24->unk10, &s->unkD0, (struct UnkAnchorTransform *)&s->unk0C,
                                       s->unk30);
        s->unk14 = saved;
        s->unk3C = 0;
        if (s->unk24->unk28 != 0) {
            s->unk40 = s->unk24->unk2C->time;
        } else {
            s->unk40 = 10.0f;
        }
    }
anim:
    buildPositionAndCallTransformHelper(s, s->unk24->unk10, &s->unkD0, &s->unk0C, s->unk44, 1.0f, s->unk30);
    m->vel.v[0] = (s->unkD0.v[0] - prev.v[0]) / dt;
    m->vel.v[1] = (s->unkD0.v[1] - prev.v[1]) / dt;
    m->vel.v[2] = (s->unkD0.v[2] - prev.v[2]) / dt;
    buildRotationMatrixSlot2(rm, s->unk14);
    composeRotationMatrixSlot0(rm, s->unk0C);
    composeRotationMatrixSlot1(rm, s->unk10);
    m->up.v[0] = rm[0][1];
    m->up.v[1] = rm[1][1];
    m->up.v[2] = rm[2][1];
    m->fwd.v[0] = rm[0][2];
    m->fwd.v[1] = rm[1][2];
    m->fwd.v[2] = rm[2][2];
    if (arg0->unk110 & 8) {
        struct UnkVec3f up = { { 0.0f, 1.0f, 0.0f } };
        Vec3f c1;
        Vec3f c2;
        Vec4f q;
        vec3Cross(c1, m->up.v, m->fwd.v);
        vec3Cross(c2, up.v, c1);
        normalize_vector(c2);
        vec3Cross(up.v, c1, c2);
        normalize_vector(up.v);
        quatFromAxisAngle(q, c1, sinfApprox(vec3Dot(m->fwd.v, up.v)) * 57.29578f);
        rotateVec3ByQuat(q, m->up.v, up.v);
        m->up = up;
        rotateVec3ByQuat(q, m->fwd.v, up.v);
        m->fwd = up;
    }
    if (s->unk30 >= s->unk40) {
        struct UnkType1Src *p = s->unk24;
        s32 idx;
        /* the table sits at a byte offset from the source */
        struct UnkType1CmdRef *tb = (struct UnkType1CmdRef *)((u8 *)p + (p->unkD8 + 0xD4));
        fired = updateNpcEffectIntensity((struct UnkEffectActor *)arg0,
                                         D_main_bss_801375D8->cmds[tb[p->unk2C[s->unk3C].cmdIdx].idx]);
        idx = s->unk3C + 1;
        s->unk3C = idx;
        if (idx < s->unk24->unk28) {
            s->unk40 = s->unk24->unk2C[idx].time;
        } else {
            s->unk40 = 10.0f;
        }
    }
    if (s->unkDC > 0.0f) {
        Vec3f off;
        Vec3f v;
        Vec4f q;
        v[0] = 0.0f;
        v[1] = s->unkDC * 0.25f;
        v[2] = 0.0f;
        quatFromAxisAngle(q, m->fwd.v, -s->unkE0);
        rotateVec3ByQuat(q, v, off);
        m->pos.v[0] = s->unkD0.v[0] + off[0];
        m->pos.v[1] = s->unkD0.v[1] + off[1];
        m->pos.v[2] = s->unkD0.v[2] + off[2];
    } else {
        m->pos = s->unkD0;
    }
    if (s->unkE8 > 0.0f) {
        s->unkEC += dt * s->unkF0;
        if (s->unkEC < 1.0f) {
            Vec3f w;
            Vec4f q;
            f32 k;
            w[2] = 0.0f;
            w[0] = 0.0f;
            k = 1.0f - (cosf((s->unkEC + s->unkEC) * 3.1415927f) + 1.0f) * 0.5f;
            w[1] = -s->unkE8 * k;
            quatFromAxisAngle(q, m->fwd.v, s->unkE4);
            rotateVec3ByQuat(q, w, w);
            m->pos.v[0] += w[0];
            m->pos.v[1] += w[1];
            m->pos.v[2] += w[2];
            if (wrapAngleToCyclicRange(m->pos.v[0], m->pos.v[2], D_main_bss_80138058, 0) < m->pos.v[1]) {
                struct UnkSlotEvent5 msg2;
                msg2.unk00 = 0xFFFF;
                msg2.unk02 = 0xFFFF;
                msg2.unk04 = 7;
                msg2.unk06 = 0xFFFF;
                msg2.unk08 = 0;
                slotDispatcherIter(arg0->unk198, 5, (UNIDENTIFIED_TYPE *)&msg2);
            }
        } else {
            s->unkE8 = 0.0f;
        }
    }
    if (!stop) {
        computeRandomizedOrientationFrame(arg0, (struct UnkOrientState *)s, m, dt);
    }
    if (s->unkF8 != 0.0f || s->unkF4 != 0.0f) {
        Vec3f w;
        Vec4f q;
        f32 ang;
        f32 *ax;
        if (s->unkF4 > 0.0f) {
            s->unkF8 += s->unkF4 * dt;
            if (s->unkF8 > 1.0f) {
                s->unkF8 = 1.0f;
                s->unkF4 = 0.0f;
            }
        } else if (s->unkF4 < 0.0f) {
            s->unkF8 += s->unkF4 * dt;
            if (s->unkF8 < 0.0f) {
                s->unkF8 = 0.0f;
                s->unkF4 = 0.0f;
            }
        }
        ax = w;
        vec3Cross(ax, m->up.v, m->fwd.v);
        if (s->unk24->unk50 == 0) {
            quatFromAxisAngle(q, ax, constMinusSinfApprox(cosf(s->unkF8 * 3.1415927f)) * 57.29578f * 0.5f);
        } else {
            quatFromAxisAngle(q, ax, -constMinusSinfApprox(cosf(s->unkF8 * 3.1415927f)) * 57.29578f * 0.5f);
        }
        rotateVec3ByQuat(q, m->fwd.v, w);
        m->fwd = *(struct UnkVec3f *)w;
        rotateVec3ByQuat(q, m->up.v, w);
        m->up = *(struct UnkVec3f *)w;
    }
    if (fired) {
        slotDispatcherIter(arg0->unk198, 9, (UNIDENTIFIED_TYPE *)&D_mission_overlay_8010C480);
        return 1;
    }
    if (arg0->unk110 & 4) {
        if (!(arg0->unk110 & 0x10)) {
            m->pos.v[1] = wrapAngleToCyclicRange(m->pos.v[0], m->pos.v[2], D_main_bss_80138058, 0) - s->unk38 * 0.25f;
        } else {
            f32 terr[10];
            struct UnkVec3f c;
            Vec4f q;
            f32 ang;
            m->pos.v[1] = sampleTerrainSurfaceAtWorldXz(m->pos.v[0], m->pos.v[2], D_main_bss_80138058, terr) -
                          s->unk38 * 0.25f;
            ang = constMinusSinfApprox(vec3Dot(s->unk18.v, &terr[3])) * 57.29578f;
            if (ang > 0.0001f) {
                if (dt * 30.0f < ang) {
                    ang = dt * 30.0f;
                }
                vec3Cross(c.v, s->unk18.v, &terr[3]);
                quatFromAxisAngleSafe(q, c.v, ang);
                rotateVec3ByQuat(q, s->unk18.v, c.v);
                s->unk18 = c;
            } else {
                s->unk18 = *(struct UnkVec3f *)&terr[3];
            }
            ang = constMinusSinfApprox(vec3Dot(s->unk18.v, m->up.v)) * 57.29578f;
            if (ang > 0.0001f) {
                vec3Cross(c.v, m->up.v, s->unk18.v);
                quatFromAxisAngleSafe(q, c.v, ang);
                rotateVec3ByQuat(q, m->fwd.v, c.v);
                m->fwd = c;
                rotateVec3ByQuat(q, m->up.v, c.v);
                m->up = c;
            }
        }
    } else if (arg0->unk110 & 0x10) {
        f32 terr[10];
        struct UnkVec3f c;
        Vec4f q;
        f32 ang;
        sampleTerrainSurfaceAtWorldXz(m->pos.v[0], m->pos.v[2], D_main_bss_80138058, terr);
        ang = constMinusSinfApprox(vec3Dot(s->unk18.v, &terr[3])) * 57.29578f;
        if (ang > 0.0001f) {
            if (dt * 30.0f < ang) {
                ang = dt * 30.0f;
            }
            vec3Cross(c.v, s->unk18.v, &terr[3]);
            quatFromAxisAngleSafe(q, c.v, ang);
            rotateVec3ByQuat(q, s->unk18.v, c.v);
            s->unk18 = c;
        } else {
            s->unk18 = *(struct UnkVec3f *)&terr[3];
        }
        ang = constMinusSinfApprox(vec3Dot(s->unk18.v, m->up.v)) * 57.29578f;
        if (ang > 0.0001f) {
            vec3Cross(c.v, m->up.v, s->unk18.v);
            quatFromAxisAngleSafe(q, c.v, ang);
            rotateVec3ByQuat(q, m->fwd.v, c.v);
            m->fwd = c;
            rotateVec3ByQuat(q, m->up.v, c.v);
            m->up = c;
        }
    }
    return 0;
}

struct UnkType2Target {
    u8 pad00[0x10];
    struct UnkVec3f pos;
    f32 radius;
    u8 pad20[8];
    struct UnkVec3f size;
};

struct UnkType2Sub {
    struct UnkVec3f dir;
    f32 unk0C;
    f32 unk10;
    f32 unk14;
    f32 unk18;
    f32 unk1C;
    f32 unk20;
    f32 unk24;
    f32 unk28;
    f32 unk2C;
    struct UnkType2Target *target;
    u8 unk34;
    u8 unk35;
};


void executeActorType2Effect(struct UnkType1Actor *arg0, f32 arg1) {
    struct UnkType2Sub *s = (struct UnkType2Sub *)&arg0->sub;
    struct UnkNpcFrame *ctx;
    Vec3f d;
    struct UnkVec3f dir;
    Vec4f q;
    Vec3f axis;
    f32 len;
    f32 ang;
    f32 maxTurn;
    f32 r;
    f32 t;

    ctx = getNpcContextField8(arg0->unk198);
    t = ctx->vel.v[0]; // needed to match: vel loaded first, pos+vel in f0
    d[0] = ctx->pos.v[0] + t - s->target->pos.v[0];
    t = ctx->vel.v[1];
    d[1] = ctx->pos.v[1] + t - s->target->pos.v[1];
    t = ctx->vel.v[2];
    d[2] = ctx->pos.v[2] + t - s->target->pos.v[2];
    len = vec3Length(d);
    if (len == 0.0f) {
        len = 1.0f;
    }
    dir.v[0] = d[0] / len;
    dir.v[1] = d[1] / len;
    dir.v[2] = d[2] / len;
    ang = constMinusSinfApprox(vec3Dot(dir.v, ctx->fwd.v)) * 57.29578f;
    len = vec3Length(d);
    if (s->target->radius <= len) {
        if (s->unk34 == 0) {
            if (s->unk35 == 0) {
                quatFromAxisAngle(q, dir.v, 180.0f);
                rotateVec3ByQuat(q, ctx->fwd.v, dir.v);
                s->dir.v[0] = -dir.v[0];
                s->dir.v[1] = -dir.v[1];
                s->dir.v[2] = -dir.v[2];
                s->unk34 = 1;
                s->unk35 = 0;
                s->unk10 = s->unk0C;
            } else if (ang < 112.5f) {
                vec3Cross(axis, dir.v, ctx->fwd.v);
                quatFromAxisAngleSafe(q, axis, 180.0f - ang);
                rotateVec3ByQuat(q, ctx->fwd.v, s->dir.v);
                s->unk34 = 1;
                s->unk35 = 0;
                s->unk10 = s->unk0C;
            }
        } else if (s->target->radius + 0.25f <= len) {
            s->unk34 = 0;
            s->unk35 = 0;
        }
    } else {
        if (s->unk24 != 0.0f) {
            s->unk18 -= arg1;
            if (s->unk34 == 0 && s->unk18 <= 0.0f) {
                s->unk18 = s->unk24 + fabsfAsm(((f32)(rand() & 0x7F) - 64.0f) / (64.0f / s->unk28));
                ang = s->unk1C + fabsfAsm(((f32)(rand() & 0x7F) - 64.0f) / (64.0f / s->unk20));
                if (rand() & 1) {
                    r = ang;
                } else {
                    r = -ang;
                }
                quatFromAxisAngle(q, ctx->up.v, r);
                rotateVec3ByQuat(q, ctx->fwd.v, s->dir.v);
                s->unk34 = 1;
                s->unk10 = s->unk2C;
            }
        }
        s->unk35 = 0;
    }
    maxTurn = s->unk10 * 30.0f * arg1;
    if (arg0->unk110 & 4) {
        s->dir.v[1] = 0.0f;
        normalize_vector(s->dir.v);
    }
    if (s->unk34 != 0) {
        ang = constMinusSinfApprox(vec3Dot(s->dir.v, ctx->fwd.v)) * 57.29578f;
        if (0.01f < ang) {
            vec3Cross(axis, ctx->fwd.v, s->dir.v);
            if (maxTurn < ang) {
                ang = maxTurn;
            }
            quatFromAxisAngleSafe(q, axis, ang);
            rotateVec3ByQuat(q, ctx->fwd.v, dir.v);
            ctx->fwd = dir;
            rotateVec3ByQuat(q, ctx->up.v, dir.v);
            ctx->up = dir;
            orthonormalizeFrame((void *)ctx);
        } else {
            ctx->fwd = s->dir;
            s->unk34 = 0;
            s->unk35 = 1;
        }
    }
    ctx->vel.v[0] = ctx->fwd.v[0] * s->unk14;
    ctx->vel.v[1] = ctx->fwd.v[1] * s->unk14;
    ctx->vel.v[2] = ctx->fwd.v[2] * s->unk14;
    ctx->pos.v[0] += ctx->vel.v[0] * arg1;
    ctx->pos.v[1] += ctx->vel.v[1] * arg1;
    ctx->pos.v[2] += ctx->vel.v[2] * arg1;
    if (arg0->unk110 & 4) {
        ctx->pos.v[1] = wrapAngleToCyclicRange(ctx->pos.v[0], ctx->pos.v[2], D_main_bss_80138058, 0);
    }
}

void executeActorType3Effect(struct UnkType1Actor *arg0, f32 arg1) {
    struct UnkType2Sub *s = (struct UnkType2Sub *)&arg0->sub;
    struct UnkNpcFrame *ctx;
    Vec3f d;
    struct UnkVec3f e;
    Vec3f a;
    Vec4f q;
    Vec3f axis;
    f32 ang;
    f32 maxTurn;
    f32 r;
    s32 code;
    f32 t;

    ctx = getNpcContextField8(arg0->unk198);
    t = ctx->vel.v[0]; // needed to match: vel loaded first, pos+vel in f0
    d[0] = ctx->pos.v[0] + t - s->target->pos.v[0];
    t = ctx->vel.v[1];
    d[1] = ctx->pos.v[1] + t - s->target->pos.v[1];
    t = ctx->vel.v[2];
    d[2] = ctx->pos.v[2] + t - s->target->pos.v[2];
    e.v[0] = ctx->pos.v[0] - (s->target->pos.v[0] + s->target->size.v[0] * 0.5f);
    e.v[1] = ctx->pos.v[1] - (s->target->pos.v[1] + s->target->size.v[1] * 0.5f);
    e.v[2] = ctx->pos.v[2] - (s->target->pos.v[2] + s->target->size.v[2] * 0.5f);
    normalize_vector(e.v);
    code = 0;
    if (d[0] < 0.0f) {
        code = 1;
    } else if (s->target->size.v[0] < d[0]) {
        code = 2;
    }
    if (d[2] < 0.0f) {
        code |= 4;
    } else if (s->target->size.v[2] < d[2]) {
        code |= 8;
    }
    if (code != 0) {
        a[1] = 0.0f;
        switch (code) {
            case 1:
                a[2] = 0.0f;
                a[0] = 1.0f;
                break;
            case 2:
                a[2] = 0.0f;
                a[0] = -1.0f;
                break;
            case 1 | 4:
                a[2] = 0.70710677f;
                a[0] = 0.70710677f;
                break;
            case 2 | 4:
                a[0] = -0.70710677f;
                a[2] = 0.70710677f;
                break;
            case 4:
                a[0] = 0.0f;
                a[2] = 1.0f;
                break;
            case 8:
                a[0] = 0.0f;
                a[2] = -1.0f;
                break;
            case 1 | 8:
                a[0] = 0.70710677f;
                a[2] = -0.70710677f;
                break;
            case 2 | 8:
                a[2] = -0.70710677f;
                a[0] = -0.70710677f;
                break;
        }
        ang = constMinusSinfApprox(vec3Dot(e.v, ctx->fwd.v)) * 57.29578f;
        if (s->unk34 == 0) {
            if (s->unk35 == 0) {
                quatFromAxisAngle(q, a, 180.0f);
                rotateVec3ByQuat(q, ctx->fwd.v, e.v);
                s->dir.v[0] = -e.v[0];
                s->dir.v[1] = -e.v[1];
                s->dir.v[2] = -e.v[2];
                s->unk34 = 1;
                s->unk35 = 0;
                s->unk10 = s->unk0C;
            } else if (ang < 112.5f) {
            turn:
                vec3Cross(axis, e.v, ctx->fwd.v);
                quatFromAxisAngleSafe(q, axis, 180.0f - ang);
                rotateVec3ByQuat(q, ctx->fwd.v, s->dir.v);
                s->unk34 = 1;
                s->unk35 = 0;
                s->unk10 = s->unk0C;
            }
        } else if (d[0] < -0.25f || s->target->size.v[0] + 0.25f < d[0] || d[2] < -0.25f ||
                   s->target->size.v[2] + 0.25f < d[2]) {
            goto turn;
        }
    } else {
        if (s->unk24 != 0.0f) {
            s->unk18 -= arg1;
            if (s->unk34 == 0 && s->unk18 <= 0.0f) {
                s->unk18 = s->unk24 + fabsfAsm(((f32)(rand() & 0x7F) - 64.0f) / (64.0f / s->unk28));
                ang = s->unk1C + fabsfAsm(((f32)(rand() & 0x7F) - 64.0f) / (64.0f / s->unk20));
                if (rand() & 1) {
                    r = ang;
                } else {
                    r = -ang;
                }
                quatFromAxisAngle(q, ctx->up.v, r);
                rotateVec3ByQuat(q, ctx->fwd.v, s->dir.v);
                s->unk34 = 1;
                s->unk10 = s->unk2C;
            }
        }
        s->unk35 = 0;
    }
    maxTurn = s->unk10 * 30.0f * arg1;
    if (arg0->unk110 & 4) {
        s->dir.v[1] = 0.0f;
        normalize_vector(s->dir.v);
    }
    if (s->unk34 != 0) {
        ang = constMinusSinfApprox(vec3Dot(s->dir.v, ctx->fwd.v)) * 57.29578f;
        if (0.01f < ang) {
            vec3Cross(axis, ctx->fwd.v, s->dir.v);
            if (maxTurn < ang) {
                ang = maxTurn;
            }
            quatFromAxisAngleSafe(q, axis, ang);
            rotateVec3ByQuat(q, ctx->fwd.v, e.v);
            ctx->fwd = e;
            rotateVec3ByQuat(q, ctx->up.v, e.v);
            ctx->up = e;
            orthonormalizeFrame((void *)ctx);
        } else {
            ctx->fwd = s->dir;
            s->unk34 = 0;
            s->unk35 = 1;
        }
    }
    ctx->vel.v[0] = ctx->fwd.v[0] * s->unk14;
    ctx->vel.v[1] = ctx->fwd.v[1] * s->unk14;
    ctx->vel.v[2] = ctx->fwd.v[2] * s->unk14;
    ctx->pos.v[0] += ctx->vel.v[0] * arg1;
    ctx->pos.v[1] += ctx->vel.v[1] * arg1;
    ctx->pos.v[2] += ctx->vel.v[2] * arg1;
    if (arg0->unk110 & 4) {
        ctx->pos.v[1] = wrapAngleToCyclicRange(ctx->pos.v[0], ctx->pos.v[2], D_main_bss_80138058, 0);
    }
}

struct UnkType4Item {
    u8 pad00[2];
    u8 unk02;
    u8 pad03[0xD];
    struct UnkType1Vec3 unk10;
    f32 unk1C;
    u8 pad20[8];
    struct UnkType1Vec3 unk28;
};

union UnkType4Vec {
    struct UnkType1Vec3 v;
    f32 f[3];
};

struct UnkType4Sub {
    union UnkType4Vec unk00;
    union UnkType4Vec unk0C;
    f32 unk18;
    f32 unk1C;
    f32 unk20;
    f32 unk24;
    f32 unk28;
    f32 unk2C;
    f32 unk30;
    f32 unk34;
    f32 unk38;
    f32 unk3C;
    f32 unk40;
    f32 unk44;
    f32 unk48[4]; /* the first words of the UnkEffectGrid at actor+0x50 */
    u8 pad58[0x18];
    union UnkType4Vec unk70;
    f32 unk7C;
    f32 unk80;
    f32 unk84;
    f32 unk88;
    f32 unk8C;
    u16 unk90;
    s16 unk92;
    s8 unk94;
    s8 unk95;
    u8 unk96;
    u8 pad97;
    struct UnkType1Vec3 unk98;
    f32 unkA4;
    f32 unkA8;
    f32 unkAC;
    f32 unkB0;
    f32 unkB4;
    f32 unkB8;
    f32 unkBC;
    f32 unkC0;
    f32 unkC4;
    union {
        struct UnkType1Vec3 v;
        f32 f[3];
    } unkC8;
    union {
        struct UnkType1Vec3 v;
        f32 f[3];
    } unkD4;
    union {
        struct UnkType1Vec3 v;
        f32 f;
        f32 a[3];
    } unkE0;
    s16 unkEC;
    u8 padEE[2];
    u16 unkF0;
    s16 unkF2;
    f32 unkF4;
    f32 unkF8;
    f32 unkFC;
    f32 unk100;
};


s32 initActorAsType4(struct UnkType1Actor *arg0, char *name, f32 arg2, f32 arg3, s32 arg4) {
    struct UnkType4Sub *s = (struct UnkType4Sub *)&arg0->sub;
    f32 *p = s->unk48;
    struct UnkType4Item *item;
    f32 t;

    arg0->unk112 = 4;
    if (name[0] != 0) {
        item = getLevelDatItemByName(name);
        if (item != NULL) {
            switch (item->unk02) {
                case 6:
                    s->unkEC = 1;
                    s->unkC8.v = item->unk10;
                    s->unkE0.v = item->unk28;
                    s->unkD4.f[0] = ((f32 *)&item->unk10)[0] + ((f32 *)&item->unk28)[0] * 0.5f;
                    s->unkD4.f[1] = ((f32 *)&item->unk10)[1] + ((f32 *)&item->unk28)[1] * 0.5f;
                    s->unkD4.f[2] = ((f32 *)&item->unk10)[2] + ((f32 *)&item->unk28)[2] * 0.5f;
                    goto common;
                case 7:
                    s->unkEC = 2;
                    s->unkC8.v = item->unk10;
                    s->unkE0.f = item->unk1C;
                    s->unkD4.f[0] = s->unkC8.f[0];
                    s->unkD4.f[1] = s->unkC8.f[1] - s->unkE0.f * 0.5f;
                    s->unkD4.f[2] = s->unkC8.f[2];
                    goto common;
            }
        }
    }
    s->unkD4.v = *(struct UnkType1Vec3 *)getNpcContextField8(arg0->unk198);
    s->unkC8.v = s->unkD4.v;
    s->unkEC = 0;
common:
    s->unk98 = s->unkD4.v;
    s->unkA4 = 0.0f;
    s->unkA8 = 0.0f;
    s->unkB0 = 0.0f;
    s->unkB8 = 0.0f;
    s->unkBC = 0.0f;
    s->unkC0 = 0.0f;
    s->unkC4 = 0.0f;
    s->unk96 = 0;
    s->unk18 = arg2;
    s->unk20 = arg2;
    s->unk3C = arg2;
    s->unk2C = 0.0f;
    s->unk30 = 0.0f;
    s->unkAC = 1.0f;
    s->unkB4 = 1.0f;
    if (arg3 < 10.0f) {
        arg3 = 10.0f;
    }
    if (180.0f < arg3) {
        arg3 = 180.0f;
    }
    t = (f32)arg4 / 10.0f;
    s->unk1C = arg3;
    s->unk24 = arg3;
    s->unk34 = 1.0f - t;
    if (s->unk34 < 0.1f) {
        s->unk34 = 0.1f;
    }
    s->unkF8 = 10000000.0f;
    s->unk28 = 10000000.0f;
    s->unkF4 = 0;
    s->unkF2 = 0;
    s->unk38 = t + 1.0f;
    p[0] = 11.25f;
    p[1] = 22.5f;
    p[2] = s->unk34 * 5.0f;
    if (p[2] < 1.8f) {
        p[2] = 1.0f;
    }
    p[3] = s->unk34 + s->unk34;
    if (p[3] < 1.0f) {
        p[3] = 0.4f;
    }
    s->unk100 = 0;
    rs_memset((u8 *)(p + 4), 0xFF, 0x15);
    return 1;
}

struct UnkEffectGrid {
    f32 unk00;
    f32 unk04;
    f32 scale;
    f32 threshold;
    u8 cells[7][3];
};


void buildSineWaveEffectGeometryA(s32 arg0, f32 *arg1, f32 arg2, struct UnkEffectGrid *g) {
    f32 v[8];
    f32 scale;
    f32 k;
    f32 d;

    scale = g->scale;
    k = 255.0f / scale;
    d = (1.0f - (sinfApprox(arg1[2]) / 1.5707964f)) * arg2;
    v[0] = arg2 + d;
    if (v[0] < 0.0f) {
        v[0] = 0.0f;
    }
    if (scale < v[0]) {
        v[0] = scale;
    }
    v[4] = arg2 - d;
    if (v[4] < 0.0f) {
        v[4] = 0.0f;
    }
    if (scale < v[4]) {
        v[4] = scale;
    }
    d = (sinfApprox(arg1[0]) / 1.5707964f) * (scale - arg2);
    v[6] = arg2 + d;
    v[2] = arg2 - d;
    switch (arg0) {
    case 0:
        g->cells[3][0] = v[0] * k;
        g->cells[3][2] = v[4] * k;
        if (g->cells[1][1] == 0xFF) {
            g->cells[2][1] = v[6] * k;
        } else {
            g->cells[2][1] = ((f32)g->cells[1][1] + (f32)g->cells[3][1]) * 0.5f;
        }
        if (g->cells[5][1] == 0xFF) {
            g->cells[4][1] = v[2] * k;
        } else {
            g->cells[4][1] = ((f32)g->cells[5][1] + (f32)g->cells[3][1]) * 0.5f;
        }
        v[7] = v[0] * (v[6] / arg2);
        if (scale < v[7]) {
            v[7] = scale;
        }
        g->cells[2][0] = v[7] * k;
        v[1] = v[0] * (v[2] / arg2);
        if (scale < v[1]) {
            v[1] = scale;
        }
        g->cells[4][0] = v[1] * k;
        v[5] = v[4] * (v[6] / arg2);
        if (scale < v[5]) {
            v[5] = scale;
        }
        g->cells[2][2] = v[5] * k;
        v[3] = v[4] * (v[2] / arg2);
        if (scale < v[3]) {
            v[3] = scale;
        }
        g->cells[4][2] = v[3] * k;
        break;
    case 1:
        g->cells[1][0] = v[0] * k;
        g->cells[1][2] = v[4] * k;
        if (g->cells[3][1] == 0xFF) {
            g->cells[2][1] = v[2] * k;
        } else {
            g->cells[2][1] = ((f32)g->cells[3][1] + (f32)g->cells[1][1]) * 0.5f;
        }
        g->cells[0][1] = v[6] * k;
        if (g->cells[2][0] == 0xFF) {
            v[1] = v[0] * (v[2] / arg2);
            if (scale < v[1]) {
                v[1] = scale;
            }
            g->cells[2][0] = v[1] * k;
        } else {
            g->cells[2][0] = ((f32)g->cells[1][0] + (f32)g->cells[3][0]) * 0.5f;
        }
        if (g->cells[2][2] == 0xFF) {
            v[3] = v[4] * (v[2] / arg2);
            if (scale < v[3]) {
                v[3] = scale;
            }
            g->cells[2][2] = v[3] * k;
        } else {
            g->cells[2][2] = ((f32)g->cells[1][2] + (f32)g->cells[3][2]) * 0.5f;
        }
        v[7] = v[0] * (v[6] / arg2);
        if (scale < v[7]) {
            v[7] = scale;
        }
        g->cells[0][0] = v[7] * k;
        v[5] = v[4] * (v[6] / arg2);
        if (scale < v[5]) {
            v[5] = scale;
        }
        g->cells[0][2] = v[5] * k;
        break;
    case 2:
        g->cells[5][0] = v[0] * k;
        g->cells[5][2] = v[4] * k;
        if (g->cells[3][1] == 0xFF) {
            g->cells[4][1] = v[6] * k;
        } else {
            g->cells[4][1] = ((f32)g->cells[3][1] + (f32)g->cells[5][1]) * 0.5f;
        }
        g->cells[6][1] = v[2] * k;
        if (g->cells[4][0] == 0xFF) {
            v[7] = v[0] * (v[6] / arg2);
            if (scale < v[7]) {
                v[7] = scale;
            }
            g->cells[4][0] = v[7] * k;
        } else {
            g->cells[4][0] = ((f32)g->cells[5][0] + (f32)g->cells[3][0]) * 0.5f;
        }
        if (g->cells[4][2] == 0xFF) {
            v[5] = v[4] * (v[6] / arg2);
            if (scale < v[5]) {
                v[5] = scale;
            }
            g->cells[4][2] = v[5] * k;
        } else {
            g->cells[4][2] = ((f32)g->cells[5][2] + (f32)g->cells[3][2]) * 0.5f;
        }
        v[1] = v[0] * (v[2] / arg2);
        if (scale < v[1]) {
            v[1] = scale;
        }
        g->cells[6][0] = v[1] * k;
        v[3] = v[4] * (v[2] / arg2);
        if (scale < v[3]) {
            v[3] = scale;
        }
        g->cells[6][2] = v[3] * k;
        break;
    }
}

void buildSineWaveEffectGeometryB(s32 arg0, f32 *arg1, f32 arg2, struct UnkEffectGrid *g) {
    f32 v[8];
    f32 scale;
    f32 k;
    f32 d;

    scale = g->scale;
    k = 255.0f / scale;
    d = (1.0f - sinfApprox(arg1[2]) / 1.5707964f) * arg2;
    v[0] = arg2 + d;
    if (v[0] < 0.0f) {
        v[0] = 0.0f;
    }
    if (scale < v[0]) {
        v[0] = scale;
    }
    v[4] = arg2 - d;
    if (v[4] < 0.0f) {
        v[4] = 0.0f;
    }
    if (scale < v[4]) {
        v[4] = scale;
    }
    d = sinfApprox(arg1[0]) / 1.5707964f * (scale - arg2);
    v[6] = arg2 + d;
    v[2] = arg2 - d;
    switch (arg0) {
        case 0:
            g->cells[3][1] = v[0] * k;
            g->cells[2][2] = v[6] * k;
            g->cells[4][2] = v[2] * k;
            v[7] = v[0] * (v[6] / arg2);
            if (scale < v[7]) {
                v[7] = scale;
            }
            g->cells[2][1] = v[7] * k;
            v[1] = v[0] * (v[2] / arg2);
            if (scale < v[1]) {
                v[1] = scale;
            }
            g->cells[4][1] = v[1] * k;
            break;
        case 1:
            g->cells[1][1] = v[0] * k;
            if (g->cells[3][1] == 0xFF) {
                g->cells[2][2] = v[2] * k;
                v[1] = v[0] * (v[2] / arg2);
                if (scale < v[1]) {
                    v[1] = scale;
                }
                g->cells[2][1] = v[1] * k;
            } else {
                g->cells[2][1] = ((f32)g->cells[3][1] + (f32)g->cells[1][1]) * 0.5f;
                g->cells[2][2] = ((f32)g->cells[3][2] + (f32)g->cells[1][2]) * 0.5f;
            }
            g->cells[0][2] = v[6] * k;
            v[7] = v[0] * (v[6] / arg2);
            if (scale < v[7]) {
                v[7] = scale;
            }
            g->cells[0][1] = v[7] * k;
            break;
        case 2:
            g->cells[5][1] = v[0] * k;
            if (g->cells[3][1] == 0xFF) {
                g->cells[4][2] = v[6] * k;
                v[7] = v[0] * (v[6] / arg2);
                if (scale < v[7]) {
                    v[7] = scale;
                }
                g->cells[4][1] = v[7] * k;
            } else {
                g->cells[4][1] = ((f32)g->cells[3][1] + (f32)g->cells[5][1]) * 0.5f;
                g->cells[4][2] = ((f32)g->cells[3][2] + (f32)g->cells[5][2]) * 0.5f;
            }
            g->cells[6][2] = v[2] * k;
            v[1] = v[0] * (v[2] / arg2);
            if (scale < v[1]) {
                v[1] = scale;
            }
            g->cells[6][1] = v[1] * k;
            break;
    }
}

struct UnkProcEffectSub {
    u8 pad00[0xF0];
    u16 unkF0;
};

struct UnkProcEffectActor {
    u8 pad000[8];
    struct UnkProcEffectSub sub;
    u8 pad0FA[0x16];
    u16 unk110;
    u8 pad112[0x86];
    u16 unk198;
};

f32 raycastTerrainAndNpcs(f32 *, f32 *, u16, u16 *, f32, f32, f32 *, f32 *, u8, u8 *);
void mat34CrossRowsAndCopyPos(Mat4x3, Mat4x3, f32);
void rotateVec3ByMat3x3(Mat4x3, Vec3f, Vec3f);

/* The flags test + buildSineWaveEffectGeometryB call is repeated in each case on purpose: gcc cross-jumps the
   copies, and the extra references give the target's register allocation. */
void renderNpcAnchoredProceduralEffect(struct UnkProcEffectActor *arg0) {
    Mat4x3 m;
    Mat4x3 inv;
    Vec4f q1;
    Vec4f q2;
    Vec4f qA;
    Vec4f q3;
    Vec3f normals[3];
    Vec3f dir;
    Vec3f axis;
    struct UnkNpcFrame f;
    struct UnkNpcFrame *fr;
    struct UnkNpcFrame *ctx;
    f32 dist[3];
    u8 flags[3];
    u16 idx;
    struct UnkProcEffectSub *p;
    struct UnkEffectGrid *g;
    u8 init;
    u8 mode;
    s32 i;
    f32 d;

    init = 0;
    p = &arg0->sub;
    g = (struct UnkEffectGrid *)((u8 *)arg0 + 0x50);
    ctx = getNpcContextField8(arg0->unk198);
    fr = &f;
    *fr = *ctx;
    mat34CrossRowsAndCopyPos(m, (f32(*)[3])fr, 1.0f);
    mat3x3InverseInto(inv, m);
    rs_memset(g->cells[0], 0xFF, 0x15);
    if (!(arg0->unk110 & 0x40)) {
        mode = 1;
        g->cells[3][1] = raycastTerrainAndNpcs(fr->pos.v, fr->fwd.v, arg0->unk198, &idx, g->scale, 0.0f, &dist[0],
                                               normals[0], mode, &flags[0]) *
                         (255.0f / g->scale);
        quatFromAxisAngle(q1, fr->up.v, g->unk00 * -0.6666667f);
        rotateVec3ByQuat(q1, fr->fwd.v, dir);
        g->cells[1][1] = raycastTerrainAndNpcs(fr->pos.v, dir, arg0->unk198, &idx, g->scale, 0.0f, &dist[1],
                                               normals[1], mode, &flags[1]) *
                         (255.0f / g->scale);
        quatFromAxisAngle(q2, fr->up.v, g->unk00 * 0.6666667f);
        rotateVec3ByQuat(q2, fr->fwd.v, dir);
        g->cells[5][1] = raycastTerrainAndNpcs(fr->pos.v, dir, arg0->unk198, &idx, g->scale, 0.0f, &dist[2],
                                               normals[2], mode, &flags[2]) *
                         (255.0f / g->scale);
        for (i = 0; i < 3; i++) {
            if (flags[i] & 1) {
                rotateVec3ByMat3x3(inv, normals[i], normals[i]);
                buildSineWaveEffectGeometryA(i, normals[i], dist[i], g);
            } else {
                switch (i) {
                    case 0:
                        if (!init) {
                            init = 1;
                            vec3Cross(axis, fr->up.v, fr->fwd.v);
                            quatFromAxisAngle(qA, axis, -g->unk04);
                        }
                        rotateVec3ByQuat(qA, fr->fwd.v, dir);
                        g->cells[3][2] = raycastTerrainAndNpcs(fr->pos.v, dir, arg0->unk198, &idx, g->scale, 0.0f,
                                                               &dist[i], normals[i], mode, &flags[i]) *
                                         (255.0f / g->scale);
                        if (flags[i] & 1) {
                            rotateVec3ByMat3x3(inv, normals[i], normals[i]);
                            buildSineWaveEffectGeometryB(i, normals[i], dist[i], g);
                        }
                        break;
                    case 1:
                        if (!init) {
                            init = 1;
                            vec3Cross(axis, fr->up.v, fr->fwd.v);
                            quatFromAxisAngle(qA, axis, -g->unk04);
                        }
                        quatMultiply(q1, qA, q3);
                        rotateVec3ByQuat(q3, fr->fwd.v, dir);
                        g->cells[1][2] = raycastTerrainAndNpcs(fr->pos.v, dir, arg0->unk198, &idx, g->scale, 0.0f,
                                                               &dist[i], normals[i], mode, &flags[i]) *
                                         (255.0f / g->scale);
                        if (flags[i] & 1) {
                            rotateVec3ByMat3x3(inv, normals[i], normals[i]);
                            buildSineWaveEffectGeometryB(i, normals[i], dist[i], g);
                        }
                        break;
                    case 2:
                        if (!init) {
                            init = 1;
                            vec3Cross(axis, fr->up.v, fr->fwd.v);
                            quatFromAxisAngle(qA, axis, -g->unk04);
                        }
                        quatMultiply(q2, qA, q3);
                        rotateVec3ByQuat(q3, fr->fwd.v, dir);
                        g->cells[5][2] = raycastTerrainAndNpcs(fr->pos.v, dir, arg0->unk198, &idx, g->scale, 0.0f,
                                                               &dist[i], normals[i], mode, &flags[i]) *
                                         (255.0f / g->scale);
                        if (flags[i] & 1) {
                            rotateVec3ByMat3x3(inv, normals[i], normals[i]);
                            buildSineWaveEffectGeometryB(i, normals[i], dist[i], g);
                        }
                        break;
                    default:
                        continue;
                }
            }
        }
    }
    if (!(arg0->unk110 & 0x80)) {
        if (!init) {
            vec3Cross(axis, fr->up.v, fr->fwd.v);
        }
        d = raycastTerrainAndNpcs(fr->pos.v, fr->fwd.v, arg0->unk198, &idx, (f32)g->cells[3][1] * (g->scale / 255.0f),
                                  0.0f, NULL, NULL, 2, flags);
        if (flags[0] & 2) {
            g->cells[3][1] = d * (255.0f / g->scale);
            p->unkF0 = idx;
        } else {
            p->unkF0 = 0xFFFF;
        }
        quatFromAxisAngle(q3, axis, g->unk04);
        rotateVec3ByQuat(q3, fr->fwd.v, dir);
        d = raycastTerrainAndNpcs(fr->pos.v, dir, arg0->unk198, &idx, (f32)g->cells[3][0] * (g->scale / 255.0f), 0.0f,
                                  NULL, NULL, 2, flags);
        if (flags[0] & 2) {
            g->cells[3][0] = d * (255.0f / g->scale);
        }
        quatFromAxisAngle(q3, axis, -g->unk04);
        rotateVec3ByQuat(q3, fr->fwd.v, dir);
        d = raycastTerrainAndNpcs(fr->pos.v, dir, arg0->unk198, &idx, (f32)g->cells[3][2] * (g->scale / 255.0f), 0.0f,
                                  NULL, NULL, 2, flags);
        if (flags[0] & 2) {
            g->cells[3][2] = d * (255.0f / g->scale);
        }
        quatFromAxisAngle(q3, fr->up.v, g->unk00 * -0.33333334f);
        rotateVec3ByQuat(q3, fr->fwd.v, dir);
        d = raycastTerrainAndNpcs(fr->pos.v, dir, arg0->unk198, &idx, (f32)g->cells[2][1] * (g->scale / 255.0f), 0.0f,
                                  NULL, NULL, 2, flags);
        if (flags[0] & 2) {
            g->cells[2][1] = d * (255.0f / g->scale);
        }
        quatFromAxisAngle(q3, fr->up.v, g->unk00 * 0.33333334f);
        rotateVec3ByQuat(q3, fr->fwd.v, dir);
        d = raycastTerrainAndNpcs(fr->pos.v, dir, arg0->unk198, &idx, (f32)g->cells[4][1] * (g->scale / 255.0f), 0.0f,
                                  NULL, NULL, 2, flags);
        if (flags[0] & 2) {
            g->cells[4][1] = d * (255.0f / g->scale);
        }
    }
}


struct UnkEffectGridOwner {
    u8 pad00[0x50];
    struct UnkEffectGrid grid;
};

s32 spawnAndUpdateEffectActors(struct UnkEffectGridOwner *arg0, s32 arg1, f32 *outZ, f32 *outX) {
    f32 m0[3];
    f32 m1[3];
    f32 m2[3];
    f32 m3[3];
    s32 b[3];
    s32 a[3];
    s32 d[3];
    s32 c[3];
    struct UnkEffectGrid *g = &arg0->grid;
    s32 ret;
    s32 row;
    s32 col;
    s32 i;
    s32 j;
    f32 v;
    f32 v0;
    f32 v2;
    f32 best;
    f32 dx;
    f32 dz;

    row = 0;
    col = 0;
    ret = 8;
    dx = 0.0f;
    dz = 0.0f;
    if (g->cells[3][1] != 0xFF) {
        v = g->cells[3][1] / 255.0f * g->scale;
        if (v < g->threshold) {
            for (i = 0; i < 3; i++) {
                a[i] = 3;
                b[i] = 3;
                c[i] = -1;
                d[i] = -1;
            }
            m3[1] = v;
            m2[1] = v;
            m1[1] = v;
            m0[1] = v;
            v0 = g->cells[3][0] / 255.0f * g->scale;
            m3[0] = v0;
            m2[0] = v0;
            m1[0] = v0;
            m0[0] = v0;
            v2 = g->cells[3][2] / 255.0f * g->scale;
            m3[2] = v2;
            m2[2] = v2;
            m1[2] = v2;
            m0[2] = v2;
            for (i = 2; i >= 0; i--) {
                for (j = 0; j < 3; j++) {
                    v = g->cells[i][j] / 255.0f * g->scale;
                    if (g->threshold < v && d[j] == -1) {
                        d[j] = i;
                        m2[j] = v;
                    }
                    if (m0[j] < v) {
                        m0[j] = v;
                        b[j] = i;
                    }
                    v = g->cells[(6 - i)][j] / 255.0f * g->scale;
                    if (g->threshold < v && c[j] == -1) {
                        c[j] = (6 - i);
                        m3[j] = v;
                    }
                    if (m1[j] < v) {
                        m1[j] = v;
                        a[j] = (6 - i);
                    }
                }
            }
            if (d[1] != -1 || c[1] != -1 || d[0] != -1 || c[0] != -1) {
                best = -1.0f;
                if (d[1] != -1 && best < m2[1]) {
                    row = d[1];
                    best = m2[1];
                    col = 0;
                }
                if (c[1] != -1) {
                    if (best < m3[1] || (m3[1] == best && (rand() & 1))) {
                        col = 0;
                        row = c[1];
                        best = m3[1];
                    }
                }
                if (d[0] != -1) {
                    if (best < m2[0] || (m2[0] == best && (rand() & 1))) {
                        col = 1;
                        row = d[0];
                        best = m2[0];
                    }
                }
                if (c[0] != -1) {
                    if (best < m3[0] || (m3[0] == best && (rand() & 1))) {
                        row = c[0];
                        col = 1;
                    }
                }
            } else {
                best = -1.0f;
                if (best < m0[1]) {
                    row = b[1];
                    best = m0[1];
                    col = 0;
                }
                if (best < m1[1] || (m1[1] == best && (rand() & 1))) {
                    col = 0;
                    row = a[1];
                    best = m1[1];
                }
                if (best < m0[0] || (m0[0] == best && (rand() & 1))) {
                    col = 1;
                    row = b[0];
                    best = m0[0];
                }
                if (best < m1[0] || (m1[0] == best && (rand() & 1))) {
                    col = 1;
                    row = a[0];
                    best = m1[0];
                }
                if (best < g->threshold) {
                    if (d[2] != -1 && best < m2[2]) {
                        row = d[2];
                        best = m2[2];
                        col = -1;
                    }
                    if (c[2] != -1) {
                        if (best < m3[2] || (m3[2] == best && (rand() & 1))) {
                            col = -1;
                            row = c[2];
                            best = m3[2];
                        }
                    }
                    if (best < g->threshold) {
                        if (best < m0[2] || (m0[2] == best && (rand() & 1))) {
                            col = -1;
                            row = b[2];
                            best = m0[2];
                        }
                        if (best < m1[2] || (m1[2] == best && (rand() & 1))) {
                            row = a[2];
                            col = -1;
                        }
                    }
                }
            }
            dx = g->unk00 / 3.0f * (f32)(row - 3);
            dz = g->unk04 * (f32)col;
            if (dz == 0.0f) {
                if (dx == 0.0f) {
                    ret = 8;
                } else if (dx < 0.0f) {
                    ret = 6;
                } else {
                    ret = 2;
                }
            } else if (0.0f < dz) {
                if (dx == 0.0f) {
                    ret = 0;
                } else if (dx < 0.0f) {
                    ret = 7;
                } else {
                    ret = 1;
                }
            } else {
                if (dx == 0.0f) {
                    ret = 4;
                } else if (dx < 0.0f) {
                    ret = 5;
                } else {
                    ret = 3;
                }
            }
        }
    }
    *outZ = dz;
    *outX = dx;
    return ret;
}

/* Message 9 kind 6 sent to the actor's slot. */
struct UnkType4Event {
    u16 unk00;
    u16 unk02;
    u8 pad04[0x14];
    u8 kind;
};

struct UnkType4Cam {
    u16 unk00;
    u8 pad02[6];
    s32 unk08;
};
extern struct UnkType4Cam *D_main_bss_80138D1C;

struct UnkType4Npc {
    u8 pad00[0x48];
    f32 unk48;
};

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0F3E90", executeActorType4Effect);

#if 0
// NON_MATCHING: score 50 - code identical (0 when the stray text label D_mission_overlay_800F93B0 is folded in); that label must go from the target (see report)
void executeActorType4Effect(struct UnkType1Actor *arg0, f32 dt) {
    Vec3f d;
    Vec3f c;
    Vec3f t;
    Vec3f e;
    Vec4f q;
    Vec4f q2;
    Vec4f q1;
    struct UnkType4Event msg;
    struct UnkSlotEvent5 msg5;
    f32 a;
    f32 b;
    struct UnkType4Sub *s;
    struct UnkNpcFrame *ctx;
    struct UnkEffectGrid *grid;
    f32 *vel;
    u8 tracking;
    u32 dir;
    f32 k;
    f32 lvl;
    f32 zero;
    f32 ground;
    f32 turn;
    f32 ang;

    s = (struct UnkType4Sub *)&arg0->sub;
    grid = &((struct UnkEffectGridOwner *)arg0)->grid;
    ctx = getNpcContextField8(arg0->unk198);
    if (!(getNpcContextByIndex(getPlayerField2(0))->unk14 & 0x10)) {
        s->unk00.v = *(struct UnkType1Vec3 *)getCraftRecordByIdx(0);
        vel = getPlayerCraftRecordByIdx(0);
        tracking = 1;
    } else {
        vel = (f32 *)&s->unk98;
        s->unk00.v = s->unk98;
        tracking = 0;
    }
    /* the original callers passed dt to both */
    ((void (*)(struct UnkType1Actor *, f32))renderNpcAnchoredProceduralEffect)(arg0, dt);
    dir = ((s32(*)(struct UnkType1Actor *, f32, f32 *, f32 *))spawnAndUpdateEffectActors)(arg0, dt, &a, &b);
    k = s->unk34 * 0.4f;
    s->unk24 = s->unk1C;
    if (dir < 8) {
        if (s->unk96 == 0) {
        activate:
            s->unk96 = 1;
            s->unk95 = dir;
            s->unk94 = dir;
            s->unk90 = 1;
            s->unk92 = 0;
            s->unk88 = grid->cells[3][1] * (grid->scale / 255.0f);
            if (s->unk88 < grid->threshold) {
                s->unk2C = s->unk20 / 3.0f;
            }
            s->unk7C = 0.0f;
            s->unk8C = 0.2f;
            s->unk80 = a;
            s->unk84 = b;
            vec3Cross(e, ctx->up.v, ctx->fwd.v);
            quatFromAxisAngle(q1, e, a);
            quatFromAxisAngle(q2, ctx->up.v, b);
            quatMultiply(q2, q1, q);
            rotateVec3ByQuat(q, ctx->fwd.v, t);
            s->unk70.f[0] = ctx->pos.v[0] + t[0] * s->unk20 * k * s->unk34;
            s->unk70.f[1] = ctx->pos.v[1] + t[1] * s->unk20 * k * s->unk34;
            s->unk70.f[2] = ctx->pos.v[2] + t[2] * s->unk20 * k * s->unk34;
            s->unk0C.v = s->unk70.v;
            s->unkFC = grid->scale / s->unk20;
        } else {
            s->unk7C += dt;
            lvl = grid->cells[3][1] * (grid->scale / 255.0f);
            if (dir == s->unk94) {
                s->unk90++;
                s->unk8C -= dt;
                if (s->unk8C <= 0.0f) {
                    s->unk8C = 0.2f;
                    if (s->unk88 < lvl) {
                        k = s->unk34 * 0.4f;
                    } else {
                        k = s->unk34;
                        s->unk24 = 100.0f;
                    }
                    goto activate;
                }
                s->unk92 = 0;
                s->unk95 = s->unk94;
            } else if (dir == s->unk95) {
                s->unk92++;
                if (s->unk92 >= 20 || lvl < 1.0f) {
                    goto activate;
                }
            } else {
                s->unk95 = dir;
                s->unk92 = 1;
            }
        }
    } else {
        if (s->unk96 != 0) {
            s->unkFC -= dt;
            if (s->unkFC > 0.0f) {
                s->unk70.f[0] = ctx->pos.v[0] + ctx->fwd.v[0] * s->unk20 * k * s->unk34;
                s->unk70.f[1] = ctx->pos.v[1] + ctx->fwd.v[1] * s->unk20 * k * s->unk34;
                s->unk70.f[2] = ctx->pos.v[2] + ctx->fwd.v[2] * s->unk20 * k * s->unk34;
                s->unk0C.v = s->unk70.v;
            } else {
                s->unk96 = 0;
            }
        } else {
            s->unk0C.v = s->unk00.v;
        }
        s->unk2C = 0.0f;
    }
    ground = wrapAngleToCyclicRange(ctx->pos.v[0], ctx->pos.v[2], D_main_bss_80138058, 0);
    if (ground <= ctx->pos.v[1] + 0.5f) {
        s->unk0C.f[0] = ctx->pos.v[0];
        s->unk0C.f[1] = ground - 10.0f;
        s->unk0C.f[2] = ctx->pos.v[2];
        s->unk24 = 100.0f;
    }
    if (s->unkEC != 0) switch (s->unkEC) { /* the guard gives the target's ==0 / ==1 / !=2 test chain */
        case 2:
            t[0] = ctx->pos.v[0] - s->unkC8.f[0];
            t[1] = ctx->pos.v[1] - s->unkC8.f[1];
            t[2] = ctx->pos.v[2] - s->unkC8.f[2];
            lvl = vec3Length(t);
            if (s->unkF2 == 1) {
                ang = s->unkE0.f - 4.0f;
                if (ang <= 0.0f) {
                    ang = 0.5f;
                }
                if (lvl < ang) {
                    s->unkF2 = 0;
                } else {
                    s->unk0C.v = s->unkD4.v;
                }
                break;
            }
            if (s->unkE0.f <= lvl) {
                s->unkF2 = 1;
                goto snap;
            }
            break;
        case 1:
            if (s->unkF2 == 1) {
                f32 ex;
                f32 ey;
                f32 ez;
                ex = s->unkE0.a[0] * 0.5f - 4.0f;
                if (ex <= 0.0f) {
                    ex = 0.5f;
                }
                ey = s->unkE0.a[1] * 0.5f - 4.0f;
                if (ey <= 0.0f) {
                    ey = 0.5f;
                }
                ez = s->unkE0.a[2] * 0.5f - 4.0f;
                if (ez <= 0.0f) {
                    ez = 0.5f;
                }
                if (s->unkD4.f[0] - ex < ctx->pos.v[0] && ctx->pos.v[0] < s->unkD4.f[0] + ex &&
                    s->unkD4.f[1] - ey < ctx->pos.v[1] && ctx->pos.v[1] < s->unkD4.f[1] + ey &&
                    s->unkD4.f[2] - ez < ctx->pos.v[2] && ctx->pos.v[2] < s->unkD4.f[2] + ez) {
                    s->unkF2 = 0;
                    break;
                }
                goto snap;
            }
            if (ctx->pos.v[0] < s->unkC8.f[0] || s->unkC8.f[0] + s->unkE0.a[0] < ctx->pos.v[0] ||
                ctx->pos.v[1] < s->unkC8.f[1] || s->unkC8.f[1] + s->unkE0.a[1] < ctx->pos.v[1] ||
                ctx->pos.v[2] < s->unkC8.f[2] || s->unkC8.f[2] + s->unkE0.a[2] < ctx->pos.v[2]) {
                s->unkF2 = 1;
            snap:
                s->unk0C.v = s->unkD4.v;
            }
            break;
    }
    d[0] = s->unk00.f[0] - ctx->pos.v[0];
    d[1] = s->unk00.f[1] - ctx->pos.v[1];
    d[2] = s->unk00.f[2] - ctx->pos.v[2];
    if (s->unk100 > 0.0f) {
        s->unk100 -= dt;
        if (s->unk100 < 0.0f) {
            s->unk100 = 0.0f;
        }
    }
    if (tracking) {
        s->unk28 = vec3Length(d);
        if (vec3Dot(d, ctx->fwd.v) >= 0.0f) {
            u8 near;
            turn = 1.0f;
            k = grid->scale + 0.1f;
            near = 0;
            if (D_main_bss_80138D1C->unk08 >= 4 || (D_main_bss_80138D1C->unk00 & 0x10)) {
                near = 1;
            }
            if (near) {
                if (k < 3.0f) {
                    k = 3.0f;
                }
                if (s->unk28 <= k) {
                    s->unk30 = vec3Length(&vel[9]);
                    if (s->unk18 + 1.0f < s->unk30) {
                        s->unk30 = s->unk18 + 1.0f;
                    }
                } else if (s->unk28 >= 18.0f) {
                    s->unk30 = s->unk18 + 1.0f;
                } else {
                    s->unk30 = 0.0f;
                }
            } else {
                if (s->unk100 > 0.0f) {
                    lvl = s->unk34 + 4.0f;
                } else {
                    lvl = 3.0f;
                }
                if (k < lvl) {
                    k = lvl;
                }
                if (s->unk28 <= k) {
                    s->unk30 = vec3Length(&vel[9]);
                    if (s->unk100 > 0.0f) {
                        s->unk30 = s->unk30 - s->unk30 / 0.075f;
                    } else {
                        s->unk100 = s->unk34 + 2.0f;
                    }
                    if (s->unk18 + 1.0f < s->unk30) {
                        s->unk30 = s->unk18 + 1.0f;
                    }
                } else if (s->unk28 >= 18.0f) {
                    s->unk30 = s->unk18 + 1.0f;
                } else if (s->unk100 == 0.0f) {
                    s->unk30 = 0.0f;
                } else {
                    s->unk100 = 0.0f;
                }
            }
        } else {
            turn = s->unk38;
            s->unk30 = 0.0f;
        }
    } else {
        s->unk30 = 0.0f;
        turn = 1.0f;
        s->unk28 = 1000000.0f;
    }
    if (s->unk20 != s->unk3C) {
        s->unk40 -= dt;
        if (s->unk40 > 0.0f) {
            s->unk20 += s->unk44 * dt;
        } else {
            s->unk20 = s->unk3C;
        }
    } else {
        if (s->unk30 == 0.0f && s->unk2C == 0.0f) {
            lvl = 0.0f;
        } else if (s->unk30 == 0.0f && s->unk2C != 0.0f) {
            lvl = s->unk2C;
        } else if (s->unk30 != 0.0f && s->unk2C == 0.0f) {
            lvl = s->unk30;
        } else {
            lvl = (s->unk30 < s->unk2C) ? s->unk2C : s->unk30;
        }
        if (lvl != 0.0f) {
            s->unk3C = lvl;
            if (lvl < 1.0f) {
                s->unk3C = 1.0f;
            }
            if (s->unk3C > s->unk20) {
                s->unk40 = (s->unk34 + s->unk34) * 0.5f;
            } else {
                s->unk40 = s->unk34 * 0.5f;
            }
            s->unk44 = (s->unk3C - s->unk20) / s->unk40;
        } else if (s->unk3C != s->unk18) {
            s->unk3C = s->unk18;
            if (s->unk3C < 1.0f) {
                s->unk3C = 1.0f;
            }
            if (s->unk3C > s->unk20) {
                s->unk40 = (s->unk34 + s->unk34) * 0.5f;
            } else {
                s->unk40 = s->unk34 * 1.8f * 0.5f;
            }
            s->unk44 = (s->unk3C - s->unk20) / s->unk40;
        } else {
            s->unk20 = s->unk3C;
        }
    }
    d[0] = s->unk0C.f[0] - ctx->pos.v[0];
    d[1] = s->unk0C.f[1] - ctx->pos.v[1];
    d[2] = s->unk0C.f[2] - ctx->pos.v[2];
    lvl = vec3Length(d);
    zero = 0.0f;
    if (lvl != zero) {
        normalize_vector(d);
        ang = constMinusSinfApprox(vec3Dot(d, ctx->fwd.v)) * 57.29578f;
        if (ang != zero) {
            if (s->unk24 * turn * dt < ang) {
                ang = s->unk24 * turn * dt;
            }
            vec3Cross(c, ctx->fwd.v, d);
            quatFromAxisAngleSafe(q, c, ang);
            rotateVec3ByQuat(q, ctx->fwd.v, c);
            ctx->fwd = *(struct UnkVec3f *)c;
            rotateVec3ByQuat(q, ctx->up.v, c);
            ctx->up = *(struct UnkVec3f *)c;
            orthonormalizeFrameAndSnapToZero((Vec3f *)ctx);
            s->unkF4 = zero;
        } else {
            s->unkF4 += dt;
            if (s->unkF8 < lvl && s->unkF4 > 0.5f) {
                quatFromAxisAngle(q, ctx->up.v, ((f32)(rand() & 0x7F) - 64.0f) / (64.0f / (s->unk24 * dt)));
                rotateVec3ByQuat(q, ctx->fwd.v, c);
                ctx->fwd = *(struct UnkVec3f *)c;
                rotateVec3ByQuat(q, ctx->up.v, c);
                ctx->up = *(struct UnkVec3f *)c;
                orthonormalizeFrameAndSnapToZero((Vec3f *)ctx);
            }
        }
        s->unkF8 = lvl;
    }
    ctx->vel.v[0] = ctx->fwd.v[0] * s->unk20;
    ctx->vel.v[1] = ctx->fwd.v[1] * s->unk20;
    ctx->vel.v[2] = ctx->fwd.v[2] * s->unk20;
    ctx->pos.v[0] += ctx->vel.v[0] * dt;
    ctx->pos.v[1] += ctx->vel.v[1] * dt;
    ctx->pos.v[2] += ctx->vel.v[2] * dt;
    d[0] = 0.0f;
    d[1] = 1.0f;
    d[2] = 0.0f;
    vec3Cross(t, ctx->up.v, ctx->fwd.v);
    vec3Cross(e, d, ctx->fwd.v);
    lvl = vec3Length(e);
    if (lvl > 0.000001f) {
        e[0] /= lvl;
        e[1] /= lvl;
        e[2] /= lvl;
        vec3Cross(d, ctx->fwd.v, e);
        normalize_vector(d);
        ang = -sinfApprox(vec3Dot(t, d)) * 57.29578f;
        if (fabsfAsm(ang) > s->unk24 * dt) {
            f32 lim = s->unk24 * dt;
            if (ang < 0.0f) {
                lim = -lim;
            }
            ang = lim;
        }
        quatFromAxisAngle(q, ctx->fwd.v, ang);
        rotateVec3ByQuat(q, ctx->up.v, e);
        ctx->up = *(struct UnkVec3f *)e;
    }
    if (ground <= ctx->pos.v[1]) {
    send:
        msg.kind = 6;
        msg.unk00 = 0xFFFF;
        msg.unk02 = 0xFFFF;
        slotDispatcherIter(arg0->unk198, 9, (UNIDENTIFIED_TYPE *)&msg);
    } else if (grid->cells[3][1] == 0 && s->unkF0 != 0xFFFF) {
        struct UnkType4Npc **o = (struct UnkType4Npc **)getNpcContextByIndex(s->unkF0)->unk0C;
        if (o != NULL) {
            lvl = 3.0f - (*o)->unk48;
            if (lvl > 0.0f) {
                msg5.unk00 = 0xFFFF;
                msg5.unk02 = 0xFFFF;
                msg5.unk04 = 0;
                msg5.unk06 = lvl * 66.666664f;
                msg5.unk08 = 0;
                slotDispatcherIter(s->unkF0, 5, (UNIDENTIFIED_TYPE *)&msg5);
            }
        }
        goto send;
    }
}
#endif

void clearObjectField112(struct UnkType1Actor *arg0) {
    arg0->unk112 = 0;
}


s32 initActorAsType1(struct UnkType1Actor *arg0, struct UnkType1Src *arg1, f32 arg2, f32 arg3, f32 arg4, f32 arg5,
                     f32 arg6) {
    struct UnkType1Anim *s = (struct UnkType1Anim *)&arg0->sub;
    struct UnkVec3f *pos;

    arg0->unk112 = 1;
    s->unk24 = arg1;
    s->unk28 = 0;
    s->unk00 = arg1->unk1C;
    s->unk04 = arg1->unk20;
    s->unk08 = arg1->unk20 + arg1->unk1C;
    s->unk14 = 0.0f;
    s->unk10 = 0.0f;
    s->unk0C = 0.0f;
    s->unk34 = 0;
    s->unk18.v[2] = 0.0f;
    s->unk18.v[0] = 0.0f;
    s->unk18.v[1] = 1.0f;
    s->unk48 = arg2;
    s->unk50 = arg2;
    s->unk2C = arg2 / arg1->unk24;
    s->unk104 = 0.0f;
    s->unk30 = arg3 * s->unk2C;
    s->unkFC = 0;
    s->unkFE = 0;
    if (1.0f < s->unk30) {
        s->unk30 = 0.0f;
    }
    if (arg1->unk28 != 0) {
        s->unk40 = arg1->unk2C->time;
    } else {
        s->unk40 = 10.0f;
    }
    s->unk3C = 0;
    s->unk44 = arg6;
    s->unk38 = 0.0f;
    pos = getNpcContextField8(arg0->unk198);
    setupActorAnchorTransformType1(s, arg1->unk10, pos, &s->unk0C, s->unk30);
    s->unkA8 = 0.0f;
    s->unk60 = 0.0f;
    s->unk64 = 0.0f;
    s->unk68 = 0.0f;
    s->unk6C = 0.0f;
    s->unk88 = 0.0f;
    s->unk98 = 0.0f;
    s->unk9C = 0.0f;
    s->unkA0 = 0.0f;
    s->unk90 = 0.0f;
    s->unk70 = 2.0f;
    s->unk74 = 0.05f;
    s->unk78 = 0.022f;
    s->unk80 = 0.5f;
    s->unk84 = 0.5f;
    quatFromCardinalAxis(s->unkBC, 2, s->unkA8);
    s->unkB0 = 0.0f;
    s->unkB4 = 0.0f;
    s->unkB8 = 0.0f;
    s->unk7C = 0.0f;
    s->unkDC = arg4;
    s->unkCC = 360.0f;
    s->unkE0 = arg5;
    s->unkD0 = *pos;
    s->unkE8 = 0.0f;
    s->unkF4 = 0.0f;
    s->unkF8 = 0.0f;
    return 1;
}

u8 initActorAsType1WithAnchor(struct UnkType1Actor *arg0, struct UnkType1Src *arg1, f32 arg2, f32 arg3, f32 arg4,
                               f32 arg5, f32 arg6) {
    struct UnkType1Anim *s = (struct UnkType1Anim *)&arg0->sub;

    arg0->unk112 = 1;
    s->unk24 = arg1;
    s->unk28 = 0;
    s->unk00 = arg1->unk1C;
    s->unk04 = arg1->unk20;
    s->unk08 = arg1->unk20 + arg1->unk1C;
    s->unk14 = 0.0f;
    s->unk10 = 0.0f;
    s->unk0C = 0.0f;
    s->unk34 = 0;
    s->unk18.v[2] = 0.0f;
    s->unk18.v[0] = 0.0f;
    s->unk18.v[1] = 1.0f;
    s->unk48 = arg2;
    s->unk50 = arg2;
    s->unk2C = arg2 / arg1->unk24;
    s->unk104 = 0.0f;
    s->unk30 = arg3 * s->unk2C;
    s->unkFC = 0;
    s->unkFE = 0;
    if (1.0f < s->unk30) {
        s->unk30 = 0.0f;
    }
    if (arg1->unk28 != 0) {
        s->unk40 = arg1->unk2C->time;
    } else {
        s->unk40 = 10.0f;
    }
    s->unk3C = 0;
    s->unk44 = arg6;
    s->unk38 = 0.0f;
    setupActorAnchorTransformType1(s, arg1->unk10, getNpcContextField8(arg0->unk198), &s->unk0C, s->unk30);
    s->unkF4 = 0.0f;
    s->unkF8 = 0.0f;
    return 1;
}

s32 setType1ActorVelocity(struct UnkType1Actor *arg0, f32 arg1, f32 arg2, f32 arg3) {
    struct UnkType1Sub *sub;

    if (arg0->unk112 == 1) {
        sub = &arg0->sub;
        sub->unk7C = arg2;
        sub->unkCC = arg3;
        sub->unk60 = arg1 * 0.25f;
        return 1;
    }
    return 0;
}

f32 setType1ActorField40(struct UnkType1Actor *arg0, f32 arg1) {
    f32 old = 0.0f;

    if (arg0->unk112 == 1) {
        old = arg0->sub.unk38;
        arg0->sub.unk38 = arg1;
    }
    return old;
}

s32 initActorAsType2(struct UnkType1Actor *arg0, s32 arg1, f32 arg2, f32 arg3) {
    struct UnkType1Sub *sub = &arg0->sub;
    f32 zero;

    arg0->unk112 = 2;
    sub->unk00 = *(struct UnkType1Vec3 *)((u8 *)getNpcContextField8(arg0->unk198) + 0xC);
    sub->unk18 = 0;
    zero = *(f32 *)&sub->unk18;
    sub->unk10 = arg3;
    sub->unk0C = arg3;
    sub->unk14 = arg2;
    sub->unk30 = arg1;
    sub->unk35 = 0;
    sub->unk34 = 0;
    sub->unk28 = zero;
    sub->unk24 = zero;
    sub->unk20 = zero;
    sub->unk1C = zero;
    sub->unk2C = zero;
    return 1;
}

s32 setType2ActorVelocity(struct UnkType1Actor *arg0, f32 arg1, f32 arg2, f32 arg3, f32 arg4, f32 arg5) {
    struct UnkType1Sub *sub;

    if (arg0->unk112 == 2) {
        sub = &arg0->sub;
        sub->unk18 = 0;
        sub->unk24 = arg1;
        sub->unk28 = arg2;
        sub->unk1C = arg3;
        sub->unk20 = arg4;
        sub->unk2C = arg5;
        return 1;
    }
    return 0;
}

s32 initActorAsType3(struct UnkType1Actor *arg0, s32 arg1, f32 arg2, f32 arg3) {
    struct UnkType1Sub *sub = &arg0->sub;
    f32 zero;

    arg0->unk112 = 3;
    sub->unk00 = *(struct UnkType1Vec3 *)((u8 *)getNpcContextField8(arg0->unk198) + 0xC);
    sub->unk18 = 0;
    zero = *(f32 *)&sub->unk18;
    sub->unk10 = arg3;
    sub->unk0C = arg3;
    sub->unk14 = arg2;
    sub->unk30 = arg1;
    sub->unk35 = 0;
    sub->unk34 = 0;
    sub->unk28 = zero;
    sub->unk24 = zero;
    sub->unk20 = zero;
    sub->unk1C = zero;
    sub->unk2C = zero;
    return 1;
}

s32 setType3ActorParams(struct UnkType1Actor *arg0, f32 arg1, f32 arg2, f32 arg3, f32 arg4, f32 arg5) {
    struct UnkType1Sub *sub;

    if (arg0->unk112 == 3) {
        sub = &arg0->sub;
        sub->unk18 = 0;
        sub->unk24 = arg1;
        sub->unk28 = arg2;
        sub->unk1C = arg3;
        sub->unk20 = arg4;
        sub->unk2C = arg5;
        return 1;
    }
    return 0;
}

s32 executeActorType1Effect(struct UnkType1Actor *, f32);
void executeActorType4Effect(struct UnkType1Actor *, f32);

void dispatchEffectByActorType(struct UnkType1Actor *arg0, f32 arg1) {
    switch (arg0->unk112) {
        case 1:
            executeActorType1Effect(arg0, arg1);
            break;
        case 2:
            executeActorType2Effect(arg0, arg1);
            break;
        case 3:
            executeActorType3Effect(arg0, arg1);
            break;
        case 4:
            executeActorType4Effect(arg0, arg1);
            break;
    }
}

s32 setType1ActorParams(struct UnkType1Actor *arg0, f32 arg1, u8 arg2, u8 arg3, u8 arg4, s32 arg5) {
    if (arg0->unk112 == 1) {
        arg0->unk10C = arg1;
        arg0->unk104 = arg2;
        arg0->unk105 = arg3;
        arg0->unk106 = arg4;
        arg0->unk108 = arg5;
        return 1;
    }
    return 0;
}

void updateObjectFlags110(struct UnkType1Actor *arg0, s32 arg1, s32 arg2) {
    arg0->unk110 = (arg0->unk110 | arg1) & ~arg2;
}

void resetType1FxFields(struct UnkType1Actor *arg0) {
    if (arg0->unk112 == 1) {
        arg0->unkFC = 0;
        arg0->unk100 = 1.0f;
    }
}

void updateType1AnimRamp(struct UnkType1Actor *arg0, f32 arg1, f32 arg2, f32 arg3, u8 arg4) {
    struct UnkType1Ramp *ramp;

    if (arg0->unk112 == 1) {
        ramp = (struct UnkType1Ramp *)&arg0->sub;
        if (arg4 == 1) {
            ramp->unk50 = ramp->unk48 * arg1;
        } else {
            ramp->unk50 = arg1;
        }
        if (ramp->unk50 < arg2) {
            ramp->unk50 = arg2;
        }
        ramp->unk4C = ramp->unk48;
        ramp->unk54 = ramp->unk50 - ramp->unk48;
        if (ramp->unk54 != 0.0f) {
            ramp->unk58 = 0.0f;
            if (0.0f < arg3) {
                ramp->unk5C = 1.0f / arg3;
                return;
            }
            ramp->unk48 = ramp->unk50;
            ramp->unk2C = ramp->unk50 / ramp->unk24->unk24;
        }
    }
}

f32 getActorCurrentValueByType(struct UnkType1Actor *arg0) {
    switch (arg0->unk112) {
        case 1:
            return arg0->sub.unk48;
        case 4:
            return arg0->sub.unk20;
    }
    return 0.0f;
}

struct UnkType1Frame {
    u8 pad00[0x14];
    f32 unk14;
    u8 pad18[0xCC];
    f32 unkE4;
    f32 unkE8;
    f32 unkEC;
    f32 unkF0;
};

void mat34CrossRowsAndCopyPos(Mat4x3, Mat4x3, f32);
void rotateVec3ByMat3x3(Mat4x3, Vec3f, Vec3f);
f32 sinf(f32);

void syncType1ActorFrameToAnchorIfZeroGate(struct UnkType1Actor *arg0, Vec3f arg1) {
    Mat4x3 m;
    Mat4x3 inv;
    Vec3f v;
    struct UnkType1Frame *f;
    f32 ang;
    f32 s;

    if (arg0->unk112 == 1) {
        f = (struct UnkType1Frame *)&arg0->sub;
        if (f->unkE8 == 0.0f) {
            mat34CrossRowsAndCopyPos(m, getNpcContextField8(arg0->unk198), 1.0f);
            mat3x3InverseInto(inv, m);
            rotateVec3ByMat3x3(inv, arg1, v);
            if (v[0] == 0.0f && v[1] == 0.0f) {
                return;
            }
            normalize_vector(v);
            ang = atan2Approx(v[0], v[1]);
            s = sinf(ang + ang);
            ang *= 57.29578f;
            f->unkE4 = ang;
            ang = s * 45.0f;
            f->unkE8 = vec3Length(arg1);
            f->unkEC = 0.0f;
            f->unkF0 = 0.5f;
            f->unk14 += ang;
        }
    }
}

u16 findNpcInScaledBoxRegionExcludingPair(void *, u16, f32, u16, u16, s32);
extern u16 D_main_bss_8013957C;

u8 spawnNpcAnchoredEffectSlot(struct UnkType1Actor *arg0, f32 arg1, s32 arg2) {
    struct UnkSlotEvent5 ev5;
    u16 ev6;
    s32 ret;
    u16 idx;

    ret = 0;
    idx = findNpcInScaledBoxRegionExcludingPair(getNpcContextField8(arg0->unk198), arg0->unk198, arg1, 0xFFFF,
                                                D_main_bss_8013957C, 0);
    if (idx != 0xFFFF) {
        ev6 = arg0->unk198;
        slotDispatcherIter(idx, 6, (UNIDENTIFIED_TYPE *)&ev6);
        if (arg2 != 0) {
            ev5.unk00 = 0xFFFF;
            ev5.unk02 = 0xFFFF;
            ev5.unk04 = 7;
            ev5.unk06 = arg2;
            ev5.unk08 = 0;
            slotDispatcherIter(idx, 5, (UNIDENTIFIED_TYPE *)&ev5);
        }
        ret = 1;
    }
    return ret;
}

struct UnkModelAnimation {
    void *unk00;
    u8 pad04[0x20];
};

extern struct UnkModelAnimation D_mission_overlay_8010C4A0[];

void *load_asset(char *);
void model_animation_offset_convert(void *);

extern u8 D_mission_overlay_8010C4A4[];

void *load_model_animation(char *name) {
    s32 i;
    s32 freeSlot;
    s32 off;
    void **slot;
    void *p;

    i = 0;
    freeSlot = -1;
    for (; i < 16; i++) {
        if (D_mission_overlay_8010C4A0[i].unk00 != NULL) {
            if (rs_strcmp(D_mission_overlay_8010C4A0[i].pad04, (u8 *)name) == 0) {
                return D_mission_overlay_8010C4A0[i].unk00;
            }
        } else {
            freeSlot = i;
        }
    }
    if (freeSlot == -1) {
        return NULL;
    }
    off = freeSlot * 0x24;
    rs_strcpy(D_mission_overlay_8010C4A4 + off, (u8 *)name);
    p = load_asset(name);
    slot = (void **)(D_mission_overlay_8010C4A4 - 4 + off);
    *slot = p;
    model_animation_offset_convert(*slot);
    return *slot;
}
s32 resetModelAnimSlotTable(void);

s32 reset_model_animations(void) {
    s32 i;

    resetModelAnimSlotTable();
    for (i = 15; i >= 0; i--) {
        D_mission_overlay_8010C4A0[i].unk00 = NULL;
    }
    return 1;
}

void rs_free(void *);

s32 reset_and_free_model_animations(void) {
    s32 i;

    for (i = 0; i < 16; i++) {
        if (D_mission_overlay_8010C4A0[i].unk00 != NULL) {
            rs_free(D_mission_overlay_8010C4A0[i].unk00);
        }
        D_mission_overlay_8010C4A0[i].unk00 = NULL;
    }
    resetModelAnimSlotTable();
    return 1;
}

s32 checkObjectiveHandles(f32 arg0) {
    s32 i;
    struct simpleCheckHandle *e;

    for (i = 0, e = simpleCheckHandles; i < 0x30; i++, e++) {
        if (e->active != 1) continue;

        switch (e->checkType) {
            case 0:
                if ((e->checks.boolcount.objectiveBooleanIndex != 0) && (gObjectiveBooleans[e->checks.boolcount.objectiveBooleanIndex - 1] != e->checks.boolcount.objectiveBooleanValue)) continue;
                if (e->checks.boolcount.objectiveCountIndex == 0) break;
                if ((e->checks.boolcount.unk07 == 0) && (gObjectiveCounts[e->checks.boolcount.objectiveCountIndex - 1] < e->objectiveCountValue)) continue;
                if (e->checks.boolcount.unk07 != 1) break;
                if (gObjectiveCounts[e->checks.boolcount.objectiveCountIndex - 1] >= e->objectiveCountValue) continue;
                break;
            case 1:
                e->checks.timer.timer -= arg0;
                if (e->checks.timer.timer > 0.0f) continue;
                break;
            default:
                continue;
        }
        e->active = 0;
        if (e->unk0D == 0) {
            e->handle();
        }
    }
    return 1;
}

s32 initializeObjectiveHandles(void) {
    s32 var_v1;

    for (var_v1 = 0x2F; var_v1 >= 0; var_v1--) {
        simpleCheckHandles[var_v1].active = 0;
    }
    return 1;
}

s32 addBooleanCountHandle(void (*handle)(), u8 booleanIndex, u8 booleanValue, u8 checkIndex, u32 checkCount, u8 arg5) {
    s32 var_v1;

    for (var_v1 = 0; var_v1 < 0x30; var_v1++) {
        if (simpleCheckHandles[var_v1].active == 0) break;
    }

    if (var_v1 == 0x30) {
        return 0;
    } else { 
        simpleCheckHandles[var_v1].active = 1;
        simpleCheckHandles[var_v1].unk0D = 0;
        simpleCheckHandles[var_v1].checkType = 0;
        simpleCheckHandles[var_v1].handle = handle;
        simpleCheckHandles[var_v1].checks.boolcount.objectiveBooleanIndex = booleanIndex;
        simpleCheckHandles[var_v1].checks.boolcount.objectiveBooleanValue = booleanValue;
        simpleCheckHandles[var_v1].checks.boolcount.objectiveCountIndex = checkIndex;
        simpleCheckHandles[var_v1].objectiveCountValue = checkCount;
        simpleCheckHandles[var_v1].checks.boolcount.unk07 = arg5;
        return 1;
    }
}

s32 addTimerHandle(void (*handle)(), f32 timerValue) {
    s32 var_v1;

    for (var_v1 = 0; var_v1 < 0x30; var_v1++) {
        if (simpleCheckHandles[var_v1].active == 0) break;
    }

    if (var_v1 == 0x30) {
        return 0;
    } else {
        simpleCheckHandles[var_v1].active = 1;
        simpleCheckHandles[var_v1].unk0D = 0;
        simpleCheckHandles[var_v1].checkType = 1;
        simpleCheckHandles[var_v1].handle = handle;
        simpleCheckHandles[var_v1].checks.timer.timer = timerValue;
        return 1;
    }
}

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0F3E90", fake_func_800FA248);

/* Trailing .rodata padding words that followed D_mission_overlay_800A8F64 (0.5f, now a C literal). */
__asm__(".section .rodata\n"
        "    .word 0xAFBF002C\n"
        "    .word 0xAFBE0028\n"
        ".section .text");
