// MusyX synth core (Factor 5's sound SDK): the MIDI controller tables, the data tables of loaded macros, keymaps,
// layers, curves, sample directories and sound effects, the voice-id list and voice allocator, the sound macro
// interpreter (the mcmd* ops and macHandleActive), the per-frame voice and fader update (synthHandleVoices)
// and the snd* API. The 0x17C-byte SYNTH_VOICE pool synthVoice[] is reached through partial Unk*Voice views and the
// single-field synthVoice* symbols. Entry points: sndInit / sndQuit, sndFXStart and the sndFX* setters,
// sndVolume / sndPauseVolume, and synthHandle once per audio frame.
#include "common.h"

#include "main/main_heap.h"
#include "main/musyx_synth.h"
#include "main/8F970.h"
#include "main/streamed_voices_3d_audio.h"
#include "main/snd_file_parsing.h"
#include "main/song_sequencer.h"

u8  gMusyXActiveFlag  = 0;
u32 last_rnd   = 1;
u16 sndSintab[1024] = {
    0x0000, 0x0006, 0x000C, 0x0012, 0x0019, 0x001F, 0x0025, 0x002B, 0x0032, 0x0038, 0x003E, 0x0045, 0x004B, 0x0051, 0x0057, 0x005E,
    0x0064, 0x006A, 0x0071, 0x0077, 0x007D, 0x0083, 0x008A, 0x0090, 0x0096, 0x009D, 0x00A3, 0x00A9, 0x00AF, 0x00B6, 0x00BC, 0x00C2,
    0x00C8, 0x00CF, 0x00D5, 0x00DB, 0x00E2, 0x00E8, 0x00EE, 0x00F4, 0x00FB, 0x0101, 0x0107, 0x010D, 0x0114, 0x011A, 0x0120, 0x0127,
    0x012D, 0x0133, 0x0139, 0x0140, 0x0146, 0x014C, 0x0152, 0x0159, 0x015F, 0x0165, 0x016B, 0x0172, 0x0178, 0x017E, 0x0184, 0x018B,
    0x0191, 0x0197, 0x019D, 0x01A4, 0x01AA, 0x01B0, 0x01B6, 0x01BD, 0x01C3, 0x01C9, 0x01CF, 0x01D6, 0x01DC, 0x01E2, 0x01E8, 0x01EF,
    0x01F5, 0x01FB, 0x0201, 0x0208, 0x020E, 0x0214, 0x021A, 0x0221, 0x0227, 0x022D, 0x0233, 0x0239, 0x0240, 0x0246, 0x024C, 0x0252,
    0x0259, 0x025F, 0x0265, 0x026B, 0x0271, 0x0278, 0x027E, 0x0284, 0x028A, 0x0290, 0x0297, 0x029D, 0x02A3, 0x02A9, 0x02AF, 0x02B6,
    0x02BC, 0x02C2, 0x02C8, 0x02CE, 0x02D5, 0x02DB, 0x02E1, 0x02E7, 0x02ED, 0x02F3, 0x02FA, 0x0300, 0x0306, 0x030C, 0x0312, 0x0318,
    0x031F, 0x0325, 0x032B, 0x0331, 0x0337, 0x033D, 0x0344, 0x034A, 0x0350, 0x0356, 0x035C, 0x0362, 0x0368, 0x036F, 0x0375, 0x037B,
    0x0381, 0x0387, 0x038D, 0x0393, 0x0399, 0x03A0, 0x03A6, 0x03AC, 0x03B2, 0x03B8, 0x03BE, 0x03C4, 0x03CA, 0x03D0, 0x03D7, 0x03DD,
    0x03E3, 0x03E9, 0x03EF, 0x03F5, 0x03FB, 0x0401, 0x0407, 0x040D, 0x0413, 0x041A, 0x0420, 0x0426, 0x042C, 0x0432, 0x0438, 0x043E,
    0x0444, 0x044A, 0x0450, 0x0456, 0x045C, 0x0462, 0x0468, 0x046E, 0x0474, 0x047A, 0x0480, 0x0486, 0x048C, 0x0492, 0x0498, 0x049E,
    0x04A5, 0x04AB, 0x04B1, 0x04B7, 0x04BD, 0x04C3, 0x04C9, 0x04CF, 0x04D5, 0x04DB, 0x04E0, 0x04E6, 0x04EC, 0x04F2, 0x04F8, 0x04FE,
    0x0504, 0x050A, 0x0510, 0x0516, 0x051C, 0x0522, 0x0528, 0x052E, 0x0534, 0x053A, 0x0540, 0x0546, 0x054C, 0x0552, 0x0558, 0x055D,
    0x0563, 0x0569, 0x056F, 0x0575, 0x057B, 0x0581, 0x0587, 0x058D, 0x0593, 0x0599, 0x059E, 0x05A4, 0x05AA, 0x05B0, 0x05B6, 0x05BC,
    0x05C2, 0x05C7, 0x05CD, 0x05D3, 0x05D9, 0x05DF, 0x05E5, 0x05EB, 0x05F0, 0x05F6, 0x05FC, 0x0602, 0x0608, 0x060E, 0x0613, 0x0619,
    0x061F, 0x0625, 0x062B, 0x0630, 0x0636, 0x063C, 0x0642, 0x0648, 0x064D, 0x0653, 0x0659, 0x065F, 0x0664, 0x066A, 0x0670, 0x0676,
    0x067B, 0x0681, 0x0687, 0x068D, 0x0692, 0x0698, 0x069E, 0x06A3, 0x06A9, 0x06AF, 0x06B5, 0x06BA, 0x06C0, 0x06C6, 0x06CB, 0x06D1,
    0x06D7, 0x06DC, 0x06E2, 0x06E8, 0x06ED, 0x06F3, 0x06F9, 0x06FE, 0x0704, 0x070A, 0x070F, 0x0715, 0x071B, 0x0720, 0x0726, 0x072B,
    0x0731, 0x0737, 0x073C, 0x0742, 0x0748, 0x074D, 0x0753, 0x0758, 0x075E, 0x0763, 0x0769, 0x076F, 0x0774, 0x077A, 0x077F, 0x0785,
    0x078A, 0x0790, 0x0795, 0x079B, 0x07A0, 0x07A6, 0x07AC, 0x07B1, 0x07B7, 0x07BC, 0x07C2, 0x07C7, 0x07CD, 0x07D2, 0x07D7, 0x07DD,
    0x07E2, 0x07E8, 0x07ED, 0x07F3, 0x07F8, 0x07FE, 0x0803, 0x0809, 0x080E, 0x0813, 0x0819, 0x081E, 0x0824, 0x0829, 0x082E, 0x0834,
    0x0839, 0x083F, 0x0844, 0x0849, 0x084F, 0x0854, 0x085A, 0x085F, 0x0864, 0x086A, 0x086F, 0x0874, 0x087A, 0x087F, 0x0884, 0x088A,
    0x088F, 0x0894, 0x0899, 0x089F, 0x08A4, 0x08A9, 0x08AF, 0x08B4, 0x08B9, 0x08BE, 0x08C4, 0x08C9, 0x08CE, 0x08D3, 0x08D9, 0x08DE,
    0x08E3, 0x08E8, 0x08EE, 0x08F3, 0x08F8, 0x08FD, 0x0902, 0x0908, 0x090D, 0x0912, 0x0917, 0x091C, 0x0921, 0x0927, 0x092C, 0x0931,
    0x0936, 0x093B, 0x0940, 0x0945, 0x094B, 0x0950, 0x0955, 0x095A, 0x095F, 0x0964, 0x0969, 0x096E, 0x0973, 0x0978, 0x097D, 0x0982,
    0x0987, 0x098D, 0x0992, 0x0997, 0x099C, 0x09A1, 0x09A6, 0x09AB, 0x09B0, 0x09B5, 0x09BA, 0x09BF, 0x09C4, 0x09C9, 0x09CE, 0x09D3,
    0x09D7, 0x09DC, 0x09E1, 0x09E6, 0x09EB, 0x09F0, 0x09F5, 0x09FA, 0x09FF, 0x0A04, 0x0A09, 0x0A0E, 0x0A12, 0x0A17, 0x0A1C, 0x0A21,
    0x0A26, 0x0A2B, 0x0A30, 0x0A35, 0x0A39, 0x0A3E, 0x0A43, 0x0A48, 0x0A4D, 0x0A51, 0x0A56, 0x0A5B, 0x0A60, 0x0A65, 0x0A69, 0x0A6E,
    0x0A73, 0x0A78, 0x0A7C, 0x0A81, 0x0A86, 0x0A8B, 0x0A8F, 0x0A94, 0x0A99, 0x0A9D, 0x0AA2, 0x0AA7, 0x0AAC, 0x0AB0, 0x0AB5, 0x0ABA,
    0x0ABE, 0x0AC3, 0x0AC8, 0x0ACC, 0x0AD1, 0x0AD5, 0x0ADA, 0x0ADF, 0x0AE3, 0x0AE8, 0x0AEC, 0x0AF1, 0x0AF6, 0x0AFA, 0x0AFF, 0x0B03,
    0x0B08, 0x0B0C, 0x0B11, 0x0B15, 0x0B1A, 0x0B1F, 0x0B23, 0x0B28, 0x0B2C, 0x0B31, 0x0B35, 0x0B3A, 0x0B3E, 0x0B42, 0x0B47, 0x0B4B,
    0x0B50, 0x0B54, 0x0B59, 0x0B5D, 0x0B62, 0x0B66, 0x0B6A, 0x0B6F, 0x0B73, 0x0B78, 0x0B7C, 0x0B80, 0x0B85, 0x0B89, 0x0B8D, 0x0B92,
    0x0B96, 0x0B9A, 0x0B9F, 0x0BA3, 0x0BA7, 0x0BAC, 0x0BB0, 0x0BB4, 0x0BB8, 0x0BBD, 0x0BC1, 0x0BC5, 0x0BCA, 0x0BCE, 0x0BD2, 0x0BD6,
    0x0BDA, 0x0BDF, 0x0BE3, 0x0BE7, 0x0BEB, 0x0BEF, 0x0BF4, 0x0BF8, 0x0BFC, 0x0C00, 0x0C04, 0x0C08, 0x0C0D, 0x0C11, 0x0C15, 0x0C19,
    0x0C1D, 0x0C21, 0x0C25, 0x0C29, 0x0C2D, 0x0C31, 0x0C36, 0x0C3A, 0x0C3E, 0x0C42, 0x0C46, 0x0C4A, 0x0C4E, 0x0C52, 0x0C56, 0x0C5A,
    0x0C5E, 0x0C62, 0x0C66, 0x0C6A, 0x0C6E, 0x0C72, 0x0C76, 0x0C79, 0x0C7D, 0x0C81, 0x0C85, 0x0C89, 0x0C8D, 0x0C91, 0x0C95, 0x0C99,
    0x0C9D, 0x0CA0, 0x0CA4, 0x0CA8, 0x0CAC, 0x0CB0, 0x0CB4, 0x0CB7, 0x0CBB, 0x0CBF, 0x0CC3, 0x0CC7, 0x0CCA, 0x0CCE, 0x0CD2, 0x0CD6,
    0x0CD9, 0x0CDD, 0x0CE1, 0x0CE5, 0x0CE8, 0x0CEC, 0x0CF0, 0x0CF3, 0x0CF7, 0x0CFB, 0x0CFE, 0x0D02, 0x0D06, 0x0D09, 0x0D0D, 0x0D11,
    0x0D14, 0x0D18, 0x0D1C, 0x0D1F, 0x0D23, 0x0D26, 0x0D2A, 0x0D2D, 0x0D31, 0x0D35, 0x0D38, 0x0D3C, 0x0D3F, 0x0D43, 0x0D46, 0x0D4A,
    0x0D4D, 0x0D51, 0x0D54, 0x0D58, 0x0D5B, 0x0D5F, 0x0D62, 0x0D65, 0x0D69, 0x0D6C, 0x0D70, 0x0D73, 0x0D77, 0x0D7A, 0x0D7D, 0x0D81,
    0x0D84, 0x0D87, 0x0D8B, 0x0D8E, 0x0D91, 0x0D95, 0x0D98, 0x0D9B, 0x0D9F, 0x0DA2, 0x0DA5, 0x0DA9, 0x0DAC, 0x0DAF, 0x0DB2, 0x0DB6,
    0x0DB9, 0x0DBC, 0x0DBF, 0x0DC2, 0x0DC6, 0x0DC9, 0x0DCC, 0x0DCF, 0x0DD2, 0x0DD5, 0x0DD9, 0x0DDC, 0x0DDF, 0x0DE2, 0x0DE5, 0x0DE8,
    0x0DEB, 0x0DEE, 0x0DF2, 0x0DF5, 0x0DF8, 0x0DFB, 0x0DFE, 0x0E01, 0x0E04, 0x0E07, 0x0E0A, 0x0E0D, 0x0E10, 0x0E13, 0x0E16, 0x0E19,
    0x0E1C, 0x0E1F, 0x0E22, 0x0E25, 0x0E28, 0x0E2B, 0x0E2D, 0x0E30, 0x0E33, 0x0E36, 0x0E39, 0x0E3C, 0x0E3F, 0x0E42, 0x0E44, 0x0E47,
    0x0E4A, 0x0E4D, 0x0E50, 0x0E53, 0x0E55, 0x0E58, 0x0E5B, 0x0E5E, 0x0E60, 0x0E63, 0x0E66, 0x0E69, 0x0E6B, 0x0E6E, 0x0E71, 0x0E74,
    0x0E76, 0x0E79, 0x0E7C, 0x0E7E, 0x0E81, 0x0E84, 0x0E86, 0x0E89, 0x0E8B, 0x0E8E, 0x0E91, 0x0E93, 0x0E96, 0x0E98, 0x0E9B, 0x0E9E,
    0x0EA0, 0x0EA3, 0x0EA5, 0x0EA8, 0x0EAA, 0x0EAD, 0x0EAF, 0x0EB2, 0x0EB4, 0x0EB7, 0x0EB9, 0x0EBC, 0x0EBE, 0x0EC0, 0x0EC3, 0x0EC5,
    0x0EC8, 0x0ECA, 0x0ECD, 0x0ECF, 0x0ED1, 0x0ED4, 0x0ED6, 0x0ED8, 0x0EDB, 0x0EDD, 0x0EDF, 0x0EE2, 0x0EE4, 0x0EE6, 0x0EE8, 0x0EEB,
    0x0EED, 0x0EEF, 0x0EF2, 0x0EF4, 0x0EF6, 0x0EF8, 0x0EFA, 0x0EFD, 0x0EFF, 0x0F01, 0x0F03, 0x0F05, 0x0F08, 0x0F0A, 0x0F0C, 0x0F0E,
    0x0F10, 0x0F12, 0x0F14, 0x0F16, 0x0F18, 0x0F1B, 0x0F1D, 0x0F1F, 0x0F21, 0x0F23, 0x0F25, 0x0F27, 0x0F29, 0x0F2B, 0x0F2D, 0x0F2F,
    0x0F31, 0x0F33, 0x0F35, 0x0F37, 0x0F39, 0x0F3B, 0x0F3C, 0x0F3E, 0x0F40, 0x0F42, 0x0F44, 0x0F46, 0x0F48, 0x0F4A, 0x0F4B, 0x0F4D,
    0x0F4F, 0x0F51, 0x0F53, 0x0F55, 0x0F56, 0x0F58, 0x0F5A, 0x0F5C, 0x0F5D, 0x0F5F, 0x0F61, 0x0F63, 0x0F64, 0x0F66, 0x0F68, 0x0F69,
    0x0F6B, 0x0F6D, 0x0F6E, 0x0F70, 0x0F72, 0x0F73, 0x0F75, 0x0F77, 0x0F78, 0x0F7A, 0x0F7B, 0x0F7D, 0x0F7F, 0x0F80, 0x0F82, 0x0F83,
    0x0F85, 0x0F86, 0x0F88, 0x0F89, 0x0F8B, 0x0F8C, 0x0F8E, 0x0F8F, 0x0F91, 0x0F92, 0x0F94, 0x0F95, 0x0F96, 0x0F98, 0x0F99, 0x0F9B,
    0x0F9C, 0x0F9D, 0x0F9F, 0x0FA0, 0x0FA1, 0x0FA3, 0x0FA4, 0x0FA5, 0x0FA7, 0x0FA8, 0x0FA9, 0x0FAB, 0x0FAC, 0x0FAD, 0x0FAE, 0x0FB0,
    0x0FB1, 0x0FB2, 0x0FB3, 0x0FB4, 0x0FB6, 0x0FB7, 0x0FB8, 0x0FB9, 0x0FBA, 0x0FBB, 0x0FBD, 0x0FBE, 0x0FBF, 0x0FC0, 0x0FC1, 0x0FC2,
    0x0FC3, 0x0FC4, 0x0FC5, 0x0FC6, 0x0FC7, 0x0FC8, 0x0FC9, 0x0FCA, 0x0FCB, 0x0FCC, 0x0FCD, 0x0FCE, 0x0FCF, 0x0FD0, 0x0FD1, 0x0FD2,
    0x0FD3, 0x0FD4, 0x0FD5, 0x0FD6, 0x0FD7, 0x0FD8, 0x0FD9, 0x0FD9, 0x0FDA, 0x0FDB, 0x0FDC, 0x0FDD, 0x0FDE, 0x0FDE, 0x0FDF, 0x0FE0,
    0x0FE1, 0x0FE1, 0x0FE2, 0x0FE3, 0x0FE4, 0x0FE4, 0x0FE5, 0x0FE6, 0x0FE7, 0x0FE7, 0x0FE8, 0x0FE9, 0x0FE9, 0x0FEA, 0x0FEB, 0x0FEB,
    0x0FEC, 0x0FEC, 0x0FED, 0x0FEE, 0x0FEE, 0x0FEF, 0x0FEF, 0x0FF0, 0x0FF0, 0x0FF1, 0x0FF1, 0x0FF2, 0x0FF2, 0x0FF3, 0x0FF3, 0x0FF4,
    0x0FF4, 0x0FF5, 0x0FF5, 0x0FF6, 0x0FF6, 0x0FF7, 0x0FF7, 0x0FF7, 0x0FF8, 0x0FF8, 0x0FF9, 0x0FF9, 0x0FF9, 0x0FFA, 0x0FFA, 0x0FFA,
    0x0FFB, 0x0FFB, 0x0FFB, 0x0FFB, 0x0FFC, 0x0FFC, 0x0FFC, 0x0FFC, 0x0FFD, 0x0FFD, 0x0FFD, 0x0FFD, 0x0FFE, 0x0FFE, 0x0FFE, 0x0FFE,
    0x0FFE, 0x0FFE, 0x0FFF, 0x0FFF, 0x0FFF, 0x0FFF, 0x0FFF, 0x0FFF, 0x0FFF, 0x0FFF, 0x0FFF, 0x0FFF, 0x0FFF, 0x0FFF, 0x0FFF, 0x0FFF,
};
// DO NOT DELETE ME I AM REQURIED FOR MATCHING
u32 data_pad_84830[] ={
    0x46000306,
    0x46001386,
};

void *salMalloc(u32 size) {
    return rs_malloc(size, 0U);
}

void salFree(void *addr) {
    rs_free(addr);
}

inline u16 sndRand(void) {

    last_rnd *= 0xA8351D63;
    return (last_rnd >> 6);
}

s16 sndSin(s32 angle) {
    u32 idx;

    idx = angle & 0xFFF;
    if (idx < 0x400U) {
        return sndSintab[idx];
    }
    if (idx < 0x800U) {
        return sndSintab[~angle & 0x3FF];
    }
    if (idx < 0xC00U) {
        return sndSintab[angle & 0x3FF] * -1;
    } else {
        return sndSintab[~angle & 0x3FF] * -1;
    }
}

extern u32 synthTicksPerSecond[];

void synthSetBpm(u32 bpm, u8 set) {
    if (set == 0xFF) {
        set = 8;
    }
    synthTicksPerSecond[set] = (bpm * 0x600) / 240;
}

struct UnkTickVoice {
    u8 pad00[0x4F];
    u8 midiSet;
};

inline u32 synthGetTicksPerSecond(struct UnkTickVoice *svoice) {
    u32 *tbl = synthTicksPerSecond;
    u32 *p;

    if (svoice->midiSet != 0xFF) {
        p = &tbl[svoice->midiSet];
    } else {
        p = &tbl[8];
    }
    return *p;
}

extern u8 midi_ctrl[][16][134];
extern u8 fx_ctrl[][134];

void inpSetMidiCtrl(u8 ctrl, u8 channel, u8 set, u8 value) {
    if (set != 0xFF) {
        midi_ctrl[set][channel][ctrl] = value & 0x7F;
    } else {
        fx_ctrl[channel][ctrl] = value & 0x7F;
    }
}

static inline void setMidiCtrlInline(u8 ctrl, u8 channel, u8 set, u8 value) {
    if (set != 0xFF) {
        midi_ctrl[set][channel][ctrl] = value & 0x7F;
    } else {
        fx_ctrl[channel][ctrl] = value & 0x7F;
    }
}

/* MusyX inpSetMidiCtrl14: a 14-bit controller value; the hi-res controllers get an MSB/LSB pair, the others the MSB */
static inline void inpSetMidiCtrl14(u8 ctrl, u8 channel, u8 set, u16 value) {
    if (ctrl < 0x40) {
        setMidiCtrlInline(ctrl & 0x1F, channel, set, value >> 7);
        setMidiCtrlInline((ctrl & 0x1F) + 0x20, channel, set, value & 0x7F);
    } else if (ctrl == 0x80 || ctrl == 0x81) {
        setMidiCtrlInline(ctrl & 0xFE, channel, set, value >> 7);
        setMidiCtrlInline((ctrl & 0xFE) + 1, channel, set, value & 0x7F);
    } else if (ctrl == 0x84 || ctrl == 0x85) {
        setMidiCtrlInline(ctrl & 0xFE, channel, set, value >> 7);
        setMidiCtrlInline((ctrl & 0xFE) + 1, channel, set, value & 0x7F);
    } else {
        setMidiCtrlInline(ctrl, channel, set, value >> 7);
    }
}

