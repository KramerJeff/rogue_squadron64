#include "main/explosion_effects.c"

#include <stddef.h>

unsigned long rs64t_actor_pg_hit_part(void) {
    return offsetof(struct PgHitSrc, part);
}

void rs64t_heavy_tmpl_pg(unsigned long *o) {
    o[0] = offsetof(struct PgHeavyTmpl, velocity);
    o[1] = offsetof(struct PgHeavyTmpl, gravity);
    o[2] = offsetof(struct PgHeavyTmpl, lifetime);
    o[3] = offsetof(struct PgHeavyTmpl, bounce);
    o[4] = offsetof(struct PgHeavyTmpl, pivotX);
    o[5] = offsetof(struct PgHeavyTmpl, spinRate);
}

static struct ActorObject *pgHealthObj;
static s32 *pgHealthTable;
static struct ActorObject *pgDetailObj;
static s32 pgDetail;

s32 setNpcHealth(struct ActorObject *obj, s32 *health, void *tmpl) {
    pgHealthObj = obj;
    pgHealthTable = health;
    return 100;
}

void setObjectDetailLevel(struct ActorObject *obj, s32 level) {
    pgDetailObj = obj;
    pgDetail = level;
}

int rs64t_actor_pg_health_init(void) {
    static struct PgCtx ctx;
    static s32 tmpl[0x98 / 4];
    static struct NpcContext npc;
    static u8 obj[0x200];
    int i;
    int ok;

    tmpl[0x6C / 4] = 4;
    tmpl[0x70 / 4] = 5;
    tmpl[0x8C / 4] = 2;
    gMissionDifficulty = 1;
    ctx.tmpl = (struct PgTemplate *)tmpl;
    ctx.obj = obj;
    ctx.state = 7;
    npc.ctx = (void *)&ctx;
    initSpawnedNpcHealthAndDetail((void *)&npc);
    gMissionDifficulty = 0;
    ok = ctx.state == 0 && pgHealthObj == (void *)obj && pgHealthTable == &tmpl[0x6C / 4] && pgDetailObj == (void *)obj &&
         pgDetail == 2;
    for (i = 0; i < 8; i++) {
        ok = ok && ctx.coilHealth[i] == 5;
    }
    return ok;
}
