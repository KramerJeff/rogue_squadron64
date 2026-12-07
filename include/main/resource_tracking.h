#ifndef MAIN_RESOURCE_TRACKING_H
#define MAIN_RESOURCE_TRACKING_H

#include "PR/ultratypes.h"

struct OverlayMeshModel;

u16 load_full_header_image(char*);
void computeEnvMapUvs(struct OverlayMeshModel*, f32*, f32*);

struct NpcContext;
s32 attachedMeshOverlayNpcHandler(struct NpcContext *, u16, void *);

void *allocAndSetupModelInstance(void *model);
struct AnimTexState;
void updateCraftEnvMapAndEngineFlicker(struct AnimTexState *, f32 *eye, f32 speed);

#endif
