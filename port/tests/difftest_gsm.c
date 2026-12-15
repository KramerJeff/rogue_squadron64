#define _GNU_SOURCE
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>

#include "recomp_runtime.h"
#include "recomp_funcs.h"
#include "../src/audio/gsm.h"

#define CODE_START 0x8009D7D0u
#define CODE_SIZE 0x600u
#define RPE_VRAM 0x8009D7D0u
#define LTP_VRAM 0x8009D8C4u
#define STP_VRAM 0x8009DB44u
#define RPE_TABLE_RA 0x8009D7E8u
#define LTP_TABLE_RA 0x8009D8F4u
#define RETURN_ADDR 0x80000100u
#define STATE_ADDR 0x80300000u
#define ERP_ADDR 0x80301000u
#define XMC_ADDR 0x80302000u
#define OUT_ADDR 0x80303000u
#define DRP_ADDR 0x80304000u
#define STACK_ADDR 0x807F0000u
#define STATE_SIZE 0x18A
#define LOW_ADDR 0x30000000ul
#define LOW_SIZE 0x10000
#define SPEECH_ROM 0x583D90u
#define SPEECH_SIZE 3265508u
#define SPEECH_FRAMES 24

typedef struct Frame {
    s16 LARc[8];
    s16 Nc[4];
    s16 bc[4];
    s16 Mc[4];
    s16 xmaxc[4];
    s16 xmc[52];
} Frame;

static u8 *low;
static u8 *state;
static s16 *erp;
static s16 *xmc;
static s16 *out;
static s16 *drp;
static u32 reg[32];
static u32 lo_reg;
static int failures;
static long checks;
static u8 *speech;

static u32 rnd32(void) {
    return ((u32)rand() << 16) ^ (u32)rand();
}

static void set_reg(u32 r, u32 v) {
    if (r != 0) {
        reg[r] = v;
    }
}

static void bad_instruction(u32 pc, u32 ins) {
    fprintf(stderr, "FAIL: interpreter cannot run 0x%08X at 0x%08X\n", ins, pc);
    exit(1);
}

