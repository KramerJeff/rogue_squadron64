# Section 5 investigation: P11 (spawn reads that depend on asset data), 2026-12-06

Investigator: s5assets. Read only; scripts and ROM-derived files are in `~/rs64_work/s5assets/` (WSL), none in the
repository.

## P11: unchecked attach point lookups on the spawn paths

### The question

`lookupHmtTextureByName` (`src/main/mesh_objects.c`) and `computeNamedAttachPointTransform` (same file) search the
attach point list of a HOB object (`object_entry->unknown_offsets[2]`, the "unknown offset type 2" block in
`docs/hob_files/hob_files.md`: 6-byte name, mesh index, count, `count` x 9 floats). If the name is not there they
return 0 and write nothing. These callers ignore the result, so a missing name would send an unset frame:

| Caller | Call (address of the `jal`) | Model searched | Names |
|---|---|---|---|
| `npcAtAtHandleDestruction` (`mission_overlay/npc_at_at.c`), P8-S1-2 | `0x800CCD0C`, `0x800CD080`, `0x800CD0D8` | `actor->unk30 = walkMeshdef0List("atat")` | "sb", "sh" |
| `spawnDatDrivenAudioVisualEmitters` (`main/textured_effect_npcs.c:601`), P8-S2-6 | `0x8007D408` | `ctx->mesh = walkMeshdef0List("wrld_dvstr")` (`npcWordDevastatorUpdate`) | "shld" |
| `spawnNamedTexturedEmitterNpc` (`textured_effect_npcs.c:696`), P8-S2-6, in game | `0x8007D588` | the same `wrld_dvstr` mesh (`arg0->unk30`) | "01" .. "04" |
| `spawnNamedTexturedEmitterNpc`, cinematic (`cutscene_player.c:1091`) | same | `gCutsceneEntries[i].unk050` for asset index 14 | "01" .. "04" |
| `spawnInheritedNpcVariantC` (`main/npc_slots.c`, section 4 row) | `0x8003FA64` | `parent->unk0C` of its two callers, below | see below |
| `spawnInheritedNpcVariantC` from the AT-AT (`npc_at_at.c:966`, `:968`) | | `self->unk0C = ctx->unk30` = "atat" | "sb", "sh" |
| `spawnInheritedNpcVariantC` from the power generator `func_main_80077AF0` (`explosion_effects.c:2375`) | | `self->unk0C = ctx->mesh = walkMeshdef0List(tmpl->meshName)` | "cb1" .. "cb8" |

### Which files the lookup can be made against

- **AT-AT.** `setupNpcUpdateFunctions` (`dat_npc_setup.c`) loads `imp_stuff/atat` when `gGameSettings.unk23 != 0`,
  else `imp_stuff/atat_lo`, for every dat item of subtype 0x0F. Dat items of subtype 0x0F exist in levels 3, 6, b
  and i (10 AT-ATs in all). Of the 172 HOB files in the ROM, only these two contain an object named "atat", so
  `walkMeshdef0List("atat")` can only return one of them. The cutscene table entry 11 (`imp_stuff/atat`) loads the
  same file but does not run `npcAtAtUpdate`.
- **World Devastator.** Subtype 0x37 loads `imp_stuff/wrld_dvstr` (and `wrld_dvfx`); 3 items, all in level f.
  `wrld_dvstr_HOB` is the only HOB with an object named "wrld_dvstr". The cinematic call fires for cutscene entries
  whose asset index (`unk002`) is 14; `gCutsceneAssetPaths[14]` is `{"imp_stuff/wrld_dvstr", "wrld_dvstr", flags
  0x44}` (dumped from `asm/data/cinematic_overlay/cutscene_player.data.s`, 32 entries). Flag 0x10 is clear, so
  `unk050 = walkMeshdef0List("wrld_dvstr")`: the same object.
