#include "common.h"

#include "main/02420.h"
#include "main/84830.h"
#include "main/8F970.h"
#include "main/98960.h"
#include "main/97D20.h"
#include "main/94F50.h"

u8  gMusyXActiveFlag  = 0;
u32 D_main_800A0F54   = 1;
u16 D_main_800A0F58[] = {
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

void *audioSeqMallocZero(u32 size) {
    return rs_malloc(size, 0U);
}

void audioSeqFree(void *arg0) {
    rs_free(arg0);
}

inline u16 inlinedRand(void) {
    u32 temp_lo;

    D_main_800A0F54 *= 0xA8351D63;
    return (D_main_800A0F54 >> 6);
}

s16 lookupSineFromAngleTable(s32 arg0) {
    u32 temp_v1;

    temp_v1 = arg0 & 0xFFF;
    if (temp_v1 < 0x400U) {
        return D_main_800A0F58[temp_v1];
    }
    if (temp_v1 < 0x800U) {
        return D_main_800A0F58[~arg0 & 0x3FF];
    }
    if (temp_v1 < 0xC00U) {
        return D_main_800A0F58[arg0 & 0x3FF] * -1;
    } else {
        return D_main_800A0F58[~arg0 & 0x3FF] * -1;
    }
}

extern u32 D_main_bss_8013ACD0[];

void setTrackVoiceTickBudget(u32 arg0, u8 arg1) {
    if (arg1 == 0xFF) {
        arg1 = 8;
    }
    D_main_bss_8013ACD0[arg1] = (arg0 * 0x600) / 240;
}

struct UnkTickVoice {
    u8 pad00[0x4F];
    u8 unk4F;
};

inline u32 getTrackVoiceTickBudget(struct UnkTickVoice *arg0) {
    u32 *tbl = D_main_bss_8013ACD0;
    u32 *p;

    if (arg0->unk4F != 0xFF) {
        p = &tbl[arg0->unk4F];
    } else {
        p = &tbl[8];
    }
    return *p;
}

extern u8 D_main_bss_801440C8[][16][134];
extern u8 D_main_bss_80140A10[][134];

void setChannelNoteCell(u8 arg0, u8 arg1, u8 arg2, u8 arg3) {
    if (arg2 != 0xFF) {
        D_main_bss_801440C8[arg2][arg1][arg0] = arg3 & 0x7F;
    } else {
        D_main_bss_80140A10[arg1][arg0] = arg3 & 0x7F;
    }
}

static inline void setChannelNoteCellInline(u8 arg0, u8 arg1, u8 arg2, u8 arg3) {
    if (arg2 != 0xFF) {
        D_main_bss_801440C8[arg2][arg1][arg0] = arg3 & 0x7F;
    } else {
        D_main_bss_80140A10[arg1][arg0] = arg3 & 0x7F;
    }
}

extern u8 D_main_bss_8013C460[];
extern u8 D_main_bss_80142040[][16];

inline void setChannelByteParam(u8 arg0, u8 arg1, s32 arg2) {
    if (arg1 != 0xFF) {
        D_main_bss_80142040[arg1][arg0] = arg2;
    } else {
        D_main_bss_8013C460[arg0] = arg2;
    }
}

inline u8 getChannelByteParam(u8 arg0, u8 arg1) {
    if (arg1 != 0xFF) {
        return D_main_bss_80142040[arg1][arg0];
    }
    return D_main_bss_8013C460[arg0];
}

extern u8 D_main_bss_80142018[];
extern u8 D_main_bss_801483D0[][16];

void setChannelByteParamAlt(u8 arg0, u8 arg1, s32 arg2) {
    if (arg1 != 0xFF) {
        D_main_bss_801483D0[arg1][arg0] = arg2;
    } else {
        D_main_bss_80142018[arg0] = arg2;
    }
}

inline u8 getChannelByteParamAlt(u8 arg0, u8 arg1) {
    if (arg1 != 0xFF) {
        return D_main_bss_801483D0[arg1][arg0];
    }
    return D_main_bss_80142018[arg0];
}

/* setChannelByteParam with a u8 value: needed to match, an s32 value is CSEd with the 0xFF compare */
static inline void setChannelParamReset(u8 arg0, u8 arg1, u8 arg2) {
    if (arg1 != 0xFF) {
        D_main_bss_80142040[arg1][arg0] = arg2;
    } else {
        D_main_bss_8013C460[arg0] = arg2;
    }
}

static inline void setChannelParamAltReset(u8 arg0, u8 arg1, s32 arg2) {
    if (arg1 != 0xFF) {
        D_main_bss_801483D0[arg1][arg0] = arg2;
    } else {
        D_main_bss_80142018[arg0] = arg2;
    }
}

/* setChannelNoteCellInline for one constant controller */
static inline void resetChannelCtrl(u8 arg0, u8 arg1, u8 arg2, u8 arg3) {
    if (arg2 != 0xFF) {
        D_main_bss_801440C8[arg2][arg1][arg0] = arg3 & 0x7F;
    } else {
        D_main_bss_80140A10[arg1][arg0] = arg3 & 0x7F;
    }
}

void resetChannelStateRecord(u8 chan, u8 set) {
    u32 i;

    if (set != 0xFF) {
        for (i = 0; i < 0x86; i++) {
            D_main_bss_801440C8[set][chan][i] = 0;
        }
    } else {
        for (i = 0; i < 0x86; i++) {
            D_main_bss_80140A10[chan][i] = 0;
        }
    }
    resetChannelCtrl(0x07, chan, set, 0x7F);
    resetChannelCtrl(0x0A, chan, set, 0x40);
    resetChannelCtrl(0x80, chan, set, 0x40);
    resetChannelCtrl(0x81, chan, set, 0);
    resetChannelCtrl(0x40, chan, set, 0);
    resetChannelCtrl(0x41, chan, set, 0);
    resetChannelCtrl(0x5B, chan, set, 0);
    resetChannelCtrl(0x83, chan, set, 0);
    resetChannelCtrl(0x84, chan, set, 0x40);
    resetChannelCtrl(0x85, chan, set, 0);
    setChannelParamReset(chan, set, 0xFF);
    setChannelParamAltReset(chan, set, 0);
}

s32 getChannelControllerValue(u8 arg0, u8 arg1, u8 arg2) {
    if (arg2 != 0xFF) {
        if (arg0 < 0x40) {
            return D_main_bss_801440C8[arg2][arg1][(arg0 & 0x1F) + 0x20] | (D_main_bss_801440C8[arg2][arg1][arg0 & 0x1F] << 7);
        } else if ((u8)(arg0 + 0x80) < 2) {
            return D_main_bss_801440C8[arg2][arg1][(arg0 & 0xFE) + 1] | (D_main_bss_801440C8[arg2][arg1][arg0 & 0xFE] << 7);
        } else if (arg0 < 0x46) {
            return D_main_bss_801440C8[arg2][arg1][arg0] >= 0x40 ? 0x3FFF : 0;
        } else if ((u8)(arg0 - 0x60) < 6) {
            return 0;
        } else {
            return D_main_bss_801440C8[arg2][arg1][arg0] << 7;
        }
    } else {
        if (arg0 < 0x40) {
            return D_main_bss_80140A10[arg1][(arg0 & 0x1F) + 0x20] | (D_main_bss_80140A10[arg1][arg0 & 0x1F] << 7);
        } else if ((u8)(arg0 + 0x80) < 2) {
            return D_main_bss_80140A10[arg1][(arg0 & 0xFE) + 1] | (D_main_bss_80140A10[arg1][arg0 & 0xFE] << 7);
        } else if (arg0 < 0x46) {
            return D_main_bss_80140A10[arg1][arg0] >= 0x40 ? 0x3FFF : 0;
        } else if ((u8)(arg0 - 0x60) < 6) {
            return 0;
        } else {
            return D_main_bss_80140A10[arg1][arg0] << 7;
        }
    }
}

struct UnkVoiceModRecord {
    u8 type;
    u8 unk1;
    u16 unk2;
    u8 pad4[0xC];
    u8 unk10;
    u8 pad11;
};

struct UnkModVoice {
    u8 pad00[0xC0];
    struct UnkVoiceModRecord rec[9];
};

inline void initVoiceModulatorRecords(struct UnkModVoice *arg0) {
    arg0->rec[0].type = 0x7;
    arg0->rec[0].unk1 = 0;
    arg0->rec[0].unk2 = 0x100;
    arg0->rec[0].unk10 = 1;
    arg0->rec[1].type = 0xA;
    arg0->rec[1].unk1 = 0;
    arg0->rec[1].unk2 = 0x100;
    arg0->rec[1].unk10 = 1;
    arg0->rec[2].type = 0x83;
    arg0->rec[2].unk1 = 0;
    arg0->rec[2].unk2 = 0x100;
    arg0->rec[2].unk10 = 1;
    arg0->rec[3].type = 0x80;
    arg0->rec[3].unk1 = 0;
    arg0->rec[3].unk2 = 0x100;
    arg0->rec[3].unk10 = 1;
    arg0->rec[5].type = 0x1;
    arg0->rec[5].unk1 = 0;
    arg0->rec[5].unk2 = 0x100;
    arg0->rec[5].unk10 = 1;
    arg0->rec[6].type = 0x40;
    arg0->rec[6].unk1 = 0;
    arg0->rec[6].unk2 = 0x100;
    arg0->rec[6].unk10 = 1;
    arg0->rec[7].type = 0x41;
    arg0->rec[7].unk1 = 0;
    arg0->rec[7].unk2 = 0x100;
    arg0->rec[7].unk10 = 1;
    arg0->rec[8].type = 0x5B;
    arg0->rec[8].unk1 = 0;
    arg0->rec[8].unk2 = 0x100;
    arg0->rec[8].unk10 = 1;
    arg0->rec[4].type = 0x84;
    arg0->rec[4].unk1 = 0;
    arg0->rec[4].unk2 = 0x100;
    arg0->rec[4].unk10 = 1;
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

s32 evaluateVoiceModulatorRecord(u8 *arg0, u8 *arg1) {
    u32 i;
    s32 value = 0;
    s32 v;
    u8 ctrl;

    for (i = 0; i < arg1[0x10]; i++) {
        ctrl = ((struct UnkModSource *)arg1)[i].ctrl;
        if (ctrl == 0x80 || ctrl == 1 || ctrl == 0xA || ctrl == 0xA0 || ctrl == 0xA1 || ctrl == 0x83 || ctrl == 0x84) {
            value -= 0x2000;
            switch (ctrl) {
                case 0xA0:
                    v = *(s16 *)(arg0 + 0x16C) * 2;
                    break;
                case 0xA1:
                    v = *(s16 *)(arg0 + 0x178) * 2;
                    break;
                default:
                    v = (u16)getChannelControllerValue(ctrl, arg0[0x4E], arg0[0x4F]) - 0x2000;
                    break;
            }
            v = (v * ((struct UnkModSource *)arg1)[i].scale) >> 8;
            v = clampBipolar(v);
            // case 0 first and the -0x2000 arm last in both clamps: that is the order in which cross-jumping
            // merges case 2's -0x2000 arm into case 1's and case 1's upper test into case 2's, as in the target
            switch (((struct UnkModSource *)arg1)[i].combine) {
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
            v = ((u16)getChannelControllerValue(ctrl, arg0[0x4E], arg0[0x4F]) * ((struct UnkModSource *)arg1)[i].scale) >> 8;
            if (v >= 0x4000) {
                v = 0x3FFF;
            }
            switch (((struct UnkModSource *)arg1)[i].combine) {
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

s32 evaluateVoiceModulatorRecord(u8 *, u8 *);

inline u16 evaluateVoiceModulatorRecordZero(u8 *arg0) {
    return evaluateVoiceModulatorRecord(arg0, arg0 + 0xC0);
}

inline u16 evaluateVoiceModulatorRecordOne(u8 *arg0) {
    return evaluateVoiceModulatorRecord(arg0, arg0 + 0xD2);
}

inline u16 evaluateVoiceModulatorRecordTwo(u8 *arg0) {
    return evaluateVoiceModulatorRecord(arg0, arg0 + 0xE4);
}

inline u16 evaluateVoiceModulatorRecordThree(u8 *arg0) {
    return evaluateVoiceModulatorRecord(arg0, arg0 + 0xF6);
}

inline u16 evaluateVoiceModulatorRecordFour(u8 *arg0) {
    return evaluateVoiceModulatorRecord(arg0, arg0 + 0x108);
}

inline u16 evaluateVoiceModulatorRecordFive(u8 *arg0) {
    return evaluateVoiceModulatorRecord(arg0, arg0 + 0x11A);
}

inline u16 evaluateVoiceModulatorRecordSix(u8 *arg0) {
    return evaluateVoiceModulatorRecord(arg0, arg0 + 0x12C);
}

inline u16 evaluateVoiceModulatorRecordSeven(u8 *arg0) {
    return evaluateVoiceModulatorRecord(arg0, arg0 + 0x13E);
}

inline u16 evaluateVoiceModulatorRecordEight(u8 *arg0) {
    return evaluateVoiceModulatorRecord(arg0, arg0 + 0x150);
}

struct UnkSortedValueEntry {
    s32 value;
    u16 key;
    u16 pad;
};

extern s32 D_main_bss_8013AF0C;
extern s32 D_main_bss_8013C450;
extern struct UnkSortedValueEntry D_main_bss_80148C68[];
extern struct UnkSortedValueEntry D_main_bss_8013BC48[];

s32 factor5SortedTableInsertValue(u16 arg0, s32 arg1) {
    s32 i;
    s32 j;

    factor5MutexAcquire();
    for (i = 0; i < D_main_bss_8013C450; i++) {
        if (D_main_bss_8013BC48[i].key >= arg0) {
            break;
        }
    }
    if (i < D_main_bss_8013C450) {
        if (D_main_bss_8013BC48[i].key == arg0 || D_main_bss_8013C450 >= 0x100) {
            goto fail;
        }
        for (j = D_main_bss_8013C450 - 1; j >= i; j--) {
            D_main_bss_8013BC48[j + 1] = D_main_bss_8013BC48[j];
        }
        D_main_bss_8013C450++;
    } else {
        if (D_main_bss_8013C450 >= 0x100) {
        fail:
            factor5MutexRelease();
            return 0;
        }
        D_main_bss_8013C450++;
    }
    D_main_bss_8013BC48[i].key = arg0;
    D_main_bss_8013BC48[i].value = arg1;
    factor5MutexRelease();
    return 1;
}

s32 factor5SortedTableRemoveValue(u16 arg0) {
    s32 i;
    s32 j;

    factor5MutexAcquire();
    for (i = 0; i < D_main_bss_8013C450; i++) {
        if (D_main_bss_8013BC48[i].key == arg0) {
            break;
        }
    }
    if (i != D_main_bss_8013C450) {
        for (j = i + 1; j < D_main_bss_8013C450; j++) {
            D_main_bss_8013BC48[j - 1] = D_main_bss_8013BC48[j];
        }
        D_main_bss_8013C450--;
        factor5MutexRelease();
        return 1;
    }
    factor5MutexRelease();
    return 0;
}

struct UnkSortedTaggedEntry {
    s32 value;
    u16 key;
    u16 tag;
};

extern s32 D_main_bss_8013AF08;
extern struct UnkSortedTaggedEntry D_main_bss_80148450[];

s32 factor5SortedTableInsertTaggedValue(u16 arg0, s32 arg1, u16 arg2) {
    s32 i;
    s32 j;

    factor5MutexAcquire();
    for (i = 0; i < D_main_bss_8013AF08; i++) {
        if (D_main_bss_80148450[i].key >= arg0) {
            break;
        }
    }
    if (i < D_main_bss_8013AF08) {
        if (D_main_bss_80148450[i].key == arg0 || D_main_bss_8013AF08 >= 0x100) {
            goto fail;
        }
        for (j = D_main_bss_8013AF08 - 1; j >= i; j--) {
            D_main_bss_80148450[j + 1] = D_main_bss_80148450[j];
        }
        D_main_bss_8013AF08++;
    } else {
        if (D_main_bss_8013AF08 >= 0x100) {
        fail:
            factor5MutexRelease();
            return 0;
        }
        D_main_bss_8013AF08++;
    }
    D_main_bss_80148450[i].key = arg0;
    D_main_bss_80148450[i].value = arg1;
    D_main_bss_80148450[i].tag = arg2;
    factor5MutexRelease();
    return 1;
}

s32 factor5SortedTableRemoveTaggedValue(u16 arg0) {
    s32 i;
    s32 j;

    factor5MutexAcquire();
    for (i = 0; i < D_main_bss_8013AF08; i++) {
        if (D_main_bss_80148450[i].key == arg0) {
            break;
        }
    }
    if (i != D_main_bss_8013AF08) {
        for (j = i + 1; j < D_main_bss_8013AF08; j++) {
            D_main_bss_80148450[j - 1] = D_main_bss_80148450[j];
        }
        D_main_bss_8013AF08--;
        factor5MutexRelease();
        return 1;
    }
    factor5MutexRelease();
    return 0;
}

s32 factor5SecondSortedTableInsertValue(u16 arg0, s32 arg1) {
    s32 i;
    s32 j;

    factor5MutexAcquire();
    for (i = 0; i < D_main_bss_8013AF0C; i++) {
        if (D_main_bss_80148C68[i].key >= arg0) {
            break;
        }
    }
    if (i < D_main_bss_8013AF0C) {
        if (D_main_bss_80148C68[i].key == arg0 || D_main_bss_8013AF0C >= 0x100) {
            goto fail;
        }
        for (j = D_main_bss_8013AF0C - 1; j >= i; j--) {
            D_main_bss_80148C68[j + 1] = D_main_bss_80148C68[j];
        }
        D_main_bss_8013AF0C++;
    } else {
        if (D_main_bss_8013AF0C >= 0x100) {
        fail:
            factor5MutexRelease();
            return 0;
        }
        D_main_bss_8013AF0C++;
    }
    D_main_bss_80148C68[i].key = arg0;
    D_main_bss_80148C68[i].value = arg1;
    factor5MutexRelease();
    return 1;
}

s32 factor5SecondSortedTableRemoveValue(u16 arg0) {
    s32 i;
    s32 j;

    factor5MutexAcquire();
    for (i = 0; i < D_main_bss_8013AF0C; i++) {
        if (D_main_bss_80148C68[i].key == arg0) {
            break;
        }
    }
    if (i != D_main_bss_8013AF0C) {
        for (j = i + 1; j < D_main_bss_8013AF0C; j++) {
            D_main_bss_80148C68[j - 1] = D_main_bss_80148C68[j];
        }
        D_main_bss_8013AF0C--;
        factor5MutexRelease();
        return 1;
    }
    factor5MutexRelease();
    return 0;
}

struct UnkSortedWideEntry {
    s32 unk0;
    s32 unk4;
    u16 key;
    u16 pad;
};

extern s32 D_main_bss_8013C44C;
extern struct UnkSortedWideEntry D_main_bss_8013B048[];

s32 factor5SortedTableInsertWidePair(u16 arg0, s32 arg1, s32 arg2) {
    s32 i;
    s32 j;

    factor5MutexAcquire();
    for (i = 0; i < D_main_bss_8013C44C; i++) {
        if (D_main_bss_8013B048[i].key >= arg0) {
            break;
        }
    }
    if (i < D_main_bss_8013C44C) {
        if (D_main_bss_8013B048[i].key == arg0 || D_main_bss_8013C44C >= 0x100) {
            goto fail;
        }
        for (j = D_main_bss_8013C44C - 1; j >= i; j--) {
            D_main_bss_8013B048[j + 1] = D_main_bss_8013B048[j];
        }
        D_main_bss_8013C44C++;
    } else {
        if (D_main_bss_8013C44C >= 0x100) {
        fail:
            factor5MutexRelease();
            return 0;
        }
        D_main_bss_8013C44C++;
    }
    D_main_bss_8013B048[i].key = arg0;
    D_main_bss_8013B048[i].unk0 = arg1;
    D_main_bss_8013B048[i].unk4 = arg2;
    factor5MutexRelease();
    return 1;
}

s32 factor5SortedTableRemoveWidePair(u16 arg0) {
    s32 i;
    s32 j;

    factor5MutexAcquire();
    for (i = 0; i < D_main_bss_8013C44C; i++) {
        if (D_main_bss_8013B048[i].key == arg0) {
            break;
        }
    }
    if (i != D_main_bss_8013C44C) {
        for (j = i + 1; j < D_main_bss_8013C44C; j++) {
            D_main_bss_8013B048[j - 1] = D_main_bss_8013B048[j];
        }
        D_main_bss_8013C44C--;
        factor5MutexRelease();
        return 1;
    }
    factor5MutexRelease();
    return 0;
}

struct UnkSortedVoiceEntry {
    u16 key;
    u16 unk2;
    u8 unk4;
    u8 unk5;
    u8 unk6;
    u8 unk7;
    u8 unk8;
    u8 unk9;
    u8 padA[2];
};

extern s32 D_main_bss_80140800;
extern struct UnkSortedVoiceEntry D_main_bss_8013CC80[];

s32 factor5SortedTableInsertVoiceRecord(u16 arg0, u16 arg1, u8 arg2, u8 arg3, u8 arg4, u8 arg5, u8 arg6) {
    s32 i;
    s32 j;

    factor5MutexAcquire();
    for (i = 0; i < D_main_bss_80140800; i++) {
        if (D_main_bss_8013CC80[i].key >= arg0) {
            break;
        }
    }
    if (i < D_main_bss_80140800) {
        if (D_main_bss_8013CC80[i].key != arg0) {
            if (D_main_bss_80140800 >= 0x100) {
                goto fail;
            }
            for (j = D_main_bss_80140800 - 1; j >= i; j--) {
                D_main_bss_8013CC80[j + 1] = D_main_bss_8013CC80[j];
            }
            D_main_bss_80140800++;
        }
    } else {
        if (D_main_bss_80140800 >= 0x100) {
        fail:
            factor5MutexRelease();
            return 0;
        }
        D_main_bss_80140800++;
    }
    D_main_bss_8013CC80[i].key = arg0;
    D_main_bss_8013CC80[i].unk2 = arg1;
    D_main_bss_8013CC80[i].unk7 = arg2;
    D_main_bss_8013CC80[i].unk6 = arg3;
    D_main_bss_8013CC80[i].unk5 = arg4;
    D_main_bss_8013CC80[i].unk4 = arg5;
    D_main_bss_8013CC80[i].unk8 = arg6;
    D_main_bss_8013CC80[i].unk9 = 0x1F;
    factor5MutexRelease();
    return 1;
}

s32 factor5SortedTableRemoveVoiceRecord(u16 arg0) {
    s32 i;
    s32 j;

    factor5MutexAcquire();
    for (i = 0; i < D_main_bss_80140800; i++) {
        if (D_main_bss_8013CC80[i].key == arg0) {
            break;
        }
    }
    if (i != D_main_bss_80140800) {
        for (j = i + 1; j < D_main_bss_80140800; j++) {
            D_main_bss_8013CC80[j - 1] = D_main_bss_8013CC80[j];
        }
        D_main_bss_80140800--;
        factor5MutexRelease();
        return 1;
    }
    factor5MutexRelease();
    return 0;
}

struct UnkSequencerPair {
    u16 unk0;
    u16 unk2;
};

extern struct UnkSequencerPair D_main_bss_8013C480[];
extern struct UnkSortedValueEntry D_main_bss_801420C0[];
extern s32 D_main_bss_80148C50;

s32 factor5BucketedTableInsertEntry(u16 arg0, s32 arg1) {
    u32 bucket;
    s32 start;
    s32 pos;
    s32 i;
    s32 j;

    factor5MutexAcquire();
    bucket = arg0 >> 6;
    if (D_main_bss_8013C480[bucket].unk0 == 0) {
        start = pos = D_main_bss_8013C480[bucket].unk2 = D_main_bss_80148C50;
    } else {
        start = D_main_bss_8013C480[bucket].unk2;
        for (i = 0; i < D_main_bss_8013C480[bucket].unk0; i++) {
            if (D_main_bss_801420C0[start + i].key >= arg0) {
                break;
            }
        }
        if (i < D_main_bss_8013C480[bucket].unk0) {
            pos = start + i;
            if (D_main_bss_801420C0[pos].key == arg0) {
                goto fail;
            }
        } else {
            pos = start + i;
        }
    }
    if (D_main_bss_80148C50 >= 0x400) {
        goto fail;
    }
    for (j = 0; j < 0x200; j++) {
        if (start < D_main_bss_8013C480[j].unk2) {
            D_main_bss_8013C480[j].unk2++;
        }
    }
    for (i = D_main_bss_80148C50 - 1; i >= pos; i--) {
        D_main_bss_801420C0[i + 1] = D_main_bss_801420C0[i];
    }
    D_main_bss_801420C0[pos].key = arg0;
    D_main_bss_801420C0[pos].value = arg1;
    D_main_bss_8013C480[bucket].unk0++;
    D_main_bss_80148C50++;
    factor5MutexRelease();
    return 1;
fail:
    factor5MutexRelease();
    return 0;
}

s32 factor5BucketedTableRemoveEntry(u16 arg0) {
    u32 bucket;
    s32 start;
    s32 i;
    s32 j;

    factor5MutexAcquire();
    bucket = arg0 >> 6;
    if (D_main_bss_8013C480[bucket].unk0 != 0) {
        start = D_main_bss_8013C480[bucket].unk2;
        for (i = 0; i < D_main_bss_8013C480[bucket].unk0; i++) {
            if (D_main_bss_801420C0[start + i].key == arg0) {
                break;
            }
        }
        if (i < D_main_bss_8013C480[bucket].unk0) {
            for (i = start + i + 1; i < D_main_bss_80148C50; i++) {
                D_main_bss_801420C0[i - 1] = D_main_bss_801420C0[i];
            }
            for (j = 0; j < 0x200; j++) {
                if (start < D_main_bss_8013C480[j].unk2) {
                    D_main_bss_8013C480[j].unk2--;
                }
            }
            D_main_bss_8013C480[bucket].unk0--;
            D_main_bss_80148C50--;
        }
    }
    factor5MutexRelease();
    return 0;
}

inline void *binarySearchWithComparator(void *arg0, u8 *arg1, u32 arg2, s32 arg3, s32 (*arg4)(void *, void *)) {
    s32 lo;
    s32 hi;
    s32 mid;
    s32 cmp;
    u8 *entry;

    if (arg2 != 0) {
        lo = 1;
        hi = arg2;
        do {
            mid = (lo + hi) >> 1;
            entry = arg1 + arg3 * (mid - 1);
            cmp = arg4(arg0, entry);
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

s32 func_main_80085CD8(u8 *arg0, u8 *arg1) {
    return *(u16 *)(arg0 + 4) - *(u16 *)(arg1 + 4);
}

extern u32 D_main_bss_8013AC24;
extern u16 D_main_bss_8013AC2C;
extern u8 D_main_bss_8013AC28[];
extern s32 D_main_bss_8013AC20;
extern u8 **D_main_bss_8013AC30;

u8 *factor5BucketedTableLookupValue(u16 arg0) {
    u32 bucket = arg0 >> 6;
    u8 **entry;

    D_main_bss_8013AC24 = bucket;
    if (D_main_bss_8013C480[bucket].unk0 != 0) {
        D_main_bss_8013AC2C = arg0;
        D_main_bss_8013AC20 = D_main_bss_8013C480[bucket].unk2;
        entry = binarySearchWithComparator(D_main_bss_8013AC28, (u8 *)&D_main_bss_801420C0[D_main_bss_8013AC20], D_main_bss_8013C480[bucket].unk0, 8, (s32 (*)(void *, void *))func_main_80085CD8);
        D_main_bss_8013AC30 = entry;
        if (entry != NULL) {
            return *entry;
        }
    }
    return NULL;
}

s32 compareHalfwordAtOffset8(u8 *arg0, u8 *arg1) {
    return *(u16 *)(arg0 + 8) - *(u16 *)(arg1 + 8);
}

struct UnkWidePairSource {
    s32 unk0;
    s32 unk4;
    s32 unk8;
    s32 unkC;
};

struct UnkWidePairEntry {
    struct UnkWidePairSource *unk0;
    s32 unk4;
};

struct UnkWidePairRecord {
    s32 unk00;
    s32 unk04;
    s32 unk08;
    s32 unk0C;
    s32 unk10;
    s32 unk14;
    u8 unk18;
};

extern u16 D_main_bss_8013AC48;
extern u8 D_main_bss_8013AC40[];
extern struct UnkWidePairEntry *D_main_bss_8013AC4C;
extern struct UnkWidePairSource *D_main_bss_8013AC50;

s32 factor5SortedTableLookupWidePairRecord(u16 arg0, struct UnkWidePairRecord *arg1) {
    struct UnkWidePairEntry *entry;
    struct UnkWidePairSource *src;

    D_main_bss_8013AC48 = arg0;
    entry = binarySearchWithComparator(D_main_bss_8013AC40, (u8 *)D_main_bss_8013B048, D_main_bss_8013C44C, 12, (s32 (*)(void *, void *))compareHalfwordAtOffset8);
    D_main_bss_8013AC4C = entry;
    if (entry == NULL) {
        goto fail;
    } else {
        src = entry->unk0;
        arg1->unk00 = src->unk0;
        arg1->unk04 = entry->unk4;
        arg1->unk08 = 0;
        arg1->unk10 = src->unk8;
        arg1->unk0C = src->unk4 & 0xFFFFFF;
        D_main_bss_8013AC50 = src;
        arg1->unk14 = src->unkC;
        arg1->unk18 = ((u8 *)src)[4];
    }
    return 0;
fail:
    return -1;
}

s32 compareHalfwordAtOffset4_v2(u8 *arg0, u8 *arg1) {
    return *(u16 *)(arg0 + 4) - *(u16 *)(arg1 + 4);
}

extern u16 D_main_bss_8013AC5C;
extern u8 D_main_bss_8013AC58[];
extern s32 *D_main_bss_8013AC60;
extern u16 D_main_bss_8013AC6C;
extern u8 D_main_bss_8013AC68[];
extern s32 *D_main_bss_8013AC70;

inline s32 factor5SecondSortedTableLookupValue(u16 arg0) {
    s32 *entry;

    D_main_bss_8013AC5C = arg0;
    entry = binarySearchWithComparator(D_main_bss_8013AC58, (u8 *)D_main_bss_80148C68, D_main_bss_8013AF0C, 8, (s32 (*)(void *, void *))compareHalfwordAtOffset4_v2);
    D_main_bss_8013AC60 = entry;
    if (entry != NULL) {
        return *entry;
    }
    return 0;
}

inline s32 factor5SortedTableLookupValue(u16 arg0) {
    s32 *entry;

    D_main_bss_8013AC6C = arg0;
    entry = binarySearchWithComparator(D_main_bss_8013AC68, (u8 *)D_main_bss_8013BC48, D_main_bss_8013C450, 8, (s32 (*)(void *, void *))compareHalfwordAtOffset4_v2);
    D_main_bss_8013AC70 = entry;
    if (entry != NULL) {
        return *entry;
    }
    return 0;
}

s32 compareHalfwordAtOffset4_v3(u8 *arg0, u8 *arg1) {
    return *(u16 *)(arg0 + 4) - *(u16 *)(arg1 + 4);
}

extern u16 D_main_bss_8013AC7C;
extern u8 D_main_bss_8013AC78[];
extern s32 *D_main_bss_8013AC80;

inline s32 factor5SortedTableLookupTaggedValue(u16 arg0, u16 *arg1) {
    s32 *entry;

    D_main_bss_8013AC7C = arg0;
    entry = binarySearchWithComparator(D_main_bss_8013AC78, (u8 *)D_main_bss_80148450, D_main_bss_8013AF08, 8, (s32 (*)(void *, void *))compareHalfwordAtOffset4_v3);
    D_main_bss_8013AC80 = entry;
    if (entry != NULL) {
        *arg1 = ((u16 *)entry)[3];
        return *D_main_bss_8013AC80;
    }
    return 0;
}

s32 cmpU16ByValue(u16 *arg0, u16 *arg1) {
    return *arg0 - *arg1;
}

extern u16 D_main_bss_8013AC90;

inline struct UnkSortedVoiceEntry *musyxSortedInsertByU16(u16 arg0) {
    D_main_bss_8013AC90 = arg0;
    return binarySearchWithComparator(&D_main_bss_8013AC90, (u8 *)D_main_bss_8013CC80, D_main_bss_80140800, 12, (s32 (*)(void *, void *))cmpU16ByValue);
}

struct UnkVoiceListNode {
    struct UnkVoiceListNode *next;
    struct UnkVoiceListNode *prev;
    u32 handle;
    s32 slot;
};

struct UnkVoicePoolEntry {
    s32 unk00;
    u8 pad04[0xC];
    s32 unk10;
    s32 unk14;
    struct UnkVoiceListNode *unk18;
    u8 pad1C[8];
    u32 unk24;
    s32 unk28;
    u8 pad2C[2];
    u8 unk2E;
    u8 pad2F[0x15];
    s32 sweepOff[2];
    u8 sweepNum[2];
    u8 pad4E[2];
    u8 unk50;
    u8 pad51[0x13];
    s32 unk64;
    u8 pad68[0x1C];
    s32 sweepAdd[2];
    u8 pad8C[0x20];
    u8 sweepCnt[2];
    u8 padAE[0xB];
    u8 unkB9;
    u8 padBA[0xC2];
};

extern struct UnkVoicePoolEntry D_main_8013D880[];

/* Single-field views of the 0x17C-byte voice pool, under the names the target relocations use. */
struct UnkPoolWord {
    s32 unk00;
    u8 pad04[0x178];
};

struct UnkPoolHalf {
    u16 unk00;
    u8 pad02[0x17A];
};

struct UnkPoolByte {
    u8 unk00;
    u8 pad01[0x17B];
};

extern struct UnkPoolWord D_main_bss_8013D8E4[]; /* +0x64 */
extern struct UnkPoolWord D_main_bss_8013D8A4[]; /* +0x24 */
extern struct UnkPoolWord D_main_bss_8013D890[]; /* +0x10 */
extern struct UnkPoolHalf D_main_bss_8013D93E[]; /* +0xBE */
extern struct UnkPoolByte D_main_bss_8013D8D9[]; /* +0x59 */
extern struct UnkPoolByte D_main_bss_8013D8CF[]; /* +0x4F */
extern struct UnkVoiceListNode *D_main_bss_8013AF00;
extern struct UnkVoiceListNode *D_main_bss_8013AF04;
struct UnkSynthVoice;

void freeSynthVoiceFromActiveList(struct UnkSynthVoice *arg0) {
    struct UnkVoicePoolEntry *voice = (struct UnkVoicePoolEntry *)arg0;
    struct UnkVoiceListNode *node;
    struct UnkVoiceListNode *free;
    s32 prev;

    if (voice->unk64 != -1) {
        prev = voice->unk14;
        if (prev != -1) {
            D_main_8013D880[prev & 0xFF].unk10 = voice->unk10;
            if (voice->unk10 != -1) {
                D_main_8013D880[voice->unk10 & 0xFF].unk14 = voice->unk14;
            }
        } else if (voice->unk10 != prev) {
            voice->unk18->slot = voice->unk10;
            D_main_8013D880[voice->unk10 & 0xFF].unk14 = prev;
            D_main_8013D880[voice->unk10 & 0xFF].unk18 = voice->unk18;
        } else {
            if (voice->unk18->prev != NULL) {
                voice->unk18->prev->next = voice->unk18->next;
            } else {
                D_main_bss_8013AF00 = voice->unk18->next;
            }
            node = voice->unk18;
            if (node->next != NULL) {
                node->next->prev = node->prev;
                node = voice->unk18;
            }
            free = D_main_bss_8013AF04;
            node->next = free;
            if (free != NULL) {
                free->prev = voice->unk18;
            }
            voice->unk18->prev = NULL;
            D_main_bss_8013AF04 = voice->unk18;
        }
    }
}

extern u32 D_main_bss_8013ACF8;

static inline u32 nextVoiceHandle(void) {
    u32 handle;

    do {
        handle = D_main_bss_8013ACF8++;
    } while (handle == -1);
    return handle;
}

u32 allocVoiceHandleNode(struct UnkVoicePoolEntry *arg0) {
    u32 handle;
    struct UnkVoiceListNode *node;
    struct UnkVoiceListNode *prev;
    struct UnkVoiceListNode *new;

    handle = nextVoiceHandle();
    prev = NULL;
    for (node = D_main_bss_8013AF00; node != NULL; node = node->next) {
        if (handle < node->handle) {
            break;
        }
        if (node->handle == handle) {
            handle = nextVoiceHandle();
        }
        prev = node;
    }
    new = D_main_bss_8013AF04;
    if (new == NULL) {
        return -1;
    }
    D_main_bss_8013AF04 = new->next;
    if (D_main_bss_8013AF04 != NULL) {
        D_main_bss_8013AF04->prev = NULL;
    }
    if (prev == NULL) {
        D_main_bss_8013AF00 = new;
    } else {
        prev->next = new;
    }
    new->prev = prev;
    new->next = node;
    if (node != NULL) {
        node->prev = new;
    }
    new->handle = handle;
    new->slot = arg0->unk64;
    arg0->unk18 = new;
    return handle;
}

static inline struct UnkVoiceListNode *findVoiceNodeByHandle(u32 arg0) {
    struct UnkVoiceListNode *node;

    for (node = D_main_bss_8013AF00; node != NULL; node = node->next) {
        if (node->handle == arg0) {
            return node;
        }
        if (node->handle > arg0) {
            return NULL;
        }
    }
    return NULL;
}

static inline s32 resolveVoiceSlotInline(s32 arg0) {
    struct UnkVoiceListNode *node;

    if (arg0 != -1) {
        node = findVoiceNodeByHandle(arg0);
        if (node != NULL) {
            return node->slot;
        }
    }
    return -1;
}

s32 resolveVoiceSlotByHandle(s32 arg0) {
    struct UnkVoiceListNode *node;

    if (arg0 != -1) {
        node = findVoiceNodeByHandle(arg0);
        if (node != NULL) {
            return node->slot;
        }
    }
    return -1;
}

extern u8 D_main_bss_8013ACF4_nv __asm__("D_main_bss_8013ACF4");
extern u8 D_main_bss_80141AD0;
extern u8 D_main_bss_80141AD1;
extern u8 D_main_bss_8013B038;
extern struct UnkPoolWord D_main_bss_8013D8A8[]; /* +0x28 */
extern struct UnkPoolByte D_main_bss_8013D8AE[]; /* +0x2E */
extern struct UnkPoolByte D_main_bss_8013D8D0[]; /* +0x50 */
extern struct UnkPoolHalf D_main_bss_8013D936[]; /* +0xB6 */
extern struct UnkPoolByte D_main_bss_8013D939_b[] __asm__("D_main_bss_8013D939"); /* +0xB9 */

INCLUDE_ASM("asm/nonmatchings/main/84830", allocateSynthVoice);

#if 0
// PENDING_OWNER: this C matches (check_func MATCH, 2026-12-03), but only with LOOP_WEIGHT macros that nest up to 18 do { } while (0) levels to raise flow's loop-depth reference weights; the owner has to approve that trick class before it is switched on (the score-20 draft it replaces used the same idea at fewer levels)
/* Loop-depth weights for register allocation in allocateSynthVoice: flow counts each reference inside a loop
   with the loop depth as its weight, so every do { } while (0) level around a statement raises the allocation
   priority of the pseudos it uses without changing the code. */
#define LOOP_WEIGHT1(s) do { s } while (0);
#define LOOP_WEIGHT2(s) LOOP_WEIGHT1(LOOP_WEIGHT1(s))
#define LOOP_WEIGHT4(s) LOOP_WEIGHT2(LOOP_WEIGHT2(s))
#define LOOP_WEIGHT8(s) LOOP_WEIGHT4(LOOP_WEIGHT4(s))
#define LOOP_WEIGHT16(s) LOOP_WEIGHT8(LOOP_WEIGHT8(s))

static inline s32 isVoiceLowerPriority(s32 a, s32 b) {
    u32 x;
    u32 y;
    if (D_main_bss_8013D8AE[a].unk00 != D_main_bss_8013D8AE[b].unk00) {
        // no-op branch (identical arms, merged by jump2): the extra use of the AE[a] byte raises its
        // priority above AE[b]'s, so AE[a] gets v0
        if (D_main_bss_8013D8AE[a].unk00 != 0) {
            return D_main_bss_8013D8AE[a].unk00 < D_main_bss_8013D8AE[b].unk00;
        }
        return D_main_bss_8013D8AE[a].unk00 < D_main_bss_8013D8AE[b].unk00;
    }
    // weights: the A8[a] load must outrank the shorter-lived A8[b] load in local-alloc (v0/v1), and the
    // A8[b] weight keeps the best offset above the loop's i offset (a0)
    LOOP_WEIGHT4(LOOP_WEIGHT1(x = D_main_bss_8013D8A8[a].unk00;))
    LOOP_WEIGHT2(y = D_main_bss_8013D8A8[b].unk00;)
    return x < y;
}

s32 allocateSynthVoice(u8 arg0, u8 arg1, u16 arg2, u8 arg3) {
    s32 limit;
    s32 keyCount;
    s32 groupCount;
    s32 keyBest;
    s32 groupBest;
    s32 i;

    if (D_main_bss_8013ACF4_nv == 0) {
        if (arg3) {
            limit = D_main_bss_8013B038;
        } else {
            limit = D_main_bss_80141AD1;
        }
        if (arg1 < D_main_bss_80141AD0) {
            goto search;
        }
        if (limit < D_main_bss_80141AD0) {
        search:
            keyCount = 0;
            groupCount = 0;
            keyBest = -1;
            groupBest = -1;
            for (i = 0; i < D_main_bss_80141AD0; i++) {
                if (D_main_bss_8013D939_b[i].unk00 != 0) {
                    continue;
                }
                if (D_main_8013D880[i].unk00 == 0) {
                    continue;
                }
                if (D_main_bss_8013D8D0[i].unk00 == arg3) {
                    groupCount++;
                    if (!(D_main_bss_8013D8A4[i].unk00 & 1)) {
                        if (groupBest == -1 || isVoiceLowerPriority(i, groupBest)) {
                            // weights: i must outrank its 0x17C offset (t0/t1); 18 to 20 levels here match, 17 and 21 do not
                            LOOP_WEIGHT16(LOOP_WEIGHT2(groupBest = i;))
                        }
                    }
                }
                if (D_main_bss_8013D936[i].unk00 == arg2) {
                    keyCount++;
                    if (!(D_main_bss_8013D8A4[i].unk00 & 1)) {
                        if (keyBest == -1 || isVoiceLowerPriority(i, keyBest)) {
                            // weights, as above
                            LOOP_WEIGHT16(LOOP_WEIGHT2(keyBest = i;))
                        }
                    }
                }
            }
            if (keyCount >= arg1) {
                if (keyBest != -1) {
                    LOOP_WEIGHT1(if (arg0 >= D_main_bss_8013D8AE[keyBest].unk00) { return keyBest; }) // weights arg0 (t8) above the loop bound (t9)
                }
                return -1;
            }
            if (groupCount >= limit) {
                if (groupBest != -1 && arg0 >= D_main_bss_8013D8AE[groupBest].unk00) {
                    return groupBest;
                }
                return -1;
            }
        }
        keyBest = -1;
        for (i = 0; i < D_main_bss_80141AD0; i++) {
            if (D_main_bss_8013D8A4[i].unk00 & 1) {
                continue;
            }
            if (D_main_bss_8013D939_b[i].unk00 != 0) {
                continue;
            }
            if (keyBest == -1 || D_main_bss_8013D8AE[i].unk00 < D_main_bss_8013D8AE[keyBest].unk00 ||
                (D_main_bss_8013D8AE[keyBest].unk00 == D_main_bss_8013D8AE[i].unk00 &&
                 (u32)D_main_bss_8013D8A8[keyBest].unk00 > (u32)D_main_bss_8013D8A8[i].unk00)) {
                keyBest = i;
            }
        }
        if (keyBest != -1 && arg0 >= D_main_bss_8013D8AE[keyBest].unk00) {
            return keyBest;
        }
    }
    return -1;
}
#endif

s32 allocateSynthVoice(u8, u8, u16, u8);

struct UnkSynthVoice;

s32 stopVoiceByKey(u8 arg0) {
    s32 slot = allocateSynthVoice(arg0, 0xFF, 0xFFFF, 1);

    if (slot != -1) {
        D_main_8013D880[slot].unkB9 = 1;
        freeSynthVoiceFromActiveList((struct UnkSynthVoice *)&D_main_8013D880[slot]);
        D_main_8013D880[slot].unk64 = -1;
        if (isAudioSlotActive(slot)) {
            stopVoiceMarkRetrigger(slot);
        }
        D_main_8013D880[slot].unk00 = 0;
        D_main_8013D880[slot].unk2E = 0;
    }
    return slot;
}

struct UnkVoiceSlotRecord {
    u8 unk000;
    u8 pad001[0x17B];
};

extern struct UnkVoiceSlotRecord D_main_bss_8013D939[];

void silenceVoiceSlot(s32 arg0) {
    if (arg0 != -1) {
        if (isAudioSlotActive(arg0)) {
            stopVoiceMarkRetrigger(arg0);
        }
        D_main_bss_8013D939[arg0].unk000 = 0;
    }
}

struct UnkGlideVoice {
    u8 pad00[0x24];
    u32 unk24;
    u8 pad28[0x48];
    u32 unk70;
    u8 pad74[0x20];
    u32 unk94;
    u32 unk98;
    u32 unk9C;
};

extern s32 D_main_bss_8013ACC8;

static inline u32 computeVoiceGlidePitchInline(struct UnkGlideVoice *arg0) {
    u32 pos;
    u32 end;
    u32 t;

    if (arg0->unk24 & 0x800) {
        pos = arg0->unk94;
        end = arg0->unk98;
        if (pos < end) {
            t = (pos << 8) / (end >> 8);
            arg0->unk94 = pos + D_main_bss_8013ACC8;
            return t * (arg0->unk70 >> 16) + (0x10000 - t) * (arg0->unk9C >> 16);
        }
    }
    return arg0->unk70;
}

u32 computeVoiceGlidePitch(struct UnkGlideVoice *arg0) {
    return computeVoiceGlidePitchInline(arg0);
}

u16 queryVoicePlayPositionByHandle(s32 arg0) {
    s32 slot = resolveVoiceSlotInline(arg0);

    if (slot != -1) {
        if (D_main_bss_8013D8E4[slot & 0xFF].unk00 == slot) {
            if (!(D_main_bss_8013D8A4[slot & 0xFF].unk00 & 2)) {
                return D_main_bss_8013D93E[slot & 0xFF].unk00;
            }
        }
        return 0;
    }
    return 0;
}

extern struct UnkPoolByte D_main_bss_8013D8CE[]; /* +0x4E */
extern struct UnkPoolHalf D_main_bss_8013D8D4[]; /* +0x54 */
extern struct UnkPoolByte D_main_bss_8013D8D5[]; /* +0x55 */
extern struct UnkPoolWord D_main_bss_8013D8E0[]; /* +0x60 */
extern struct UnkPoolWord D_main_bss_8013D8F0[]; /* +0x70 */
extern struct UnkPoolWord D_main_bss_8013D894[]; /* +0x14 */
extern struct UnkPoolWord D_main_bss_8013D914[]; /* +0x94 */
extern struct UnkPoolWord D_main_bss_8013D91C[]; /* +0x9C */
extern struct UnkPoolByte D_main_bss_8013D93D[]; /* +0xBD */
s32 musyxComputeNotePlaybackRate(u8, s32);

/* Inline copy of allocVoiceHandleNode, which the original inlines here. */
static inline u32 allocVoiceHandleNodeInline(struct UnkVoicePoolEntry *arg0) {
    u32 handle;
    struct UnkVoiceListNode *node;
    struct UnkVoiceListNode *prev;
    struct UnkVoiceListNode *new;

    handle = nextVoiceHandle();
    prev = NULL;
    for (node = D_main_bss_8013AF00; node != NULL; node = node->next) {
        if (handle < node->handle) {
            break;
        }
        if (node->handle == handle) {
            handle = nextVoiceHandle();
        }
        prev = node;
    }
    new = D_main_bss_8013AF04;
    if (new == NULL) {
        return -1;
    }
    D_main_bss_8013AF04 = new->next;
    if (D_main_bss_8013AF04 != NULL) {
        D_main_bss_8013AF04->prev = NULL;
    }
    if (prev == NULL) {
        D_main_bss_8013AF00 = new;
    } else {
        prev->next = new;
    }
    new->prev = prev;
    new->next = node;
    if (node != NULL) {
        node->prev = new;
    }
    new->handle = handle;
    new->slot = arg0->unk64;
    arg0->unk18 = new;
    return handle;
}

/* Volatile aliases: needed to match, they keep the target order of accesses to neighbouring pool fields */
extern volatile struct UnkPoolByte D_main_bss_8013D8D5_v[] __asm__("D_main_bss_8013D8D5");
extern volatile struct UnkPoolHalf D_main_bss_8013D8D4_v[] __asm__("D_main_bss_8013D8D4");
extern volatile struct UnkPoolWord D_main_bss_8013D890_v[] __asm__("D_main_bss_8013D890");
extern volatile struct UnkPoolWord D_main_bss_8013D894_v[] __asm__("D_main_bss_8013D894");

s32 findActiveVoiceByKeyPair(u8 arg0, u8 arg1, u8 arg2) {
    s32 handle = -1;
    u32 i;
    struct UnkVoicePoolEntry *voice;
    s32 prev;
    u32 pitch;
    s32 oldKey;
    u32 flags;

    for (i = 0; i < D_main_bss_80141AD0; i++) {
        voice = &D_main_8013D880[i];
        if (D_main_bss_8013D8CE[i].unk00 != arg1) {
            continue;
        }
        if (D_main_bss_8013D8CF[i].unk00 != arg2) {
            continue;
        }
        flags = D_main_bss_8013D8A4[i].unk00;
        if (!(flags & 0x10)) {
            continue;
        }
        if (flags & 8) {
            if (!(flags & 0x4000000)) {
                continue;
            }
        }
        if (!isAudioSlotActive(i)) {
            continue;
        }
        pitch = computeVoiceGlidePitchInline((struct UnkGlideVoice *)voice);
        /* Needed to match: the loop depth weights the old key's references so local-alloc ranks it
           above the masked new key (old key v0, new key v1) */
        do { do { do { do { do { do {
            oldKey = D_main_bss_8013D8D4_v[i].unk00;
        } while (0); } while (0); } while (0); } while (0); } while (0); } while (0);
        D_main_bss_8013D8D4_v[i].unk00 = arg0;
        D_main_bss_8013D91C[i].unk00 = pitch;
        D_main_bss_8013D914[i].unk00 = 0;
        D_main_bss_8013D93D[i].unk00 = oldKey;
        D_main_bss_8013D8F0[i].unk00 = musyxComputeNotePlaybackRate(D_main_bss_8013D8D5_v[i].unk00, D_main_bss_8013D8E0[i].unk00) << 16;
        freeSynthVoiceFromActiveList((struct UnkSynthVoice *)&D_main_8013D880[i]);
        if (handle == -1) {
            D_main_bss_8013D890[i].unk00 = -1;
            D_main_bss_8013D894[i].unk00 = -1;
            handle = allocVoiceHandleNodeInline(&D_main_8013D880[i]);
        } else {
            D_main_bss_8013D890_v[prev & 0xFF].unk00 = D_main_bss_8013D8E4[i].unk00;
            D_main_bss_8013D894_v[i].unk00 = prev;
        }
        prev = D_main_bss_8013D8E4[i].unk00;
    }
    if (handle != -1) {
        if (D_main_bss_8013D8CF[i].unk00 != 0xFF) {
            D_main_bss_80142040[D_main_bss_8013D8CF[i].unk00][arg1] = arg0;
        } else {
            D_main_bss_8013C460[arg1] = arg0;
        }
    }
    return handle;
}

s32 findActiveVoiceByKeyPair(u8, u8, u8);

inline s32 findVoiceForNote(u8 arg0, u8 arg1, u8 arg2) {
    s32 voice;

    if (arg1 != 0xFF && getChannelByteParamAlt(arg1, arg2) != 0) {
        voice = findActiveVoiceByKeyPair(arg0 & 0x7F, arg1, arg2);
        if (voice != -1) {
            return voice;
        }
    }
    return -1;
}

extern struct UnkPoolWord D_main_bss_8013D884[]; /* +0x04 */
extern struct UnkPoolWord D_main_bss_8013D888[]; /* +0x08 */
extern struct UnkPoolHalf D_main_bss_8013D8AC[]; /* +0x2C */
extern struct UnkPoolWord D_main_bss_8013D8C0[]; /* +0x40 */
extern struct UnkPoolHalf D_main_bss_8013D8D2[]; /* +0x52 */
extern struct UnkPoolByte D_main_bss_8013D8D6[]; /* +0x56 */
extern struct UnkPoolByte D_main_bss_8013D8D7[]; /* +0x57 */
extern struct UnkPoolByte D_main_bss_8013D8D8[]; /* +0x58 */
extern struct UnkPoolByte D_main_bss_8013D8DA[]; /* +0x5A */
extern struct UnkPoolHalf D_main_bss_8013D8E8[]; /* +0x68 */
extern struct UnkPoolByte D_main_bss_8013D93B[]; /* +0xBB */
extern struct UnkPoolByte D_main_bss_8013D93C[]; /* +0xBC */
void resetChannelStateRecord(u8, u8);

s32 startNoteOnVoice(u32 arg0, u16 arg1, u8 arg2, u8 arg3, u8 arg4, u8 arg5, u8 arg6, u16 arg7, u16 arg8, u8 arg9, u8 arg10) {
    u8 prio = arg0 >> 8;
    u8 lo = arg0; /* needed to match: a u8 copy of arg0 is what lives across the first call */
    u32 id = arg0 >> 16;
    u8 note = arg2;
    u8 *table;
    s32 slot;

    table = factor5BucketedTableLookupValue(id);
    if (table != NULL) {
        slot = allocateSynthVoice(prio, lo, arg1, note >> 7);
        if (slot != -1) {
            freeSynthVoiceFromActiveList((struct UnkSynthVoice *)&D_main_8013D880[slot]);
            D_main_bss_8013D8A4[slot].unk00 = (D_main_bss_8013D8A4[slot].unk00 & 0x10) | 2;
            if (isAudioSlotActive(slot)) {
                D_main_bss_8013D8A4[slot].unk00 |= 1;
            }
            D_main_bss_8013D8C0[slot].unk00 = 0;
            if (arg2 & 0x80) {
                note = arg2 & 0x7F;
                D_main_bss_8013D8D0[slot].unk00 = 1;
                resetChannelStateRecord(slot, 0xFF);
                D_main_bss_8013D8D8[slot].unk00 = slot;
                D_main_bss_8013D8D9[slot].unk00 = 0xFF;
            } else {
                D_main_bss_8013D8D0[slot].unk00 = 0;
                D_main_bss_8013D8D8[slot].unk00 = arg5;
                D_main_bss_8013D8D9[slot].unk00 = arg6;
            }
            D_main_bss_8013D8AE[slot].unk00 = prio;
            D_main_bss_8013D8A8[slot].unk00 = 0xEA600000;
            D_main_bss_8013D8E8[slot].unk00 = id;
            D_main_bss_8013D936[slot].unk00 = arg1;
            D_main_bss_8013D8AC[slot].unk00 = 0x10;
            D_main_8013D880[slot].unk00 = (s32)table;
            D_main_bss_8013D884[slot].unk00 = (s32)(table + arg7 * 8);
            D_main_bss_8013D8D2[slot].unk00 = note;
            D_main_bss_8013D8D4[slot].unk00 = note;
            D_main_bss_8013D93C[slot].unk00 = 0;
            D_main_bss_8013D8D6[slot].unk00 = arg3;
            D_main_bss_8013D8D7[slot].unk00 = arg4;
            /* needed to match: written before D890 (the scheduler puts it after D888) */
            D_main_bss_8013D8DA[slot].unk00 = arg8;
            D_main_bss_8013D890[slot].unk00 = -1;
            D_main_bss_8013D894[slot].unk00 = -1;
            D_main_bss_8013D888[slot].unk00 = 0;
            D_main_bss_8013D93B[slot].unk00 = arg10;
            D_main_bss_8013D8E4[slot].unk00 = (id << 16) | (note << 8) | slot;
            if (arg9 != 0) {
                return allocVoiceHandleNodeInline(&D_main_8013D880[slot]);
            }
            return D_main_bss_8013D8E4[slot].unk00;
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

s32 applyNoteEventToGroup(u32 arg0, u16 arg1, u8 arg2, u8 arg3, u8 arg4, u8 arg5, u8 arg6, u16 arg7, u16 arg8, u8 arg9) {
    u16 count;
    struct UnkKeymapEntry *base;
    struct UnkKeymapEntry *entry;
    s32 i;
    u32 handle = -1;
    s32 prev;
    s32 next;
    s32 voice;
    s32 note;
    s32 pan;
    s32 prio;
    s32 t;
    u8 vol;
    u32 key;

    base = (struct UnkKeymapEntry *)factor5SortedTableLookupTaggedValue(arg0 >> 16, &count);
    if (base != NULL) {
        for (i = 0; i < count; i++) {
            entry = &base[i];
            if (entry->id != 0xFFFF && (arg2 & 0x7F) >= entry->lo && entry->hi >= (arg2 & 0x7F)) {
                note = (arg2 & 0x7F) + entry->transpose;
                note = (note < 0x80) ? ((note < 0) ? 0 : note) : 0x7F;
                voice = findVoiceForNote(note, arg5, arg6);
                if (voice != -1) {
                    return voice;
                }
                pan = 0x80;
                if (!(entry->pan & 0x80)) {
                    /* needed to match: the subtraction as its own statement, the clamp through t */
                    pan = entry->pan - 0x40;
                    pan = arg4 + pan;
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
                vol = (arg3 * entry->volume) / 127;
                /* needed to match: in one expression the arg0 byte is hoisted out of the loop */
                prio = (arg0 >> 8) & 0xFF;
                prio += entry->prio;
                prio = (prio < 0x100) ? ((prio < 0) ? 0 : prio) : 0xFF;
                /* needed to match: built in steps, or the ors are reassociated */
                key = arg0 & 0xFF;
                key |= prio << 8;
                key |= entry->id << 16;
                if (!(entry->id & 0xC000)) {
                    if (handle == -1) {
                        prev = startNoteOnVoice(key, arg1, note | (arg2 & 0x80), vol, pan, arg5, arg6, arg7, arg8, 0, arg9);
                        if (prev != -1) {
                            handle = allocVoiceHandleNodeInline(&D_main_8013D880[prev & 0xFF]);
                        }
                    } else {
                        next = startNoteOnVoice(key, arg1, note | (arg2 & 0x80), vol, pan, arg5, arg6, arg7, arg8, 0, arg9);
                        if (next != -1) {
                            /* volatile aliases keep these two stores in source order */
                            D_main_bss_8013D890_v[prev & 0xFF].unk00 = next;
                            D_main_bss_8013D894_v[next & 0xFF].unk00 = prev;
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

s32 dispatchSequencerNoteEvent(u32 key, u8 note, u8 vol, u8 pan, u8 midi, u8 midiSet, u16 arg6, u16 arg7, u8 arg8, s16 arg9) {
    u16 id = key >> 16;
    s32 prio;
    s32 voice;
    struct UnkKeymapNote *table;
    s32 n;
    s32 p;
    s32 idx;

    prio = ((key >> 8) & 0xFF) + arg9;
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
            voice = findVoiceForNote(note, midi, midiSet);
            if (voice != -1) {
                return voice;
            }
            return startNoteOnVoice(key, key >> 16, note, vol, pan, midi, midiSet, arg6, arg7, 1, arg8);
        case 0x4000:
            table = (struct UnkKeymapNote *)factor5SortedTableLookupValue(id);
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
                voice = findVoiceForNote(n, midi, midiSet);
                if (voice != -1) {
                    return voice;
                }
                return startNoteOnVoice(key, id, n | (note & 0x80), vol, pan, midi, midiSet, arg6, arg7, 1, arg8);
            }
            return applyNoteEventToGroup(key, id, n | (note & 0x80), vol, pan, midi, midiSet, arg6, arg7, arg8);
        case 0x8000:
            return applyNoteEventToGroup(key, key >> 16, note, vol, pan, midi, midiSet, arg6, arg7, arg8);
    }
    return -1;
}


inline s32 musyxNoteEventLockedDispatch(u16 key, u8 a, u8 b) {
    struct UnkSortedVoiceEntry *entry;
    s32 ret = -1;

    D_main_bss_8013AC90 = key;
    entry = binarySearchWithComparator(&D_main_bss_8013AC90, (u8 *)D_main_bss_8013CC80, D_main_bss_80140800, 12, (s32 (*)(void *, void *))cmpU16ByValue);
    if (entry != NULL) {
        if (a == 0xFF) {
            a = entry->unk6;
        }
        if (b == 0xFF) {
            b = entry->unk7;
        }
        ret = dispatchSequencerNoteEvent((entry->unk2 << 16) | (entry->unk5 << 8) | entry->unk4, entry->unk8 | 0x80, a, b, 0xFF, 0xFF, 0, 0xFF, entry->unk9, 0);
    }
    return ret;
}


s32 bsearchFactor5TableByU16Key(u16 arg0, u8 arg1, u8 arg2) {
    s32 result = -1;

    if (gMusyXActiveFlag != 0) {
        factor5MutexAcquire();
        result = musyxNoteEventLockedDispatch(arg0, arg1, arg2);
        factor5MutexRelease();
    }
    return result;
}

s32 validateVoiceHandle(s32 arg0) {
    if (resolveVoiceSlotInline(arg0) != -1) {
        return arg0;
    }
    return -1;
}

void musyxSetSequenceParamLocked(u16 arg0, u8 arg1) {
    struct UnkSortedVoiceEntry *entry;

    if (gMusyXActiveFlag != 0) {
        factor5MutexAcquire();
        entry = musyxSortedInsertByU16(arg0);
        if (entry != NULL) {
            if (arg1 != 0xFE) {
                entry->unk9 = arg1;
                setAudioFaderState(arg1, 3);
            } else {
                entry->unk9 = 0x1F;
            }
        }
        factor5MutexRelease();
    }
}

s32 musyxQuerySequenceLocked(s32 arg0, u8 arg1) {
    s32 result = -1;
    u32 idx;

    if (gMusyXActiveFlag != 0) {
        factor5MutexAcquire();
        arg0 = resolveVoiceSlotInline(arg0);
        while (arg0 != -1) {
            idx = arg0 & 0xFF;
            if (D_main_bss_8013D8E4[idx].unk00 != arg0) {
                break;
            }
            if (D_main_bss_8013D8A4[idx].unk00 & 2) {
                // Permuter fake match: the duplicated branch stops the loop-exit -1 being hoisted.
                if (D_main_bss_8013D8E4) {
                    setChannelNoteCellInline(0x40, idx, D_main_bss_8013D8D9[idx].unk00, arg1);
                } else {
                    setChannelNoteCellInline(0x40, idx, D_main_bss_8013D8D9[idx].unk00, arg1);
                }
            } else {
                setChannelNoteCellInline(0x40, idx, D_main_bss_8013D8CF[idx].unk00, arg1);
            }
            result = 0;
            arg0 = D_main_bss_8013D890[idx].unk00;
        }
        factor5MutexRelease();
    }
    return result;
}

s32 setVoiceParamByHandle(s32 arg0, u8 arg1) {
    s32 ret = -1;
    s32 slot = resolveVoiceSlotInline(arg0);
    u32 idx;

    while (slot != -1) {
        idx = slot & 0xFF;
        if (D_main_bss_8013D8E4[idx].unk00 != slot) {
            break;
        }
        if (D_main_bss_8013D8A4[idx].unk00 & 2) {
            setChannelNoteCellInline(10, idx, D_main_bss_8013D8D9[idx].unk00, arg1);
        } else {
            setChannelNoteCellInline(10, idx, D_main_bss_8013D8CF[idx].unk00, arg1);
        }
        ret = 0;
        slot = D_main_bss_8013D890[idx].unk00;
    }
    return ret;
}

s32 setVoiceParamByHandleLocked(s32 arg0, u8 arg1) {
    s32 var_s0;

    var_s0 = -1;
    if (gMusyXActiveFlag != 0) {
        factor5MutexAcquire();
        var_s0 = setVoiceParamByHandle(arg0, arg1);
        factor5MutexRelease();
    }
    return var_s0;
}

s32 applyVoiceCmdByHandle(s32 arg0, u8 arg1) {
    s32 ret = -1;
    s32 slot = resolveVoiceSlotInline(arg0);
    u32 idx;

    while (slot != -1) {
        idx = slot & 0xFF;
        if (D_main_bss_8013D8E4[idx].unk00 != slot) {
            break;
        }
        if (D_main_bss_8013D8A4[idx].unk00 & 2) {
            setChannelNoteCellInline(0x83, idx, D_main_bss_8013D8D9[idx].unk00, arg1);
        } else {
            setChannelNoteCellInline(0x83, idx, D_main_bss_8013D8CF[idx].unk00, arg1);
        }
        ret = 0;
        slot = D_main_bss_8013D890[idx].unk00;
    }
    return ret;
}

s32 applyVoiceCmdByHandleLocked(s32 arg0, u8 arg1) {
    s32 var_s0;

    var_s0 = -1;
    if (gMusyXActiveFlag != 0) {
        factor5MutexAcquire();
        var_s0 = applyVoiceCmdByHandle(arg0, arg1);
        factor5MutexRelease();
    }
    return var_s0;
}

s32 spreadVoiceKeyTransposeAcrossChain(u32 arg0, u16 arg1) {
    u32 idx;
    s32 ret = -1;
    s32 slot = resolveVoiceSlotInline(arg0);

    while (slot != -1) {
        idx = slot & 0xFF;
        if (D_main_bss_8013D8E4[idx].unk00 != slot) {
            break;
        }
        if (D_main_bss_8013D8A4[idx].unk00 & 2) {
            setChannelNoteCellInline(0x84, idx, D_main_bss_8013D8D9[idx].unk00, arg1 >> 7);
            setChannelNoteCellInline(0x85, idx, D_main_bss_8013D8D9[idx].unk00, arg1 & 0x7F);
        } else {
            setChannelNoteCellInline(0x84, idx, D_main_bss_8013D8CF[idx].unk00, arg1 >> 7);
            setChannelNoteCellInline(0x85, idx, D_main_bss_8013D8CF[idx].unk00, arg1 & 0x7F);
        }
        ret = 0;
        slot = D_main_bss_8013D890[idx].unk00;
    }
    return ret;
}


s32 spreadVoiceKeyTransposeLocked(u32 arg0, u16 arg1) {
    s32 result = -1;

    if (gMusyXActiveFlag != 0) {
        factor5MutexAcquire();
        result = spreadVoiceKeyTransposeAcrossChain(arg0, arg1);
        factor5MutexRelease();
    }
    return result;
}

s32 spreadVoicePanVolumeAcrossChain(u32 arg0, u16 arg1) {
    u32 idx;
    s32 ret = -1;
    s32 slot = resolveVoiceSlotInline(arg0);

    while (slot != -1) {
        idx = slot & 0xFF;
        if (D_main_bss_8013D8E4[idx].unk00 != slot) {
            break;
        }
        if (D_main_bss_8013D8A4[idx].unk00 & 2) {
            setChannelNoteCellInline(0x80, idx, D_main_bss_8013D8D9[idx].unk00, arg1 >> 7);
            setChannelNoteCellInline(0x81, idx, D_main_bss_8013D8D9[idx].unk00, arg1 & 0x7F);
        } else {
            setChannelNoteCellInline(0x80, idx, D_main_bss_8013D8CF[idx].unk00, arg1 >> 7);
            setChannelNoteCellInline(0x81, idx, D_main_bss_8013D8CF[idx].unk00, arg1 & 0x7F);
        }
        ret = 0;
        slot = D_main_bss_8013D890[idx].unk00;
    }
    return ret;
}

s32 safeLookup3DSoundEntry(s32 arg0, u16 arg1) {
    s32 var_s0;

    var_s0 = -1;
    if (gMusyXActiveFlag != 0) {
        factor5MutexAcquire();
        var_s0 = spreadVoicePanVolumeAcrossChain(arg0, arg1);
        factor5MutexRelease();
    }
    return var_s0;
}

s32 spreadVoiceParamPairLocked(s32 arg0, u8 arg1) {
    s32 result = -1;
    u32 idx;

    if (gMusyXActiveFlag != 0) {
        factor5MutexAcquire();
        arg0 = resolveVoiceSlotInline(arg0);
        while (arg0 != -1) {
            idx = arg0 & 0xFF;
            if (D_main_bss_8013D8E4[idx].unk00 != arg0) {
                break;
            }
            if (D_main_bss_8013D8A4[idx].unk00 & 2) {
                setChannelNoteCellInline(1, idx, D_main_bss_8013D8D9[idx].unk00, arg1);
                setChannelNoteCellInline(0x21, idx, D_main_bss_8013D8D9[idx].unk00, 0);
            } else {
                setChannelNoteCellInline(1, idx, D_main_bss_8013D8CF[idx].unk00, arg1);
                setChannelNoteCellInline(0x21, idx, D_main_bss_8013D8CF[idx].unk00, 0);
            }
            result = 0;
            arg0 = D_main_bss_8013D890[idx].unk00;
        }
        factor5MutexRelease();
    }
    return result;
}

s32 spreadVoiceByteParamAcrossChain(u32 arg0, u8 arg1) {
    s32 ret = -1;
    s32 slot = resolveVoiceSlotInline(arg0);
    u32 idx;

    while (slot != -1) {
        idx = slot & 0xFF;
        if (D_main_bss_8013D8E4[idx].unk00 != slot) {
            break;
        }
        if (D_main_bss_8013D8A4[idx].unk00 & 2) {
            setChannelNoteCellInline(7, idx, D_main_bss_8013D8D9[idx].unk00, arg1);
        } else {
            setChannelNoteCellInline(7, idx, D_main_bss_8013D8CF[idx].unk00, arg1);
        }
        ret = 0;
        slot = D_main_bss_8013D890[idx].unk00;
    }
    return ret;
}


s32 spreadVoiceByteParamLocked(u32 arg0, u8 arg1) {
    s32 result = -1;

    if (gMusyXActiveFlag != 0) {
        factor5MutexAcquire();
        result = spreadVoiceByteParamAcrossChain(arg0, arg1);
        factor5MutexRelease();
    }
    return result;
}

s32 spreadVoiceParamLockedVariant(s32 arg0, u8 arg1) {
    s32 result = -1;
    u32 idx;

    if (gMusyXActiveFlag != 0) {
        factor5MutexAcquire();
        arg0 = resolveVoiceSlotInline(arg0);
        while (arg0 != -1) {
            idx = arg0 & 0xFF;
            if (D_main_bss_8013D8E4[idx].unk00 != arg0) {
                break;
            }
            if (D_main_bss_8013D8A4[idx].unk00 & 2) {
                // Permuter fake match: the duplicated branch stops the loop-exit -1 being hoisted.
                if (D_main_bss_8013D8A4) {
                    setChannelNoteCellInline(0x5B, idx, D_main_bss_8013D8D9[idx].unk00, arg1);
                } else {
                    setChannelNoteCellInline(0x5B, idx, D_main_bss_8013D8D9[idx].unk00, arg1);
                }
            } else {
                setChannelNoteCellInline(0x5B, idx, D_main_bss_8013D8CF[idx].unk00, arg1);
            }
            result = 0;
            arg0 = D_main_bss_8013D890[idx].unk00;
        }
        factor5MutexRelease();
    }
    return result;
}

s32 flagVoiceChainForStop(u32 arg0) {
    s32 ret = -1;
    s32 slot;

    if (gMusyXActiveFlag != 0) {
        slot = resolveVoiceSlotInline(arg0);
        if (slot != -1) {
            do {
                if (D_main_bss_8013D8E4[slot & 0xFF].unk00 == slot) {
                    D_main_bss_8013D8A4[slot & 0xFF].unk00 |= 8;
                    ret = 0;
                }
                slot = D_main_bss_8013D890[slot & 0xFF].unk00;
            } while (slot != -1);
        }
    }
    return ret;
}

s32 stopVoiceByHandleLocked(u32 arg0) {
    s32 var_s0;

    var_s0 = -1;
    if (gMusyXActiveFlag != 0) {
        factor5MutexAcquire();
        var_s0 = flagVoiceChainForStop(arg0);
        factor5MutexRelease();
    }
    return var_s0;
}

void shiftChannelStreamLeft8(u32 *arg0) {
    *arg0 <<= 8;
}

void computeChannelTempoStepFromTable(u32 *arg0, struct UnkTickVoice *arg1) {
    *arg0 = *arg0 * 32000 / getTrackVoiceTickBudget(arg1) << 3;
}

struct UnkSoundMacroVoice;

struct UnkWaitVoice {
    u8 pad00[0x24];
    u32 unk24;
    u8 pad28[0x18];
    u32 unk40;
    u8 pad44[0xB];
    u8 unk4F;
    u8 pad50[0x17];
    u8 unk67;
};

static inline void scaleWaitTimeToTicks(struct UnkWaitVoice *arg0, u32 *time) {
    *time = (*time * 32000 / getTrackVoiceTickBudget((struct UnkTickVoice *)arg0)) << 3;
}

s32 computeChannelWaitDuration(struct UnkSoundMacroVoice *arg0, u8 *arg1) {
    struct UnkWaitVoice *voice = (struct UnkWaitVoice *)arg0;
    u32 seed;

    if ((*(u32 *)arg1 >> 8) & 1) {
        if (!(voice->unk24 & 0x30)) {
            return 0;
        }
        voice->unk24 |= 4;
    } else {
        voice->unk24 &= ~4;
    }
    if (arg1[0] & 1) {
        if (!(voice->unk24 & 0x20) && !(isAudioSlotActive(voice->unk67) & 0xFF)) {
            return 0;
        }
        voice->unk24 |= 0x80000;
    } else {
        voice->unk24 &= ~0x80000;
    }
    if (*(u16 *)arg1 & 1) {
        seed = D_main_800A0F54 * 0xA8351D63;
        voice->unk40 = (u16)(seed >> 6) % *(u16 *)(arg1 + 4);
        D_main_800A0F54 = seed;
    } else {
        voice->unk40 = *(u16 *)(arg1 + 4);
    }
    if (voice->unk40 != 0xFFFF) {
        if ((*(u32 *)(arg1 + 4) >> 8) & 1) {
            voice->unk40 <<= 8;
        } else {
            scaleWaitTimeToTicks(voice, &voice->unk40);
        }
    }
    return voice->unk40 != 0;
}


/* The wait op without the byte mask of its return value; tickAudioChannel uses the wait result as is. */
static inline s32 waitTicksInline(struct UnkSoundMacroVoice *arg0, u8 *arg1) {
    arg1[5] = 1;
    return computeChannelWaitDuration(arg0, arg1);
}

s32 soundMacroOpWaitTicks(struct UnkSoundMacroVoice *arg0, u8 *arg1) {
    return waitTicksInline(arg0, arg1) & 0xFF;
}

struct UnkSynthVoice {
    s32 unk00;
    s32 unk04;
    s32 unk08;
    s32 unk0C;
    u8 pad10[0xC];
    u8 *unk1C;
    u8 *unk20;
    u32 unk24;
    s32 unk28;
    u16 unk2C;
    u8 unk2E;
    u8 pad2F[1];
    u16 unk30;
    u8 pad32[0x1C];
    u8 unk4E;
    u8 pad4F[5];
    u16 unk54;
    u8 pad56[0xE];
    s32 unk64;
    u8 pad68[8];
    s32 unk70;
};


inline s32 soundMacroOpStopVoice(struct UnkSynthVoice *arg0) {
    arg0->unk00 = 0;
    arg0->unk2E = 0;
    freeSynthVoiceFromActiveList(arg0);
    arg0->unk64 = -1;
    return 1;
}

inline s32 soundMacroOpReturnFromGosub(struct UnkSynthVoice *arg0, u8 *arg1) {
    if (arg1[2] == 0 || arg0->unk08 == 0) {
        arg0->unk00 = 0;
        arg0->unk2E = 0;
        freeSynthVoiceFromActiveList(arg0);
        arg0->unk64 = -1;
        return 1;
    }
    arg0->unk00 = arg0->unk08;
    arg0->unk04 = arg0->unk0C;
    return 0;
}

static inline void jumpToMacroTable(struct UnkSynthVoice *arg0, u8 *arg1, u32 word) {
    u8 *table;

    table = factor5BucketedTableLookupValue(word >> 16);
    if (table != NULL) {
        arg0->unk00 = (s32)table;
        arg0->unk04 = (s32)(table + *(u16 *)(arg1 + 6) * 8);
    }
}

// One 8-byte sound macro step, read as two words: para[0] holds the target macro id in its top halfword and
// the comparison level in byte 2; the low halfword of para[1] is the step index inside the target macro.
typedef struct MacroStep {
    u32 para[2];
} MacroStep;

// Jump to step (u16)para[1] of macro para[0] >> 16, if that macro is loaded.
static inline void macroGotoStep(struct UnkSynthVoice *voice, MacroStep *step) {
    MacroStep *macro;

    if ((macro = (MacroStep *)factor5BucketedTableLookupValue((u16)(step->para[0] >> 16))) != NULL) {
        voice->unk00 = (s32)macro;
        voice->unk04 = (s32)(macro + (u16)step->para[1]);
    }
}

inline s32 soundMacroOpGosubLoopCounterFiftyFour(struct UnkSynthVoice *voice, MacroStep *step) {
    if (voice->unk54 >= (u8)(step->para[0] >> 8)) {
        macroGotoStep(voice, step);
    }
    return 0;
}

inline s32 soundMacroOpGosubLoopCounterThirty(struct UnkSynthVoice *voice, MacroStep *step) {
    if (voice->unk30 >= (u8)(step->para[0] >> 8)) {
        macroGotoStep(voice, step);
    }
    return 0;
}

inline s32 soundMacroOpGosubModulatorLoop(struct UnkSynthVoice *arg0, u8 *arg1) {
    MacroStep *step = (MacroStep *)arg1;
    u32 word;

    if (arg0->unk4E != 0xFF) {
        u8 level = (u32)evaluateVoiceModulatorRecord((u8 *)arg0, (u8 *)arg0 + 0x11A) >> 7;

        word = step->para[0];
        if (level >= (u8)(step->para[0] >> 8)) {
            jumpToMacroTable(arg0, arg1, word);
        }
    }
    return 0;
}

inline s32 soundMacroOpGosubRandomLoop(struct UnkSynthVoice *voice, MacroStep *step) {
    if (voice->unk4E != 0xFF) {
        if ((inlinedRand() & 0xFF) >= (u8)(step->para[0] >> 8)) {
            macroGotoStep(voice, step);
        }
    }
    return 0;
}

inline s32 soundMacroOpGosub(struct UnkSynthVoice *arg0, u16 *arg1) {
    u8 *table = factor5BucketedTableLookupValue(arg1[0]);

    if (table != NULL) {
        arg0->unk08 = arg0->unk00;
        arg0->unk0C = arg0->unk04;
        arg0->unk00 = (s32)table;
        arg0->unk04 = (s32)(table + arg1[3] * 8);
        return 0;
    }
    arg0->unk00 = 0;
    arg0->unk2E = 0;
    freeSynthVoiceFromActiveList(arg0);
    arg0->unk64 = -1;
    return 1;
}

inline s32 soundMacroOpGosubAltReturnFrame(struct UnkSynthVoice *arg0, u16 *arg1) {
    u8 *table = factor5BucketedTableLookupValue(arg1[0]);

    if (table != NULL) {
        arg0->unk1C = table;
        arg0->unk20 = table + arg1[3] * 8;
    }
    return 0;
}

inline s32 clearChannelFieldsAt1Cand20(struct UnkSynthVoice *arg0) {
    arg0->unk20 = NULL;
    arg0->unk1C = NULL;
    return 0;
}

struct UnkLoopVoice {
    s32 unk00;
    s32 unk04;
    u8 pad08[0x1C];
    u32 unk24;
    u8 pad28[0x44];
    u16 unk6C;
};

inline s32 soundMacroOpLoopRandomCount(struct UnkLoopVoice *arg0, u8 *arg1) {
    u32 seed;
    u16 count;

    if (arg0->unk6C == 0) {
        if (*(u16 *)arg1 & 1) {
            seed = D_main_800A0F54 * 0xA8351D63;
            count = (u16)(seed >> 6) % *(u16 *)(arg1 + 4);
            D_main_800A0F54 = seed;
            arg0->unk6C = count;
        } else {
            arg0->unk6C = *(u16 *)(arg1 + 4);
        }
        if (arg0->unk6C == 0xFFFF) {
            goto loop;
        }
        arg0->unk6C++;
    }
    if (--arg0->unk6C == 0) {
        goto end;
    }
loop:
    if ((*(u32 *)arg1 >> 8) & 1) {
        if (!(arg0->unk24 & 0x4000000)) {
            if (arg0->unk24 & 8) {
                arg0->unk6C = 0;
                return 0;
            }
        }
    }
    arg0->unk04 = arg0->unk00 + *(u16 *)(arg1 + 6) * 8;
end:
    return 0;
}

struct UnkKeyOnVoice {
    u8 pad00[0x10];
    s32 unk10;
    u8 pad14[0x1B];
    u8 unk2F;
    u8 pad30;
    u8 unk31;
    u8 pad32[7];
    u8 unk39;
    u8 pad3A[0x14];
    u8 unk4E;
    u8 unk4F;
    u8 unk50;
    u8 pad51;
    u16 unk52;
    u8 pad54[0x10];
    s32 unk64;
    u8 pad68[0x4E];
    u16 unkB6;
    u8 padB8[2];
    u8 unkBA;
};


s32 soundMacroOpKeyOnNote(struct UnkKeyOnVoice *arg0, u8 *arg1) {
    u32 word = *(u32 *)arg1;
    s32 note = arg0->unk52 + (s8)(word >> 8);
    u32 key = ((word >> 16) << 16) | (arg1[5] << 8) | arg1[6];
    s32 value;
    s32 slot;
    s32 pad[2];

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
    if (arg0->unk50 != 0) {
        note |= 0x80;
    }
    slot = startNoteOnVoice(key, arg0->unkB6, note, arg0->unk31, arg0->unk39, arg0->unk4E, arg0->unk4F, *(u16 *)(arg1 + 6), arg0->unk2F, 0, arg0->unkBA);
    arg0->unk10 = slot;
    D_main_8013D880[slot & 0xFF].unk14 = arg0->unk64;
    return 0;
}

extern u8 D_main_bss_80141AD0;

static inline void flagVoiceForStop(s32 slot) {
    if (gMusyXActiveFlag != 0) {
        if (slot != -1) {
            if (D_main_bss_8013D8E4[slot & 0xFF].unk00 == slot) {
                D_main_bss_8013D8A4[slot & 0xFF].unk00 |= 8;
            }
        }
    }
}

inline s32 soundMacroOpKeyOffByNote(struct UnkKeyOnVoice *arg0, MacroStep *arg1) {
    u32 key;
    u32 i;

    key = arg0->unk52 + ((u8)(arg1->para[0] >> 8) << 8) | ((u16)(arg1->para[0] >> 16) << 16);
    for (i = 0; i < D_main_bss_80141AD0; i++) {
        if (D_main_bss_8013D8E4[i].unk00 == (key | i)) {
            flagVoiceForStop(D_main_bss_8013D8E4[i].unk00);
        }
    }
    return 0;
}

inline s32 soundMacroOpAddPitchBend(struct UnkSynthVoice *arg0, s16 *arg1) {
    s32 bend = ((u32)arg0->unk28 >> 16) + arg1[0];

    if (bend < 0) {
        arg0->unk28 = 0;
    } else if (bend > 0xFFFF) {
        arg0->unk28 = 0xFFFF0000;
    } else {
        arg0->unk28 = bend << 16;
    }
    return 0;
}

inline s32 setChannelProgHalfwordAt28(struct UnkSynthVoice *arg0, u16 *arg1) {
    arg0->unk28 = arg1[0] << 16;
    return 0;
}

inline s32 soundMacroOpSetPitchBendGlide(struct UnkSynthVoice *arg0, u32 *arg1) {
    if (arg1[1] != 0) {
        arg0->unk2C = ((u32)arg0->unk28 >> 8) / arg1[1];
    } else {
        arg0->unk2C = 0;
    }
    return 0;
}

inline s32 soundMacroOpAddKeyByte(struct UnkSynthVoice *arg0, u16 *arg1) {
    u16 add = arg1[0];
    s16 key = arg0->unk2E + add;

    if (key < 0) {
        arg0->unk2E = 0;
    } else if (key > 0xFF) {
        arg0->unk2E = 0xFF;
    } else {
        arg0->unk2E = key;
    }
    return 0;
}

inline s32 setChannelProgByteAt2E(struct UnkSynthVoice *arg0, u32 *arg1) {
    arg0->unk2E = arg1[0] >> 8;
    return 0;
}

extern u8 D_main_bss_80148C58[16];

inline s32 soundMacroOpStoreGlobalRegister(void *arg0, u8 *arg1) {
    MacroStep *step = (MacroStep *)arg1;

    D_main_bss_80148C58[(u8)(step->para[0] >> 8)] = step->para[0] >> 16;
    return 0;
}

struct UnkSoundMacroVoice {
    u8 unk00[0x24];
    u32 unk24;
    u8 unk28[0x3F];
    u8 unk67;
    u8 unk68[6];
    u8 unk6E;
    u8 unk6F;
};

inline s32 setChannelKeyOffsetAt6E(struct UnkSoundMacroVoice *arg0, u32 *arg1) {
    arg0->unk6E = arg1[0] >> 16;
    arg0->unk6F = arg1[0] >> 8;
    return 0;
}

s32 soundMacroOpPortamentoStartWait(struct UnkSynthVoice *arg0, u8 *arg1) {
    arg0->unk70 <<= 16;
    *(s32 *)arg1 = 4;
    return computeChannelWaitDuration((struct UnkSoundMacroVoice *)arg0, arg1) & 0xFF;
}

struct UnkSweepVoice {
    u8 pad00[0x52];
    u16 unk52;
    u16 unk54;
    u8 pad56[0xA];
    s32 unk60;
    u8 pad64[0xC];
    s32 unk70;
    u8 pad74[0x48];
    s8 unkBC;
    u8 unkBD;
};

u16 scaleFixedPointByRatioA(u16);
u16 scaleFixedPointByRatioB(u16);

inline s32 computeChannelPitchSweepStep(struct UnkSweepVoice *arg0) {
    if (arg0->unkBC != 0) {
        if (arg0->unkBC > 0) {
            return (scaleFixedPointByRatioA(arg0->unk70) - arg0->unk70) * arg0->unkBC / 100;
        } else {
            return (arg0->unk70 - scaleFixedPointByRatioB(arg0->unk70)) * arg0->unkBC / 100;
        }
    }
    return 0;
}

s32 musyxComputeNotePlaybackRate(u8, s32);

s32 soundMacroOpStartNoteAbsoluteSweep(struct UnkSweepVoice *arg0, u8 *arg1) {
    u8 note = arg1[2];

    arg0->unk54 = note;
    arg0->unk70 = (u16)musyxComputeNotePlaybackRate(note, arg0->unk60);
    arg0->unkBC = *(u16 *)arg1;
    arg0->unk70 = (arg0->unk70 + computeChannelPitchSweepStep(arg0)) << 16;
    *(s32 *)arg1 = 4;
    return computeChannelWaitDuration((struct UnkSoundMacroVoice *)arg0, arg1) & 0xFF;
}

s32 soundMacroOpStartNoteRelativeSweep(struct UnkSweepVoice *arg0, u8 *arg1) {
    u32 word = *(u32 *)arg1;
    u16 base;

    if ((word >> 24) == 0) {
        base = arg0->unk54;
    } else {
        base = arg0->unk52;
    }
    base += (u8)(word >> 8);
    arg0->unk54 = base;
    arg0->unk70 = (u16)musyxComputeNotePlaybackRate(((u8 *)&arg0->unk54)[1], arg0->unk60);
    arg0->unkBC = *(u16 *)arg1;
    arg0->unk70 = (arg0->unk70 + computeChannelPitchSweepStep(arg0)) << 16;
    *(s32 *)arg1 = 4;
    return computeChannelWaitDuration((struct UnkSoundMacroVoice *)arg0, arg1) & 0xFF;
}

s32 soundMacroOpStartNoteTransposedSweep(struct UnkSweepVoice *arg0, u8 *arg1) {
    s32 note = arg0->unkBD + arg1[2];

    arg0->unk54 = note;
    arg0->unk70 = (u16)musyxComputeNotePlaybackRate(note, arg0->unk60);
    arg0->unkBC = *(u16 *)arg1;
    arg0->unk70 = (arg0->unk70 + computeChannelPitchSweepStep(arg0)) << 16;
    *(s32 *)arg1 = 4;
    return computeChannelWaitDuration((struct UnkSoundMacroVoice *)arg0, arg1) & 0xFF;
}

/* Fields of one static sample record; boxed in structs so accesses behave like the original struct members. */
struct UnkWordBox {
    u32 v;
};

struct UnkByteBox {
    u8 v;
};

extern struct UnkWordBox D_main_bss_8013ACA0;
extern struct UnkWordBox D_main_bss_8013ACA4;
extern struct UnkWordBox D_main_bss_8013ACA8;
extern struct UnkWordBox D_main_bss_8013ACAC;
extern struct UnkWordBox D_main_bss_8013ACB0;
extern struct UnkWordBox D_main_bss_8013ACB4;
extern struct UnkByteBox D_main_bss_8013ACB8;

struct UnkSampleVoice {
    u8 pad00[0x24];
    u32 unk24;
    u8 pad28[8];
    u16 unk30;
    u8 pad32[0x2A];
    s32 unk5C;
    s32 unk60;
    u8 pad64[3];
    u8 unk67;
    u8 pad68[0x34];
    s32 unk9C;
    u8 padA0[0x1D];
    u8 unkBD;
};

static inline s32 lookupSampleRecordInline(u16 arg0) {
    struct UnkWidePairEntry *entry;
    struct UnkWidePairSource *src;

    D_main_bss_8013AC48 = arg0;
    entry = binarySearchWithComparator(D_main_bss_8013AC40, (u8 *)D_main_bss_8013B048, D_main_bss_8013C44C, 12, (s32 (*)(void *, void *))compareHalfwordAtOffset8);
    D_main_bss_8013AC4C = entry;
    if (entry == NULL) {
        goto fail;
    } else {
        src = entry->unk0;
        D_main_bss_8013ACA0.v = src->unk0;
        D_main_bss_8013ACA4.v = entry->unk4;
        D_main_bss_8013ACA8.v = 0;
        D_main_bss_8013ACB0.v = src->unk8;
        D_main_bss_8013ACAC.v = src->unk4 & 0xFFFFFF;
        D_main_bss_8013AC50 = src;
        D_main_bss_8013ACB4.v = src->unkC;
        D_main_bss_8013ACB8.v = ((u8 *)src)[4];
    }
    return 0;
fail:
    return -1;
}

/* Scalar view of D_main_bss_8013ACA0: needed to match, the call argument must not alias the voice stores (and must not be CSEd into s0). */
extern u32 D_main_bss_8013ACA0_u __asm__("D_main_bss_8013ACA0");

s32 soundMacroOpPlaySampleKeymap(struct UnkSampleVoice *arg0, u8 *arg1) {
    s32 flag;
    u8 slot;

    if (lookupSampleRecordInline(*(u32 *)arg1 >> 8) == 0) {
        if (arg1[0] == 0) {
            D_main_bss_8013ACA8.v = *(u32 *)(arg1 + 4);
        } else {
            D_main_bss_8013ACA8.v = ((0x7F - arg0->unk30) * *(u32 *)(arg1 + 4)) / 127;
        }
        if (D_main_bss_8013ACA8.v >= D_main_bss_8013ACAC.v) {
            D_main_bss_8013ACA8.v = D_main_bss_8013ACAC.v - 1;
        }
        slot = arg0->unk67;
        // needed to match: two calls (merged by cross-jumping) give the target's branchy third argument
        if (!(arg0->unk24 & 0x200)) {
            musyxInitVoiceFromSample(slot, (u8 *)&D_main_bss_8013ACA8 - 8, 1);
        } else {
            musyxInitVoiceFromSample(slot, (u8 *)&D_main_bss_8013ACA8 - 8, 0);
        }
        arg0->unk9C = musyxComputeNotePlaybackRate(arg0->unkBD, D_main_bss_8013ACA0_u) << 16;
        arg0->unk60 = D_main_bss_8013ACA0.v;
        arg0->unk5C = D_main_bss_8013ACA4.v;
        arg0->unk24 |= 0x20;
        flag = arg0->unk24 & 0x100;
        if (!flag) {
            ((struct UnkSweepVoice *)arg0)->unk70 = (u16)musyxComputeNotePlaybackRate(((u8 *)&((struct UnkSweepVoice *)arg0)->unk54)[1], ((struct UnkSweepVoice *)arg0)->unk60);
            ((struct UnkSweepVoice *)arg0)->unk70 = (((struct UnkSweepVoice *)arg0)->unk70 + computeChannelPitchSweepStep((struct UnkSweepVoice *)arg0)) << 16;
            *(s32 *)arg1 = 4;
            return computeChannelWaitDuration((struct UnkSoundMacroVoice *)arg0, arg1) & 0xFF;
        }
    }
    return 0;
}

void musyxStartVoiceRelease(u8, s32);

inline s32 soundMacroOpKeyOff(struct UnkSoundMacroVoice *arg0) {
    musyxStartVoiceRelease(arg0->unk67, 1);
    return 0;
}

inline s32 setChannelFlag24Bit80(struct UnkSynthVoice *arg0) {
    arg0->unk24 |= 0x80;
    return 0;
}

struct UnkMacroVoice {
    u8 pad00[0x24];
    u32 unk24;
    u8 pad28[8];
    u32 unk30;
    u8 pad34[0x1B];
    u8 unk4F;
    u8 pad50[0x24];
    u32 unk74;
    u32 unk78;
    u8 pad7C[4];
    u8 unk80;
    u8 unk81;
    u8 pad82[0xA];
    s32 unk8C;
    u32 unk90;
    u8 pad94[0x1C];
    u32 unkB0;
};

static inline void scaleMacroTimeToTicks(struct UnkMacroVoice *arg0, u32 *time) {
    *time = (*time * 32000 / getTrackVoiceTickBudget((struct UnkTickVoice *)arg0)) << 3;
}

s32 soundMacroOpSetPanSweep(struct UnkMacroVoice *arg0, u8 *arg1) {
    u32 time;
    u32 flag;
    u32 word;
    s8 depth;

    if (arg1[0] & 3) {
        arg0->unk24 |= 0x4000;
    } else {
        arg0->unk24 &= ~0x4000;
    }
    flag = *(u32 *)(arg1 + 4);
    time = *(u16 *)(arg1 + 4);
    if ((flag >> 8) & 1) {
        time <<= 8;
    } else {
        scaleMacroTimeToTicks(arg0, &time);
    }
    if (time != 0) {
        arg0->unk78 = time;
        arg0->unk24 |= 0x2000;
        word = *(u32 *)arg1;
        arg0->unk81 = word >> 16;
        depth = word >> 8;
        if (depth < 0) {
            arg0->unk80 = -depth;
            arg0->unk74 = arg0->unk78 >> 1;
        } else {
            arg0->unk80 = depth;
            arg0->unk74 = 0;
        }
    } else {
        arg0->unk24 &= ~0x2000;
    }
    return 0;
}

struct UnkProgTableEntry {
    s32 unk0;
    s32 unk4;
    s32 unk8;
};

struct UnkProgTableVoice {
    u8 pad00[0x164];
    s32 unk164;
    s32 unk168;
};

static inline void setProgTableEntry(struct UnkProgTableVoice *e, s32 *val) {
    if (e->unk168 != 0) {
        e->unk164 = 0;
    }
    e->unk168 = *val;
}

inline s32 soundMacroOpSetProgramTableValue(u8 *arg0, u32 *arg1) {
    u32 word = *arg1;
    s32 val = (word >> 16) << 8;
    struct UnkProgTableVoice *e = (struct UnkProgTableVoice *)(arg0 + (u8)(word >> 8) * 12);

    setProgTableEntry(e, &val);
    return 0;
}

s32 divideByMixerBaseFrequency(u16);

inline s32 soundMacroOpStartPitchEnvelope(struct UnkSynthVoice *arg0, u32 *arg1) {
    arg0->unk24 |= 0x100;
    arg0->unk70 = divideByMixerBaseFrequency(((MacroStep *)arg1)->para[0] >> 8) << 16;
    return 0;
}

struct UnkAdsrVoice {
    u8 pad00[0x24];
    u32 unk24;
    u8 pad28[0x3F];
    u8 unk67;
};

void musyxStoreVoiceAdsrParams(u8, u16 *);

s32 musyxSetVoiceAdsrFromTable(struct UnkAdsrVoice *arg0, u32 *arg1) {
    u16 *src = (u16 *)factor5SecondSortedTableLookupValue(*arg1 >> 8);
    u16 adsr[4];

    if (src != NULL) {
        adsr[0] = (src[0] >> 8) | (src[0] << 8);
        adsr[1] = (src[1] >> 8) | (src[1] << 8);
        adsr[2] = (src[2] >> 8) | (src[2] << 8);
        adsr[3] = (src[3] >> 8) | (src[3] << 8);
        musyxStoreVoiceAdsrParams(arg0->unk67, adsr);
        arg0->unk24 |= 0x200;
    }
    return 0;
}

struct UnkVibratoVoice {
    u8 pad00[0x44];
    s32 unk44[2];
    u8 unk4C[2];
    u8 pad4E[0x36];
    s32 unk84[2];
    u8 pad8C[0x20];
    u8 unkAC[2];
};

/* soundMacroOpStartVibrato without the u8 return; tickAudioChannel uses the wait result as is. */
static inline s32 startVibratoInline(struct UnkVibratoVoice *arg0, u8 *arg1, s32 arg2) {
    MacroStep *step = (MacroStep *)arg1;
    u8 rate;

    arg0->unk44[arg2] = 0;
    rate = step->para[0] >> 8;
    arg0->unkAC[arg2] = arg0->unk4C[arg2] = rate;
    arg0->unk84[arg2] = divideByMixerBaseFrequency((u16)(step->para[0] >> 16)) << 16;
    step->para[0] = 0;
    return computeChannelWaitDuration((struct UnkSoundMacroVoice *)arg0, (u8 *)step);
}

u8 soundMacroOpStartVibrato(struct UnkVibratoVoice *arg0, u8 *arg1, s32 arg2) {
    return startVibratoInline(arg0, arg1, arg2);
}

struct UnkRampVoice {
    u8 pad00[0x24];
    u32 unk24;
    u8 pad28[0x10];
    s32 unk38;
    s32 unk3C;
    u8 pad40[0x64];
    s32 unkA4;
    s32 unkA8;
};

inline s32 soundMacroOpSetVolumeRamp(struct UnkRampVoice *arg0, u8 *arg1) {
    MacroStep *step = (MacroStep *)arg1;
    u16 duration;
    s32 start;
    s32 delta;

    arg0->unk24 |= 0x8000;
    duration = step->para[0] >> 16;
    arg0->unkA4 = duration << 8;
    start = (u8)(step->para[0] >> 8) << 16;
    delta = (s8)step->para[1] << 16;
    arg0->unk38 = start;
    arg0->unkA8 = delta + start;
    if (arg0->unkA4 != 0) {
        arg0->unk3C = (u32)delta / duration;
    } else {
        arg0->unk3C = delta;
    }
    return 0;
}

struct UnkPitchVoice {
    u8 pad00[0x38];
    s32 unk38;
    u8 pad3C[0x18];
    u16 unk54;
};

inline s32 soundMacroOpSetPitchRelativeToNote(struct UnkPitchVoice *arg0, u8 *arg1) {
    MacroStep *step = (MacroStep *)arg1;
    u32 word;
    s32 pitch;

    word = step->para[0];
    pitch = (arg0->unk54 - (u8)(step->para[0] >> 16)) << 16;
    pitch = pitch * (s8)(word >> 8) / 128;
    pitch += (word >> 24) << 16;
    if (pitch < 0) {
        pitch = 0;
    } else if (pitch > 0x7F0000) {
        pitch = 0x7F0000;
    }
    arg0->unk38 = pitch;
    return 0;
}

inline u32 evaluateSoundMacroCurveTable(u32 arg0, u8 arg1) {
    u32 table;
    u32 idx;
    u32 frac;
    u32 next;
    u32 cur;

    if (arg1 != 0) {
        table = factor5SecondSortedTableLookupValue(arg1);
        if (table != 0) {
            idx = arg0 >> 16;
            frac = arg0 & 0xFFFF;
            if (idx < 0x7F) {
                next = *(u8 *)(idx + table + 1);
                cur = *(u8 *)(idx + table);
                arg0 = (cur << 16) + (next - cur) * frac;
            } else {
                arg0 = *(u8 *)(table + idx) << 16;
            }
        }
    }
    return arg0;
}

struct UnkVolumeVoice {
    u8 pad00[0x30];
    u32 unk30;
    u32 unk34;
};

s32 soundMacroSetVoiceVolume(struct UnkVolumeVoice *arg0, u8 *arg1) {
    if (arg1[6] == 0) {
        arg0->unk30 = (arg0->unk30 * arg1[2]) >> 7;
    } else {
        arg0->unk30 = (arg0->unk34 * arg1[2]) >> 7;
    }
    arg0->unk30 += arg1[1] << 16;
    if (arg0->unk30 > 0x7F0000) {
        arg0->unk30 = 0x7F0000;
    }
    arg0->unk30 = evaluateSoundMacroCurveTable(arg0->unk30, arg1[0]);
    return 0;
}

s32 soundMacroSetupVolumeRamp(struct UnkMacroVoice *arg0, u8 *arg1) {
    s32 pad[4];
    s32 steps;
    u32 target;
    u32 word;

    arg0->unkB0 = *(u16 *)(arg1 + 4);
    if ((*(u32 *)(arg1 + 4) >> 8) & 1) {
        arg0->unkB0 <<= 8;
    } else {
        scaleMacroTimeToTicks(arg0, &arg0->unkB0);
    }
    steps = arg0->unkB0 >> 8;
    if (steps == 0) {
        steps = 1;
    }
    target = ((arg0->unk30 * arg1[2]) >> 7) + (arg1[1] << 16);
    word = *(u32 *)arg1;
    if (target > 0x7F0000) {
        target = 0x7F0000;
    }
    target = evaluateSoundMacroCurveTable(target, word >> 24);
    arg0->unk8C = (s32)(target - arg0->unk30) / steps;
    arg0->unk90 = target;
    arg0->unk24 |= 0x10000;
    return 0;
}

s32 soundMacroPlayRandomKeyNote(struct UnkSweepVoice *arg0, u8 *arg1) {
    u32 *cstep = (u32 *)arg1;
    u8 k1;
    u8 k2;
    u8 t;
    s16 i1;
    s16 i2;
    u8 detune;

    if (!(u8)(cstep[1] >> 8)) {
        k1 = cstep[0] >> 8;
        k2 = cstep[0] >> 24;
        if (k1 > k2) {
            t = k1;
            k1 = k2;
            k2 = t;
        }
    } else {
        i1 = arg0->unk54 - (u8)(cstep[0] >> 8);
        i2 = arg0->unk54 + (u8)(cstep[0] >> 24);
        k1 = i1 < 0 ? 0 : i1 > 127 ? 127 : i1;
        k2 = i2 < 0 ? 0 : i2 > 127 ? 127 : i2;
    }
    if ((u8)cstep[1]) {
        detune = (inlinedRand() % 201) - 100;
    } else {
        detune = (u8)(cstep[0] >> 16);
    }
    cstep[0] = ((u8)detune << 16) | 0x19 | ((k1 + (inlinedRand() % ((k2 - k1) + 1))) * 0x100);
    cstep[1] = 0;
    soundMacroOpStartNoteAbsoluteSweep((void *)arg0, (void *)cstep);
    return 0;
}

inline s32 soundMacroSetFlagBitVibrato(struct UnkSoundMacroVoice *arg0) {
    arg0->unk24 |= 0x20000;
    return 0;
}

inline s32 soundMacroSetFlagBitTremolo(struct UnkSoundMacroVoice *arg0) {
    arg0->unk24 |= 0x40000;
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
    u32 unk24;
    u8 pad28[0x98];
    struct UnkEffectQueue queues[9];
};

inline void soundMacroPushEffectEvent(struct UnkEffectQueue *arg0, u8 *arg1) {
    u8 count = arg0->count;
    u32 type;
    struct UnkEffectEvent *ev;

    if (count < 4) {
        arg0->count = count + 1;
        type = *(u32 *)arg1 >> 8;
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
        ev = &arg0->events[count];
        ev->type = type;
        ev->value = *(u32 *)(arg1 + 4);
        ev->amount = (*(s16 *)arg1 << 8) / 100;
    }
}

/*
 * The seqCmdHandler4x copy of soundMacroPushEffectEvent. The out-of-line function above does not match with
 * this body and these handlers do not match with that one: the only difference is the nested do/while (0)
 * around the stores. Loop nesting raises the reference counts of the count and queue registers, which changes
 * the order in which gcc 2.7.2's global allocator assigns them (needed to match: count must be allocated
 * before the voice pointer, so that it takes a0 and the voice is moved to a2).
 */
static inline void pushEffectEventInline(struct UnkEffectQueue *arg0, u8 *arg1) {
    u8 count = arg0->count;
    u32 type;
    struct UnkEffectEvent *ev;

    if (count < 4) {
        arg0->count = count + 1;
        type = *(u32 *)arg1 >> 8;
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
        do {
            do {
                do {
                    do {
                        ev = &arg0->events[count];
                        ev->type = type;
                        ev->value = *(u32 *)(arg1 + 4);
                        ev->amount = (*(s16 *)arg1 << 8) / 100;
                    } while (0);
                } while (0);
            } while (0);
        } while (0);
    }
}

s32 seqCmdHandler40(struct UnkEffectVoice *arg0, u8 *arg1) {
    if (!(arg0->unk24 & 0x100000) | (arg1[7] == 0)) {
        arg0->unk24 |= 0x100000;
        arg0->queues[0].count = 0;
    }
    pushEffectEventInline(&arg0->queues[0], arg1);
    return 0;
}

s32 seqCmdHandler41(struct UnkEffectVoice *arg0, u8 *arg1) {
    if (!(arg0->unk24 & 0x200000) | (arg1[7] == 0)) {
        arg0->unk24 |= 0x200000;
        arg0->queues[1].count = 0;
    }
    pushEffectEventInline(&arg0->queues[1], arg1);
    return 0;
}

s32 seqCmdHandler42(struct UnkEffectVoice *arg0, u8 *arg1) {
    if (!(arg0->unk24 & 0x400000) | (arg1[7] == 0)) {
        arg0->unk24 |= 0x400000;
        arg0->queues[3].count = 0;
    }
    pushEffectEventInline(&arg0->queues[3], arg1);
    return 0;
}

s32 seqCmdHandler43(struct UnkEffectVoice *arg0, u8 *arg1) {
    if (!(arg0->unk24 & 0x800000) | (arg1[7] == 0)) {
        arg0->unk24 |= 0x800000;
        arg0->queues[5].count = 0;
    }
    pushEffectEventInline(&arg0->queues[5], arg1);
    return 0;
}

s32 seqCmdHandler44(struct UnkEffectVoice *arg0, u8 *arg1) {
    if (!(arg0->unk24 & 0x2000000) | (arg1[7] == 0)) {
        arg0->unk24 |= 0x2000000;
        arg0->queues[6].count = 0;
    }
    pushEffectEventInline(&arg0->queues[6], arg1);
    return 0;
}

s32 seqCmdHandler45(struct UnkEffectVoice *arg0, u8 *arg1) {
    if (!(arg0->unk24 & 0x2000000) | (arg1[7] == 0)) {
        arg0->unk24 |= 0x2000000;
        arg0->queues[7].count = 0;
    }
    pushEffectEventInline(&arg0->queues[7], arg1);
    return 0;
}

s32 seqCmdHandler46(struct UnkEffectVoice *arg0, u8 *arg1) {
    if (!(arg0->unk24 & 0x1000000) | (arg1[7] == 0)) {
        arg0->unk24 |= 0x1000000;
        arg0->queues[8].count = 0;
    }
    pushEffectEventInline(&arg0->queues[8], arg1);
    return 0;
}

struct UnkPlaybackVoice {
    u8 pad00[0x4E];
    u8 unk4E;
    u8 unk4F;
    u8 pad50[0x10];
    s32 unk60;
    u8 pad64[0x30];
    s32 unk94;
    s32 unk98;
    s32 unk9C;
    u8 unkA0;
    u8 padA1[0x1C];
    u8 unkBD;
};

s32 musyxComputeNotePlaybackRate(u8, s32);

static inline void setChannelByteParamAltInline(u8 arg0, u8 arg1, s32 arg2) {
    if (arg1 != 0xFF) {
        D_main_bss_801483D0[arg1][arg0] = arg2;
    } else {
        D_main_bss_80142018[arg0] = arg2;
    }
}

inline void refreshVoicePlaybackRate(struct UnkPlaybackVoice *arg0) {
    if (arg0->unkA0 != 1) {
        arg0->unk94 = arg0->unk98;
    } else {
        arg0->unk94 = 0;
    }
    arg0->unk9C = musyxComputeNotePlaybackRate(arg0->unkBD, arg0->unk60) << 16;
    if (arg0->unk4E != 0xFF) {
        setChannelByteParamAltInline(arg0->unk4E, arg0->unk4F, 1);
    }
}

struct UnkPitchTargetVoice {
    u8 pad00[0x24];
    u32 unk24;
    u8 pad28[0x26];
    u8 unk4E;
    u8 unk4F;
    u8 pad50[0x10];
    s32 unk60;
    u8 pad64[0x30];
    s32 unk94;
    s32 unk98;
    s32 unk9C;
    u8 unkA0;
    u8 padA1[0x1C];
    u8 unkBD;
};

s32 soundMacroSetPitchTarget(struct UnkPitchTargetVoice *arg0, u8 *arg1) {
    u32 time;
    u32 flag;

    arg0->unkA0 = *(u16 *)arg1;
    flag = *(u32 *)(arg1 + 4);
    time = *(u16 *)(arg1 + 4);
    if ((flag >> 8) & 1) {
        time <<= 8;
    } else {
        scaleMacroTimeToTicks((struct UnkMacroVoice *)arg0, &time);
    }
    arg0->unk98 = time;
    switch (arg1[2]) {
        case 0:
            arg0->unk24 = (arg0->unk24 & ~0x800) | 0x1000;
            if (arg0->unk4E != 0xFF) {
                setChannelByteParamAltInline(arg0->unk4E, arg0->unk4F, 0);
            }
            break;
        case 1:
            if (!(arg0->unk24 & 0x800)) {
                if (arg0->unkA0 != 1) {
                    arg0->unk94 = arg0->unk98;
                } else {
                    arg0->unk94 = 0;
                }
                arg0->unk9C = musyxComputeNotePlaybackRate(arg0->unkBD, arg0->unk60) << 16;
                if (arg0->unk4E != 0xFF) {
                    setChannelByteParamAltInline(arg0->unk4E, arg0->unk4F, 1);
                }
            }
            arg0->unk24 = 0x1800;
            break;
    }
    return 0;
}

/* The macro step being executed (MusyX's static cstep); the ops get its address. */
extern MacroStep D_main_bss_8013ACC0;
extern s32 D_main_bss_8013C448;
extern s32 D_main_bss_8013C458;

struct UnkLfoEntry {
    s32 unk0;
    s32 unk4;
    u16 unk8;
    u8 padA[2];
};

struct UnkChannelVoice {
    s32 unk00;
    MacroStep *unk04;
    s32 unk08;
    s32 unk0C;
    u8 pad10[0xC];
    s32 unk1C;
    s32 unk20;
    u32 unk24;
    u8 pad28[6];
    u8 unk2E;
    u8 unk2F;
    u32 unk30;
    u32 unk34;
    s32 unk38;
    u8 pad3C[4];
    s32 unk40;
    s32 unk44;
    s32 unk48;
    u8 unk4C;
    u8 unk4D;
    u8 unk4E;
    u8 unk4F;
    u8 pad50[2];
    u16 unk52;
    u8 pad54[2];
    u8 unk56;
    u8 unk57;
    u8 unk58;
    u8 unk59;
    u8 unk5A;
    u8 pad5B[5];
    s32 unk60;
    u8 pad64[3];
    u8 unk67;
    u8 pad68[4];
    u16 unk6C;
    u8 unk6E;
    u8 unk6F;
    s32 unk70;
    u8 pad74[0x20];
    s32 unk94;
    s32 unk98;
    s32 unk9C;
    u8 unkA0;
    u8 padA1[0x13];
    u16 unkB4;
    u8 padB6[4];
    u8 unkBA;
    u8 unkBB;
    u8 padBC;
    u8 unkBD;
    u16 unkBE;
    struct UnkVoiceModRecord rec[9];
    u8 pad162[2];
    struct UnkLfoEntry lfo[2];
};

INCLUDE_ASM("asm/nonmatchings/main/84830", tickAudioChannel);

#if 0
// NON_MATCHING: score 60 - default "done = 0" block (target: last, at C8E4, not cross-jumped into; every default-last form gives 841 insns) and lui 0x4000 scheduled before the BB/24 loads; lui fix known (BB/24 loads into set-twice locals) but it moves local-alloc to 66
void tickAudioChannel(struct UnkChannelVoice *voice) {
    u32 flags;
    u32 t;
    u32 word;
    s32 done;

    D_main_bss_8013C458++;
    flags = voice->unk24;
    if (flags & 3) {
        if (flags & 1) {
            voice->unk24 = flags & ~1;
            stopVoiceMarkRetrigger(voice->unk67);
        }
        voice->unk40 -= D_main_bss_8013ACC8;
        if (voice->unk40 > 0) {
            return;
        }
        voice->unk40 = 0;
        if (!(voice->unk24 & 0x40)) {
            initVoiceModulatorRecords((struct UnkModVoice *)voice);
            voice->unk38 = voice->unk57 << 16;
            t = voice->unk56 << 16;
            voice->unk4E = voice->unk58;
            voice->unk4F = voice->unk59;
            voice->unk30 = t;
            voice->unk34 = t;
            voice->unk2F = voice->unk5A;
            if (getChannelByteParam(voice->unk4E, voice->unk4F) != 0xFF) {
                voice->unkBD = getChannelByteParam(voice->unk4E, voice->unk4F);
            } else {
                voice->unkBD = voice->unk52;
            }
            setChannelParamReset(voice->unk4E, voice->unk4F, voice->unk52);
            voice->unk98 = 0x1F4;
            voice->unk6E = 2;
            voice->unk6F = 2;
            voice->unk94 = 0;
            voice->unkA0 = 0;
            voice->unk6C = 0;
            voice->unk4C = 0;
            voice->unk4D = 0;
            voice->unk44 = 0;
            voice->unk48 = 0;
            voice->lfo[0].unk4 = 0;
            voice->lfo[0].unk8 = 0;
            voice->lfo[1].unk4 = 0;
            voice->lfo[1].unk8 = 0;
            voice->unk1C = 0;
            voice->unk20 = 0;
            voice->unk60 = 0x4000AC44;
            voice->unkB4 = 0x2000;
            voice->unkBE = 0;
            voice->unkBA = voice->unkBB;
            voice->unk24 &= 8;
        } else {
            voice->unk2E = 0;
            voice->unk00 = 0;
            voice->unk24 = 0;
            return;
        }
    }
    if (voice->unk20 != 0) {
        flags = voice->unk24;
        if (!(flags & 0x4000000)) {
            if (flags & 8) {
                voice->unk04 = (MacroStep *)voice->unk20;
                voice->unk40 = 0;
                voice->unk20 = 0;
                voice->unk00 = voice->unk1C;
                voice->unk1C = 0;
            }
        }
    }
    if (voice->unk40 == 0) {
        do {
            /* The counter first and para[0] through a local: this keeps the &cstep register's life short
               enough (10 luids) that loop.c does not hoist it into s2 (threshold 61 x life vs 658 insns). */
            D_main_bss_8013C448++;
            word = voice->unk04->para[0];
            D_main_bss_8013ACC0.para[0] = word;
            D_main_bss_8013ACC0.para[1] = voice->unk04->para[1];
            voice->unk04++;
            switch (D_main_bss_8013ACC0.para[0] & 0x7F) {
                /* The target has this block last, at the loop test, but there jump2 cross-jumps every
                   "done = 0; break" tail into it; written first it is merged into case 5's copy instead. */
                default:
                    done = 0;
                    break;
                case 1:
                    done = soundMacroOpReturnFromGosub((struct UnkSynthVoice *)voice, (u8 *)&D_main_bss_8013ACC0);
                    break;
                case 2:
                    done = soundMacroOpGosubLoopCounterFiftyFour((struct UnkSynthVoice *)voice, &D_main_bss_8013ACC0);
                    break;
                case 3:
                    done = soundMacroOpGosubLoopCounterThirty((struct UnkSynthVoice *)voice, &D_main_bss_8013ACC0);
                    break;
                case 4:
                    done = computeChannelWaitDuration((struct UnkSoundMacroVoice *)voice, (u8 *)&D_main_bss_8013ACC0);
                    break;
                case 5:
                    done = soundMacroOpLoopRandomCount((struct UnkLoopVoice *)voice, (u8 *)&D_main_bss_8013ACC0);
                    break;
                case 6:
                    done = soundMacroOpGosub((struct UnkSynthVoice *)voice, (u16 *)&D_main_bss_8013ACC0);
                    break;
                case 0:
                    done = soundMacroOpStopVoice((struct UnkSynthVoice *)voice);
                    break;
                case 7:
                    done = waitTicksInline((struct UnkSoundMacroVoice *)voice, (u8 *)&D_main_bss_8013ACC0);
                    break;
                case 8:
                    done = soundMacroOpKeyOnNote((struct UnkKeyOnVoice *)voice, (u8 *)&D_main_bss_8013ACC0);
                    break;
                case 9:
                    done = soundMacroOpKeyOffByNote((struct UnkKeyOnVoice *)voice, &D_main_bss_8013ACC0);
                    break;
                case 0xA:
                    done = soundMacroOpGosubModulatorLoop((struct UnkSynthVoice *)voice, (u8 *)&D_main_bss_8013ACC0);
                    break;
                case 0xB:
                    done = soundMacroOpSetPitchRelativeToNote((struct UnkPitchVoice *)voice, (u8 *)&D_main_bss_8013ACC0);
                    break;
                case 0xC:
                    done = musyxSetVoiceAdsrFromTable((struct UnkAdsrVoice *)voice, (u32 *)&D_main_bss_8013ACC0);
                    break;
                case 0xD:
                    done = soundMacroSetVoiceVolume((struct UnkVolumeVoice *)voice, (u8 *)&D_main_bss_8013ACC0);
                    break;
                case 0xE:
                    done = soundMacroOpSetVolumeRamp((struct UnkRampVoice *)voice, (u8 *)&D_main_bss_8013ACC0);
                    break;
                case 0xF:
                    done = soundMacroSetupVolumeRamp((struct UnkMacroVoice *)voice, (u8 *)&D_main_bss_8013ACC0);
                    break;
                case 0x10:
                    done = soundMacroOpPlaySampleKeymap((struct UnkSampleVoice *)voice, (u8 *)&D_main_bss_8013ACC0);
                    break;
                case 0x11:
                    done = soundMacroOpKeyOff((struct UnkSoundMacroVoice *)voice);
                    break;
                case 0x12:
                    done = setChannelFlag24Bit80((struct UnkSynthVoice *)voice);
                    break;
                case 0x13:
                    done = soundMacroOpGosubRandomLoop((struct UnkSynthVoice *)voice, &D_main_bss_8013ACC0);
                    break;
                case 0x17:
                    done = soundMacroPlayRandomKeyNote((struct UnkSweepVoice *)voice, (u8 *)&D_main_bss_8013ACC0);
                    break;
                case 0x18:
                    done = soundMacroOpStartNoteRelativeSweep((struct UnkSweepVoice *)voice, (u8 *)&D_main_bss_8013ACC0);
                    break;
                case 0x19:
                    done = soundMacroOpStartNoteAbsoluteSweep((struct UnkSweepVoice *)voice, (u8 *)&D_main_bss_8013ACC0);
                    break;
                case 0x1A:
                    done = soundMacroOpStartNoteTransposedSweep((struct UnkSweepVoice *)voice, (u8 *)&D_main_bss_8013ACC0);
                    break;
                case 0x1B:
                    done = soundMacroSetPitchTarget((struct UnkPitchTargetVoice *)voice, (u8 *)&D_main_bss_8013ACC0);
                    break;
                case 0x1C:
                    done = soundMacroOpSetPanSweep((struct UnkMacroVoice *)voice, (u8 *)&D_main_bss_8013ACC0);
                    break;
                case 0x1D:
                    done = startVibratoInline((struct UnkVibratoVoice *)voice, (u8 *)&D_main_bss_8013ACC0, 0);
                    break;
                case 0x1E:
                    done = startVibratoInline((struct UnkVibratoVoice *)voice, (u8 *)&D_main_bss_8013ACC0, 1);
                    break;
                case 0x1F:
                    done = soundMacroOpStartPitchEnvelope((struct UnkSynthVoice *)voice, (u32 *)&D_main_bss_8013ACC0);
                    break;
                case 0x28:
                    done = soundMacroOpGosubAltReturnFrame((struct UnkSynthVoice *)voice, (u16 *)&D_main_bss_8013ACC0);
                    break;
                case 0x29:
                    done = clearChannelFieldsAt1Cand20((struct UnkSynthVoice *)voice);
                    break;
                case 0x30:
                    done = soundMacroOpAddPitchBend((struct UnkSynthVoice *)voice, (s16 *)&D_main_bss_8013ACC0);
                    break;
                case 0x31:
                    done = setChannelProgHalfwordAt28((struct UnkSynthVoice *)voice, (u16 *)&D_main_bss_8013ACC0);
                    break;
                case 0x32:
                    done = soundMacroOpStoreGlobalRegister(voice, (u8 *)&D_main_bss_8013ACC0);
                    break;
                case 0x33:
                    done = setChannelKeyOffsetAt6E((struct UnkSoundMacroVoice *)voice, (u32 *)&D_main_bss_8013ACC0);
                    break;
                case 0x34:
                    done = soundMacroSetFlagBitTremolo((struct UnkSoundMacroVoice *)voice);
                    break;
                case 0x35:
                    done = soundMacroSetFlagBitVibrato((struct UnkSoundMacroVoice *)voice);
                    break;
                case 0x36:
                    done = setChannelProgByteAt2E((struct UnkSynthVoice *)voice, (u32 *)&D_main_bss_8013ACC0);
                    break;
                case 0x37:
                    done = soundMacroOpAddKeyByte((struct UnkSynthVoice *)voice, (u16 *)&D_main_bss_8013ACC0);
                    break;
                case 0x38:
                    done = soundMacroOpSetPitchBendGlide((struct UnkSynthVoice *)voice, (u32 *)&D_main_bss_8013ACC0);
                    break;
                case 0x40:
                    done = seqCmdHandler40((struct UnkEffectVoice *)voice, (u8 *)&D_main_bss_8013ACC0);
                    break;
                case 0x41:
                    done = seqCmdHandler41((struct UnkEffectVoice *)voice, (u8 *)&D_main_bss_8013ACC0);
                    break;
                case 0x42:
                    done = seqCmdHandler42((struct UnkEffectVoice *)voice, (u8 *)&D_main_bss_8013ACC0);
                    break;
                case 0x43:
                    done = seqCmdHandler43((struct UnkEffectVoice *)voice, (u8 *)&D_main_bss_8013ACC0);
                    break;
                case 0x44:
                    done = seqCmdHandler44((struct UnkEffectVoice *)voice, (u8 *)&D_main_bss_8013ACC0);
                    break;
                case 0x45:
                    done = seqCmdHandler45((struct UnkEffectVoice *)voice, (u8 *)&D_main_bss_8013ACC0);
                    break;
                case 0x46:
                    done = seqCmdHandler46((struct UnkEffectVoice *)voice, (u8 *)&D_main_bss_8013ACC0);
                    break;
                case 0x50:
                    done = soundMacroOpSetProgramTableValue((u8 *)voice, (u32 *)&D_main_bss_8013ACC0);
                    break;
            }
        } while (!(done & 0xFF));
        return;
    }
    flags = voice->unk24;
    if (flags & 4) {
        if (!(flags & 0x4000000)) {
            if (flags & 8) {
                voice->unk24 = flags & ~4;
                voice->unk40 = 0;
            }
        }
    }
    if ((voice->unk24 & 0x80000) && !(isAudioSlotActive(voice->unk67) & 0xFF)) {
        voice->unk40 = 0;
        voice->unk24 &= ~0x80000;
    }
    if (voice->unk40 != 0xFFFF) {
        voice->unk40 -= D_main_bss_8013ACC8;
        if (voice->unk40 < 0) {
            voice->unk40 = 0;
        }
    }
}
#endif


struct UnkAudioFader {
    u8 unk00;
    u8 unk01[0x27];
};

extern struct UnkAudioFader D_main_bss_80141B2C[];

struct UnkAudioFaderWord {
    s32 unk00;
    u8 pad04[0x24];
};

extern struct UnkAudioFaderWord D_main_bss_80141B24[];

struct UnkFaderWordB {
    s32 unk00;
    u8 pad04[0x24];
};

extern struct UnkFaderWordB D_main_bss_80141B18[];
extern struct UnkFaderWordB D_main_bss_80141B1C[];
extern struct UnkFaderWordB D_main_bss_80141B30[];
extern struct UnkAudioFaderWord D_main_bss_80141B20[];

extern struct UnkFaderWordB D_main_bss_80141B28[];
extern struct UnkAudioFader D_main_bss_80141B2D[];

extern u8 D_main_bss_801483C8;

/* tickAllAudioChannels: MusyX's per-frame voice handler (LFOs, vibrato, sweeps, portamento, pitch bend, volume
   and pan sweeps, then the 32 faders). Field views of the voice pool and the fader table. */
struct UnkPoolLfoWord {
    struct {
        u32 unk0;
        u8 pad4[8];
    } e[2];
    u8 pad18[0x164];
};

struct UnkPoolLfoHalf {
    struct {
        s16 unk0;
        u8 pad2[0xA];
    } e[2];
    u8 pad18[0x164];
};

struct UnkPoolUWord {
    u32 unk00;
    u8 pad04[0x178];
};

extern struct UnkPoolLfoWord D_main_bss_8013D9E4[]; /* +0x164 */
extern struct UnkPoolLfoWord D_main_bss_8013D9E8[]; /* +0x168 */
extern struct UnkPoolLfoHalf D_main_bss_8013D9EC[]; /* +0x16C */
extern struct UnkPoolUWord D_main_bss_8013D8F4[]; /* +0x74 */
extern struct UnkPoolUWord D_main_bss_8013D8F8[]; /* +0x78 */
extern struct UnkPoolWord D_main_bss_8013D8FC[]; /* +0x7C */
extern struct UnkPoolWord D_main_bss_8013D8C4[]; /* +0x44 */
extern struct UnkPoolWord D_main_bss_8013D8C8[]; /* +0x48 */
extern struct UnkPoolUWord D_main_bss_8013D924[]; /* +0xA4 */
extern struct UnkPoolWord D_main_bss_8013D8BC[]; /* +0x3C */
extern struct UnkPoolWord D_main_bss_8013D928[]; /* +0xA8 */
extern struct UnkPoolWord D_main_bss_8013D8B8[]; /* +0x38 */
extern struct UnkPoolHalf D_main_bss_8013D934[]; /* +0xB4 */
extern struct UnkPoolByte D_main_bss_8013D8EE[]; /* +0x6E */
extern struct UnkPoolByte D_main_bss_8013D8EF[]; /* +0x6F */
extern struct UnkPoolByte D_main_bss_8013D900[]; /* +0x80 */
extern struct UnkPoolByte D_main_bss_8013D901[]; /* +0x81 */
extern struct UnkPoolWord D_main_bss_8013D930[]; /* +0xB0 */
extern struct UnkPoolWord D_main_bss_8013D90C[]; /* +0x8C */
extern struct UnkPoolWord D_main_bss_8013D910[]; /* +0x90 */
extern struct UnkPoolWord D_main_bss_8013D8B0[]; /* +0x30 */
extern struct UnkPoolByte D_main_bss_8013D93A[]; /* +0xBA */
extern struct UnkPoolByte D_main_bss_8013D8AF[]; /* +0x2F */
extern u8 D_main_bss_80141AD8[];
extern struct UnkFaderWordB D_main_bss_80141B34[];
extern struct UnkFaderWordB D_main_bss_80141B38[];
extern struct UnkFaderWordB D_main_bss_80141B3C[];
extern s32 D_main_bss_8013B03C;
extern s32 D_main_bss_8013C454;

void tickAudioChannel(struct UnkChannelVoice *);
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

    if ((sv->unk24 & 0x800) && (u32)sv->unk94 < (u32)sv->unk98) {
        p = ((u32)sv->unk94 << 8) / ((u32)sv->unk98 >> 8);
        sv->unk94 += D_main_bss_8013ACC8;
        r = p * ((u32)sv->unk70 >> 16) + (0x10000 - p) * ((u32)sv->unk9C >> 16);
    } else {
        r = sv->unk70;
    }
    return r;
}

/* MusyX's sndSin: a quarter-wave table, 0x1000 steps per period. */
static inline s16 sineLookupInline(u32 a) {
    u32 x = a & 0xFFF;

    if (x < 0x400) {
        return D_main_800A0F58[x];
    }
    if (x < 0x800) {
        return D_main_800A0F58[0x3FF - (a & 0x3FF)];
    }
    if (x < 0xC00) {
        return -D_main_800A0F58[a & 0x3FF];
    }
    return -D_main_800A0F58[0x3FF - (a & 0x3FF)];
}

void tickAllAudioChannels(void) {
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

    for (i = 0; i < D_main_bss_80141AD0; i++) {
        sv = (struct UnkChannelVoice *)&D_main_8013D880[i]; // a long-lived giv (s5); the short &D_main_8013D880[i] uses stay s1 + fp
        if (D_main_8013D880[i].unk00 != 0) {
            tickAudioChannel(sv);
        }
        if (D_main_bss_8013D939_b[i].unk00 != 0) {
            continue;
        }
        for (j = 0; j < 2; j++) {
            if (D_main_bss_8013D9E8[i].e[j].unk0 != 0) {
                D_main_bss_8013D9E4[i].e[j].unk0 += D_main_bss_8013ACC8;
                D_main_bss_8013D9EC[i].e[j].unk0 = sineLookupInline(
                    ((D_main_bss_8013D9E4[i].e[j].unk0 % D_main_bss_8013D9E8[i].e[j].unk0) << 4) /
                    (D_main_bss_8013D9E8[i].e[j].unk0 >> 8));
            }
        }
        if (D_main_bss_8013D8A4[i].unk00 & 0x2000) {
            D_main_bss_8013D8F4[i].unk00 += D_main_bss_8013ACC8;
            D_main_bss_8013D8FC[i].unk00 = sineLookupInline(
                ((D_main_bss_8013D8F4[i].unk00 % D_main_bss_8013D8F8[i].unk00) << 4) / (D_main_bss_8013D8F8[i].unk00 >> 8));
        }
        // through the pool symbol itself: cse anchors the four field addresses on D_main_8013D880+0x4C
        for (j = 0; j < 2; j++) {
            if (D_main_8013D880[i].sweepNum[j] != 0) {
                if (--D_main_8013D880[i].sweepCnt[j] == 0) {
                    D_main_8013D880[i].sweepCnt[j] = D_main_8013D880[i].sweepNum[j];
                    D_main_8013D880[i].sweepOff[j] = 0;
                } else {
                    D_main_8013D880[i].sweepOff[j] += D_main_8013D880[i].sweepAdd[j];
                }
            }
        }
        if (D_main_bss_8013D8CE[i].unk00 != 0xFF && evaluateVoiceModulatorRecordSix((u8 *)&D_main_8013D880[i]) > 0x1F80) {
            D_main_bss_8013D8A4[i].unk00 |= 0x4000000;
        } else {
            D_main_bss_8013D8A4[i].unk00 &= ~0x4000000;
        }
        // nested ifs: with && the two flag tests are folded into one andi 0x1010
        flags = D_main_bss_8013D8A4[i].unk00;
        if (!(flags & 0x1000)) {
            if (!(flags & 0x10)) {
                if (D_main_bss_8013D8CE[i].unk00 != 0xFF) {
                    if (evaluateVoiceModulatorRecordSeven((u8 *)&D_main_8013D880[i]) <= 0x1F80) {
                        D_main_bss_8013D8A4[i].unk00 &= ~0x800;
                        setChannelByteParamAltInline(D_main_bss_8013D8CE[i].unk00, D_main_bss_8013D8CF[i].unk00, 0);
                    } else {
                        if (!(D_main_bss_8013D8A4[i].unk00 & 0x800)) {
                            refreshVoicePlaybackRate((struct UnkPlaybackVoice *)&D_main_8013D880[i]);
                        }
                        D_main_bss_8013D8A4[i].unk00 |= 0x800;
                    }
                }
            }
        }
        flags = D_main_bss_8013D8A4[i].unk00;
        if (flags & 0x20) {
            D_main_bss_8013D8A4[i].unk00 = (flags & ~0x20) | 0x10;
            musyxTriggerVoiceAttack(i);
            D_main_bss_8013B03C++;
        }
        flags = D_main_bss_8013D8A4[i].unk00;
        if (flags & 0x80) {
            if (!(flags & 0x4000000)) {
                D_main_bss_8013D8A4[i].unk00 = flags & ~0x90;
                musyxStopVoice(i);
                D_main_bss_8013C454++;
            }
        }
        flags = D_main_bss_8013D8A4[i].unk00;
        if (flags & 0x40000) {
            D_main_bss_8013D8A4[i].unk00 = flags & ~0x40000;
            noopHandler_80092388(i);
        }
        if (D_main_bss_8013D8A8[i].unk00 != 0) {
            D_main_bss_8013D8A8[i].unk00 -= D_main_bss_8013D8AC[i].unk00 * D_main_bss_8013ACC8;
        }
        if (D_main_bss_8013D8A4[i].unk00 & 0x8000) {
            D_main_bss_8013D8B8[i].unk00 = D_main_bss_8013D928[i].unk00 - (D_main_bss_8013D924[i].unk00 >> 8) * D_main_bss_8013D8BC[i].unk00;
            if (D_main_bss_8013D8B8[i].unk00 < 0) {
                D_main_bss_8013D8B8[i].unk00 = 0;
            }
            if ((u32)D_main_bss_8013D8B8[i].unk00 > 0x7F0000) {
                D_main_bss_8013D8B8[i].unk00 = 0x7F0000;
            }
            D_main_bss_8013D924[i].unk00 -= D_main_bss_8013ACC8;
            if (D_main_bss_8013D924[i].unk00 == 0) {
                D_main_bss_8013D8A4[i].unk00 &= ~0x8000;
                D_main_bss_8013D8B8[i].unk00 = D_main_bss_8013D928[i].unk00;
            }
        }
        pitch = portamentoPitchInline(sv);
        if (D_main_bss_8013D8A4[i].unk00 & 0x20010) {
            if (D_main_bss_8013D8CE[i].unk00 != 0xFF) {
                bend = D_main_bss_8013D934[i].unk00 = evaluateVoiceModulatorRecordThree((u8 *)&D_main_8013D880[i]);
            } else {
                goto noBend; // bend = 0x2000 is not threaded past the test below as in the target
            }
        } else {
            bend = D_main_bss_8013D934[i].unk00;
        }
        if (bend != 0x2000) {
            bend -= 0x2000;
            if (bend < 0) {
                bend = -bend * D_main_bss_8013D8EE[i].unk00;
                frac = bend & 0x7F;
                computeNoteRatePairFromTableB(bend >> 7, &lo, &hi, pitch >> 16);
                pitch = lo - (((lo - hi) * frac) >> 7);
            } else {
                bend = bend * D_main_bss_8013D8EF[i].unk00;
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
        if (D_main_bss_8013D8A4[i].unk00 & 0x2000) {
            base = pitch >> 16;
            if (D_main_bss_8013D8FC[i].unk00 < 0) {
                v = scaleByPitchTableB(base, D_main_bss_8013D900[i].unk00);
                if (D_main_bss_8013D901[i].unk00 != 0) {
                    v -= ((v - scaleFixedPointByRatioB(v)) * D_main_bss_8013D901[i].unk00) / 100;
                }
                vib = (D_main_bss_8013D8FC[i].unk00 * (s32)(base - v)) >> 12;
            } else {
                v = scaleByPitchTableA(base, D_main_bss_8013D900[i].unk00);
                if (D_main_bss_8013D901[i].unk00 != 0) {
                    v += ((scaleFixedPointByRatioA(v) - v) * D_main_bss_8013D901[i].unk00) / 100;
                }
                vib = (D_main_bss_8013D8FC[i].unk00 * (s32)(v - base)) >> 12;
            }
            if ((D_main_bss_8013D8A4[i].unk00 & 0x4000) && D_main_bss_8013D8CE[i].unk00 != 0xFF) {
                m = evaluateVoiceModulatorRecordFive((u8 *)&D_main_8013D880[i]) >> 7;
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
        pitch += D_main_bss_8013D8C4[i].unk00 + D_main_bss_8013D8C8[i].unk00;
        if (D_main_bss_8013D8CE[i].unk00 != 0xFF) {
            // the modulator values go through their own locals: the target masks them before the other operand
            mp = evaluateVoiceModulatorRecordFour((u8 *)&D_main_8013D880[i]);
            pitch = ((pitch >> 16) * mp) >> 13;
        } else {
            pitch >>= 16;
        }
        musyxSetVoicePitchBend(i, pitch);
        if (D_main_bss_8013D8A4[i].unk00 & 0x10000) {
            D_main_bss_8013D8B0[i].unk00 = D_main_bss_8013D910[i].unk00 - ((u32)D_main_bss_8013D930[i].unk00 >> 8) * D_main_bss_8013D90C[i].unk00;
            if (D_main_bss_8013D8B0[i].unk00 < 0) {
                D_main_bss_8013D8B0[i].unk00 = 0;
            }
            if (D_main_bss_8013D8B0[i].unk00 > 0x7F0000) {
                D_main_bss_8013D8B0[i].unk00 = 0x7F0000;
            }
            D_main_bss_8013D930[i].unk00 -= D_main_bss_8013ACC8;
            if (D_main_bss_8013D930[i].unk00 <= 0) {
                D_main_bss_8013D8A4[i].unk00 &= ~0x10000;
                D_main_bss_8013D8B0[i].unk00 = D_main_bss_8013D910[i].unk00;
            }
        }
        idx = D_main_bss_8013D93A[i].unk00;
        vol = D_main_bss_8013D8B0[i].unk00;
        vol = (vol >> 7) * (s16)(D_main_bss_80141B30[idx].unk00 >> 16);
        vol = (vol >> 7) * (s16)(D_main_bss_80141B18[idx].unk00 >> 16);
        pan = D_main_bss_8013D8B8[i].unk00;
        midi = D_main_bss_8013D8CE[i].unk00;
        vol = (vol >> 7) * (s16)(D_main_bss_80141B18[D_main_bss_8013D8D0[i].unk00 ? 22 : 21].unk00 >> 16);
        if (D_main_bss_8013D8AF[i].unk00 != 0xFF) {
            vol = (vol >> 7) * D_main_bss_80141AD8[D_main_bss_8013D8AF[i].unk00];
        }
        if (midi != 0xFF) {
            mv = evaluateVoiceModulatorRecordZero((u8 *)&D_main_8013D880[i]);
            vol = (vol >> 7) * (mv >> 7);
            if (pan != 0x800000) {
                pan += ((evaluateVoiceModulatorRecordOne((u8 *)&D_main_8013D880[i]) >> 7) - 0x40) << 16;
                pan = (pan < 0) ? 0 : (pan > 0x7F0000) ? 0x7F0000 : pan;
            }
            span = evaluateVoiceModulatorRecordTwo((u8 *)sv) << 9;
            if (span > 0x7F0000) {
                span = 0x7F0000;
            }
        } else {
            span = 0;
        }
        if (D_main_bss_801483C8 != 0) {
            pan = 0x400000;
            span = 0;
        }
        if (midi != 0xFF) {
            fx = ((evaluateVoiceModulatorRecordEight((u8 *)sv) >> 7) * vol) >> 7;
            if (fx > 0x7F0000) {
                fx = 0x7F0000;
            }
        } else {
            fx = 0;
        }
        D_main_bss_8013D93E[i].unk00 = vol >> 8;
        setVoiceModulationParams(i, vol, pan, span, fx);
    }
    for (i = 0; i < 0x20; i++) {
        if (D_main_bss_80141B24[i].unk00 != 0) {
            D_main_bss_80141B18[i].unk00 = D_main_bss_80141B1C[i].unk00 - (D_main_bss_80141B24[i].unk00 >> 8) * D_main_bss_80141B20[i].unk00;
            if (D_main_bss_80141B18[i].unk00 < 0) {
                D_main_bss_80141B18[i].unk00 = 0;
            }
            D_main_bss_80141B24[i].unk00 -= D_main_bss_8013ACC8;
            if (D_main_bss_80141B24[i].unk00 <= 0) {
                D_main_bss_80141B24[i].unk00 = 0;
                D_main_bss_80141B18[i].unk00 = D_main_bss_80141B1C[i].unk00;
                switch (D_main_bss_80141B2D[i].unk00) {
                    case 1:
                        tickSongSequence(D_main_bss_80141B28[i].unk00);
                        break;
                    case 2:
                        stopSongByHandle(D_main_bss_80141B28[i].unk00);
                        break;
                    case 3:
                        setSongParamPairCmd(D_main_bss_80141B28[i].unk00, 0, 0);
                        break;
                }
            }
        }
        if (D_main_bss_80141B3C[i].unk00 != 0) {
            D_main_bss_80141B30[i].unk00 = D_main_bss_80141B34[i].unk00 - (D_main_bss_80141B3C[i].unk00 >> 8) * D_main_bss_80141B38[i].unk00;
            if (D_main_bss_80141B30[i].unk00 < 0) {
                D_main_bss_80141B30[i].unk00 = 0;
            }
            D_main_bss_80141B3C[i].unk00 -= D_main_bss_8013ACC8;
            if (D_main_bss_80141B3C[i].unk00 <= 0) {
                D_main_bss_80141B3C[i].unk00 = 0;
                D_main_bss_80141B30[i].unk00 = D_main_bss_80141B34[i].unk00;
            }
        }
    }
}

extern s32 D_main_bss_8013ACC8;
extern s32 D_main_bss_8013C448;
extern s32 D_main_bss_8013C458;
extern s32 D_main_bss_8013B03C;
extern s32 D_main_bss_8013C454;
extern s32 D_main_bss_80142038;
extern s32 D_main_bss_801440C0;
void tickAllAudioChannels(void);

void tickAudioSequencerFrame(void) {
    D_main_bss_8013C448 = 0;
    D_main_bss_8013C458 = 0;
    D_main_bss_8013B03C = 0;
    D_main_bss_8013C454 = 0;
    if (D_main_bss_80142038 != 0) {
        D_main_bss_8013ACC8 = (D_main_bss_80142038 * 32000 / D_main_bss_801440C0) << 3;
        tickAllAudioChannels();
    }
}

void tickMusyXIfActive(void) {
    if (gMusyXActiveFlag != 0) {
        factor5MutexAcquire();
        tickActiveSongs();
        tickAndReap3DAudioVoices();
        stopAllSynthVoices(0);
        factor5MutexRelease();
    }
}

void releaseSynthVoice(struct UnkSynthVoice *arg0) {
    freeSynthVoiceFromActiveList(arg0);
    arg0->unk64 = -1;
    arg0->unk00 = 0;
    arg0->unk2E = 0;
    arg0->unk28 = 0;
    arg0->unk24 &= ~3;
}

void beginVoiceFadeRelease(s32);

static inline void releasePoolVoice(struct UnkVoicePoolEntry *voice) {
    freeSynthVoiceFromActiveList((struct UnkSynthVoice *)voice);
    voice->unk64 = -1;
    voice->unk00 = 0;
    voice->unk2E = 0;
    voice->unk28 = 0;
    voice->unk24 &= ~3;
}

s32 stopVoicesByHandle(s32 arg0) {
    s32 ret = -1;
    u32 idx;

    if (gMusyXActiveFlag != 0) {
        arg0 = resolveVoiceSlotInline(arg0);
        while (arg0 != -1) {
            idx = arg0 & 0xFF;
            if (D_main_bss_8013D8E4[idx].unk00 == arg0) {
                if (D_main_8013D880[idx].unk00 != 0) {
                    releasePoolVoice(&D_main_8013D880[idx]);
                }
                beginVoiceFadeRelease(idx);
                ret = 0;
            }
            arg0 = D_main_bss_8013D890[idx].unk00;
        }
    }
    return ret;
}

void beginVoiceFadeRelease(s32);

void stopAllSynthVoices(u8 arg0) {
    s32 i;

    for (i = 0; i < D_main_bss_80141AD0; i++) {
        if (D_main_8013D880[i].unk00 != 0) {
            if (arg0 != 0 && D_main_8013D880[i].unk50 != 0) {
                continue;
            }
            releasePoolVoice(&D_main_8013D880[i]);
            D_main_8013D880[i].unk00 = 0;
            D_main_8013D880[i].unk24 &= ~3;
            D_main_8013D880[i].unk2E = 0;
            D_main_8013D880[i].unk28 = 0;
        }
        beginVoiceFadeRelease(i);
    }
}

extern u8 D_main_bss_80148C58[16];

u8 getMusyXChannelSlotByte(s32 arg0) {
    return D_main_bss_80148C58[arg0 & 0xF];
}

void setMusyXChannelSlotByte(s32 arg0, s32 arg1) {
    D_main_bss_80148C58[arg0 & 0xF] = arg1;
}

void setMusyXVoiceTickGate(u8 arg0) {
    D_main_bss_801483C8 = arg0;
}


/* Ramp A of one fader (the counterpart of setFaderRampEntry). Passing &time keeps it in a stack slot. */
static inline void setFaderRampA(u32 idx, u8 vol, u32 *time, u16 dur) {
    s32 step; // needed to match: the -1 store comes after the division

    D_main_bss_80141B1C[idx].unk00 = vol << 16;
    D_main_bss_80141B24[idx].unk00 = *time;
    step = (D_main_bss_80141B1C[idx].unk00 - D_main_bss_80141B18[idx].unk00) / dur;
    D_main_bss_80141B28[idx].unk00 = -1;
    D_main_bss_80141B20[idx].unk00 = step;
}

void dispatchAudioCommand(u8 arg0, u16 arg1, u8 arg2, u8 arg3, s32 arg4) {
    u32 i;
    u32 time;
    u8 type;

    if (arg1 == 0) {
        arg1++;
    }
    time = arg1 << 8;
    switch (arg2) {
        case 0xFF:
            for (i = 0; i < 0x20; i++) {
                if (D_main_bss_80141B2C[i].unk00 < 2) {
                    setFaderRampA(i, arg0, &time, arg1);
                }
            }
            break;
        case 0xFC:
            for (i = 0; i < 0x20; i++) {
                if ((u32)(D_main_bss_80141B2C[i].unk00 - 2) < 2) {
                    setFaderRampA(i, arg0, &time, arg1);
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
                if (D_main_bss_80141B2C[i].unk00 == type) {
                    setFaderRampA(i, arg0, &time, arg1);
                }
            }
            break;
        default:
            D_main_bss_80141B1C[arg2].unk00 = arg0 << 16;
            D_main_bss_80141B24[arg2].unk00 = time;
            D_main_bss_80141B2D[arg2].unk00 = arg3;
            D_main_bss_80141B28[arg2].unk00 = arg4;
            D_main_bss_80141B20[arg2].unk00 = (D_main_bss_80141B1C[arg2].unk00 - D_main_bss_80141B18[arg2].unk00) / arg1;
            break;
    }
}

void playSimpleAudioCmd(u8 arg0, u16 arg1, u8 arg2) {
    if (gMusyXActiveFlag != 0) {
        factor5MutexAcquire();
        dispatchAudioCommand(arg0, arg1, arg2, 0U, 0U);
        factor5MutexRelease();
    }
}

void applyMusicOrSfxVolume(u8 arg0, u16 arg1, u8 arg2, u8 arg3) {
    if (gMusyXActiveFlag != 0) {
        factor5MutexAcquire();
        if (arg2) {
            dispatchAudioCommand(arg0, arg1, 0x15U, 0U, 0U);
        }
        if (arg3) {
            dispatchAudioCommand(arg0, arg1, 0x16U, 0U, 0U);
        }
        factor5MutexRelease();
    }
}

u32 isAudioFaderRampActive(u8 arg0) {
    // The constant returns set v0 directly (a returned expression goes through a pseudo), and jump.c turns the
    // last test plus `return 1` into the srl store-flag, so v0 = 0 stays live from the first test.
    if (D_main_bss_80141B2C[arg0].unk00 != 4 && D_main_bss_80141B24[arg0].unk00 != 0 &&
        D_main_bss_80141B20[arg0].unk00 < 0) {
        return 1;
    }
    return 0;
}

extern struct UnkFaderWordB D_main_bss_80141B34[];
extern struct UnkFaderWordB D_main_bss_80141B38[];
extern struct UnkFaderWordB D_main_bss_80141B3C[];

static inline void setFaderRampEntry(u8 idx, u8 vol, u32 *time, u16 dur) {
    D_main_bss_80141B34[idx].unk00 = vol << 16;
    D_main_bss_80141B3C[idx].unk00 = *time;
    D_main_bss_80141B38[idx].unk00 = (D_main_bss_80141B34[idx].unk00 - D_main_bss_80141B30[idx].unk00) / dur;
}

void setupAudioFaderRamp(u8 arg0, u16 arg1, u8 arg2) {
    u32 i;
    u32 time;

    if (arg1 == 0) {
        arg1++;
    }
    time = arg1 << 8;
    switch (arg2) {
        case 0xFF:
            for (i = 0; i < 0x20; i++) {
                D_main_bss_80141B34[i].unk00 = arg0 << 16;
                D_main_bss_80141B3C[i].unk00 = time;
                D_main_bss_80141B38[i].unk00 = (D_main_bss_80141B34[i].unk00 - D_main_bss_80141B30[i].unk00) / arg1;
            }
            break;
        case 0xFD:
            for (i = 0; i < 0x20; i++) {
                if (D_main_bss_80141B2C[i].unk00 == 0) {
                    D_main_bss_80141B34[i].unk00 = arg0 << 16;
                    D_main_bss_80141B3C[i].unk00 = time;
                    D_main_bss_80141B38[i].unk00 = (D_main_bss_80141B34[i].unk00 - D_main_bss_80141B30[i].unk00) / arg1;
                }
            }
            break;
        case 0xFE:
            for (i = 0; i < 0x20; i++) {
                if (D_main_bss_80141B2C[i].unk00 == 1) {
                    D_main_bss_80141B34[i].unk00 = arg0 << 16;
                    D_main_bss_80141B3C[i].unk00 = time;
                    D_main_bss_80141B38[i].unk00 = (D_main_bss_80141B34[i].unk00 - D_main_bss_80141B30[i].unk00) / arg1;
                }
            }
            break;
        default:
            setFaderRampEntry(arg2, arg0, &time, arg1);
            break;
    }
}

void setAudioFaderRampLocked(u8 arg0, u16 arg1, u8 arg2) {
    if (gMusyXActiveFlag != 0) {
        factor5MutexAcquire();
        setupAudioFaderRamp(arg0, arg1, arg2);
        factor5MutexRelease();
    }
}

void setAudioFaderState(u8 arg0, u8 arg1) {
    if (gMusyXActiveFlag != 0) {
        D_main_bss_80141B2C[arg0].unk00 = arg1;
    }
}

extern volatile u8 D_main_bss_8013ACF4;

u8 anyAudioSlotActive(void) {
    u8 active = 0;
    s32 i;

    if (gMusyXActiveFlag != 0) {
        D_main_bss_8013ACF4 = 1;
        if (!(audioStubReturnZero() & 0xFF)) {
            for (i = 0; i < D_main_bss_80141AD0; i++) {
                active |= isAudioSlotActive(i);
            }
        } else {
            active = 1;
        }
        D_main_bss_8013ACF4 = 0;
    }
    return active == 0;
}

struct UnkPoolPtr {
    void *unk00;
    u8 pad04[0x178];
};

struct UnkListNodeView {
    void *unk00;
    u8 pad04[0xC];
};

extern s32 D_main_bss_8013B040;
extern s32 D_main_bss_8013ACF0;
extern struct UnkPoolWord D_main_bss_8013D8A8[];
extern struct UnkPoolByte D_main_bss_8013D8AE[];
extern struct UnkPoolHalf D_main_bss_8013D8EC[];
extern struct UnkPoolByte D_main_bss_8013D8CE[];
extern struct UnkPoolWord D_main_bss_8013D8B0[];
extern struct UnkPoolWord D_main_bss_8013D8B8[];
extern struct UnkPoolWord D_main_bss_8013D8C4[];
extern struct UnkPoolWord D_main_bss_8013D8C8[];
extern struct UnkPoolByte D_main_bss_8013D8CC[];
extern struct UnkPoolByte D_main_bss_8013D8CD[];
extern struct UnkPoolByte D_main_bss_8013D93A[];
extern struct UnkPoolLfoWord D_main_bss_8013D9E8[];
extern struct UnkPoolLfoHalf D_main_bss_8013D9EC[];
extern struct UnkPoolWord D_main_bss_8013D9F4[];
extern struct UnkPoolHalf D_main_bss_8013D9F8[];
extern struct UnkPoolWord D_main_bss_8013D914[];
extern struct UnkPoolByte D_main_bss_8013D920[];
extern u8 D_main_bss_80142004;
extern s32 D_main_bss_80141E60;
extern s32 D_main_bss_80141E88;
extern struct UnkVoiceListNode D_main_bss_8013AD00[];
extern struct UnkListNodeView D_main_bss_8013AD04[];

void resetMusyXEngineState(s32 arg0) {
    s32 i;
    struct UnkVoiceListNode *prev;

    D_main_bss_8013B040 = 0x2800;
    D_main_bss_801440C0 = arg0;
    D_main_bss_8013ACF0 = 0x300;
    D_main_bss_801483C8 = 0;
    for (i = 0; i < 0x20; i++) {
        D_main_bss_8013D8E4[i].unk00 = -1;
        D_main_8013D880[i].unk00 = 0;
        D_main_bss_8013D8A4[i].unk00 = 0;
        D_main_bss_8013D8A8[i].unk00 = 0;
        D_main_bss_8013D8AE[i].unk00 = 0;
        D_main_bss_8013D8EC[i].unk00 = 0;
        D_main_bss_8013D8CE[i].unk00 = 0xFF;
        D_main_bss_8013D8B0[i].unk00 = 0;
        D_main_bss_8013D8B8[i].unk00 = 0x3F0000;
        D_main_bss_8013D8C4[i].unk00 = 0;
        D_main_bss_8013D8C8[i].unk00 = 0;
        D_main_bss_8013D8CC[i].unk00 = 0;
        D_main_bss_8013D8CD[i].unk00 = 0;
        D_main_bss_8013D939[i].unk000 = 0;
        D_main_bss_8013D93A[i].unk00 = 0x17;
        D_main_bss_8013D9E8[i].e[0].unk0 = 0;
        D_main_bss_8013D9EC[i].e[0].unk0 = 0;
        D_main_bss_8013D9F4[i].unk00 = 0;
        D_main_bss_8013D9F8[i].unk00 = 0;
        D_main_bss_8013D914[i].unk00 = 0x1F4;
        D_main_bss_8013D920[i].unk00 = 0;
    }
    for (i = 0; i < 0x20; i++) {
        D_main_bss_80141B18[i].unk00 = 0;
        D_main_bss_80141B1C[i].unk00 = 0;
        D_main_bss_80141B24[i].unk00 = 0;
        D_main_bss_80141B2C[i].unk00 = 4;
        D_main_bss_80141B30[i].unk00 = 0x7F0000;
    }
    D_main_bss_80142004 = 1;
    for (i = 7; i >= 0; i--) {
        D_main_bss_80141B2C[i + 23].unk00 = 0;
    }
    D_main_bss_80141E60 = 0x7F0000;
    D_main_bss_80141E88 = 0x7F0000;
    D_main_bss_8013ACF8 = 0;
    D_main_bss_8013AF00 = NULL;
    D_main_bss_8013AF04 = D_main_bss_8013AD00;
    prev = NULL;
    for (i = 0; i < 0x20; i++) {
        D_main_bss_8013AD04[i].unk00 = prev;
        if (prev != NULL) {
            prev->next = &D_main_bss_8013AD00[i];
        }
        prev = &D_main_bss_8013AD00[i];
    }
    prev->next = NULL;
}


inline void clearMusyXSequencerState(void) {
    s32 i;

    D_main_bss_8013C44C = 0;
    D_main_bss_8013AF0C = 0;
    D_main_bss_8013C450 = 0;
    D_main_bss_8013AF08 = 0;
    D_main_bss_80148C50 = 0;
    for (i = 0; i < 0x200; i++) {
        D_main_bss_8013C480[i].unk0 = 0;
        D_main_bss_8013C480[i].unk2 = 0;
    }
}

extern u8 D_main_bss_80140808[];

u8 *getMusyXStateTableIfActive(void) {
    if (gMusyXActiveFlag != 0) {
        return D_main_bss_80140808;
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
        factor5MutexAcquire();
        freeAudioScratchBuffer();
        factor5MutexRelease();
    }
}

extern u8 D_main_bss_80148C58[];

inline s32 initMusyXEngine(s32 arg0) {
    s32 i;
    u8 *p;

    resetSongSubsystemCounter();
    p = D_main_bss_80148C58;
    for (i = 15; i >= 0; i--) {
        p[i] = 0;
    }
    clearMusyXSequencerState();
    initSongSequencerPools();
    D_main_bss_8013ACF4 = 0;
    resetMusyXEngineState(arg0);
    clearStreamedVoiceFlags();
    reset3DAudioLists();
    gMusyXActiveFlag = 1;
    return 0;
}

extern u8 D_main_bss_8013B038;
extern u8 D_main_bss_80141AD1;
s32 initAudioSubsystem(s32 *, u8, u16, s32);
s32 reapplyAudioConfig(s32 *, u8, u16, s32);

s32 setDisplayMode(s32 arg0, u8 arg1, u8 arg2, u8 arg3, u16 arg4, s32 arg5) {
    s32 result;

    gMusyXActiveFlag = 0;
    if (arg1 < 0x21) {
        D_main_bss_80141AD0 = arg1;
    } else {
        D_main_bss_80141AD0 = 0x20;
    }
    D_main_bss_8013B038 = arg3;
    D_main_bss_80141AD1 = arg2;
    result = initAudioSubsystem(&arg0, D_main_bss_80141AD0, arg4, arg5);
    if (result == 0) {
        result = initMusyXEngine(arg0);
    }
    return result;
}

s32 reapplyDisplayMode(s32 arg0, u8 arg1, u8 arg2, u8 arg3, u16 arg4, s32 arg5) {
    s32 result;

    gMusyXActiveFlag = 0;
    if (arg1 < 0x21) {
        D_main_bss_80141AD0 = arg1;
    } else {
        D_main_bss_80141AD0 = 0x20;
    }
    D_main_bss_8013B038 = arg3;
    D_main_bss_80141AD1 = arg2;
    result = reapplyAudioConfig(&arg0, D_main_bss_80141AD0, arg4, arg5);
    if (result == 0) {
        result = initMusyXEngine(arg0);
    }
    return result;
}

extern void *volatile D_main_bss_8013AF14;
void shutdownAudioEngine(void);
void rs_free(void *);

void shutdownMusyXEngine(void) {
    if (gMusyXActiveFlag != 0) {
        shutdownAudioEngine();
        if (D_main_bss_8013AF14 != NULL) {
            rs_free(D_main_bss_8013AF14);
        }
        noopHandler_80099C44();
        gMusyXActiveFlag = 0;
    }
}

void musyxNoopStub(void) {
    if (gMusyXActiveFlag != 0) {
        waitForMusyXAudioTaskDone();
        if (D_main_bss_8013AF14 != NULL) {
            rs_free(D_main_bss_8013AF14);
        }
        noopHandler_80099C44();
        gMusyXActiveFlag = 0;
    }
}

u8 isMusyXActive(void) {
    return gMusyXActiveFlag;
}

INCLUDE_RODATA("asm/nonmatchings/main/84830", D_main_8003DD50);

INCLUDE_RODATA("asm/nonmatchings/main/84830", D_main_8003DD58);

INCLUDE_RODATA("asm/nonmatchings/main/84830", D_main_8003DD5C);

INCLUDE_RODATA("asm/nonmatchings/main/84830", D_main_8003DD60);

INCLUDE_RODATA("asm/nonmatchings/main/84830", D_main_8003DD64);

INCLUDE_RODATA("asm/nonmatchings/main/84830", D_main_8003DD68);

INCLUDE_RODATA("asm/nonmatchings/main/84830", D_main_8003DD70);

INCLUDE_RODATA("asm/nonmatchings/main/84830", D_main_8003DD74);

INCLUDE_RODATA("asm/nonmatchings/main/84830", D_main_8003DD78);

INCLUDE_RODATA("asm/nonmatchings/main/84830", D_main_8003DD7C);

INCLUDE_RODATA("asm/nonmatchings/main/84830", D_main_8003DD80);

INCLUDE_RODATA("asm/nonmatchings/main/84830", D_main_8003DD88);

INCLUDE_RODATA("asm/nonmatchings/main/84830", D_main_8003DD8C);

INCLUDE_RODATA("asm/nonmatchings/main/84830", D_main_8003DD90);

INCLUDE_RODATA("asm/nonmatchings/main/84830", D_main_8003DD98);

INCLUDE_RODATA("asm/nonmatchings/main/84830", D_main_8003DDA0);

INCLUDE_RODATA("asm/nonmatchings/main/84830", D_main_8003DDA8);

INCLUDE_RODATA("asm/nonmatchings/main/84830", D_main_8003DDB0);

INCLUDE_RODATA("asm/nonmatchings/main/84830", D_main_8003DDB8);

INCLUDE_RODATA("asm/nonmatchings/main/84830", D_main_8003DDC0);

INCLUDE_RODATA("asm/nonmatchings/main/84830", D_main_8003DDC8);

INCLUDE_RODATA("asm/nonmatchings/main/84830", D_main_8003DDD0);

INCLUDE_RODATA("asm/nonmatchings/main/84830", D_main_8003DDD8);

INCLUDE_RODATA("asm/nonmatchings/main/84830", D_main_8003DDE0);

INCLUDE_RODATA("asm/nonmatchings/main/84830", D_main_8003DDE8);

INCLUDE_RODATA("asm/nonmatchings/main/84830", D_main_8003DDF0);

INCLUDE_RODATA("asm/nonmatchings/main/84830", D_main_8003DDF8);

INCLUDE_RODATA("asm/nonmatchings/main/84830", D_main_8003DE00);

INCLUDE_RODATA("asm/nonmatchings/main/84830", D_main_8003DE08);

INCLUDE_RODATA("asm/nonmatchings/main/84830", D_main_8003DE10);

INCLUDE_RODATA("asm/nonmatchings/main/84830", D_main_8003DE18);

INCLUDE_RODATA("asm/nonmatchings/main/84830", D_main_8003DE1C);

INCLUDE_RODATA("asm/nonmatchings/main/84830", D_main_8003DE30);

INCLUDE_RODATA("asm/nonmatchings/main/84830", D_main_8003DE38);

INCLUDE_RODATA("asm/nonmatchings/main/84830", D_main_8003DE3C);

INCLUDE_RODATA("asm/nonmatchings/main/84830", D_main_8003DE40);

INCLUDE_RODATA("asm/nonmatchings/main/84830", D_main_8003DE44);

INCLUDE_RODATA("asm/nonmatchings/main/84830", D_main_8003DE48);

INCLUDE_RODATA("asm/nonmatchings/main/84830", D_main_8003DE50);

INCLUDE_RODATA("asm/nonmatchings/main/84830", D_main_8003DE58);

INCLUDE_RODATA("asm/nonmatchings/main/84830", D_main_8003DE60);

INCLUDE_ASM("asm/nonmatchings/main/84830", fake_func_8008ED6C);
