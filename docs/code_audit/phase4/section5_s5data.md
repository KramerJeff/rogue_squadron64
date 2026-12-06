# Section 5 investigation: P9, P12, P13, P15 (s5data, 2026-12-06)

Data source for every check below: the ROM's level files, decompressed by
`~/rs64_work/s5assets/dump_all.py` (it reuses `tools/audit/host/extract_rom_inputs.py`'s manifest walk) into
`~/rs64_work/s5assets/files/data/`. Parsers are in `~/rs64_work/s5data/` (`dat.py` walks a DAT file's type-0 and
type-7 offset lists, `wing.py` and `modes.py` do the checks). Levels are `level/lv_0` .. `level/lv_k`, 21 files,
index = `enum Level`.

## P9: `initOrUpdatePauseScreenDim`, `src/mission_overlay/hud_and_pause_menu.c`

### Question

The objective-speech step reads `D_mission_overlay_80109D80[idx + gCurrentLevel * 4]` (84 bytes, 21 rows of 4) with
no bound. `idx` is `objectiveSpeechIdx`, always 0-3 (set to 0, then `(idx + 1) % 4`). What values can
`gCurrentLevel` hold while this runs?

### Writers of `gCurrentLevel`

Every reference is in C (no function in `asm/nonmatchings` names it). Two writers:

- `func_mission_overlay_800FA250` (`mission_flow.c:164`), the mission init: `gCurrentLevel = gGameSettings.currentLevel`.
  `main_game_loop.c` calls it on both paths that start a mission (the normal path and the AT-ST cheat path).
- `cinematicLoopBody` (`cutscene_player.c:191`). The cinematic overlay shares vram with the mission overlay, so this
  cannot run while the pause HUD runs, and the mission init overwrites it anyway.

So the question is the value of `gGameSettings.currentLevel` when a mission starts.

### Writers of `gGameSettings.currentLevel` and the paths into a mission

Writers: `cinematicLoopBody` (the cutscene level: 0x13 for the logo, 3 for the ending, 0..15 in the showcase loop,
otherwise the current level), `applySaveSlotToMissionState` (`acct->unk05` from EEPROM), `resetGameSettingsAndMissionStats`
(0, also the `rs_memset`), `main_game_loop.c` (0 twice, 0x14 for the AT-ST cheat, `+1` only while `< 0x10`, so at
most 0x10), `menuOverlayInit` demo branch (`dLevelByDemoId[demoId]`) and `drawRadarIcon` (`arg0->currentLevel =`
the level-select result). Nothing copies a block over `gGameSettings` (only `rs_strcpy` of the name at +7).

A mission starts only after `menuOverlayInit(gs, 1 or 2, lvl)` at `menuLoop` returns, or on a retry (`case 2`,
`continue` of the inner loop) with the level just played. Following the menu state machine
(`D_menu_overlay_800CFF50`), the exits that lead to a mission are:

- state 1 (`drawRadarIcon`) accepted, then state 0 (hangar) / 6 (crawl) / 11. `drawRadarIcon` stores
  `tickCraftSelectScreen()`, which returns `bridgeMenuDesiredLevel` (`craft_select_menus.c:479`). That starts at a
  set bit below 19 of `1 << min(var_a2, currentLevel)` (`initCraftSelectScreen` loop `i < 19`, falling back to bit 0),
  goes down to 0 at least, and goes up only onto a bit of the mask `(1 << (var_a2 + 1)) - 1` with `var_a2 <= 0x12`.
  So 0..18.
- state 2 demo branch: `dLevelByDemoId[demoId]`, `demoId` only ever 0..5 (`cycleIdleDemoId`, `% 6`). The table at
  0x800CD404 is `00 05 07 0A 0B 11` (+ two zero pad bytes): levels 0, 5, 7, 10, 11, 17.
- state 2 AT-ST cheat (`cheatCodeFlags & 0x2000000`): the main loop sets 0x14 (20) before the mission.
- Other exits do not start a mission: state 10 with 0x400 goes to the cutscene showcase (which ends with level 0),
  state 8 (credits) goes back to state 2 when reached from the menu, and mode 3 / 8 / 9 calls are followed by a
  return to `menuLoop`.

The saved `acct->unk05` (up to 19 after Hoth) and the logo's 0x13 are therefore always replaced by one of the values
above before a mission starts.

### Verdict

**Not a problem.** In a mission `gCurrentLevel` is 0..18 or 20, so the largest index is `20 * 4 + 3 = 83`, the last
byte of the 84-byte table (row 20 is `FF FF FF FF`, "no line").

## P12: `attached3DSoundEmitterNpcHandler` index, `src/mission_overlay/attached_sound_emitter.c`

### Question

`npcWingmanUpdate` spawns the emitter with `kind = s0->type + 9`, which indexes the 18-entry
`D_mission_overlay_80109B00` without a bound (`0x800BF510`). Types 0..8 are in range. Which types do the levels use?

### What was checked

`s0->type = arg2[0x8F]`, the low byte of the big-endian word at +0x8C of the DAT record. Wingmen are spawned only by
`setupNpcUpdateFunctions` `case 39` (`dat_npc_setup.c:489`), so the records are DAT type-0 items with subtype 39 (0x27,
`DAT_TYPE_0_WINGMAN_POSITION`). `wing.py` walked every type-0 item of all 21 level DATs and the three frontend DATs.

- 139 wingman records, in levels 0..18 (none in `lv_j`, `lv_k` or the frontend DATs).
- Word +0x8C: 0 (49 records), 1 (31), 2 (20), 3 (11), 4 (14), 5 (5), 7 (9). The high three bytes are always 0.
- The other spawners (`player_*.c`, `buf.args[1] = p->unk0B4`) are player craft, not this item.

### Verdict

**Not a problem.** Type is at most 7, so `kind` is at most 16 < 18.

## P13: `func_mission_overlay_800EFDE0`, `src/mission_overlay/npc_actor_helpers.c`

### Question

A `mode` outside 0..10 matches no `case`, leaves `ids[0]` unset and uses it as a table index (`lhu v0,24(v0)` at
0x800F0144). Where do `mode` and `alt` come from, and do the shipped values stay in 0..10?

### Sources

`mode` and `alt` are the two arguments, or the overrides `pending.unk18` / `unk19` (object +0x12C / +0x12D) when they
are not 6. All stores to +0x12C / +0x12D in the ROM (`objdump` of `build/tyler.elf`, `sb` to offsets 300 / 301):
`createAndInitObject` (6 and 6) and `updateNpcEffectIntensity` `case 0x20` (`scripted_actor_effects.c`), which takes
them from a level DAT type-7 command (`D_main_bss_801375D8->cmds`, DAT header +0x3C) of subtype 0x20, words at +0x44
and +0x48, stored as `s8`. The two hits in `initVoiceModulatorRecords` / `tickAudioChannel` are other structs.

The arguments, per caller, are words of the NPC's own DAT record (the same record via `setupNpcUpdateFunctions` or
`spawnDatStructureNpcByType`), checked in every level DAT for the subtypes that reach that call:

