# Branch summary: `claude/roadmap-phase1`

Work done unattended on 2026-11-29, following [`ROADMAP.md`](ROADMAP.md). Branched from `origin/master` at
`334e87d`. Pushed to origin; no PR opened. Every commit on this branch was made with the ROM hash matching
(`ed42eed1ee2db646ff7ef94ba8c5421d164a4f0d`) and `check_all.sh` reporting 0 failing, unless a section below says
otherwise.

## Needs your attention

1. **Open the PR** when you have reviewed the branch (`git log origin/master..origin/claude/roadmap-phase1`).
2. **Owner decisions taken on your answers** (2026-11-29): the non-volatile `sqrt.s` helper is not approved, so
   `normalize_vector`, `buildOrientedFaceGeometry` and `transformLimbStrideAnchorsLocal` stay drafts; new matches
   that need a legal-C codegen trick are committed with a comment.
3. Items below marked **decide**.

## Phase 1: audit fixes

| Item | Result | Commit |
|---|---|---|
| C11, C6, C8, B5 | Fixed, still matching | `d194d35` |
| U1, U2 | Not reachable (traced in asm); moved to `ISSUES.md` section 8 | `d95641f` |
| C4 | Fixed (comma expression sequences the reads) | `e50b62e` |
| C10 | Matches the original exactly (no-op branch emits nothing); section 8 | `e50b62e` |
| C5 | Fixed | `b9850ee` |
| U4, U5, U6 | Not reachable with game data; section 8 | `b9850ee` |
| B9 | Fixed locally in `0AEFF0.c` with a vector view; header retype still open (see below) | `b9850ee` |
| C3 | Fixed (real float types on both sides) | `bd2360a`, `cb08815` |
| C7, C9 | Fixed; also matched `soundMacroOpGosubRandomLoop` | `4aa8e1c` |
| B2, B3, B4, B7 | Fixed, still matching (B4 uses an integer address, noted in section 7) | `cb08815` |
| B1 | Fixed with a union in `include/hob.h` | `35ed7fa` |
| U3, U7 | Real in the original; moved to `INCLUDE_ASM` with corrected drafts (scores 2, 3). Function count -2 | `35ed7fa` |
| C1, C2 | Fixed | `ba5c7f1` |
| P1-P7 | Investigated read-only; safe items to section 8, five new open items (P2a, P3b, P5c, P6b, P9) | `ce6fdb6` |

**decide:** B4 (`spawnOrientedEffectWithEasedSpin`, `115E00.c`) matches only by forming the base address as a `u32`.
It is legal C but assumes 32-bit pointers. Alternative: move it to a draft.

| C12, C13, 1c | Done by the header worker: one prototype per symbol in its owning header, local copies removed, four conflicting globals typed; new headers `738F0.h`, `68990.h`, `132FA0.h`, `0AB2D0.h`, `0F0980.h`. 124 files | `349a37a` |
| P7 tidy-up | `arg0 + 5` instead of `arg0[5]` | `192a8a1` |

Left in `// AUDIT:` form by 1c (each keeps a cast that reproduces what the original passes): `115E00.c`
`initCraftSelectScreen` calling `initPlayerSlotAnimationChannelFull`; `0EDD50.c` `preloadSceneReferencedSongs`
calling `parseLoadedSndSection`; four old declarations of `D_main_bss_80139574` (needs that symbol dropped from the
symbol files, see below).

## Phase 2: breadth (Sonnet workers)

| File | Result | Commit |
|---|---|---|
| `main/94A80.c` | 0: all nine functions are hand-written MusyX assembly | `2612b15` |
| `main/6B8B0.c`, `080E0.c`, `7A8E0.c` | 0 matched, 2 drafts; 3 + 2 functions hand-written assembly | `f50204e` |
| `main/24570.c` | 2 matched, 1 draft (score 2, see below) | `ef7e8cd` |
| `main/01850.c` | 1 matched, 4 drafts | `96d43e8` |
| `main/3F160.c` | draft reshaped (score 11) | `a14c8ac` |
| `main/06560.c` | 4 matched, 4 drafts | `7fb6629` |
| `mission_overlay/0B9600.c`, `0BE650.c` | 1 + 3 functions instruction-identical, **not committed yet**: they differ only because `D_main_bss_80137DBC` is `gPlayers + 4` | pending |

**decide:** `main/94A80.c`, `main/080E0.c` and three functions of `main/6B8B0.c` are hand-written assembly, not compiler
output. Suggest making them assembly segments in the yaml (phase 6) instead of C files.

**decide:** `u64DivU64` at 0x800074E0 is libgcc's `__udivdi3`; renaming the symbol would let `emitProfilerBarSegment`
(score 2) match. CLAUDE.md forbids renames in a matching change, so this was left for you.

**Policy applied:** `saveLoadDispatcher` and `loadOrSaveEepromRecord` (06560) leave `result` unset exactly as the
original, on a switch default no caller reaches (all pass mode 1 or 2), the same judgement as U6. If you would rather
have them as drafts, put `= 0` back and restore `INCLUDE_ASM`.

<!-- Later sections are appended as work continues. -->