static void run_mips(u32 entry, u32 a0, u32 a1, u32 a2, u32 a3) {
    u32 pc = entry;
    u32 npc = entry + 4;
    long steps = 0;
    memset(reg, 0, sizeof(reg));
    lo_reg = 0;
    reg[4] = a0;
    reg[5] = a1;
    reg[6] = a2;
    reg[7] = a3;
    reg[29] = STACK_ADDR;
    reg[31] = RETURN_ADDR;
    while (pc != RETURN_ADDR) {
        u32 cur = pc;
        u32 ins, op, rs, rt, rd, sa, addr, btarget;
        s32 imm;
        int taken = 0;
        u32 target = 0;
        if (cur < CODE_START || cur >= CODE_START + CODE_SIZE || ++steps > 10000000) {
            fprintf(stderr, "FAIL: interpreter left the GSM code at 0x%08X\n", cur);
            exit(1);
        }
        ins = rs64_recomp_load32(cur);
        op = ins >> 26;
        rs = (ins >> 21) & 31;
        rt = (ins >> 16) & 31;
        rd = (ins >> 11) & 31;
        sa = (ins >> 6) & 31;
        imm = (s16)(ins & 0xFFFF);
        addr = reg[rs] + (u32)imm;
        btarget = cur + 4 + ((u32)imm << 2);
        pc = npc;
        npc += 4;
        switch (op) {
        case 0x00:
            switch (ins & 63) {
            case 0x00:
                set_reg(rd, reg[rt] << sa);
                break;
            case 0x03:
                set_reg(rd, (u32)((s32)reg[rt] >> sa));
                break;
            case 0x04:
                set_reg(rd, reg[rt] << (reg[rs] & 31));
                break;
            case 0x07:
                set_reg(rd, (u32)((s32)reg[rt] >> (reg[rs] & 31)));
                break;
            case 0x08:
                taken = 1;
                target = reg[rs];
                break;
            case 0x09:
                taken = 1;
                target = reg[rs];
                set_reg(rd, cur + 8);
                break;
            case 0x12:
                set_reg(rd, lo_reg);
                break;
            case 0x18:
                lo_reg = (u32)((s64)(s32)reg[rs] * (s64)(s32)reg[rt]);
                break;
            case 0x21:
                set_reg(rd, reg[rs] + reg[rt]);
                break;
            case 0x23:
                set_reg(rd, reg[rs] - reg[rt]);
                break;
            case 0x25:
                set_reg(rd, reg[rs] | reg[rt]);
                break;
            default:
                bad_instruction(cur, ins);
            }
            break;
        case 0x01:
            switch (rt) {
            case 0x00:
                taken = (s32)reg[rs] < 0;
                break;
            case 0x01:
                taken = (s32)reg[rs] >= 0;
                break;
            case 0x10:
                taken = (s32)reg[rs] < 0;
                set_reg(31, cur + 8);
                break;
            case 0x11:
                taken = (s32)reg[rs] >= 0;
                set_reg(31, cur + 8);
                break;
            default:
                bad_instruction(cur, ins);
            }
            target = btarget;
            break;
        case 0x04:
            taken = reg[rs] == reg[rt];
            target = btarget;
            break;
        case 0x05:
            taken = reg[rs] != reg[rt];
            target = btarget;
            break;
        case 0x06:
            taken = (s32)reg[rs] <= 0;
            target = btarget;
            break;
        case 0x07:
            taken = (s32)reg[rs] > 0;
            target = btarget;
            break;
        case 0x09:
            set_reg(rt, reg[rs] + (u32)imm);
            break;
        case 0x0C:
            set_reg(rt, reg[rs] & (ins & 0xFFFF));
            break;
        case 0x0D:
            set_reg(rt, reg[rs] | (ins & 0xFFFF));
            break;
        case 0x20:
            set_reg(rt, (u32)(s32)(s8)rs64_recomp_load8(addr));
            break;
        case 0x21:
            set_reg(rt, (u32)(s32)(s16)rs64_recomp_load16(addr));
            break;
        case 0x23:
            set_reg(rt, rs64_recomp_load32(addr));
            break;
        case 0x25:
            set_reg(rt, rs64_recomp_load16(addr));
            break;
        case 0x29:
            rs64_recomp_store16(addr, (u16)reg[rt]);
            break;
        case 0x2B:
            rs64_recomp_store32(addr, reg[rt]);
            break;
        default:
            bad_instruction(cur, ins);
        }
        if (taken) {
            npc = target;
        }
    }
}

static void run_recomp(void (*f)(uint8_t *, recomp_context *), u32 ra, u32 a0, u32 a1, u32 a2, u32 a3) {
    recomp_context ctx;
    rs64_recomp_init(&ctx);
    ctx.r4 = rs64_recomp_addr(a0);
    ctx.r5 = rs64_recomp_addr(a1);
    ctx.r6 = rs64_recomp_addr(a2);
    ctx.r7 = rs64_recomp_addr(a3);
    ctx.r31 = rs64_recomp_addr(ra);
    f(rs64_recomp_rdram, &ctx);
}

static u32 field_width(u32 off) {
    return off >= 0x140 && off < 0x160 ? 4 : 2;
}

static void state_to_rdram(void) {
    u32 off;
    for (off = 0; off < STATE_SIZE; off += field_width(off)) {
        if (field_width(off) == 4) {
            u32 v;
            memcpy(&v, state + off, 4);
            rs64_recomp_store32(STATE_ADDR + off, v);
        } else {
            u16 v;
            memcpy(&v, state + off, 2);
            rs64_recomp_store16(STATE_ADDR + off, v);
        }
    }
}

static void put16(u32 addr, const s16 *src, u32 n) {
    u32 i;
    for (i = 0; i < n; i++) {
        rs64_recomp_store16(addr + i * 2, (u16)src[i]);
    }
}

static void get16(u32 addr, s16 *dst, u32 n) {
    u32 i;
    for (i = 0; i < n; i++) {
        dst[i] = (s16)rs64_recomp_load16(addr + i * 2);
    }
}