extern u8 fx_lastNote[];
extern u8 midi_lastNote[][16];

inline void inpSetMidiLastNote(u8 channel, u8 set, s32 note) {
    if (set != 0xFF) {
        midi_lastNote[set][channel] = note;
    } else {
        fx_lastNote[channel] = note;
    }
}

inline u8 inpGetMidiLastNote(u8 channel, u8 set) {
    if (set != 0xFF) {
        return midi_lastNote[set][channel];
    }
    return fx_lastNote[channel];
}

extern u8 fx_portstate[];
extern u8 midi_portstate[][16];

void inpSetMidiPortState(u8 channel, u8 set, s32 state) {
    if (set != 0xFF) {
        midi_portstate[set][channel] = state;
    } else {
        fx_portstate[channel] = state;
    }
}

inline u8 inpGetMidiPortState(u8 channel, u8 set) {
    if (set != 0xFF) {
        return midi_portstate[set][channel];
    }
    return fx_portstate[channel];
}

/* inpSetMidiLastNote with a u8 value: needed to match, an s32 value is CSEd with the 0xFF compare */
static inline void setMidiLastNoteInline(u8 channel, u8 set, u8 note) {
    if (set != 0xFF) {
        midi_lastNote[set][channel] = note;
    } else {
        fx_lastNote[channel] = note;
    }
}

static inline void setMidiPortStateInline(u8 channel, u8 set, s32 state) {
    if (set != 0xFF) {
        midi_portstate[set][channel] = state;
    } else {
        fx_portstate[channel] = state;
    }
}

/* setMidiCtrlInline for one constant controller */
static inline void resetMidiCtrlInline(u8 ctrl, u8 channel, u8 set, u8 value) {
    if (set != 0xFF) {
        midi_ctrl[set][channel][ctrl] = value & 0x7F;
    } else {
        fx_ctrl[channel][ctrl] = value & 0x7F;
    }
}

void inpResetMidiCtrl(u8 chan, u8 set) {
    u32 i;

    if (set != 0xFF) {
        for (i = 0; i < 0x86; i++) {
            midi_ctrl[set][chan][i] = 0;
        }
    } else {
        for (i = 0; i < 0x86; i++) {
            fx_ctrl[chan][i] = 0;
        }
    }
    resetMidiCtrlInline(0x07, chan, set, 0x7F);
    resetMidiCtrlInline(0x0A, chan, set, 0x40);
    resetMidiCtrlInline(0x80, chan, set, 0x40);
    resetMidiCtrlInline(0x81, chan, set, 0);
    resetMidiCtrlInline(0x40, chan, set, 0);
    resetMidiCtrlInline(0x41, chan, set, 0);
    resetMidiCtrlInline(0x5B, chan, set, 0);
    resetMidiCtrlInline(0x83, chan, set, 0);
    resetMidiCtrlInline(0x84, chan, set, 0x40);
    resetMidiCtrlInline(0x85, chan, set, 0);
    setMidiLastNoteInline(chan, set, 0xFF);
    setMidiPortStateInline(chan, set, 0);
}

s32 inpGetMidiCtrl(u8 ctrl, u8 channel, u8 set) {
    if (set != 0xFF) {
        if (ctrl < 0x40) {
            return midi_ctrl[set][channel][(ctrl & 0x1F) + 0x20] | (midi_ctrl[set][channel][ctrl & 0x1F] << 7);
        } else if ((u8)(ctrl + 0x80) < 2) {
            return midi_ctrl[set][channel][(ctrl & 0xFE) + 1] | (midi_ctrl[set][channel][ctrl & 0xFE] << 7);
        } else if (ctrl < 0x46) {
            return midi_ctrl[set][channel][ctrl] >= 0x40 ? 0x3FFF : 0;
        } else if ((u8)(ctrl - 0x60) < 6) {
            return 0;
        } else {
            return midi_ctrl[set][channel][ctrl] << 7;
        }
    } else {
        if (ctrl < 0x40) {
            return fx_ctrl[channel][(ctrl & 0x1F) + 0x20] | (fx_ctrl[channel][ctrl & 0x1F] << 7);
        } else if ((u8)(ctrl + 0x80) < 2) {
            return fx_ctrl[channel][(ctrl & 0xFE) + 1] | (fx_ctrl[channel][ctrl & 0xFE] << 7);
        } else if (ctrl < 0x46) {
            return fx_ctrl[channel][ctrl] >= 0x40 ? 0x3FFF : 0;
        } else if ((u8)(ctrl - 0x60) < 6) {
            return 0;
        } else {
            return fx_ctrl[channel][ctrl] << 7;
        }
    }
}

struct UnkVoiceModRecord {
    u8 ctrl;
    u8 combine;
    u16 scale;
    u8 pad4[0xC];
    u8 numSource;
    u8 pad11;
};

struct UnkModVoice {
    u8 pad00[0xC0];
    struct UnkVoiceModRecord rec[9];
};

inline void inpInit(struct UnkModVoice *svoice) {
    svoice->rec[0].ctrl = 0x7;
    svoice->rec[0].combine = 0;
    svoice->rec[0].scale = 0x100;
    svoice->rec[0].numSource = 1;
    svoice->rec[1].ctrl = 0xA;
    svoice->rec[1].combine = 0;
    svoice->rec[1].scale = 0x100;
    svoice->rec[1].numSource = 1;
    svoice->rec[2].ctrl = 0x83;
    svoice->rec[2].combine = 0;
    svoice->rec[2].scale = 0x100;
    svoice->rec[2].numSource = 1;
    svoice->rec[3].ctrl = 0x80;
    svoice->rec[3].combine = 0;
    svoice->rec[3].scale = 0x100;
    svoice->rec[3].numSource = 1;
    svoice->rec[5].ctrl = 0x1;
    svoice->rec[5].combine = 0;
    svoice->rec[5].scale = 0x100;
    svoice->rec[5].numSource = 1;
    svoice->rec[6].ctrl = 0x40;
    svoice->rec[6].combine = 0;
    svoice->rec[6].scale = 0x100;
    svoice->rec[6].numSource = 1;
    svoice->rec[7].ctrl = 0x41;
    svoice->rec[7].combine = 0;
    svoice->rec[7].scale = 0x100;
    svoice->rec[7].numSource = 1;
    svoice->rec[8].ctrl = 0x5B;
    svoice->rec[8].combine = 0;
    svoice->rec[8].scale = 0x100;
    svoice->rec[8].numSource = 1;
    svoice->rec[4].ctrl = 0x84;
    svoice->rec[4].combine = 0;
    svoice->rec[4].scale = 0x100;
    svoice->rec[4].numSource = 1;
}

struct UnkModSource {
    u8 ctrl;
    u8 combine;
    s16 scale;
};


static inline s32 clampBipolar(s32 x) {
    s32 r;

    if (x < -0x2000) {
        r = -0x2000;
    } else if (x < 0x2000) {
        r = x;
    } else {
        r = 0x1FFF;
    }
    return r;
}

static inline u32 clampUnipolar(u32 x) {
    u32 r;

    if (x < 0x4000) {
        r = x;
    } else {
        r = 0x3FFF;
    }
    return r;
}

s32 inpGetInputValue(u8 *svoice, u8 *inp) {
    u32 i;
    s32 value = 0;
    s32 v;
    u8 ctrl;

    for (i = 0; i < inp[0x10]; i++) {
        ctrl = ((struct UnkModSource *)inp)[i].ctrl;
        if (ctrl == 0x80 || ctrl == 1 || ctrl == 0xA || ctrl == 0xA0 || ctrl == 0xA1 || ctrl == 0x83 || ctrl == 0x84) {
            value -= 0x2000;
            switch (ctrl) {
                case 0xA0:
                    v = *(s16 *)(svoice + 0x16C) * 2;
                    break;
                case 0xA1:
                    v = *(s16 *)(svoice + 0x178) * 2;
                    break;
                default:
                    v = (u16)inpGetMidiCtrl(ctrl, svoice[0x4E], svoice[0x4F]) - 0x2000;
                    break;
            }
            v = (v * ((struct UnkModSource *)inp)[i].scale) >> 8;
            v = clampBipolar(v);
            // case 0 first and the -0x2000 arm last in both clamps: that is the order in which cross-jumping
            // merges case 2's -0x2000 arm into case 1's and case 1's upper test into case 2's, as in the target
            switch (((struct UnkModSource *)inp)[i].combine) {
                case 0:
                    value = v;
                    break;
                case 1:
                    value += v;
                    if (value >= -0x2000) {
                        if (value < 0x2000) {
                            v = value;
                        } else {
                            v = 0x1FFF;
                        }
                    } else {
                        v = -0x2000;
                    }
                    value = v;
                    break;
                case 2:
                    value = (value * v) >> 13;
                    if (value >= -0x2000) {
                        if (value < 0x2000) {
                            v = value;
                        } else {
                            v = 0x1FFF;
                        }
                    } else {
                        v = -0x2000;
                    }
                    value = v;
                    break;
            }
            value += 0x2000;
        } else {
            v = ((u16)inpGetMidiCtrl(ctrl, svoice[0x4E], svoice[0x4F]) * ((struct UnkModSource *)inp)[i].scale) >> 8;
            if (v >= 0x4000) {
                v = 0x3FFF;
            }
            switch (((struct UnkModSource *)inp)[i].combine) {
                case 0:
                    value = v;
                    break;
                case 1:
                    value += v;
                    value = clampUnipolar(value);
                    break;
                case 2:
                    value = (u32)(value * v) >> 14;
                    value = clampUnipolar(value);
                    break;
            }
        }
    }
    return (u16)value;
}

s32 inpGetInputValue(u8 *, u8 *);

inline u16 inpGetVolume(u8 *svoice) {
    return inpGetInputValue(svoice, svoice + 0xC0);
}

inline u16 inpGetPanning(u8 *svoice) {
    return inpGetInputValue(svoice, svoice + 0xD2);
}

inline u16 inpGetSurPanning(u8 *svoice) {
    return inpGetInputValue(svoice, svoice + 0xE4);
}

inline u16 inpGetPitchBend(u8 *svoice) {
    return inpGetInputValue(svoice, svoice + 0xF6);
}

inline u16 inpGetDoppler(u8 *svoice) {
    return inpGetInputValue(svoice, svoice + 0x108);
}

inline u16 inpGetModulation(u8 *svoice) {
    return inpGetInputValue(svoice, svoice + 0x11A);
}

inline u16 inpGetPedal(u8 *svoice) {
    return inpGetInputValue(svoice, svoice + 0x12C);
}

inline u16 inpGetPortamento(u8 *svoice) {
    return inpGetInputValue(svoice, svoice + 0x13E);
}

inline u16 inpGetReverb(u8 *svoice) {
    return inpGetInputValue(svoice, svoice + 0x150);
}

struct UnkSortedValueEntry {
    s32 value;
    u16 key;
    u16 pad;
};

extern s32 dataCurveNum;
extern s32 dataKeymapNum;
extern struct UnkSortedValueEntry dataCurveTab[];
extern struct UnkSortedValueEntry dataKeymapTab[];

s32 dataInsertKeymap(u16 id, s32 keymap) {
    s32 i;
    s32 j;

    hwDisableIrq();
    for (i = 0; i < dataKeymapNum; i++) {
        if (dataKeymapTab[i].key >= id) {
            break;
        }
    }
    if (i < dataKeymapNum) {
        if (dataKeymapTab[i].key == id || dataKeymapNum >= 0x100) {
            goto fail;
        }
        for (j = dataKeymapNum - 1; j >= i; j--) {
            dataKeymapTab[j + 1] = dataKeymapTab[j];
        }
        dataKeymapNum++;
    } else {
        if (dataKeymapNum >= 0x100) {
        fail:
            hwEnableIrq();
            return 0;
        }
        dataKeymapNum++;
    }
    dataKeymapTab[i].key = id;
    dataKeymapTab[i].value = keymap;
    hwEnableIrq();
    return 1;
}

s32 dataRemoveKeymap(u16 id) {
    s32 i;
    s32 j;

    hwDisableIrq();
    for (i = 0; i < dataKeymapNum; i++) {
        if (dataKeymapTab[i].key == id) {
            break;
        }
    }
    if (i != dataKeymapNum) {
        for (j = i + 1; j < dataKeymapNum; j++) {
            dataKeymapTab[j - 1] = dataKeymapTab[j];
        }
        dataKeymapNum--;
        hwEnableIrq();
        return 1;
    }
    hwEnableIrq();
    return 0;
}

struct UnkSortedTaggedEntry {
    s32 value;
    u16 key;
    u16 tag;
};

extern s32 dataLayerNum;
extern struct UnkSortedTaggedEntry dataLayerTab[];

s32 dataInsertLayer(u16 id, s32 layer, u16 num) {
    s32 i;
    s32 j;

    hwDisableIrq();
    for (i = 0; i < dataLayerNum; i++) {
        if (dataLayerTab[i].key >= id) {
            break;
        }
    }
    if (i < dataLayerNum) {
        if (dataLayerTab[i].key == id || dataLayerNum >= 0x100) {
            goto fail;
        }
        for (j = dataLayerNum - 1; j >= i; j--) {
            dataLayerTab[j + 1] = dataLayerTab[j];
        }
        dataLayerNum++;
    } else {
        if (dataLayerNum >= 0x100) {
        fail:
            hwEnableIrq();
            return 0;
        }
        dataLayerNum++;
    }
    dataLayerTab[i].key = id;
    dataLayerTab[i].value = layer;
    dataLayerTab[i].tag = num;
    hwEnableIrq();
    return 1;
}

s32 dataRemoveLayer(u16 id) {
    s32 i;
    s32 j;

    hwDisableIrq();
    for (i = 0; i < dataLayerNum; i++) {
        if (dataLayerTab[i].key == id) {
            break;
        }
    }
    if (i != dataLayerNum) {
        for (j = i + 1; j < dataLayerNum; j++) {
            dataLayerTab[j - 1] = dataLayerTab[j];
        }
        dataLayerNum--;
        hwEnableIrq();
        return 1;
    }
    hwEnableIrq();
    return 0;
}

s32 dataInsertCurve(u16 id, s32 curve) {
    s32 i;
    s32 j;

    hwDisableIrq();
    for (i = 0; i < dataCurveNum; i++) {
        if (dataCurveTab[i].key >= id) {
            break;
        }
    }
    if (i < dataCurveNum) {
        if (dataCurveTab[i].key == id || dataCurveNum >= 0x100) {
            goto fail;
        }
        for (j = dataCurveNum - 1; j >= i; j--) {
            dataCurveTab[j + 1] = dataCurveTab[j];
        }
        dataCurveNum++;
    } else {
        if (dataCurveNum >= 0x100) {
        fail:
            hwEnableIrq();
            return 0;
        }
        dataCurveNum++;
    }
    dataCurveTab[i].key = id;
    dataCurveTab[i].value = curve;
    hwEnableIrq();
    return 1;
}

s32 dataRemoveCurve(u16 id) {
    s32 i;
    s32 j;

    hwDisableIrq();
    for (i = 0; i < dataCurveNum; i++) {
        if (dataCurveTab[i].key == id) {
            break;
        }
    }
    if (i != dataCurveNum) {
        for (j = i + 1; j < dataCurveNum; j++) {
            dataCurveTab[j - 1] = dataCurveTab[j];
        }
        dataCurveNum--;
        hwEnableIrq();
        return 1;
    }
    hwEnableIrq();
    return 0;
}

struct UnkSortedWideEntry {
    s32 data;
    s32 base;
    u16 key;
    u16 pad;
};

extern s32 dataSmpSDirNum;
extern struct UnkSortedWideEntry dataSmpSDirs[];

s32 dataInsertSDir(u16 id, s32 data, s32 base) {
    s32 i;
    s32 j;

    hwDisableIrq();
    for (i = 0; i < dataSmpSDirNum; i++) {
        if (dataSmpSDirs[i].key >= id) {
            break;
        }
    }
    if (i < dataSmpSDirNum) {
        if (dataSmpSDirs[i].key == id || dataSmpSDirNum >= 0x100) {
            goto fail;
        }
        for (j = dataSmpSDirNum - 1; j >= i; j--) {
            dataSmpSDirs[j + 1] = dataSmpSDirs[j];
        }
        dataSmpSDirNum++;
    } else {
        if (dataSmpSDirNum >= 0x100) {
        fail:
            hwEnableIrq();
            return 0;
        }
        dataSmpSDirNum++;
    }
    dataSmpSDirs[i].key = id;
    dataSmpSDirs[i].data = data;
    dataSmpSDirs[i].base = base;
    hwEnableIrq();
    return 1;
}

s32 dataRemoveSDir(u16 id) {
    s32 i;
    s32 j;

    hwDisableIrq();
    for (i = 0; i < dataSmpSDirNum; i++) {
        if (dataSmpSDirs[i].key == id) {
            break;
        }
    }
    if (i != dataSmpSDirNum) {
        for (j = i + 1; j < dataSmpSDirNum; j++) {
            dataSmpSDirs[j - 1] = dataSmpSDirs[j];
        }
        dataSmpSDirNum--;
        hwEnableIrq();
        return 1;
    }
    hwEnableIrq();
    return 0;
}

struct UnkSortedVoiceEntry {
    u16 key;
    u16 macro;
    u8 maxVoices;
    u8 priority;
    u8 volume;
    u8 panning;
    u8 note;
    u8 vGroup;
    u8 padA[2];
};

extern s32 dataFXNum;
extern struct UnkSortedVoiceEntry dataFXTab[];

s32 dataInsertFX(u16 id, u16 macro, u8 panning, u8 volume, u8 priority, u8 maxVoices, u8 note) {
    s32 i;
    s32 j;

    hwDisableIrq();
    for (i = 0; i < dataFXNum; i++) {
        if (dataFXTab[i].key >= id) {
            break;
        }
    }
    if (i < dataFXNum) {
        if (dataFXTab[i].key != id) {
            if (dataFXNum >= 0x100) {
                goto fail;
            }
            for (j = dataFXNum - 1; j >= i; j--) {
                dataFXTab[j + 1] = dataFXTab[j];
            }
            dataFXNum++;
        }
    } else {
        if (dataFXNum >= 0x100) {
        fail:
            hwEnableIrq();
            return 0;
        }
        dataFXNum++;
    }
    dataFXTab[i].key = id;
    dataFXTab[i].macro = macro;
    dataFXTab[i].panning = panning;
    dataFXTab[i].volume = volume;
    dataFXTab[i].priority = priority;
    dataFXTab[i].maxVoices = maxVoices;
    dataFXTab[i].note = note;
    dataFXTab[i].vGroup = 0x1F;
    hwEnableIrq();
    return 1;
}

s32 dataRemoveFX(u16 id) {
    s32 i;
    s32 j;

    hwDisableIrq();
    for (i = 0; i < dataFXNum; i++) {
        if (dataFXTab[i].key == id) {
            break;
        }
    }
    if (i != dataFXNum) {
        for (j = i + 1; j < dataFXNum; j++) {
            dataFXTab[j - 1] = dataFXTab[j];
        }
        dataFXNum--;
        hwEnableIrq();
        return 1;
    }
    hwEnableIrq();
    return 0;
}

struct UnkSequencerPair {
    u16 num;
    u16 subTabIndex;
};

extern struct UnkSequencerPair dataMacMainTab[];
extern struct UnkSortedValueEntry dataMacSubTabmem[];
extern s32 dataMacTotal;

s32 dataInsertMacro(u16 id, s32 macro) {
    u32 bucket;
    s32 start;
    s32 pos;
    s32 i;
    s32 j;

    hwDisableIrq();
    bucket = id >> 6;
    if (dataMacMainTab[bucket].num == 0) {
        start = pos = dataMacMainTab[bucket].subTabIndex = dataMacTotal;
    } else {
        start = dataMacMainTab[bucket].subTabIndex;
        for (i = 0; i < dataMacMainTab[bucket].num; i++) {
            if (dataMacSubTabmem[start + i].key >= id) {
                break;
            }
        }
        if (i < dataMacMainTab[bucket].num) {
            pos = start + i;
            if (dataMacSubTabmem[pos].key == id) {
                goto fail;
            }
        } else {
            pos = start + i;
        }
    }
    if (dataMacTotal >= 0x400) {
        goto fail;
    }
    for (j = 0; j < 0x200; j++) {
        if (start < dataMacMainTab[j].subTabIndex) {
            dataMacMainTab[j].subTabIndex++;
        }
    }
    for (i = dataMacTotal - 1; i >= pos; i--) {
        dataMacSubTabmem[i + 1] = dataMacSubTabmem[i];
    }
    dataMacSubTabmem[pos].key = id;
    dataMacSubTabmem[pos].value = macro;
    dataMacMainTab[bucket].num++;
    dataMacTotal++;
    hwEnableIrq();
    return 1;
fail:
    hwEnableIrq();
    return 0;
}

s32 dataRemoveMacro(u16 id) {
    u32 bucket;
    s32 start;
    s32 i;
    s32 j;

    hwDisableIrq();
    bucket = id >> 6;
    if (dataMacMainTab[bucket].num != 0) {
        start = dataMacMainTab[bucket].subTabIndex;
        for (i = 0; i < dataMacMainTab[bucket].num; i++) {
            if (dataMacSubTabmem[start + i].key == id) {
                break;
            }
        }
        if (i < dataMacMainTab[bucket].num) {
            for (i = start + i + 1; i < dataMacTotal; i++) {
                dataMacSubTabmem[i - 1] = dataMacSubTabmem[i];
            }
            for (j = 0; j < 0x200; j++) {
                if (start < dataMacMainTab[j].subTabIndex) {
                    dataMacMainTab[j].subTabIndex--;
                }
            }
            dataMacMainTab[bucket].num--;
            dataMacTotal--;
        }
    }
    hwEnableIrq();
    return 0;
}

