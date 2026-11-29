#include "common.h"

#include "hob.h"
#include "common_variables.h"
#include "game_settings.h"
#include "levels.h"

#include "main/bss_80139020.h"
#include "main/3F160.h"
#include "main/5AD20.h"

struct vertex D_main_8009ECC0[] = {
    {0xFF80, 0x0000, 0xFF80, 0x0000},
    {0x0080, 0x0000, 0xFF80, 0x0000},
    {0x0080, 0x0000, 0x0080, 0x0000},
    {0xFF80, 0x0000, 0x0080, 0x0000},
};

f32 D_main_8009ECE0[] = {
    5.0f,
    -5.0f,
    21.0f,
    -21.0f,
};

INCLUDE_ASM("asm/nonmatchings/main/5AD20", loadTopCloudsAsset);

INCLUDE_ASM("asm/nonmatchings/main/5AD20", updateWalkerParticlePositions);

INCLUDE_RODATA("asm/nonmatchings/main/5AD20", D_main_8003AE10);

INCLUDE_ASM("asm/nonmatchings/main/5AD20", loadSkyHorizonHob);

struct TrailSegment {
    struct TrailSegment *next; /* 0x00 */
    struct TrailSegment *prev; /* 0x04 */
    u8 pad08[0x1C - 8];
    f32 unk1C;                 /* 0x1C */
    u8 pad20[0x5C - 0x20];
};

struct SkyTrailMesh {
    u8 pad00[0x1C];
    struct TrailSegment *list; /* 0x1C */
};

struct SkyTrailState {
    u8 pad00[0x18];
    struct SkyTrailMesh *mesh;       /* 0x18 */
    struct TrailSegment segments[16]; /* 0x1C, two rings of 8 */
};

f32 atan2Approx(f32, f32);

static inline f32 fabsfAsm(f32 x) { f32 r; __asm__ volatile("abs.s %0,%1" : "=f"(r) : "f"(x)); return r; }

void linkDirectionalTrailSegments(f32 *frame, struct SkyTrailState *state) {
    struct TrailSegment *segments = state->segments;
    s32 first;
    s32 last;
    s32 i;
    s32 center;
    struct TrailSegment *seg;

    if (0.7f < fabsfAsm(frame[4])) {
        first = 0;
        last = 7;
    } else {
        center = (s32)(atan2Approx(frame[3], frame[5]) / 0.7853982f) & 7;
        first = center - 2;
        last = center + 2;
    }
    /* seg is built with integer arithmetic to get the target addu operand order */
    for (i = first; i <= last; i++) {
        seg = (struct TrailSegment *)((i & 7) * 0x5C + (s32)segments);
        if (i != first) {
            seg->prev = &segments[((i - 1) & 7) + 8];
        } else {
            seg->prev = NULL;
        }
        seg = (struct TrailSegment *)((i & 7) * 0x5C + (s32)segments);
        seg->next = &segments[(i & 7) + 8];
        seg[8].prev = seg;
        if (i != last) {
            seg[8].next = &segments[(i + 1) & 7];
        } else {
            seg[8].next = NULL;
        }
    }
    state->mesh->list = &state->segments[first & 7];
}

INCLUDE_ASM("asm/nonmatchings/main/5AD20", setupWalkerSpriteTileQuad);

struct SkyLightDir {
    u8 pad00[0x10];
    struct Struct3f dir; /* 0x10 */
};

struct SkyListNode {
    struct SkyListNode *next;
    struct SkyListNode *prev;
};

struct SkyObjectList {
    struct SkyListNode *head;
};

struct SkyWalker {
    s32 unk000;                       /* 0x000 */
    f32 scale;                        /* 0x004 */
    f32 horizonY;                     /* 0x008 */
    f32 pitchDivisor;                 /* 0x00C */
    u8 pad010[8];
    u8 *mesh;                         /* 0x018 */
    struct TrailSegment segments[16]; /* 0x01C */
    u8 pad5DC[0xED4 - 0x5DC];
    u8 *bodyMesh[2];                  /* 0xED4 */
    s32 bodyCount;                    /* 0xEDC */
    struct Struct3f bodyOffset[2];    /* 0xEE0 */
    f32 bodyScale[2];                 /* 0xEF8 */
    u8 *particles;                    /* 0xF00 */
    struct Struct3f lightDir;         /* 0xF04 */
    s32 unkF10;                       /* 0xF10 */
};

struct SkyNpc {
    u8 pad00[4];
    struct SkyWalker *walker;
};

struct SkyCameraSet {
    u8 pad00[0x48];
    struct SkyLightDir *light;
};

extern u8 D_main_bss_80130B38;
extern u8 D_main_bss_80130B63;
extern struct SkyCameraSet D_main_bss_80136DC0;
extern struct SkyLightDir *D_main_bss_80136E08;
extern u8 *D_main_bss_80138D1C;
extern char D_main_8003AE10[];

