#include "common.h"

#include "main/6C310.h"
#include "mission_overlay/0C4DB0.h"
#include "hmp.h"
#include "game_settings.h"
#include "main/3F160.h"
#include "main/bss_80139020.h"
#include "rs_math.h"
u16 revalidateNpcSlotIterator(struct findActiveNpcInSlotChain_arg1 *);

// Interim BSS externs
extern struct Radar *gRadar;
extern u16 D_mission_overlay_8010BFF0[];
extern s16 D_mission_overlay_8010C080; //
// nonmatching gRadar, 0x10
// nonmatching D_mission_overlay_8010BFF0, 0x10
// nonmatching D_mission_overlay_8010C000, 0x80
// nonmatching D_mission_overlay_8010C080, 0x10 (last bss variable, has padding after it)


struct RadarVec3 {
    f32 v[3];
};

struct RadarTargetSource {
    u8 pad00[6];
    u16 npcIdx;             /* 0x06 */
    u8 pad08[8];
    struct RadarVec3 pos;   /* 0x10 */
};

struct UnkRegisteredObject {
    u8 pad00[0x10];
    struct RadarVec3 pos;   /* 0x10 */
    u8 pad1C[0x10];
    u8 *unk2C;              /* 0x2C */
    s32 reqBool;            /* 0x30 */
    s32 reqCountIdx;        /* 0x34 */
    s32 reqCount;           /* 0x38 */
    s32 blockBool;          /* 0x3C */
    s32 maxCountIdx;        /* 0x40 */
    s32 maxCount;           /* 0x44 */
};

extern struct UnkRegisteredObject *D_mission_overlay_8010C000[];
extern s32 gObjectiveCounts[0x80];
extern u8 gObjectiveBooleans[0x80];
f32 atan2Approx(f32, f32);
void *getNpcContextField8(u16);
static inline f32 sqrtfAsm(f32 x) { f32 r; __asm__ volatile("sqrt.s %0,%1" : "=f"(r) : "f"(x)); return r; }

struct RadarFaceView {
    u32 flags;         /* 0x00 */
    u32 stuffed;       /* 0x04 */
    u32 unk08;         /* 0x08 */
    s16 vi[3];         /* 0x0C */
    u16 pad12;
    s16 tc[3][2];      /* 0x14 */
    struct rgba color; /* 0x20 */
}; // size 0x24

f32 sinf(f32);
f32 cosf(f32);

// Interim Data externs
extern f32 D_mission_overlay_80109FE0;
extern u8 D_mission_overlay_80109FE4[];
extern u8 gRadarPaletteNormal[0x30];
extern u8 gRadarPaletteInverted[0x30];
extern u8 gRadarPaletteAtSt[0x30];

/*
f32 D_mission_overlay_80109FE0 = 0.25f
u8 D_mission_overlay_80109FE4[][2] { 
    {0x19, 0x0C},
    {0x17, 0x0C},
    {0x12, 0x0D},
    {0x13, 0x0C},
    {0x14, 0x0D},
    {0x16, 0x0D},
    {0x18, 0x0D},
    {0x15, 0x0E},
    {0xFF, 0x00},
    {0x00, 0x00},
};
u8 gRadarPaletteNormal[0x30] = {...};
u8 gRadarPaletteInverted[0x30] = {...};
u8 gRadarPaletteAtSt[0x30] = {...};
u32 data_junk_0C4DB0 D_mission_overlay_8010A088[] = {
    0x08042880,
    0x00000000,
};
*/

extern struct hmp_context D_main_bss_80136DC0;
extern u16 D_main_bss_80136DF8;
extern struct hmp_tile *D_main_bss_80136DC4;

void plotRadarBlipColumn(struct Radar *radar, s32 x) {
    s32 y;
    s32 end;
    s32 maxY;
    u16 *idx;
    struct hmp_tile *tiles;
    struct hmp_tile *tile;
    u8 *col;
    u8 *px;

    y = radar->unk85E - 16;
    end = radar->unk85E + 16;
    maxY = D_main_bss_80136DC0.height - 1;
    col = &radar->colorIndexes[x & 0x1F];
    if (x < 0) {
        idx = D_main_bss_80136DC0.tile_indices;
    } else if (x >= D_main_bss_80136DC0.width) {
        idx = D_main_bss_80136DC0.tile_indices + (D_main_bss_80136DC0.width - 1);
    } else {
        idx = D_main_bss_80136DC0.tile_indices + x;
    }
    if (y > 0) {
        if (y <= maxY) {
            idx += y * D_main_bss_80136DF8;
        } else {
            idx += maxY * D_main_bss_80136DF8;
        }
    }
    tiles = D_main_bss_80136DC0.tiles;
    while (y < end) {
        tile = &tiles[*idx & 0x1FFF];
        px = &col[(y & 0x1F) << 6];
        px[0] = (((tile->height_values[0] + 0x80) * 16 / 22) & ~0xF) | ((u8)(tile->height_values[2] - 0x80) / 22);
        y++;
        px[0x20] = (((tile->height_values[10] + 0x80) * 16 / 22) & ~0xF) | ((u8)(tile->height_values[12] - 0x80) / 22);
        if (y > 0 && y < maxY) {
            idx += D_main_bss_80136DC0.width;
        }
    }
}

