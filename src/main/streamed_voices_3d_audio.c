#include "common.h"

#include "main/streamed_voices_3d_audio.h"
#include "main/musyx_synth.h"
#include "main/8F970.h"
#include "main/vec3_matrix_utils.h"

struct UnkStreamedVoice {
    u8 unk00;
    u8 pad01[3];
    u8 (*unk04)(u16 *, u32, u16 *, u32, s32);
    u16 *unk08;
    u32 unk0C;
    u32 unk10;
    s32 unk14;
};

extern u8 D_main_bss_80141AD0;
extern struct UnkStreamedVoice D_main_bss_80152A20[];

void clearStreamedVoiceFlags(void) {
    s32 i;

    for (i = 0; i < D_main_bss_80141AD0; i++) {
        D_main_bss_80152A20[i].unk00 = 0;
    }
}

u32 getVoiceUserField(s32);
void writebackDCacheHalfwords(u16 *, u32);

void serviceStreamedVoices(void) {
    s32 i;
    u32 cur;
    u32 prev;

    for (i = 0; i < D_main_bss_80141AD0; i++) {
        if (D_main_bss_80152A20[i].unk00 == 1) {
            cur = getVoiceUserField(i);
            prev = D_main_bss_80152A20[i].unk10;
            if (prev != cur) {
                if (prev < cur) {
                    if (D_main_bss_80152A20[i].unk04(D_main_bss_80152A20[i].unk08 + prev, cur - prev, NULL, 0, D_main_bss_80152A20[i].unk14)) {
                        writebackDCacheHalfwords(D_main_bss_80152A20[i].unk08 + D_main_bss_80152A20[i].unk10, cur - D_main_bss_80152A20[i].unk10);
                    }
                } else {
                    if (D_main_bss_80152A20[i].unk04(D_main_bss_80152A20[i].unk08 + prev, D_main_bss_80152A20[i].unk0C - prev, D_main_bss_80152A20[i].unk08, cur, D_main_bss_80152A20[i].unk14)) {
                        writebackDCacheHalfwords(D_main_bss_80152A20[i].unk08 + D_main_bss_80152A20[i].unk10, D_main_bss_80152A20[i].unk0C - D_main_bss_80152A20[i].unk10);
                        writebackDCacheHalfwords(D_main_bss_80152A20[i].unk08, cur);
                    }
                }
            }
            D_main_bss_80152A20[i].unk10 = cur;
        }
    }
}

void copyFourHalfwordsWriteback(u16 *, u32);

void flushStreamedVoiceBuffers(void) {
    s32 i;

    for (i = 0; i < D_main_bss_80141AD0; i++) {
        if (D_main_bss_80152A20[i].unk00 == 1) {
            copyFourHalfwordsWriteback(D_main_bss_80152A20[i].unk08, D_main_bss_80152A20[i].unk0C);
        }
    }
}

struct UnkStreamedSample {
    u32 unk00;
    u16 *unk04;
    s32 unk08;
    u32 unk0C;
    s32 unk10;
    u32 unk14;
    u8 unk18;
};

extern s32 D_main_bss_801440C0;
void musyxSetVoicePitchBend(s32, u16);
void setVoiceModulationParams(s32, s32, s32, s32, s32);
void musyxTriggerVoiceAttack(s32);

/* One view per symbol: the target reaches these D_main_bss_80152A20 fields through separate symbols. */
extern struct { u8 (*v)(u16 *, u32, u16 *, u32, s32); u8 pad[0x14]; } D_main_bss_80152A24[];
extern struct { u16 *v; u8 pad[0x14]; } D_main_bss_80152A28[];
extern struct { u32 v; u8 pad[0x14]; } D_main_bss_80152A2C[];
extern struct { u32 v; u8 pad[0x14]; } D_main_bss_80152A30[];
extern struct { s32 v; u8 pad[0x14]; } D_main_bss_80152A34[];

