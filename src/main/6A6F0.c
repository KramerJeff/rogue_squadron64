#include "common.h"
#include "PR/ultratypes.h"

INCLUDE_ASM("asm/nonmatchings/main/6A6F0", collideSegmentAgainstObjectNodes);

static inline f32 sqrtfAsm(f32 x) { f32 r; __asm__ volatile("sqrt.s %0,%1" : "=f"(r) : "f"(x)); return r; }

struct SegmentSphereHit {
    f32 pos[3];     /* 0x00 */
    f32 delta[3];   /* 0x0C */
    f32 t;          /* 0x18 */
    f32 distance;   /* 0x1C */
    f32 unk20;      /* 0x20 */
    s32 unk24;      /* 0x24 */
};

f32 *intersectSegmentWithObjectSphere(u8 **, u8 *, f32 *, f32 *);
s32 collideSegmentAgainstObjectNodes(u8 **, f32 *, f32 *, struct SegmentSphereHit *);
void normalize_vector(f32 *);

s32 findSegmentObjectSphereHit(u8 **obj, f32 *p, f32 *d, struct SegmentSphereHit *out) {
    f32 *s;
    f32 dx, dy, dz;
    f32 b2, b, aa, dd, t, q;
    f32 len;

    s = intersectSegmentWithObjectSphere(obj, *obj + 0x48, p, d);
    if (s != NULL) {
        if (*(s32 *)(*obj + 0x58) == 0) {
            if (out != NULL) {
                dx = s[0] - p[0];
                dy = s[1] - p[1];
                dz = s[2] - p[2];
                b = dx * d[0] + dy * d[1] + dz * d[2];
                dd = dx * dx + dy * dy + dz * dz;
                aa = d[0] * d[0] + d[1] * d[1] + d[2] * d[2];
                b2 = b * b;
                dd = s[3] - dd + b2 / aa;
                len = sqrtfAsm(aa);
                q = sqrtfAsm(dd);
                b = b / len - q;
                out->t = b / len;
                out->pos[0] = p[0] + d[0] * out->t;
                out->pos[1] = p[1] + d[1] * out->t;
                out->pos[2] = p[2] + d[2] * out->t;
                out->delta[0] = s[0] - out->pos[0];
                out->delta[1] = s[1] - out->pos[1];
                out->delta[2] = s[2] - out->pos[2];
                normalize_vector(out->delta);
                out->distance = sqrtfAsm((d[0] * d[0] + d[1] * d[1] + d[2] * d[2]) * out->t * out->t);
                t = sqrtfAsm(s[3]);
                out->unk20 = s[3] * 4.1887903f * t;
                out->unk24 = 0;
            }
            return 1;
        }
        if (collideSegmentAgainstObjectNodes(obj, p, d, out) != 0) {
            return 1;
        }
    }
    return 0;
}

f32 projectPointOntoObjectSphereHit(u8 **obj, f32 *p, f32 *d) {
    f32 *s;
    f32 dx, dy, dz;
    f32 b2, b, aa, dd, q;
    f32 len;

    s = intersectSegmentWithObjectSphere(obj, *obj + 0x48, p, d);
    if (s != NULL) {
        dx = s[0] - p[0];
        dy = s[1] - p[1];
        dz = s[2] - p[2];
        b = dx * d[0] + dy * d[1] + dz * d[2];
        dd = dx * dx + dy * dy + dz * dz;
        aa = d[0] * d[0] + d[1] * d[1] + d[2] * d[2];
        b2 = b * b;
        dd = s[3] - dd + b2 / aa;
        len = sqrtfAsm(aa);
        q = sqrtfAsm(dd);
        b = b / len - q;
        return b / len;
    }
    return -1.0f;
}

void transformVec3ByMat34(void *, void *, void *);

void transformMeshPartIntoWorld(u8 *arg0, void *arg1) {
    transformVec3ByMat34(arg0 + 0x28, *(u8 **)arg0 + 0x4C, arg1);
}

INCLUDE_ASM("asm/nonmatchings/main/6A6F0", fake_func_8006ACA4);

const u32 D_main_8003C8FC = 0x46327180;