void plotRadarBlipRow(struct Radar *radar, s32 y) {
    s32 x;
    s32 end;
    s32 maxX;
    u16 *idx;
    struct hmp_tile *tiles;
    struct hmp_tile *tile;
    u8 *row;
    u8 *px;

    x = radar->unk85C - 16;
    end = radar->unk85C + 16;
    maxX = D_main_bss_80136DC0.width - 1;
    row = &radar->colorIndexes[(y & 0x1F) << 6];
    if (y < 0) {
        idx = D_main_bss_80136DC0.tile_indices;
    } else if (y < D_main_bss_80136DC0.height) {
        idx = D_main_bss_80136DC0.tile_indices + y * D_main_bss_80136DC0.width;
    } else {
        idx = D_main_bss_80136DC0.tile_indices + (D_main_bss_80136DC0.height - 1) * D_main_bss_80136DC0.width;
    }
    if (x > 0) {
        if (x <= maxX) {
            idx += x;
        } else {
            idx += maxX;
        }
    }
    tiles = D_main_bss_80136DC4;
    while (x < end) {
        tile = &tiles[*idx & 0x1FFF];
        px = &row[x & 0x1F];
        px[0] = (((tile->height_values[0] + 0x80) * 16 / 22) & ~0xF) | ((u8)(tile->height_values[2] - 0x80) / 22);
        x++;
        px[0x20] = (((tile->height_values[10] + 0x80) * 16 / 22) & ~0xF) | ((u8)(tile->height_values[12] - 0x80) / 22);
        if (x > 0 && x < maxX) {
            idx++;
        }
    }
}

extern u32 D_mission_overlay_8010CA1C;
extern s32 gCurrentLevel;
void *rs_malloc(u32, u16);
u16 registerHmtTextureInTable(struct material_entry *, struct texture_entry *, u8);
u16 loadAndRelocateAsset(char *, char *, u32);
s32 clearStructPair2C30(struct meshdef1 *);
void *findNamedEntryInCurrentObject(char *);
void normalize_vector(Vec3f);
void initVec4TripletFromArgs(Mat4x3, f32, f32, f32);
void addVec3At0x24(Mat4x3, f32, f32, f32);
char *strcpy(char *, const char *);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0C4DB0", initializeRadar);

#if 0
// NON_MATCHING: score 37 - face init loop: target bases its address giv at face+0x23 (color.a), mine at face+0x08; branch block order of the color if/else
struct Radar *initializeRadar(struct meshdef0_inner **outMesh, Mat4x3 **outMtx) {
    struct Radar *radar;
    struct RadarFaceView *face;
    struct meshdef1 **node;
    struct facegroup *fg;
    struct radar_face *rf;
    u32 i;
    u32 j;
    u32 k;
    u32 best;
    u32 count;
    s32 n;
    f32 a;
    f32 bestD;
    f32 dd;
    f32 ang;
    f32 d[3];
    f32 c[3];
    f32 e[3];
    struct vertex tmp;
    f32 angles[8];

    gRadar = radar = rs_malloc(sizeof(struct Radar), 0);
    radar->unk85E = 0;
    radar->unk85C = 0;
    for (n = 0; n < 32; n++) {
        plotRadarBlipColumn(radar, n);
    }
    radar->material.material_type = 1;
    radar->material.misc_float = 0.2f;
    radar->material.one = 1.0f;
    radar->material.zero = 0;
    radar->material.alwaysa = 1;
    strcpy(radar->material.material_name, "radar_disp");
    radar->texture.pixel_offsets[0] = radar;
    if (D_mission_overlay_8010CA1C & 0x200) {
        radar->texture.plte_offset = gRadarPaletteInverted;
    } else {
        radar->texture.plte_offset = gRadarPaletteNormal;
    }
    if (gCurrentLevel == 0x14) {
        radar->texture.plte_offset = gRadarPaletteAtSt;
    }
    radar->texture.one = 1;
    radar->texture.height = 64;
    radar->texture.width = 64;
    radar->texture.flags_type = 0x300;
    radar->texture.texture_name_offset = radar->material.material_name;
    radar->textureId1 = registerHmtTextureInTable(&radar->material, &radar->texture, 0);
    radar->textureId2 = loadAndRelocateAsset("ov/ov_rdir", NULL, 0);

