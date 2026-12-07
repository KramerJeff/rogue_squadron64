#ifndef MENU_CRAFT_SELECT_MENUS_H
#define MENU_CRAFT_SELECT_MENUS_H

#include "PR/ultratypes.h"

#include "common_types.h"
#include "hob.h"
#include "hud.h"

struct bridge_mini_hob {
    struct meshdef0_inner mini_meshdef0; /* 0x00 */
    struct meshdef1 mini_meshdef1;       /* 0x4C */
    struct facegroup facegroup;          /* 0xA8 */
    struct {
        u32 flags;                       /* 0xB8 */
        u32 stuffed_data;                /* 0xBC */
        u32 material_index;              /* 0xC0 */
        u16 vertex_indices[4];           /* 0xCC */
        struct rgba vertex_colors[3];    /* 0xD0 */
    } face;                              /* 0xB8 */
    Vec3f vertices[3];                   /* 0xD8 */
}; // size = 0xFC

void initLevelSelectScreen(s32, s32, s32);
s32  tickLevelSelectScreen(void);
void initBridgeBlueLightHobs(void);
void bridgeLoadShipBlueprints(struct some_ui_list_root*);
void printLevelSelectUpgradeText(u8);
void initLevelArrowsAndMedals(void);
void shutdownLevelSelectScreen(void);
void layoutBridgeShipBlueprints(struct some_ui_list_root*, u8);

#endif