s32 startStreamedSampleVoice(u8 key, u16 *buf, u32 len, u32 rate, u8 arg4, u8 arg5, u8 arg6, u8 arg7, u8 (*fn)(u16 *, u32, u16 *, u32, s32), s32 arg9) {
    struct UnkStreamedSample sample;
    s32 voice;

    if (gMusyXActiveFlag != 0) {
        factor5MutexAcquire();
        voice = stopVoiceByKey(key);
        if (voice != -1) {
            D_main_bss_80152A28[voice].v = buf;
            D_main_bss_80152A2C[voice].v = len;
            D_main_bss_80152A24[voice].v = fn;
            D_main_bss_80152A20[voice].unk00 = 1;
            D_main_bss_80152A30[voice].v = 0;
            D_main_bss_80152A34[voice].v = arg9;
            sample.unk00 = rate | 0x400000;
            sample.unk04 = buf;
            sample.unk08 = 0;
            sample.unk0C = len;
            sample.unk10 = 0;
            sample.unk14 = len;
            sample.unk18 = 0;
            musyxInitVoiceFromSample(voice, &sample, 1);
            musyxSetVoicePitchBend(voice, (u32)((f32)rate / (f32)D_main_bss_801440C0 * 4096.0f));
            setVoiceModulationParams(voice, arg4 << 16, arg5 << 16, arg6 << 16, arg7 << 16);
            musyxTriggerVoiceAttack(voice);
        }
        factor5MutexRelease();
        return voice;
    }
    return -1;
}

s32 streamSampleCountToByteSize(s32 arg0) {
    return (arg0 + 4) * 2;
}

void setVoiceVolumePanLocked(s32 arg0, u8 arg1, u8 arg2, u8 arg3, u8 arg4) {
    if ((gMusyXActiveFlag != 0) & (arg0 != -1)) {
        factor5MutexAcquire();
        setVoiceModulationParams(arg0, arg1 << 16, arg2 << 16, arg3 << 16, arg4 << 16);
        factor5MutexRelease();
    }
}


void stopStreamedVoice(s32 arg0) {
    if (gMusyXActiveFlag != 0) {
        factor5MutexAcquire();
        if (D_main_bss_80152A20[arg0].unk00 == 1) {
            D_main_bss_80152A20[arg0].unk00 = 0;
            silenceVoiceSlot(arg0);
        }
        factor5MutexRelease();
    }
}

struct Unk3DVecCopy {
    f32 v[3];
};

struct Unk3DAudioNode {
    struct Unk3DAudioNode *next;
    struct Unk3DAudioNode *prev;
    s32 unk8;
    struct Unk3DVecCopy pos;
    struct Unk3DVecCopy vel;
    f32 unk24;
    f32 unk28;
    f32 unk2C;
    f32 unk30;
    s32 unk34;
    s32 unk38;
    u16 unk3C;
    u16 unk3E;
    f32 unk40;
};

struct Unk3DListener {
    struct Unk3DListener *next;
    struct Unk3DListener *prev;
    s32 unk8;
    Vec3f pos;
    Vec3f vel;
    Vec3f up;
    Vec3f right;
    Vec3f back;
    Mat4x3 unk48;
    f32 unk78;
    f32 unk7C;
    f32 unk80;
    f32 unk84;
};

extern struct Unk3DListener *D_main_bss_80153418;

void compute3DSourceSpatialMix(struct Unk3DAudioNode *src, f32 *vol, f32 *dop, f32 *panX, f32 *panY, f32 *frontArg) {
    f32 *front = frontArg;
    Vec3f d;
    Vec3f dv;
    Vec3f out;
    struct Unk3DListener *l;
    f32 dist;
    f32 rel;
    f32 k;
    f32 r;
    f32 f;

    *vol = 0.0f;
    *dop = 1.0f;
    k = 0.016666668f;
    for (l = D_main_bss_80153418; l != NULL; l = l->next) {
        d[0] = src->pos.v[0] - l->pos[0];
        d[1] = src->pos.v[1] - l->pos[1];
        d[2] = src->pos.v[2] - l->pos[2];
        dist = sqrtf_recomp(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
        if (dist <= src->unk24) {
            r = dist / src->unk24;
            *vol += l->unk84 * (src->unk2C + (src->unk28 - src->unk2C) * (1.0f - ((1.0f - src->unk30) * r + src->unk30 * r * r)));
            if (!(src->unk8 & 0x80000)) {
                if ((src->unk8 & 8) || (l->unk8 & 1)) {
                    dv[0] = l->vel[0] - src->vel.v[0];
                    dv[1] = l->vel[1] - src->vel.v[1];
                    dv[2] = l->vel[2] - src->vel.v[2];
                    rel = sqrtf_recomp(dv[0] * dv[0] + dv[1] * dv[1] + dv[2] * dv[2]);
                    if (0.0f < rel) {
                        d[0] = (src->pos.v[0] + src->vel.v[0] * k) - (l->pos[0] + l->vel[0] * k);
                        d[1] = (src->pos.v[1] + src->vel.v[1] * k) - (l->pos[1] + l->vel[1] * k);
                        d[2] = (src->pos.v[2] + src->vel.v[2] * k) - (l->pos[2] + l->vel[2] * k);
                        if (sqrtf_recomp(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]) < dist) {
                            *dop = l->unk80 / (l->unk80 - rel);
                        } else {
                            *dop = l->unk80 / (l->unk80 + rel);
                        }
                    }
                }
                transformVec3ByAffineMatrix(l->unk48, src->pos.v, out);
                if (0.0f <= out[2]) {
                    f = 1.0f;
                    if (out[2] < l->unk78) {
                        f = out[2] / l->unk78;
                    }
                } else {
                    f = -1.0f;
                    if (-l->unk7C < out[2]) {
                        f = out[2] / l->unk7C;
                    }
                }
                *front = f;
                if (!(out[0] == 0.0 && out[1] == 0.0 && out[2] == 0.0f)) {
                    normalizeVec3(out);
                }
                *panX = out[0];
                *panY = out[1];
            }
        }
    }
}