    radar->radarmeshdef1.unk0C = 0x2770000;
    radar->radarmeshdef1.vertex_counts[0] = 11;
    radar->radarmeshdef1.facegroup_pointer = &radar->facegroup;
    radar->radarmeshdef0.unknown_meshdef0_pointer1 = NULL;
    radar->radarmeshdef0.unknown_meshdef0_pointer0 = NULL;
    radar->radarmeshdef0.prev_meshdef0_pointer = NULL;
    radar->radarmeshdef0.next_meshdef0_pointer = NULL;
    radar->radarmeshdef0.meshdef1_pointer = &radar->radarmeshdef1;
    radar->radarmeshdef0.two_floats[0] = 0.0f;
    radar->radarmeshdef1.prev_meshdef1_pointer = NULL;
    radar->radarmeshdef1.next_meshdef1_pointer = NULL;
    radar->radarmeshdef1.unk08 = 0;
    radar->radarmeshdef1.some_float = 0.0f;
    radar->radarmeshdef1.unk10 = 0;
    radar->radarmeshdef1.vertex_counts[1] = 0;
    radar->radarmeshdef1.vertex_pointers[0] = radar->hudOctagonCorners;
    radar->radarmeshdef1.vertex_pointers[1] = NULL;
    clearStructPair2C30(&radar->radarmeshdef1);

    radar->facegroup.prev_facegroup = NULL;
    radar->facegroup.next_facegroup = NULL;
    radar->facegroup.face_offset = (struct face *)radar->faces;
    radar->facegroup.face_count = 8;
    face = (struct RadarFaceView *)radar->faces;
    for (n = 0; n < 16; n++, face++) {
        face->flags = 4;
        face->stuffed = 0x090C8005;
        face->unk08 = 0;
        face->flags |= 0x82;
        face->vi[0] = 10;
        face->vi[1] = n % 8;
        face->vi[2] = (n + 1) % 8;
        face->tc[0][0] = 0x800;
        face->tc[0][1] = 0x1000;
        face->tc[1][0] = 0;
        face->tc[1][1] = 0;
        face->tc[2][0] = 0x1000;
        face->tc[2][1] = 0;
        if (n >= 8) {
            face->color.r = 255;
            face->color.g = 255;
            face->color.b = 255;
            face->color.a = 210;
            face->unk08 = radar->textureId1 << 16;
        } else {
            face->color.r = 255;
            face->color.g = 143;
            face->color.b = 32;
            face->color.a = 255;
            face->unk08 = radar->textureId2 << 16;
        }
    }

    for (n = 0; n < 8; n++) {
        a = n;
        a *= M_PI_F;
        a *= 2.0f;
        a /= 8.0f;
        a -= M_PI_F / 8.0f;
        radar->hudOctagonCorners[n].x = sinf(a) * 256.0f;
        radar->hudOctagonCorners[n].y = -cosf(a) * 256.0f;
        radar->hudOctagonCorners[n].z = 0;
    }
    radar->hudObjectiveSlice[2].x = 0;
    radar->hudObjectiveSlice[2].y = 0;
    radar->hudObjectiveSlice[2].z = 0;

