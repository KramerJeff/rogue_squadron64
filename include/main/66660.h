#ifndef MAIN_66660_H
#define MAIN_66660_H

#include "common_types.h"

f32 quadraticEaseInOut(f32);
void lerpVec3(Vec3f, Vec3f, Vec3f, f32);

/* Definitions in main/66660.c. */
struct UnkAnchorTransform;
void applyDatItemWorldOffset(void *arg0, f32 *arg1, f32 *arg2);
void setupActorAnchorTransformType1(void *arg0, void *arg1, void *arg2, struct UnkAnchorTransform *arg3, f32 arg4);

struct BoundsView;
u8   projectModelBoundsToScreen(struct BoundsView *, void *, f32 *, f32 *, u8, s32); /* the last argument is unused */

#endif