static inline u8 clampMixByte(u8 value) {
    if (value > 0x7F) {
        return 0x7F;
    }
    return value;
}

static inline u16 clampMixPitch(u32 value) {
    if (value > 0x3FFF) {
        return 0x3FFF;
    }
    return value;
}

void applyVoice3DMixParams(struct Unk3DAudioNode *node, f32 vol, f32 xPan, f32 yPan, f32 zPan, f32 doppler) {
    s32 voice = node->unk34;

    if (node->unk8 & 0x100000) {
        spreadVoiceByteParamAcrossChain(voice, clampMixByte(node->unk40 * vol * 127.0f));
    } else {
        spreadVoiceByteParamAcrossChain(voice, clampMixByte(vol * 127.0f));
    }
    setVoiceParamByHandle(voice, clampMixByte((1.0f + xPan) * 64.0f));
    applyVoiceCmdByHandle(voice, clampMixByte((1.0f - zPan) * 64.0f));
    spreadVoiceKeyTransposeAcrossChain(voice, clampMixPitch(doppler * 8192.0f));
}

struct Unk3DVec {
    f32 x;
    f32 y;
    f32 z;
};

struct Unk3DAudioSource {
    u8 pad00[0xC];
    struct Unk3DVec pos;
    struct Unk3DVec vel;
    f32 unk24;
    f32 unk28;
    f32 unk2C;
};

extern f32 D_main_8003DEC0;

s32 updateActive3DAudioSource(struct Unk3DAudioSource *arg0, struct Unk3DVec *arg1, struct Unk3DVec *arg2, u8 arg3) {
    f32 volume;

    if (gMusyXActiveFlag != 0) {
        factor5MutexAcquire();
        volume = arg3 / D_main_8003DEC0;
        arg0->pos = *arg1;
        arg0->vel = *arg2;
        arg0->unk28 = volume;
        if (volume < arg0->unk2C) {
            arg0->unk2C = volume;
        }
        factor5MutexRelease();
        return 1;
    }
    return 0;
}


struct UnkActiveBits {
    u8 pad0[8];
    u16 pad8 : 15;
    u16 active : 1;
};

u8 isAudioVoiceActive(struct Unk3DAudioNode *arg0) {
    u16 result;

    if (gMusyXActiveFlag == 0) {
        result = 0;
    } else {
        result = ((struct UnkActiveBits *)arg0)->active;
    }
    return result;
}


extern struct Unk3DAudioNode *D_main_bss_80153414;
extern struct Unk3DAudioNode D_main_bss_80152D20;
extern f32 D_main_8003DEC4;
void compute3DSourceSpatialMix(struct Unk3DAudioNode *, f32 *, f32 *, f32 *, f32 *, f32 *);
void applyVoice3DMixParams(struct Unk3DAudioNode *, f32, f32, f32, f32, f32);

