# Roadmap

What is left to do, in order. The current numbers come from `tools/match_queue.py` and `tools/depth_queue.py`;
what was done, and how, is in [`HISTORY.md`](HISTORY.md). How to match a function is in
[`matching/WORKER_BRIEF.md`](matching/WORKER_BRIEF.md), how to run workers in
[`matching/HANDOFF.md`](matching/HANDOFF.md), and the code-quality work list is
[`code_audit/ISSUES.md`](code_audit/ISSUES.md).

## Where it stands (2026-12-06, branch `claude/code-audit-2`)

- **3 of the 2,216 functions in the C files are left in assembly** (1,124 instructions), all near-miss drafts
  that dedicated passes could not close: `despawnCutsceneNpcSlot` (`cutscene_player.c`, score 8),
  `mat3x3InverseInto` (`math_vec_trig.c`, 12) and `tickAudioChannel` (`musyx_synth.c`, 58). Their notes are in the per-file reports
  under [`matching/reports/`](matching/reports/).
- Every C file matches and the ROM hash matches. The README's progress table has the per-segment numbers.
- Both code audits are done; [`code_audit/ISSUES.md`](code_audit/ISSUES.md) lists what is still open.

## Phases

| Phase | What | Status |
|---|---|---|
| 0 | Baseline: fresh split, build, refs, `check_all.sh` | Done 2026-11-29 |
| 1 | Audit fixes from the first audit | Done 2026-11-29 to 11-30 (1f) |
| 2 | Breadth: every small function in C or drafted | Done 2026-11-29 (then folded into the depth waves) |
| 3 | Depth: drafts and 201-800 instruction functions | Done 2026-11-29 to 12-04 (waves 1-20, MusyX wave) |
| 4 | Second code audit (`tools/audit/`, P8, trick inventory, sanitizers, emulator boot) | Done 2026-12-06 |
| 5 | Giants (over 800 instructions) | Done 2026-11-30 to 12-06: 50 of 51 match |
| 6 | Beyond functions | Open (below) |

The phases overlapped (giants were taken from depth wave 4 on). Each wave, its results and lessons are logged in
[`HISTORY.md`](HISTORY.md).

## What is left

In rough order of value.

1. **The open items in `ISSUES.md`.**
   - Section 5: five questions that need an emulator measurement (whether the 192-context NPC pool ever fills,
     World Devastator children outliving it, the menu format worker's reply race, heap exhaustion in the object
     pool). Each row says what to measure.
   - Section 6: the declaration mismatches. High-class functions and 17 of the 20 high-class globals are done
     (2026-12-06). Left: 27 medium and 85 low function symbols, 3 high and 27 low globals, in
     [`code_audit/declaration_mismatches.md`](code_audit/declaration_mismatches.md). The fix is one prototype per
     symbol in its owning header, local copies deleted; the method is "A declaration wave" in
     [`matching/HANDOFF.md`](matching/HANDOFF.md). Next: one shared struct each for `D_main_bss_80136DC0` and
     `D_main_bss_80138D18`, then the medium class.
   - C15 and C20 (prototypes that differ from the callee), the B11 leftovers, and section 7 (portability to current
     compilers).
   - The 21 `TODO(revisit)` matching tricks (ISSUES section 11): the two kept with an owner decision and the
     identical-arms branches.
2. **The three drafts.** Each has been through a dedicated pass and the permuter; only a new idea is worth a
   session. Notes in the reports and the last-four pass in `HISTORY.md`.
3. **Phase 6, beyond functions.** Not needed for "every function in C", but needed for a finished project:
   - Names: nearly every function has one, but most globals are still `D_*`.
   - Data and bss in C instead of splat's assembly.
   - libultra: link the 115 identified files from `ultralib` sources instead of split assembly; settle the version.
   - The four hand-written assembly blocks in `main` stay assembly; document them.
   - Asset extraction for the data blob, using the format notes in `docs/` (the section 5 investigators' parsers
     for cutscene, HOB and DAT files, in `~/rs64_work/s5*/` in WSL, are a start).
   - The zlib version question in the README.

## The gate

Run at the end of every wave and before every commit that touches more than one source file:

```
make -j10 && sha1sum build/tyler.z64       # ed42eed1ee2db646ff7ef94ba8c5421d164a4f0d
python3 tools/check_func.py --snapshot     # only after the hash matched
bash tools/check_all.sh                    # 0 failing
python3 tools/audit/audit.py decls --touching <touched files> --fail-on-high
```