inline void *sndBSearch(void *key, u8 *base, u32 num, s32 len, s32 (*cmpFunc)(void *, void *)) {
    s32 lo;
    s32 hi;
    s32 mid;
    s32 cmp;
    u8 *entry;

    if (num != 0) {
        lo = 1;
        hi = num;
        do {
            mid = (lo + hi) >> 1;
            entry = base + len * (mid - 1);
            cmp = cmpFunc(key, entry);
            if (cmp == 0) {
                return entry;
            }
            if (cmp < 0) {
                hi = mid - 1;
            } else {
                lo = mid + 1;
            }
        } while (lo <= hi);
    }
    return NULL;
}

s32 maccmp(u8 *a, u8 *b) {
    return *(u16 *)(a + 4) - *(u16 *)(b + 4);
}

extern u32 dataGetMacroMain;
extern u16 dataGetMacroKeyId;
extern u8 dataGetMacroKey[];
extern s32 dataGetMacroBase;
extern u8 **dataGetMacroResult;

u8 *dataGetMacro(u16 id) {
    u32 bucket = id >> 6;
    u8 **entry;

    dataGetMacroMain = bucket;
    if (dataMacMainTab[bucket].num != 0) {
        dataGetMacroKeyId = id;
        dataGetMacroBase = dataMacMainTab[bucket].subTabIndex;
        entry = sndBSearch(dataGetMacroKey, (u8 *)&dataMacSubTabmem[dataGetMacroBase], dataMacMainTab[bucket].num, 8, (s32 (*)(void *, void *))maccmp);
        dataGetMacroResult = entry;
        if (entry != NULL) {
            return *entry;
        }
    }
    return NULL;
}

s32 smpcmp(u8 *a, u8 *b) {
    return *(u16 *)(a + 8) - *(u16 *)(b + 8);
}

struct UnkWidePairSource {
    s32 info;
    s32 length;
    s32 loopOffset;
    s32 loopLength;
};

struct UnkWidePairEntry {
    struct UnkWidePairSource *data;
    s32 base;
};

struct UnkWidePairRecord {
    s32 info;
    s32 addr;
    s32 offset;
    s32 length;
    s32 loop;
    s32 loopLength;
    u8 compType;
};

extern u16 dataGetSampleKeyId;
extern u8 dataGetSampleKey[];
extern struct UnkWidePairEntry *dataGetSampleResult;
extern struct UnkWidePairSource *dataGetSampleHeader;

s32 dataGetSample(u16 id, struct UnkWidePairRecord *newsmp) {
    struct UnkWidePairEntry *entry;
    struct UnkWidePairSource *src;

    dataGetSampleKeyId = id;
    entry = sndBSearch(dataGetSampleKey, (u8 *)dataSmpSDirs, dataSmpSDirNum, 12, (s32 (*)(void *, void *))smpcmp);
    dataGetSampleResult = entry;
    if (entry == NULL) {
        goto fail;
    } else {
        src = entry->data;
        newsmp->info = src->info;
        newsmp->addr = entry->base;
        newsmp->offset = 0;
        newsmp->loop = src->loopOffset;
        newsmp->length = src->length & 0xFFFFFF;
        dataGetSampleHeader = src;
        newsmp->loopLength = src->loopLength;
        newsmp->compType = ((u8 *)src)[4];
    }
    return 0;
fail:
    return -1;
}

s32 curvecmp(u8 *a, u8 *b) {
    return *(u16 *)(a + 4) - *(u16 *)(b + 4);
}

extern u16 dataGetCurveKeyId;
extern u8 dataGetCurveKey[];
extern s32 *dataGetCurveResult;
extern u16 dataGetKeymapKeyId;
extern u8 dataGetKeymapKey[];
extern s32 *dataGetKeymapResult;

inline s32 dataGetCurve(u16 id) {
    s32 *entry;

    dataGetCurveKeyId = id;
    entry = sndBSearch(dataGetCurveKey, (u8 *)dataCurveTab, dataCurveNum, 8, (s32 (*)(void *, void *))curvecmp);
    dataGetCurveResult = entry;
    if (entry != NULL) {
        return *entry;
    }
    return 0;
}

inline s32 dataGetKeymap(u16 id) {
    s32 *entry;

    dataGetKeymapKeyId = id;
    entry = sndBSearch(dataGetKeymapKey, (u8 *)dataKeymapTab, dataKeymapNum, 8, (s32 (*)(void *, void *))curvecmp);
    dataGetKeymapResult = entry;
    if (entry != NULL) {
        return *entry;
    }
    return 0;
}

s32 layercmp(u8 *a, u8 *b) {
    return *(u16 *)(a + 4) - *(u16 *)(b + 4);
}

extern u16 dataGetLayerKeyId;
extern u8 dataGetLayerKey[];
extern s32 *dataGetLayerResult;

inline s32 dataGetLayer(u16 id, u16 *n) {
    s32 *entry;

    dataGetLayerKeyId = id;
    entry = sndBSearch(dataGetLayerKey, (u8 *)dataLayerTab, dataLayerNum, 8, (s32 (*)(void *, void *))layercmp);
    dataGetLayerResult = entry;
    if (entry != NULL) {
        *n = ((u16 *)entry)[3];
        return *dataGetLayerResult;
    }
    return 0;
}

s32 fxcmp(u16 *a, u16 *b) {
    return *a - *b;
}

extern u16 dataGetFXKey;

inline struct UnkSortedVoiceEntry *dataGetFX(u16 id) {
    dataGetFXKey = id;
    return sndBSearch(&dataGetFXKey, (u8 *)dataFXTab, dataFXNum, 12, (s32 (*)(void *, void *))fxcmp);
}

struct UnkVoiceListNode {
    struct UnkVoiceListNode *next;
    struct UnkVoiceListNode *prev;
    u32 handle;
    s32 slot;
};

struct UnkVoicePoolEntry {
    s32 addr;
    u8 pad04[0xC];
    s32 child;
    s32 parent;
    struct UnkVoiceListNode *vidList;
    u8 pad1C[8];
    u32 cFlags;
    s32 age;
    u8 pad2C[2];
    u8 prio;
    u8 pad2F[0x15];
    s32 sweepOff[2];
    u8 sweepNum[2];
    u8 pad4E[2];
    u8 fxFlag;
    u8 pad51[3];
    u16 curNote;
    u8 pad56[0xE];
    s32 id;
    u8 pad68[0x1C];
    s32 sweepAdd[2];
    u8 pad8C[0x20];
    u8 sweepCnt[2];
    u8 padAE[0xB];
    u8 block;
    u8 padBA[0xC2];
};

extern struct UnkVoicePoolEntry synthVoice[];

/* Single-field views of the 0x17C-byte voice pool, under the names the target relocations use. */
struct UnkPoolWord {
    s32 value;
    u8 pad04[0x178];
};

struct UnkPoolHalf {
    u16 value;
    u8 pad02[0x17A];
};

struct UnkPoolByte {
    u8 value;
    u8 pad01[0x17B];
};

extern struct UnkPoolWord synthVoiceId[]; /* +0x64 */
extern struct UnkPoolWord synthVoiceCFlags[]; /* +0x24 */
extern struct UnkPoolWord synthVoiceChild[]; /* +0x10 */
extern struct UnkPoolHalf synthVoiceCurOutputVolume[]; /* +0xBE */
extern struct UnkPoolByte synthVoiceSetupMidiSet[]; /* +0x59 */
extern struct UnkPoolByte synthVoiceMidiSet[]; /* +0x4F */
extern struct UnkVoiceListNode *vidRoot;
extern struct UnkVoiceListNode *vidFree;
struct UnkSynthVoice;

void vidRemoveVoiceReferences(struct UnkSynthVoice *svoice) {
    struct UnkVoicePoolEntry *voice = (struct UnkVoicePoolEntry *)svoice;
    struct UnkVoiceListNode *node;
    struct UnkVoiceListNode *free;
    s32 prev;

    if (voice->id != -1) {
        prev = voice->parent;
        if (prev != -1) {
            synthVoice[prev & 0xFF].child = voice->child;
            if (voice->child != -1) {
                synthVoice[voice->child & 0xFF].parent = voice->parent;
            }
        } else if (voice->child != prev) {
            voice->vidList->slot = voice->child;
            synthVoice[voice->child & 0xFF].parent = prev;
            synthVoice[voice->child & 0xFF].vidList = voice->vidList;
        } else {
            if (voice->vidList->prev != NULL) {
                voice->vidList->prev->next = voice->vidList->next;
            } else {
                vidRoot = voice->vidList->next;
            }
            node = voice->vidList;
            if (node->next != NULL) {
                node->next->prev = node->prev;
                node = voice->vidList;
            }
            free = vidFree;
            node->next = free;
            if (free != NULL) {
                free->prev = voice->vidList;
            }
            voice->vidList->prev = NULL;
            vidFree = voice->vidList;
        }
    }
}

extern u32 vidCurrentId;

static inline u32 get_newvid(void) {
    u32 handle;

    do {
        handle = vidCurrentId++;
    } while (handle == (u32)-1);
    return handle;
}

u32 vidMakeNew(struct UnkVoicePoolEntry *svoice) {
    u32 handle;
    struct UnkVoiceListNode *node;
    struct UnkVoiceListNode *prev;
    struct UnkVoiceListNode *new;

    handle = get_newvid();
    prev = NULL;
    for (node = vidRoot; node != NULL; node = node->next) {
        if (handle < node->handle) {
            break;
        }
        if (node->handle == handle) {
            handle = get_newvid();
        }
        prev = node;
    }
    new = vidFree;
    if (new == NULL) {
        return -1;
    }
    vidFree = new->next;
    if (vidFree != NULL) {
        vidFree->prev = NULL;
    }
    if (prev == NULL) {
        vidRoot = new;
    } else {
        prev->next = new;
    }
    new->prev = prev;
    new->next = node;
    if (node != NULL) {
        node->prev = new;
    }
    new->handle = handle;
    new->slot = svoice->id;
    svoice->vidList = new;
    return handle;
}

static inline struct UnkVoiceListNode *get_vidlist(u32 vid) {
    struct UnkVoiceListNode *node;

    for (node = vidRoot; node != NULL; node = node->next) {
        if (node->handle == vid) {
            return node;
        }
        if (node->handle > vid) {
            return NULL;
        }
    }
    return NULL;
}

static inline s32 vidGetInternalIdInline(s32 vid) {
    struct UnkVoiceListNode *node;

    if (vid != -1) {
        node = get_vidlist(vid);
        if (node != NULL) {
            return node->slot;
        }
    }
    return -1;
}

s32 vidGetInternalId(s32 vid) {
    struct UnkVoiceListNode *node;

    if (vid != -1) {
        node = get_vidlist(vid);
        if (node != NULL) {
            return node->slot;
        }
    }
    return -1;
}

/* MusyX synthIdleWaitActive: set around the voice scan in sndIsIdle (sndIsIdle), which the menus poll
   from the game thread, and read by the voice allocator on the audio side; volatile for that sharing (the target
   keeps the stores in initMusyXEngine out of delay slots, as a volatile access must be). */
extern volatile u8 synthIdleWaitActive;
extern u8 synthInfoVoiceNum;
extern u8 synthInfoMaxMusic;
extern u8 synthInfoMaxSFX;
extern struct UnkPoolWord synthVoiceAge[]; /* +0x28 */
extern struct UnkPoolByte synthVoicePrio[]; /* +0x2E */
extern struct UnkPoolByte synthVoiceFxFlag[]; /* +0x50 */
extern struct UnkPoolHalf synthVoiceAllocId[]; /* +0xB6 */
extern struct UnkPoolByte synthVoiceBlock[]; /* +0xB9 */

/* MusyX voiceAllocate: the best-candidate updates are written as nested ifs with one `best = i` per arm, as in the
   MusyX source; jump2 cross-jumps the arms afterwards, but the extra stores give i the weight that puts it in t0. */
s32 voiceAllocate(u8 prio, u8 maxVoices, u16 allocId, u8 fxFlag) {
    s32 limit;
    s32 keyCount;
    s32 groupCount;
    s32 keyBest;
    s32 groupBest;
    s32 i;

    if (synthIdleWaitActive == 0) {
        if (fxFlag) {
            limit = synthInfoMaxSFX;
        } else {
            limit = synthInfoMaxMusic;
        }
        if (maxVoices < synthInfoVoiceNum) {
            goto search;
        }
        if (limit < synthInfoVoiceNum) {
        search:
            keyCount = 0;
            groupCount = 0;
            keyBest = -1;
            groupBest = -1;
            for (i = 0; i < synthInfoVoiceNum; i++) {
                if (synthVoiceBlock[i].value != 0) {
                    continue;
                }
                if (synthVoice[i].addr == 0) {
                    continue;
                }
                if (synthVoiceFxFlag[i].value == fxFlag) {
                    groupCount++;
                    if (!(synthVoiceCFlags[i].value & 1)) {
                        if (groupBest != -1) {
                            if (synthVoicePrio[i].value != synthVoicePrio[groupBest].value) {
                                if (synthVoicePrio[i].value < synthVoicePrio[groupBest].value) {
                                    groupBest = i;
                                }
                            } else if ((u32)synthVoiceAge[i].value < (u32)synthVoiceAge[groupBest].value) {
                                groupBest = i;
                            }
                        } else {
                            groupBest = i;
                        }
                    }
                }
                if (synthVoiceAllocId[i].value == allocId) {
                    keyCount++;
                    if (!(synthVoiceCFlags[i].value & 1)) {
                        if (keyBest != -1) {
                            if (synthVoicePrio[i].value != synthVoicePrio[keyBest].value) {
                                if (synthVoicePrio[i].value < synthVoicePrio[keyBest].value) {
                                    keyBest = i;
                                }
                            } else if ((u32)synthVoiceAge[i].value < (u32)synthVoiceAge[keyBest].value) {
                                keyBest = i;
                            }
                        } else {
                            keyBest = i;
                        }
                    }
                }
            }
            if (keyCount >= maxVoices) {
                if (keyBest != -1 && prio >= synthVoicePrio[keyBest].value) {
                    return keyBest;
                }
                return -1;
            }
            if (groupCount >= limit) {
                if (groupBest != -1 && prio >= synthVoicePrio[groupBest].value) {
                    return groupBest;
                }
                return -1;
            }
        }
        keyBest = -1;
        for (i = 0; i < synthInfoVoiceNum; i++) {
            if (synthVoiceCFlags[i].value & 1) {
                continue;
            }
            if (synthVoiceBlock[i].value != 0) {
                continue;
            }
            if (keyBest != -1) {
                if (synthVoicePrio[i].value < synthVoicePrio[keyBest].value) {
                    keyBest = i;
                } else if (synthVoicePrio[keyBest].value == synthVoicePrio[i].value &&
                     (u32)synthVoiceAge[keyBest].value > (u32)synthVoiceAge[i].value) {
                    keyBest = i;
                }
            } else {
                keyBest = i;
            }
        }
        if (keyBest != -1 && prio >= synthVoicePrio[keyBest].value) {
            return keyBest;
        }
    }
    return -1;
}

s32 voiceAllocate(u8, u8, u16, u8);

struct UnkSynthVoice;

s32 voiceBlock(u8 prio) {
    s32 slot = voiceAllocate(prio, 0xFF, 0xFFFF, 1);

    if (slot != -1) {
        synthVoice[slot].block = 1;
        vidRemoveVoiceReferences((struct UnkSynthVoice *)&synthVoice[slot]);
        synthVoice[slot].id = -1;
        if (hwIsActive(slot)) {
            hwBreak(slot);
        }
        synthVoice[slot].addr = 0;
        synthVoice[slot].prio = 0;
    }
    return slot;
}

void voiceUnblock(s32 voice) {
    if (voice != -1) {
        if (hwIsActive(voice)) {
            hwBreak(voice);
        }
        synthVoiceBlock[voice].value = 0;
    }
}

struct UnkGlideVoice {
    u8 pad00[0x24];
    u32 cFlags;
    u8 pad28[0x48];
    u32 curPitch;
    u8 pad74[0x20];
    u32 portTime;
    u32 portDuration;
    u32 portStartPitch;
};

extern s32 gSynthDeltaTime;

static inline u32 computeVoiceGlidePitchInline(struct UnkGlideVoice *svoice) {
    u32 pos;
    u32 end;
    u32 t;

    if (svoice->cFlags & 0x800) {
        pos = svoice->portTime;
        end = svoice->portDuration;
        if (pos < end) {
            t = (pos << 8) / (end >> 8);
            svoice->portTime = pos + gSynthDeltaTime;
            return t * (svoice->curPitch >> 16) + (0x10000 - t) * (svoice->portStartPitch >> 16);
        }
    }
    return svoice->curPitch;
}

u32 computeVoiceGlidePitch(struct UnkGlideVoice *svoice) {
    return computeVoiceGlidePitchInline(svoice);
}

u16 synthGetVolume(s32 vid) {
    s32 slot = vidGetInternalIdInline(vid);

    if (slot != -1) {
        if (synthVoiceId[slot & 0xFF].value == slot) {
            if (!(synthVoiceCFlags[slot & 0xFF].value & 2)) {
                return synthVoiceCurOutputVolume[slot & 0xFF].value;
            }
        }
        return 0;
    }
    return 0;
}

extern struct UnkPoolByte synthVoiceMidi[]; /* +0x4E */
extern struct UnkPoolHalf synthVoiceCurNote[]; /* +0x54 */
extern struct UnkPoolWord synthVoiceSInfo[]; /* +0x60 */
extern struct UnkPoolWord synthVoiceCurPitch[]; /* +0x70 */
extern struct UnkPoolWord synthVoiceParent[]; /* +0x14 */
extern struct UnkPoolWord synthVoicePortTime[]; /* +0x94 */
extern struct UnkPoolWord synthVoicePortStartPitch[]; /* +0x9C */
extern struct UnkPoolByte synthVoiceLastNote[]; /* +0xBD */
s32 musyxComputeNotePlaybackRate(u8, s32);

/* Inline copy of vidMakeNew, which the original inlines here. */
static inline u32 vidMakeNewInline(struct UnkVoicePoolEntry *svoice) {
    u32 handle;
    struct UnkVoiceListNode *node;
    struct UnkVoiceListNode *prev;
    struct UnkVoiceListNode *new;

    handle = get_newvid();
    prev = NULL;
    for (node = vidRoot; node != NULL; node = node->next) {
        if (handle < node->handle) {
            break;
        }
        if (node->handle == handle) {
            handle = get_newvid();
        }
        prev = node;
    }
    new = vidFree;
    if (new == NULL) {
        return -1;
    }
    vidFree = new->next;
    if (vidFree != NULL) {
        vidFree->prev = NULL;
    }
    if (prev == NULL) {
        vidRoot = new;
    } else {
        prev->next = new;
    }
    new->prev = prev;
    new->next = node;
    if (node != NULL) {
        node->prev = new;
    }
    new->handle = handle;
    new->slot = svoice->id;
    svoice->vidList = new;
    return handle;
}

/* The key (+0x54) and the chain links (+0x10, +0x14) are accessed through the one pool symbol synthVoice, as
   in the original: gcc then sees the halfword store and the following byte load of +0x55 (the low byte, from the
   u16 passed as a u8) as overlapping, and keeps the two link stores in source order. Its relocations name
   synthVoice+off where splat's names are D_main_bss_8013D8xx: same addresses, same ROM bytes. */
s32 do_voice_portamento(u8 key, u8 midi, u8 midiSet) {
    s32 handle = -1;
    u32 i;
    struct UnkVoicePoolEntry *voice;
    s32 prev UB_INIT(0);
    u32 pitch;
    s32 oldKey;
    u32 flags;

    for (i = 0; i < synthInfoVoiceNum; i++) {
        voice = &synthVoice[i];
        if (synthVoiceMidi[i].value != midi) {
            continue;
        }
        if (synthVoiceMidiSet[i].value != midiSet) {
            continue;
        }
        flags = synthVoiceCFlags[i].value;
        if (!(flags & 0x10)) {
            continue;
        }
        if (flags & 8) {
            if (!(flags & 0x4000000)) {
                continue;
            }
        }
        if (!hwIsActive(i)) {
            continue;
        }
        pitch = computeVoiceGlidePitchInline((struct UnkGlideVoice *)voice);
        oldKey = synthVoice[i].curNote;
        synthVoice[i].curNote = key;
        synthVoicePortStartPitch[i].value = pitch;
        synthVoicePortTime[i].value = 0;
        synthVoiceLastNote[i].value = oldKey;
        synthVoiceCurPitch[i].value = musyxComputeNotePlaybackRate(synthVoice[i].curNote, synthVoiceSInfo[i].value) << 16;
        vidRemoveVoiceReferences((struct UnkSynthVoice *)&synthVoice[i]);
        if (handle == -1) {
            synthVoiceChild[i].value = -1;
            synthVoiceParent[i].value = -1;
            handle = vidMakeNewInline(&synthVoice[i]);
        } else {
            synthVoice[prev & 0xFF].child = synthVoiceId[i].value;
            synthVoice[i].parent = prev;
        }
        prev = synthVoiceId[i].value;
    }
    if (handle != -1) {
        if (synthVoiceMidiSet[i].value != 0xFF) {
            midi_lastNote[synthVoiceMidiSet[i].value][midi] = key;
        } else {
            fx_lastNote[midi] = key;
        }
    }
    return handle;
}

s32 do_voice_portamento(u8, u8, u8);

inline s32 check_portamento(u8 key, u8 midi, u8 midiSet) {
    s32 voice;

    if (midi != 0xFF && inpGetMidiPortState(midi, midiSet) != 0) {
        voice = do_voice_portamento(key & 0x7F, midi, midiSet);
        if (voice != -1) {
            return voice;
        }
    }
    return -1;
}

