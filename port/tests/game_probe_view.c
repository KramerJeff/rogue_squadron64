#include "mission_overlay/npc_probe_droid.c"

static u8 probeHeap[0x400];

s32 setEffectIntensity(struct ActorObject *obj, f32 value) {
    return 0;
}

void *rs_malloc(u32 size, u16 flags) {
    (void)size;
    (void)flags;
    __builtin_memset(probeHeap, 0, sizeof(probeHeap));
    return probeHeap;
}

s32 sndAddEmitterEx(struct SndEmitter *em, struct SndFVector *pos, struct SndFVector *vel, f32 a, f32 b, s32 c, u16 d, u16 e, u8 f, u8 g) {
    return 0;
}

s32 createMeshGlows(struct GlowNode *glows, struct MeshInstance *mesh) {
    return 0;
}

int rs64t_probe_spawn(u32 *item, f32 *got, void **frame) {
    static struct NpcContext npc;
    Probe *probe;
    npcProbeDroid(&npc, 1, item);
    probe = (Probe *)npc.ctx;
    got[0] = probe->radius;
    got[1] = probe->mesh->meshdef0[0].mtx[3][0];
    got[2] = probe->mesh->meshdef0[0].mtx[3][1];
    got[3] = probe->mesh->meshdef0[0].mtx[3][2];
    *frame = npc.frame;
    return (void *)probe == (void *)probeHeap;
}

int rs64t_probe_reset(u32 *item) {
    static struct NpcContext npc;
    static Probe probe;
    __builtin_memset(&probe, 0xAA, sizeof(probe));
    probe.rec = (u8 *)item;
    probe.obj = NULL;
    npc.ctx = (void *)&probe;
    initProbeDroidObject(&npc, NULL, NULL);
    return probe.state == 0 && probe.timer == 0.0f;
}
