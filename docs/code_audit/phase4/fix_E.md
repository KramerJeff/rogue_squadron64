# Worker E: trick cleanup report (2026-12-06)

Line numbers are from the inventory (before edits).

## Replace items

| File:line | Function | What it was | Outcome | What was tried / what matched |
|---|---|---|---|---|
| src/main/mesh_objects.c:722,726,732,757 | rebuildMeshInstanceNodesInline | 4 do/while(0) nests, 10 levels, regalloc weights | **kept with comment** ("Matching trick, no legitimate form found yet") | No-nest forms, scores setMesh/addNpc/selectMesh: plain nested for + inner do/while 21/21/21 (loop.c reduces &m->unk08 in the inner loop; count loses v1); goto inner + for outer 23/23/23; goto + do/while outer 23/34/23; while outer 32; m as n + count 32. The goto inner loop is required (target's giv belongs to the outer loop). About 20 min; permuter not run (three callers must agree). |
| src/main/textured_effect_npcs.c:2509 | npcShieldGeneratorUpdate | 2-deep nest in the debris loop | **replaced** | Plain `for (i = 0; i < n; i++)` with the statements written out matches. The nest predates the fabsfAsm fix. |
| src/main/textured_effect_npcs.c:2807 | npcSpawnInitTimedEffect | `if ((s32)ctx > 0)` identical arms | **replaced** by `if (ctx != NULL)` (identical arms kept, TODO(revisit)) | `ctx == NULL` and `ctx` also match; `obj`/`data` tests score 7-9. No if: 35; do/while(0): 36; NULL check on the stores only (real branch): 4. |
| src/main/effect_objects.c:2433 | destroyEffectObjectAndAssets | `if ((s32)item2 > 0)` identical arms | **replaced** by `if (item2 != NULL)` (identical arms + depth-1 do/while kept, TODO(revisit)) | Without the do/while, or plain statements: 12 (item2/index swap v1/a0). Also 12: a `type` local, flags load moved, `item` reused for both lookups. Real NULL check: 21. |
| src/main/controller_si_polling.c:196 | serviceRumblePakMotors | empty `do { } while (0);` after osMotorStop | **replaced by a statement macro** `STOP_RUMBLE_MOTOR(pfs)` = `do { osMotorStop(pfs); } while (0)` | Honest caveat: the macro's loop notes are still what match (without any do/while loop.c hoists 4 and &gSIEventMesgQueue, two more s-regs). It is now the standard macro-wrapper shape, not an empty loop; the comment says so. Owner may still class it as a barrier. |
| src/mission_overlay/npc_actor_helpers.c:582 | resolveNpcAttachmentPos | empty `do {} while (0);` | **replaced** | `fabsfAsm(angle)` (approved helper, already in the file) in place of `fabsf(angle)`: the 0.1f literal then loads after abs.s. |
| src/mission_overlay/player_craft_physics.c:281 | populateCutsceneSubtitleTextIds | `do {why = var_v1;} while(0); // Permuter magic` | **replaced** | `for (i = 0; i < 14; i++) D[i] = 0;` matches: gcc 2.8.1 loop reversal gives the count-down bgez loop. Count-down sources (for/while/do, pointer, inline, copies) all score 4. Unused `why`/`temp` removed. |
| src/mission_overlay/player_craft_physics.c:803 | loadPlayerStartPosition | `*(volatile f32 *)&item->margin` | **replaced** | `item->margin` read at all four uses, no `margin` local. Other orders of a local scored 2-23. |
| src/mission_overlay/npc_at_st.c:1235,1243 | updatePlayerAtStBehavior | `volatile f32 *row` + volatile sx read | **replaced** | Plain `stick = D[pad][1]; sx = D[pad][0];` matches in either order; the existing owner-approved dead `if (sx < 0.0f) k = sx;` keeps the dead sx load. Its comment updated. |
| src/mission_overlay/hud_and_pause_menu.c:84,129,130 | updateHudHealthIndicator | local named `permuter` (and `magic`) | **replaced** | Renamed `flashPhase` / `flashPulse`. |

## Justify rows (comments)

| File:line | Function | Outcome |
|---|---|---|
| hud_and_pause_menu.c:809 | evalPauseMenuInputMode | "!! NOTE !!" rewritten: says what the modern-asn64 fix was (commit 05c9860). |
| hud_and_pause_menu.c:1771 | probeNumberedAssetFilename | comment already present, no change. |
| controller_si_polling.c:14 | bss_padding | comment added (unreferenced 4 bytes at 0x8010FF6C, keeps later addresses). |
| controller_si_polling.c:18-20 | volatile flags | comment added: 0x741 set/cleared by siServiceThread and busy-waited by waitForSerialIdle, 0x742 bus-held flag; 0x740 has no proven cross-thread access (said so). |
| effect_objects.c:1328/1329 | computeBootConfigScaledVec4 | comment reworded (block boundary keeps the t1[0] reload below the stores; permuter find, no plain order found). |
| effect_objects.c:1389, 1682, 2432 | - | comments already present, no change. |
| effect_objects.c:2038 | spawnScatteredDebrisParticles | TODO(revisit) added to the three identical arms. |
| effect_objects.c:2427 | destroyEffectObjectAndAssets | TODO(revisit) added (see above). |
| mesh_objects.c:720/724, 740 | rebuildMeshInstanceNodesInline | covered by the new "Matching trick" block comment and the existing inline comments. |
| mesh_objects.c:1590 | applyFlagsToMeshdef1List | frustration comment made neutral. |
| textured_effect_npcs.c:545, 1456 | - | comments already present. |
| textured_effect_npcs.c:2778/2781 | npcSpawnInitTimedEffect | TODO(revisit) added. |
| npc_actor_helpers.c:140 | func_mission_overlay_800EFDE0 | inline reason comment already on :141. |
| npc_actor_helpers.c:162/172 | func_mission_overlay_800EFDE0 | comment added: cases 7-10 set flags and fall through into 0-3 (not duplicates). |
| npc_at_st.c:1583, 1722 | - | TODO(revisit) marker already on the line above. |
| player_craft_physics.c:281, 802 | - | resolved by the replacements. |

## Proposed edits outside my files

- `docs/depth_pass/WORKER_BRIEF.md` (Scheduling, around line 455): the bullet "Target loads a field twice where yours
  reuses the first load (CSE): read one of them through a volatile cast ... (loadPlayerStartPosition ...)" is now
  wrong for its own example. Replace its first sentence with: "Target loads a field twice where yours reuses the
  first load: read the field at each use instead of caching it in a local; a store to a global in between makes gcc
  reload it (loadPlayerStartPosition, mission_overlay/player_craft_physics: no volatile needed)." Keep the
  updateSplineCraftTransform half.
- No header, reloc, symbol or Makefile change needed.

## Final check_func.py lines

- src/main/mesh_objects.c: 36 matched in C, 1 still asm, 0 not matching / OBJECT MATCH
- src/main/textured_effect_npcs.c: 23 matched in C, 1 still asm, 0 not matching / OBJECT MATCH
- src/main/effect_objects.c: 35 matched in C, 1 still asm, 0 not matching / OBJECT MATCH
- src/main/controller_si_polling.c: 16 matched in C, 1 still asm, 0 not matching / OBJECT MATCH
- src/mission_overlay/npc_actor_helpers.c: 49 matched in C, 0 still asm, 0 not matching / OBJECT MATCH
- src/mission_overlay/player_craft_physics.c: 28 matched in C, 1 still asm, 0 not matching / OBJECT MATCH
- src/mission_overlay/npc_at_st.c: 13 matched in C, 1 still asm, 0 not matching / OBJECT MATCH
- src/mission_overlay/hud_and_pause_menu.c: 13 matched in C, 1 still asm, 0 not matching / OBJECT MATCH

## Reusable lessons

1. A count-down `bgez` loop with a decrementing address giv can be gcc 2.8.1 loop reversal of a plain count-up
   `for (i = 0; i < N; i++) a[i] = 0;`. Try the count-up form before any barrier (populateCutsceneSubtitleTextIds).
2. Target loads a field twice: read it at every use instead of through a local (loadPlayerStartPosition); volatile
   was never needed.
3. Identical-arm ifs: the test is deleted with the cross-jumped branch, so any side-effect-free test of the same
   register gives the same code. Write a real NULL check (`p != NULL`), not `(s32)p > 0`.
4. Re-test old barriers after later fixes: the npcShieldGeneratorUpdate nest and the updatePlayerAtStBehavior
   volatile reads were both unneeded once fabsfAsm / the approved dead branch were in place.
5. An empty barrier that keeps a literal load below an `abs.s` is the `fabsfAsm` helper's job (resolveNpcAttachmentPos).
