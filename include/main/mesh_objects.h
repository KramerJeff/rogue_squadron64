#ifndef MAIN_MESH_OBJECTS_H
#define MAIN_MESH_OBJECTS_H

#include "PR/ultratypes.h"
#include "common_types.h"

#include "hob.h"

#include "main/bss_80139020.h"

struct hobObjectListItem {
    u16 nextIndex;                     /* 0x00 */
    u16 padding;                       /* 0x02 */
    struct object_entry *object_entry; /* 0x04 */
    UNIDENTIFIED_TYPE *hob_file;       /* 0x08 only set for the first object loaded from each HOB file, NULL otherwise */
}; // size = 0xC

void initNpcBookkeepingTables(void);
struct UnkRenderCtx;
s32  selectMeshLodAndSubmitForRender(struct UnkRenderCtx *, struct D_main_bss_801394E8_type *, Mat4x3, f32, f32);
s32  addNpcToVisibilityBucket(struct UnkRenderCtx *, struct D_main_bss_801394E8_type *, Vec3f pos, f32);
void load_hmt_and_hob(char*, Vec3f, s16, u32);
u8   isHobObjectLoaded(char*);
void applyRgbaTintToMeshVertices(struct D_main_bss_801394E8_type*, struct rgba*);
void releaseMeshAsset(struct D_main_bss_801394E8_type*);
struct object_entry *getHobObjectByName(u8*);
void meshdef1_offset_convert(struct meshdef1*, u32, u32, u32, u32);
void meshdef0_offset_convert(struct meshdef0*, u32, u32, u32, u32);
void applyMeshdef1AnimColors(struct meshdef1*, Vec3f);
void freeAllHobFiles(void);
struct D_main_bss_801394E8_type *createMeshInstanceFromSource(struct object_entry*, struct D_main_bss_801394E8_type*);
void setMaterialFlagByIdInMeshTree(struct meshdef1*, u16, u16);
void recursivelyReleaseMeshTree(struct meshdef0*);
void walkMeshdef0TreeApplyAnimColors(struct meshdef0*, f32 *animColors);
void walkListAndUpdateFlagsAt0xC(struct meshdef1*, u32, u32);
void applyFlagsToMeshdef1List(struct meshdef0*, u32, u32);
s32  lookupHmtTextureByName(struct D_main_bss_801394E8_type *, u8 *, s32, f32 *, Mat4x3, s32);
struct D_main_bss_801394E8_type *instantiateNamedMeshInstance(u8 *);
struct UnkMeshTree;
void applyFlagsToMeshTreeOrList(struct UnkMeshTree *, struct meshdef1 *, u32, u32);
struct UnkCleanupMesh;
void enqueueMeshTypeForCleanup(struct UnkCleanupMesh *);
s32  checkAndReturnByteFlagAsU8(void *, s32, void *, f32);
struct UnkNameTreeOwner;
s32  findNameTreeEntryIndexByName(struct UnkNameTreeOwner *, u8 *, s32 *);
struct UnkNameTreeOwner;
struct UnkNameTreeCursor;
u8   readFirstNameTreeEntry(struct UnkNameTreeOwner *, struct UnkNameTreeCursor *);
u8   readFirstNameTreeEntryFromNode(struct UnkNameTreeCursor *);

s32  computeNamedAttachPointTransform(struct D_main_bss_801394E8_type *, u8 *name, s32, s32 *, f32 *, Mat4x3, s32);
struct UnkHmtOwner;
void *lookupHmtMaterialByName(struct UnkHmtOwner *, u8 *name, s32 *);
struct D_main_bss_801394E8_type *walkMeshdef0List(u8 *name);

void releaseFlaggedMeshInstanceMeshes(struct D_main_bss_801394E8_type *);
struct UnkModelChildNode;
struct UnkModelChildOwner;
struct UnkModelChildNode *findModelChildNodeByName(struct UnkModelChildOwner *, u8 *);
struct UnkSceneObjectMeshOwner;
void releaseSceneObjectMeshTree(struct UnkSceneObjectMeshOwner **);

#endif