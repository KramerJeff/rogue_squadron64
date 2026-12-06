# Second code audit (roadmap phase 4), 2026-12-06: working reports

The findings and their status are in [`../ISSUES.md`](../ISSUES.md). These reports hold the detail behind them: what
was read, the instruction addresses, what was tried and the scores. Line numbers are from the day they were written
and may have moved; search by function name.

| Report | What it covers |
|---|---|
| [`p8_messages.md`](p8_messages.md) | P8: every NPC message checked sender against receiver, with a contract per kind. Dispatch kinds 1-8 (P8-D1-n), kinds 9 and above (P8-D2-n), and the spawn message in three parts (P8-S1-n to P8-S3-n) |
| [`triage.md`](triage.md) | the static analyzer and GCC 12 reports read against the target assembly: out-of-bounds and NULL (bounds patterns P1 to P10), uninitialized values, and the hard errors and declaration conflicts (Parts 1 to 3) |
| [`section5.md`](section5.md) | the six investigations of 2026-12-06 that settled ISSUES section 5 against the shipped data |
| [`tricks_inventory.md`](tricks_inventory.md) | every matching trick in `src/` before the cleanup (486 rows), with its verdict |
| [`trick_fixes.md`](trick_fixes.md) | the five trick-cleanup workers (A to E): what each removed, what it kept and why, and the scores |
| [`host_sanitizers.md`](host_sanitizers.md) | the host build of the pure functions under ASan/UBSan (`tools/audit/host/`) |

To rerun the static passes, see section 10 of `ISSUES.md`.