    node = findNamedEntryInCurrentObject("ckp_ra");
    if (node != NULL) {
        radar->unkDD0 = 1;
        c[0] = c[1] = c[2] = 0.0f;
        for (i = 0; i < 9; i++) {
            c[0] += (*node)->vertex_pointers[0][i].x;
            c[1] += (*node)->vertex_pointers[0][i].y;
            c[2] += (*node)->vertex_pointers[0][i].z;
        }
        c[0] /= 9.0f;
        c[1] /= 9.0f;
        c[2] /= 9.0f;
        radar->cockpitObjectiveSlice[2].x = (*node)->vertex_pointers[0][0].x;
        radar->cockpitObjectiveSlice[2].y = (*node)->vertex_pointers[0][0].y;
        radar->cockpitObjectiveSlice[2].z = (*node)->vertex_pointers[0][0].z;
        e[0] = (*node)->vertex_pointers[0][0].x - c[0];
        e[1] = (*node)->vertex_pointers[0][0].y - c[1];
        e[2] = (*node)->vertex_pointers[0][0].z - c[2];
        bestD = e[0] * e[0] + e[1] * e[1] + e[2] * e[2];
        best = 0;
        for (i = 1; i < 9; i++) {
            e[0] = (*node)->vertex_pointers[0][i].x - c[0];
            e[1] = (*node)->vertex_pointers[0][i].y - c[1];
            e[2] = (*node)->vertex_pointers[0][i].z - c[2];
            dd = e[0] * e[0] + e[1] * e[1] + e[2] * e[2];
            if (dd < bestD) {
                radar->cockpitObjectiveSlice[2].x = (*node)->vertex_pointers[0][i].x;
                radar->cockpitObjectiveSlice[2].y = (*node)->vertex_pointers[0][i].y;
                radar->cockpitObjectiveSlice[2].z = (*node)->vertex_pointers[0][i].z;
                bestD = dd;
                best = i;
            }
        }
        count = 0;
        for (i = 0; i < 9; i++) {
            if (i == best) {
                continue;
            }
            d[0] = (*node)->vertex_pointers[0][i].x - (*node)->vertex_pointers[0][best].x;
            d[1] = (*node)->vertex_pointers[0][i].y - (*node)->vertex_pointers[0][best].y;
            d[2] = 0.0f;
            normalize_vector(d);
            ang = atan2Approx(d[0], -d[1]);
            for (j = 0; j < count; j++) {
                if (ang < angles[j]) {
                    break;
                }
            }
            for (k = count; k != j; k--) {
                radar->cockpitOctagonCorners[k] = radar->cockpitOctagonCorners[k - 1];
                angles[k] = angles[k - 1];
            }
            count++;
            radar->cockpitOctagonCorners[j] = (*node)->vertex_pointers[0][i];
            angles[j] = ang;
        }
        tmp = radar->cockpitOctagonCorners[count - 1];
        for (i = count - 1; i != 0; i--) {
            radar->cockpitOctagonCorners[i] = radar->cockpitOctagonCorners[i - 1];
        }
        radar->cockpitOctagonCorners[0] = tmp;
        fg = (*node)->facegroup_pointer;
        rf = (struct radar_face *)fg->face_offset;
        for (i = 0; i < fg->face_count; i++) {
            rf->flags |= 0x100;
            rf = (struct radar_face *)((u8 *)rf + ((rf->stuffed_data & 0x3F000000) >> 22));
        }
    } else {
        radar->unkDD0 = 0;
    }
    *outMesh = &radar->radarmeshdef0;
    *outMtx = &radar->matrix1;
    initVec4TripletFromArgs(radar->matrix1, 0.2f, 0.2f, 0.2f);
    addVec3At0x24(radar->matrix1, 0.0f, -0.25f, 1.0f);
    radar->numRadarDots = 0;
    radar->unkDC8 = -1;
    radar->unkDCC = 2.0f;
    return radar;
}
#endif

void updateCraftSelectAnimState(struct Radar *radar, f32 *craft, f32 dirX, f32 dirZ, f32 alpha) {
    struct RadarFaceView *face;
    s32 i;
    s32 cu;
    s32 cv;
    s16 pu;
    s16 pv;
    u32 fu;
    u32 fv;
    f32 f;
    f32 s;
    f32 c;
    f32 a;

    face = &((struct RadarFaceView *)radar->faces)[8];
    f = craft[0] * 0.5f;
    f = 2.0f * (f - (s32)f);
    fu = f * 4096.0f * 0.015625f;
    cu = ((fu + ((s16)(radar->unk85C % 32) << 7)) & 0xFFF) | 0x1000;
    f = craft[2] * 0.5f;
    f = 2.0f * (f - (s32)f);
    fv = f * 4096.0f * 0.015625f;
    cv = ((fv + ((s16)(radar->unk85E % 32) << 7)) & 0xFFF) | 0x1000;
    a = -M_PI_F / 8.0f;
    s = sinf(a);
    c = cosf(a);
    pu = (u32)(cu + (s * dirZ + c * dirX) * 0.45f * 4096.0f);
    pv = (u32)(cv - -(c * dirZ - s * dirX) * 0.45f * 4096.0f);
    for (i = 0; i < 8; i++, face++) {
        face->tc[0][0] = cu;
        face->tc[0][1] = cv;
        a = i + 1;
        a *= M_PI_F;
        a *= 2.0f;
        a /= 8.0f;
        a -= M_PI_F / 8.0f;
        face->tc[1][0] = pu;
        face->tc[1][1] = pv;
        s = sinf(a);
        c = cosf(a);
        face->tc[2][0] = pu = (u32)(cu + (s * dirZ + c * dirX) * 0.45f * 4096.0f);
        face->tc[2][1] = pv = (u32)(cv - -(c * dirZ - s * dirX) * 0.45f * 4096.0f);
        face->color.a = (u32)(alpha * 210.0f);
    }
}

