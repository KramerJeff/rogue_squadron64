#ifndef MAIN_83A20_H
#define MAIN_83A20_H

#include "PR/ultratypes.h"

s32  resetModelAnimSlotTable(void);

struct UnkAnimHandleNode;
struct UnkAnimHeader;
u32  flattenAnimTreeAndAllocateSlot(struct UnkAnimHandleNode *, struct UnkAnimHeader *);

#endif
