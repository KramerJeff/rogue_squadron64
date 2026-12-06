#ifndef MAIN_SCENE_SLOTS_H
#define MAIN_SCENE_SLOTS_H

#include "PR/ultratypes.h"
#include "common_types.h"
#include "hob.h"
#include "player.h"

/* A float triple, an array so that the vector helpers may read all three. */
struct UnkEffVec3 {
    Vec3f f;
};

/* A vector with an integer view of its bits. */
union UnkEffectVec3Bits {
    struct UnkEffVec3 v;
    s32 bits[3];
};

/* Cleared as a float, but initEffectObjectFromLevelData stores its level.dat item name here. */
union UnkEffectF0 {
    f32 f;
    char *name;
};

/* An effect object (main/effect_objects.c): a camera or vehicle-state object. A scene view slot points at the one
 * its view follows (SceneViewSlot.camera; D_main_bss_80138D1C is that pointer of slot 0). */
struct UnkEffectObject {
    /* 0x00 */ u16 unk00; /* flags: 0x10, 0x20, 0x80 tested by the player crafts */
    /* 0x02 */ u16 unk02;
    /* 0x04 */ u16 unk04; /* view mode: 2, 3 (cockpit), 4 */
    /* 0x06 */ u16 unk06;
    /* 0x08 */ s32 unk08;
    /* 0x0C */ s32 unk0C;
    /* 0x10 */ struct UnkEffVec3 unk10; /* position */
    /* 0x1C */ struct UnkEffVec3 unk1C;
    /* 0x28 */ struct PlayerMtx unk28; /* orientation and position (row 3, 0x4C) */
    /* 0x58 */ union UnkEffectVec3Bits unk58;
    /* 0x64 */ struct UnkEffVec3 unk64;
    /* 0x70 */ void *unk70;
    /* 0x74 */ void *unk74;
    /* 0x78 */ union UnkEffectVec3Bits unk78;
    /* 0x84 */ struct UnkEffVec3 unk84;
    /* 0x90 */ struct UnkEffVec3 *unk90;
    /* 0x94 */ f32 unk94;
    /* 0x98 */ f32 unk98;
    /* 0x9C */ f32 unk9C;
    /* 0xA0 */ f32 unkA0;
    /* 0xA4 */ f32 unkA4;
    /* 0xA8 */ f32 unkA8;
    /* 0xAC */ f32 unkAC;
    /* 0xB0 */ f32 unkB0;
    /* 0xB4 */ f32 unkB4;
    /* 0xB8 */ f32 unkB8;
    /* 0xBC */ struct UnkEffectObject *unkBC;
    /* 0xC0 */ struct UnkEffectObject *unkC0;
    /* 0xC4 */ f32 unkC4;
    /* 0xC8 */ f32 unkC8;
    /* 0xCC */ f32 unkCC;
    /* 0xD0 */ f32 unkD0;
    /* 0xD4 */ f32 unkD4;
    /* 0xD8 */ f32 unkD8;
    /* 0xDC */ f32 unkDC;
    /* 0xE0 */ f32 unkE0;
    /* 0xE4 */ f32 unkE4;
    /* 0xE8 */ f32 unkE8;
    /* 0xEC */ f32 unkEC;
    /* 0xF0 */ union UnkEffectF0 unkF0;
    /* 0xF4 */ u16 unkF4;
    /* 0xF6 */ u16 unkF6;
}; // size = 0xF8

/* The camera block that setupCameraMatrices reads (struct CameraSetup in display_list_builder.c). */
struct SceneViewCamera {
    /* 0x00 */ struct meshdef0 *scene; /* the mesh list drawn */
    /* 0x04 */ void *lights;           /* struct LevelLight * */
    /* 0x08 */ void *lateList;         /* subtitle lists drawn after / before the scene, cleared around passes */
    /* 0x0C */ void *earlyList;
    /* 0x10 */ s32 width;              /* viewport, from the boot config screen size */
    /* 0x14 */ s32 height;
    /* 0x18 */ s32 centerX;
    /* 0x1C */ s32 centerY;
    /* 0x20 */ f32 fov;                /* degrees */
    /* 0x24 */ f32 nearPlane;
    /* 0x28 */ f32 farPlane;
    /* 0x2C */ struct PlayerMtx mtx;
}; // size = 0x5C

/* One player view (scene / camera) slot, set up by initPlayerVehicleStateTables and rendered by
 * refreshEffectObjectCamerasAndState. The game has one (loops run i < 1; the next symbol is at 0x80138E60). Bytes
 * 0x9C-0x144 are the slot's own mesh node, which func_mission_overlay_800FA6A4 links at the head of the scene list
 * each frame. Separately declared symbols inside it: D_main_bss_80138D1C (camera), D_main_bss_80138D20 (cam.scene),
 * D_main_bss_80138D24 (cam.lights). */
struct SceneViewSlot {
    /* 0x000 */ u8 active; /* nonzero: the slot is rendered; slot 0 holds the mode initPlayerVehicleStateTables gets */
    /* 0x001 */ u8 pad001[3];
    /* 0x004 */ struct UnkEffectObject *camera; /* the effect object the view follows */
    /* 0x008 */ struct SceneViewCamera cam;
    /* 0x064 */ struct meshdef0 *layers[5]; /* render-pass lists swapped into scene by refreshEffectObjectCamerasAndState */
    /* 0x078 */ u8 *bufCursor;           /* reset to buf each frame */
    /* 0x07C */ u8 buf[0x20];
    /* 0x09C */ struct meshdef0_inner mesh; /* this slot's own scene node (matrix from the camera's frame) */
    /* 0x0E8 */ struct meshdef1 meshdef1;   /* its mesh, pointed to by mesh.meshdef1_pointer */
}; // size = 0x144

extern struct SceneViewSlot D_main_bss_80138D18[];

/* One entry of D_main_bss_8013800C: the player matrix at its head (gPlayers[i].inner.unk250, 0x254 bytes into gPlayers[i]); the
 * entries are 0x2A0 bytes apart. */
struct ScenePlayerMtxSlot {
    struct PlayerMtx mtx;
    u8 pad30[0x2A0 - 0x30];
};

/* One entry of D_main_bss_80138A28 and D_main_bss_80138C18: an effect object at the head of a 0x3E0 byte record. */
struct SceneEffectSlot {
    struct UnkEffectObject obj;
    u8 padF8[0x3E0 - 0xF8];
};

extern struct ScenePlayerMtxSlot D_main_bss_8013800C[];
extern struct UnkEffectObject D_main_bss_80138268[][6];
extern struct SceneEffectSlot D_main_bss_80138A28[];
extern struct UnkEffectObject *D_main_bss_80138D1C; /* the camera of scene view slot 0 (D_main_bss_80138D18[0].camera) */
extern struct SceneViewSlot *D_main_bss_80138894; /* the active slot */

#endif
