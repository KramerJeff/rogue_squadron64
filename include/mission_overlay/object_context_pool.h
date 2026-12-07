#ifndef MISSION_OBJECT_CONTEXT_POOL_H
#define MISSION_OBJECT_CONTEXT_POOL_H

#include "PR/ultratypes.h"

void resetObjectContextPool(void);
void freeAllObjectContextPoolNodes(void);
struct UnkPooledObject;
struct NpcContext;
struct UnkObjectSpawnData;
struct UnkOwnedNpcObject;
s32  createAndInitObject(struct UnkPooledObject **, s32, struct NpcContext *,
                         void (*)(struct NpcContext *, void *, struct UnkObjectSpawnData *),
                         struct UnkObjectSpawnData *);
s32  clearPendingAndDestroyChildNpc(void **);
void destroyObjectOwnedNpcSlot(struct UnkOwnedNpcObject *);

#endif
