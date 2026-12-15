#include "musyx_frame.h"

RS64Synth rs64_synth;

static s32 trunc_w_d(f64 x) {
    if (x >= 2147483648.0) {
        return 0x7FFFFFFF;
    }
    if (x <= -2147483649.0 || x != x) {
        return (s32)0x80000000;
    }
    return (s32)x;
}

static s32 ceil_w_d(f64 x) {
    s32 t = trunc_w_d(x);
    if ((f64)t < x && t != 0x7FFFFFFF) {
        t++;
    }
    return t;
}

static s32 trunc_w_s(f32 x) {
    return trunc_w_d((f64)x);
}

static u32 trunc_u32(f64 x) {
    if (x >= 2147483648.0) {
        return (u32)trunc_w_d(x - 2147483648.0) | 0x80000000u;
    }
    return (u32)trunc_w_d(x);
}

u32 musyx_position_word(f64 x) {
    return trunc_u32(x);
}

f64 truncDouble(f64 x) {
    return (f64)trunc_w_d(x);
}

f64 ceilDouble(f64 x) {
    return (f64)ceil_w_d(x);
}

void advanceVolumeFadeEnvelope(RS64MusyxVoice *v, u16 samples, u8 *active) {
    u32 step = ((u32)samples * 32000u / rs64_synth.frequency) << 11;
    f32 ratio;
    if (v->keyOn == 0 && v->envState != 3) {
        v->envState = 3;
        v->envTarget = 0.0f;
        v->envDelta = 0;
        v->envStart = v->envLevel;
        v->envTime = v->adsrRelease;
    } else if ((v->envDelta >> 16) >= v->envTime) {
        switch (v->envState) {
        case 0:
            v->envState = 1;
            v->envDelta = 0;
            v->envStart = 1.0f;
            v->envTarget = v->adsrSustain;
            v->envTime = v->adsrDecay;
            break;
        case 1:
            v->envState = 2;
            v->envStart = v->adsrSustain;
            v->envTarget = v->adsrSustain;
            v->envLevel = v->adsrSustain;
            return;
        case 3:
            *active = 0;
            v->envLevel = 0.0f;
            return;
        }
    }
    if (v->envTime != 0) {
        ratio = (f32)(f64)v->envDelta / (f32)(s32)((u32)v->envTime << 16);
    } else {
        ratio = 1.0f;
    }
    v->envLevel = (v->envTarget - v->envStart) * ratio + v->envStart;
    v->envDelta += step;
}

static void unlink_stream_block(RS64StreamBlock *b) {
    RS64StreamBlock *next = RS64_PTR(RS64StreamBlock, b->next);
    RS64StreamBlock *prev = RS64_PTR(RS64StreamBlock, b->prev);
    if (next != NULL) {
        next->prev = b->prev;
    }
    if (prev != NULL) {
        prev->next = b->next;
    } else {
        rs64_synth.streamBack = next;
    }
}

static void push_stream_front(RS64StreamBlock *b) {
    RS64StreamBlock *front = rs64_synth.streamFront;
    rs64_synth.streamFront = b;
    front->next = RS64_ADDR(b);
    b->prev = RS64_ADDR(front);
    b->next = 0;
}

void moveSampleBlockToFront(RS64StreamBlock *b) {
    if (b == rs64_synth.streamFront) {
        return;
    }
    unlink_stream_block(b);
    push_stream_front(b);
}

RS64StreamBlock *recycleSampleStreamBlock(void) {
    RS64StreamBlock *b = rs64_synth.streamFree;
    RS64StreamBlock *front;
    if (b != NULL) {
        RS64StreamBlock *next = RS64_PTR(RS64StreamBlock, b->next);
        rs64_synth.streamFree = next;
        if (next != NULL) {
            next->prev = 0;
        }
        front = rs64_synth.streamFront;
        if (front != NULL) {
            b->next = 0;
            b->prev = RS64_ADDR(front);
            front->next = RS64_ADDR(b);
        } else {
            RS64StreamBlock *back = rs64_synth.streamBack;
            b->next = RS64_ADDR(back);
            if (back != NULL) {
                back->prev = RS64_ADDR(b);
            }
            rs64_synth.streamBack = b;
        }
        rs64_synth.streamFront = b;
        return b;
    }
    b = rs64_synth.streamBack;
    if (b == rs64_synth.streamFront) {
        return b;
    }
    unlink_stream_block(b);
    push_stream_front(b);
    return b;
}

