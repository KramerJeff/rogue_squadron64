#include "common.h"
#include "player.h"
#include "PR/ultratypes.h"

#include "main/npc_slots.h"
#include "main/craft_npc_spawning.h"
#include "main/musyx_synth.h"
#include "main/streamed_voices_3d_audio.h"
#include "mission_overlay/attached_sound_emitter.h"

typedef struct {
    u16 vol;
    u8 b2;
    u8 b3;
    f32 f4;
    f32 f8;
    f32 minDist;
    f32 maxDist;
    u16 range;
    u16 falloff;
} Emitter3DDesc;

typedef struct {
    u16 type;
    u16 slot;
    u16 descIdx;
    u8 b6;
    u8 pad7;
    u8 source[0x44];
    Emitter3DDesc *desc;
} Emitter3DCtx;


typedef struct {
    u8 pad0[0x10];
    f32 f10;
    u8 pad14[0x10];
    f32 x;
    f32 y;
    f32 z;
} Emitter3DTarget;

extern Emitter3DDesc D_mission_overlay_80109B00[];
extern u16 D_main_bss_80139598;
/* AUDIT: kept, the scalar s32 in main/bss_80130B10.h gives the load a different schedule: the header's type gives DIFF 9 in attached3DSoundEmitterNpcHandler */
extern s32 D_main_bss_80130B58[];

static inline f32 sqrtfAsm(f32 x) { f32 r; __asm__ volatile("sqrt.s %0,%1" : "=f"(r) : "f"(x)); return r; }

s32 attached3DSoundEmitterNpcHandler(struct D_80130BB8_type *npc, u16 action, void *spawnp) {
    Emitter3DSpawn *spawn = spawnp;
    Emitter3DCtx *c;
    Emitter3DDesc *d;
    Emitter3DTarget *t;
    u16 vol;
    u16 id;
    s32 v;
    s32 r;
    f32 dist;
    c = (Emitter3DCtx *)npc->unk04;
    d = c->desc;
    switch (action) {
    case 1:
        c->type = spawn->type;
        c->descIdx = spawn->descIdx;
        c->b6 = 0;
        d = &D_mission_overlay_80109B00[c->descIdx];
        c->desc = d;
        t = getNpcContextField8(c->type);
        if (t == NULL) {
        destroy:
            destroyNpcSlotByIndex(npc->unk16);
            return 1;
        }
        c->slot = findFreeNpcSlotByKey(npc->unk16, c->type);
        if (!(D_main_bss_80130B58[0] & 2) || c->descIdx != 3 || c->type != (u16)getPlayerField2(0)) {
            vol = d->vol;
        } else {
            vol = 0x78;
        }
        play3DSoundEvent((struct Unk3DAudioNode *)c->source, (struct Unk3DVecCopy *)t, (struct Unk3DVecCopy *)&t->x, d->f8, d->f4, 0xF, vol, d->b3, d->b2);
        popNpcSlotFromTail(D_main_bss_80139598, npc);
        return 1;
    case 2:
        destroyNpcSlotChain(c->slot);
        factor5RemoveListNode((struct factor5_list_node *)c->source);
        return 1;
    case 3:
        id = getNextSlotNpcTypeId(c->slot);
        if (id == 0xFFFF) {
            goto destroy;
        }
        t = getNpcContextField8(id);
        if (t == NULL) {
            goto destroy;
        }
        if (id == (u16)getPlayerField2(0) && (D_main_bss_80137F3C.flags & 0x100)) {
            updateActive3DAudioSource(c->source, t, &t->x, 0);
            return 1;
        }
        updateActive3DAudioSource(c->source, t, &t->x, d->b3);
        v = (s32)(-t->f10 * d->falloff + 8192.0f);
        dist = sqrtfAsm(t->x * t->x + t->y * t->y + t->z * t->z);
        v = v + (dist + 0.5f - d->minDist) / (d->maxDist - d->minDist) * d->range;
        if (v >= 0) {
            r = 0x3FFF;
            if (v < 0x4000) {
                r = v;
            }
        } else {
            r = 0;
        }
        v = r;
        safeLookup3DSoundEntry(mostlyMusyxFlagGatedHelper((struct UnkMusyxGatedObject *)c->source), v);
        return 1;
    }
    return 1;
}

INCLUDE_ASM("asm/nonmatchings/mission_overlay/attached_sound_emitter", fake_func_800BF784);

const u32 D_mission_overlay_800A6248[2] = { 0x03A0F021, 0x00801021 };
