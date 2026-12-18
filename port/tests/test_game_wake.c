#include "main/explosion_effects.c"

#include <stdio.h>

static int failures;
static void *attachedOffset;
static u16 attachedParent;
static f32 source[4][3];
static u8 state[0x200] __attribute__((aligned(16)));
static u8 white[4] = { 0xFF, 0xFF, 0xFF, 0xFF };

static void check(int ok, const char *what) {
    if (!ok) {
        fprintf(stderr, "FAIL %s\n", what);
        failures++;
    }
}

static struct object_entry wakeEntry;
static struct MeshInstance wakeMesh;

struct MeshInstance *instantiateNamedMeshInstance(char *name) {
    wakeMesh.object_entry = &wakeEntry;
    return &wakeMesh;
}

static u32 emitterPalette;

u16 spawnParticleEmitter(void *tmpl) {
    emitterPalette = ((struct UnkBurstVariantTemplate *)tmpl)->palette;
    return 7;
}

void attachEmitterToNpc(u16 emitter, u16 npc, struct UnkTargetVec3Words *offset, f32 inheritScale) {
    attachedOffset = offset;
    attachedParent = npc;
}

int main(void) {
    struct NpcContext self = { 0 };
    struct UnkTrailTemplate tmpl = { 0 };
    f32 trailOffset[3] = { 1.0f, 2.0f, 3.0f };

    self.ctx = (void *)state;
    tmpl.source = (struct UnkTrailSource *)source;
    tmpl.offset = trailOffset;
    tmpl.parent = 5;
    tmpl.color = white;
    tmpl.halfWidth = 1.0f;
    tmpl.rate = 1.0f;
    tmpl.size = 1.0f;
    npcWakeUpdate(&self, 1, &tmpl);
    check(attachedParent == 5, "wake attaches its debris burst to the parent npc");
    check(attachedOffset == (void *)trailOffset, "wake passes the trail offset pointer whole");
    {
        f32 pos[3] = { 0 };

        spawnDirectionalDebrisBurstAnchored(5, pos, NULL, 1.0f, 0.3f, (u8 *)gSmokeColorRamp);
        check((uintptr_t)emitterPalette == (uintptr_t)(u8 *)gSmokeColorRamp, "smoke ramp survives the emitter's 32-bit palette word");
        spawnDirectionalDebrisBurstAnchored(5, pos, NULL, 1.0f, 0.3f, (u8 *)gSmokeColorRampAlt);
        check((uintptr_t)emitterPalette == (uintptr_t)(u8 *)gSmokeColorRampAlt, "alternate smoke ramp survives the emitter's 32-bit palette word");
    }
    if (failures == 0) {
        printf("test_game_wake: ok\n");
    }
    return failures != 0;
}
