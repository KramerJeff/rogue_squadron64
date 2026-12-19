#define computeAttachPointTransform rs64t_awing_attach
#define accumulateVectorInObjectFrame rs64t_awing_accumulate
#define quatFromAxisAngle rs64t_awing_quat
#define rotateVec3ByQuat rs64t_awing_rotate
#define dispatchCueByCategory rs64t_awing_cue
#include "mission_overlay/player_awing.c"

static int awingQuatCalls;
static f32 awingQuatDegrees;

s32 rs64t_awing_attach(struct MeshInstance *inst, char *name, s32 index, f32 *out, Mat4x3 m, s32 flags) {
    (void)inst;
    (void)name;
    (void)index;
    (void)out;
    (void)m;
    (void)flags;
    return 0;
}

void rs64t_awing_accumulate(f32 *out, f32 *local, void *object) {
    (void)out;
    (void)local;
    (void)object;
}

void rs64t_awing_quat(Vec4f q, Vec3f axis, f32 degrees) {
    (void)q;
    (void)axis;
    awingQuatCalls++;
    awingQuatDegrees = degrees;
}

void rs64t_awing_rotate(Vec4f q, Vec3f in, Vec3f out) {
    (void)q;
    (void)in;
    (void)out;
}

s32 rs64t_awing_cue(s32 a, u16 slot, f32 *pos, f32 *scale, s32 b, f32 c, f32 d) {
    (void)a;
    (void)slot;
    (void)pos;
    (void)scale;
    (void)b;
    (void)c;
    (void)d;
    return 0;
}

int rs64t_awing_render(struct NpcContext *self, void *msg) {
    return playerAwingUpdate(self, 4, msg);
}

int rs64t_awing_spawn(struct NpcContext *self, void *arg) {
    return playerAwingUpdate(self, 1, arg);
}

unsigned long rs64t_awing_state_size(void) {
    return sizeof(AwingState);
}

int rs64t_awing_spawned(void *ctx, void *node) {
    AwingState *st = ctx;

    return st->fTrnsL == node && st->fTrnsR == node && (void *)st->fTrnsNodeL == node && (void *)st->rotNodeA == node &&
           st->rotA == node && st->gunR == node && (void *)st->gunNodeR == node && st->lockTarget == 0xFFFF &&
           st->gunPitch == 0.0f && st->targetGunPitch == 0.0f;
}

void rs64t_awing_pose(void *obj, struct meshdef0 *node) {
    poseAwingYawNode(obj, node, 1.0f);
}

int rs64t_awing_gun_yaw(void) {
    static struct CameraObject cam;
    AwingState st;
    ImpV3 muzzle;
    int right;
    int left;

    __builtin_memset(&st, 0, sizeof(st));
    __builtin_memset(&cam, 0, sizeof(cam));
    __builtin_memset(gPlayers, 0, sizeof(struct player_struct));
    cam.viewMode = 3;
    gSceneViewSlots[0].camera = &cam;
    st.gunYawL = -3.0f;
    st.gunYawR = 4.0f;
    awingQuatCalls = 0;
    playerAwingFireBlaster((u8 *)&st, 1, &muzzle);
    right = awingQuatCalls == 1 && awingQuatDegrees == -4.0f * 0.8f;
    awingQuatCalls = 0;
    playerAwingFireBlaster((u8 *)&st, 0, &muzzle);
    left = awingQuatCalls == 1 && awingQuatDegrees == 3.0f * 0.8f;
    return right && left;
}