static RS64DmaJob *next_job(void) {
    return &rs64_synth.dmaJobs[rs64_synth.dmaJobCount];
}

u32 acquireSampleStreamBlock(u32 sampleAddr) {
    RS64DecodeBlock *b;
    RS64DmaJob *job;
    for (b = rs64_synth.decodeUsed; b != NULL; b = RS64_PTR(RS64DecodeBlock, b->next)) {
        if (b->sampleAddr == sampleAddr) {
            b->framesLeft = 2;
            return b->buf;
        }
    }
    b = rs64_synth.decodeFree;
    if (b != NULL) {
        RS64DecodeBlock *next = RS64_PTR(RS64DecodeBlock, b->next);
        rs64_synth.decodeFree = next;
        if (next != NULL) {
            next->prev = 0;
        }
        if (rs64_synth.decodeUsed != NULL) {
            rs64_synth.decodeUsed->prev = RS64_ADDR(b);
        }
        b->next = RS64_ADDR(rs64_synth.decodeUsed);
        rs64_synth.decodeUsed = b;
    } else {
        for (b = rs64_synth.decodeUsed; b != NULL; b = RS64_PTR(RS64DecodeBlock, b->next)) {
            if (b->framesLeft == 0) {
                break;
            }
        }
    }
    b->framesLeft = 2;
    b->sampleAddr = sampleAddr;
    job = next_job();
    job->devAddr = sampleAddr;
    job->size = RS64_DECODE_BLOCK_BYTES;
    rs64_synth.dmaJobCount++;
    job->vAddr = RS64_PTR(void, b->buf);
    return b->buf;
}

static void add_job(RS64StreamBlock *b, u32 size) {
    RS64DmaJob *job = next_job();
    job->devAddr = b->start + b->filled;
    job->size = (s32)size;
    job->vAddr = RS64_PTR(void, b->buf + b->filled);
    rs64_synth.dmaJobCount++;
}

