# Plan: allocateSynthVoice, tickAudioChannel and the MusyX source (2026-12-04)

**Owner decisions (2026-12-04):**
- The reference clone is approved. It is at `~/rs64_work/musyx_ref` in WSL.
- The `LOOP_WEIGHT` nest is **not accepted for now**: if phase 1 does not reach 0 without it, allocateSynthVoice
  stays in assembly.
- The identical-arms default in phase 2 (item 3) is not approved yet, so workers skip it.
- Phases 1 and 2 run one after the other. Both functions are in `main/musyx_synth.c`, and the hand-off forbids parallel
  workers on one file.

Both functions in `main/musyx_synth.c` are MusyX code. Factor 5's sound library is the audio engine of this game. This plan
uses a decompiled MusyX to find the shapes the original source most likely had, before falling back to tricks.

## Results (2026-12-04)

- **Phase 1: `allocateSynthVoice` matched** (`26381d4`), with no tricks. MusyX's nested-if best-candidate update,
  with one `best = i` per arm, gave `i` the weight the 18-level nest used to fake.
- **Phase 2: `tickAudioChannel` is closed** at score 58 under the stop rule. The target rules out both MusyX leads:
  - it has no step guard;
  - every case assigns `done`, even after the ops that always return 0.

  The function stays in assembly unless an invisible insn before the loop-test label can be written in allowed C.
  The identical-arms default (not approved) is the one route left untested.
- Phases 3 and 4 have not started.

## What was found

**AxioDL/musyx** (<https://github.com/AxioDL/musyx>, CC0 licence, active as of 2026-12-02) is a decompiled MusyX
runtime: the GameCube library, versions 1.5 to 2.0, with `MUSY_VERSION` switches, as used by Metroid Prime. No
decompilation of an N64 MusyX game was found. Our copy is an older (1998) N64 build, so expect the same design with
a different shape, not the same source.

- **`allocateSynthVoice` is the ancestor of `voiceAllocateFind`** (`src/musyx/runtime/synthvoice.c`). The globals
  and fields line up:

  | Ours | MusyX (GameCube) |
  |---|---|
  | `D_main_bss_8013ACF4` | `synthIdleWaitActive` |
  | arg0 / arg1 / arg2 / arg3 | `priority` / `maxVoices` / `allocId` / `fxFlag` |
  | `D_main_bss_8013B038` / `80141AD1` / `80141AD0` | `synthInfo.maxSFX` / `maxMusic` / `voiceNum` |
  | `D_main_8013D880` + i * 0x17C | `synthVoice[i]` (one struct array, not 8 arrays) |
  | +0xB9 / +0x50 / +0x24 bit 0 | `.block` / `.fxFlag` / `.cFlags` (bit 1 on GameCube) |
  | +0x2E / +0x28 / +0xB6 | `.prio` / `.age` / `.allocId` |

  The GameCube version walks priority-sorted lists. Ours scans the voices in a flat loop and tracks two candidates
  (fxFlag group and allocId key) in one pass. The `goto _do_alloc` / `_skip_alloc` structure matches the
  `goto search` our draft already needed.
- **`tickAudioChannel` is `macHandleActive`** (`synthmacros.c`), which the depth reports already knew. The static
  `cstep` (our `D_main_bss_8013ACC0`), the `do { ... switch (op & 0x7F) } while (!ex)` loop and `ex = 0` before the
  switch have all been tried. Two details have not:
  - Most GameCube cases are `mcmdX(svoice, &cstep); break;` and do not set `ex`; only the ops that can end the
    macro return a value. Our draft assigns `done` in every case.
  - The loop starts with `if (++DebugMacroSteps > 32) break;`. Our draft has the counter increment (`C448++`) but
    no early `break`.

## Phase 0: set up the reference (orchestrator, about 15 minutes)

1. Clone AxioDL/musyx into WSL at `~/rs64_work/musyx_ref/`. It is outside the repo and never built or run; it is
   only read. Done 2026-12-04 (shallow clone of `main`).
2. Put the field map above into `docs/breadth_pass/reports/musyx_synth.md`, and point the depth brief at the reference.
3. **Rule for workers:** read MusyX for structure, types and control flow. Write our own C against our structs. Do
   not paste its functions, and do not rename anything in a matching change. Renames are phase 4.

## Phase 1: allocateSynthVoice (one Opus worker)

Start from the score-20 draft (no `LOOP_WEIGHT`). The 18-level nest makes `i` outrank its `i * 0x17C` offset, so
look for a source shape that gives `i` that weight naturally. Try these in order:

1. **MusyX's best-candidate update:**
   `if (best != -1) { if (better) best = i; } else { best = i; }`. It has two `best = i` stores per candidate where
   our draft has one, which doubles the references to `i`. This is the most likely real source of the weight.
2. **One struct array**, `synthVoice[i].prio` and so on, in place of the 8 separate externs. This changes how cse and
   loop.c see the address givs: one base symbol plus constant offsets. For the score to count it, the orchestrator
   adds `D_main_8013D880 + 0xNN` addend relocations for this function's rows to `reloc_addrs.txt` (the same kind of
   change as the 44 cstep relocations), then re-splits.
