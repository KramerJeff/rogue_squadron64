#include "common.h"

#include "game_settings.h"

#include "main/bss_80130BD0.h"

#include "main/main_heap.h"
#include "main/asset_dma_manifest.h"
#include "main/text_files.h"

struct text_header {
    u16 language_count;      /* 0x00 */
    u16 string_count;        /* 0x02 */
    u32 language_offsets[6]; /* 0x04 */
    // u32 filesize;         /* 0x18 The game treats this as part of the language_offsets */
}; // size 0x1C

struct text_header txtFileHeader;
u16 languageStringcount;
u16 bss_pad0_562A0;
u32 voiceTxtLanguageOffset;
u32 bss_pad1_562A0[2];
u8  voiceTxtString[0x180];

// This variable is weird.
// The data it points to is first an array of u16's, then an array of u8's (the actual string data)
// This is relevannt for matching certain functions (namely, `getGameOrFrontText`)
union {
    u16 *offsets;
    u8  *data;
} languageData = {NULL};
s32  D_main_8009ECA4 = -1;
u16 *languageStringOffsets = NULL;
// DO NOT DELETE ME I AM REQURIED FOR MATCHING
u32 data_pad_562A0 = 0x00431021;

/* The assignments inside the setupAssetDma argument lists, and the store through void ** (not .data), are needed to match. */
s32 loadTxtFile(u8 *arg0, u8 arg1) {
    void *handle;
    s32 size;
    u8 *p;
    s32 key;
    s32 c;

    handle = (void *)findAssetAcrossSegments(D_main_bss_80138920, NULL, D_main_bss_80137CFC, arg0, 1);
    setupAssetDma(D_main_bss_80138920, NULL, handle, 0, sizeof(struct text_header), &txtFileHeader);
    languageStringcount = txtFileHeader.string_count;
    if (gGameSettings.languageSelect >= txtFileHeader.language_count) {
        gGameSettings.languageSelect = 0;
    }
    if (!arg1) {
        size = txtFileHeader.language_offsets[gGameSettings.languageSelect + 1] - txtFileHeader.language_offsets[gGameSettings.languageSelect];
        setupAssetDma(D_main_bss_80138920, NULL, handle, txtFileHeader.language_offsets[gGameSettings.languageSelect], size, *(void **)&languageData.offsets = rs_malloc(size, 0));
        teardownAssetDma(D_main_bss_80138920, handle);
        key = 0xF5;
        size -= languageStringcount * 2;
        p = (u8 *)languageData.offsets + languageStringcount * 2;
        while (size != 0) {
            size--;
            c = *p ^ key;
            key ^= c;
            *p = c;
            p++;
        }
    } else {
        D_main_8009ECA4 = (s32) handle;
        size = txtFileHeader.string_count * 2;
        setupAssetDma(D_main_bss_80138920, NULL, handle, txtFileHeader.language_offsets[gGameSettings.languageSelect], size, languageStringOffsets = rs_malloc(size, 0));
        voiceTxtLanguageOffset = txtFileHeader.language_offsets[gGameSettings.languageSelect];
    }
    return 1;
}

void loadGameOrFrontTxtFile(u8 *arg0) {
    loadTxtFile(arg0, 0);
}

char *getGameOrFrontText(s32 textId) {
    if ((textId >= 0) && (textId < languageStringcount)) {
        return &languageData.data[languageData.offsets[textId]];
    }
    return NULL;
}

void freeTxtFile(void) {
    if (languageData.data != NULL) {
        rs_free(languageData.data);
    }
    if (languageStringOffsets != NULL) {
        rs_free(languageStringOffsets);
    }
    if (D_main_8009ECA4 != -1) {
        teardownAssetDma(D_main_bss_80138920, (void *) D_main_8009ECA4);
        D_main_8009ECA4 = -1;
    }
    languageData.data = NULL;
    languageStringOffsets = NULL;
}

void loadVoiceTxtFile(u8 *arg0) {
    loadTxtFile(arg0, 1);
}

void getVoiceText(s32 arg0) {
    u8 var_a1;
    u8 *var_s0;
    u8 temp_v1;
    u8 why;
    u32 size;

    size = languageStringOffsets[arg0 + 1] - languageStringOffsets[arg0];
    setupAssetDma(D_main_bss_80138920, NULL, (void *) D_main_8009ECA4,
        voiceTxtLanguageOffset + languageStringOffsets[arg0],
        size,
        voiceTxtString
    );
    var_a1 = 0xF5;
    var_s0 = voiceTxtString;
    while (1) {
        temp_v1 = *var_s0 ^ var_a1;
        var_a1 ^= temp_v1;
        why = temp_v1 - 0x61;
        if (why < 0x1AU) {
            temp_v1 -= 0x20;
        }
        *var_s0 = temp_v1;
        if (temp_v1 == 0) break;
        var_s0++;
    }
}

/* The caller passes the text id; this function does not read it. */
char *getVoiceTxtStringPtr(u16 textId) {
    return voiceTxtString;
}

INCLUDE_ASM("asm/nonmatchings/main/text_files", fake_func_80055A2C);
