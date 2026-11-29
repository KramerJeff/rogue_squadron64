#include "common.h"

#include "hud.h"
#include "game_settings.h"

#include "main/02420.h"
#include "main/562A0.h"
#include "main/56630.h"
#include "main/61FC0.h"
#include "main/6B8B0.h"
#include "main/9BB60.h"

struct active_subtitle {
    u16 textId; /* 0x00 */
    u8  unk02;  /* 0x02 */
    u8  unk03;  /* 0x03 */
    u8  unk04;  /* 0x04 */
    u8  unk05;  /* 0x05 */
    u16 unk06;  /* 0x06 */
    u32 unk08;  /* 0x08 */
    u16 unk0C;  /* 0x0C */
    u16 unk0E;  /* 0x0E */
    u16 unk10;  /* 0x10 */
    s16 unk12;  /* 0x12 */
    s16 unk14;  /* 0x14 */
    s16 unk16;  /* 0x16 */
    f32 unk18;  /* 0x18 */
    f32 unk1C;  /* 0x1C */
};

struct active_subtitle *D_main_bss_80139010;
u16 D_main_bss_80139014;

void initVoiceSubtitleSystem(void) {
    struct rgba sp18 = { 0xE1, 0xAF, 0, 0xFF };
    u32 temp_v0;
    struct ui_element *temp_v0_2;

    loadVoiceTxtFile("voice_TXT");
    D_main_bss_80139010 = rs_malloc(0x20U, 0U);
    D_main_bss_80139010->textId = 0xFFFF;
    setSubtitleOverlayScreenPos(0, 0);
    if (((f32)getBootConfigField14() / getBootConfigField12()) < 0.5f) {
        D_main_bss_80139014 = 0xA;
    } else {
        if (GAME_SETTING_IS_SET(1, GAME_SETTINGS_HIGH_RESOLUTION)) {
            temp_v0 = 0xB;
        } else {
            temp_v0 = 4;
        }
        D_main_bss_80139014 = temp_v0;
    }
    loadCharTextureSet(0, D_main_bss_80139014, 1, 0x12C);
    setMenuOverlayHeaderState(1, 0, 0);
    setPlayerSlotEntryRGB(D_main_bss_80139014, 0U, &sp18);
    setPlayerSlotAnimationFlag(D_main_bss_80139014, "A\nA", 0, -0x64, 0xA);
    temp_v0_2 = getPlayerSlotFieldAt34(D_main_bss_80139014, 0U);
    temp_v0_2->flags |= 0x20;
    D_main_bss_80139010->unk05 = temp_v0_2->xy_offset_pointer[1].y;
}

struct subtitle_owner {
    u8 pad0[8];
    struct ui_element *head; /* 0x08 */
    u8 padC[4];
    s32 unk10; /* 0x10 */
    s32 unk14; /* 0x14 */
};

void linkHudNodeAndComputeScreenPos(struct subtitle_owner *arg0) {
    struct ui_element *node;
    struct ui_element *old;

    if ((D_main_bss_80139010->textId != 0xFFFF) && (D_main_bss_80139010->unk03 != 0)) {
        node = (struct ui_element *)getPlayerSlotFieldAt34(D_main_bss_80139014, 0);
        old = arg0->head;
        node->prev = old;
        if (old != NULL) {
            old->next = node;
        }
        node->next = NULL;
        arg0->head = node;
        node->xpos = (f32)((-arg0->unk10 / 2) + D_main_bss_80139010->unk12);
        node->ypos = (f32)((arg0->unk14 / 2) + D_main_bss_80139010->unk14 + (s16)D_main_bss_80139010->unk0C);
        if ((u32)(D_main_bss_80139010->textId - 0x222) < 2U) {
            node->xpos = (f32)(((arg0->unk10 / 2) - node->xy_offset_pointer[node->texture_count - 1].x) - (node->xy_offset_pointer[1].x * 5));
        }
    }
}

static inline void forceSubtitleText(u16 textId) {
    if (D_main_bss_80139010->textId != textId) {
        D_main_bss_80139010->textId = textId;
        getVoiceText(textId);
        {
            struct active_subtitle *sub = D_main_bss_80139010;
            sub->unk03 = 0;
            sub->unk08 = -1;
        }
        D_main_bss_80139010->unk02 = 0;
    }
}

