#ifndef MAIN_98660_H
#define MAIN_98660_H

#include "PR/ultratypes.h"
#include "factor5_list.h"

void streamInit(void);
s32  sndRemoveEmitter(struct factor5_list_node*);
void s3dKillAllEmitter(void);
void s3dInit(void);
void s3dExit(void);
struct SndEmitter;
struct SndFVector;
u8   sndCheckEmitter(struct SndEmitter *);
s32  sndAddEmitter(struct SndEmitter*, struct SndFVector*, struct SndFVector*, f32, f32, s32, u16, u8, u8);
s32  sndAddEmitterEx(struct SndEmitter *, struct SndFVector *, struct SndFVector *, f32, f32, s32, u16, u16, u8, u8);
struct SndEmitterUpdateView;
struct Unk3DVec;
s32  sndUpdateEmitter(struct SndEmitterUpdateView *, struct Unk3DVec *, struct Unk3DVec *, u8);
struct SndListener;
s32  sndUpdateListener(struct SndListener *, f32 *, f32 *, f32 *, f32 *, u8);
s32  sndAddListener(struct SndListener *, f32 *, f32 *, f32 *, f32 *, f32, f32, f32, s32, u8);
s32  sndRemoveListener(struct SndListener *);
struct SndEmitterVoiceView;
s32  sndEmitterVoiceID(struct SndEmitterVoiceView *);

s32  sndStreamAlloc(u8 prio, u16 *buffer, u32 size, u32 frq, u8 vol, u8 pan, u8 span, u8 fxVol,
                              u8 (*updateFunction)(u16 *, u32, u16 *, u32, s32), s32 user);

#endif
