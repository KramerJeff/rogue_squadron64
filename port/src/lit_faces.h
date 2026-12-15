#ifndef RS64_LIT_FACES_H
#define RS64_LIT_FACES_H

#include <stdint.h>
#include "PR/ultratypes.h"

struct meshdef1;

struct Rs64Light {
    struct Rs64Light *next;
    struct Rs64Light *prev;
    u8 type;
    u8 pad09[3];
    f32 pos[3];
    f32 dir[3];
    f32 color[3];
    f32 range;
    f32 coneAngle;
    f32 viewPos[3];
    f32 viewDir[3];
    f32 viewRange;
    f32 coneCos;
};

struct Rs64LitMaterial {
    f32 ambient;
    f32 diffuse;
    f32 specular;
    u8 shininess;
    u8 pad0D[3];
};

struct Rs64LitRenderCtx {
    void *pad00;
    struct Rs64Light *lights;
};

#define RS64_LIGHT_CACHE_ENTRY_SIZE 0x2C
#define RS64_LIGHT_CACHE_ENTRIES 0x400

extern u32 gLightCacheValidMask[0x20];
extern u8 D_main_bss_8011DC68[0xB000];

f32 normalizeVec3InPlace(f32 v[3]);
void transformAndEmitFaceVertices(u32 *dst, u16 *idx, u32 *col, void *normalIdx, u32 flags, void *material,
                                  intptr_t renderCtx, void *mesh);

#endif
