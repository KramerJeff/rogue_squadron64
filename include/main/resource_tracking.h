#ifndef MAIN_RESOURCE_TRACKING_H
#define MAIN_RESOURCE_TRACKING_H

#include "PR/ultratypes.h"

struct OverlayMeshModel;

u16 load_full_header_image(char*);
void trackResourceListWithMappingTables(struct OverlayMeshModel*, f32*, f32*);

struct D_80130BB8_type;
s32 attachedMeshOverlayNpcHandler(struct D_80130BB8_type *, u16, void *);

void *allocAndSetupModelInstance(void *model);
struct AnimTexState;
void updateAnimatedTextureStreaming(struct AnimTexState *, f32 *eye, f32 speed);

#endif
