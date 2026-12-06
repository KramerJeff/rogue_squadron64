#ifndef MAIN_MODEL_PROJECTION_HELPERS_H
#define MAIN_MODEL_PROJECTION_HELPERS_H

#include "common_types.h"

f32 quadraticEaseInOut(f32);
void lerpVec3(Vec3f, Vec3f, Vec3f, f32);

/* Definitions in main/model_projection_helpers.c. */
struct UnkAnchorTransform;
void evalCubicSplineAtTime(void *, f32, void *); /* still in assembly */
void applyDatItemWorldOffset(void *arg0, f32 *arg1, f32 *arg2);
void setupActorAnchorTransformType1(void *arg0, void *arg1, void *arg2, struct UnkAnchorTransform *arg3, f32 arg4);

struct BoundsView;
u8   projectModelBoundsToScreen(struct BoundsView *, void *, f32 *, f32 *, u8, s32); /* the last argument is unused */

#endif