s32 play3DSoundEvent(struct Unk3DAudioNode *arg0, struct Unk3DVecCopy *arg1, struct Unk3DVecCopy *arg2, f32 arg3, f32 arg4, s32 arg5, u16 arg6, u8 arg7, u8 arg8) {
    struct Unk3DAudioNode *node;
    s32 key;
    f32 mix[5];
    f32 gain1;
    f32 gain2;

    if (gMusyXActiveFlag != 0) {
        key = arg6 | 0x80000000;
        factor5MutexAcquire();
        node = arg0;
        if (node == NULL) {
            node = &D_main_bss_80152D20;
        }
        gain1 = arg7 / D_main_8003DEC4;
        gain2 = arg8 / D_main_8003DEC4;
        node->unk8 = arg5;
        node->pos = *arg1;
        node->vel = *arg2;
        node->unk24 = arg3;
        node->unk3C = arg6;
        node->unk30 = arg4;
        node->unk38 = key;
        node->unk28 = gain1;
        node->unk2C = gain2;
        if (arg0 == NULL) {
            compute3DSourceSpatialMix(node, &mix[0], &mix[1], &mix[2], &mix[3], &mix[4]);
            if (mix[0] != 0.0f) {
                node->unk34 = bsearchFactor5TableByU16Key(node->unk3C, 0x7F, 0x40);
                if (node->unk34 != -1) {
                    applyVoice3DMixParams(node, mix[0], mix[2], mix[3], mix[4], mix[1]);
                    factor5MutexRelease();
                    return node->unk34;
                }
            }
        } else {
            node->next = D_main_bss_80153414;
            if (D_main_bss_80153414 != NULL) {
                D_main_bss_80153414->prev = node;
            }
            node->unk34 = -1;
            node->prev = NULL;
            D_main_bss_80153414 = node;
            node->unk3E = 0;
            node->unk8 |= 0x30000;
        }
        factor5MutexRelease();
    }
    return -1;
}

// TODO: D_main_8003DEC0 is only used by C code in this file, through an extern.
// It should become a literal or const there; until then its bytes are emitted here.
__asm__(".section .rodata\n"
        ".align 2\n"
        ".globl D_main_8003DEC0\n"
        "D_main_8003DEC0:\n"
        ".word 0x42FE0000\n"
        ".section .text\n");

// TODO: D_main_8003DEC4 is only used by C code in this file, through an extern.
// It should become a literal or const there; until then its bytes are emitted here.
__asm__(".section .rodata\n"
        ".align 2\n"
        ".globl D_main_8003DEC4\n"
        "D_main_8003DEC4:\n"
        ".word 0x42FE0000\n"
        ".section .text\n");

s32 play3DSoundEventVariant(struct Unk3DAudioNode *arg0, struct Unk3DVecCopy *arg1, struct Unk3DVecCopy *arg2, f32 arg3, f32 arg4, s32 arg5, u16 arg6, u16 arg7, u8 arg8, u8 arg9) {
    struct Unk3DAudioNode *node;
    f32 mix[5];
    f32 gain1;
    f32 gain2;
    s32 key;
    s32 group;

    if (gMusyXActiveFlag != 0) {
        /* Two copies on purpose: a single key = arg7 adds an andi that the target does not have. */
        group = arg7;
        key = group;
        factor5MutexAcquire();
        node = arg0;
        if (node == NULL) {
            node = &D_main_bss_80152D20;
        }
        gain1 = arg8 / 127.0f;
        gain2 = arg9 / 127.0f;
        node->unk8 = arg5;
        node->pos = *arg1;
        node->vel = *arg2;
        node->unk24 = arg3;
        node->unk3C = arg6;
        node->unk30 = arg4;
        node->unk38 = key;
        node->unk28 = gain1;
        node->unk2C = gain2;
        if (arg0 == NULL) {
            compute3DSourceSpatialMix(node, &mix[0], &mix[1], &mix[2], &mix[3], &mix[4]);
            if (mix[0] != 0.0f) {
                node->unk34 = bsearchFactor5TableByU16Key(node->unk3C, 0x7F, 0x40);
                if (node->unk34 != -1) {
                    applyVoice3DMixParams(node, mix[0], mix[2], mix[3], mix[4], mix[1]);
                    factor5MutexRelease();
                    return node->unk34;
                }
            }
        } else {
            node->next = D_main_bss_80153414;
            if (D_main_bss_80153414 != NULL) {
                D_main_bss_80153414->prev = node;
            }
            node->unk34 = -1;
            node->prev = NULL;
            D_main_bss_80153414 = node;
            node->unk3E = 0;
            node->unk8 |= 0x30000;
        }
        factor5MutexRelease();
    }
    return -1;
}

