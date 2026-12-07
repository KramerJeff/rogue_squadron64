#ifndef MAIN_CRAFT_NPC_SPAWNING_H
#define MAIN_CRAFT_NPC_SPAWNING_H

#include "PR/ultratypes.h"
#include "common_types.h"
#include "crafts.h"

void clearTrackedNpcSlots(void);
u32  load_naboo_starfighter(u32);
f32 *getCraftRecordByIdx(s32);
enum PlayerCraft getPlayerVehicleId(s32);
u16  getPlayerField2(s32 arg0);
void spawnSplineWalkerCraft(void *, f32, f32, s16);

struct D_80130BB8_type;
struct CraftNpcCtx;
struct CraftNode;
struct BankingBasis;
struct DebrisState;
void loadCraftShadowTextures(s32);
void applyCentripetalBankingToNpcCorners(f32 *, struct CraftNpcCtx *, struct BankingBasis *, f32, f32);
struct CraftNpcCtx *allocateAndInitCraftNpcContext(f32, f32, u16);
void advanceNpcOnCurvedPath(struct CraftNode **, void *, struct BankingBasis *, struct CraftNpcCtx *);
s32  splineWalkerCraftNpcHandler(struct D_80130BB8_type *, u16, void *);
s32  stubNpcHandler(struct D_80130BB8_type *, u16, void *);
u16  spawnStubMarkerNpc(f32, f32, f32, f32, s16);
f32 *getPlayerCraftRecordByIdx(s32);
u16 *getPlayerRecordTargetBuffer(s32);
u8   attachDebrisModelVariant(struct D_80130BB8_type *, struct DebrisState *);
union DestructionDebrisMsg;
s32  updateDestructionDebrisNpc(struct D_80130BB8_type *, u16, union DestructionDebrisMsg *);

extern u16 D_main_bss_8013A528[14];

#endif