extern struct UnkPoolWord synthVoiceCurAddr[]; /* +0x04 */
extern struct UnkPoolWord synthVoiceCallStackAddr[]; /* +0x08 */
extern struct UnkPoolHalf synthVoiceAgeSpeed[]; /* +0x2C */
extern struct UnkPoolWord synthVoiceWait[]; /* +0x40 */
extern struct UnkPoolHalf synthVoiceOrgNote[]; /* +0x52 */
extern struct UnkPoolByte synthVoiceSetupVol[]; /* +0x56 */
extern struct UnkPoolByte synthVoiceSetupPan[]; /* +0x57 */
extern struct UnkPoolByte synthVoiceSetupMidi[]; /* +0x58 */
extern struct UnkPoolByte synthVoiceSetupTrack[]; /* +0x5A */
extern struct UnkPoolHalf synthVoiceMacroId[]; /* +0x68 */
extern struct UnkPoolByte synthVoiceSetupVGroup[]; /* +0xBB */
extern struct UnkPoolByte synthVoiceCurDetune[]; /* +0xBC */
void inpResetMidiCtrl(u8, u8);

s32 macStart(u32 macKey, u16 allocId, u8 key, u8 vol, u8 pan, u8 midi, u8 midiSet, u16 step, u16 trackId, u8 newVid, u8 vGroup) {
    u8 prio = macKey >> 8;
    u8 maxVoices = macKey; /* needed to match: a u8 copy of macKey is what lives across the first call */
    u32 id = macKey >> 16;
    u8 note = key;
    u8 *table;
    s32 slot;

    table = dataGetMacro(id);
    if (table != NULL) {
        slot = voiceAllocate(prio, maxVoices, allocId, note >> 7);
        if (slot != -1) {
            vidRemoveVoiceReferences((struct UnkSynthVoice *)&synthVoice[slot]);
            synthVoiceCFlags[slot].value = (synthVoiceCFlags[slot].value & 0x10) | 2;
            if (hwIsActive(slot)) {
                synthVoiceCFlags[slot].value |= 1;
            }
            synthVoiceWait[slot].value = 0;
            if (key & 0x80) {
                note = key & 0x7F;
                synthVoiceFxFlag[slot].value = 1;
                inpResetMidiCtrl(slot, 0xFF);
                synthVoiceSetupMidi[slot].value = slot;
                synthVoiceSetupMidiSet[slot].value = 0xFF;
            } else {
                synthVoiceFxFlag[slot].value = 0;
                synthVoiceSetupMidi[slot].value = midi;
                synthVoiceSetupMidiSet[slot].value = midiSet;
            }
            synthVoicePrio[slot].value = prio;
            synthVoiceAge[slot].value = 0xEA600000;
            synthVoiceMacroId[slot].value = id;
            synthVoiceAllocId[slot].value = allocId;
            synthVoiceAgeSpeed[slot].value = 0x10;
            synthVoice[slot].addr = (s32)table;
            synthVoiceCurAddr[slot].value = (s32)(table + step * 8);
            synthVoiceOrgNote[slot].value = note;
            synthVoiceCurNote[slot].value = note;
            synthVoiceCurDetune[slot].value = 0;
            synthVoiceSetupVol[slot].value = vol;
            synthVoiceSetupPan[slot].value = pan;
            /* needed to match: written before D890 (the scheduler puts it after D888) */
            synthVoiceSetupTrack[slot].value = trackId;
            synthVoiceChild[slot].value = -1;
            synthVoiceParent[slot].value = -1;
            synthVoiceCallStackAddr[slot].value = 0;
            synthVoiceSetupVGroup[slot].value = vGroup;
            synthVoiceId[slot].value = (id << 16) | (note << 8) | slot;
            if (newVid != 0) {
                return vidMakeNewInline(&synthVoice[slot]);
            }
            return synthVoiceId[slot].value;
        }
    }
    return -1;
}

struct UnkKeymapEntry {
    u16 id;
    u8 lo;
    u8 hi;
    s8 transpose;
    u8 volume;
    s16 prio;
    u8 pan;
    u8 pad9[3];
};

s32 StartLayer(u32 layerKey, u16 allocId, u8 inKey, u8 inVol, u8 inPan, u8 midi, u8 midiSet, u16 step, u16 trackId, u8 vGroup) {
    u16 count;
    struct UnkKeymapEntry *base;
    struct UnkKeymapEntry *entry;
    s32 i;
    u32 handle = -1;
    s32 prev UB_INIT(0);
    s32 next;
    s32 voice;
    s32 note;
    s32 pan;
    s32 prio;
    s32 t;
    u8 vol;
    u32 key;

    base = (struct UnkKeymapEntry *)dataGetLayer(layerKey >> 16, &count);
    if (base != NULL) {
        for (i = 0; i < count; i++) {
            entry = &base[i];
            if (entry->id != 0xFFFF && (inKey & 0x7F) >= entry->lo && entry->hi >= (inKey & 0x7F)) {
                note = (inKey & 0x7F) + entry->transpose;
                note = (note < 0x80) ? ((note < 0) ? 0 : note) : 0x7F;
                voice = check_portamento(note, midi, midiSet);
                if (voice != -1) {
                    return voice;
                }
                pan = 0x80;
                if (!(entry->pan & 0x80)) {
                    /* needed to match: the subtraction as its own statement, the clamp through t */
                    pan = entry->pan - 0x40;
                    pan = inPan + pan;
                    if (pan >= 0) {
                        t = 0x7F;
                        if (pan < 0x80) {
                            t = pan;
                        }
                    } else {
                        t = 0;
                    }
                    pan = t;
                }
                vol = (inVol * entry->volume) / 127;
                /* needed to match: in one expression the layerKey byte is hoisted out of the loop */
                prio = (layerKey >> 8) & 0xFF;
                prio += entry->prio;
                prio = (prio < 0x100) ? ((prio < 0) ? 0 : prio) : 0xFF;
                /* needed to match: built in steps, or the ors are reassociated */
                key = layerKey & 0xFF;
                key |= prio << 8;
                key |= entry->id << 16;
                if (!(entry->id & 0xC000)) {
                    if (handle == (u32)-1) {
                        prev = macStart(key, allocId, note | (inKey & 0x80), vol, pan, midi, midiSet, step, trackId, 0, vGroup);
                        if (prev != -1) {
                            handle = vidMakeNewInline(&synthVoice[prev & 0xFF]);
                        }
                    } else {
                        next = macStart(key, allocId, note | (inKey & 0x80), vol, pan, midi, midiSet, step, trackId, 0, vGroup);
                        if (next != -1) {
                            synthVoice[prev & 0xFF].child = next;
                            synthVoice[next & 0xFF].parent = prev;
                            prev = next;
                        }
                    }
                }
            }
        }
    }
    return handle;
}

struct UnkKeymapNote {
    u16 id;
    s8 transpose;
    u8 pan;
    s16 prio;
    u8 pad6[2];
};

s32 synthStartSound(u32 key, u8 note, u8 vol, u8 pan, u8 midi, u8 midiSet, u16 step, u16 trackId, u8 vGroup, s16 prioOffset) {
    u16 id = key >> 16;
    s32 prio;
    s32 voice;
    struct UnkKeymapNote *table;
    s32 n;
    s32 p;
    s32 idx;

    prio = ((key >> 8) & 0xFF) + prioOffset;
    if (prio >= 0) {
        p = 0xFF;
        if (prio < 0x100) {
            p = prio;
        }
    } else {
        p = 0;
    }
    prio = p;
    key = (key & 0xFFFF00FF) | (prio << 8);
    switch (id & 0xC000) {
        case 0:
            voice = check_portamento(note, midi, midiSet);
            if (voice != -1) {
                return voice;
            }
            return macStart(key, key >> 16, note, vol, pan, midi, midiSet, step, trackId, 1, vGroup);
        case 0x4000:
            table = (struct UnkKeymapNote *)dataGetKeymap(id);
            if (table == NULL) {
                return -1;
            }
            idx = note & 0x7F;
            if (table[idx].id == 0xFFFF) {
                return -1;
            }
            if (!(table[idx].pan & 0x80)) {
                /* the original indexes with the unmasked note here */
                p = table[note].pan - 0x40;
                p += pan; /* needed to match: a separate statement, or the -0x40 is reassociated */
                if (p < 0) {
                    pan = 0;
                } else if (p >= 0x80) {
                    pan = 0x7F;
                } else {
                    pan = p;
                }
            } else {
                pan = 0x80;
            }
            n = (note & 0x7F) + table[idx].transpose;
            n = (n < 0x80) ? ((n < 0) ? 0 : n) : 0x7F;
            prio += table[idx].prio;
            prio = (prio < 0x100) ? ((prio < 0) ? 0 : prio) : 0xFF;
            key = key & 0xFF;
            key |= prio << 8;
            key |= table[idx].id << 16;
            if (!(table[idx].id & 0xC000)) {
                voice = check_portamento(n, midi, midiSet);
                if (voice != -1) {
                    return voice;
                }
                return macStart(key, id, n | (note & 0x80), vol, pan, midi, midiSet, step, trackId, 1, vGroup);
            }
            return StartLayer(key, id, n | (note & 0x80), vol, pan, midi, midiSet, step, trackId, vGroup);
        case 0x8000:
            return StartLayer(key, key >> 16, note, vol, pan, midi, midiSet, step, trackId, vGroup);
    }
    return -1;
}


inline s32 synthFXStart(u16 fid, u8 vol, u8 pan) {
    struct UnkSortedVoiceEntry *entry;
    s32 ret = -1;

    dataGetFXKey = fid;
    entry = sndBSearch(&dataGetFXKey, (u8 *)dataFXTab, dataFXNum, 12, (s32 (*)(void *, void *))fxcmp);
    if (entry != NULL) {
        if (vol == 0xFF) {
            vol = entry->volume;
        }
        if (pan == 0xFF) {
            pan = entry->panning;
        }
        ret = synthStartSound((entry->macro << 16) | (entry->priority << 8) | entry->maxVoices, entry->note | 0x80, vol, pan, 0xFF, 0xFF, 0, 0xFF, entry->vGroup, 0);
    }
    return ret;
}


s32 sndFXStart(u16 fid, u8 vol, u8 pan) {
    s32 result = -1;

    if (gMusyXActiveFlag != 0) {
        hwDisableIrq();
        result = synthFXStart(fid, vol, pan);
        hwEnableIrq();
    }
    return result;
}

s32 sndFXCheck(s32 vid) {
    if (vidGetInternalIdInline(vid) != -1) {
        return vid;
    }
    return -1;
}

void sndFXAssignVolGroup2FXId(u16 fid, u8 vGroup) {
    struct UnkSortedVoiceEntry *entry;

    if (gMusyXActiveFlag != 0) {
        hwDisableIrq();
        entry = dataGetFX(fid);
        if (entry != NULL) {
            if (vGroup != 0xFE) {
                entry->vGroup = vGroup;
                synthSetMusicVolumeType(vGroup, 3);
            } else {
                entry->vGroup = 0x1F;
            }
        }
        hwEnableIrq();
    }
}

s32 sndFXPedal(s32 vid, u8 pedal) {
    s32 result = -1;
    u32 idx;

    if (gMusyXActiveFlag != 0) {
        hwDisableIrq();
        vid = vidGetInternalIdInline(vid);
        while (vid != -1) {
            idx = vid & 0xFF;
            if (synthVoiceId[idx].value != vid) {
                break;
            }
            if (synthVoiceCFlags[idx].value & 2) {
                // The 7-bit value goes through the 14-bit setter (MusyX synthFXSetCtrl14). Its value arithmetic,
                // hoisted out of the loop, is what keeps loop.c from also hoisting the loop-test -1; the plain
                // 7-bit setter hoists it (score 6).
                inpSetMidiCtrl14(0x40, idx, synthVoiceSetupMidiSet[idx].value, pedal << 7);
            } else {
                inpSetMidiCtrl14(0x40, idx, synthVoiceMidiSet[idx].value, pedal << 7);
            }
            result = 0;
            vid = synthVoiceChild[idx].value;
        }
        hwEnableIrq();
    }
    return result;
}

s32 synthFXPanning(s32 vid, u8 value) {
    s32 ret = -1;
    s32 slot = vidGetInternalIdInline(vid);
    u32 idx;

    while (slot != -1) {
        idx = slot & 0xFF;
        if (synthVoiceId[idx].value != slot) {
            break;
        }
        if (synthVoiceCFlags[idx].value & 2) {
            setMidiCtrlInline(10, idx, synthVoiceSetupMidiSet[idx].value, value);
        } else {
            setMidiCtrlInline(10, idx, synthVoiceMidiSet[idx].value, value);
        }
        ret = 0;
        slot = synthVoiceChild[idx].value;
    }
    return ret;
}

s32 sndFXPanning(s32 vid, u8 value) {
    s32 ret;

    ret = -1;
    if (gMusyXActiveFlag != 0) {
        hwDisableIrq();
        ret = synthFXPanning(vid, value);
        hwEnableIrq();
    }
    return ret;
}

s32 synthFXSurroundPanning(s32 vid, u8 value) {
    s32 ret = -1;
    s32 slot = vidGetInternalIdInline(vid);
    u32 idx;

    while (slot != -1) {
        idx = slot & 0xFF;
        if (synthVoiceId[idx].value != slot) {
            break;
        }
        if (synthVoiceCFlags[idx].value & 2) {
            setMidiCtrlInline(0x83, idx, synthVoiceSetupMidiSet[idx].value, value);
        } else {
            setMidiCtrlInline(0x83, idx, synthVoiceMidiSet[idx].value, value);
        }
        ret = 0;
        slot = synthVoiceChild[idx].value;
    }
    return ret;
}

s32 sndFXSurroundPanning(s32 vid, u8 value) {
    s32 ret;

    ret = -1;
    if (gMusyXActiveFlag != 0) {
        hwDisableIrq();
        ret = synthFXSurroundPanning(vid, value);
        hwEnableIrq();
    }
    return ret;
}

s32 synthFXDoppler(u32 vid, u16 value) {
    u32 idx;
    s32 ret = -1;
    s32 slot = vidGetInternalIdInline(vid);

    while (slot != -1) {
        idx = slot & 0xFF;
        if (synthVoiceId[idx].value != slot) {
            break;
        }
        if (synthVoiceCFlags[idx].value & 2) {
            setMidiCtrlInline(0x84, idx, synthVoiceSetupMidiSet[idx].value, value >> 7);
            setMidiCtrlInline(0x85, idx, synthVoiceSetupMidiSet[idx].value, value & 0x7F);
        } else {
            setMidiCtrlInline(0x84, idx, synthVoiceMidiSet[idx].value, value >> 7);
            setMidiCtrlInline(0x85, idx, synthVoiceMidiSet[idx].value, value & 0x7F);
        }
        ret = 0;
        slot = synthVoiceChild[idx].value;
    }
    return ret;
}


s32 sndFXDoppler(u32 vid, u16 value) {
    s32 result = -1;

    if (gMusyXActiveFlag != 0) {
        hwDisableIrq();
        result = synthFXDoppler(vid, value);
        hwEnableIrq();
    }
    return result;
}

s32 synthFXPitchBend(u32 vid, u16 value) {
    u32 idx;
    s32 ret = -1;
    s32 slot = vidGetInternalIdInline(vid);

    while (slot != -1) {
        idx = slot & 0xFF;
        if (synthVoiceId[idx].value != slot) {
            break;
        }
        if (synthVoiceCFlags[idx].value & 2) {
            setMidiCtrlInline(0x80, idx, synthVoiceSetupMidiSet[idx].value, value >> 7);
            setMidiCtrlInline(0x81, idx, synthVoiceSetupMidiSet[idx].value, value & 0x7F);
        } else {
            setMidiCtrlInline(0x80, idx, synthVoiceMidiSet[idx].value, value >> 7);
            setMidiCtrlInline(0x81, idx, synthVoiceMidiSet[idx].value, value & 0x7F);
        }
        ret = 0;
        slot = synthVoiceChild[idx].value;
    }
    return ret;
}

s32 sndFXPitchBend(s32 vid, u16 value) {
    s32 ret;

    ret = -1;
    if (gMusyXActiveFlag != 0) {
        hwDisableIrq();
        ret = synthFXPitchBend(vid, value);
        hwEnableIrq();
    }
    return ret;
}

s32 sndFXModulation(s32 vid, u8 value) {
    s32 result = -1;
    u32 idx;

    if (gMusyXActiveFlag != 0) {
        hwDisableIrq();
        vid = vidGetInternalIdInline(vid);
        while (vid != -1) {
            idx = vid & 0xFF;
            if (synthVoiceId[idx].value != vid) {
                break;
            }
            if (synthVoiceCFlags[idx].value & 2) {
                setMidiCtrlInline(1, idx, synthVoiceSetupMidiSet[idx].value, value);
                setMidiCtrlInline(0x21, idx, synthVoiceSetupMidiSet[idx].value, 0);
            } else {
                setMidiCtrlInline(1, idx, synthVoiceMidiSet[idx].value, value);
                setMidiCtrlInline(0x21, idx, synthVoiceMidiSet[idx].value, 0);
            }
            result = 0;
            vid = synthVoiceChild[idx].value;
        }
        hwEnableIrq();
    }
    return result;
}

s32 synthFXVolume(u32 vid, u8 value) {
    s32 ret = -1;
    s32 slot = vidGetInternalIdInline(vid);
    u32 idx;

    while (slot != -1) {
        idx = slot & 0xFF;
        if (synthVoiceId[idx].value != slot) {
            break;
        }
        if (synthVoiceCFlags[idx].value & 2) {
            setMidiCtrlInline(7, idx, synthVoiceSetupMidiSet[idx].value, value);
        } else {
            setMidiCtrlInline(7, idx, synthVoiceMidiSet[idx].value, value);
        }
        ret = 0;
        slot = synthVoiceChild[idx].value;
    }
    return ret;
}


s32 sndFXVolume(u32 vid, u8 value) {
    s32 result = -1;

    if (gMusyXActiveFlag != 0) {
        hwDisableIrq();
        result = synthFXVolume(vid, value);
        hwEnableIrq();
    }
    return result;
}

s32 sndFXReverb(s32 vid, u8 value) {
    s32 result = -1;
    u32 idx;

    if (gMusyXActiveFlag != 0) {
        hwDisableIrq();
        vid = vidGetInternalIdInline(vid);
        while (vid != -1) {
            idx = vid & 0xFF;
            if (synthVoiceId[idx].value != vid) {
                break;
            }
            if (synthVoiceCFlags[idx].value & 2) {
                // The 14-bit setter, as in sndFXPedal.
                inpSetMidiCtrl14(0x5B, idx, synthVoiceSetupMidiSet[idx].value, value << 7);
            } else {
                inpSetMidiCtrl14(0x5B, idx, synthVoiceMidiSet[idx].value, value << 7);
            }
            result = 0;
            vid = synthVoiceChild[idx].value;
        }
        hwEnableIrq();
    }
    return result;
}

s32 synthSendKeyOff(u32 vid) {
    s32 ret = -1;
    s32 slot;

    if (gMusyXActiveFlag != 0) {
        slot = vidGetInternalIdInline(vid);
        if (slot != -1) {
            do {
                if (synthVoiceId[slot & 0xFF].value == slot) {
                    synthVoiceCFlags[slot & 0xFF].value |= 8;
                    ret = 0;
                }
                slot = synthVoiceChild[slot & 0xFF].value;
            } while (slot != -1);
        }
    }
    return ret;
}

s32 sndFXKeyOff(u32 vid) {
    s32 ret;

    ret = -1;
    if (gMusyXActiveFlag != 0) {
        hwDisableIrq();
        ret = synthSendKeyOff(vid);
        hwEnableIrq();
    }
    return ret;
}

void sndConvertMs(u32 *time) {
    *time <<= 8;
}

void sndConvertTicks(u32 *time, struct UnkTickVoice *svoice) {
    *time = *time * 32000 / synthGetTicksPerSecond(svoice) << 3;
}

struct UnkSoundMacroVoice;

struct UnkWaitVoice {
    u8 pad00[0x24];
    u32 cFlags;
    u8 pad28[0x18];
    u32 wait;
    u8 pad44[0xB];
    u8 midiSet;
    u8 pad50[0x17];
    u8 idSlot;
};

static inline void scaleWaitTimeToTicks(struct UnkWaitVoice *svoice, u32 *time) {
    *time = (*time * 32000 / synthGetTicksPerSecond((struct UnkTickVoice *)svoice)) << 3;
}

s32 mcmdWait(struct UnkSoundMacroVoice *svoice, u8 *cstep) {
    struct UnkWaitVoice *voice = (struct UnkWaitVoice *)svoice;
    u32 seed;

    if ((*(u32 *)cstep >> 8) & 1) {
        if (!(voice->cFlags & 0x30)) {
            return 0;
        }
        voice->cFlags |= 4;
    } else {
        voice->cFlags &= ~4;
    }
    if (cstep[0] & 1) {
        if (!(voice->cFlags & 0x20) && !(hwIsActive(voice->idSlot) & 0xFF)) {
            return 0;
        }
        voice->cFlags |= 0x80000;
    } else {
        voice->cFlags &= ~0x80000;
    }
    if (*(u16 *)cstep & 1) {
        seed = last_rnd * 0xA8351D63;
        voice->wait = (u16)(seed >> 6) % *(u16 *)(cstep + 4);
        last_rnd = seed;
    } else {
        voice->wait = *(u16 *)(cstep + 4);
    }
    if (voice->wait != 0xFFFF) {
        if ((*(u32 *)(cstep + 4) >> 8) & 1) {
            voice->wait <<= 8;
        } else {
            scaleWaitTimeToTicks(voice, &voice->wait);
        }
    }
    return voice->wait != 0;
}