s32 factor5RemoveListNode(struct factor5_list_node *node) {
    struct Unk3DAudioNode *arg0 = (struct Unk3DAudioNode *)node;

    if (gMusyXActiveFlag != 0) {
        factor5MutexAcquire();
        if (arg0->next != NULL) {
            arg0->next->prev = arg0->prev;
        }
        if (arg0->prev != NULL) {
            arg0->prev->next = arg0->next;
        } else {
            D_main_bss_80153414 = arg0->next;
        }
        arg0->unk8 = (u16)arg0->unk8;
        if (arg0->unk34 != -1) {
            flagVoiceChainForStop(arg0->unk34);
        }
        factor5MutexRelease();
        return 1;
    }
    return 0;
}

struct UnkMusyxGatedObject {
    u8 pad00[8];
    u32 unk08;
    u8 pad0C[0x28];
    s32 unk34;
};

s32 mostlyMusyxFlagGatedHelper(struct UnkMusyxGatedObject *arg0) {
    s32 result = -1;

    if (gMusyXActiveFlag != 0) {
        factor5MutexAcquire();
        if (arg0->unk08 & 0x10000) {
            result = arg0->unk34;
        }
        factor5MutexRelease();
    }
    return result;
}

void tickAndReap3DAudioVoices(void) {
    struct Unk3DAudioNode *node = D_main_bss_80153414;
    struct Unk3DAudioNode *next;

    while (node != NULL) {
        next = node->next;
        if (gMusyXActiveFlag != 0) {
            factor5MutexAcquire();
            if (node->next != NULL) {
                node->next->prev = node->prev;
            }
            if (node->prev != NULL) {
                node->prev->next = node->next;
            } else {
                D_main_bss_80153414 = node->next;
            }
            node->unk8 = (u16)node->unk8;
            if (node->unk34 != -1) {
                flagVoiceChainForStop(node->unk34);
            }
            factor5MutexRelease();
        }
        node = next;
    }
}

extern f32 D_main_8003DECC;
extern f32 D_main_8003DED0;

s32 setMusyX3DProperties(struct Unk3DListener *arg0, f32 *arg1, f32 *arg2, f32 *arg3, f32 *arg4, u8 arg5) {
    Mat4x3 m;

    if (gMusyXActiveFlag == 0) {
        goto fail;
    } else {
        factor5MutexAcquire();
        *(struct Unk3DVecCopy *)arg0->pos = *(struct Unk3DVecCopy *)arg1;
        *(struct Unk3DVecCopy *)arg0->vel = *(struct Unk3DVecCopy *)arg2;
        *(struct Unk3DVecCopy *)arg0->up = *(struct Unk3DVecCopy *)arg3;
        arg0->back[0] = -arg4[0];
        arg0->back[1] = -arg4[1];
        arg0->back[2] = -arg4[2];
        crossProductVec3(arg0->right, arg0->back, arg0->up);
        m[0][0] = arg0->right[0];
        m[1][0] = arg0->right[1];
        m[2][0] = arg0->right[2];
        m[0][1] = arg0->back[0];
        m[1][1] = arg0->back[1];
        m[2][1] = arg0->back[2];
        m[0][2] = arg0->up[0];
        m[1][2] = arg0->up[1];
        m[2][2] = arg0->up[2];
        m[3][0] = arg0->pos[0];
        m[3][1] = arg0->pos[1];
        m[3][2] = arg0->pos[2];
        invertOrientationMatrix(arg0->unk48, m);
        arg0->unk84 = arg5 / D_main_8003DECC;
        factor5MutexRelease();
    }
    return 1;
fail:
    return 0;
}

