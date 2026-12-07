#ifndef MAIN_MODEL_PROJECTION_HELPERS_H
#define MAIN_MODEL_PROJECTION_HELPERS_H

#include "common_types.h"

f32 quadraticEaseInOut(f32);
void lerpVec3(Vec3f, Vec3f, Vec3f, f32);

/* Definitions in main/model_projection_helpers.c. */
struct UnkAnchorTransform;
void evalCubicSplineAtTime(void *, f32, void *); /* still in assembly */
void applyDatItemWorldOffset(void *spline, f32 *offset, f32 *out);
void setupActorAnchorTransformType1(void *spline, void *offset, void *out, struct UnkAnchorTransform *rot, f32 t);

struct BoundsView;
u8   projectModelBoundsToScreen(struct BoundsView *, void *, f32 *, f32 *, u8, s32); /* the last argument is unused */

#endif
