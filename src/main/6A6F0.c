#include "common.h"
#include "PR/ultratypes.h"
#include "common_types.h"
#include "hob.h"
#include "main/1D000.h"
#include "main/192E0.h"
#include "main/bss_80139020.h"

static inline f32 sqrtfAsm(f32 x) { f32 r; __asm__ volatile("sqrt.s %0,%1" : "=f"(r) : "f"(x)); return r; }

/* One collision shape of a HOB object (the list at object_entry->header_end_offset, ended by node 0xFF). */
struct ObjCollShape {
    u8 type;        /* 0x00: 0 box, 1 vertical cylinder */
    u8 node;        /* 0x01: meshdef0 index whose matrix places the shape; 0xFF ends the list */
    u8 pad02[2];
    f32 min[3];     /* 0x04: box min corner / cylinder base centre */
    f32 max[3];     /* 0x10: box max corner / cylinder height, squared radius */
}; /* size 0x1C */

/* A named node of a HOB object (the list at object_entry unknown_offsets[0], ended by an empty name). */
struct ObjNamedNode {
    char name[8];   /* 0x00 */
    u8 pad08;
    u8 node;        /* 0x09 */
}; /* size 0x0A */

struct SegmentSphereHit {
    struct Struct3f pos;        /* 0x00 */
    f32 delta[3];               /* 0x0C */
    f32 t;                      /* 0x18 */
    f32 distance;               /* 0x1C */
    f32 unk20;                  /* 0x20 */
    struct ObjNamedNode *part;  /* 0x24 */
};

f32 *intersectSegmentWithObjectSphere(struct D_main_bss_801394E8_type *, f32 *, struct Struct3f *, f32 *);

/*
 * World matrix of a mesh instance node: its own matrix composed with every parent's, alternating between the two
 * caller buffers. Inline in the original: the inlined argument gives the target's `(i * 0x4C + obj) + 0xC` node
 * address and the early `&bufs` / `k = 0`.
 * The parent links of an instance's nodes point at other meshdef0_inner entries of the same instance (see
 * instantiateNamedMeshInstance in main/56F50.c); hob.h types them as `struct meshdef0 *`, whose first member is the
 * inner struct, hence the conversions.
 */
static inline f32 (*objNodeWorldMatrix(struct meshdef0_inner *node, f32 (*bufs)[4][3]))[3] {
    s32 k = 0;
    f32 (*src)[3];
    f32 (*tmp)[3];

    if (node->unknown_meshdef0_pointer0 == NULL) {
        return node->mtx;
    }
    src = node->mtx;
    node = (struct meshdef0_inner *)node->unknown_meshdef0_pointer0;
    do {
        k++;
        tmp = bufs[k & 1];
        mat3x4Multiply(node->mtx, src, tmp);
        node = (struct meshdef0_inner *)node->unknown_meshdef0_pointer0;
        src = tmp;
    } while (node != NULL);
    return tmp;
}

/*
 * Segment p + s * d (0 <= s <= 1) against the object's collision shapes (boxes and vertical cylinders, each placed
 * by one node's world matrix). Fills out (if not NULL) with the first hit of the first shape that is hit.
 * x/y/z/w/t are reused for several values each, as in the original (their registers depend on it). This also keeps
 * an original quirk: in the cylinder's cap test y (the top height) is overwritten before the side test reads it.
 */
