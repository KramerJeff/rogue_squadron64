#include "common.h"

#include "common_types.h"
#include "main/audio_listener_snd_load.h"
#include "common_variables.h"
#include "main/main_heap.h"
#include "main/musyx_synth.h"
#include "main/math_vec_trig.h"
#include "main/asset_dma_manifest.h"
#include "main/lookup_tables_asset_load.h"
#include "main/game_settings_save.h"
#include "main/streamed_voices_3d_audio.h"
#include "main/snd_file_parsing.h"
#include "main/scene_slots.h"

struct D_main_8009FCD4_type {
    u32 songId;
    char *songName;
};

void *D_main_8009FCD0 = NULL;

struct D_main_8009FCD4_type D_main_8009FCD4[] = {
    {0x00000006, "c1l1_theme"},
    {0x00000007, "c1l1_spc01"},
    {0x00000008, "c1l1_spc02"},
    {0x00000009, "c1l1_prob1"},
    {0x0000000A, "c1l1_prob2"},
    {0x0000000B, "c1l2_theme"},
    {0x0000000C, "c1l2_spc01"},
    {0x0000000D, "c1l3_theme"},
    {0x0000000E, "c1l3_spc01"},
    {0x0000000F, "c1l4_theme"},
    {0x00000010, "c1l4_spc01"},
    {0x00000011, "c1l5_theme"},
    {0x00000012, "c1l5_spc01"},
    {0x00000013, "c1l5_act01"},
    {0x00000014, "c1l5_act02"},
    {0x00000015, "c2l1_theme"},
    {0x00000016, "c2l1_spc01"},
    {0x00000018, "c2l2_theme"},
    {0x00000019, "c2l2_spc01"},
    {0x0000001A, "c2l3_theme"},
    {0x0000001B, "c2l3_spc01"},
    {0x0000001C, "c2l5_theme"},
    {0x0000001E, "c3l1_theme"},
    {0x0000001F, "c3l2_theme"},
    {0x00000020, "c3l4_theme"},
    {0x00000021, "c3l4_spc01"},
    {0x00000022, "c3l5_theme"},
    {0x00000023, "c3l5_spc01"},
    {0x00000024, "c4l1_theme"},
    {0x00000025, "c5l1_start"},
    {0x00000026, "c5l1_1"},
    {0x00000027, "c5l1_2"},
    {0x00000028, "c5l1_3"},
    {0x00000029, "c5l2_theme"},
    {0x0000002A, "c5l2_spc01"},
    {0x0000002B, "c5l3_theme"},
    {0x0000002F, "action01b"},
    {0x0000002E, "action01"},
    {0x00000030, "action02"},
    {0x00000031, "action04"},
    {0x00000032, "action05"},
    {0x00000033, "action06"},
    {0x00000034, "action07"},
    {0x0000002C, "silent01"},
    {0x0000002D, "silent02"},
    {0x00000060, "addtl"},
    {0x00000035, "jingle01"},
    {0x00000036, "jingle02"},
    {0x00000037, "jingle03"},
    {0x00000038, "jingle04"},
    {0x00000039, "jingle05"},
    {0x0000003A, "jingle06"},
    {0x0000003B, "jingle07"},
    {0x0000003C, "jingle08"},
    {0x00000061, "empty"},
    {0x0000003D, "c1l1_cut1"},
    {0x0000003E, "c1l2_cut1"},
    {0x0000003F, "c1l3_cut1"},
    {0x00000040, "c1l4_cut1"},
    {0x00000041, "c1l5_cut1"},
    {0x00000042, "c2l1_cut1"},
    {0x00000043, "c2l2_cut1"},
    {0x00000044, "c2l3_cut1"},
    {0x00000045, "c2l5_cut1"},
    {0x00000046, "c2l6_cut1"},
    {0x00000047, "c3l1_cut1"},
    {0x00000048, "c3l2_cut1"},
    {0x00000049, "c3l3_cut1"},
    {0x0000004A, "c3l4_cut1"},
    {0x0000004B, "c3l5_cut1"},
    {0x0000004C, "c4l1_cut1"},
    {0x0000004D, "c5l1_cut1"},
    {0x0000004E, "c5l2_cut1"},
    {0x0000004F, "c5l3_cut1"},
    {0x00000050, "extr_cut1"},
    {0x00000051, "cut_seq1"},
    {0x00000052, "cut_seq2"},
    {0x00000053, "cut_seq3"},
    {0x00000054, "cut_seq4"},
    {0x00000055, "cut_seq5"},
    {0x00000056, "cut_seq6"},
    {0x00000057, "cut_seq7"},
    {0x00000058, "cut_seq8"},
    {0x00000059, "cut_jing1"},
    {0x0000005A, "cut_jing2"},
    {0x0000005C, "roguetheme"},
    {0x00000001, "roguetitle"},
    {0x0000005F, "imperial"},
    {0x00000002, "title"},
    {0x00000003, "hangar1"},
    {0x00000004, "hangar2"},
    {0x00000005, "hangar3"},
    {0x00000000, "logo1"},
    {0x0000005E, "credits"},
    {0x0000005D, "outro"},
    {0x0000005B, "kasan1"},
    {0xFFFFFFFF, 0x00000000},
};

