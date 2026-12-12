#ifndef MISSION_TOW_CABLE_H
#define MISSION_TOW_CABLE_H

#include "PR/ultratypes.h"
#include "common_types.h"

#include "hob.h"
#include "main/scene_slots.h"
#include "main/mesh_objects.h"
#include "main/npc_cues_emitters.h"
#include "main/random_effect_npcs.h"

// One segment of the snowspeeder tow cable (gTowCableSegments, a ring of 60).
struct TowCableSegment {
    Vec3f  pos;       /* 0x00: start of the segment */
    f32    fallSpeed; /* 0x0C: downward speed while the cable falls */
    Mat4x3 matrix;    /* 0x10: orientation; z axis along the segment, scaled by its length */
    struct MeshInstance mesh; /* 0x40: instance of the "cable" HOB object */
    u8     active;    /* 0xF4: segment in use */
    u8     grounded;  /* 0xF5: segment has landed on the terrain */
    u8     unkF6;     /* 0xF6 */
    u8     unkF7;     /* 0xF7 */
}; // size 0xF8

// gTowCableState: the tow cable state machine.
struct TowCableState {
    u8     state;       /* 0x00: 0 idle, 1 fired, 2 paying out, 3 tightening, 4 falling */
    u8     head;        /* 0x01: newest segment in the ring */
    u8     count;       /* 0x02: segments in use (up to 60) */
    u8     hasTarget;   /* 0x03: target was given to fireTowCable */
    Mat4x3 attachXform; /* 0x04: the speeder's attach-point transform when the cable was fired */
    Vec3f  target;      /* 0x34 */
    Vec3f  endPos;      /* 0x40: free end of the cable (computeTowCableEnd) */
    u32    endFallSpeed; /* 0x4C: read and written as an f32 */
    u32    attachId;    /* 0x50: incremented per attach */
}; // size 0x54

void computeTowCableEnd(struct TowCableState*);
void resetTowCable(void);
void freeTowCableSegments(void);
void loadTowCableSegments(void);
void renderTowCable(s32 *);
void releaseTowCable(void);
void tightenTowCable(void);
u8   isTowCableDetached(void);
void updateTowCable(f32 *cableOrigin, Mat4x3 *legPoints, f32 dt);
struct TowCableXform12;
struct TowCableVec3;
void fireTowCable(struct TowCableXform12 *xf, struct TowCableVec3 *target, u8 *wrapState);

#endif