void placeRadarDots(struct Radar *radar, f32 *craft) {
    struct findActiveNpcInSlotChain_arg1 iter;
    s32 minX;
    s32 maxX;
    s32 minZ;
    s32 maxZ;
    s32 i;
    s32 count;
    u16 near;
    u16 idx;
    u8 color;
    struct D_80130BB8_type *ctx;
    f32 *pos;
    s32 px;
    s32 pz;
    u16 pix;
    u8 *p;
    u8 *q;
    f32 dx;
    f32 dz;

    minX = 2.0f * (craft[0] * 0.5f) - 28.8f;
    maxX = 2.0f * (craft[0] * 0.5f) + 28.8f;
    minZ = 2.0f * (craft[2] * 0.5f) - 28.8f;
    maxZ = 2.0f * (craft[2] * 0.5f) + 28.8f;
    count = i = 0;
    for (; D_mission_overlay_80109FE4[i] != 0xFF; i += 2) {
        near = 0;
        if (count >= 64) {
            break;
        }
        color = D_mission_overlay_80109FE4[i + 1];
        idx = findActiveNpcInSlotChain(D_main_bss_80139560[D_mission_overlay_80109FE4[i]], &iter);
        while (idx != 0xFFFF) {
            ctx = getNpcContextByIndex(idx);
            if (ctx != NULL && (pos = (f32 *)ctx->unk08) != NULL) {
                px = 2.0f * (pos[0] * 0.5f) - 1.0f;
                pz = 2.0f * (pos[2] * 0.5f) - 1.0f;
                if (minX < px && px < maxX && minZ < pz && pz < maxZ) {
                    pix = ((px & 0x3F) >> 1) + ((pz & 0x3F) << 5);
                    radar->dotBackups[count].tlPixelIndex = pix;
                    p = &radar->colorIndexes[pix];
                    radar->dotBackups[count].tlOrigColorIndex = *p;
                    radar->dotBackups[count].trOrigColorIndex = radar->colorIndexes[(pix + 1) & 0x7FF];
                    radar->dotBackups[count].blOrigColorIndex = radar->colorIndexes[(pix + 0x20) & 0x7FF];
                    radar->dotBackups[count].brOrigColorIndex = radar->colorIndexes[(pix + 0x21) & 0x7FF];
                    if (color == 0xE) {
                        if (px & 1) {
                            *p = color | (*p & 0xF0);
                        } else {
                            *p = (*p & 0xF) | (color << 4);
                        }
                    } else if (px & 1) {
                        *p = color | (*p & 0xF0);
                        pix = (pix + 1) & 0x7FF;
                        p = &radar->colorIndexes[pix];
                        *p = (*p & 0xF) | (color << 4);
                        pix = (pix + 0x1F) & 0x7FF;
                        p = &radar->colorIndexes[pix];
                        *p = color | (*p & 0xF0);
                        q = &radar->colorIndexes[(pix + 1) & 0x7FF];
                        *q = (*q & 0xF) | (color << 4);
                    } else {
                        *p = color | (color << 4);
                        radar->colorIndexes[(pix + 0x20) & 0x7FF] = color | (color << 4);
                    }
                    count++;
                    if (count >= 64) {
                        break;
                    }
                    dx = pos[0] - craft[0];
                    dz = pos[2] - craft[2];
                    if (dx * dx + dz * dz < D_mission_overlay_80109FE0 * D_mission_overlay_80109FE0) {
                        near++;
                    }
                }
            }
            idx = revalidateNpcSlotIterator(&iter);
        }
        D_mission_overlay_8010BFF0[i >> 1] = near;
    }
    radar->numRadarDots = count;
}