// DO NOT DELETE ME I AM REQUIRED FOR MATCHING
u32 data_pad_66FB0 = 0x8FC20040;

struct UnkAudioChannelEntry {
    s32 id;
    struct SNG_file_header *channel; /* the loaded song file */
};

extern struct UnkAudioChannelEntry D_main_bss_80139A00[];

extern OSId D_main_bss_80138920;
extern s32 D_main_bss_80137CFC;
extern u8 *D_main_bss_80139B4C;
extern u8 *D_main_bss_80139B50;
extern u8 *D_main_bss_80139B54;
extern u8 D_main_bss_80139A80[];

int sprintf(char *, const char *, ...);

void loadSndFiles(void) {
    s32 i;
    s32 none = -1;

    /* the named constant fixes the order of the two li instructions */
    for (i = 15; i >= 0; i--) {
        D_main_bss_80139A00[i].id = none;
    }
    D_main_bss_80139B54 = load_asset_with_malloc_flags("sound/proj_SND", 0);
    D_main_bss_80139B50 = load_asset_with_malloc_flags("sound/pool_SND", 0);
    D_main_bss_80139B4C = load_asset_with_malloc_flags("sound/sdir_SND", 0);
    D_main_8009FCD0 = (void *)findAssetAcrossSegments(D_main_bss_80138920, 0, D_main_bss_80137CFC, "sound/samp_SND", 0);
    parseSndFiles(D_main_bss_80139B54, 0x24, D_main_8009FCD0, D_main_bss_80139B4C, D_main_bss_80139B50);
    playSimpleAudioCmd(0, 0, 0xFE);
    playSimpleAudioCmd(0, 0, 0xFD);
    applyVolumeSettingsToMixer();
}

struct UnkListenerSource {
    u8 pad00[0x2C];
    f32 unk2C;
    f32 unk30;
    u8 pad34[4];
    f32 unk38;
    f32 unk3C;
    u8 pad40[4];
    f32 unk44;
    f32 unk48;
    f32 unk4C;
    f32 unk50;
    f32 unk54;
};

extern Vec3f D_main_bss_80139B10;
extern Vec3f D_main_bss_80139B58;
extern Vec3f D_main_bss_80139B30;
extern Vec3f D_main_bss_80139B40;

void initAudioListenerFromCamera(void) {
    struct UnkListenerSource *src = (struct UnkListenerSource *)D_main_bss_80138D1C;

    D_main_bss_80139B58[0] = src->unk4C;
    D_main_bss_80139B58[1] = src->unk50;
    D_main_bss_80139B58[2] = src->unk54;
    D_main_bss_80139B30[0] = src->unk30;
    D_main_bss_80139B30[1] = src->unk3C;
    D_main_bss_80139B30[2] = src->unk48;
    D_main_bss_80139B40[0] = -src->unk2C;
    D_main_bss_80139B40[1] = -src->unk38;
    D_main_bss_80139B40[2] = -src->unk44;
    register3DAudioListenerNode(D_main_bss_80139A80, D_main_bss_80139B58, D_main_bss_80139B30, D_main_bss_80139B30, D_main_bss_80139B40, 2.0f, 2.0f, 50.0f, 0, 0x7F);
}

s32 loadSongAssetByName(OSId arg0, s32 arg1) {
    char path[0x28];
    struct UnkAudioChannelEntry *p;
    s32 i;
    s32 j;
    s32 size;
    s32 handle;

    i = 0;
    p = D_main_bss_80139A00;
    do {
        if (p->id == arg1) {
            return 1;
        }
        i++;
        p++;
    } while (i < 0x10);
    i = 0;
    do {
        if (D_main_bss_80139A00[i].id == -1) {
            for (j = 0; D_main_8009FCD4[j].songId != -1; j++) {
                if (D_main_8009FCD4[j].songId == arg1) {
                    sprintf(path, "sound/%s_SNG", D_main_8009FCD4[j].songName);
                    size = get_asset_size_extra(D_main_bss_80137CFC, path);
                    D_main_bss_80139A00[i].channel = rs_malloc(size, 0);
                    handle = findAssetAcrossSegments(arg0, 0, D_main_bss_80137CFC, path, 0);
                    setupAssetDma(arg0, 0, (void *)handle, 0, size, (void *)D_main_bss_80139A00[i].channel);
                    teardownAssetDma(arg0, (void *)handle);
                    D_main_bss_80139A00[i].id = arg1;
                    return 1;
                }
            }
        }
        i++;
    } while (i < 0x10);
    return 0;
}