s32 collideSegmentAgainstObjectNodes(struct D_main_bss_801394E8_type *obj, struct Struct3f *p, f32 *d,
                                     struct SegmentSphereHit *out) {
    f32 bufs[2][4][3];
    f32 a[3];
    f32 b[3];
    s32 curNode;
    s32 face;
    struct ObjCollShape *shape;
    struct ObjNamedNode *names;
    f32 (*m)[3];
    f32 *col;
    f32 x, y, z, w, t;
    f32 tmin, tmax;
    f32 sq;

    curNode = 0;
    m = obj->meshdef0[0].mtx;
    for (shape = (struct ObjCollShape *)obj->object_entry->header_end_offset; shape->node != 0xFF; shape++) {
        if (shape->node != curNode) {
            curNode = shape->node;
            m = objNodeWorldMatrix(&obj->meshdef0[curNode], bufs);
        }
        if (shape->type == 0) {
            transformVec3ByMat34(m, shape->min, a);
            a[0] -= p->x;
            a[1] -= p->y;
            a[2] -= p->z;
            transformVec3ByMat34(m, shape->max, b);
            b[0] -= p->x;
            b[1] -= p->y;
            b[2] -= p->z;

            z = 1.0f / sqrtfAsm(m[0][0] * m[0][0] + m[1][0] * m[1][0] + m[2][0] * m[2][0]);
            x = m[0][0] * z;
            y = m[1][0] * z;
            z = z * m[2][0];
            w = x * d[0] + y * d[1] + z * d[2];
            if (w != 0.0f) {
                if (w >= 0.0f) {
                    face = 0;
                    tmin = (x * a[0] + y * a[1] + z * a[2]) / w;
                    tmax = (x * b[0] + y * b[1] + z * b[2]) / w;
                } else {
                    face = 3;
                    tmax = (x * a[0] + y * a[1] + z * a[2]) / w;
                    tmin = (x * b[0] + y * b[1] + z * b[2]) / w;
                }
            } else {
                t = x * a[0] + y * a[1] + z * a[2];
                w = x * b[0] + y * b[1] + z * b[2];
                if (t >= 0.0f && w >= 0.0f) {
                    continue;
                }
                if (t < 0.0f && w < 0.0f) {
                    continue;
                }
                tmax = 10000.0f;
                tmin = -10000.0f;
                if (d[1] != 0.0f) {
                    face = 1;
                } else {
                    face = 2;
                }
            }

            z = 1.0f / sqrtfAsm(m[0][1] * m[0][1] + m[1][1] * m[1][1] + m[2][1] * m[2][1]);
            x = m[0][1] * z;
            y = m[1][1] * z;
            z = z * m[2][1];
            w = x * d[0] + y * d[1] + z * d[2];
            if (w != 0.0f) {
                if (w >= 0.0f) {
                    t = (x * a[0] + y * a[1] + z * a[2]) / w;
                    if (tmin < t) {
                        tmin = t;
                        face = 1;
                    }
                    w = (x * b[0] + y * b[1] + z * b[2]) / w;
                    if (w < tmax) {
                        tmax = w;
                    }
                } else {
                    t = (x * a[0] + y * a[1] + z * a[2]) / w;
                    if (t < tmax) {
                        tmax = t;
                    }
                    w = (x * b[0] + y * b[1] + z * b[2]) / w;
                    if (tmin < w) {
                        tmin = w;
                        face = 4;
                    }
                }
                if (tmax < tmin) {
                    continue;
                }
            } else {
                t = x * a[0] + y * a[1] + z * a[2];
                w = x * b[0] + y * b[1] + z * b[2];
                if (t >= 0.0f && w >= 0.0f) {
                    continue;
                }
                if (t < 0.0f && w < 0.0f) {
                    continue;
                }
            }

            z = 1.0f / sqrtfAsm(m[0][2] * m[0][2] + m[1][2] * m[1][2] + m[2][2] * m[2][2]);
            x = m[0][2] * z;
            y = m[1][2] * z;
            z = z * m[2][2];
            w = x * d[0] + y * d[1] + z * d[2];
            if (w != 0.0f) {
                if (w >= 0.0f) {
                    t = (x * a[0] + y * a[1] + z * a[2]) / w;
                    if (tmin < t) {
                        tmin = t;
                        face = 2;
                    }
                    w = (x * b[0] + y * b[1] + z * b[2]) / w;
                    if (w < tmax) {
                        tmax = w;
                    }
                } else {
                    t = (x * a[0] + y * a[1] + z * a[2]) / w;
                    if (t < tmax) {
                        tmax = t;
                    }
                    w = (x * b[0] + y * b[1] + z * b[2]) / w;
                    if (tmin < w) {
                        tmin = w;
                        face = 5;
                    }
                }
            } else {
                t = x * a[0] + y * a[1] + z * a[2];
                w = x * b[0] + y * b[1] + z * b[2];
                if (t >= 0.0f && w >= 0.0f) {
                    continue;
                }
                if (t < 0.0f && w < 0.0f) {
                    continue;
                }
            }

            if (!(tmin < tmax)) {
                continue;
            }
            if (!(tmin <= 1.0f)) {
                continue;
            }
            if (!(tmax >= 0.0f)) {
                continue;
            }
            if (out == NULL) {
                return 1;
            }
            if (tmin < 0.0f) {
                tmin = 0.0f;
                vec3NormalizeInto(out->delta, d);
                out->pos = *p;
                out->distance = tmin;
                out->t = tmin;
            } else {
                // col walks one matrix column (stride 3); a pointer gives the target's `m + face * 4` operand order
                if (face >= 3) {
                    face -= 3;
                    col = &m[0][face];
                    z = -1.0f / sqrtfAsm(col[0] * col[0] + col[3] * col[3] + col[6] * col[6]);
                } else {
                    col = &m[0][face];
                    z = 1.0f / sqrtfAsm(col[0] * col[0] + col[3] * col[3] + col[6] * col[6]);
                }
                col = &m[0][face];
                out->delta[0] = col[0] * z;
                out->delta[1] = col[3] * z;
                out->delta[2] = col[6] * z;
                out->t = tmin;
                out->pos.x = p->x + d[0] * tmin;
                out->pos.y = p->y + d[1] * tmin;
                out->pos.z = p->z + d[2] * tmin;
            }
            out->distance = tmin * sqrtfAsm(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
            a[0] = (shape->max[0] - shape->min[0]) * sqrtfAsm(m[0][0] * m[0][0] + m[1][0] * m[1][0] + m[2][0] * m[2][0]);
            a[1] = (shape->max[1] - shape->min[1]) * sqrtfAsm(m[0][1] * m[0][1] + m[1][1] * m[1][1] + m[2][1] * m[2][1]);
            a[2] = (shape->max[2] - shape->min[2]) * sqrtfAsm(m[0][2] * m[0][2] + m[1][2] * m[1][2] + m[2][2] * m[2][2]);
            out->unk20 = a[0] * a[1] * a[2];
        found:
            out->part = NULL;
            names = (struct ObjNamedNode *)obj->object_entry->offs.hdr.unknown_offsets[0];
            if (names != NULL) {
                while (names->name[0] != 0) {
                    if (names->node == curNode) {
                        out->part = names;
                        break;
                    }
                    names++;
                }
            }
            return 1;
        }
        if (shape->type != 1) {
            break;
        }
        transformVec3ByMat34(m, shape->min, b);
        a[0] = b[0] - p->x;
        a[1] = b[1] - p->y;
        a[2] = b[2] - p->z;
        // needed to match: the sqrt result goes through y ($f22) before the top height is formed
        y = sqrtfAsm(m[0][1] * m[0][1] + m[1][1] * m[1][1] + m[2][1] * m[2][1]);
        y = a[1] + shape->max[0] * y;
        z = shape->max[1] * (m[0][0] * m[0][0] + m[1][0] * m[1][0] + m[2][0] * m[2][0]);
        if (d[1] != 0.0f) {
            t = a[1] / d[1];
            w = y / d[1];
            if (t < w) {
                tmin = t;
                tmax = w;
            } else {
                tmin = w;
                tmax = t;
            }
            if (tmin > 0.0f && tmin < 1.0f) {
                x = a[0] - d[0] * tmin;
                // needed to match: x * x in its own temporary, ahead of y (sched1 order and register)
                sq = x * x;
                y = a[2] - d[2] * tmin;
                x = sq + y * y;
                if (x < z) {
                    if (out == NULL) {
                        return 1;
                    }
                    out->t = tmin;
                    out->pos.x = p->x + d[0] * tmin;
                    out->pos.y = p->y + d[1] * tmin;
                    out->pos.z = p->z + d[2] * tmin;
                    out->delta[0] = 0.0f;
                    out->delta[2] = 0.0f;
                    out->delta[1] = (d[1] < 0.0f) ? -1.0f : 1.0f;
                    out->distance = tmin * sqrtfAsm(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
                    goto cylinderVolume;
                }
            }
        } else {
            if (a[1] > 0.0f) {
                continue;
            }
            if (y < 0.0f) {
                continue;
            }
            tmin = -1000.0f;
            tmax = 1000.0f;
        }
        t = a[0] * d[0] + a[2] * d[2];
        w = a[0] * a[0] + a[2] * a[2];
        if (w < z && a[1] < 0.0f && y >= 0.0f) {
            if (out == NULL) {
                return 1;
            }
            out->distance = 0.0f;
            out->t = 0.0f;
            out->pos = *p;
            out->delta[0] = a[0];
            out->delta[2] = a[2];
            out->delta[1] = 0.0f;
            normalize_vector(out->delta);
            out->unk20 = z * 3.1415927f * (y - a[1]);
            goto found;
        }
        if (z < w && t < 0.0f) {
            continue;
        }
        x = d[0] * d[0] + d[2] * d[2];
        if (x == 0.0f) {
            continue;
        }
        w = (z - w) + t * t / x;
        if (!(w > 0.0f)) {
            continue;
        }
        x = sqrtfAsm(x);
        y = sqrtfAsm(w);
        t = (t / x - y) / x;
        if (!(t >= 0.0f)) {
            continue;
        }
        if (!(t < 1.0f)) {
            continue;
        }
        if (!(tmin < t)) {
            continue;
        }
        if (!(t < tmax)) {
            continue;
        }
        if (out != NULL) {
            out->t = t;
            out->pos.x = p->x + d[0] * t;
            out->pos.y = p->y + d[1] * t;
            out->pos.z = p->z + d[2] * t;
            out->delta[0] = b[0] - out->pos.x;
            out->delta[1] = 0.0f;
            out->delta[2] = b[2] - out->pos.z;
            normalize_vector(out->delta);
            out->distance = t * sqrtfAsm(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
        cylinderVolume:
            out->unk20 = z * 3.1415927f * shape->max[0] * sqrtfAsm(m[0][1] * m[0][1] + m[1][1] * m[1][1] + m[2][1] * m[2][1]);
            goto found;
        }
        return 1;
    }
    return 0;
}

s32 findSegmentObjectSphereHit(struct D_main_bss_801394E8_type *obj, struct Struct3f *p, f32 *d, struct SegmentSphereHit *out) {
    f32 *s;
    f32 dx, dy, dz;
    f32 b2, b, aa, dd, t, q;
    f32 len;

    s = intersectSegmentWithObjectSphere(obj, &obj->object_entry->afloat_list[3], p, d);
    if (s != NULL) {
        if (obj->object_entry->header_end_offset == 0) {
            if (out != NULL) {
                dx = s[0] - p->x;
                dy = s[1] - p->y;
                dz = s[2] - p->z;
                b = dx * d[0] + dy * d[1] + dz * d[2];
                dd = dx * dx + dy * dy + dz * dz;
                aa = d[0] * d[0] + d[1] * d[1] + d[2] * d[2];
                b2 = b * b;
                dd = s[3] - dd + b2 / aa;
                len = sqrtfAsm(aa);
                q = sqrtfAsm(dd);
                b = b / len - q;
                out->t = b / len;
                out->pos.x = p->x + d[0] * out->t;
                out->pos.y = p->y + d[1] * out->t;
                out->pos.z = p->z + d[2] * out->t;
                out->delta[0] = s[0] - out->pos.x;
                out->delta[1] = s[1] - out->pos.y;
                out->delta[2] = s[2] - out->pos.z;
                normalize_vector(out->delta);
                out->distance = sqrtfAsm((d[0] * d[0] + d[1] * d[1] + d[2] * d[2]) * out->t * out->t);
                t = sqrtfAsm(s[3]);
                out->unk20 = s[3] * 4.1887903f * t;
                out->part = NULL;
            }
            return 1;
        }
        if (collideSegmentAgainstObjectNodes(obj, p, d, out) != 0) {
            return 1;
        }
    }
    return 0;
}

f32 projectPointOntoObjectSphereHit(struct D_main_bss_801394E8_type *obj, struct Struct3f *p, f32 *d) {
    f32 *s;
    f32 dx, dy, dz;
    f32 b2, b, aa, dd, q;
    f32 len;

    s = intersectSegmentWithObjectSphere(obj, &obj->object_entry->afloat_list[3], p, d);
    if (s != NULL) {
        dx = s[0] - p->x;
        dy = s[1] - p->y;
        dz = s[2] - p->z;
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

void transformMeshPartIntoWorld(struct D_main_bss_801394E8_type *obj, f32 *out) {
    transformVec3ByMat34(obj->meshdef0[0].mtx, &obj->object_entry->afloat_list[4], out);
}

INCLUDE_ASM("asm/nonmatchings/main/6A6F0", fake_func_8006ACA4);

const u32 D_main_8003C8FC = 0x46327180;