void fillSampleStreamRange(RS64StreamRange *out, u32 start, u32 length, u32 sampleAddr) {
    u32 frame[16] = {0};
    u32 *ptr = frame;
    u32 *len = frame + 2;
    u32 *at = frame + 4;
    u16 n = 0;
    u32 left = length;
    RS64StreamBlock *b = rs64_synth.streamFront;
    while (b != NULL) {
        RS64StreamBlock *prev = RS64_PTR(RS64StreamBlock, b->prev);
        u32 end;
        u32 blockEnd;
        u32 filledEnd;
        if (b->sampleAddr != sampleAddr) {
            b = prev;
            continue;
        }
        end = start + left;
        if (!(b->start < end)) {
            b = prev;
            continue;
        }
        blockEnd = b->start + RS64_STREAM_BLOCK_BYTES;
        if (!(start < blockEnd)) {
            b = prev;
            continue;
        }
        if (b->filled != RS64_STREAM_BLOCK_BYTES) {
            filledEnd = b->start + b->filled;
            if (filledEnd < end) {
                u32 size;
                if (end < blockEnd) {
                    size = (end - filledEnd + 0xFF) & 0xFFFFFF00u;
                } else {
                    size = RS64_STREAM_BLOCK_BYTES - b->filled;
                }
                add_job(b, size);
                b->filled += size;
            }
        }
        moveSampleBlockToFront(b);
        if (start < b->start) {
            u32 cut = left - (b->start - start);
            ptr[n] = b->buf;
            at[n] = b->start;
            len[n] = cut;
            n++;
            left -= cut;
            b = prev;
            continue;
        }
        if (b->start + b->filled < start + left) {
            u32 cut = b->start + b->filled - start;
            at[n] = start;
            ptr[n] = b->buf + (start - b->start);
            len[n] = cut;
            n++;
            left -= cut;
            start = b->start + b->filled;
            b = prev;
            continue;
        }
        len[n] = left;
        at[n] = start;
        ptr[n] = b->buf + (start - b->start);
        n++;
        left = 0;
        break;
    }
    if (left != 0) {
        u32 into = (start - sampleAddr) % RS64_STREAM_BLOCK_BYTES;
        do {
            u32 total;
            b = recycleSampleStreamBlock();
            b->start = start - into;
            b->sampleAddr = sampleAddr;
            total = left + into;
            if (total > RS64_STREAM_BLOCK_BYTES) {
                RS64DmaJob *job = next_job();
                b->filled = RS64_STREAM_BLOCK_BYTES;
                job->devAddr = b->start;
                job->size = RS64_STREAM_BLOCK_BYTES;
                job->vAddr = RS64_PTR(void, b->buf);
                rs64_synth.dmaJobCount++;
                ptr[n] = b->buf + into;
                len[n] = RS64_STREAM_BLOCK_BYTES - into;
                at[n] = b->start + into;
                n++;
                start -= into - RS64_STREAM_BLOCK_BYTES;
                left = left - RS64_STREAM_BLOCK_BYTES + into;
            } else {
                RS64DmaJob *job = next_job();
                b->filled = (total + 0xFF) & 0xFFFFFF00u;
                job->devAddr = b->start;
                job->size = (s32)b->filled;
                job->vAddr = RS64_PTR(void, b->buf);
                rs64_synth.dmaJobCount++;
                ptr[n] = b->buf + into;
                len[n] = left;
                at[n] = b->start + into;
                n++;
                left = 0;
            }
            into = 0;
        } while (left != 0);
    }
    if (n == 1) {
        out->addr0 = ptr[0];
        out->len1 = 0;
        out->len0 = (u16)len[0];
    } else if (at[0] < at[1]) {
        out->addr0 = ptr[0];
        out->addr1 = ptr[1];
        out->len0 = (u16)len[0];
        out->len1 = (u16)len[1];
    } else {
        out->addr0 = ptr[1];
        out->addr1 = ptr[0];
        out->len0 = (u16)len[1];
        out->len1 = (u16)len[0];
    }
}

static u16 adpcm_bytes(u16 len, u16 off) {
    s32 blocks = ((s32)(len + (off & 0x1F) + 0x1F) >> 5) + (off >> 5) + 1;
    return (u16)((blocks >> 1) * 40);
}

static u32 adpcm_start(u32 pos) {
    return (pos >> 6) * 40 + 0x100;
}

static u32 pcm_bytes(u16 len, u16 off) {
    return ((u32)(off + len + 3) & 0xFFFC) << 1;
}

static u32 pcm_start(u32 pos) {
    return (pos & 0xFFFC) << 1;
}

static void finish_loop(RS64RenderSlot *s, s32 jump, u32 tail) {
    if (jump == -1) {
        s->loopPoint = 0x4000;
        return;
    }
    if (jump == -2) {
        s->loopPoint = (s->offA & 0x1F) + tail;
        s->loopJump = (s->offA & 0x1F) + tail - 0x20;
        return;
    }
    s->loopPoint = (s->offA & 0x1F) + tail;
    if (s->rangeB.addr0 == 0) {
        s->loopJump = (s->offA & 0x1F) + jump;
    } else {
        s->loopJump = ((s->offB & 0x1F) + jump) | 0x8000;
    }
}