/* The wait op without the byte mask of its return value; macHandleActive uses the wait result as is. */
static inline s32 waitTicksInline(struct UnkSoundMacroVoice *svoice, u8 *cstep) {
    cstep[5] = 1;
    return mcmdWait(svoice, cstep);
}

s32 soundMacroOpWaitTicks(struct UnkSoundMacroVoice *svoice, u8 *cstep) {
    return waitTicksInline(svoice, cstep) & 0xFF;
}

struct UnkSynthVoice {
    s32 addr;
    s32 curAddr;
    s32 retAddr;
    s32 retCurAddr;
    u8 pad10[0xC];
    u8 *trapEventAddr;
    u8 *trapEventCurAddr;
    u32 cFlags;
    s32 age;
    u16 ageSpeed;
    u8 prio;
    u8 pad2F[1];
    u16 volumeHi;
    u8 pad32[0x1C];
    u8 midi;
    u8 pad4F[5];
    u16 curNote;
    u8 pad56[0xE];
    s32 id;
    u8 pad68[8];
    s32 curPitch;
};


inline s32 mcmdEndOfMacro(struct UnkSynthVoice *svoice) {
    svoice->addr = 0;
    svoice->prio = 0;
    vidRemoveVoiceReferences(svoice);
    svoice->id = -1;
    return 1;
}

inline s32 mcmdReturn(struct UnkSynthVoice *svoice, u8 *cstep) {
    if (cstep[2] == 0 || svoice->retAddr == 0) {
        svoice->addr = 0;
        svoice->prio = 0;
        vidRemoveVoiceReferences(svoice);
        svoice->id = -1;
        return 1;
    }
    svoice->addr = svoice->retAddr;
    svoice->curAddr = svoice->retCurAddr;
    return 0;
}

// One 8-byte sound macro step, read as two words: para[0] holds the target macro id in its top halfword and
// the comparison level in byte 2; the low halfword of para[1] is the step index inside the target macro.
typedef struct MacroStep {
    u32 para[2];
} MacroStep;

// Jump to step (u16)para[1] of macro para[0] >> 16, if that macro is loaded.
static inline void macroGotoStep(struct UnkSynthVoice *voice, MacroStep *step) {
    MacroStep *macro;

    if ((macro = (MacroStep *)dataGetMacro((u16)(step->para[0] >> 16))) != NULL) {
        voice->addr = (s32)macro;
        voice->curAddr = (s32)(macro + (u16)step->para[1]);
    }
}

inline s32 mcmdIfKey(struct UnkSynthVoice *voice, MacroStep *step) {
    if (voice->curNote >= (u8)(step->para[0] >> 8)) {
        macroGotoStep(voice, step);
    }
    return 0;
}

inline s32 mcmdIfVelocity(struct UnkSynthVoice *voice, MacroStep *step) {
    if (voice->volumeHi >= (u8)(step->para[0] >> 8)) {
        macroGotoStep(voice, step);
    }
    return 0;
}

inline s32 mcmdIfModulation(struct UnkSynthVoice *svoice, u8 *cstep) {
    MacroStep *step = (MacroStep *)cstep;

    if (svoice->midi != 0xFF) {
        u8 level = (u32)inpGetInputValue((u8 *)svoice, (u8 *)svoice + 0x11A) >> 7;

        if (level >= (u8)(step->para[0] >> 8)) {
            macroGotoStep(svoice, step);
        }
    }
    return 0;
}

inline s32 mcmdIfRandom(struct UnkSynthVoice *voice, MacroStep *step) {
    if (voice->midi != 0xFF) {
        if ((sndRand() & 0xFF) >= (u8)(step->para[0] >> 8)) {
            macroGotoStep(voice, step);
        }
    }
    return 0;
}

inline s32 mcmdGosub(struct UnkSynthVoice *svoice, u16 *cstep) {
    u8 *table = dataGetMacro(cstep[0]);

    if (table != NULL) {
        svoice->retAddr = svoice->addr;
        svoice->retCurAddr = svoice->curAddr;
        svoice->addr = (s32)table;
        svoice->curAddr = (s32)(table + cstep[3] * 8);
        return 0;
    }
    svoice->addr = 0;
    svoice->prio = 0;
    vidRemoveVoiceReferences(svoice);
    svoice->id = -1;
    return 1;
}

inline s32 mcmdTrapEvent(struct UnkSynthVoice *svoice, u16 *cstep) {
    u8 *table = dataGetMacro(cstep[0]);

    if (table != NULL) {
        svoice->trapEventAddr = table;
        svoice->trapEventCurAddr = table + cstep[3] * 8;
    }
    return 0;
}

inline s32 mcmdUntrapEvent(struct UnkSynthVoice *svoice) {
    svoice->trapEventCurAddr = NULL;
    svoice->trapEventAddr = NULL;
    return 0;
}

struct UnkLoopVoice {
    s32 addr;
    s32 curAddr;
    u8 pad08[0x1C];
    u32 cFlags;
    u8 pad28[0x44];
    u16 loop;
};

inline s32 mcmdLoop(struct UnkLoopVoice *svoice, u8 *cstep) {
    u32 seed;
    u16 count;

    if (svoice->loop == 0) {
        if (*(u16 *)cstep & 1) {
            seed = last_rnd * 0xA8351D63;
            count = (u16)(seed >> 6) % *(u16 *)(cstep + 4);
            last_rnd = seed;
            svoice->loop = count;
        } else {
            svoice->loop = *(u16 *)(cstep + 4);
        }
        if (svoice->loop == 0xFFFF) {
            goto loop;
        }
        svoice->loop++;
    }
    if (--svoice->loop == 0) {
        goto end;
    }
loop:
    if ((*(u32 *)cstep >> 8) & 1) {
        if (!(svoice->cFlags & 0x4000000)) {
            if (svoice->cFlags & 8) {
                svoice->loop = 0;
                return 0;
            }
        }
    }
    svoice->curAddr = svoice->addr + *(u16 *)(cstep + 6) * 8;
end:
    return 0;
}

struct UnkKeyOnVoice {
    u8 pad00[0x10];
    s32 child;
    u8 pad14[0x1B];
    u8 track;
    u8 pad30;
    u8 volumeInt;
    u8 pad32[7];
    u8 panningInt;
    u8 pad3A[0x14];
    u8 midi;
    u8 midiSet;
    u8 fxFlag;
    u8 pad51;
    u16 orgNote;
    u8 pad54[0x10];
    s32 id;
    u8 pad68[0x4E];
    u16 allocId;
    u8 padB8[2];
    u8 vGroup;
};


s32 mcmdPlayMacro(struct UnkKeyOnVoice *svoice, u8 *cstep) {
    u32 word = *(u32 *)cstep;
    s32 note = svoice->orgNote + (s8)(word >> 8);
    u32 key = ((word >> 16) << 16) | (cstep[5] << 8) | cstep[6];
    s32 value;
    s32 slot;
    s32 pad[2] UNUSED;

    if (note >= 0) {
        if (note < 0x80) {
            value = note;
        } else {
            value = 0x7F;
        }
    } else {
        value = 0;
    }
    note = value;
    if (svoice->fxFlag != 0) {
        note |= 0x80;
    }
    slot = macStart(key, svoice->allocId, note, svoice->volumeInt, svoice->panningInt, svoice->midi, svoice->midiSet, *(u16 *)(cstep + 6), svoice->track, 0, svoice->vGroup);
    svoice->child = slot;
    synthVoice[slot & 0xFF].parent = svoice->id;
    return 0;
}

extern u8 synthInfoVoiceNum;

static inline void SendSingleKeyOff(s32 slot) {
    if (gMusyXActiveFlag != 0) {
        if (slot != -1) {
            if (synthVoiceId[slot & 0xFF].value == slot) {
                synthVoiceCFlags[slot & 0xFF].value |= 8;
            }
        }
    }
}

inline s32 mcmdSendKeyOff(struct UnkKeyOnVoice *svoice, MacroStep *cstep) {
    u32 key;
    u32 i;

    key = svoice->orgNote + ((u8)(cstep->para[0] >> 8) << 8) | ((u16)(cstep->para[0] >> 16) << 16);
    for (i = 0; i < synthInfoVoiceNum; i++) {
        if ((u32)synthVoiceId[i].value == (key | i)) {
            SendSingleKeyOff(synthVoiceId[i].value);
        }
    }
    return 0;
}

inline s32 mcmdAddAgeCounter(struct UnkSynthVoice *svoice, s16 *cstep) {
    s32 bend = ((u32)svoice->age >> 16) + cstep[0];

    if (bend < 0) {
        svoice->age = 0;
    } else if (bend > 0xFFFF) {
        svoice->age = 0xFFFF0000;
    } else {
        svoice->age = bend << 16;
    }
    return 0;
}

inline s32 mcmdSetAgeCounter(struct UnkSynthVoice *svoice, u16 *cstep) {
    svoice->age = cstep[0] << 16;
    return 0;
}

inline s32 mcmdSetAgeCounterSpeed(struct UnkSynthVoice *svoice, u32 *cstep) {
    if (cstep[1] != 0) {
        svoice->ageSpeed = ((u32)svoice->age >> 8) / cstep[1];
    } else {
        svoice->ageSpeed = 0;
    }
    return 0;
}

inline s32 mcmdAddPriority(struct UnkSynthVoice *svoice, u16 *cstep) {
    u16 add = cstep[0];
    s16 key = svoice->prio + add;

    if (key < 0) {
        svoice->prio = 0;
    } else if (key > 0xFF) {
        svoice->prio = 0xFF;
    } else {
        svoice->prio = key;
    }
    return 0;
}

inline s32 mcmdSetPriority(struct UnkSynthVoice *svoice, u32 *cstep) {
    svoice->prio = cstep[0] >> 8;
    return 0;
}

extern u8 synthGlobalVariable[16];

inline s32 mcmdSendFlag(void *svoice UNUSED, u8 *cstep) {
    MacroStep *step = (MacroStep *)cstep;

    synthGlobalVariable[(u8)(step->para[0] >> 8)] = step->para[0] >> 16;
    return 0;
}

struct UnkSoundMacroVoice {
    u8 pad00[0x24];
    u32 cFlags;
    u8 pad28[0x3F];
    u8 idSlot;
    u8 pad68[6];
    u8 pbLowerKeyRange;
    u8 pbUpperKeyRange;
};

inline s32 mcmdSetPitchWheelRange(struct UnkSoundMacroVoice *svoice, u32 *cstep) {
    svoice->pbLowerKeyRange = cstep[0] >> 16;
    svoice->pbUpperKeyRange = cstep[0] >> 8;
    return 0;
}

s32 soundMacroOpPortamentoStartWait(struct UnkSynthVoice *svoice, u8 *cstep) {
    svoice->curPitch <<= 16;
    *(s32 *)cstep = 4;
    return mcmdWait((struct UnkSoundMacroVoice *)svoice, cstep) & 0xFF;
}

struct UnkSweepVoice {
    u8 pad00[0x52];
    u16 orgNote;
    u16 curNote;
    u8 pad56[0xA];
    s32 sInfo;
    u8 pad64[0xC];
    s32 curPitch;
    u8 pad74[0x48];
    s8 curDetune;
    u8 lastNote;
};

u16 scaleFixedPointByRatioA(u16);
u16 scaleFixedPointByRatioB(u16);

inline s32 computeChannelPitchSweepStep(struct UnkSweepVoice *svoice) {
    if (svoice->curDetune != 0) {
        if (svoice->curDetune > 0) {
            return (scaleFixedPointByRatioA(svoice->curPitch) - svoice->curPitch) * svoice->curDetune / 100;
        } else {
            return (svoice->curPitch - scaleFixedPointByRatioB(svoice->curPitch)) * svoice->curDetune / 100;
        }
    }
    return 0;
}

s32 musyxComputeNotePlaybackRate(u8, s32);

s32 mcmdSetKey(struct UnkSweepVoice *svoice, u8 *cstep) {
    u8 note = cstep[2];

    svoice->curNote = note;
    svoice->curPitch = (u16)musyxComputeNotePlaybackRate(note, svoice->sInfo);
    svoice->curDetune = *(u16 *)cstep;
    svoice->curPitch = (svoice->curPitch + computeChannelPitchSweepStep(svoice)) << 16;
    *(s32 *)cstep = 4;
    return mcmdWait((struct UnkSoundMacroVoice *)svoice, cstep) & 0xFF;
}

s32 mcmdAddKey(struct UnkSweepVoice *svoice, u8 *cstep) {
    u32 word = *(u32 *)cstep;
    u16 base;

    if ((word >> 24) == 0) {
        base = svoice->curNote;
    } else {
        base = svoice->orgNote;
    }
    base += (u8)(word >> 8);
    svoice->curNote = base;
    svoice->curPitch = (u16)musyxComputeNotePlaybackRate(((u8 *)&svoice->curNote)[1], svoice->sInfo);
    svoice->curDetune = *(u16 *)cstep;
    svoice->curPitch = (svoice->curPitch + computeChannelPitchSweepStep(svoice)) << 16;
    *(s32 *)cstep = 4;
    return mcmdWait((struct UnkSoundMacroVoice *)svoice, cstep) & 0xFF;
}

s32 mcmdLastKey(struct UnkSweepVoice *svoice, u8 *cstep) {
    s32 note = svoice->lastNote + cstep[2];

    svoice->curNote = note;
    svoice->curPitch = (u16)musyxComputeNotePlaybackRate(note, svoice->sInfo);
    svoice->curDetune = *(u16 *)cstep;
    svoice->curPitch = (svoice->curPitch + computeChannelPitchSweepStep(svoice)) << 16;
    *(s32 *)cstep = 4;
    return mcmdWait((struct UnkSoundMacroVoice *)svoice, cstep) & 0xFF;
}

/* The static sample record the keymap lookup fills and musyxInitVoiceFromSample reads (MusyX SAMPLE_INFO, the
   static `newsmp` of mcmdStartSample); the same layout as the stack record in streamed_voices_3d_audio.c. */
struct UnkSampleInfo {
    u32 info;
    u32 addr;
    u32 offset;
    u32 length;
    u32 loop;
    u32 loopLength;
    u8 compType;
};

extern struct UnkSampleInfo mcmdStartSampleNewSmp;

struct UnkSampleVoice {
    u8 pad00[0x24];
    u32 cFlags;
    u8 pad28[8];
    u16 volumeHi;
    u8 pad32[0x2A];
    s32 sampleAddr;
    s32 sInfo;
    u8 pad64[3];
    u8 idSlot;
    u8 pad68[0x34];
    s32 portStartPitch;
    u8 padA0[0x1D];
    u8 lastNote;
};

static inline s32 lookupSampleRecordInline(u16 sampleId) {
    struct UnkWidePairEntry *entry;
    struct UnkWidePairSource *src;

    dataGetSampleKeyId = sampleId;
    entry = sndBSearch(dataGetSampleKey, (u8 *)dataSmpSDirs, dataSmpSDirNum, 12, (s32 (*)(void *, void *))smpcmp);
    dataGetSampleResult = entry;
    if (entry == NULL) {
        goto fail;
    } else {
        src = entry->data;
        mcmdStartSampleNewSmp.info = src->info;
        mcmdStartSampleNewSmp.addr = entry->base;
        mcmdStartSampleNewSmp.offset = 0;
        mcmdStartSampleNewSmp.loop = src->loopOffset;
        mcmdStartSampleNewSmp.length = src->length & 0xFFFFFF;
        dataGetSampleHeader = src;
        mcmdStartSampleNewSmp.loopLength = src->loopLength;
        mcmdStartSampleNewSmp.compType = ((u8 *)src)[4];
    }
    return 0;
fail:
    return -1;
}

/* The voice's playback rate for its note and sample (MusyX DoSetPitch), inlined into the sample op below. As a
   separate inline it also ends the block: the sample info read after it gets its own address (lui) instead of
   sharing one register with the read for the call. */
static inline void setVoicePlaybackRateInline(struct UnkSampleVoice *v, u32 info) {
    v->portStartPitch = musyxComputeNotePlaybackRate(v->lastNote, info) << 16;
}

s32 mcmdStartSample(struct UnkSampleVoice *svoice, u8 *cstep) {
    s32 flag;
    u8 slot;

    if (lookupSampleRecordInline(*(u32 *)cstep >> 8) == 0) {
        if (cstep[0] == 0) {
            mcmdStartSampleNewSmp.offset = *(u32 *)(cstep + 4);
        } else {
            mcmdStartSampleNewSmp.offset = ((0x7F - svoice->volumeHi) * *(u32 *)(cstep + 4)) / 127;
        }
        if (mcmdStartSampleNewSmp.offset >= mcmdStartSampleNewSmp.length) {
            mcmdStartSampleNewSmp.offset = mcmdStartSampleNewSmp.length - 1;
        }
        slot = svoice->idSlot;
        // TODO(revisit): two calls (merged by cross-jumping) give the target's branchy third argument. The MusyX
        // form, one call with `(flags & 0x200) == 0`, and a flag set in an if/else both give sltiu/xori code and
        // keep the record address in s0 (score 20).
        if (!(svoice->cFlags & 0x200)) {
            musyxInitVoiceFromSample(slot, &mcmdStartSampleNewSmp, 1);
        } else {
            musyxInitVoiceFromSample(slot, &mcmdStartSampleNewSmp, 0);
        }
        setVoicePlaybackRateInline(svoice, mcmdStartSampleNewSmp.info);
        svoice->sInfo = mcmdStartSampleNewSmp.info;
        svoice->sampleAddr = mcmdStartSampleNewSmp.addr;
        svoice->cFlags |= 0x20;
        flag = svoice->cFlags & 0x100;
        if (!flag) {
            ((struct UnkSweepVoice *)svoice)->curPitch = (u16)musyxComputeNotePlaybackRate(((u8 *)&((struct UnkSweepVoice *)svoice)->curNote)[1], ((struct UnkSweepVoice *)svoice)->sInfo);
            ((struct UnkSweepVoice *)svoice)->curPitch = (((struct UnkSweepVoice *)svoice)->curPitch + computeChannelPitchSweepStep((struct UnkSweepVoice *)svoice)) << 16;
            *(s32 *)cstep = 4;
            return mcmdWait((struct UnkSoundMacroVoice *)svoice, cstep) & 0xFF;
        }
    }
    return 0;
}

void musyxStartVoiceRelease(u8, s32);

inline s32 mcmdKeyOff(struct UnkSoundMacroVoice *svoice) {
    musyxStartVoiceRelease(svoice->idSlot, 1);
    return 0;
}

inline s32 setChannelFlag24Bit80(struct UnkSynthVoice *svoice) {
    svoice->cFlags |= 0x80;
    return 0;
}

struct UnkMacroVoice {
    u8 pad00[0x24];
    u32 cFlags;
    u8 pad28[8];
    u32 volume;
    u8 pad34[0x1B];
    u8 midiSet;
    u8 pad50[0x24];
    u32 vibCurTime;
    u32 vibPeriod;
    u8 pad7C[4];
    u8 vibKeyRange;
    u8 vibCentRange;
    u8 pad82[0xA];
    s32 envDelta;
    u32 envTarget;
    u8 pad94[0x1C];
    u32 envTime;
};

static inline void scaleMacroTimeToTicks(struct UnkMacroVoice *svoice, u32 *time) {
    *time = (*time * 32000 / synthGetTicksPerSecond((struct UnkTickVoice *)svoice)) << 3;
}

s32 mcmdVibrato(struct UnkMacroVoice *svoice, u8 *cstep) {
    u32 time;
    u32 flag;
    u32 word;
    s8 depth;

    if (cstep[0] & 3) {
        svoice->cFlags |= 0x4000;
    } else {
        svoice->cFlags &= ~0x4000;
    }
    flag = *(u32 *)(cstep + 4);
    time = *(u16 *)(cstep + 4);
    if ((flag >> 8) & 1) {
        time <<= 8;
    } else {
        scaleMacroTimeToTicks(svoice, &time);
    }
    if (time != 0) {
        svoice->vibPeriod = time;
        svoice->cFlags |= 0x2000;
        word = *(u32 *)cstep;
        svoice->vibCentRange = word >> 16;
        depth = word >> 8;
        if (depth < 0) {
            svoice->vibKeyRange = -depth;
            svoice->vibCurTime = svoice->vibPeriod >> 1;
        } else {
            svoice->vibKeyRange = depth;
            svoice->vibCurTime = 0;
        }
    } else {
        svoice->cFlags &= ~0x2000;
    }
    return 0;
}

struct UnkProgTableEntry {
    s32 time;
    s32 period;
    s32 value;
};

struct UnkProgTableVoice {
    u8 pad00[0x164];
    s32 lfoTime;
    s32 lfoPeriod;
};

static inline void setProgTableEntry(struct UnkProgTableVoice *e, s32 *val) {
    if (e->lfoPeriod != 0) {
        e->lfoTime = 0;
    }
    e->lfoPeriod = *val;
}

inline s32 mcmdSetupLFO(u8 *svoice, u32 *cstep) {
    u32 word = *cstep;
    s32 val = (word >> 16) << 8;
    struct UnkProgTableVoice *e = (struct UnkProgTableVoice *)(svoice + (u8)(word >> 8) * 12);

    setProgTableEntry(e, &val);
    return 0;
}

s32 divideByMixerBaseFrequency(u16);

inline s32 mcmdSetPitch(struct UnkSynthVoice *svoice, u32 *cstep) {
    svoice->cFlags |= 0x100;
    svoice->curPitch = divideByMixerBaseFrequency(((MacroStep *)cstep)->para[0] >> 8) << 16;
    return 0;
}

struct UnkAdsrVoice {
    u8 pad00[0x24];
    u32 cFlags;
    u8 pad28[0x3F];
    u8 idSlot;
};

void musyxStoreVoiceAdsrParams(u8, u16 *);

