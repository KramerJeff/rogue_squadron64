#ifndef MAIN_98660_H
#define MAIN_98660_H

#include "PR/ultratypes.h"
#include "factor5_list.h"

void clearStreamedVoiceFlags(void);
s32  factor5RemoveListNode(struct factor5_list_node*);
void tickAndReap3DAudioVoices(void);
void reset3DAudioLists(void);
void noopHandler_80099C44(void);
struct Unk3DAudioNode;
struct Unk3DVecCopy;
u8   isAudioVoiceActive(struct Unk3DAudioNode *);
s32  play3DSoundEvent(struct Unk3DAudioNode*, struct Unk3DVecCopy*, struct Unk3DVecCopy*, f32, f32, s32, u16, u8, u8);
s32  play3DSoundEventVariant(struct Unk3DAudioNode *, struct Unk3DVecCopy *, struct Unk3DVecCopy *, f32, f32, s32, u16, u16, u8, u8);
struct Unk3DAudioSource;
struct Unk3DVec;
s32  updateActive3DAudioSource(struct Unk3DAudioSource *, struct Unk3DVec *, struct Unk3DVec *, u8);
struct Unk3DListener;
s32  setMusyX3DProperties(struct Unk3DListener *, f32 *, f32 *, f32 *, f32 *, u8);
s32  register3DAudioListenerNode(struct Unk3DListener *, f32 *, f32 *, f32 *, f32 *, f32, f32, f32, s32, u8);
s32  unlinkMusyXListNode(struct Unk3DListener *);
struct UnkMusyxGatedObject;
s32  mostlyMusyxFlagGatedHelper(struct UnkMusyxGatedObject *);

s32  startStreamedSampleVoice(u8 key, u16 *buf, u32 len, u32 rate, u8, u8, u8, u8,
                              u8 (*fn)(u16 *, u32, u16 *, u32, s32), s32);

#endif