void musyxRenderVoiceSamples(RS64MusyxVoice *v, u16 offset, u16 samples, RS64RenderSlot *s, u8 index) {
    u32 needed = ((u32)(v->pitch * samples) + 0xFFF) >> 12;
    u32 pos;
    u32 loopEnd;
    u32 tail;
    u32 posA;
    u32 posB = 0;
    u32 lenA;
    u32 lenB = 0;
    u32 runA;
    u32 runB = 0;
    u32 skip = 0;
    s32 jump;
    u8 active = 2;
    f64 advance;
    f32 level;
    int i;
    pos = trunc_u32(truncDouble(v->position));
    needed += 6;
    loopEnd = v->sampleLoop + v->sampleLoopLength;
    if (v->sampleLoopLength != 0) {
        tail = v->sampleLength - loopEnd;
        if (tail < 10) {
            tail = 0;
        }
    } else {
        tail = 0;
    }
    if (v->sampleLoopLength != 0 && (v->keyOn != 0 || tail == 0) && !(loopEnd < pos)) {
        if (!(loopEnd < pos + needed)) {
            goto no_loop;
        }
        if (!(v->sampleLoop < pos)) {
            posA = pos;
            lenB = 0;
            lenA = loopEnd - pos;
            skip = 0;
            jump = (s32)(v->sampleLoop - pos);
        } else {
            u32 before = loopEnd - pos;
            u32 rest = needed - before;
            if (v->sampleLoopLength < rest || !(rest < pos - v->sampleLoop)) {
                posA = v->sampleLoop;
                skip = pos - v->sampleLoop;
                jump = 0;
                lenB = 0;
                lenA = v->sampleLoopLength;
            } else {
                posA = pos;
                lenA = before;
                jump = 0;
                lenB = rest - 6;
                posB = v->sampleLoop;
            }
        }
    } else if (!(pos + needed < v->sampleLength)) {
        posA = pos;
        jump = -2;
        lenB = 0;
        active = 0;
        lenA = v->sampleLength - pos + 0x20;
    } else {
    no_loop:
        jump = -1;
        posA = pos;
        lenA = needed - 6;
        lenB = 0;
    }
    runA = lenA + 6;
    if (lenB != 0) {
        runB = lenB + 6;
    }
    if (v->flags & 1) {
        if (v->compType == 3) {
            if (lenB != 0) {
                s->offB = posB & 0x3F;
                s->lenB = (u16)runB;
                fillSampleStreamRange(&s->rangeB, v->sampleAddr + adpcm_start(posB), adpcm_bytes((u16)runB, s->offB),
                                      v->sampleAddr + 0x100);
            } else {
                s->rangeB.addr0 = 0;
            }
            s->offA = posA & 0x3F;
            s->lenA = (u16)runA;
            fillSampleStreamRange(&s->rangeA, v->sampleAddr + adpcm_start(posA), adpcm_bytes((u16)runA, s->offA),
                                  v->sampleAddr + 0x100);
            s->skip = (u16)skip;
            s->blockAddr = acquireSampleStreamBlock(v->sampleAddr);
            finish_loop(s, jump, lenA);
        } else if (v->compType == 0) {
            if (lenB != 0) {
                s->offB = posB & 3;
                s->lenB = (u16)runB;
                fillSampleStreamRange(&s->rangeB, v->sampleAddr + pcm_start(posB), pcm_bytes((u16)runB, s->offB),
                                      v->sampleAddr);
            } else {
                s->rangeB.addr0 = 0;
            }
            s->offA = posA & 3;
            s->lenA = (u16)runA;
            fillSampleStreamRange(&s->rangeA, v->sampleAddr + pcm_start(posA), pcm_bytes((u16)runA, s->offA),
                                  v->sampleAddr);
            s->skip = (u16)skip;
            finish_loop(s, jump, lenA);
        }
    } else {
        if (v->compType == 3) {
            if (lenB != 0) {
                s->offB = posB & 0x3F;
                s->lenB = (u16)runB;
                s->rangeB.len1 = 0;
                s->rangeB.addr0 = v->sampleAddr + adpcm_start(posB);
                s->rangeB.len0 = adpcm_bytes(s->lenB, s->offB);
            } else {
                s->rangeB.addr0 = 0;
            }
            s->offA = posA & 0x3F;
            s->lenA = (u16)runA;
            s->rangeA.len1 = 0;
            s->skip = (u16)skip;
            s->rangeA.addr0 = v->sampleAddr + adpcm_start(posA);
            s->rangeA.len0 = adpcm_bytes(s->lenA, s->offA);
            s->blockAddr = v->sampleAddr;
            finish_loop(s, jump, lenA);
        } else if (v->compType == 0) {
            if (lenB != 0) {
                s->offB = posB & 3;
                s->lenB = (u16)runB;
                s->rangeB.len1 = 0;
                s->rangeB.addr0 = v->sampleAddr + pcm_start(posB);
                s->rangeB.len0 = (u16)pcm_bytes(s->lenB, s->offB);
            } else {
                s->rangeB.addr0 = 0;
            }
            s->offA = posA & 3;
            s->lenA = (u16)runA;
            s->rangeA.len1 = 0;
            s->skip = (u16)skip;
            s->rangeA.len0 = (u16)pcm_bytes(s->lenA, s->offA);
            s->rangeA.addr0 = v->sampleAddr + pcm_start(posA);
            finish_loop(s, jump, lenA);
        }
    }
    s->active = v->active;
    s->pitch = v->pitch;
    s->prevPitch = v->active == 1 ? v->pitch : v->pad06;
    s->outAddr = v->unk4C[0] + (u32)offset * 2;
    s->position = v->position;
    s->samples = samples;
    s->needed = (u16)needed;
    s->compType = v->compType;
    s->voiceState = RS64_ADDR(v) + 0x78;
    v->unk84 = index;
    advance = (f64)(s32)(v->pitch * samples) / 4096.0;
    if (v->sampleLoopLength == 0 || v->keyOn == 0) {
        f64 length = (f64)v->sampleLength;
        f64 next = v->position + advance;
        if (length <= next) {
            v->position = (f64)(v->sampleLength - 1);
        } else {
            v->position = next;
        }
    } else {
        f64 end = (f64)(v->sampleLoop + v->sampleLoopLength);
        f64 cur = v->position;
        f64 next = cur + advance;
        if (next < end) {
            v->position = next;
        } else {
            f64 laps;
            advance = advance - (end - cur);
            laps = truncDouble(advance / (f64)v->sampleLoopLength);
            advance = advance - laps * (f64)v->sampleLoopLength;
            v->position = (f64)v->sampleLoop + advance;
        }
    }
    v->pad06 = v->pitch;
    advanceVolumeFadeEnvelope(v, samples, &active);
    level = v->envLevel;
    v->unk18[0] = (u16)trunc_w_s((f32)v->volRight * level);
    v->unk18[1] = (u16)trunc_w_s((f32)v->volLeft * level);
    v->unk18[2] = (u16)trunc_w_s((f32)v->volSpan * level);
    v->unk18[3] = (u16)trunc_w_s((f32)v->volAux * level);
    for (i = 0; i < 4; i++) {
        s->volNew[i] = v->unk18[i];
    }
    if (v->active == 1) {
        for (i = 0; i < 4; i++) {
            v->unk18[4 + i] = v->unk18[i];
        }
    }
    for (i = 0; i < 4; i++) {
        s->volOld[i] = v->unk18[4 + i];
    }
    v->active = active;
    for (i = 0; i < 4; i++) {
        v->unk18[4 + i] = v->unk18[i];
    }
}