static void fail(const char *name, const char *what, u32 index, u32 want, u32 got) {
    if (failures < 12) {
        fprintf(stderr, "FAIL %s: %s 0x%X original 0x%X, C 0x%X\n", name, what, index, want, got);
    }
    failures++;
}

static int compare16(const char *name, const char *what, u32 addr, const s16 *got, u32 n) {
    u32 i;
    for (i = 0; i < n; i++) {
        u16 want = rs64_recomp_load16(addr + i * 2);
        if (want != (u16)got[i]) {
            fail(name, what, i, want, (u16)got[i]);
            return 1;
        }
    }
    return 0;
}

static int compare_state(const char *name) {
    u32 off;
    for (off = 0; off < STATE_SIZE; off += field_width(off)) {
        u32 want, got = 0;
        if (field_width(off) == 4) {
            want = rs64_recomp_load32(STATE_ADDR + off);
            memcpy(&got, state + off, 4);
        } else {
            u16 g;
            want = rs64_recomp_load16(STATE_ADDR + off);
            memcpy(&g, state + off, 2);
            got = g;
        }
        if (want != got) {
            fail(name, "state offset", off, want, got);
            return 1;
        }
    }
    return 0;
}

static s16 *state16(u32 off) {
    return (s16 *)(state + off);
}

static s32 *state32(u32 off) {
    return (s32 *)(state + off);
}

static s16 rnd_s16(int wide) {
    switch (rand() % 8) {
    case 0:
        return wide ? (s16)-0x8000 : 0;
    case 1:
        return 0x7FFF;
    default:
        return wide ? (s16)rnd32() : (s16)((s32)(rnd32() % 0x2000) - 0x1000);
    }
}

static void random_state(int wide) {
    u32 i;
    for (i = 0; i < 0x140; i += 2) {
        *state16(i) = rnd_s16(wide);
    }
    for (i = 0x140; i < 0x160; i += 4) {
        *state32(i) = wide ? (s32)rnd32() : (s32)rnd_s16(0);
    }
    for (i = 0x160; i < STATE_SIZE; i += 2) {
        *state16(i) = rnd_s16(wide);
    }
    *state16(0x166) = (s16)(rnd32() % 121);
    *state16(0x188) = (s16)(rand() % 4 == 0 ? (s16)rnd32() : rand() % 2);
}

static void check_rpe(s16 xmaxc, s16 mc, int wide) {
    s16 in[13];
    s16 junk[40];
    s16 want_xmc[13];
    s16 want_erp[40];
    u32 i;
    for (i = 0; i < 13; i++) {
        in[i] = wide ? (s16)rnd32() : (s16)(rnd32() & 7);
    }
    for (i = 0; i < 40; i++) {
        junk[i] = (s16)rnd32();
    }
    put16(XMC_ADDR, in, 13);
    put16(ERP_ADDR, junk, 40);
    run_recomp(recomp_decodeGsmRpe, RPE_TABLE_RA, (u32)(s32)xmaxc, (u32)(s32)mc, XMC_ADDR, ERP_ADDR);
    get16(XMC_ADDR, want_xmc, 13);
    get16(ERP_ADDR, want_erp, 40);
    put16(XMC_ADDR, in, 13);
    put16(ERP_ADDR, junk, 40);
    run_mips(RPE_VRAM, (u32)(s32)xmaxc, (u32)(s32)mc, XMC_ADDR, ERP_ADDR);
    if (compare16("interpreter decodeGsmRpe", "xMc", XMC_ADDR, want_xmc, 13) == 0) {
        compare16("interpreter decodeGsmRpe", "erp", ERP_ADDR, want_erp, 40);
    }
    memcpy(xmc, in, sizeof(in));
    memcpy(erp, junk, sizeof(junk));
    decodeGsmRpe(xmaxc, mc, (u8 *)xmc, erp);
    checks++;
    if (compare16("decodeGsmRpe", "xMc", XMC_ADDR, xmc, 13) == 0) {
        compare16("decodeGsmRpe", "erp", ERP_ADDR, erp, 40);
    }
}

