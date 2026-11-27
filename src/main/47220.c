#include "common.h"

#include "main/47220.h"
#include "main/6C310.h"
#include "common_variables.h"

INCLUDE_ASM("asm/nonmatchings/main/47220", parseDatItemCommon);

INCLUDE_ASM("asm/nonmatchings/main/47220", loadDatFile);

INCLUDE_ASM("asm/nonmatchings/main/47220", updateActiveGridCellState);

INCLUDE_ASM("asm/nonmatchings/main/47220", parseDatItemSubtypes1To5);

struct UnkLevelDat {
    struct dat_file_header *unk00;
    u8 pad04[0x18];
    void *unk1C;
};

extern struct UnkLevelDat D_main_bss_801375D8;
extern void *D_main_bss_801375D0;
void rs_free(void *);

void freeLevelDatBuffers(void) {
    rs_free(D_main_bss_801375D0);
    D_main_bss_801375D0 = NULL;
    rs_free(D_main_bss_801375D8.unk00);
    rs_free(D_main_bss_801375D8.unk1C);
}


void *getLevelDatItemByName(char *arg0) {
    return getDatItemByName(D_main_bss_801375D8.unk00, arg0);
}

INCLUDE_ASM("asm/nonmatchings/main/47220", getDatItemByName);

INCLUDE_ASM("asm/nonmatchings/main/47220", findDatItemInTableByName);

extern s32 D_8010CA1C;
extern Vec3f D_main_bss_801375F8;

Vec3f *getCutsceneRuntimeContext(void);

void isNpcWithinActiveReferenceRange(Vec3f arg0) {
    f32 *ref;

    if (D_main_bss_80130B39 == 0) {
        if (!(D_8010CA1C & 8)) {
            ref = getCraftRecordByIdx(0);
        } else {
            ref = D_main_bss_801375F8;
        }
    } else {
        ref = (f32 *)getCutsceneRuntimeContext();
    }
    isPointXzWithinRangeOfRef(ref, arg0);
}

s32 isPointXzWithinRangeOfRef(Vec3f arg0, Vec3f arg1) {
    f32 xdist;
    f32 zdist;

    xdist = (arg0[0] - arg1[0]) * 0.25f;
    zdist = (arg0[2] - arg1[2]) * 0.25f;
    if (144.0f < ((xdist * xdist) + (zdist * zdist))) {
        return 0;
    } else {
        return 1;
    }
}

static const u32 rodata_padding = 0x8FA605E8;

void lookupActivePlayerCraftGridCell(void) {
    f32 *pos;

    if (!(D_8010CA1C & 8)) {
        pos = getCraftRecordByIdx(0);
    } else {
        pos = D_main_bss_801375F8;
    }
    updateActiveGridCellState(pos);
}