void findClosestRadarContactAndSetSweep(struct Radar *radar, f32 *craft, f32 *unused, f32 scale) {
    f32 d[3];
    s32 i;
    s32 best;
    f32 bestDist;
    f32 dist;
    struct UnkRegisteredObject *obj;
    s32 visible;
    struct RadarTargetSource *src;
    struct RadarVec3 *p;

    best = -1;
    for (i = 0; i < D_mission_overlay_8010C080; i++) {
        obj = D_mission_overlay_8010C000[i];
        visible = 1;
        if (obj->reqBool > 0) {
            visible = gObjectiveBooleans[obj->reqBool - 1] != 0;
        }
        if (obj->reqCountIdx > 0 && gObjectiveCounts[obj->reqCountIdx - 1] < obj->reqCount) {
            visible = 0;
        }
        if (obj->blockBool > 0 && gObjectiveBooleans[obj->blockBool - 1] != 0) {
            visible = 0;
        }
        if (obj->maxCountIdx > 0 && gObjectiveCounts[obj->maxCountIdx - 1] >= obj->maxCount) {
            visible = 0;
        }
        if (visible) {
            src = (struct RadarTargetSource *)obj->unk2C;
            if (src != NULL) {
                if (src->npcIdx != 0xFFFF && (p = getNpcContextField8(src->npcIdx)) != NULL) {
                    obj->pos = *p;
                } else {
                    obj->pos = src->pos;
                }
            }
            d[0] = obj->pos.v[0] - craft[0];
            d[2] = obj->pos.v[2] - craft[2];
            dist = d[0] * d[0] + d[2] * d[2];
            if (best < 0 || dist < bestDist) {
                best = i;
                bestDist = dist;
            }
        } else if (i == radar->unkDC8) {
            radar->unkDC8 = -1;
        }
    }
    if (radar->unkDC8 >= 0) {
        if (best != radar->unkDC8) {
            d[0] = D_mission_overlay_8010C000[radar->unkDC8]->pos.v[0] - craft[0];
            d[2] = D_mission_overlay_8010C000[radar->unkDC8]->pos.v[2] - craft[2];
            dist = d[0] * d[0] + d[2] * d[2];
            dist *= 1.5625f;
            if (best >= 0 && bestDist < dist) {
                radar->unkDC8 = best;
                radar->unkDCC = 0.0f;
            }
        } else if (best < 0) {
            radar->unkDC8 = best;
            radar->unkDCC = 0.0f;
        } else {
            goto sweep;
        }
    } else {
        radar->unkDC8 = best;
        radar->unkDCC = 0.0f;
    }
    if (radar->unkDC8 >= 0) {
    sweep:
        d[0] = D_mission_overlay_8010C000[radar->unkDC8]->pos.v[0] - craft[0];
        d[2] = D_mission_overlay_8010C000[radar->unkDC8]->pos.v[2] - craft[2];
        dist = sqrtfAsm(d[0] * d[0] + d[2] * d[2]);
        if (dist > 8.0f) {
            if (dist > 20.0f) {
                dist = 20.0f;
            }
            dist = 1.0f - (dist - 8.0f) / 12.0f;
            radar->unkDBC = atan2Approx(d[0], d[2]) * 57.29578f;
            radar->unkDC0 = dist * 145.0f + 15.0f;
            radar->unkDC4 = (1.0f - dist) * scale;
        } else {
            radar->unkDC4 = 0.0f;
        }
    } else {
        radar->unkDC4 = 0.0f;
    }
}

f32 sinfApprox(f32);
f32 floatModulo(f32, f32);

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0C4DB0", renderRadarSweep);