void *rs_malloc(u32, u16);
void rs_free(void *);
s32 sprintf(char *, const char *, ...);
s32 isCraftAvailableByIdx(s32);
void load_hmt_and_hob(char *, f32 *, u16, u32);
u8 *walkMeshdef0List(char *);
void loadSkyHorizonHob(struct SkyWalker *);
void loadTopCloudsAsset(struct SkyWalker *);
f32 getLevelConfigFloatA(void);
f32 getLevelConfigFloatB(void);
f32 normalize_vector(f32 *);
void initVec4TripletFromArgs(void *, f32, f32, f32);
void composeRotationMatrixSlot0(f32 (*)[3], f32);
void composeRotationMatrixSlot1(f32 (*)[3], f32);
void composeRotationMatrixSlot2(f32 (*)[3], f32);
void rotateVec3ByMat3x3(void *, f32 *, f32 *);
void applyFlagsToMeshTreeOrList(void *, s32, s32, s32);
void releaseMeshAsset(void *);
void extractOrthonormalFrameFromStruct(f32 *, void *);
void orthonormalizeFrame(f32 *);
void mat34CrossRowsAndCopyPos(void *, f32 *, f32);
void updateWalkerParticlePositions(void *, void *, struct SkyWalker *, f32 *, f32 *);
void addVec3At0x24(void *, f32, f32, f32);
void setupWalkerSpriteTileQuad(void *, struct SkyWalker *, f32 *);

static inline f32 sqrtfAsm(f32 x) { f32 r; __asm__ volatile("sqrt.s %0,%1" : "=f"(r) : "f"(x)); return r; }

/* light->dir is read through a u8 cast (and bodyMesh[0] stored through one below) so that these accesses are not
   reordered against each other; the plain struct member forms schedule differently */
static inline void orientSkyBody(f32 *v, f32 *out, struct SkyLightDir *light, f32 k, f32 r0, f32 r2, f32 r1) {
    f32 m[12];

    v[0] = -*(f32 *)((u8 *)light + 0x10);
    v[2] = -*(f32 *)((u8 *)light + 0x18);
    if (v[0] == 0.0f) {
        v[0] = 1.0f;
    }
    v[1] = -sqrtfAsm(v[0] * v[0] + v[2] * v[2]) / k;
    normalize_vector(v);
    initVec4TripletFromArgs(m, 18.0f, 18.0f, 18.0f);
    composeRotationMatrixSlot0((f32 (*)[3])m, r0);
    composeRotationMatrixSlot2((f32 (*)[3])m, r2);
    composeRotationMatrixSlot1((f32 (*)[3])m, r1);
    rotateVec3ByMat3x3(m, v, out);
}

