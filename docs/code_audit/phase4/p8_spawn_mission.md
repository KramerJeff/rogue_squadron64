# P8 part 3: spawn messages in mission_overlay

Scope: every `spawnNpcOfType` call in `src/mission_overlay/`, plus any direct `slotDispatcherIter(..., 1, ...)`.
Method: C read for sender and handler message-1 path, then checked against `build/tyler.elf` disassembly
(objdump by symbol). A disassembly sweep of `.mission_overlay` finds exactly **25** `jal spawnNpcOfType`
sites (18 in the nine player craft handlers, 4 in `choosePlayerCraftAssets`, 1 each in
`func_mission_overlay_800FA250` (the `initMission`-like function at mission_flow.c:126), `spawnHudNpc` and
`npcWingmanUpdate`). No mission_overlay code calls `slotDispatcherIter` with message 1: every C call site passes a constant
3, 4, 5, 6, 9, 10, 11, 12 or 14.

Background used below (src/main/npc_slots.c, `spawnNpcOfType` at 0x8003FFEC): the handler gets `arg`
unchanged in `a2` (0x80040114 `move a2,s4`). `self->unk04` is zeroed (0x800400B0), then `slotDispatcherInner`
gives it a pool block unless flag 4 is set: flag 1 = 0x80-byte block, flag 2 = 0x100-byte block, flag 4 = none
(the handler must `rs_malloc` its own).

## Findings

| ID | Status | Sender (file) | Handler | Offset/width read | What the sender does there | Reach | Evidence |
|---|---|---|---|---|---|---|---|
| P8-S3-1 | Possible | `npcWingmanUpdate` (npc_wingman.c:842-844) | `attached3DSoundEmitterNpcHandler` (attached_sound_emitter.c) | +2 u16 `descIdx`, used unchecked as an index into `D_mission_overlay_80109B00` (0x1B0 bytes = 18 entries of 0x18) | Sets it to `s0->type + 9`, where `type` is the u8 `rec[0x8F]` of the level .dat wingman record (low byte of the u32 at `rec+0x8C` that also selects the mesh name). Both message bytes are written, so this is not an unset read; it is an unbounded index. Types 0..8 give 9..17, in range; type >= 9 would read a descriptor past the table end (vol, f4, f8, b2, b3 at 800BF5AC..800BF5D0, and min/max/range/falloff in message 3). | Data-dependent. The code only names types 0..7 (name switch with default, ctx switch 0..7), so shipped data is very likely in range; level .dat records were not checked. Same in the original. | Sender: 0x800D972C `lbu v0,93(s0)`, 0x800D9734 `addiu v0,v0,9`, 0x800D973C `sh v0,42(sp)`. Handler: 0x800BF510 `lhu v0,2(a2)`, 0x800BF520..0x800BF534 index * 0x18 + 0x80109B00, no bound. |

No Confirmed findings. No read of an unset byte, no read past a sender's object, and no width disagreement
that changes a value was found at any of the 25 sites.

## Checked, no problem