s32 register3DAudioListenerNode(struct Unk3DListener *arg0, f32 *arg1, f32 *arg2, f32 *arg3, f32 *arg4, f32 arg5, f32 arg6, f32 arg7, s32 arg8, u8 arg9) {
    Mat4x3 m;

    if (gMusyXActiveFlag == 0) {
        goto fail;
    } else {
        factor5MutexAcquire();
        arg0->next = D_main_bss_80153418;
        if (D_main_bss_80153418 != NULL) {
            D_main_bss_80153418->prev = arg0;
        }
        arg0->prev = NULL;
        D_main_bss_80153418 = arg0;
        *(struct Unk3DVecCopy *)arg0->pos = *(struct Unk3DVecCopy *)arg1;
        *(struct Unk3DVecCopy *)arg0->vel = *(struct Unk3DVecCopy *)arg2;
        *(struct Unk3DVecCopy *)arg0->up = *(struct Unk3DVecCopy *)arg3;
        arg0->back[0] = -arg4[0];
        arg0->back[1] = -arg4[1];
        arg0->back[2] = -arg4[2];
        arg0->unk78 = arg5;
        arg0->unk7C = arg6;
        arg0->unk80 = arg7;
        crossProductVec3(arg0->right, arg0->back, arg0->up);
        m[0][0] = arg0->right[0];
        m[1][0] = arg0->right[1];
        m[2][0] = arg0->right[2];
        m[0][1] = arg0->back[0];
        m[1][1] = arg0->back[1];
        m[2][1] = arg0->back[2];
        m[0][2] = arg0->up[0];
        m[1][2] = arg0->up[1];
        m[2][2] = arg0->up[2];
        m[3][0] = arg0->pos[0];
        m[3][1] = arg0->pos[1];
        m[3][2] = arg0->pos[2];
        invertOrientationMatrix(arg0->unk48, m);
        arg0->unk8 = arg8;
        arg0->unk84 = arg9 / D_main_8003DED0;
        factor5MutexRelease();
    }
    return 1;
fail:
    return 0;
}

s32 unlinkMusyXListNode(struct Unk3DListener *arg0) {
    if (gMusyXActiveFlag != 0) {
        factor5MutexAcquire();
        if (arg0->next != NULL) {
            arg0->next->prev = arg0->prev;
        }
        if (arg0->prev != NULL) {
            arg0->prev->next = arg0->next;
        } else {
            D_main_bss_80153418 = arg0->next;
        }
        factor5MutexRelease();
        return 1;
    }
    return 0;
}

struct UnkPrioEntry {
    struct UnkPrioEntry *next;
    f32 prio;
    struct Unk3DAudioNode *node;
};

struct UnkSpatialEntry {
    struct UnkSpatialEntry *next;
    f32 prio;
    f32 unk08;
    f32 unk0C;
    f32 unk10;
    f32 unk14;
    struct Unk3DAudioNode *node;
};

struct UnkPrioGroup {
    s32 key;
    struct UnkSpatialEntry *spatial;
    struct UnkPrioEntry *head;
};

extern struct UnkPrioGroup D_main_bss_80152D70[];
extern u8 D_main_bss_80152EF0;
extern struct UnkPrioEntry D_main_bss_80153290[];
extern u8 D_main_bss_80153410;

void enqueueSoundInPriorityGroup(struct Unk3DAudioNode *arg0, f32 arg1) {
    s32 i;
    struct UnkPrioEntry *cur;
    struct UnkPrioEntry *prev;

    for (i = 0; i < D_main_bss_80152EF0; i++) {
        if (arg0->unk38 == D_main_bss_80152D70[i].key) {
            break;
        }
    }
    if (i == D_main_bss_80152EF0) {
        D_main_bss_80152D70[i].spatial = NULL;
        D_main_bss_80152D70[i].head = NULL;
        D_main_bss_80152EF0++;
        D_main_bss_80152D70[i].key = arg0->unk38;
    }
    prev = NULL;
    for (cur = D_main_bss_80152D70[i].head; cur != NULL; cur = cur->next) {
        if (arg1 < cur->prio) {
            break;
        }
        prev = cur;
    }
    if (prev == NULL) {
        D_main_bss_80152D70[i].head = &D_main_bss_80153290[D_main_bss_80153410];
    } else {
        prev->next = &D_main_bss_80153290[D_main_bss_80153410];
    }
    D_main_bss_80153290[D_main_bss_80153410].next = cur;
    D_main_bss_80153290[D_main_bss_80153410].node = arg0;
    D_main_bss_80153290[D_main_bss_80153410++].prio = arg1;
}

extern struct UnkSpatialEntry D_main_bss_80152F00[];
extern u8 D_main_bss_80153280;