static void check_ltp(s16 nc, s16 bc, int wide) {
    s16 in[40];
    u16 interp[STATE_SIZE / 2];
    u32 i;
    for (i = 0; i < 40; i++) {
        in[i] = rnd_s16(wide);
    }
    random_state(wide);
    state_to_rdram();
    put16(ERP_ADDR, in, 40);
    run_mips(LTP_VRAM, STATE_ADDR, (u32)(s32)nc, (u32)(s32)bc, ERP_ADDR);
    for (i = 0; i < STATE_SIZE / 2; i++) {
        interp[i] = rs64_recomp_load16(STATE_ADDR + i * 2);
    }
    state_to_rdram();
    run_recomp(recomp_filterGsmLongTermSynthesis, LTP_TABLE_RA, STATE_ADDR, (u32)(s32)nc, (u32)(s32)bc, ERP_ADDR);
    for (i = 0; i < STATE_SIZE / 2; i++) {
        if (interp[i] != rs64_recomp_load16(STATE_ADDR + i * 2)) {
            fail("interpreter filterGsmLongTermSynthesis", "state offset", i * 2, rs64_recomp_load16(STATE_ADDR + i * 2),
                 interp[i]);
            break;
        }
    }
    memcpy(erp, in, sizeof(in));
    filterGsmLongTermSynthesis((s32)(uintptr_t)state, nc, bc, erp);
    checks++;
    compare_state("filterGsmLongTermSynthesis");
}

static void check_stp(int wide, int separate) {
    s16 in[160];
    s16 junk[160];
    u32 i;
    random_state(wide);
    for (i = 0; i < 160; i++) {
        in[i] = rnd_s16(wide);
        junk[i] = (s16)rnd32();
    }
    if (separate) {
        memcpy(drp, in, sizeof(in));
        put16(DRP_ADDR, in, 160);
    }
    memcpy(out, junk, sizeof(junk));
    put16(OUT_ADDR, junk, 160);
    state_to_rdram();
    run_mips(STP_VRAM, STATE_ADDR, separate ? DRP_ADDR : STATE_ADDR, OUT_ADDR, 0);
    synthesizeGsmShortTermPhases((s32)(uintptr_t)state, (s32)(uintptr_t)(separate ? (u8 *)drp : state),
                                 (s32)(uintptr_t)out);
    checks++;
    if (compare_state("synthesizeGsmShortTermPhases") == 0) {
        compare16("synthesizeGsmShortTermPhases", "s", OUT_ADDR, out, 160);
    }
}

static void lar_to_larpp(s16 *p, const s16 *LARc) {
    p[0] = (((((LARc[0] - 0x20) << 10) * 0x3333) + 0x4000) >> 15) * 2;
    p[1] = (((((LARc[1] - 0x20) << 10) * 0x3333) + 0x4000) >> 15) * 2;
    p[2] = (((((LARc[2] << 10) - 0x5000) * 0x3333) + 0x4000) >> 15) * 2;
    p[3] = (((((LARc[3] << 10) - 0x2C00) * 0x3333) + 0x4000) >> 15) * 2;
    p[4] = (((((LARc[4] << 10) - 0x20BC) * 0x4B17) + 0x4000) >> 15) * 2;
    p[5] = (((((LARc[5] << 10) - 0x1200) * 0x4444) + 0x4000) >> 15) * 2;
    p[6] = ((((((LARc[6] - 4) << 10) + 0x2AA) * 0x7ADE) + 0x4000) >> 15) * 2;
    p[7] = (((((LARc[7] << 10) - 0x710) * 0x740C) + 0x4000) >> 15) * 2;
}

static void reset_stream(void) {
    memset(state, 0, STATE_SIZE);
    *state16(0x166) = 0x28;
    state_to_rdram();
}

