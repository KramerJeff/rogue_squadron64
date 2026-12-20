#include <stdint.h>

#include "gsm.h"

#define GSM_DP0 0x000
#define GSM_V 0x140
#define GSM_MSR 0x164
#define GSM_NRP 0x166
#define GSM_LARPP 0x168
#define GSM_J 0x188

static const u16 gsm_qlb[4] = {3277, 11469, 21299, 32767};
static unsigned int frames_decoded;

unsigned int rs64_gsm_frames(void) {
    return __atomic_load_n(&frames_decoded, __ATOMIC_RELAXED);
}

static u8 *host_ptr(intptr_t addr) {
    return (u8 *)addr;
}

static s32 mult_r(s32 a, s32 b) {
    return (s32)((u32)a * (u32)b + 0x4000u) >> 15;
}

void decodeGsmRpe(s16 xmaxc, s16 Mc, u8 *xMc, void *erp) {
    s16 *xm = (s16 *)xMc;
    s16 *ep = (s16 *)erp;
    s32 exp, mant, temp1, temp2, i;
    u32 temp3;
    if (xmaxc <= 7) {
        exp = 0;
        mant = xmaxc & 7;
        while (mant <= 7) {
            mant = (mant << 1) | 1;
            exp--;
        }
        mant -= 8;
    } else {
        exp = (xmaxc - 8) >> 3;
        mant = xmaxc & 7;
    }
    temp1 = (mant << 11) + 0x47FF;
    temp2 = 6 - exp;
    temp3 = 1u << ((temp2 - 1) & 31);
    for (i = 0; i < 13; i++) {
        s32 temp = (s32)(((u32)xm[i] << 13) - 0x7000u);
        temp = mult_r(temp, temp1);
        xm[i] = (s16)((s32)((u32)temp + temp3) >> (temp2 & 31));
    }
    for (i = 0; i < 40; i++) {
        ep[i] = 0;
    }
    for (i = 0; i < 13; i++) {
        ep[Mc + 3 * i] = xm[i];
    }
}

void filterGsmLongTermSynthesis(intptr_t S, s16 Nc, s16 bc, void *erp) {
    u8 *st = host_ptr(S);
    s16 *dp0 = (s16 *)(st + GSM_DP0);
    s16 *ep = (s16 *)erp;
    s16 *nrp = (s16 *)(st + GSM_NRP);
    s32 brp, nr, k;
    if (Nc >= 40 && Nc <= 120) {
        *nrp = Nc;
    }
    nr = *nrp;
    brp = gsm_qlb[bc & 3];
    for (k = 0; k < 120; k++) {
        dp0[k] = dp0[k + 40];
    }
    for (k = 0; k < 40; k++) {
        dp0[120 + k] = (s16)(mult_r(dp0[120 - nr + k], brp) + ep[k]);
    }
}

static s32 lar_to_rp(s32 lar) {
    s32 neg = lar < 0;
    s32 temp = neg ? -lar : lar;
    if (temp < 11059) {
        temp <<= 1;
    } else if (temp < 20070) {
        temp += 11059;
    } else {
        temp = (temp >> 2) + 26112;
    }
    if (temp > 0x7FFF) {
        temp = 0x7FFF;
    }
    return (s16)(neg ? -temp : temp);
}

static s32 lar_interpolate(s32 phase, s32 cur, s32 prev) {
    switch (phase) {
    case 0:
        return (cur >> 2) + (prev >> 1) + (prev >> 2);
    case 1:
        return (cur >> 1) + (prev >> 1);
    case 2:
        return (cur >> 2) + (cur >> 1) + (prev >> 2);
    default:
        return cur;
    }
}

static void lattice(s32 *v, s32 *msr, const s32 *rp, const s16 *drp, s16 *s, s32 n) {
    s32 k, i;
    for (k = 0; k < n; k++) {
        s32 sri = drp[k];
        u32 out;
        s32 over;
        sri = (s32)((u32)sri - (u32)mult_r(v[7], rp[7]));
        for (i = 6; i >= 0; i--) {
            sri = (s32)((u32)sri - (u32)mult_r(v[i], rp[i]));
            v[i + 1] = (s32)((u32)mult_r(rp[i], sri) + (u32)v[i]);
        }
        v[0] = sri;
        sri = (s32)((u32)sri + (u32)mult_r(0x6E14, *msr));
        *msr = sri;
        out = (u32)sri << 1;
        over = (((s32)out >> 15) + 1) >> 1;
        if (over != 0) {
            out = over < 0 ? 0xFFFF8000u : 0x7FFFu;
        }
        s[k] = (s16)(out & 0xFFF8);
    }
}

void synthesizeGsmShortTermPhases(intptr_t S, intptr_t drp, intptr_t s) {
    static const s32 starts[4] = {0, 13, 27, 40};
    static const s32 counts[4] = {13, 14, 13, 120};
    u8 *st = host_ptr(S);
    s16 *in = (s16 *)host_ptr(drp);
    s16 *outp = (s16 *)host_ptr(s);
    s32 *v = (s32 *)(st + GSM_V);
    s16 j = *(s16 *)(st + GSM_J);
    const s16 *cur = (const s16 *)(st + GSM_LARPP + (j != 0 ? 16 : 0));
    const s16 *prev = (const s16 *)(st + GSM_LARPP + (j != 0 ? 0 : 16));
    s32 msr = *(s16 *)(st + GSM_MSR);
    s32 phase, i;
    for (phase = 0; phase < 4; phase++) {
        s32 rp[8];
        for (i = 0; i < 8; i++) {
            rp[i] = lar_to_rp(lar_interpolate(phase, cur[i], prev[i]));
        }
        lattice(v, &msr, rp, in + starts[phase], outp + starts[phase], counts[phase]);
    }
    *(s16 *)(st + GSM_MSR) = (s16)msr;
    __atomic_add_fetch(&frames_decoded, 1, __ATOMIC_RELAXED);
}