u8 enqueueSpatialSoundInPriorityGroup(struct Unk3DAudioNode *arg0, f32 arg1, f32 arg2, f32 arg3, f32 arg4, f32 arg5) {
    s32 i;
    struct UnkSpatialEntry *cur;

    for (i = 0; i < D_main_bss_80152EF0; i++) {
        if (arg0->unk38 == D_main_bss_80152D70[i].key) {
            break;
        }
    }
    if (i == D_main_bss_80152EF0) {
        if (i == 32) {
            return 0;
        }
        D_main_bss_80152D70[i].spatial = NULL;
        D_main_bss_80152D70[i].head = NULL;
        D_main_bss_80152EF0++;
        D_main_bss_80152D70[i].key = arg0->unk38;
    }
    if (D_main_bss_80153280 == 32) {
        return 0;
    }
    cur = D_main_bss_80152D70[i].spatial;
    if (cur != NULL) {
        while (cur->next != NULL) {
            if (cur->prio < arg1) {
                break;
            }
            cur = cur->next;
        }
        D_main_bss_80152F00[D_main_bss_80153280].next = cur->next;
        cur->next = &D_main_bss_80152F00[D_main_bss_80153280];
    } else {
        D_main_bss_80152F00[D_main_bss_80153280].next = NULL;
        D_main_bss_80152D70[i].spatial = &D_main_bss_80152F00[D_main_bss_80153280];
    }
    D_main_bss_80152F00[D_main_bss_80153280].node = arg0;
    D_main_bss_80152F00[D_main_bss_80153280].unk14 = arg5;
    D_main_bss_80152F00[D_main_bss_80153280].unk08 = arg2;
    D_main_bss_80152F00[D_main_bss_80153280].unk0C = arg3;
    D_main_bss_80152F00[D_main_bss_80153280].unk10 = arg4;
    D_main_bss_80152F00[D_main_bss_80153280++].prio = arg1;
    return 1;
}

extern f32 D_main_8003DED4;
extern f32 D_main_8003DED8;

void dispatchPrioritizedSoundQueue(void) {
    s32 i;
    struct UnkSpatialEntry *e;
    struct Unk3DAudioNode *node;
    f32 diff;

    for (i = 0; i < D_main_bss_80152EF0; i++) {
        for (e = D_main_bss_80152D70[i].spatial; e != NULL; e = e->next) {
            if (D_main_bss_80152D70[i].head != NULL) {
                diff = e->prio - D_main_bss_80152D70[i].head->prio;
                if (diff <= D_main_8003DED4) {
                    continue;
                }
                if (diff <= D_main_8003DED8) {
                    if (++e->node->unk3E < 20) {
                        continue;
                    }
                } else {
                    e->node->unk3E = 0;
                }
            }
            node = e->node;
            node->unk34 = musyxNoteEventLockedDispatch(node->unk3C, 0x7F, 0x40);
            if (node->unk34 == -1) {
                if (!(node->unk8 & 2)) {
                    node->unk8 = (node->unk8 | 0x40000) & ~0x20000;
                }
                continue;
            }
            node->unk40 = 0;
            node->unk8 |= 0x100000;
            applyVoice3DMixParams(node, e->prio, e->unk08, e->unk0C, e->unk10, e->unk14);
            node->unk8 &= ~0x20000;
            if (D_main_bss_80152D70[i].head != NULL) {
                D_main_bss_80152D70[i].head = D_main_bss_80152D70[i].head->next;
            }
        }
    }
}

extern s32 D_main_bss_8015341C;
extern f32 D_main_8003DEDC;
extern f32 D_main_8003DEE0;