- **Power generator.** Subtype 0x4A (74) loads `imp_stuff/pwrgen`. One item in the whole game: level d,
  `Power_Transmitter_01`, whose `meshName` (+0x5C) is `"b_pwrtran_hi"`. That object is only in `pwrgen_HOB`.

Method: `dump_all.py` walks both manifests with `extract_rom_inputs.walk` and writes all 804 assets
(decompressed); `hob_attach.py` reads every object of every `*_HOB` (347 objects) and lists its type-2 block;
`dat_items.py` walks the type-0 item list of all 21 `data/level/*/dat` files by subtype.

### Evidence: the attach point lists (name[mesh index, count])

```
atat_HOB    atat        sb[3,1] b[6,1] a[7,1] sh[9,1] sn[10,1] rlft[12,1] rlfb[13,1] sf2[16,1] llrt[18,1] llrb[19,1]
                        sf4[22,1] llft[24,1] llfb[25,1] sf1[28,1] rlrt[30,1] rlrb[31,1] sf3[34,1]
atat_lo_HOB atat        (identical list)
wrld_dvstr  wrld_dvstr  btg1-10, btm3, btm3_, btm9, sdh1-7, spt1-2, tpt1,2,4,5, vacu0-6, glwb[0,9], glwa[0,4],
                        shld[0,1], 04[6,1], 02[7,1], 01[8,1], 03[10,1]
pwrgen_HOB  b_pwrtran_hi glwa[1,4] glwb[4,1] 03[6,1] cb7[7,1] cb6[8,1] cb4[9,1] cb2[10,1] cb1[11,1] cb8[12,1]
                        cb5[13,1] cb3[14,1]
```

Every name these callers look up is present, with count >= 1, in every file the lookup can be made against: "sb"
and "sh" in both AT-AT models; "shld" and "01".."04" in `wrld_dvstr`; "cb1".."cb8" in `b_pwrtran_hi`. The match is
exact (both strings end at the same byte), and every caller passes index 0, which is below every count.

The other unchecked AT-AT lookups on the same model were checked too and are present: "a" and "b"
(`tickActorTexturedSoundEffect`, `:1125`), "sf1".."sf4" (`processAtAtSubFeatureSlot`), and the eight leg names of
`D_mission_overlay_8010A65C` ("llft", "llrt", "rlrt", "rlft", "llfb", "llrb", "rlrb", "rlfb";
`findNearestNpcWithinRange`, whose list 16 only AT-ATs join, `npc_at_at.c:1021`). So are the power generator's
other unchecked lookups: "03" (`explosion_effects.c:2378`, `:2540`) and the coil tags (next section), and the
World Devastator's "vacu0".

### Verdict

**Not a problem.** No shipped model lacks a name these paths look up, so the unset frame is never sent. The code
still ignores the return value (same in the original), but nothing in the shipped game or data can make the
lookup fail.

**Section 4 row `spawnInheritedNpcVariantC`:** its "Asset data not checked" can become **not reached**: its only
two callers look up "sb"/"sh" on the AT-AT (both `atat` models) and "cb1".."cb8" on `b_pwrtran_hi` (the one power
generator, level d), and all ten names are present, so `computeNamedAttachPointTransform` always writes `mtx` and
`attach`.

## Also found

### A1: the coil index in `func_main_80077AF0` is bounded by the shipped data

Section 4 (`findNpcInScaledBoxRegion`, P8-D1-2) says the coil handler computes `name[7] - '1'` as an index with no
range check, and that the hit part may belong to another NPC. The index is taken only when the part name starts
with "cb_" (`explosion_effects.c:2576`). The only part names in any HOB that start with "cb_" are
"cb_trns1".."cb_trns8", all in `pwrgen_HOB` (a byte search of all 172 HOB files), and there is one power generator
in the game. So `idx` is always 0..7 (in range of `coilHealth[8]`), and the `"cb" + name[7]` tag looked up at
`:2588` is always one of "cb1".."cb8", which exist. **Not a problem** (for this index; the wrong-NPC hit itself is
the section 4 row and is unchanged).