| Sender | Handler | Arg object | Why fine |
|---|---|---|---|
| `playerXwingUpdate` msg 1 (player_xwing.c:458-460) | `attached3DSoundEmitterNpcHandler` | `u16 args[2]` at sp+16 (4 bytes) | Sender writes both halves (0x800B55FC `sh 16(sp)` = `self->unk16`, 0x800B560C `sh 18(sp)` = `p->unk0B4`); handler msg 1 reads only `lhu 0(a2)` (0x800BF504) and `lhu 2(a2)` (0x800BF510). `unk0B4` was stored as 0 by `playerXwingInit`, called before. Index 0 of the 18-entry table. |
| `playerYwingUpdate` (player_ywing.c:373-375) | same | `u16 args[2]` sp+16 | Same shape (0x800B8668 / 0x800B8678); `unk0B4` = 1 from `playerYwingInit`. |
| `playerAwingUpdate` (player_awing.c:552-554) | same | `u16 args[2]` sp+16 | Same shape (0x800B7330 / 0x800B7340); `unk0B4` = 2. |
| `playerVwingUpdate` (player_vwing.c:513-515) | same | `u16 args[2]` sp+16 | Same shape (0x800BA148 / 0x800BA158); `unk0B4` = 3. Handler's `descIdx == 3` vol override is intended for this craft. |
| `playerSnowSpeederUpdate` (player_snow_speeder.c:644-646) | same | `buf.args` (union with `f32 xf[12]`) at sp+24 | Same shape (0x800AD088 `sh 24(sp)`, 0x800AD098 `sh 26(sp)`); union only shares stack with message 3. `unk0B4` = 4. |
| `playerFalconUpdate` (player_falcon.c:461-463) | same | `u16 args[2]` sp+16 | Same shape (0x800BB9F8 / 0x800BBA08); `unk0B4` = 5. |
| `playerTieInterceptorUpdate` (player_tie_interceptor.c:321-323) | same | `u16 args[2]` sp+16 | Same shape (0x800BC9D8 / 0x800BC9E8); `unk0B4` = 6. |
| `playerT16Update` (player_t16.c:262-264) | same | `u16 args[2]` sp+16 | Same shape (0x800BD6F8 / 0x800BD708); `unk0B4` = 7. |
| `playerNabooStarfighterUpdate` (player_naboo_starfighter.c:329-331) | same | `u16 args[2]` sp+16 | Same shape (0x800BE99C / 0x800BE9AC); `unk0B4` = 8 (table index 8, in range). |
| All nine craft handlers, second spawn (e.g. player_xwing.c:461) | `attachedMeshOverlayNpcHandler` (src/main/resource_tracking.c:326) | `&self->unk16`, a u16 inside the live NPC struct | Handler msg 1 reads only `lhu 0(a2)` (0x800542D4), 2 bytes, matching the u16 field; it then works from its own copy. a1 = `addiu a1,s3,22` (e.g. 0x800B5618). |
| `npcWingmanUpdate` msg 1 (npc_wingman.c:842-844) | `attached3DSoundEmitterNpcHandler` | `WmSpawn {u16 slot; s16 kind}` at sp+40 | Both halves written (0x800D9728 `sh 40(sp)`, 0x800D973C `sh 42(sp)`). `kind` is s16 in the sender and u16 in the handler; the value is `u8 + 9`, always positive, so the bits agree. Index range: see P8-S3-1. |
| `choosePlayerCraftAssets` (mission_flow.c:792) | `playerCraftUpdateFunctions[vehicleId]` (table at 0x8010B3C4, 9 entries: X-wing, Y-wing, A-wing, V-wing, snowspeeder, Falcon, TIE interceptor, T-16, Naboo) | `f32 pos[8]` at sp+96; only `pos[0] = (f32)i` written (0x800FB910 `swc1 $f0,96(sp)`) | Every handler's msg 1 reads only the f32 at +0 (all nine disassemblies: `lwc1 0(s2)` three times and `lwc1 0(s5)` once, e.g. X-wing 0x800B54C8, 0x800B551C, 0x800B5558, 0x800B5578); `pos[1..7]` are never read. `vehicleId` comes from `crafts[]` = `gGameSettings.vehicleId`; bounding of that index is not a message issue. |
| `choosePlayerCraftAssets` (mission_flow.c:797) | `hangarVehicleDisplayNpcHandler` (hangar_display_npc.c:235) | same `pos`, `pos[0] = i` | Msg 1 reads only `lwc1 0(s0)` (0x800C6920); `s0` is reloaded with a constant at 0x800C6924, so no further arg read. |
| `choosePlayerCraftAssets` level 0x14 path (mission_flow.c:772) | `playerAtStUpdate` (npc_at_st.c:1480) | `pos`, `pos[0] = 0.0f` (0x800FB798 `sw zero,96(sp)`) | Msg 1 body (0x800D2294..0x800D25F4) never reads the saved arg register `s5`; first use is 0x800D2628, in another case. Flag 2 gives `self->unk04` a 0x100 pool block, which msg 1 uses as `pl`. |
| `choosePlayerCraftAssets` level 0x14 path (mission_flow.c:775) | `hangarVehicleDisplayNpcHandler` | `pos`, `pos[0] = 0.0f` | As above: reads only the f32 at +0, which is set. |
| `func_mission_overlay_800FA250` (mission_flow.c:209) | `cutsceneActorNpcHandler` (src/main/terrain_grid_raster.c:1074) | NULL | Msg 1 does not read the arg: `s1 = a2` at 0x80044774 is overwritten (0x8004478C) before any use in the msg-1 path; the arg is used only in message 4. |
| `spawnHudNpc` (hud_and_pause_menu.c:1715) | `handleHUD` (hud_and_pause_menu.c:442) | NULL | Msg 1 (0x800C00F8) overwrites `a0` (the copy of the arg made at 0x800C00D8) right away with the malloc size; the arg is used only in messages 3/5 and later. |

Side note (not an arg read, not counted): `attached3DSoundEmitterNpcHandler` loads `c->desc` (`lw s3,76(s1)`,
0x800BF4CC) before the switch, so on message 1 it reads a stale word from a recycled 0x80 pool block. The value is
overwritten at 0x800BF53C before any use, so it has no effect.

## Could not resolve

- **P8-S3-1 range**: whether any level .dat wingman record has `rec[0x8F] >= 9`. That needs the level data files,
  which were not parsed.
- Nothing else. Every handler at the 25 sites was resolved: the craft table entries were read from
  `asm/data/mission_overlay/mission_flow.data.s`, and the rest are direct symbols. The spawn wrappers that
  mission_overlay calls in main (`spawnOrientedNpc`, `spawnRandomBurstNpcVariantWrapper`,
  `spawnInheritedNpcVariantA/C`, `spawnNpcChildForActivePlayerCell` and others) build their messages in main and
  belong to parts 1 and 2. The nested NULL spawn of `cinematicSplineWalkerNpcHandler` inside
  `cutsceneActorNpcHandler` is also main code.