void update3DAudioFrame(void) {
    struct Unk3DAudioNode *node;
    struct Unk3DAudioNode *next;
    f32 mix[5];

    D_main_bss_8015341C = 0;
    D_main_bss_80152EF0 = 0;
    D_main_bss_80153280 = 0;
    D_main_bss_80153410 = 0;
    for (node = D_main_bss_80153414; node != NULL; node = next) {
        next = node->next;
        D_main_bss_8015341C++;
        if (node->unk8 & 0x40000) {
            if (node->next != NULL) {
                node->next->prev = node->prev;
            }
            if (node->prev != NULL) {
                node->prev->next = node->next;
            } else {
                D_main_bss_80153414 = node->next;
            }
            node->unk8 = (u16)node->unk8;
            if (node->unk34 != -1) {
                flagVoiceChainForStop(node->unk34);
            }
        } else {
            /*
             * mix[] is only filled when 0x20001 is set, but mix[0] is read below without that test (the
             * original does the same). Never reached: nodes enter this list only through play3DSoundEvent /
             * play3DSoundEventVariant with a non-NULL node, every such caller passes flags 7 or 0xF, and bit 0
             * is never cleared while the node is listed, so the test is always true here.
             */
            if (node->unk8 & 0x20001) {
                compute3DSourceSpatialMix(node, &mix[0], &mix[1], &mix[2], &mix[3], &mix[4]);
            }
            if (!(node->unk8 & 0x80000)) {
            if (node->unk8 & 0x20000) {
                if (mix[0] == 0.0f && (node->unk8 & 4)) {
                    node->unk8 = (node->unk8 | 0x80000) & ~0x20000;
                } else if (node->unk8 & 1) {
                    if (enqueueSpatialSoundInPriorityGroup(node, mix[0], mix[2], mix[3], mix[4], mix[1]) != 0) {
                        continue;
                    }
                } else {
                    node->unk34 = musyxNoteEventLockedDispatch(node->unk3C, 0x7F, 0x40);
                    if (node->unk34 == -1) {
                        if (node->unk8 & 2) {
                            continue;
                        }
                        node->unk8 = (node->unk8 | 0x40000) & ~0x20000;
                    }
                }
            } else {
                node->unk34 = validateVoiceHandle(node->unk34);
                if (node->unk34 == -1) {
                    if (node->unk8 & 2) {
                        node->unk8 |= 0x20000;
                    } else {
                        node->unk8 |= 0x40000;
                    }
                }
            }
            if (*(volatile s32 *)&node->unk34 != -1) {
                if (node->unk8 & 1) {
                    enqueueSoundInPriorityGroup(node, mix[0]);
                }
                if (mix[0] == 0.0f && (node->unk8 & 4)) {
                    node->unk8 |= 0x80000;
                    flagVoiceChainForStop(node->unk34);
                    node->unk34 = -1;
                } else {
                    applyVoice3DMixParams(node, mix[0], mix[2], mix[3], mix[4], mix[1]);
                }
            }
            if (node->unk8 & 0x100000) {
                node->unk40 += D_main_8003DEDC;
                if (D_main_8003DEE0 <= node->unk40) {
                    node->unk8 &= ~0x100000;
                }
            }
            } else if (mix[0] != 0.0f) {
                node->unk8 = (node->unk8 & ~0x80000) | 0x20000;
            }
        }
    }
    dispatchPrioritizedSoundQueue();
}


void reset3DAudioLists(void) {
    D_main_bss_80153414 = NULL;
    D_main_bss_80153418 = NULL;
}

void noopHandler_80099C44(void) {
}

// TODO: D_main_8003DECC is only used by C code in this file, through an extern.
// It should become a literal or const there; until then its bytes are emitted here.
__asm__(".section .rodata\n"
        ".align 2\n"
        ".globl D_main_8003DECC\n"
        "D_main_8003DECC:\n"
        ".word 0x42FE0000\n"
        ".section .text\n");

// TODO: D_main_8003DED0 is only used by C code in this file, through an extern.
// It should become a literal or const there; until then its bytes are emitted here.
__asm__(".section .rodata\n"
        ".align 2\n"
        ".globl D_main_8003DED0\n"
        "D_main_8003DED0:\n"
        ".word 0x42FE0000\n"
        ".section .text\n");

// TODO: D_main_8003DED4 is only used by C code in this file, through an extern.
// It should become a literal or const there; until then its bytes are emitted here.
__asm__(".section .rodata\n"
        ".align 2\n"
        ".globl D_main_8003DED4\n"
        "D_main_8003DED4:\n"
        ".word 0x3DA3D70A\n"
        ".section .text\n");

// TODO: D_main_8003DED8 is only used by C code in this file, through an extern.
// It should become a literal or const there; until then its bytes are emitted here.
__asm__(".section .rodata\n"
        ".align 2\n"
        ".globl D_main_8003DED8\n"
        "D_main_8003DED8:\n"
        ".word 0x3E19999A\n"
        ".section .text\n");

// TODO: D_main_8003DEDC is only used by C code in this file, through an extern.
// It should become a literal or const there; until then its bytes are emitted here.
__asm__(".section .rodata\n"
        ".align 2\n"
        ".globl D_main_8003DEDC\n"
        "D_main_8003DEDC:\n"
        ".word 0x3E99999A\n"
        ".section .text\n");

INCLUDE_RODATA("asm/nonmatchings/main/streamed_voices_3d_audio", D_main_8003DEE0);

INCLUDE_ASM("asm/nonmatchings/main/streamed_voices_3d_audio", fake_func_80099C4C);