static int decode_frame(const Frame *f, const char *name) {
    s16 larpp[8];
    u32 i;
    s32 j;
    memcpy(xmc, f->xmc, sizeof(f->xmc));
    put16(XMC_ADDR, f->xmc, 52);
    for (i = 0; i < 4; i++) {
        run_mips(RPE_VRAM, (u32)(s32)f->xmaxc[i], (u32)(s32)f->Mc[i], XMC_ADDR + i * 0x1A, ERP_ADDR);
        run_mips(LTP_VRAM, STATE_ADDR, (u32)(s32)f->Nc[i], (u32)(s32)f->bc[i], ERP_ADDR);
        decodeGsmRpe(f->xmaxc[i], f->Mc[i], (u8 *)xmc + i * 0x1A, erp);
        filterGsmLongTermSynthesis((s32)(uintptr_t)state, f->Nc[i], f->bc[i], erp);
    }
    lar_to_larpp(larpp, f->LARc);
    j = (s16)rs64_recomp_load16(STATE_ADDR + 0x188);
    put16(STATE_ADDR + 0x168 + j * 16, larpp, 8);
    memcpy(state + 0x168 + *state16(0x188) * 16, larpp, sizeof(larpp));
    run_mips(STP_VRAM, STATE_ADDR, STATE_ADDR, OUT_ADDR, 0);
    synthesizeGsmShortTermPhases((s32)(uintptr_t)state, (s32)(uintptr_t)state, (s32)(uintptr_t)out);
    rs64_recomp_store16(STATE_ADDR + 0x188, (u16)(j ^ 1));
    *state16(0x188) ^= 1;
    checks++;
    if (compare16(name, "xMc", XMC_ADDR, xmc, 52) != 0 || compare_state(name) != 0 ||
        compare16(name, "s", OUT_ADDR, out, 160) != 0) {
        return 1;
    }
    return 0;
}

static void random_frame(Frame *f) {
    static const int widths[8] = {6, 6, 5, 5, 4, 4, 3, 3};
    u32 i;
    for (i = 0; i < 8; i++) {
        f->LARc[i] = (s16)(rnd32() & ((1u << widths[i]) - 1));
    }
    for (i = 0; i < 4; i++) {
        f->Nc[i] = (s16)(rnd32() & 0x7F);
        f->bc[i] = (s16)(rnd32() & 3);
        f->Mc[i] = (s16)(rnd32() & 3);
        f->xmaxc[i] = (s16)(rnd32() & 0x3F);
    }
    for (i = 0; i < 52; i++) {
        f->xmc[i] = (s16)(rnd32() & 7);
    }
    if (rand() % 16 == 0) {
        for (i = 0; i < 8; i++) {
            f->LARc[i] = rand() % 2 ? (s16)((1u << widths[i]) - 1) : 0;
        }
        for (i = 0; i < 4; i++) {
            f->xmaxc[i] = 63;
            f->bc[i] = 3;
        }
        for (i = 0; i < 52; i++) {
            f->xmc[i] = rand() % 2 ? 7 : 0;
        }
    }
}

static int load_speech(void) {
    FILE *fp = fopen(RS64_TYLER_ROM, "rb");
    int ok;
    speech = malloc(SPEECH_SIZE);
    ok = fp != NULL && speech != NULL && fseek(fp, (long)SPEECH_ROM, SEEK_SET) == 0 &&
         fread(speech, 1, SPEECH_SIZE, fp) == SPEECH_SIZE;
    if (fp != NULL) {
        fclose(fp);
    }
    return ok;
}

static u32 be32(u32 off) {
    return ((u32)speech[off] << 24) | ((u32)speech[off + 1] << 16) | ((u32)speech[off + 2] << 8) | speech[off + 3];
}

typedef struct Bits {
    u32 base;
    u32 end;
    u32 pos;
    int bad;
} Bits;

static s16 get_bits(Bits *b, u32 n) {
    u32 v = 0;
    u32 i;
    for (i = 0; i < n; i++, b->pos++) {
        u32 at = b->base + (b->pos >> 5) * 4;
        if (at + 4 > b->end) {
            b->bad = 1;
            return 0;
        }
        v |= ((be32(at) >> (b->pos & 31)) & 1) << i;
    }
    return (s16)v;
}