s32 mcmdSetADSR(struct UnkAdsrVoice *svoice, u32 *cstep) {
    u16 *src = (u16 *)dataGetCurve(*cstep >> 8);
    u16 adsr[4];

    if (src != NULL) {
        adsr[0] = (src[0] >> 8) | (src[0] << 8);
        adsr[1] = (src[1] >> 8) | (src[1] << 8);
        adsr[2] = (src[2] >> 8) | (src[2] << 8);
        adsr[3] = (src[3] >> 8) | (src[3] << 8);
        musyxStoreVoiceAdsrParams(svoice->idSlot, adsr);
        svoice->cFlags |= 0x200;
    }
    return 0;
}

struct UnkVibratoVoice {
    u8 pad00[0x44];
    s32 sweepOff[2];
    u8 sweepNum[2];
    u8 pad4E[0x36];
    s32 sweepAdd[2];
    u8 pad8C[0x20];
    u8 sweepCnt[2];
};

/* mcmdPitchSweep without the u8 return; macHandleActive uses the wait result as is. */
static inline s32 startVibratoInline(struct UnkVibratoVoice *svoice, u8 *cstep, s32 num) {
    MacroStep *step = (MacroStep *)cstep;
    u8 rate;

    svoice->sweepOff[num] = 0;
    rate = step->para[0] >> 8;
    svoice->sweepCnt[num] = svoice->sweepNum[num] = rate;
    svoice->sweepAdd[num] = divideByMixerBaseFrequency((u16)(step->para[0] >> 16)) << 16;
    step->para[0] = 0;
    return mcmdWait((struct UnkSoundMacroVoice *)svoice, (u8 *)step);
}

u8 mcmdPitchSweep(struct UnkVibratoVoice *svoice, u8 *cstep, s32 num) {
    return startVibratoInline(svoice, cstep, num);
}

struct UnkRampVoice {
    u8 pad00[0x24];
    u32 cFlags;
    u8 pad28[0x10];
    s32 panning;
    s32 panDelta;
    u8 pad40[0x64];
    s32 panTime;
    s32 panTarget;
};

inline s32 mcmdSetPanning(struct UnkRampVoice *svoice, u8 *cstep) {
    MacroStep *step = (MacroStep *)cstep;
    u16 duration;
    s32 start;
    s32 delta;

    svoice->cFlags |= 0x8000;
    duration = step->para[0] >> 16;
    svoice->panTime = duration << 8;
    start = (u8)(step->para[0] >> 8) << 16;
    delta = (s8)step->para[1] << 16;
    svoice->panning = start;
    svoice->panTarget = delta + start;
    if (svoice->panTime != 0) {
        svoice->panDelta = (u32)delta / duration;
    } else {
        svoice->panDelta = delta;
    }
    return 0;
}

struct UnkPitchVoice {
    u8 pad00[0x38];
    s32 panning;
    u8 pad3C[0x18];
    u16 curNote;
};

inline s32 mcmdSetPianoPanning(struct UnkPitchVoice *svoice, u8 *cstep) {
    MacroStep *step = (MacroStep *)cstep;
    u32 word;
    s32 pitch;

    word = step->para[0];
    pitch = (svoice->curNote - (u8)(step->para[0] >> 16)) << 16;
    pitch = pitch * (s8)(word >> 8) / 128;
    pitch += (word >> 24) << 16;
    if (pitch < 0) {
        pitch = 0;
    } else if (pitch > 0x7F0000) {
        pitch = 0x7F0000;
    }
    svoice->panning = pitch;
    return 0;
}

inline u32 TranslateVolume(u32 volume, u8 curveId) {
    u32 table;
    u32 idx;
    u32 frac;
    u32 next;
    u32 cur;

    if (curveId != 0) {
        table = dataGetCurve(curveId);
        if (table != 0) {
            idx = volume >> 16;
            frac = volume & 0xFFFF;
            if (idx < 0x7F) {
                next = *(u8 *)(idx + table + 1);
                cur = *(u8 *)(idx + table);
                volume = (cur << 16) + (next - cur) * frac;
            } else {
                volume = *(u8 *)(table + idx) << 16;
            }
        }
    }
    return volume;
}

struct UnkVolumeVoice {
    u8 pad00[0x30];
    u32 volume;
    u32 orgVolume;
};

s32 mcmdScaleVolume(struct UnkVolumeVoice *svoice, u8 *cstep) {
    if (cstep[6] == 0) {
        svoice->volume = (svoice->volume * cstep[2]) >> 7;
    } else {
        svoice->volume = (svoice->orgVolume * cstep[2]) >> 7;
    }
    svoice->volume += cstep[1] << 16;
    if (svoice->volume > 0x7F0000) {
        svoice->volume = 0x7F0000;
    }
    svoice->volume = TranslateVolume(svoice->volume, cstep[0]);
    return 0;
}

s32 mcmdEnvelope(struct UnkMacroVoice *svoice, u8 *cstep) {
    s32 steps;
    s32 pad[4] UNUSED;
    u32 target;
    u32 word;

    svoice->envTime = *(u16 *)(cstep + 4);
    if ((*(u32 *)(cstep + 4) >> 8) & 1) {
        svoice->envTime <<= 8;
    } else {
        scaleMacroTimeToTicks(svoice, &svoice->envTime);
    }
    steps = svoice->envTime >> 8;
    if (steps == 0) {
        steps = 1;
    }
    target = ((svoice->volume * cstep[2]) >> 7) + (cstep[1] << 16);
    word = *(u32 *)cstep;
    if (target > 0x7F0000) {
        target = 0x7F0000;
    }
    target = TranslateVolume(target, word >> 24);
    svoice->envDelta = (s32)(target - svoice->volume) / steps;
    svoice->envTarget = target;
    svoice->cFlags |= 0x10000;
    return 0;
}

s32 mcmdRandomKey(struct UnkSweepVoice *svoice, u8 *cstep) {
    u32 *step = (u32 *)cstep;
    u8 k1;
    u8 k2;
    u8 t;
    s16 i1;
    s16 i2;
    u8 detune;

    if (!(u8)(step[1] >> 8)) {
        k1 = step[0] >> 8;
        k2 = step[0] >> 24;
        if (k1 > k2) {
            t = k1;
            k1 = k2;
            k2 = t;
        }
    } else {
        i1 = svoice->curNote - (u8)(step[0] >> 8);
        i2 = svoice->curNote + (u8)(step[0] >> 24);
        k1 = i1 < 0 ? 0 : i1 > 127 ? 127 : i1;
        k2 = i2 < 0 ? 0 : i2 > 127 ? 127 : i2;
    }
    if ((u8)step[1]) {
        detune = (sndRand() % 201) - 100;
    } else {
        detune = (u8)(step[0] >> 16);
    }
    step[0] = ((u8)detune << 16) | 0x19 | ((k1 + (sndRand() % ((k2 - k1) + 1))) * 0x100);
    step[1] = 0;
    mcmdSetKey((void *)svoice, (void *)step);
    return 0;
}

inline s32 soundMacroSetFlagBitVibrato(struct UnkSoundMacroVoice *svoice) {
    svoice->cFlags |= 0x20000;
    return 0;
}

inline s32 soundMacroSetFlagBitTremolo(struct UnkSoundMacroVoice *svoice) {
    svoice->cFlags |= 0x40000;
    return 0;
}

struct UnkEffectEvent {
    u8 type;
    u8 value;
    s16 amount;
};

struct UnkEffectQueue {
    struct UnkEffectEvent events[4];
    u8 count;
};

struct UnkEffectVoice {
    u8 pad00[0x24];
    u32 cFlags;
    u8 pad28[0x98];
    struct UnkEffectQueue queues[9];
};

/* MusyX inpAddCtrl: count the new source in, translate its controller number (inpTranslateExCtrl) and store
   it. The seqCmdHandler4x callers (MusyX SelectSource) inline it. */
inline void inpAddCtrl(struct UnkEffectQueue *dest, u8 *cstep) {
    u8 n;
    u32 type;

    if (dest->count < 4) {
        n = dest->count++;
        type = *(u32 *)cstep >> 8;
        switch (type & 0xFF) {
            case 0x80:
                type = 0x80;
                break;
            case 0x81:
                type = 0x82;
                break;
            case 0x82:
                type = 0xA0;
                break;
            case 0x83:
                type = 0xA1;
                break;
            case 0x84:
                type = 0x83;
                break;
            case 0x85:
                type = 0x84;
                break;
        }
        dest->events[n].type = type;
        dest->events[n].value = *(u32 *)(cstep + 4);
        dest->events[n].amount = (*(s16 *)cstep << 8) / 100;
    }
}

s32 mcmdVolumeSelect(struct UnkEffectVoice *svoice, u8 *cstep) {
    if (!(svoice->cFlags & 0x100000) | (cstep[7] == 0)) {
        svoice->cFlags |= 0x100000;
        svoice->queues[0].count = 0;
    }
    inpAddCtrl(&svoice->queues[0], cstep);
    return 0;
}

s32 mcmdPanningSelect(struct UnkEffectVoice *svoice, u8 *cstep) {
    if (!(svoice->cFlags & 0x200000) | (cstep[7] == 0)) {
        svoice->cFlags |= 0x200000;
        svoice->queues[1].count = 0;
    }
    inpAddCtrl(&svoice->queues[1], cstep);
    return 0;
}

s32 mcmdPitchWheelSelect(struct UnkEffectVoice *svoice, u8 *cstep) {
    if (!(svoice->cFlags & 0x400000) | (cstep[7] == 0)) {
        svoice->cFlags |= 0x400000;
        svoice->queues[3].count = 0;
    }
    inpAddCtrl(&svoice->queues[3], cstep);
    return 0;
}

s32 mcmdModWheelSelect(struct UnkEffectVoice *svoice, u8 *cstep) {
    if (!(svoice->cFlags & 0x800000) | (cstep[7] == 0)) {
        svoice->cFlags |= 0x800000;
        svoice->queues[5].count = 0;
    }
    inpAddCtrl(&svoice->queues[5], cstep);
    return 0;
}

s32 mcmdPedalSelect(struct UnkEffectVoice *svoice, u8 *cstep) {
    if (!(svoice->cFlags & 0x2000000) | (cstep[7] == 0)) {
        svoice->cFlags |= 0x2000000;
        svoice->queues[6].count = 0;
    }
    inpAddCtrl(&svoice->queues[6], cstep);
    return 0;
}

s32 mcmdPortamentoSelect(struct UnkEffectVoice *svoice, u8 *cstep) {
    if (!(svoice->cFlags & 0x2000000) | (cstep[7] == 0)) {
        svoice->cFlags |= 0x2000000;
        svoice->queues[7].count = 0;
    }
    inpAddCtrl(&svoice->queues[7], cstep);
    return 0;
}

s32 mcmdReverbSelect(struct UnkEffectVoice *svoice, u8 *cstep) {
    if (!(svoice->cFlags & 0x1000000) | (cstep[7] == 0)) {
        svoice->cFlags |= 0x1000000;
        svoice->queues[8].count = 0;
    }
    inpAddCtrl(&svoice->queues[8], cstep);
    return 0;
}

struct UnkPlaybackVoice {
    u8 pad00[0x4E];
    u8 midi;
    u8 midiSet;
    u8 pad50[0x10];
    s32 sInfo;
    u8 pad64[0x30];
    s32 portTime;
    s32 portDuration;
    s32 portStartPitch;
    u8 portType;
    u8 padA1[0x1C];
    u8 lastNote;
};

s32 musyxComputeNotePlaybackRate(u8, s32);

static inline void setMidiPortStateInlineB(u8 channel, u8 set, s32 state) {
    if (set != 0xFF) {
        midi_portstate[set][channel] = state;
    } else {
        fx_portstate[channel] = state;
    }
}

inline void refreshVoicePlaybackRate(struct UnkPlaybackVoice *svoice) {
    if (svoice->portType != 1) {
        svoice->portTime = svoice->portDuration;
    } else {
        svoice->portTime = 0;
    }
    svoice->portStartPitch = musyxComputeNotePlaybackRate(svoice->lastNote, svoice->sInfo) << 16;
    if (svoice->midi != 0xFF) {
        setMidiPortStateInlineB(svoice->midi, svoice->midiSet, 1);
    }
}

struct UnkPitchTargetVoice {
    u8 pad00[0x24];
    u32 cFlags;
    u8 pad28[0x26];
    u8 midi;
    u8 midiSet;
    u8 pad50[0x10];
    s32 sInfo;
    u8 pad64[0x30];
    s32 portTime;
    s32 portDuration;
    s32 portStartPitch;
    u8 portType;
    u8 padA1[0x1C];
    u8 lastNote;
};

s32 mcmdPortamento(struct UnkPitchTargetVoice *svoice, u8 *cstep) {
    u32 time;
    u32 flag;

    svoice->portType = *(u16 *)cstep;
    flag = *(u32 *)(cstep + 4);
    time = *(u16 *)(cstep + 4);
    if ((flag >> 8) & 1) {
        time <<= 8;
    } else {
        scaleMacroTimeToTicks((struct UnkMacroVoice *)svoice, &time);
    }
    svoice->portDuration = time;
    switch (cstep[2]) {
        case 0:
            svoice->cFlags = (svoice->cFlags & ~0x800) | 0x1000;
            if (svoice->midi != 0xFF) {
                setMidiPortStateInlineB(svoice->midi, svoice->midiSet, 0);
            }
            break;
        case 1:
            if (!(svoice->cFlags & 0x800)) {
                if (svoice->portType != 1) {
                    svoice->portTime = svoice->portDuration;
                } else {
                    svoice->portTime = 0;
                }
                svoice->portStartPitch = musyxComputeNotePlaybackRate(svoice->lastNote, svoice->sInfo) << 16;
                if (svoice->midi != 0xFF) {
                    setMidiPortStateInlineB(svoice->midi, svoice->midiSet, 1);
                }
            }
            svoice->cFlags = 0x1800;
            break;
    }
    return 0;
}

/* The macro step being executed (MusyX's static cstep); the ops get its address. */
extern MacroStep cstep;
extern s32 gSynthMacroStepsThisFrame;
extern s32 gSynthMacroVoicesThisFrame;

struct UnkLfoEntry {
    s32 time;
    s32 period;
    u16 value;
    u8 padA[2];
};

struct UnkChannelVoice {
    s32 addr;
    MacroStep *curAddr;
    s32 retAddr;
    s32 retCurAddr;
    u8 pad10[0xC];
    s32 trapEventAddr;
    s32 trapEventCurAddr;
    u32 cFlags;
    u8 pad28[6];
    u8 prio;
    u8 track;
    u32 volume;
    u32 orgVolume;
    s32 panning;
    u8 pad3C[4];
    s32 wait;
    s32 sweepOff0;
    s32 sweepOff1;
    u8 sweepNum0;
    u8 sweepNum1;
    u8 midi;
    u8 midiSet;
    u8 pad50[2];
    u16 orgNote;
    u8 pad54[2];
    u8 setupVol;
    u8 setupPan;
    u8 setupMidi;
    u8 setupMidiSet;
    u8 setupTrack;
    u8 pad5B[5];
    s32 sInfo;
    u8 pad64[3];
    u8 idSlot;
    u8 pad68[4];
    u16 loop;
    u8 pbLowerKeyRange;
    u8 pbUpperKeyRange;
    s32 curPitch;
    u8 pad74[0x20];
    s32 portTime;
    s32 portDuration;
    s32 portStartPitch;
    u8 portType;
    u8 padA1[0x13];
    u16 pbLast;
    u8 padB6[4];
    u8 vGroup;
    u8 setupVGroup;
    u8 padBC;
    u8 lastNote;
    u16 curOutputVolume;
    struct UnkVoiceModRecord rec[9];
    u8 pad162[2];
    struct UnkLfoEntry lfo[2];
};

/* TODO(revisit): matching trick, approved by the owner 2026-12-07. `word` is a union only so that the default case
   of macHandleActive can assign it a constructor: gcc 2.7.2 expands that to a lone (clobber (reg)) and no code. */
typedef union { u32 w; } MacroWord;
void macHandleActive(struct UnkChannelVoice *voice) {
    u32 flags;
    u32 t;
    MacroWord word;
    s32 done;

    gSynthMacroVoicesThisFrame++;
    flags = voice->cFlags;
    if (flags & 3) {
        if (flags & 1) {
            voice->cFlags = flags & ~1;
            hwBreak(voice->idSlot);
        }
        voice->wait -= gSynthDeltaTime;
        if (voice->wait > 0) {
            return;
        }
        voice->wait = 0;
        if (!(voice->cFlags & 0x40)) {
            inpInit((struct UnkModVoice *)voice);
            voice->panning = voice->setupPan << 16;
            t = voice->setupVol << 16;
            voice->midi = voice->setupMidi;
            voice->midiSet = voice->setupMidiSet;
            voice->volume = t;
            voice->orgVolume = t;
            voice->track = voice->setupTrack;
            if (inpGetMidiLastNote(voice->midi, voice->midiSet) != 0xFF) {
                voice->lastNote = inpGetMidiLastNote(voice->midi, voice->midiSet);
            } else {
                voice->lastNote = voice->orgNote;
            }
            setMidiLastNoteInline(voice->midi, voice->midiSet, voice->orgNote);
            voice->portDuration = 0x1F4;
            voice->pbLowerKeyRange = 2;
            voice->pbUpperKeyRange = 2;
            voice->portTime = 0;
            voice->portType = 0;
            voice->loop = 0;
            voice->sweepNum0 = 0;
            voice->sweepNum1 = 0;
            voice->sweepOff0 = 0;
            voice->sweepOff1 = 0;
            voice->lfo[0].period = 0;
            voice->lfo[0].value = 0;
            voice->lfo[1].period = 0;
            voice->lfo[1].value = 0;
            voice->trapEventAddr = 0;
            voice->trapEventCurAddr = 0;
            {
                u32 f2;

                word.w = voice->setupVGroup;
                f2 = voice->cFlags;
                voice->sInfo = 0x4000AC44;
                voice->pbLast = 0x2000;
                voice->curOutputVolume = 0;
                voice->vGroup = word.w;
                f2 &= 8;
                voice->cFlags = f2;
            }
        } else {
            voice->prio = 0;
            voice->addr = 0;
            voice->cFlags = 0;
            return;
        }
    }
    if (voice->trapEventCurAddr != 0) {
        flags = voice->cFlags;
        if (!(flags & 0x4000000)) {
            if (flags & 8) {
                voice->curAddr = (MacroStep *)voice->trapEventCurAddr;
                voice->wait = 0;
                voice->trapEventCurAddr = 0;
                voice->addr = voice->trapEventAddr;
                voice->trapEventAddr = 0;
            }
        }
    }
    if (voice->wait == 0) {
        do {
            /* The counter first and para[0] through a local: this keeps the &cstep register's life short
               enough (10 luids) that loop.c does not hoist it into s2 (threshold 61 x life vs 658 insns). */
            gSynthMacroStepsThisFrame++;
            {
                u32 w0 = voice->curAddr->para[0];
                cstep.para[0] = w0;
            }
            cstep.para[1] = voice->curAddr->para[1];
            voice->curAddr++;
            switch (cstep.para[0] & 0x7F) {
                case 1:
                    done = mcmdReturn((struct UnkSynthVoice *)voice, (u8 *)&cstep);
                    break;
                case 2:
                    done = mcmdIfKey((struct UnkSynthVoice *)voice, &cstep);
                    break;
                case 3:
                    done = mcmdIfVelocity((struct UnkSynthVoice *)voice, &cstep);
                    break;
                case 4:
                    done = mcmdWait((struct UnkSoundMacroVoice *)voice, (u8 *)&cstep);
                    break;
                case 5:
                    done = mcmdLoop((struct UnkLoopVoice *)voice, (u8 *)&cstep);
                    break;
                case 6:
                    done = mcmdGosub((struct UnkSynthVoice *)voice, (u16 *)&cstep);
                    break;
                case 0:
                    done = mcmdEndOfMacro((struct UnkSynthVoice *)voice);
                    break;
                case 7:
                    done = waitTicksInline((struct UnkSoundMacroVoice *)voice, (u8 *)&cstep);
                    break;
                case 8:
                    done = mcmdPlayMacro((struct UnkKeyOnVoice *)voice, (u8 *)&cstep);
                    break;
                case 9:
                    done = mcmdSendKeyOff((struct UnkKeyOnVoice *)voice, &cstep);
                    break;
                case 0xA:
                    done = mcmdIfModulation((struct UnkSynthVoice *)voice, (u8 *)&cstep);
                    break;
                case 0xB:
                    done = mcmdSetPianoPanning((struct UnkPitchVoice *)voice, (u8 *)&cstep);
                    break;
                case 0xC:
                    done = mcmdSetADSR((struct UnkAdsrVoice *)voice, (u32 *)&cstep);
                    break;
                case 0xD:
                    done = mcmdScaleVolume((struct UnkVolumeVoice *)voice, (u8 *)&cstep);
                    break;
                case 0xE:
                    done = mcmdSetPanning((struct UnkRampVoice *)voice, (u8 *)&cstep);
                    break;
                case 0xF:
                    done = mcmdEnvelope((struct UnkMacroVoice *)voice, (u8 *)&cstep);
                    break;
                case 0x10:
                    done = mcmdStartSample((struct UnkSampleVoice *)voice, (u8 *)&cstep);
                    break;
                case 0x11:
                    done = mcmdKeyOff((struct UnkSoundMacroVoice *)voice);
                    break;
                case 0x12:
                    done = setChannelFlag24Bit80((struct UnkSynthVoice *)voice);
                    break;
                case 0x13:
                    done = mcmdIfRandom((struct UnkSynthVoice *)voice, &cstep);
                    break;
                case 0x17:
                    done = mcmdRandomKey((struct UnkSweepVoice *)voice, (u8 *)&cstep);
                    break;
                case 0x18:
                    done = mcmdAddKey((struct UnkSweepVoice *)voice, (u8 *)&cstep);
                    break;
                case 0x19:
                    done = mcmdSetKey((struct UnkSweepVoice *)voice, (u8 *)&cstep);
                    break;
                case 0x1A:
                    done = mcmdLastKey((struct UnkSweepVoice *)voice, (u8 *)&cstep);
                    break;
                case 0x1B:
                    done = mcmdPortamento((struct UnkPitchTargetVoice *)voice, (u8 *)&cstep);
                    break;
                case 0x1C:
                    done = mcmdVibrato((struct UnkMacroVoice *)voice, (u8 *)&cstep);
                    break;
                case 0x1D:
                    done = startVibratoInline((struct UnkVibratoVoice *)voice, (u8 *)&cstep, 0);
                    break;
                case 0x1E:
                    done = startVibratoInline((struct UnkVibratoVoice *)voice, (u8 *)&cstep, 1);
                    break;
                case 0x1F:
                    done = mcmdSetPitch((struct UnkSynthVoice *)voice, (u32 *)&cstep);
                    break;
                case 0x28:
                    done = mcmdTrapEvent((struct UnkSynthVoice *)voice, (u16 *)&cstep);
                    break;
                case 0x29:
                    done = mcmdUntrapEvent((struct UnkSynthVoice *)voice);
                    break;
                case 0x30:
                    done = mcmdAddAgeCounter((struct UnkSynthVoice *)voice, (s16 *)&cstep);
                    break;
                case 0x31:
                    done = mcmdSetAgeCounter((struct UnkSynthVoice *)voice, (u16 *)&cstep);
                    break;
                case 0x32:
                    done = mcmdSendFlag(voice, (u8 *)&cstep);
                    break;
                case 0x33:
                    done = mcmdSetPitchWheelRange((struct UnkSoundMacroVoice *)voice, (u32 *)&cstep);
                    break;
                case 0x34:
                    done = soundMacroSetFlagBitTremolo((struct UnkSoundMacroVoice *)voice);
                    break;
                case 0x35:
                    done = soundMacroSetFlagBitVibrato((struct UnkSoundMacroVoice *)voice);
                    break;
                case 0x36:
                    done = mcmdSetPriority((struct UnkSynthVoice *)voice, (u32 *)&cstep);
                    break;
                case 0x37:
                    done = mcmdAddPriority((struct UnkSynthVoice *)voice, (u16 *)&cstep);
                    break;
                case 0x38:
                    done = mcmdSetAgeCounterSpeed((struct UnkSynthVoice *)voice, (u32 *)&cstep);
                    break;
                case 0x40:
                    done = mcmdVolumeSelect((struct UnkEffectVoice *)voice, (u8 *)&cstep);
                    break;
                case 0x41:
                    done = mcmdPanningSelect((struct UnkEffectVoice *)voice, (u8 *)&cstep);
                    break;
                case 0x42:
                    done = mcmdPitchWheelSelect((struct UnkEffectVoice *)voice, (u8 *)&cstep);
                    break;
                case 0x43:
                    done = mcmdModWheelSelect((struct UnkEffectVoice *)voice, (u8 *)&cstep);
                    break;
                case 0x44:
                    done = mcmdPedalSelect((struct UnkEffectVoice *)voice, (u8 *)&cstep);
                    break;
                case 0x45:
                    done = mcmdPortamentoSelect((struct UnkEffectVoice *)voice, (u8 *)&cstep);
                    break;
                case 0x46:
                    done = mcmdReverbSelect((struct UnkEffectVoice *)voice, (u8 *)&cstep);
                    break;
                case 0x50:
                    done = mcmdSetupLFO((u8 *)voice, (u32 *)&cstep);
                    break;
                default:
                    done = 0;
                    /* Matching trick: this emits only a CLOBBER of word's register. jump2 does not cross-jump
                       the other cases' "done = 0" tails into this block past it, and as a second set of
                       `word` it keeps the setupVGroup load above from being scheduled as a register birth. */
                    word = (MacroWord){ 0 };
                    break;
            }
        } while (!(done & 0xFF));
        return;
    }
    flags = voice->cFlags;
    if (flags & 4) {
        if (!(flags & 0x4000000)) {
            if (flags & 8) {
                voice->cFlags = flags & ~4;
                voice->wait = 0;
            }
        }
    }
    if ((voice->cFlags & 0x80000) && !(hwIsActive(voice->idSlot) & 0xFF)) {
        voice->wait = 0;
        voice->cFlags &= ~0x80000;
    }
    if (voice->wait != 0xFFFF) {
        voice->wait -= gSynthDeltaTime;
        if (voice->wait < 0) {
            voice->wait = 0;
        }
    }
}

