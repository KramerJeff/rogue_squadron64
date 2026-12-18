#include "mission_overlay/scripted_actor_effects.c"

#include <stddef.h>
#include <stdio.h>

#include "mission_overlay/object_context_pool.h"
#include "main/object_collision.h"
#include "factor5_list.h"

static int failures;

static void check(int ok, const char *what) {
    if (!ok) {
        fprintf(stderr, "FAIL %s\n", what);
        failures++;
    }
}

unsigned long rs64t_actor_at_at_slot(void);
unsigned long rs64t_actor_at_st_slot(void);
unsigned long rs64t_actor_shuttle_slot(void);
unsigned long rs64t_actor_wd_slot(void);
unsigned long rs64t_actor_wd_move(void);

#define SUB offsetof(struct UnkType1Actor, sub)

static void actor_views_line_up_with_the_actor_object(void) {
    check(SUB >= offsetof(struct ActorObject, unk006) && SUB % 8 == 0, "actor sub views start past the pool header");
    check(offsetof(struct UnkEffectActor, ramp) == SUB && offsetof(struct UnkProcEffectActor, sub) == SUB, "every actor view starts its sub at one place");
    check(offsetof(struct UnkType1Actor, flags) == offsetof(struct ActorObject, actorFlags), "type-1 view flags are the actor flags");
    check(offsetof(struct UnkType1Actor, moveType) == offsetof(struct ActorObject, moveType), "type-1 view move type is the actor move type");
    check(offsetof(struct UnkType1Actor, npcSlot) == offsetof(struct ActorObject, npcSlot), "type-1 view npc slot is the actor npc slot");
    check(offsetof(struct UnkType1Actor, finished) == offsetof(struct ActorObject, status.b.finished), "type-1 view finished is the actor status");
    check(offsetof(struct UnkEffectActor, flags) == offsetof(struct ActorObject, actorFlags), "effect view flags are the actor flags");
    check(offsetof(struct UnkEffectActor, tiltRate) == offsetof(struct UnkType1Actor, tiltRate), "effect view tilt is the type-1 tilt");
    check(offsetof(struct UnkEffectActor, unk124) == offsetof(struct ActorObject, targeting.retargetTimer), "effect view retarget timer");
    check(offsetof(struct UnkEffectActor, unk128) == offsetof(struct ActorObject, targeting.forcedTargetName), "effect view forced target name");
    check(offsetof(struct UnkEffectActor, unk12C) == offsetof(struct ActorObject, targeting.modeOverride), "effect view mode override");
    check(offsetof(struct UnkEffectActor, npcSlot) == offsetof(struct ActorObject, npcSlot), "effect view npc slot");
    check(offsetof(struct UnkEffectActor, unk1A5) == offsetof(struct ActorObject, status.b.unk1), "effect view status byte");
    check(offsetof(struct UnkScriptOwner, unk1A5) == offsetof(struct ActorObject, status.b.unk1), "script owner status byte");
    check(offsetof(struct UnkProcEffectActor, flags) == offsetof(struct ActorObject, actorFlags), "probe view flags");
    check(offsetof(struct UnkProcEffectActor, npcSlot) == offsetof(struct ActorObject, npcSlot), "probe view npc slot");
    check(SUB + offsetof(struct UnkType1Anim, tiltRate) == offsetof(struct UnkType1Actor, tiltRate), "path view tilt is the actor tilt");
    check(SUB + offsetof(struct UnkType1Anim, waitTime) == offsetof(struct UnkType1Actor, waitTime), "path view wait time is the actor wait time");
    check(SUB + offsetof(struct UnkScriptActor, waitTime) == offsetof(struct UnkType1Actor, waitTime), "script view wait time is the actor wait time");
    check(SUB + offsetof(struct UnkScriptActor, node) == SUB + offsetof(struct UnkType1Anim, node), "script view node is the path node");
    check(SUB + sizeof(struct UnkType1Anim) <= offsetof(struct ActorObject, actorFlags), "path view stays below the actor flags");
    check(SUB + sizeof(struct UnkType2Sub) <= offsetof(struct UnkType1Actor, tiltRate), "wander view stays below the tilt");
    check(offsetof(struct UnkType1Anim, unk04) == 4 && offsetof(struct UnkType1Anim, unk08) == 8, "path view is a spline header");
    check(rs64t_actor_at_at_slot() == offsetof(struct ActorObject, npcSlot), "AT-AT view npc slot");
    check(rs64t_actor_at_st_slot() == offsetof(struct ActorObject, npcSlot), "AT-ST view npc slot");
    check(rs64t_actor_shuttle_slot() == offsetof(struct ActorObject, npcSlot), "shuttle view npc slot");
    check(rs64t_actor_wd_slot() == offsetof(struct ActorObject, npcSlot), "devastator view npc slot");
    check(rs64t_actor_wd_move() == offsetof(struct ActorObject, moveType), "devastator view move type");
}