static s32 vol_step(u16 now, u16 old, u16 samples) {
    s32 diff = (s32)((u32)((s32)(s16)now - (s32)(s16)old) << 16);
    if (samples == 0) {
        return 0;
    }
    return diff / (s32)samples;
}

static u16 frac16(f64 position) {
    f64 f = (position - truncDouble(position)) * 65536.0;
    return (u16)trunc_u32(f);
}

void musyxKeyOnVoice(RS64RenderSlot *s) {
    RS64TaskBlock *block = (RS64TaskBlock *)((u8 *)rs64_synth.block + rs64_synth.blockIndex * RS64_TASK_BLOCK_SIZE);
    RS64VoiceRecord *r = &block->records[block->count];
    u16 frac;
    int i;
    if (s->compType == 3) {
        r->pitch = s->pitch;
        frac = frac16(s->position);
        r->frac = frac;
        r->phase = (u16)(frac + ((u32)s->pitch << 4) * s->lenA);
        r->blocksA = (u8)((s32)(s->lenA + (s->offA & 0x1F) + 0x1F) >> 5);
        r->offA = (u8)s->offA;
        r->rangeA = s->rangeA;
        r->source.addr = s->blockAddr;
        r->skip = s->skip;
        if (s->rangeB.addr0 == 0) {
            r->blocksB = 0;
            goto done;
        }
        r->blocksB = (u8)((s32)(s->lenB + (s->offB & 0x1F) + 0x1F) >> 5);
    } else if (s->compType == 0) {
        r->pitch = s->pitch;
        frac = frac16(s->position);
        r->frac = frac;
        r->phase = (u16)(frac + ((u32)s->pitch << 4) * s->lenA);
        r->blocksA = 0;
        r->source.len[0] = s->lenA;
        r->offA = (u8)s->offA;
        r->rangeA = s->rangeA;
        r->skip = s->skip;
        if (s->rangeB.addr0 == 0) {
            r->source.len[1] = 0;
            goto done;
        }
        r->source.len[1] = s->lenB;
    } else {
        return;
    }
    r->offB = (u8)s->offB;
    r->rangeB = s->rangeB;
done:
    r->loopPoint = (u16)s->loopPoint;
    r->out = 0;
    r->loopJump = (u16)s->loopJump;
    for (i = 0; i < 4; i++) {
        r->vol[i] = (s32)((u32)(s32)(s16)s->volOld[i] << 16);
    }
    for (i = 0; i < 4; i++) {
        r->volStep[i] = vol_step(s->volNew[i], s->volOld[i], s->samples);
    }
    block->count++;
}

