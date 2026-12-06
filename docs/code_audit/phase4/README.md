# Second code audit (roadmap phase 4), 2026-12-06: working reports

The findings and their status are kept in [`../ISSUES.md`](../ISSUES.md); these are the reports they came from, kept
for the detail (what was read, what was tried, the scores). Line numbers in them are from the day they were written
and may have moved.

| Report | What it covers |
|---|---|
| `p8_spawn_main1.md`, `p8_spawn_main2.md`, `p8_spawn_mission.md` | P8, message 1 (spawn): every `spawnNpcOfType` site against the handler it names, and every DAT-spawned handler against the record it reads |
| `p8_dispatch_a.md`, `p8_dispatch_b.md` | P8, the other message kinds: every `slotDispatcherIter` and handler-pointer call against what the receiving handlers read |
| `triage_uninit.md` | the clang and GCC "may be used uninitialized" reports, each read against the target assembly |
| `triage_bounds.md` | the analyzer's array-bounds and cast-size reports |
| `triage_errors.md` | the errors that stopped the analyzer on 7 files, and their fixes |
| `tricks_inventory.md` | every matching trick in `src/` before the cleanup (486 rows), with its verdict |
| `fix_A.md` to `fix_E.md` | the five trick-cleanup workers: what each removed, what it kept and why, and the scores |
| `host_sanitizers.md` | the host build of the pure functions under ASan/UBSan (`tools/audit/host/`) |

To rerun the static passes, see section 10 of `ISSUES.md`.