#if 0
// NON_MATCHING: score 33 - loop head: target truncs start+0.5 twice (seg and frac from a copied reg), mine CSEs one trunc; hoisted const fregs permuted
void renderRadarSweep(struct Radar *radar, f32 *craft, f32 dirX, f32 dirZ) {
    struct rgba col;
    struct RadarFaceView *face;
    struct vertex *v;
    s32 n;
    f32 t;
    f32 start;
    f32 end;
    f32 range;
    f32 acc;
    f32 frac;
    s32 seg;
    s32 i0;
    s32 next;
    f32 x;

    face = &((struct RadarFaceView *)radar->faces)[7];
    v = radar->radarmeshdef1.vertex_pointers[0];
    n = 0;
    if (radar->unkDC4 > 0.0f) {
        if (radar->unkDCC < 1.0f) {
            t = (sinf(radar->unkDCC * 3.0f * 2.0f * M_PI_F - M_PI_F / 2.0f) + 1.0f) * 0.5f;
            col.r = (u32)(t * 0.0f + 255.0f);
            col.g = (u32)(t * 77.0f + 143.0f);
            col.b = (u32)(t * 188.0f + 32.0f);
            t = radar->unkDCC / 0.33333334f;
            if (t < 1.0f) {
                col.a = (u32)(t * 255.0f);
            } else {
                col.a = 255;
            }
        } else {
            col.r = 255;
            col.g = 143;
            col.b = 32;
            col.a = 255;
        }
        col.a = (u32)(col.a * radar->unkDC4);
        if (dirZ > 0.0f) {
            t = sinfApprox(dirX);
        } else {
            t = M_PI_F - sinfApprox(dirX);
        }
        start = floatModulo((radar->unkDBC - radar->unkDC0) * 0.017453292f + 12.566371f - t, 6.2831855f);
        end = floatModulo((radar->unkDBC + radar->unkDC0) * 0.017453292f + 12.566371f - t, 6.2831855f);
        if (end < start) {
            end += 6.2831855f;
        }
        acc = 0.0f;
        start /= 0.7853982f;
        end /= 0.7853982f;
        range = end - start;
        if (start < end) {
            do {
                x = start + 0.5f;
                frac = x;
                seg = (s32)x;
                frac -= (s32)frac;
                i0 = seg % 8;
                face->vi[1] = i0;
                next = (i0 + 1) % 8;
                face->vi[2] = next;
                if (n == 0) {
                    v[8].x = v[i0].x + (v[next].x - v[i0].x) * frac;
                    v[8].y = v[i0].y + (v[next].y - v[i0].y) * frac;
                    v[8].z = v[i0].z + (v[next].z - v[i0].z) * frac;
                    face->vi[1] = 8;
                }
                face->tc[1][0] = (u32)(acc / range * 4096.0f);
                acc += 1.0f - frac;
                if (acc > range) {
                    acc = range;
                }
                face->tc[2][0] = (u32)(acc / range * 4096.0f);
                start += 1.0f - frac;
                if (start > end) {
                    x = end + 0.5f;
                    frac = x;
                    frac -= (s32)frac;
                    v[9].x = v[i0].x + (v[(i0 + 1) % 8].x - v[i0].x) * frac;
                    v[9].y = v[i0].y + (v[(i0 + 1) % 8].y - v[i0].y) * frac;
                    v[9].z = v[i0].z + (v[(i0 + 1) % 8].z - v[i0].z) * frac;
                    start = end;
                    face->vi[2] = 9;
                }
                face->color = col;
                n++;
                face--;
            } while (n < 8 && start < end);
        }
    }
    radar->facegroup.face_offset = (struct face *)(face + 1);
    radar->facegroup.face_count = n + 8;
}
#endif

struct RadarMat43 {
    f32 m[4][3];
};

struct RadarCamRef {
    u8 pad00[4];
    u16 unk04;
};

extern struct RadarCamRef *D_main_bss_80138D1C;
extern u16 D_main_bss_80137F3C;
extern f32 D_mission_overlay_8010BFDC;
f32 *getPlayerCraftRecordByIdx(s32);
f32 getConfigFloatValue(void);
u8 isHudSecondaryWeaponActive(void);
u8 getHudSecondaryWeponCount(void);
void copyCurrentObjectMatrix(struct RadarMat43 *);
void updateCraftSelectAnimState(struct Radar *, f32 *, f32, f32, f32);
void findClosestRadarContactAndSetSweep(struct Radar *, f32 *, f32 *, f32);
void renderRadarSweep(struct Radar *, f32 *, f32, f32);
void placeRadarDots(struct Radar *, f32 *);


