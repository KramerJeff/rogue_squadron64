# Section 5 investigation: P10 (stale NPC slot ids), with P8-D2-3 and P8-D2-5

Investigator: s5slots, 2026-12-06. Read-only; evidence is the matching C, `build/tyler.elf` disassembly, and the
level DAT files from the ROM (parsed with the s5data investigator's `~/rs64_work/s5data/dat.py`).

## How slot ids are allocated and freed (`src/main/npc_slots.c`)

- **No generation counter.** A slot id is an index into the 0x800-entry `gNpcSlotList` (8 bytes per entry: `unk00`
  context pointer, `prev_idx`, `next_idx`). The free nodes form a LIFO stack threaded through `next_idx`, with
  `gNpcSlotListTail` as its top. `allocateNpcSlot` pops the top (sets `unk00 = NULL`, 0x8003E65C); every free
  (`destroyNpcSlotByIndex`, `unregisterAndFreeNpcSlot`, `destroyNpcSlotChain`) pushes the node back. **A freed id is
  handed out again by the very next allocation.**
- The context pool (`gNpcContextArrayPtrs`, 192 entries) is LIFO too. `destroyNpcSlotByIndex` frees a context's slot
  ids from `unk1C[unk1B-1]` down to `unk1C[0]`, so the primary id (`unk1C[0]`, from `allocateNpcSlot` at spawn) ends
  on top of the free stack. **The next `spawnNpcOfType` therefore gets both the same context and the same primary
  id.** A stale primary id held across a destroy and a spawn usually names the next NPC spawned, not an idle context.
- What a freed slot keeps: `unk00` (the old context pointer), and the context keeps `update_func`.
  `reinsertNpcIntoSortedFreeList` sets `unk04 = NULL` (except for `unk14 & 4` contexts, whose `unk04` is `rs_free`d but
  not cleared) and `destroyNpcSlotByIndex` sets `unk08 = NULL`.
- What a stale send does: `slotDispatcherIter` checks only `unk00 != NULL`, then walks `next_idx`. If the stale id
  is now a free node, the walk continues down the free stack and delivers the message to every old context below it
  (most of them reused by live NPCs of any type, some idle with `unk04 = NULL`), until a handler returns 0. If it is now
  a list-membership node of another NPC, the rest of that list gets the message too.
- **The game's death-safe handle.** `findFreeNpcSlotByKey(owner, target)` allocates an anchor node (`unk00 = NULL`)
  and links a membership node of the target after it. The target's death frees that membership node, which unlinks it
  from the anchor, so `getNextSlotNpcTypeId(anchor)` / `findActiveNpcInSlotChain(anchor)` return 0xFFFF afterwards.
  Users: heavy-mech sub-effects (their parent), the burst NPC's `h140`, the cutscene `unk0B8`, the guided missile's
  `targetChain`, the cue tracker's `slot`. These are safe by construction.
- **The one way a target dies without its holder's knowledge: eviction.** When the pool is empty, `spawnNpcOfType`
  (and its copies `spawnNpcWithSubtype`, `spawnNpcOfTypeInline`) walks list 0 from the low-priority end
  (`gNpcSlotList[1].prev_idx`) and destroys the first context with `unk1A == 0` (0x80040024-0x80040068). The victim
  gets message 2, but nothing tells the holders of its id. List 0 is sorted by `unk19` (priority) descending, so the
  lowest-priority context not currently in dispatch is the victim.

## P10: the holders

| Holder | Where stored | Target dies how | Holder told / guarded? | Verdict |
|---|---|---|---|---|
| `s->trail` (guided missile) | `guided_effect_npcs.c:513`, spawned in case 1 | Only by the holder (case 2 destroys it), teardown, or eviction. The trail has no lifetime: its spawn flags are 0x100, case 1 adds 3, and only flag 0x200 makes `byteAnimatedDebrisNpcHandler` destroy itself (0x8004CA2C `andi 0x200`, 0x8004CA3C) | The holder owns it; priority is holder + 10 (22 or 45) | Not a problem, except by eviction |
| `s->trail` (cue tracker) | `npc_cues_emitters.c:395` | Same; the lifetime path destroys it and sets 0xFFFF (:437-439) | Same | Not a problem, except by eviction |
| `s->owner` (cue tracker, guided missile) | `t->owner` at spawn | Its shooter can die while the bolt flies (common) | Never sent to after spawn. Later uses are comparisons only (`excl`, `== getPlayerField2(0)`, the `owner` field of a kind-5 message, `triggerObjectDestructionEffects` arg2), and no kind-5 receiver sends to the owner field (p8_dispatch_a kind 5 table). The one send, `slotDispatcherIter(s->owner, 0xB, &q)` (:380), is in case 1, synchronous with the shooter's own call | Not a problem |
| `ctx->unkE8` (AT-AT) | `npc_at_at.c:1408`, from the speeder's sub-14 message = speeder's `p->unk0B6 = self->unk16` | The player speeder | Sent once (:1105), on the AT-AT's next tick (`unk6C = 1` forces `unk80 = 1.0`), then `unkE6 = 2`; the player cannot be destroyed in between | Not a problem |
| `st->unkF0` (speeder, the reverse direction) | `player_snow_speeder.c:458/475` | AT-AT | Used only while `unk2C && unk2D` (the wrap); re-acquired by `findNearestNpcWithinRange` every frame otherwise; the AT-AT cannot die mid-wrap | Not a problem |
| `obj->link` (WD attached emitter) | `textured_effect_npcs.c:2156` = WD's id | WD | WD case 2 destroys every tracked emitter (:1752). A killed emitter is untracked (:1975) and destroys itself within about 4 frames (count 3, timer ≤ 2/30 s) | Not a problem for tracked emitters; see Also found A4 |
| `ctx->vortex[]` (WD) | `:702` | Vortex | The vortex dies only after the WD sends it 0x10, and the WD clears `vortex[i]` at that send (:1655, :1881); WD case 2 destroys the rest (:1762). `deadVortex[]` is cleared by the vortex's 0xF/kind-2 report (:1999) or destroyed by the WD (:1933) | Not a problem, except by eviction (priority WD + 1) |
| `ctx->fx[]` (power generator, `explosion_effects.c`) | `:2616, :2623` | Heavy-mech sub-effect | The sub-effect's timer expiry sends 0xF to the parent (0x800795A8); the parent matches `fx[i]`, sets `done->slot = 0xFFFF`, so the sub-effect stays alive and inert (`unk08 = NULL`); it dies only when the parent is gone (anchor check, 0x80079548) | Not a problem, except by eviction |
| `pl->unkAC` (player AT-ST head) | `npc_at_st.c:1623` | Heavy-mech sub-effect | Spawned with `unk18 = -3.0f`, so the timer never expires (`HF(0x40) >= 0` fails); it dies only after the AT-ST does | Not a problem, except by eviction |

**Verdict for P10: Not a problem on every non-eviction path.** Each holder either owns the target (destroys it in
its own message 2 and clears the id where it can live on), clears the id at the send that makes the target die, or
uses the target only synchronously. **The eviction route is Still open:** every child above has priority parent + 1
or + 10, so it is evicted only when the 192-context pool is full *and* no lower-priority context outside dispatch
exists (bolts 12, effects and debris 15, priority-10 NPCs all go first, and the parent is evicted before its child
unless the parent is mid-dispatch). Whether the shipped game ever fills the pool was not measured. Missing: a runtime
low-water mark of `gNpcNextOpenSlot` (0x80130BC8) per level, e.g. an emulator breakpoint on the eviction call at
0x80040068 in `spawnNpcOfType` and the two inlined copies. If it never fires, P10 is closed as Not a problem.

What a stale id would do if eviction did happen: the evicting spawn takes the freed context and primary id at once,
so the stale id names that new NPC. For the guided missile the evicting spawns are its own case 1 to 3 spawns
(multi-event, cue, debris, random-scale effect) or the hit target's explosion bursts; its case 2 would then destroy
that new NPC, and its 0x1000 sends would go to it (only `byteAnimatedDebrisNpcHandler` and
`randomBurstNpcHandlerVariant` handle 0x1000; no asm-only function has the constant).

## P8-D2-3: 4-byte type query answered with 8 bytes

**Question.** Do the two 4-byte message-11 senders reach `updateDestructionDebrisNpc` (dat type 20), whose case 11
writes `type` at +2 and an s32 health at +4 (0x8006D890 `li v0,20`, 0x8006D8B8 `sw v1,4(s0)`)?

**Sender 1, `audioCueDispatcherNpcHandler` (`npc_cues_emitters.c:380`): Not a problem.** The query goes to
`s->owner` in case 1 only, when `t->unk1A != 0` and the owner is not the player. Every `dispatchCueByCategory` caller
passes the firing NPC's own live id: player crafts `p->unk0B6 = self->unk16`; actors via `triggerCueWithSlotEffect`,
`arg0->unk198 = npc->unk16` (`object_context_pool.c:247`); the player AT-ST `pl->unk72 = self->unk16`. The cutscene
passes 0xFFFF (no send), and `guided_effect_npcs.c:346` (the only caller with a held owner) passes `arg4 = 0`, which
skips the query. A type-20 building never fires a cue, so it is never the owner.

**Sender 2, `findProbeNpcHit` in `stepObjectOrientationTowardTarget` (`object_orientation_steering.c:89`):
Original game bug, reached, harmless.** P8's premise that debris never joins list 14 is wrong:
`updateDestructionDebrisNpc` case 1 joins list 14 whenever the object is not already destroyed
(`craft_npc_spawning.c:778`; 0x8006CE3C `lhu a0,-27268(v0)` = `D_main_bss_8013957C`, 0x8006CE40 `jal
popNpcSlotFromTail`) and sets `unk0C` to its mesh. The probe list is `D_mission_overlay_8010B4EC = {0x000E, 0xFFFF}`,
i.e. list 14, and the player craft runs this every frame it moves, for 6 probe points, against every list-14 member
with `unk0C != 0`. The shipped level DATs have 955 type-20 records in 18 of the 21 levels. So the 8-byte reply happens
in normal play. Where it lands: `q` is at sp+0x470 (0x800FF254 `addiu a2,sp,1136`; `q.type` read at 0x800FF268
`lh v0,1138(sp)`); the s32 goes to sp+0x474. No instruction in the function touches sp+0x474..0x477 (`hitTmp` is
sp+0x440..0x467, `iter` sp+0x468, the next object sp+0x478, written fresh at 0x800FFCF0 before use). The write is
dead. Suggested comment at the `struct ProbeQueryMsg q;` in `findProbeNpcHit`:

`// original game bug, kept to match: a type-20 building replies with an s32 health at +4, past this 4-byte query, into an unused stack word`

## P8-D2-5: the two message-0x1000 payloads

**Question.** Can a `void **` (4-byte) 0x1000 send reach `byteAnimatedDebrisNpcHandler` (which would read flags at
+0x10 and pos/frames beyond the object), or a `DebrisMsg` reach `randomBurstNpcHandlerVariant`?

**Verdict: Not a problem.** The harmful direction cannot happen. All five `void **` senders
(`assignNpcTargetAndPosition`, its inline copy in `spawnRandomBurstNpc`, `attachChildNpcByIndex`,
`setNpcForwardVectorByIndex`, `resolveNpcContextByIndex`) get their id either straight from
`spawnRandomBurstNpcVariantWrapper` / `spawnNpcOfType(randomBurstNpcHandlerVariant, ...)` in the same call
(`debris_npcs.c:107`, `explosion_effects.c:496/550/604/681/1785`, `textured_effect_npcs.c:1452/1493`,
`npc_train_car.c:1171-1185`, `npc_wingman.c:506/532/557`, `cutscene_player.c:2882`), or through an anchor that is
re-checked every frame (`tickCutsceneNpcSlots`: `getNextSlotNpcTypeId(unk0B8)` then `setNpcForwardVectorByIndex`;
the anchor holds only the burst). `resolveNpcContextByIndex` has no callers. The other direction (a stale trail id
naming a burst) needs the trail to be evicted (see P10); the burst would only store its state pointer into
`tmpl.unk00`, a per-frame stack template (0x8004045C), which is harmless.

P8-D2-1 (message 9 into a turret through a stale id) depends on the same eviction route: the held ids that receive
kind 9 (`unkE8`, `unkF0`, `vortex[]`, `link`) are otherwise always live.

## Also found

**A1. The deferred-destroy flag survives the free. Original game bug, not reached (only after a stale send, the P10
route).** When an NPC is destroyed during its own dispatch (the usual `destroyNpcSlotByIndex(self->unk16)` in
message 3), `destroyNpcSlotByIndex` sets `unk14 |= 8` (0x8003EDB4) and `slotDispatcherIter` finishes the destroy.
`reinsertNpcIntoSortedFreeList` then clears only bits 0-1 (0x8003ED60 `andi 0xfffc`). A later stale send to that
context takes the flag-8 branch and calls `destroyNpcSlotByIndex` again: message 2 runs with `unk04 = NULL` and the
context is pushed onto the pool a second time, so two later spawns would share it. Only a spawn clears the flag.
Suggested comment in `reinsertNpcIntoSortedFreeList`:
`// original game bug, kept to match: bit 8 (deferred destroy) is not cleared, so a stale send re-destroys the freed context`

**A2. Spawning with no evictable context reads `gNpcContextArrayPtrs[-1]`. Original game bug, not reached.** If the
eviction walk finds no context with `unk1A == 0`, `spawnNpcOfType` falls through (0x80040034/0x80040080 to
0x80040088) with `gNpcNextOpenSlot = -1`. That needs all 192 contexts to be in dispatch at once; dispatch nesting
is a few calls deep.

**A3. Slot-node exhaustion. Still open.** If all 2048 nodes are in use, `allocateNpcSlot` returns 0xFFFF and
`spawnNpcOfType` writes `gNpcSlotList[0xFFFF].unk00`, 0x7FFF8 bytes past the 16 KiB array. The bound is 192
contexts x 16 nodes (3072) plus anchors, so the code does not rule it out; a runtime high-water mark of the free stack
is needed (same instrumentation as P10).

**A4. World Devastator children outliving the WD. Still open.** WD case 2 destroys only the emitters and vortices
it still tracks. A killed emitter (untracked at :1975, dies within about 4 frames) and a shrinking vortex in
`deadVortex[]` (dies when `unk38[1]` reaches 0 at 3/s) read their parent every frame through
`getNpcContextField8(obj->link)` (:2180) and `getNpcContextByIndex(s->unk4C)->unk0C` / `getNpcContextField8(s->unk4C)`
(:2625, :2632). If the WD is destroyed in that window, the read goes through a freed context (`unk08 = NULL`, a
NULL dereference, unless the context was already reused). The WD destroys itself only in state 4 or after 21
frames out of range (:1812, :1818); state 3 is set in `npcWalkerUpdate` (0x8007E228). Whether state 4 can follow a
part kill within that window was not traced.