void tickVoiceSubtitleDisplay(f32 dt) {
    f32 duration;
    s32 lim;
    u8 *str;
    struct ui_element_mk2 *slot;
    struct xy_offset *lineGlyphs;
    struct xy_offset *glyphs;
    s32 line;
    s32 i;
    s32 k;
    s32 brk;
    s32 sub;
    s32 j;
    s32 n;
    s32 cnt;

    lim = D_main_bss_80139010->unk16;
    if (gGameSettings.unk16 != 0) {
        forceSubtitleText(0x222);
    } else if (DEMO_ACTIVE) {
        forceSubtitleText(0x223);
    }
    if (D_main_bss_80139010->textId == 0xFFFF) {
        return;
    }
    /* the target passes the text id, which getVoiceTxtStringPtr (header: no arguments) does not read */
    str = (u8 *)((char *(*)(u16))getVoiceTxtStringPtr)(D_main_bss_80139010->textId);
    if (str == NULL) {
        return;
    }
    if (D_main_bss_80139010->unk02 == 0) {
        setPlayerSlotAnimationFlag(D_main_bss_80139014, (char *)str, 0, -(getBootConfigField12() * 100) / 320, 10);
        slot = getPlayerSlotFieldAt34(D_main_bss_80139014, 0);
        if (slot->texture_count == 0) {
            D_main_bss_80139010->textId = 0xFFFF;
            return;
        }
        sub = 0;
        line = sub;
        brk = sub;
        D_main_bss_80139010->unk02 = 1;
        D_main_bss_80139010->unk0E = 0;
        glyphs = slot->xy_offset_pointer;
        i = sub;
        for (k = 0; str[k] != 0; k++) {
            if (str[k] == ' ') {
                brk = i;
            }
            if (((u8 *)getPlayerSlotLookupBase(D_main_bss_80139014))[str[k]] != 0xFF) {
                glyphs[i].x = glyphs[i].x - sub;
                if (lim < glyphs[i].x) {
                    line += D_main_bss_80139010->unk05;
                    sub += glyphs[brk].x;
                    for (j = i; j >= brk; j--) {
                        glyphs[j].x = glyphs[j].x - glyphs[brk].x;
                        glyphs[j].y = line;
                    }
                }
                glyphs[i].y = line;
                i++;
            }
        }
        D_main_bss_80139010->unk04 = line / D_main_bss_80139010->unk05 + 1;
        {
            struct active_subtitle *info = D_main_bss_80139010;
            info->unk10 = slot->texture_count;
            info->unk03 = 0;
        }
    }
    {
        struct active_subtitle *info = D_main_bss_80139010;
        if (info->unk03 == 0) {
            if ((u16)(info->textId - 0x222) < 2) {
                info->unk18 = 0.0f;
                info->unk03 = 1;
                info->unk1C = 2000000.0f;
            } else if (getVoicePlaybackProgressByKey(info->unk08, &duration) > 0.0f) {
                struct active_subtitle *info2 = D_main_bss_80139010;
                info2->unk18 = 0.0f;
                info2->unk1C = duration;
                info2->unk03 = 1;
            }
            if (D_main_bss_80139010->unk03 == 0) {
                return;
            }
        }
    }
    D_main_bss_80139010->unk18 = D_main_bss_80139010->unk18 - dt;
    if (D_main_bss_80139010->unk18 <= 0.0f) {
        slot = getPlayerSlotFieldAt34(D_main_bss_80139014, 0);
        if (D_main_bss_80139010->unk0E >= D_main_bss_80139010->unk10) {
            D_main_bss_80139010->textId = 0xFFFF;
            getPlayerSlotFieldAt34(D_main_bss_80139014, 0);
            return;
        }
        if (D_main_bss_80139010->unk03 >= 2) {
            slot->texture_id_pointer = slot->texture_id_pointer + slot->texture_count;
            slot->xy_offset_pointer = slot->xy_offset_pointer + slot->texture_count;
        }
        n = 1;
        lineGlyphs = slot->xy_offset_pointer;
        line = lineGlyphs[0].y;
        cnt = 1;
        for (; n + D_main_bss_80139010->unk0E < D_main_bss_80139010->unk10; n++) {
            if (line < lineGlyphs[n].y) {
                if (cnt >= 3) {
                    break;
                }
                line = lineGlyphs[n].y;
                cnt++;
            }
        }
        {
            struct active_subtitle *info = D_main_bss_80139010;
            info->unk0E = info->unk0E + n;
            slot->texture_count = n;
            info->unk0C = -(info->unk05 + line);
            if (info->unk0E >= info->unk10) {
                info->unk18 = info->unk18 + 0.5f;
            } else {
                info->unk03 = info->unk03 + 1;
            }
        }
        D_main_bss_80139010->unk18 = (D_main_bss_80139010->unk1C * (f32)cnt) / (f32)D_main_bss_80139010->unk04;
    }
}

void setSubtitleOverlayScreenPos(s16 arg0, s16 arg1) {
    D_main_bss_80139010->unk12 = ((arg0 + 0x18) * (getBootConfigField12())) / 320;
    D_main_bss_80139010->unk14 = (arg1 * getBootConfigField14()) / 224;
    D_main_bss_80139010->unk16 = ((getBootConfigField12() * 0x128) / 320) - D_main_bss_80139010->unk12;
}

void freeSubtitleOverlay(void) {
    resetPlayerSlotChannelTransform(D_main_bss_80139014);
    rs_free(D_main_bss_80139010);
}

void setActiveVoiceLine(u16 arg0, u32 arg1) {
    D_main_bss_80139010->textId = arg0;
    getVoiceText(D_main_bss_80139010->textId);
    D_main_bss_80139010->unk08 = arg1;
    D_main_bss_80139010->unk03 = 0;
    D_main_bss_80139010->unk02 = 0;
}

void clearActiveVoiceLine(void) {
    D_main_bss_80139010->textId = 0xFFFF;
}

INCLUDE_ASM("asm/nonmatchings/main/56630", fake_func_80056344);