void renderRadarMinimap(struct Radar *radar) {
    f32 *craft;
    s32 i;
    u16 pix;
    s32 cx;
    s32 cy;
    f32 speed;
    f32 alpha;

    craft = getPlayerCraftRecordByIdx(0);
    for (i = radar->numRadarDots - 1; i >= 0; i--) {
        pix = radar->dotBackups[i].tlPixelIndex;
        radar->colorIndexes[pix] = radar->dotBackups[i].tlOrigColorIndex;
        radar->colorIndexes[(pix + 1) & 0x7FF] = radar->dotBackups[i].trOrigColorIndex;
        radar->colorIndexes[(pix + 0x20) & 0x7FF] = radar->dotBackups[i].blOrigColorIndex;
        radar->colorIndexes[(pix + 0x21) & 0x7FF] = radar->dotBackups[i].brOrigColorIndex;
    }
    radar->numRadarDots = 0;
    cx = craft[0] * 0.5f;
    cy = craft[2] * 0.5f;
    if (cx != radar->unk85C || cy != radar->unk85E) {
        if (cy < radar->unk85E) {
            plotRadarBlipRow(radar, radar->unk85E - 16);
            radar->unk85E--;
        } else if (radar->unk85E < cy) {
            plotRadarBlipRow(radar, radar->unk85E + 16);
            radar->unk85E++;
        }
        if (cx < radar->unk85C) {
            plotRadarBlipColumn(radar, radar->unk85C - 16);
            radar->unk85C--;
        } else if (radar->unk85C < cx) {
            plotRadarBlipColumn(radar, radar->unk85C + 16);
            radar->unk85C++;
        }
    }
    speed = sqrtfAsm(craft[3] * craft[3] + craft[5] * craft[5]);
    if (D_main_bss_80138D1C->unk04 != 3 || !(gGameSettings.unlockAndSettingsFlags[0] & 0x10) || radar->unkDD0 == 0) {
        radar->radarmeshdef1.vertex_pointers[0] = radar->hudOctagonCorners;
        *(struct RadarMat43 *)radar->radarmeshdef0.mtx = *(struct RadarMat43 *)radar->matrix1;
        alpha = D_mission_overlay_8010BFDC;
    } else {
        copyCurrentObjectMatrix((struct RadarMat43 *)radar->radarmeshdef0.mtx);
        radar->radarmeshdef1.vertex_pointers[0] = radar->cockpitOctagonCorners;
        if ((gGameSettings.unlockAndSettingsFlags[0] & 0x10) && !(D_main_bss_80137F3C & 0x100) &&
            getConfigFloatValue() == 0.0f && (!isHudSecondaryWeaponActive() || !getHudSecondaryWeponCount())) {
            alpha = 1.0f;
        } else {
            alpha = 0.0f;
        }
    }
    updateCraftSelectAnimState(radar, craft, craft[3] / speed, craft[5] / speed, alpha);
    findClosestRadarContactAndSetSweep(radar, craft, &craft[3], alpha);
    renderRadarSweep(radar, craft, craft[3] / speed, craft[5] / speed);
    placeRadarDots(radar, craft);
    findMatchingTextureRecursive(radar->textureId1, &radar->material, &radar->texture, 0);
}

u16 lookupCraftValueByLevelKey(s32 arg0) {
    s32 i = 0;

    while (D_mission_overlay_80109FE4[i] != 0xFF) {
        if (D_mission_overlay_80109FE4[i] == arg0) {
            break;
        }
        i += 2;
    }
    if (D_mission_overlay_80109FE4[i] != 0xFF) {
        return D_mission_overlay_8010BFF0[i >> 1];
    }
    return 0;
}

void resetCraftSelectionCounter(void) {
    D_mission_overlay_8010C080 = 0;
}

void *getLevelDatItemByName(char *);

void registerObjectAndResolveDatItem(struct UnkRegisteredObject *arg0) {
    void *item;

    if (D_mission_overlay_8010C080 < 32) {
        D_mission_overlay_8010C000[D_mission_overlay_8010C080++] = arg0;
        if (arg0->unk2C != 0) {
            if (*(arg0->unk2C + (u32)arg0) == '-') {
                arg0->unk2C = 0;
            } else {
                item = getLevelDatItemByName((char *)(arg0->unk2C + (u32)arg0));
                if (item != NULL) {
                    arg0->unk2C = item;
                } else {
                    arg0->unk2C = 0;
                }
            }
        }
    }
}

void getAvailableShipsForLevel(void) {
    f32 *temp_v0;
    s32 var_s0;
    struct Radar *temp_s1;

    temp_s1 = gRadar;
    temp_v0 = getCraftRecordByIdx(0);
    temp_s1->unk85C = temp_v0[0] * 0.5f;
    temp_s1->unk85E = temp_v0[2] * 0.5f;
    for (var_s0 = -0x10; var_s0 < 0x10; var_s0++) {
        plotRadarBlipColumn(temp_s1, temp_s1->unk85C + var_s0);
    }
    temp_s1->numRadarDots = 0;
    findMatchingTextureRecursive(temp_s1->textureId1, &temp_s1->material, &temp_s1->texture, 0);
    temp_s1->unkDC8 = -1U;
    temp_s1->unkDCC = 0.0f;
}

void accumulateClampedFloatField(struct Radar *arg0, f32 arg1) {
    if (arg0->unkDCC < 1.0f) {
        arg0->unkDCC += arg1;
    }
}

u8 getDisplayItemStateByte(struct Radar *arg0) {
    return arg0->unkDD0;
}

INCLUDE_ASM("asm/nonmatchings/mission_overlay/0C4DB0", fake_func_800C64A4);

// DO NOT DELTE ME I AM REQUIRED FOR MATCHING
const u32 rodat_junk_0C4DB0[] = {
    0x93C30004,
    0x3C01801D,
    0x00220821,
};
