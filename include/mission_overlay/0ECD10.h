#ifndef MISSION_0ECD10_H
#define MISSION_0ECD10_H

#include "PR/ultratypes.h"

void resetObjectContextPool(void);
void freeAllObjectContextPoolNodes(void);
struct UnkPooledObject;
struct D_80130BB8_type;
struct UnkObjectSpawnData;
struct UnkOwnedNpcObject;
s32  createAndInitObject(struct UnkPooledObject **, s32, struct D_80130BB8_type *,
                         void (*)(struct D_80130BB8_type *, void *, struct UnkObjectSpawnData *),
                         struct UnkObjectSpawnData *);
s32  clearPendingAndDestroyChildNpc(void **);
void destroyObjectOwnedNpcSlot(struct UnkOwnedNpcObject *);

#endif
