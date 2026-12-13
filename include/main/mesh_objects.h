#ifndef MAIN_MESH_OBJECTS_H
#define MAIN_MESH_OBJECTS_H

#include "PR/ultratypes.h"
#include "common_types.h"

#include "hob.h"

struct MeshInstance {
    struct object_entry *object_entry; /* 0x00 */
    UNIDENTIFIED_TYPE *lodDistances;   /* 0x04 */
    u16 flags;                         /* 0x08 */
    u8  currentLod;                    /* 0x0A */
    u8  id;                            /* 0x0B */
    struct meshdef0_inner meshdef0[1]; /* 0x0C */
    struct meshdef1 meshdef1[1];       /* 0x58 */
}; // size = 0xB4

#include "main/scene_slots.h"
#include "main/npc_cues_emitters.h"
#include "main/random_effect_npcs.h"

struct hobObjectListItem {
    u16 nextIndex;                     /* 0x00 */
    u16 padding;                       /* 0x02 */
    struct object_entry *object_entry; /* 0x04 */
    UNIDENTIFIED_TYPE *hob_file;       /* 0x08 only set for the first object loaded from each HOB file, NULL otherwise */
}; // size = 0xC

void initMeshObjectTables(void);
struct UnkRenderCtx;
s32  selectMeshLodAndSubmitForRender(struct UnkRenderCtx *, struct MeshInstance *, Mat4x3, f32, f32);
s32  submitMeshInstanceIfVisible(struct UnkRenderCtx *, struct MeshInstance *, Vec3f pos, f32);
void load_hmt_and_hob(char *name, Vec3f animColors, s16 flags, u32 matFlags);
u8   isHobObjectLoaded(char*);
void applyRgbaTintToMeshVertices(struct MeshInstance*, struct rgba*);
void releaseMeshInstance(struct MeshInstance*);
struct object_entry *getHobObjectByName(char *);
void meshdef1_offset_convert(struct meshdef1*, u32, u32, u32, u32);
void meshdef0_offset_convert(struct meshdef0*, u32, u32, u32, u32);
void applyMeshdef1AnimColors(struct meshdef1*, Vec3f);
void freeAllHobFiles(void);
struct MeshInstance *createMeshInstanceFromSource(struct object_entry*, struct MeshInstance*);
void remapMeshFaceMaterial(struct meshdef1*, u16, u16);
void recursivelyReleaseMeshTree(struct meshdef0*);
void walkMeshdef0TreeApplyAnimColors(struct meshdef0*, f32 *animColors);
void setMeshdef1ListFlags(struct meshdef1*, u32, u32);
void setMeshTreeFlags(struct meshdef0*, u32, u32);
s32  computeAttachPointTransform(struct MeshInstance *, char *, s32, f32 *, Mat4x3, s32);
struct MeshInstance *instantiateNamedMeshInstance(char *);
struct UnkMeshTree;
void setMeshInstanceFlags(struct MeshInstance *, struct meshdef1 *, u32, u32);
struct UnkCleanupMesh;
void releaseMeshInstanceId(struct MeshInstance *);
s32  isMeshSphereVisible(void *, s32, void *, f32);
struct UnkNameTreeOwner;
s32  findAttachPointByName(struct UnkNameTreeOwner *, u8 *, s32 *);
struct UnkNameTreeOwner;
struct UnkNameTreeCursor;
u8   readFirstAttachPoint(struct UnkNameTreeOwner *, struct UnkNameTreeCursor *);
u8   readNextAttachPoint(struct UnkNameTreeCursor *);

s32  computeNamedAttachPointTransform(struct MeshInstance *, u8 *name, s32, s32 *, f32 *, Mat4x3, s32);
struct UnkHmtOwner;
void *findMeshInstanceNodeByName(struct UnkHmtOwner *, char *name, s32 *);
struct MeshInstance *instantiateHobObjectByName(char *name);

void releaseFlaggedMeshInstanceMeshes(struct MeshInstance *);
struct UnkModelChildNode;
struct UnkModelChildOwner;
struct UnkModelChildNode *findModelChildNodeByName(struct MeshInstance *, u8 *);
struct UnkSceneObjectMeshOwner;
void releaseMeshInstanceTree(struct UnkSceneObjectMeshOwner **);

#endif