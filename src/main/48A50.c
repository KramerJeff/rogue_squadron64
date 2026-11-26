#include "common.h"

#include "main/48A50.h"
#include "main/07800.h"
#include "main/bss_80130BD0.h"

INCLUDE_ASM("asm/nonmatchings/main/48A50", allocAndInitGridCellArray);

INCLUDE_ASM("asm/nonmatchings/main/48A50", loadLevelTextureCache);

INCLUDE_ASM("asm/nonmatchings/main/48A50", buildGridCellAdjacencyTable);

INCLUDE_ASM("asm/nonmatchings/main/48A50", getGridCellValueAt);

INCLUDE_ASM("asm/nonmatchings/main/48A50", clampGridCellLookup);

INCLUDE_ASM("asm/nonmatchings/main/48A50", processGridCellByDistance);

INCLUDE_ASM("asm/nonmatchings/main/48A50", recycleGridCellToFreeList);

extern void *D_main_bss_80137A4C;
extern void *D_main_bss_80137A54;
extern void *D_main_bss_80137A5C;
extern void *D_main_bss_80137A68;
void rs_free(void *);

void freeGridCellBuffers(void) {
    rs_free(D_main_bss_80137A5C);
    rs_free(D_main_bss_80137A54);
    rs_free(D_main_bss_80137A4C);
    rs_free(D_main_bss_80137A68);
}

extern void *D_main_bss_80137614;
extern OSId D_main_bss_80137A40;
extern void *D_main_bss_80137A48;

void teardownGridLayerWorker(void) {
    rs_free(D_main_bss_80137614);
    unregisterServiceWorker(D_main_bss_80137A40);
    teardownAssetDma(D_main_bss_80138920, D_main_bss_80137A48);
}

INCLUDE_ASM("asm/nonmatchings/main/48A50", hudDisplayUpdateWorker);

INCLUDE_ASM("asm/nonmatchings/main/48A50", fake_func_800496F4);

INCLUDE_RODATA("asm/nonmatchings/main/48A50", D_main_8003A810);