unsigned long rs64t_actor_wd_hit_part(void);
unsigned long rs64t_actor_pg_hit_part(void);
unsigned long rs64t_actor_at_at_hit_part(void);

static void segment_hits_keep_their_n64_size(void) {
    check(sizeof(struct SegmentSphereHit) == 0x28, "segment hit keeps its N64 size, the size of every caller's buffer");
    check(rs64t_actor_wd_hit_part() == offsetof(struct SegmentSphereHit, part), "devastator hit view part");
    check(rs64t_actor_pg_hit_part() == offsetof(struct SegmentSphereHit, part), "explosion hit view part");
    check(rs64t_actor_at_at_hit_part() == 0x424, "AT-AT hit view part is a word at the segment hit part");
}

unsigned long rs64t_actor_debris_audio(void);
int rs64t_actor_at_at_model(void);
int rs64t_actor_at_st_model(void);
int rs64t_actor_at_at_node(void);
int rs64t_actor_wd_vortex_mesh(void);
int rs64t_actor_radar_dish_init_view(void);
int rs64t_actor_wd_turret_init_view(void);
int rs64t_actor_debris_template(void);
int rs64t_actor_debris_slot(void);
unsigned long rs64t_actor_radar_dish_audio(void);
unsigned long rs64t_actor_shuttle_audio(void);
unsigned long rs64t_actor_wd_audio(void);
int rs64t_actor_wd_turret_draw(void);
int rs64t_actor_radar_dish_pose(void);

static void audio_nodes_hold_an_emitter(void) {
    check(rs64t_actor_debris_audio() >= sizeof(struct SndEmitter), "debris field audio node holds an emitter");
    check(rs64t_actor_debris_template(), "debris field template keeps the DAT item layout");
    check(rs64t_actor_debris_slot(), "debris field slot view reads the npc context flags");
    check(rs64t_actor_at_at_model(), "at-at model view lines up with the mesh instance and its object entry");
    check(rs64t_actor_at_st_model(), "at-st model and node views line up with the mesh instance, object entry and node");
    check(rs64t_actor_at_at_node(), "at-at joint view puts the matrix where the node has it");
    check(rs64t_actor_wd_vortex_mesh(), "devastator vortex mesh view lines up with the mesh instance and its object entry");
    check(rs64t_actor_radar_dish_init_view(), "radar dish init view lines up with the dish context");
    check(rs64t_actor_wd_turret_init_view(), "devastator turret init view lines up with the turret context");
    check(rs64t_actor_radar_dish_audio() >= sizeof(struct SndEmitter), "radar dish audio node holds an emitter");
    check(rs64t_actor_shuttle_audio() >= sizeof(struct SndEmitter), "shuttle audio node holds an emitter");
    check(rs64t_actor_wd_audio() >= sizeof(struct SndEmitter), "devastator audio nodes hold an emitter");
}

static void devastator_turret_draws_through_its_context(void) {
    check(rs64t_actor_wd_turret_draw(), "devastator turret poses its root and joint matrices by name");
}

int main(void) {
    actor_views_line_up_with_the_actor_object();
    segment_hits_keep_their_n64_size();
    audio_nodes_hold_an_emitter();
    devastator_turret_draws_through_its_context();
    check(rs64t_actor_radar_dish_pose(), "radar dish poses its node matrices by name");
    if (failures != 0) {
        return 1;
    }
    printf("test_game_actor: ok\n");
    return 0;
}