struct UnkAudioFader {
    u8 value;
    u8 pad01[0x27];
};

extern struct UnkAudioFader synthMasterFaderType[];

struct UnkAudioFaderWord {
    s32 value;
    u8 pad04[0x24];
};

extern struct UnkAudioFaderWord synthMasterFaderTime[];

struct UnkFaderWordB {
    s32 value;
    u8 pad04[0x24];
};

extern struct UnkFaderWordB synthMasterFader[];
extern struct UnkFaderWordB synthMasterFaderTarget[];
extern struct UnkFaderWordB synthMasterFaderPauseVol[];
extern struct UnkAudioFaderWord synthMasterFaderDelta[];

extern struct UnkFaderWordB synthMasterFaderSeqId[];
extern struct UnkAudioFader synthMasterFaderSeqMode[];

extern u8 synthIsMono;

/* synthHandleVoices: MusyX's per-frame voice handler (LFOs, vibrato, sweeps, portamento, pitch bend, volume
   and pan sweeps, then the 32 faders). Field views of the voice pool and the fader table. */
struct UnkPoolLfoWord {
    struct {
        u32 value;
        u8 pad4[8];
    } e[2];
    u8 pad18[0x164];
};

struct UnkPoolLfoHalf {
    struct {
        s16 value;
        u8 pad2[0xA];
    } e[2];
    u8 pad18[0x164];
};

struct UnkPoolUWord {
    u32 value;
    u8 pad04[0x178];
};

extern struct UnkPoolLfoWord synthVoiceLfoTime[]; /* +0x164 */
extern struct UnkPoolLfoWord synthVoiceLfoPeriod[]; /* +0x168 */
extern struct UnkPoolLfoHalf synthVoiceLfoValue[]; /* +0x16C */
extern struct UnkPoolUWord synthVoiceVibCurTime[]; /* +0x74 */
extern struct UnkPoolUWord synthVoiceVibPeriod[]; /* +0x78 */
extern struct UnkPoolWord synthVoiceVibCurOffset[]; /* +0x7C */
extern struct UnkPoolWord synthVoiceSweepOff0[]; /* +0x44 */
extern struct UnkPoolWord synthVoiceSweepOff1[]; /* +0x48 */
extern struct UnkPoolUWord synthVoicePanTime[]; /* +0xA4 */
extern struct UnkPoolWord synthVoicePanDelta[]; /* +0x3C */
extern struct UnkPoolWord synthVoicePanTarget[]; /* +0xA8 */
extern struct UnkPoolWord synthVoicePanning[]; /* +0x38 */
extern struct UnkPoolHalf synthVoicePbLast[]; /* +0xB4 */
extern struct UnkPoolByte synthVoicePbLowerKeyRange[]; /* +0x6E */
extern struct UnkPoolByte synthVoicePbUpperKeyRange[]; /* +0x6F */
extern struct UnkPoolByte synthVoiceVibKeyRange[]; /* +0x80 */
extern struct UnkPoolByte synthVoiceVibCentRange[]; /* +0x81 */
extern struct UnkPoolWord synthVoiceEnvTime[]; /* +0xB0 */
extern struct UnkPoolWord synthVoiceEnvDelta[]; /* +0x8C */
extern struct UnkPoolWord synthVoiceEnvTarget[]; /* +0x90 */
extern struct UnkPoolWord synthVoiceVolume[]; /* +0x30 */
extern struct UnkPoolByte synthVoiceVGroup[]; /* +0xBA */
extern struct UnkPoolByte synthVoiceTrack[]; /* +0x2F */
extern u8 synthTrackVolume[];
extern struct UnkFaderWordB synthMasterFaderPauseTarget[];
extern struct UnkFaderWordB synthMasterFaderPauseDelta[];
extern struct UnkFaderWordB synthMasterFaderPauseTime[];
extern s32 gSynthVoiceStartsThisFrame;
extern s32 gSynthVoiceStopsThisFrame;

void macHandleActive(struct UnkChannelVoice *);
void musyxTriggerVoiceAttack(s32);
void musyxStopVoice(s32);
void noopHandler_80092388(s32);
void musyxSetVoicePitchBend(s32, u16);
void setVoiceModulationParams(s32, s32, s32, s32, s32);
u16 scaleByPitchTableA(u16, u8);
u16 scaleByPitchTableB(u16, u8);
void computeNoteRatePairFromTableA(u16, u32 *, u32 *, u16);
void computeNoteRatePairFromTableB(u16, u32 *, u32 *, u16);

/* The portamento glide between the previous and the current pitch. */
static inline u32 portamentoPitchInline(struct UnkChannelVoice *sv) {
    u32 p;
    u32 r;

    if ((sv->cFlags & 0x800) && (u32)sv->portTime < (u32)sv->portDuration) {
        p = ((u32)sv->portTime << 8) / ((u32)sv->portDuration >> 8);
        sv->portTime += gSynthDeltaTime;
        r = p * ((u32)sv->curPitch >> 16) + (0x10000 - p) * ((u32)sv->portStartPitch >> 16);
    } else {
        r = sv->curPitch;
    }
    return r;
}

/* MusyX's sndSin: a quarter-wave table, 0x1000 steps per period. */
static inline s16 sineLookupInline(u32 a) {
    u32 x = a & 0xFFF;

    if (x < 0x400) {
        return sndSintab[x];
    }
    if (x < 0x800) {
        return sndSintab[0x3FF - (a & 0x3FF)];
    }
    if (x < 0xC00) {
        return -sndSintab[a & 0x3FF];
    }
    return -sndSintab[0x3FF - (a & 0x3FF)];
}

void synthHandleVoices(void) {
    s32 i;
    u32 mp;
    u32 mv;
    s32 j;
    struct UnkChannelVoice *sv;
    u32 pitch;
    s32 bend;
    s32 t;
    u32 lo;
    u32 hi;
    u32 base;
    s32 v;
    s32 frac;
    s32 vib;
    u32 m;
    s32 vol;
    s32 pan;
    s32 span;
    s32 fx;
    u8 midi;
    u32 flags;
    u8 idx;

    for (i = 0; i < synthInfoVoiceNum; i++) {
        sv = (struct UnkChannelVoice *)&synthVoice[i]; // a long-lived giv (s5); the short &synthVoice[i] uses stay s1 + fp
        if (synthVoice[i].addr != 0) {
            macHandleActive(sv);
        }
        if (synthVoiceBlock[i].value != 0) {
            continue;
        }
        for (j = 0; j < 2; j++) {
            if (synthVoiceLfoPeriod[i].e[j].value != 0) {
                synthVoiceLfoTime[i].e[j].value += gSynthDeltaTime;
                synthVoiceLfoValue[i].e[j].value = sineLookupInline(
                    ((synthVoiceLfoTime[i].e[j].value % synthVoiceLfoPeriod[i].e[j].value) << 4) /
                    (synthVoiceLfoPeriod[i].e[j].value >> 8));
            }
        }
        if (synthVoiceCFlags[i].value & 0x2000) {
            synthVoiceVibCurTime[i].value += gSynthDeltaTime;
            synthVoiceVibCurOffset[i].value = sineLookupInline(
                ((synthVoiceVibCurTime[i].value % synthVoiceVibPeriod[i].value) << 4) / (synthVoiceVibPeriod[i].value >> 8));
        }
        // through the pool symbol itself: cse anchors the four field addresses on synthVoice+0x4C
        for (j = 0; j < 2; j++) {
            if (synthVoice[i].sweepNum[j] != 0) {
                if (--synthVoice[i].sweepCnt[j] == 0) {
                    synthVoice[i].sweepCnt[j] = synthVoice[i].sweepNum[j];
                    synthVoice[i].sweepOff[j] = 0;
                } else {
                    synthVoice[i].sweepOff[j] += synthVoice[i].sweepAdd[j];
                }
            }
        }
        if (synthVoiceMidi[i].value != 0xFF && inpGetPedal((u8 *)&synthVoice[i]) > 0x1F80) {
            synthVoiceCFlags[i].value |= 0x4000000;
        } else {
            synthVoiceCFlags[i].value &= ~0x4000000;
        }
        // nested ifs: with && the two flag tests are folded into one andi 0x1010
        flags = synthVoiceCFlags[i].value;
        if (!(flags & 0x1000)) {
            if (!(flags & 0x10)) {
                if (synthVoiceMidi[i].value != 0xFF) {
                    if (inpGetPortamento((u8 *)&synthVoice[i]) <= 0x1F80) {
                        synthVoiceCFlags[i].value &= ~0x800;
                        setMidiPortStateInlineB(synthVoiceMidi[i].value, synthVoiceMidiSet[i].value, 0);
                    } else {
                        if (!(synthVoiceCFlags[i].value & 0x800)) {
                            refreshVoicePlaybackRate((struct UnkPlaybackVoice *)&synthVoice[i]);
                        }
                        synthVoiceCFlags[i].value |= 0x800;
                    }
                }
            }
        }
        flags = synthVoiceCFlags[i].value;
        if (flags & 0x20) {
            synthVoiceCFlags[i].value = (flags & ~0x20) | 0x10;
            musyxTriggerVoiceAttack(i);
            gSynthVoiceStartsThisFrame++;
        }
        flags = synthVoiceCFlags[i].value;
        if (flags & 0x80) {
            if (!(flags & 0x4000000)) {
                synthVoiceCFlags[i].value = flags & ~0x90;
                musyxStopVoice(i);
                gSynthVoiceStopsThisFrame++;
            }
        }
        flags = synthVoiceCFlags[i].value;
        if (flags & 0x40000) {
            synthVoiceCFlags[i].value = flags & ~0x40000;
            noopHandler_80092388(i);
        }
        if (synthVoiceAge[i].value != 0) {
            synthVoiceAge[i].value -= synthVoiceAgeSpeed[i].value * gSynthDeltaTime;
        }
        if (synthVoiceCFlags[i].value & 0x8000) {
            synthVoicePanning[i].value = synthVoicePanTarget[i].value - (synthVoicePanTime[i].value >> 8) * synthVoicePanDelta[i].value;
            if (synthVoicePanning[i].value < 0) {
                synthVoicePanning[i].value = 0;
            }
            if ((u32)synthVoicePanning[i].value > 0x7F0000) {
                synthVoicePanning[i].value = 0x7F0000;
            }
            synthVoicePanTime[i].value -= gSynthDeltaTime;
            if (synthVoicePanTime[i].value == 0) {
                synthVoiceCFlags[i].value &= ~0x8000;
                synthVoicePanning[i].value = synthVoicePanTarget[i].value;
            }
        }
        pitch = portamentoPitchInline(sv);
        if (synthVoiceCFlags[i].value & 0x20010) {
            if (synthVoiceMidi[i].value != 0xFF) {
                bend = synthVoicePbLast[i].value = inpGetPitchBend((u8 *)&synthVoice[i]);
            } else {
                goto noBend; // bend = 0x2000 is not threaded past the test below as in the target
            }
        } else {
            bend = synthVoicePbLast[i].value;
        }
        if (bend != 0x2000) {
            bend -= 0x2000;
            if (bend < 0) {
                bend = -bend * synthVoicePbLowerKeyRange[i].value;
                frac = bend & 0x7F;
                computeNoteRatePairFromTableB(bend >> 7, &lo, &hi, pitch >> 16);
                pitch = lo - (((lo - hi) * frac) >> 7);
            } else {
                bend = bend * synthVoicePbUpperKeyRange[i].value;
                frac = bend & 0x7F;
                computeNoteRatePairFromTableA(bend >> 7, &lo, &hi, pitch >> 16);
                pitch = lo + (((hi - lo) * frac) >> 7);
            }
            if ((s32)pitch < 0) {
                pitch = 0;
            } else if (pitch > 0xFFFF) {
                pitch = 0xFFFF0000;
            } else {
                pitch <<= 16;
            }
        }
    noBend:
        if (synthVoiceCFlags[i].value & 0x2000) {
            base = pitch >> 16;
            if (synthVoiceVibCurOffset[i].value < 0) {
                v = scaleByPitchTableB(base, synthVoiceVibKeyRange[i].value);
                if (synthVoiceVibCentRange[i].value != 0) {
                    v -= ((v - scaleFixedPointByRatioB(v)) * synthVoiceVibCentRange[i].value) / 100;
                }
                vib = (synthVoiceVibCurOffset[i].value * (s32)(base - v)) >> 12;
            } else {
                v = scaleByPitchTableA(base, synthVoiceVibKeyRange[i].value);
                if (synthVoiceVibCentRange[i].value != 0) {
                    v += ((scaleFixedPointByRatioA(v) - v) * synthVoiceVibCentRange[i].value) / 100;
                }
                vib = (synthVoiceVibCurOffset[i].value * (s32)(v - base)) >> 12;
            }
            if ((synthVoiceCFlags[i].value & 0x4000) && synthVoiceMidi[i].value != 0xFF) {
                m = inpGetModulation((u8 *)&synthVoice[i]) >> 7;
            } else {
                m = 0x40;
            }
            t = (pitch >> 16) + (vib >> 6) * m;
            if (t > 0x7FFF) {
                pitch = 0x7FFF0000;
            } else if (t >= 0) {
                pitch += (vib << 10) * m;
            } else {
                pitch = 0;
            }
        }
        pitch += synthVoiceSweepOff0[i].value + synthVoiceSweepOff1[i].value;
        if (synthVoiceMidi[i].value != 0xFF) {
            // the modulator values go through their own locals: the target masks them before the other operand
            mp = inpGetDoppler((u8 *)&synthVoice[i]);
            pitch = ((pitch >> 16) * mp) >> 13;
        } else {
            pitch >>= 16;
        }
        musyxSetVoicePitchBend(i, pitch);
        if (synthVoiceCFlags[i].value & 0x10000) {
            synthVoiceVolume[i].value = synthVoiceEnvTarget[i].value - ((u32)synthVoiceEnvTime[i].value >> 8) * synthVoiceEnvDelta[i].value;
            if (synthVoiceVolume[i].value < 0) {
                synthVoiceVolume[i].value = 0;
            }
            if (synthVoiceVolume[i].value > 0x7F0000) {
                synthVoiceVolume[i].value = 0x7F0000;
            }
            synthVoiceEnvTime[i].value -= gSynthDeltaTime;
            if (synthVoiceEnvTime[i].value <= 0) {
                synthVoiceCFlags[i].value &= ~0x10000;
                synthVoiceVolume[i].value = synthVoiceEnvTarget[i].value;
            }
        }
        idx = synthVoiceVGroup[i].value;
        vol = synthVoiceVolume[i].value;
        vol = (vol >> 7) * (s16)(synthMasterFaderPauseVol[idx].value >> 16);
        vol = (vol >> 7) * (s16)(synthMasterFader[idx].value >> 16);
        pan = synthVoicePanning[i].value;
        midi = synthVoiceMidi[i].value;
        vol = (vol >> 7) * (s16)(synthMasterFader[synthVoiceFxFlag[i].value ? 22 : 21].value >> 16);
        if (synthVoiceTrack[i].value != 0xFF) {
            vol = (vol >> 7) * synthTrackVolume[synthVoiceTrack[i].value];
        }
        if (midi != 0xFF) {
            mv = inpGetVolume((u8 *)&synthVoice[i]);
            vol = (vol >> 7) * (mv >> 7);
            if (pan != 0x800000) {
                pan += ((inpGetPanning((u8 *)&synthVoice[i]) >> 7) - 0x40) << 16;
                pan = (pan < 0) ? 0 : (pan > 0x7F0000) ? 0x7F0000 : pan;
            }
            span = inpGetSurPanning((u8 *)sv) << 9;
            if (span > 0x7F0000) {
                span = 0x7F0000;
            }
        } else {
            span = 0;
        }
        if (synthIsMono != 0) {
            pan = 0x400000;
            span = 0;
        }
        if (midi != 0xFF) {
            fx = ((inpGetReverb((u8 *)sv) >> 7) * vol) >> 7;
            if (fx > 0x7F0000) {
                fx = 0x7F0000;
            }
        } else {
            fx = 0;
        }
        synthVoiceCurOutputVolume[i].value = vol >> 8;
        setVoiceModulationParams(i, vol, pan, span, fx);
    }
    for (i = 0; i < 0x20; i++) {
        if (synthMasterFaderTime[i].value != 0) {
            synthMasterFader[i].value = synthMasterFaderTarget[i].value - (synthMasterFaderTime[i].value >> 8) * synthMasterFaderDelta[i].value;
            if (synthMasterFader[i].value < 0) {
                synthMasterFader[i].value = 0;
            }
            synthMasterFaderTime[i].value -= gSynthDeltaTime;
            if (synthMasterFaderTime[i].value <= 0) {
                synthMasterFaderTime[i].value = 0;
                synthMasterFader[i].value = synthMasterFaderTarget[i].value;
                switch (synthMasterFaderSeqMode[i].value) {
                    case 1:
                        seqStop(synthMasterFaderSeqId[i].value);
                        break;
                    case 2:
                        seqPause(synthMasterFaderSeqId[i].value);
                        break;
                    case 3:
                        seqMute(synthMasterFaderSeqId[i].value, 0, 0);
                        break;
                }
            }
        }
        if (synthMasterFaderPauseTime[i].value != 0) {
            synthMasterFaderPauseVol[i].value = synthMasterFaderPauseTarget[i].value - (synthMasterFaderPauseTime[i].value >> 8) * synthMasterFaderPauseDelta[i].value;
            if (synthMasterFaderPauseVol[i].value < 0) {
                synthMasterFaderPauseVol[i].value = 0;
            }
            synthMasterFaderPauseTime[i].value -= gSynthDeltaTime;
            if (synthMasterFaderPauseTime[i].value <= 0) {
                synthMasterFaderPauseTime[i].value = 0;
                synthMasterFaderPauseVol[i].value = synthMasterFaderPauseTarget[i].value;
            }
        }
    }
}