struct UnkListenerVec {
    f32 x;
    f32 y;
    f32 z;
};

extern Vec3f D_main_bss_80139B20;

void updateAudioListenerVelocity(f32 arg0) {
    struct UnkListenerSource *src = (struct UnkListenerSource *)D_main_bss_80138D1C;
    f32 len;
    f32 scale;

    D_main_bss_80139B58[0] = src->unk4C;
    D_main_bss_80139B58[1] = src->unk50;
    D_main_bss_80139B58[2] = src->unk54;
    if (arg0 > 0.0f) {
        D_main_bss_80139B20[0] = (D_main_bss_80139B58[0] - D_main_bss_80139B10[0]) / arg0;
        D_main_bss_80139B20[1] = (D_main_bss_80139B58[1] - D_main_bss_80139B10[1]) / arg0;
        D_main_bss_80139B20[2] = (D_main_bss_80139B58[2] - D_main_bss_80139B10[2]) / arg0;
    } else {
        D_main_bss_80139B20[0] = D_main_bss_80139B20[1] = D_main_bss_80139B20[2] = 0.0f;
    }
    len = vec3Length(D_main_bss_80139B20);
    if (len > 37.5f) {
        len /= 0.75f;
        scale = 50.0f / len;
        D_main_bss_80139B20[0] *= scale;
        D_main_bss_80139B20[1] *= scale;
        D_main_bss_80139B20[2] *= scale;
    }
    *(struct UnkListenerVec *)D_main_bss_80139B10 = *(struct UnkListenerVec *)D_main_bss_80139B58;
    D_main_bss_80139B30[0] = src->unk30;
    D_main_bss_80139B30[1] = src->unk3C;
    D_main_bss_80139B30[2] = src->unk48;
    D_main_bss_80139B40[0] = -src->unk2C;
    D_main_bss_80139B40[1] = -src->unk38;
    D_main_bss_80139B40[2] = -src->unk44;
    setMusyX3DProperties(D_main_bss_80139A80, D_main_bss_80139B58, D_main_bss_80139B20, D_main_bss_80139B30, D_main_bss_80139B40, 0x7F);
}


void teardownAudioListenerNode(void) {
    unlinkMusyXListNode(D_main_bss_80139A80);
}

void waitForAnyAudioSlot(void) {
    tickMusyXIfActive();
    while (!anyAudioSlotActive()) {
    }
    if (D_main_bss_80130B39 == 0) {
        rs_free((void *)D_main_bss_80139B54);
        rs_free((void *)D_main_bss_80139B50);
        rs_free((void *)D_main_bss_80139B4C);
    }
}

s32 parseLoadedSndSection(u16 arg0) {
    parseSndFiles(D_main_bss_80139B54, arg0, D_main_8009FCD0, D_main_bss_80139B4C, D_main_bss_80139B50);
    return 1;
}

void freeAudioCacheEntry(s32 arg0) {
    s32 i;

    if (arg0 == -1) {
        for (i = 0; i < 16; i++) {
            if (D_main_bss_80139A00[i].id != -1) {
                rs_free((void *)D_main_bss_80139A00[i].channel);
                D_main_bss_80139A00[i].id = -1;
            }
        }
    } else {
        for (i = 0; i < 16; i++) {
            if (D_main_bss_80139A00[i].id == arg0) {
                rs_free((void *)D_main_bss_80139A00[i].channel);
                D_main_bss_80139A00[i].id = -1;
            }
        }
    }
}


struct SNG_file_header *findAudioChannelById(s32 arg0) {
    s32 i;

    for (i = 0; i < 16; i++) {
        if (D_main_bss_80139A00[i].id == arg0) {
            return D_main_bss_80139A00[i].channel;
        }
    }
    return 0;
}


void updateAudioListenerPosFromPlayer(void) {
    struct UnkListenerSource *src = (struct UnkListenerSource *)D_main_bss_80138D1C;

    D_main_bss_80139B58[0] = D_main_bss_80139B10[0] = src->unk4C;
    D_main_bss_80139B58[1] = D_main_bss_80139B10[1] = src->unk50;
    D_main_bss_80139B58[2] = D_main_bss_80139B10[2] = src->unk54;
}