| Caller | Subtypes | Record words | Values found |
|---|---|---|---|
| `npcAtAtUpdate` | 15 | +0xA8, +0xAC (the other call passes 6, 6) | 0, 2, 3, 4, 5, 8 |
| `npcAtPtUpdate` | 71 | +0xAC, +0xB0 | 0, 1, 2, 4, 6, 8 |
| `npcAtStUpdate` | 31 | +0xAC, +0xB0 | 0..6 |
| `npcGroundTransportUpdate` | 43, 45, 46 | +0xB0, +0xB4 | 1, 2, 4, 6 |
| `npcGroundTroopUpdate` | 59 only (`ctx->anim == 0`) | +0xA8, alt 6 | 0, 4, 5, 6, 7 |
| `npcProbeDriod` | 14 | +0x98, +0x9C | 0..6 |
| `npcRadarDishUpdate` | 42 | +0x9C, alt 6 | 2, 6 |
| `npcShuttleUpdate` | 36, 44, 72 (`type` 0..2) | +0xC4; +0xC8 only for 72 | 0, 1, 2, 4, 6; 0 |
| `npcTankDroidUpdate` | 37 | +0xA8, +0xAC | 0, 1, 3, 7 |
| `npcTrainCarUpdate` | 47, 48, 49, 52, 53 | +0xC8, +0xCC | 0, 1, 2, 8, 10 |
| `npcTurretUpdate` | 13, 30, 40, 65, 66 | +0x94, alt 6 | 0, 1, 2, 4, 5, 7, 9 |
| `npcWaterCraftUpdate` | 62, 64 | +0xB0, +0xB4 | 3, 4, 5 |
| `npcWingmanUpdate` | 39 | +0xB8, +0xBC | 1..6, 8, 9 |
| `npcTieVariantUpdate` | 12, 18, 19, 41, 67 | +0xBC, alt 6 | 0..7, 9 |
| `attachedAudioVisualEmitterNpcHandler` | the 5 items named at +0xE4..+0xF4 of each World Devastator (55) record (all subtype 73) | +0x7C, +0x80 | 2, 3, 10 |
| type-7 command 0x20 (43 commands) | | +0x44, +0x48 (as `s8`) | 1, 2, 3, 4, 6, 10 |