extern s32 gSynthDeltaTime;
extern s32 gSynthMacroStepsThisFrame;
extern s32 gSynthMacroVoicesThisFrame;
extern s32 gSynthVoiceStartsThisFrame;
extern s32 gSynthVoiceStopsThisFrame;
extern s32 synthInfoNumSamples;
extern s32 synthInfoMixFrq;
void synthHandleVoices(void);

void synthHandle(void) {
    gSynthMacroStepsThisFrame = 0;
    gSynthMacroVoicesThisFrame = 0;
    gSynthVoiceStartsThisFrame = 0;
    gSynthVoiceStopsThisFrame = 0;
    if (synthInfoNumSamples != 0) {
        gSynthDeltaTime = (synthInfoNumSamples * 32000 / synthInfoMixFrq) << 3;
        synthHandleVoices();
    }
}

void sndSilence(void) {
    if (gMusyXActiveFlag != 0) {
        hwDisableIrq();
        seqKillAllInstances();
        s3dKillAllEmitter();
        synthKillAllVoices(0);
        hwEnableIrq();
    }
}

void releaseSynthVoice(struct UnkSynthVoice *svoice) {
    vidRemoveVoiceReferences(svoice);
    svoice->id = -1;
    svoice->addr = 0;
    svoice->prio = 0;
    svoice->age = 0;
    svoice->cFlags &= ~3;
}

void beginVoiceFadeRelease(s32);

static inline void releasePoolVoice(struct UnkVoicePoolEntry *voice) {
    vidRemoveVoiceReferences((struct UnkSynthVoice *)voice);
    voice->id = -1;
    voice->addr = 0;
    voice->prio = 0;
    voice->age = 0;
    voice->cFlags &= ~3;
}

s32 voiceKillSound(s32 vid) {
    s32 ret = -1;
    u32 idx;

    if (gMusyXActiveFlag != 0) {
        vid = vidGetInternalIdInline(vid);
        while (vid != -1) {
            idx = vid & 0xFF;
            if (synthVoiceId[idx].value == vid) {
                if (synthVoice[idx].addr != 0) {
                    releasePoolVoice(&synthVoice[idx]);
                }
                beginVoiceFadeRelease(idx);
                ret = 0;
            }
            vid = synthVoiceChild[idx].value;
        }
    }
    return ret;
}

void beginVoiceFadeRelease(s32);

void synthKillAllVoices(u8 musicOnly) {
    s32 i;

    for (i = 0; i < synthInfoVoiceNum; i++) {
        if (synthVoice[i].addr != 0) {
            if (musicOnly != 0 && synthVoice[i].fxFlag != 0) {
                continue;
            }
            releasePoolVoice(&synthVoice[i]);
            synthVoice[i].addr = 0;
            synthVoice[i].cFlags &= ~3;
            synthVoice[i].prio = 0;
            synthVoice[i].age = 0;
        }
        beginVoiceFadeRelease(i);
    }
}

extern u8 synthGlobalVariable[16];

u8 sndReadFlag(s32 num) {
    return synthGlobalVariable[num & 0xF];
}

void sndWriteFlag(s32 num, s32 value) {
    synthGlobalVariable[num & 0xF] = value;
}

void setMusyXMonoOutput(u8 mono) {
    synthIsMono = mono;
}


/* Ramp A of one fader (the counterpart of setFaderRampEntry). Passing &time keeps it in a stack slot. */
static inline void setFaderRampA(u32 idx, u8 vol, u32 *time, u16 dur) {
    s32 step; // needed to match: the -1 store comes after the division

    synthMasterFaderTarget[idx].value = vol << 16;
    synthMasterFaderTime[idx].value = *time;
    step = (synthMasterFaderTarget[idx].value - synthMasterFader[idx].value) / dur;
    synthMasterFaderSeqId[idx].value = -1;
    synthMasterFaderDelta[idx].value = step;
}

void synthVolume(u8 vol, u16 duration, u8 vGroup, u8 seqMode, s32 seqId) {
    u32 i;
    u32 time;
    u8 type;

    if (duration == 0) {
        duration++;
    }
    time = duration << 8;
    switch (vGroup) {
        case 0xFF:
            for (i = 0; i < 0x20; i++) {
                if (synthMasterFaderType[i].value < 2) {
                    setFaderRampA(i, vol, &time, duration);
                }
            }
            break;
        case 0xFC:
            for (i = 0; i < 0x20; i++) {
                if ((u32)(synthMasterFaderType[i].value - 2) < 2) {
                    setFaderRampA(i, vol, &time, duration);
                }
            }
            break;
        case 0xFA:
            type = 2;
            goto setType;
        case 0xFB:
            type = 3;
            goto setType;
        case 0xFD:
            type = 0;
            goto setType;
        case 0xFE:
            type = 1;
        setType:
            for (i = 0; i < 0x20; i++) {
                if (synthMasterFaderType[i].value == type) {
                    setFaderRampA(i, vol, &time, duration);
                }
            }
            break;
        default:
            synthMasterFaderTarget[vGroup].value = vol << 16;
            synthMasterFaderTime[vGroup].value = time;
            synthMasterFaderSeqMode[vGroup].value = seqMode;
            synthMasterFaderSeqId[vGroup].value = seqId;
            synthMasterFaderDelta[vGroup].value = (synthMasterFaderTarget[vGroup].value - synthMasterFader[vGroup].value) / duration;
            break;
    }
}

void sndVolume(u8 vol, u16 duration, u8 vGroup) {
    if (gMusyXActiveFlag != 0) {
        hwDisableIrq();
        synthVolume(vol, duration, vGroup, 0U, 0U);
        hwEnableIrq();
    }
}

void sndMasterVolume(u8 vol, u16 duration, u8 music, u8 fx) {
    if (gMusyXActiveFlag != 0) {
        hwDisableIrq();
        if (music) {
            synthVolume(vol, duration, 0x15U, 0U, 0U);
        }
        if (fx) {
            synthVolume(vol, duration, 0x16U, 0U, 0U);
        }
        hwEnableIrq();
    }
}

u32 synthIsFadeOutActive(u8 vGroup) {
    // The constant returns set v0 directly (a returned expression goes through a pseudo), and jump.c turns the
    // last test plus `return 1` into the srl store-flag, so v0 = 0 stays live from the first test.
    if (synthMasterFaderType[vGroup].value != 4 && synthMasterFaderTime[vGroup].value != 0 &&
        synthMasterFaderDelta[vGroup].value < 0) {
        return 1;
    }
    return 0;
}

extern struct UnkFaderWordB synthMasterFaderPauseTarget[];
extern struct UnkFaderWordB synthMasterFaderPauseDelta[];
extern struct UnkFaderWordB synthMasterFaderPauseTime[];

static inline void setFaderRampEntry(u8 idx, u8 vol, u32 *time, u16 dur) {
    synthMasterFaderPauseTarget[idx].value = vol << 16;
    synthMasterFaderPauseTime[idx].value = *time;
    synthMasterFaderPauseDelta[idx].value = (synthMasterFaderPauseTarget[idx].value - synthMasterFaderPauseVol[idx].value) / dur;
}

void synthPauseVolume(u8 vol, u16 duration, u8 vGroup) {
    u32 i;
    u32 time;

    if (duration == 0) {
        duration++;
    }
    time = duration << 8;
    switch (vGroup) {
        case 0xFF:
            for (i = 0; i < 0x20; i++) {
                synthMasterFaderPauseTarget[i].value = vol << 16;
                synthMasterFaderPauseTime[i].value = time;
                synthMasterFaderPauseDelta[i].value = (synthMasterFaderPauseTarget[i].value - synthMasterFaderPauseVol[i].value) / duration;
            }
            break;
        case 0xFD:
            for (i = 0; i < 0x20; i++) {
                if (synthMasterFaderType[i].value == 0) {
                    synthMasterFaderPauseTarget[i].value = vol << 16;
                    synthMasterFaderPauseTime[i].value = time;
                    synthMasterFaderPauseDelta[i].value = (synthMasterFaderPauseTarget[i].value - synthMasterFaderPauseVol[i].value) / duration;
                }
            }
            break;
        case 0xFE:
            for (i = 0; i < 0x20; i++) {
                if (synthMasterFaderType[i].value == 1) {
                    synthMasterFaderPauseTarget[i].value = vol << 16;
                    synthMasterFaderPauseTime[i].value = time;
                    synthMasterFaderPauseDelta[i].value = (synthMasterFaderPauseTarget[i].value - synthMasterFaderPauseVol[i].value) / duration;
                }
            }
            break;
        default:
            setFaderRampEntry(vGroup, vol, &time, duration);
            break;
    }
}

void sndPauseVolume(u8 vol, u16 duration, u8 vGroup) {
    if (gMusyXActiveFlag != 0) {
        hwDisableIrq();
        synthPauseVolume(vol, duration, vGroup);
        hwEnableIrq();
    }
}

void synthSetMusicVolumeType(u8 vGroup, u8 type) {
    if (gMusyXActiveFlag != 0) {
        synthMasterFaderType[vGroup].value = type;
    }
}


u8 sndIsIdle(void) {
    u8 active = 0;
    s32 i;

    if (gMusyXActiveFlag != 0) {
        synthIdleWaitActive = 1;
        if (!(hwGlobalActivity() & 0xFF)) {
            for (i = 0; i < synthInfoVoiceNum; i++) {
                active |= hwIsActive(i);
            }
        } else {
            active = 1;
        }
        synthIdleWaitActive = 0;
    }
    return active == 0;
}

struct UnkPoolPtr {
    void *value;
    u8 pad04[0x178];
};

struct UnkListNodeView {
    void *prev;
    u8 pad04[0xC];
};

extern s32 D_main_bss_8013B040;
extern s32 D_main_bss_8013ACF0;
extern struct UnkPoolWord synthVoiceAge[];
extern struct UnkPoolByte synthVoicePrio[];
extern struct UnkPoolHalf synthVoiceLoop[];
extern struct UnkPoolByte synthVoiceMidi[];
extern struct UnkPoolWord synthVoiceVolume[];
extern struct UnkPoolWord synthVoicePanning[];
extern struct UnkPoolWord synthVoiceSweepOff0[];
extern struct UnkPoolWord synthVoiceSweepOff1[];
extern struct UnkPoolByte synthVoiceSweepNum0[];
extern struct UnkPoolByte synthVoiceSweepNum1[];
extern struct UnkPoolByte synthVoiceVGroup[];
extern struct UnkPoolLfoWord synthVoiceLfoPeriod[];
extern struct UnkPoolLfoHalf synthVoiceLfoValue[];
extern struct UnkPoolWord synthVoiceLfo1Period[];
extern struct UnkPoolHalf synthVoiceLfo1Value[];
extern struct UnkPoolWord synthVoicePortTime[];
extern struct UnkPoolByte synthVoicePortType[];
extern u8 D_main_bss_80142004;
extern s32 synthMasterFaderMusicVolume;
extern s32 synthMasterFaderSfxVolume;
extern struct UnkVoiceListNode vidList[];
extern struct UnkListNodeView vidListPrev[];

void synthInit(s32 mixFrq) {
    s32 i;
    struct UnkVoiceListNode *prev;

    D_main_bss_8013B040 = 0x2800;
    synthInfoMixFrq = mixFrq;
    D_main_bss_8013ACF0 = 0x300;
    synthIsMono = 0;
    for (i = 0; i < 0x20; i++) {
        synthVoiceId[i].value = -1;
        synthVoice[i].addr = 0;
        synthVoiceCFlags[i].value = 0;
        synthVoiceAge[i].value = 0;
        synthVoicePrio[i].value = 0;
        synthVoiceLoop[i].value = 0;
        synthVoiceMidi[i].value = 0xFF;
        synthVoiceVolume[i].value = 0;
        synthVoicePanning[i].value = 0x3F0000;
        synthVoiceSweepOff0[i].value = 0;
        synthVoiceSweepOff1[i].value = 0;
        synthVoiceSweepNum0[i].value = 0;
        synthVoiceSweepNum1[i].value = 0;
        synthVoiceBlock[i].value = 0;
        synthVoiceVGroup[i].value = 0x17;
        synthVoiceLfoPeriod[i].e[0].value = 0;
        synthVoiceLfoValue[i].e[0].value = 0;
        synthVoiceLfo1Period[i].value = 0;
        synthVoiceLfo1Value[i].value = 0;
        synthVoicePortTime[i].value = 0x1F4;
        synthVoicePortType[i].value = 0;
    }
    for (i = 0; i < 0x20; i++) {
        synthMasterFader[i].value = 0;
        synthMasterFaderTarget[i].value = 0;
        synthMasterFaderTime[i].value = 0;
        synthMasterFaderType[i].value = 4;
        synthMasterFaderPauseVol[i].value = 0x7F0000;
    }
    D_main_bss_80142004 = 1;
    for (i = 7; i >= 0; i--) {
        synthMasterFaderType[i + 23].value = 0;
    }
    synthMasterFaderMusicVolume = 0x7F0000;
    synthMasterFaderSfxVolume = 0x7F0000;
    vidCurrentId = 0;
    vidRoot = NULL;
    vidFree = vidList;
    prev = NULL;
    for (i = 0; i < 0x20; i++) {
        vidListPrev[i].prev = prev;
        if (prev != NULL) {
            prev->next = &vidList[i];
        }
        prev = &vidList[i];
    }
    prev->next = NULL;
}


inline void dataInit(void) {
    s32 i;

    dataSmpSDirNum = 0;
    dataCurveNum = 0;
    dataKeymapNum = 0;
    dataLayerNum = 0;
    dataMacTotal = 0;
    for (i = 0; i < 0x200; i++) {
        dataMacMainTab[i].num = 0;
        dataMacMainTab[i].subTabIndex = 0;
    }
}

extern u8 synthInfoPbInfo[];

u8 *sndGetPlayBackInfo(void) {
    if (gMusyXActiveFlag != 0) {
        return synthInfoPbInfo;
    }
    return 0;
}

void syncMusyXIfActive(void *songCfg) {
    if (gMusyXActiveFlag != 0) {
        tickAudioBufferUpdate(songCfg);
    }
}

void runMusyXTaskLocked(void) {
    if (gMusyXActiveFlag != 0) {
        hwDisableIrq();
        freeAudioScratchBuffer();
        hwEnableIrq();
    }
}

extern u8 synthGlobalVariable[];

inline s32 initMusyXEngine(s32 mixFrq) {
    s32 i;
    u8 *p;

    dataInitStack();
    p = synthGlobalVariable;
    for (i = 15; i >= 0; i--) {
        p[i] = 0;
    }
    dataInit();
    seqInit();
    synthIdleWaitActive = 0;
    synthInit(mixFrq);
    streamInit();
    s3dInit();
    gMusyXActiveFlag = 1;
    return 0;
}

extern u8 synthInfoMaxSFX;
extern u8 synthInfoMaxMusic;
s32 initAudioSubsystem(s32 *, u8, u16, s32);
s32 reapplyAudioConfig(s32 *, u8, u16, s32);

s32 sndInit(s32 mixFrq, u8 voices, u8 music, u8 sfx, u16 mixerParam, s32 flags) {
    s32 result;

    gMusyXActiveFlag = 0;
    if (voices < 0x21) {
        synthInfoVoiceNum = voices;
    } else {
        synthInfoVoiceNum = 0x20;
    }
    synthInfoMaxSFX = sfx;
    synthInfoMaxMusic = music;
    result = initAudioSubsystem(&mixFrq, synthInfoVoiceNum, mixerParam, flags);
    if (result == 0) {
        result = initMusyXEngine(mixFrq);
    }
    return result;
}

s32 reinitMusyXSound(s32 mixFrq, u8 voices, u8 music, u8 sfx, u16 mixerParam, s32 flags) {
    s32 result;

    gMusyXActiveFlag = 0;
    if (voices < 0x21) {
        synthInfoVoiceNum = voices;
    } else {
        synthInfoVoiceNum = 0x20;
    }
    synthInfoMaxSFX = sfx;
    synthInfoMaxMusic = music;
    result = reapplyAudioConfig(&mixFrq, synthInfoVoiceNum, mixerParam, flags);
    if (result == 0) {
        result = initMusyXEngine(mixFrq);
    }
    return result;
}

/* volatile: the target loads the pointer twice, for the NULL test and again for the rs_free argument; a plain
   pointer gives one load (score 7). No C or assembly writes this symbol directly, so the writer (perhaps the
   audio side, through a struct base) is not known. TODO(revisit): confirm what shares it. */
extern void *volatile D_main_bss_8013AF14;
void shutdownAudioEngine(void);
void rs_free(void *);

void sndQuit(void) {
    if (gMusyXActiveFlag != 0) {
        shutdownAudioEngine();
        if (D_main_bss_8013AF14 != NULL) {
            rs_free(D_main_bss_8013AF14);
        }
        s3dExit();
        gMusyXActiveFlag = 0;
    }
}

void quitMusyXAfterAudioTask(void) {
    if (gMusyXActiveFlag != 0) {
        waitForMusyXAudioTaskDone();
        if (D_main_bss_8013AF14 != NULL) {
            rs_free(D_main_bss_8013AF14);
        }
        s3dExit();
        gMusyXActiveFlag = 0;
    }
}

u8 sndIsInstalled(void) {
    return gMusyXActiveFlag;
}

INCLUDE_RODATA("asm/nonmatchings/main/musyx_synth", D_main_8003DD50);

INCLUDE_RODATA("asm/nonmatchings/main/musyx_synth", D_main_8003DD58);

INCLUDE_RODATA("asm/nonmatchings/main/musyx_synth", D_main_8003DD5C);

INCLUDE_RODATA("asm/nonmatchings/main/musyx_synth", D_main_8003DD60);

INCLUDE_RODATA("asm/nonmatchings/main/musyx_synth", D_main_8003DD64);

INCLUDE_RODATA("asm/nonmatchings/main/musyx_synth", D_main_8003DD68);

INCLUDE_RODATA("asm/nonmatchings/main/musyx_synth", D_main_8003DD70);

INCLUDE_RODATA("asm/nonmatchings/main/musyx_synth", D_main_8003DD74);

INCLUDE_RODATA("asm/nonmatchings/main/musyx_synth", D_main_8003DD78);

INCLUDE_RODATA("asm/nonmatchings/main/musyx_synth", D_main_8003DD7C);

INCLUDE_RODATA("asm/nonmatchings/main/musyx_synth", D_main_8003DD80);

INCLUDE_RODATA("asm/nonmatchings/main/musyx_synth", D_main_8003DD88);

INCLUDE_RODATA("asm/nonmatchings/main/musyx_synth", D_main_8003DD8C);

INCLUDE_RODATA("asm/nonmatchings/main/musyx_synth", D_main_8003DD90);

INCLUDE_RODATA("asm/nonmatchings/main/musyx_synth", D_main_8003DD98);

INCLUDE_RODATA("asm/nonmatchings/main/musyx_synth", D_main_8003DDA0);

INCLUDE_RODATA("asm/nonmatchings/main/musyx_synth", D_main_8003DDA8);

INCLUDE_RODATA("asm/nonmatchings/main/musyx_synth", D_main_8003DDB0);

INCLUDE_RODATA("asm/nonmatchings/main/musyx_synth", D_main_8003DDB8);

INCLUDE_RODATA("asm/nonmatchings/main/musyx_synth", D_main_8003DDC0);

INCLUDE_RODATA("asm/nonmatchings/main/musyx_synth", D_main_8003DDC8);

INCLUDE_RODATA("asm/nonmatchings/main/musyx_synth", D_main_8003DDD0);

INCLUDE_RODATA("asm/nonmatchings/main/musyx_synth", D_main_8003DDD8);

INCLUDE_RODATA("asm/nonmatchings/main/musyx_synth", D_main_8003DDE0);

INCLUDE_RODATA("asm/nonmatchings/main/musyx_synth", D_main_8003DDE8);

INCLUDE_RODATA("asm/nonmatchings/main/musyx_synth", D_main_8003DDF0);

INCLUDE_RODATA("asm/nonmatchings/main/musyx_synth", D_main_8003DDF8);

INCLUDE_RODATA("asm/nonmatchings/main/musyx_synth", D_main_8003DE00);

INCLUDE_RODATA("asm/nonmatchings/main/musyx_synth", D_main_8003DE08);

INCLUDE_RODATA("asm/nonmatchings/main/musyx_synth", D_main_8003DE10);

INCLUDE_RODATA("asm/nonmatchings/main/musyx_synth", D_main_8003DE18);

INCLUDE_RODATA("asm/nonmatchings/main/musyx_synth", gRspMixerVersionText);

INCLUDE_RODATA("asm/nonmatchings/main/musyx_synth", D_main_8003DE30);

INCLUDE_RODATA("asm/nonmatchings/main/musyx_synth", D_main_8003DE38);

INCLUDE_RODATA("asm/nonmatchings/main/musyx_synth", D_main_8003DE3C);

INCLUDE_RODATA("asm/nonmatchings/main/musyx_synth", D_main_8003DE40);

INCLUDE_RODATA("asm/nonmatchings/main/musyx_synth", D_main_8003DE44);

INCLUDE_RODATA("asm/nonmatchings/main/musyx_synth", D_main_8003DE48);

INCLUDE_RODATA("asm/nonmatchings/main/musyx_synth", D_main_8003DE50);

INCLUDE_RODATA("asm/nonmatchings/main/musyx_synth", D_main_8003DE58);

INCLUDE_RODATA("asm/nonmatchings/main/musyx_synth", D_main_8003DE60);

INCLUDE_ASM("asm/nonmatchings/main/musyx_synth", fake_func_8008ED6C);
