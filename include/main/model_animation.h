#ifndef MAIN_83A20_H
#define MAIN_83A20_H

#include "PR/ultratypes.h"

s32  resetModelAnimSlotTable(void);

struct UnkAnimHandleNode;
struct UnkAnimHeader;
u32  flattenAnimTreeAndAllocateSlot(struct UnkAnimHandleNode *, struct UnkAnimHeader *);
void releaseModelAnimSlot(u32);
u32  markModelAnimChannelEntryActive(u32, u32);
void clearModelAnimChannelEntry(u32);
void seekAllModelAnimChannelsInSlotToTime(u32, f32);
void setModelAnimSlotCycleDuration(u32, f32);
void applyModelAnimSlotToNodes(u32);
struct UnkAnimFile;
void model_animation_offset_convert(struct UnkAnimFile *);

#endif