Words outside 0..10 exist only where the call is not reached: civilians and rebel pilots (subtypes 60, 61) hold name
text at +0xA8 but take `anim` 1/2, not the `anim == 0` branch; shuttles 36/44/77 hold 60.0f at +0xC8, read only by
`type == 2` (subtype 72).

### Verdict

**Not a problem.** Every mode and alt the shipped levels pass is in 0..10 (6 being "none"), so `ids[0]` is always
set.

## P15: message-11 health reads, `getDatItemHealth` (`dat_item_helpers.c`) and `objective_tracking.c`

### Question

Both senders query (message 11) only an NPC whose `unk10` (pooled object) is NULL, then return `query.unk4`. A turret
or wingman reply sets the type but not +4. For a turret or wingman `unk10` is NULL only if `createAndInitObject`
failed. Can that happen in the shipped game?

### The allocator

`createAndInitObject` fails only when `allocObjectPoolNode(extra + 0x1AC)` returns NULL. The pool is not fixed: it
grows in 0x6C0-byte blocks of 4 slots from the main heap (`rs_malloc(0x6C0, 1)`) and frees a block when it empties.
Callers use `extra` 0, 0x80 or 0xE0, so an object takes `n` = 1 or 2 slots.

- The only `return NULL` is at the top (0x800EC144): the free-block list head is NULL and `rs_malloc` failed.
- The block search tries start slots `i < 4 - n` (`slt v0,t0,t1` with `t1 = 4 - n`, 0x800EC238), so slot 3 is never
  handed out by the search, and a new block's object goes in slot 0. With `n <= 2` a block never fills, so it never
  leaves the free list. Once any pooled object is alive the head is non-NULL.
- When the head is non-NULL and no block fits, the second `rs_malloc(0x6C0, 1)` (0x800EC258) is not checked:
  `sb v0,0(a1)` at 0x800EC268 writes through NULL. That is a fault, not a NULL return.

So `createAndInitObject` returns 0 only when no pooled object exists at all and the heap has no free 0x6C0-byte chunk.

### What happens to a turret or wingman after a failure

- Turret: `setupNpcUpdateFunctions` sends message 3 right after the spawn. State 0 calls
  `func_mission_overlay_800EFDE0(ctx->obj = NULL, ...)`, whose first load is `lbu v0,33(s2)` with `s2 = obj + 0x114`
  (0x800EFE2C): a read of address 0x135. The game sets up no TLB mapping for page 0 (`osMapTLBRdb` only), so this is
  a TLB-miss exception.
- Wingman: still inside the spawn, `func_mission_overlay_800D7974` switches on the type (0..7 in every record, see
  P12) and calls `initObjectAnimSubstruct(obj = NULL, ...)`, which writes at +0x138.

Either way the NPC faults before any objective check can query it.

### Verdict

**Not a problem.** The unset +4 cannot be read: a turret or wingman with a NULL `unk10` needs a failed pool
allocation, and that failure faults in the NPC's own spawn or first update before any health query. Whether the main
heap can run out during a level was not measured (it needs an emulator run); the analysis above does not depend on it.

## Also found

### A1: `allocObjectPoolNode` does not check its second `rs_malloc` (`src/mission_overlay/object_context_pool.c`)

The block-growth path writes `blk->free = 4` through the result of `rs_malloc(0x6C0, 1)` with no NULL check
(`sb v0,0(a1)` at 0x800EC268, after the call at 0x800EC258). Because blocks never fill (A2), the free list is
never empty while a pool object is alive, so every new block after the first comes from this path, and a heap that
runs out during a level faults here rather than returning NULL.

**Original game bug; reach not settled.** It is reached only if the main heap has no free 0x6C0-byte chunk during a
level. Heap use per level was not measured. Suggested comment:
`// original game bug, kept to match: the result of this rs_malloc is not checked, so a full heap writes through NULL`

### A2: `allocObjectPoolNode` never uses the last slot of a block

The search loop is `for (i = 0; i < 4 - n; i++)` (0x800EC238 `slt v0,t0,t1`, `t1 = 4 - n`), so it never tries the last
start position. With the sizes used (`n` 1 or 2) slot 3 of every block stays free for ever: each 0x6C0-byte block
holds at most 3 objects (wasting 0x1AC bytes), no block reaches `free == 0`, and the full-block list
`D_mission_overlay_8010C0D4` is never used.

**Original game bug, reached** in every level that creates pooled objects. Harmless apart from the wasted memory.
Suggested comment:
`// original game bug, kept to match: i < 4 - n skips the last start slot, so slot 3 is never used and blocks never fill`