3. **MusyX's control flow:**
   - a `type_alloc` flag;
   - the `_do_alloc` / `_skip_alloc` gotos;
   - the age compare written out inline, in place of the `isVoiceLowerPriority` helper.

   With the helper gone, its no-op `AE[a] != 0` branch may no longer be needed.
4. A permuter run from the best of 1 to 3. The base is now 224 instructions with a real score, not the useless
   1065 from before.

**Stop rule:** two worker sessions. If neither reaches 0, the report says how much weight is still missing. You then
choose between the `LOOP_WEIGHT` nest behind one macro and leaving the function in assembly.

## Phase 2: tickAudioChannel (one Opus worker, low odds)

Five waves have narrowed it to one missing invisible insn before the loop-test label: the default case's
`done = 0` must not be cross-jumped. New things to try:

1. **The GameCube case shape.** `done = 0` before the switch, with the cases that return nothing written as plain
   calls (`op(voice, &cstep); break;`). Then the default has no code at all. Earlier tries of "`done = 0` before the
   switch" still assigned `done` in every case.
2. **The `> 32` step guard.** Check the target for a compare against 32 after the counter increment. If it is
   there, a `break` out of the loop changes the labels around the loop test, which is where the cross-jump happens.
3. **An identical-arms branch** (approved for npc_slots): `done = 0; if (c) X; else X;` in the default, where X makes a
   combine `USE`. Wave 17 named this as the one untested legal route. **It needs your OK**, because here it would sit
   in a switch default, not on a data field.

**Stop rule:** one session. If nothing reaches 0, mark the function "won't match without a barrier", note it in
`docs/code_audit/ISSUES.md`, and stop spending on it.

## Phase 3: the other MusyX giants (optional, one or two Opus workers)

The same source covers the audio giants still in assembly: `tickAllAudioChannels` (1005 instructions, MusyX
`macHandle` / `synthHandle`) and `decodeAndFillVoiceBlock` (946) in `main/musyx_synth.c` and nearby. A draft built from the
MusyX shape should start far closer than an m2c one. Run this after phases 1 and 2, with the same reference rules.

## Phase 4: names (separate, needs your decision)

The MusyX names fit this code well: `voiceAllocateFind`, `macHandleActive`, `mcmd*`, `synthVoice`, `cstep`. A
mapping table can go in `docs/snd_files` or a new `docs/musyx.md` without renaming anything. Applying the names is
a rename change. `docs/RENAME_PLAN.md` (untracked, not written in this session) may already cover renames, so
coordinate with it.

## Cost and order

- Phase 0, then phases 1 and 2 in parallel: two Opus workers, then one gate. Phase 3 is one or two more workers.
- The usual gate applies after each wave: build, ROM hash, snapshot, `check_all.sh`.

**Decisions this plan needs from you:**
- Phase 0: clone the reference.
- Phase 2: the identical-arms default.
- After phase 1, if it is still short: the nest, or assembly.
