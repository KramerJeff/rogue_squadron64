#include "common.h"

#include "main/bss_80139020.h"

#include "main/55AF0.h"
#include "main/5D220.h"
#include "main/3F160.h"

u8 D_main_8009ECF0[] = {
    0x20,
    0x20,
    0x10,
    0x20,
    0x10,
    0x20,
    0x20,
    0x00,
    0x30,
    0x30,
    0x50,
    0x40,
    0x30,
    0x60,
    0x20,
    0x00,
};

char *D_main_8009ED00[] = {
    "red_laser",
    "red_laser",
    "green_laser",
    "red_laser",
    "green_laser",
    "red_laser",
    "red_laser",
    NULL,
    NULL,
    NULL,
    "i_missile",
    "i_missile",
    "ion_laser",
    "ph_torp",
    "i_missile",
};

f32 D_main_8009ED3C[] ={
    0.7f,
    1.2f,
    2.0f,
    4.0f,
    0.0f,
    1.0f,
    0.0f,
};

// DO NOT DELTE ME I AM REQUIRED FOR MATCHING
u32 data_pad_5D220[] = {
    0xC4400000,
    0xC4620000,
};

INCLUDE_ASM("asm/nonmatchings/main/5D220", checkTrackedNpcProximityForCue);

INCLUDE_ASM("asm/nonmatchings/main/5D220", audioCueDispatcherNpcHandler);

INCLUDE_ASM("asm/nonmatchings/main/5D220", collectNearbyNpcsForEffect);

INCLUDE_ASM("asm/nonmatchings/main/5D220", sprayEffectEmitterNpcHandler);

INCLUDE_ASM("asm/nonmatchings/main/5D220", dispatchCueByCategory);

INCLUDE_RODATA("asm/nonmatchings/main/5D220", D_main_8003B168);

INCLUDE_ASM("asm/nonmatchings/main/5D220", loadWeaponsHobObjects);

INCLUDE_ASM("asm/nonmatchings/main/5D220", findNpcInScaledBoxRegion);

INCLUDE_ASM("asm/nonmatchings/main/5D220", findNpcInScaledBoxRegionExcludingPair);

extern s32 D_main_bss_80139740;
extern void *D_main_bss_8013961C;
void rs_free(void *);

void freeEffectAssetBuffers(void) {
    rs_free(D_main_bss_8013961C);
    rs_free((void *)D_main_bss_80139740);
}

struct UnkByteDebrisTemplate {
    f32 unk00;
    f32 unk04;
    f32 unk08;
    f32 unk0C;
    s16 unk10;
    u8 pad12[2];
    s32 unk14;
    u8 unk18;
    u8 unk19;
    u8 pad1A[2];
    f32 unk1C;
};

s32 byteAnimatedDebrisNpcHandler(struct D_80130BB8_type *, u16, void *);

void spawnByteAnimDebrisDefault(f32 *arg0) {
    struct UnkByteDebrisTemplate tmpl;

    tmpl.unk00 = arg0[0];
    tmpl.unk04 = arg0[1] - 1.0f;
    tmpl.unk08 = arg0[2];
    tmpl.unk14 = D_main_bss_80139740;
    tmpl.unk19 = 0x10;
    tmpl.unk0C = 6.0f;
    tmpl.unk18 = 0;
    tmpl.unk10 = 0x300;
    tmpl.unk1C = 20.0f;
    spawnNpcOfType(byteAnimatedDebrisNpcHandler, &tmpl, 2, 15);
}

void spawnByteAnimDebrisWithParam(f32 *arg0, u8 arg1) {
    struct UnkByteDebrisTemplate tmpl;

    tmpl.unk00 = arg0[0];
    tmpl.unk04 = arg0[1] - 1.0f;
    tmpl.unk08 = arg0[2];
    tmpl.unk18 = arg1;
    tmpl.unk14 = D_main_bss_80139740;
    tmpl.unk19 = arg1 + 0x10;
    tmpl.unk0C = 6.0f;
    tmpl.unk10 = 0x300;
    tmpl.unk1C = 20.0f;
    spawnNpcOfType(byteAnimatedDebrisNpcHandler, &tmpl, 2, 15);
}

#if 0
// Text matches, cannot fully match due to the string literal being used in `loadWeaponsHobObjects` too
void loadTieBomberSprite(void) {
    D_main_bss_80139738 = loadAndRelocateAsset("weapon_spr/tie_bomb", NULL, 0U);
}
#else
INCLUDE_ASM("asm/nonmatchings/main/5D220", loadTieBomberSprite);
#endif

INCLUDE_ASM("asm/nonmatchings/main/5D220", findNpcAlongDirectionRay);

INCLUDE_ASM("asm/nonmatchings/main/5D220", fake_func_8005EE64);