static long recorded_frames(void) {
    static const int lar_bits[8] = {6, 6, 5, 5, 4, 4, 3, 3};
    u32 count, s;
    long frames = 0;
    if (!load_speech()) {
        fprintf(stderr, "note: speech file not readable, recorded frames skipped\n");
        return -1;
    }
    count = be32(0);
    if (count == 0 || count > 4096 || 4 + count * 4 > SPEECH_SIZE) {
        fprintf(stderr, "note: speech file header unexpected, recorded frames skipped\n");
        return -1;
    }
    for (s = 0; s < count && failures == 0; s++) {
        Bits b;
        u32 left, run = 0, silence = 0, k;
        b.base = be32(4 + s * 4) & 0xFFFFFF;
        b.end = s + 1 < count ? (be32(8 + s * 4) & 0xFFFFFF) : SPEECH_SIZE;
        if (b.base + 12 > b.end || b.end > SPEECH_SIZE) {
            continue;
        }
        b.pos = 0x60;
        b.bad = 0;
        left = be32(b.base + 4) >> 16;
        reset_stream();
        for (k = 0; k < left && k < SPEECH_FRAMES && !b.bad; k++) {
            Frame f;
            u32 i;
            if (run == 0 && silence == 0) {
                if (get_bits(&b, 1)) {
                    silence = (u32)get_bits(&b, 4) + 1;
                } else {
                    run = (u32)get_bits(&b, 7) + 1;
                }
            }
            if (silence != 0) {
                silence--;
                continue;
            }
            for (i = 0; i < 8; i++) {
                f.LARc[i] = get_bits(&b, lar_bits[i]);
            }
            for (i = 0; i < 4; i++) {
                u32 m;
                f.Nc[i] = get_bits(&b, 7);
                f.bc[i] = get_bits(&b, 2);
                f.Mc[i] = get_bits(&b, 2);
                f.xmaxc[i] = get_bits(&b, 6);
                for (m = 0; m < 13; m++) {
                    f.xmc[i * 13 + m] = get_bits(&b, 3);
                }
            }
            run--;
            if (b.bad) {
                break;
            }
            if (decode_frame(&f, "recorded frame") != 0) {
                fprintf(stderr, "  at speech clip %u frame %u\n", s, k);
                break;
            }
            frames++;
        }
    }
    return frames;
}

static void load_code(void) {
    u32 words[CODE_SIZE / 4];
    if (rs64_recomp_rom_words(CODE_START, CODE_SIZE, words) != 0) {
        fprintf(stderr, "SKIP: cannot read the matching ROM\n");
        exit(77);
    }
}

int main(void) {
    int i, x, m, n;
    long recorded;
    low = mmap((void *)LOW_ADDR, LOW_SIZE, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE,
               -1, 0);
    if (low == MAP_FAILED || (uintptr_t)low != LOW_ADDR) {
        fprintf(stderr, "FAIL: cannot map test memory below 4 GB\n");
        return 1;
    }
    state = low;
    erp = (s16 *)(low + 0x1000);
    xmc = (s16 *)(low + 0x2000);
    out = (s16 *)(low + 0x3000);
    drp = (s16 *)(low + 0x4000);
    load_code();
    srand(1);
    for (x = 0; x < 64; x++) {
        for (m = 0; m < 4; m++) {
            for (i = 0; i < 8; i++) {
                check_rpe((s16)x, (s16)m, i >= 6);
            }
        }
    }
    for (n = 0; n < 128; n++) {
        for (m = 0; m < 4; m++) {
            check_ltp((s16)n, (s16)m, n & 1);
        }
    }
    for (i = 0; i < 4000; i++) {
        check_ltp((s16)(rnd32() & 0x7F), (s16)(rnd32() & 3), i & 1);
        check_stp(i & 1, (i >> 1) & 1);
    }
    for (n = 0; n < 6 && failures == 0; n++) {
        reset_stream();
        for (i = 0; i < 500; i++) {
            Frame f;
            random_frame(&f);
            if (decode_frame(&f, "random frame") != 0) {
                fprintf(stderr, "  at random stream %d frame %d\n", n, i);
                break;
            }
        }
    }
    recorded = failures == 0 ? recorded_frames() : 0;
    fprintf(stderr, "%ld checks, %ld recorded frames, %d failures\n", checks, recorded, failures);
    return failures != 0;
}
