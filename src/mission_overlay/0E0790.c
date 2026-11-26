#include "common.h"

#include "PR/ultratypes.h"

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0E0790", D_mission_overlay_800A7F60);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0E0790", D_mission_overlay_800A7F68);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0E0790", D_mission_overlay_800A7F74);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0E0790", D_mission_overlay_800A7F80);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0E0790", D_mission_overlay_800A7F88);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0E0790", D_mission_overlay_800A7F94);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0E0790", applyCraftAnimAndDetailParams);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0E0790", D_mission_overlay_800A7FB0);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0E0790", playAttachmentMaterialSoundVariantA);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0E0790", D_mission_overlay_800A7FB8);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0E0790", playAttachmentMaterialSoundVariantB);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0E0790", D_mission_overlay_800A7FC0);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0E0790", playAttachmentCueWithSlotIter);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0E0790", playDualTextureAttachmentCue);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0E0790", playAttachmentMaterialSoundSimple);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0E0790", transformCraftAnchorsAndApplySubFx);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0E0790", tickCraftSplineOrientation);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0E0790", tickCraftSplineOrientationDual);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0E0790", tickTrainCarStateMachine);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0E0790", buildDebrisTransformStack);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0E0790", D_mission_overlay_800A805C);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0E0790", slerpFrameTowardTargetAxis);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0E0790", D_mission_overlay_800A8084);

INCLUDE_RODATA("asm/nonmatchings/mission_overlay/0E0790", D_mission_overlay_800A8090);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0E0790", tickWalkerCraftWithLimbsAndDestruction);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0E0790", npcTrainCarUpdate);

void playDualTextureAttachmentCue(s32, s32, s32);

void playDualTextureAttachmentCueMode0(s32 arg0, s32 arg1) {
    playDualTextureAttachmentCue(arg0, arg1, 0);
}

void playDualTextureAttachmentCueMode1(s32 arg0, s32 arg1) {
    playDualTextureAttachmentCue(arg0, arg1, 1);
}

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0E0790", fake_func_800E406C);
