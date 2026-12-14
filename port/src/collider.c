#include <math.h>
#include <stddef.h>
#include "PR/ultratypes.h"
#include "hob.h"
#include "main/mesh_objects.h"

extern u8 D_main_bss_80139C90[];
extern u16 gMeshInstanceIdFreeTop;
extern u8 gMeshInstanceIdFreeList[];

static f32 scratch[4];

f32 *transformObjectColliderCenter(struct MeshInstance *inst, f32 *sphere) {
    f32 (*m)[3] = inst->meshdef0[0].mtx;
    f32 *out;
    f32 *col;
    f32 r;
    s16 top;

    if (inst->id != 0) {
        return (f32 *)(D_main_bss_80139C90 + (inst->id - 1) * 16);
    }
    top = (s16)gMeshInstanceIdFreeTop;
    if (top < 0) {
        out = scratch;
    } else {
        inst->id = gMeshInstanceIdFreeList[top];
        gMeshInstanceIdFreeTop = (u16)(top - 1);
        out = (f32 *)(D_main_bss_80139C90 + (inst->id - 1) * 16);
    }
    out[0] = m[0][0] * sphere[1] + m[0][1] * sphere[2] + m[0][2] * sphere[3] + m[3][0];
    out[1] = m[1][0] * sphere[1] + m[1][1] * sphere[2] + m[1][2] * sphere[3] + m[3][1];
    out[2] = m[2][0] * sphere[1] + m[2][1] * sphere[2] + m[2][2] * sphere[3] + m[3][2];
    col = &m[0][0];
    if (inst->flags & 0x400) {
        col += 1;
    } else if (inst->flags & 0x800) {
        col += 2;
    }
    r = sphere[0];
    if (inst->flags & 0x40) {
        r *= 4.0f;
    }
    out[3] = r * (col[0] * col[0] + col[3] * col[3] + col[6] * col[6]);
    return out;
}

f32 *intersectSegmentWithObjectSphere(struct MeshInstance *inst, f32 *sphere, f32 *start, f32 *dir) {
    f32 *c = transformObjectColliderCenter(inst, sphere);
    f32 dx = c[0] - start[0];
    f32 dy = c[1] - start[1];
    f32 dz = c[2] - start[2];
    f32 b = dir[0] * dx + dir[1] * dy + dir[2] * dz;
    f32 dist2 = dx * dx + dy * dy + dz * dz;
    f32 len2;
    f32 disc;
    f32 len;

    if (b < 0.0f && !(dist2 <= c[3])) {
        return NULL;
    }
    len2 = dir[0] * dir[0] + dir[1] * dir[1] + dir[2] * dir[2];
    disc = c[3] - dist2 + b * b / len2;
    if (disc <= 0.0f) {
        return NULL;
    }
    len = sqrtf(len2);
    if (!(b / len - sqrtf(disc) <= len)) {
        return NULL;
    }
    return c;
}
