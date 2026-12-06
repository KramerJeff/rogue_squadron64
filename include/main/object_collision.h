#ifndef MAIN_OBJECT_COLLISION_H
#define MAIN_OBJECT_COLLISION_H

#include "PR/ultratypes.h"
#include "common_types.h"

struct D_main_bss_801394E8_type;

/* A named node of a HOB object (the list at object_entry unknown_offsets[0], ended by an empty name). */
struct ObjNamedNode {
    char name[8];   /* 0x00 */
    u8 pad08;
    u8 node;        /* 0x09 */
}; /* size 0x0A */

/* The first hit of a segment against an object: point, surface delta, segment parameter and the node hit. */
struct SegmentSphereHit {
    struct Struct3f pos;        /* 0x00 */
    f32 delta[3];               /* 0x0C */
    f32 t;                      /* 0x18 */
    f32 distance;               /* 0x1C */
    f32 unk20;                  /* 0x20 */
    struct ObjNamedNode *part;  /* 0x24 */
};

s32  collideSegmentAgainstObjectNodes(struct D_main_bss_801394E8_type *obj, struct Struct3f *p, f32 *d,
                                      struct SegmentSphereHit *out);
s32  findSegmentObjectSphereHit(struct D_main_bss_801394E8_type *obj, struct Struct3f *p, f32 *d,
                                struct SegmentSphereHit *out);
f32  projectPointOntoObjectSphereHit(struct D_main_bss_801394E8_type *obj, struct Struct3f *p, f32 *d);
void transformMeshPartIntoWorld(struct D_main_bss_801394E8_type *obj, f32 *out);

#endif