void musyxMixActiveVoices(u8 *aiBuffer, u16 offset, u16 samples) {
    u16 *count = &rs64_synth.slotCounts[rs64_synth.bufferIndex];
    u32 mask = 0;
    u8 rendered = 0;
    u16 i;
    RS64RenderSlot *s;
    for (i = 0; i < rs64_synth.voiceCount; i++) {
        RS64MusyxVoice *v = &rs64_synth.voices[i];
        if (v->stopped != 0) {
            v->stopped = 0;
            mask |= 1u << (v->unk84 & 31);
        }
        if (v->active != 0) {
            musyxRenderVoiceSamples(v, offset, samples, &rs64_synth.slots[rs64_synth.bufferIndex][*count], rendered);
            rendered++;
            rs64_synth.slots[rs64_synth.bufferIndex][(*count)++].end = 0;
        }
    }
    s = &rs64_synth.slots[rs64_synth.bufferIndex][*count];
    s->end = 1;
    s->aiBuffer = RS64_ADDR(aiBuffer);
    s->aiSamples = samples;
    s->mask = mask;
    (*count)++;
}

static RS64TaskBlock *block_at(u16 index) {
    return (RS64TaskBlock *)((u8 *)rs64_synth.block + index * RS64_TASK_BLOCK_SIZE);
}

void musyxBuildVoiceCommandList(RS64RenderSlot *slots, u16 count) {
    u16 i;
    rs64_synth.blockIndex = 0;
    rs64_synth.block = rs64_synth.blocks[rs64_synth.bufferIndex];
    rs64_synth.block->count = 0;
    for (i = 0; i < count; i++) {
        RS64RenderSlot *s = &slots[i];
        RS64TaskBlock *b;
        if (s->end == 0) {
            musyxKeyOnVoice(s);
            continue;
        }
        b = block_at(rs64_synth.blockIndex);
        if (b->count == 0) {
            b->records[0].rangeA.len0 = 0;
            b->records[0].out = s->aiBuffer;
        } else {
            b->records[b->count - 1].out = s->aiBuffer;
        }
        b->state = RS64_ADDR(rs64_synth.renderState);
        b->echo = RS64_ADDR(rs64_synth.echo);
        b->mask = s->mask;
        if (rs64_synth.echo != NULL) {
            b->echoPos = (s16)((s32)rs64_synth.echoPos / 192);
            rs64_synth.echoPos += 0xC0;
            if (rs64_synth.echoPos == rs64_synth.echo->size) {
                rs64_synth.echoPos = 0;
            }
        }
        rs64_synth.blockIndex++;
        if (rs64_synth.blockIndex < rs64_synth.frameBlocks) {
            block_at(rs64_synth.blockIndex)->count = 0;
        }
    }
}