s32 cinematicSplineWalkerNpcHandler(struct SkyNpc *npc, u16 action, u8 **arg2) {
    char path[0x28];
    f32 v[3];
    struct SkyWalker *walker;
    s32 i;
    u8 *mesh;
    struct SkyListNode *node;
    struct SkyListNode *head;
    char *name;

    walker = npc->walker;
    switch (action) {
    case 1:
        walker = rs_malloc(sizeof(struct SkyWalker), 0);
        npc->walker = walker;
        i = *(u8 *)&gGameSettings;
        if (D_main_bss_80130B39 != 0) {
            if (i == 0x13) {
                i = 0;
            }
            if (D_main_bss_80130B38 != 0) {
                i = 0x11;
            }
        }
        switch (i) {
        case 9:
            i = 8;
            break;
        case 0x10:
            i = 0;
            break;
        case 0x11:
            i = 5;
            break;
        case 0x14:
            i = 1;
            break;
        }
        sprintf(path, "level/sky_%c", (i < 10) ? i + '0' : i + 'W');
        load_hmt_and_hob(path, 0, isCraftAvailableByIdx(0) != 0 ? 2 : 0, 0);
        walker->mesh = walkMeshdef0List(D_main_8003AE10);
        loadSkyHorizonHob(walker);
        if (D_main_bss_80130B39 != 0 && D_main_bss_80130B38 != 0) {
            walker->horizonY = 7.0f;
            walker->pitchDivisor = 1.5f;
        } else {
            walker->horizonY = getLevelConfigFloatA() * 18.0f / 18.0f;
            walker->pitchDivisor = getLevelConfigFloatB() * 18.0f / 18.0f;
        }
        walker->unk000 = 0;
        walker->bodyCount = 0;
        walker->particles = NULL;
        switch (gCurrentLevel) {
        case 10:
            loadTopCloudsAsset(walker);
            break;
        case 5:
            if (D_main_bss_80130B63 != 0 || D_main_bss_80130B39 != 0) {
                name = "gnrc_stuff/1ade_moon";
            } else {
                name = "gnrc_stuff/jade_moon";
            }
            load_hmt_and_hob(name, 0, 0, 0);
            *(u8 **)((u8 *)walker + 0xED4) = walkMeshdef0List("jade_moon");
            orientSkyBody(v, &walker->bodyOffset[0].x, D_main_bss_80136E08, 2.0f, 0.0f, 13.0f, 0.0f);
            walker->bodyScale[0] = 2.0f;
            applyFlagsToMeshTreeOrList(walker->bodyMesh[0], 0, 0x470000, 0);
            walker->bodyCount = 1;
            break;
        case 0:
        case 0x10:
            load_hmt_and_hob("gnrc_stuff/tat_sun", 0, 0, 0);
            walker->bodyMesh[0] = walkMeshdef0List("tat_sun");
            orientSkyBody(v, &walker->bodyOffset[0].x, D_main_bss_80136DC0.light, 1.8f, 0.0f, 0.0f, 0.0f);
            walker->bodyScale[0] = 1.4f;
            applyFlagsToMeshTreeOrList(walker->bodyMesh[0], 0, 0x9070000, 0);
            walker->bodyMesh[1] = walkMeshdef0List("tat_sun2");
            orientSkyBody(v, &walker->bodyOffset[1].x, D_main_bss_80136DC0.light, 1.8f, -10.0f, 0.0f, 15.0f);
            walker->bodyScale[1] = 1.5f;
            applyFlagsToMeshTreeOrList(walker->bodyMesh[1], 0, 0x9070000, 0);
            walker->bodyCount = 2;
            break;
        case 1:
            load_hmt_and_hob("gnrc_stuff/bark_moon", 0, 0, 0);
            *(u8 **)((u8 *)walker + 0xED4) = walkMeshdef0List("moon");
            orientSkyBody(v, &walker->bodyOffset[0].x, D_main_bss_80136E08, 1.8f, 5.0f, 0.0f, 30.0f);
            walker->bodyScale[0] = 1.0f;
            applyFlagsToMeshTreeOrList(walker->bodyMesh[0], 0, 0x70000, 0);
            walker->bodyCount = 1;
            break;
        }
        walker->lightDir = D_main_bss_80136E08->dir;
        walker->unkF10 = 0;
        break;
    case 2:
        for (i = 0; i < walker->bodyCount; i++) {
            releaseMeshAsset(walker->bodyMesh[i]);
        }
        releaseMeshAsset(walker->mesh);
        if (walker->particles != NULL) {
            rs_free(*(void **)(walker->particles + 0x2B44));
            rs_free(walker->particles);
        }
        break;
    case 3:
        break;
    case 4: {
        f32 view[12];
        f32 frame[12];
        u8 **ctx = arg2;

        extractOrthonormalFrameFromStruct(view, D_main_bss_80138D1C + 0x28);
        if (walker->mesh != NULL) {
            walker->scale = 18.0f;
            for (i = 0; i < 16; i++) {
                walker->segments[i].unk1C = *(f32 *)(*ctx + 0x28) - 0.2f;
            }
            v[0] = view[0];
            v[1] = view[1] / walker->pitchDivisor + walker->horizonY;
            v[2] = view[2];
            for (i = 0; i < walker->bodyCount; i++) {
                node = (struct SkyListNode *)(walker->bodyMesh[i] + 0xC);
                frame[0] = v[0] + walker->bodyOffset[i].x;
                frame[1] = v[1] + walker->bodyOffset[i].y;
                frame[2] = v[2] + walker->bodyOffset[i].z;
                frame[3] = -(frame[0] - view[0]);
                frame[4] = -(frame[1] - view[1]);
                frame[5] = -(frame[2] - view[2]);
                if (gCurrentLevel == 0) {
                    frame[6] = view[6];
                    frame[7] = view[7];
                    frame[8] = view[8];
                } else {
                    frame[6] = 0.0f;
                    frame[8] = 0.0f;
                    frame[7] = 1.0f;
                }
                orthonormalizeFrame(frame);
                mat34CrossRowsAndCopyPos((u8 *)node + 0x1C, frame, walker->bodyScale[i]);
                head = ((struct SkyObjectList *)ctx[1])->head;
                node->next = head;
                if (head != NULL) {
                    head->prev = node;
                }
                ((struct SkyObjectList *)ctx[1])->head = node;
                node->prev = NULL;
            }
            if (walker->particles != NULL) {
                updateWalkerParticlePositions(ctx[1], ctx[0], walker, view, v);
            }
            mesh = walker->mesh;
            initVec4TripletFromArgs(mesh + 0x28, walker->scale, walker->scale, walker->scale);
            addVec3At0x24(mesh + 0x28, v[0], v[1], v[2]);
            linkDirectionalTrailSegments(view, (struct SkyTrailState *)walker);
            setupWalkerSpriteTileQuad(ctx, walker, view);
            node = (struct SkyListNode *)(mesh + 0xC);
            head = ((struct SkyObjectList *)ctx[1])->head;
            node->next = head;
            if (head != NULL) {
                head->prev = node;
            }
            ((struct SkyObjectList *)ctx[1])->head = node;
            node->prev = NULL;
        }
        break;
    }
    }
    return 1;
}

void allocAllInitialNpcSlots(void) {
    s32 var_s1;

    for (var_s1 = 0; var_s1 < 0x20; var_s1++) {
        D_main_bss_80139560[var_s1] = allocateNpcSlot(NULL);
    }
}

INCLUDE_ASM("asm/nonmatchings/main/5AD20", fake_func_8005C61C);
