#include "common.h"

#include "main/544B0.h"

INCLUDE_ASM("asm/nonmatchings/main/544B0", trackResourceListWithMappingTables);

INCLUDE_ASM("asm/nonmatchings/main/544B0", dispatchOverlaySetupByParentAssetName);

INCLUDE_ASM("asm/nonmatchings/main/544B0", updateAnimatedTextureStreaming);

INCLUDE_ASM("asm/nonmatchings/main/544B0", attachedMeshOverlayNpcHandler);

INCLUDE_ASM("asm/nonmatchings/main/544B0", load_full_header_image);

INCLUDE_ASM("asm/nonmatchings/main/544B0", allocAndSetupModelInstance);

INCLUDE_ASM("asm/nonmatchings/main/544B0", randomizeListEntrySpacing);

struct UnkListEntryOwner {
    u8 unk00[0x1C];
    void *unk1C[2];
};

void rs_free(void *);

void freeListEntryPointers(struct UnkListEntryOwner *arg0) {
    s32 i;

    for (i = 0; i < 2; i++) {
        rs_free(arg0->unk1C[i]);
    }
}

INCLUDE_ASM("asm/nonmatchings/main/544B0", fake_func_80054648);
