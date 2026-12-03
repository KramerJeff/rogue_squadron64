# main/3EBA0 report

## Breadth pass (worker b12ca40)

Compiler: default (gcc 2.8.1 -O2) is right; no override needed.

### mainGameLoop (373 insns): DRAFT, score 46
Draft is under the `INCLUDE_ASM`. Structure that reproduces the target's hoisting (this took most of the effort):
- ONE real outer `for (;;)` loop (E048); the menu "loop" (E114) is a `goto menuLoop` label, NOT a loop; the mission
  loop (E304) is a real inner `for (;;)`; the level-list cinematic loop is a real `for (i...)` with `u8 i`.
  gcc 2.8 only hoists `&gMissionState`, `&gGameSettings`, `&gBootConfig.unk10`, the jump table and `D_main_bss_80130B1C`
  into s-registers when the loop nest is exactly that.
- The two blocks the target places between the 0x400 block and the cheat-flag test (`case0Continue`: loadOverlay(1);
  menuOverlayInit(.,3,2); continue, and `idleCycle`: clear 0x800/0x20, unk21 = 0, cycleIdleDemoId, back to the menu) are
  labels INSIDE the `if (flags & 0x400) { ... }` body, after its `goto menuLoop`. The mission switch jumps to them.
- Switch case order in source is 1, 2, 0, 3, 4/5 (case 0 falls into case 3; case 2 jumps to case 3 with `goto case3`).
- `s32 mode` (not u8) for the `unk21 == 1 ? 1 : 2` argument, otherwise the constant 1 is hoisted into a register.
- `D_main_bss_8013805C = D_main_bss_80137D00 = gGameSettings.unlockAndSettingsFlags[1] % 2;` for the first statement:
  `& 1` is narrowed to an `lhu`, `% 2` on the u32 keeps the `lw; andi`.
- `u8 *cine = D_main_bss_80130B1C;` assigned just before the mission loop is what makes gcc hoist the jump table and
  that address (s0 / s1).
- `(s8)--gMissionState.numLives[0] > 0` gives the `sll 24; blez/bgtz`.

What still differs:
1. Relocation: the target has literal `0xB40($s5)` / `2880` / `0xB10($fp)` (splat did not pair them). Needed lines, all
   `MIPS_LO16` addend +0x0 (the matching `lui` already has the HI16): symbol `gGameSettings` at rom
   0x3EE18 0x3EFF0 0x3F008 0x3F03C 0x3F08C 0x3F0B8 0x3F0E4 0x3F128; symbol `gMissionState` at rom
   0x3F0BC 0x3F0CC 0x3F0FC 0x3F104. (`rom:0xXXXXX reloc:MIPS_LO16 symbol:gGameSettings addend:+0x0`.)
2. Register choice for the `-0x801` mask constant (target v0, ours a3) and for the `li 1` temporaries (target a3, ours
   v0/v1); in the cinematic-loop exit block the target keeps `lw flags` after the two `sb` stores, ours schedules it above.

### Local declarations added (all inside the draft or as externs near the top)
`extern u8 D_main_bss_80137CE0; extern u8 D_main_bss_80130B1C[];`. Header warning only: `main/6E500.h` uses
`struct account_data` before declaring it (harmless, just a warning).

## Depth pass (2026-12-03)

### mainGameLoop (367 insns): MATCHED (score 35 -> 0)
File ends `OBJECT MATCH`; only the `fake_func_8003E55C` padding stays as asm. Nothing needed outside the file.

Ported the shape of the build-check fork (`~/rs64_work/build-check-fork/src/main/3EBA0.c`) onto this tree's types;
the first compile scored 4. What the fork's shape fixed (each one confirmed by reverting it):
- `gs = &gGameSettings; ms = &gMissionState; boot = &gBootConfig.unk10;` set at the top of the outer loop and used
  for most accesses, with some accesses still through the plain globals (`gGameSettings.currentLevel`,
  `gMissionState.numLives[0]`). The mix of pointer and symbol bases is what keeps the `lw flags` after the two `sb`
  stores in the level-list exit block. `boot + 0x1C` / `boot + 0xC` byte offsets: the `&gBootConfig.unk2C` field form
  gives 13.
- `m20 = ~0x20` as a variable shared by the top-of-loop masks and the idle-cycle block, and `m800 = ~0x800` assigned
  again in the idle-cycle block (`flags & m800 & m20`): that is the v0/a3 choice for -0x801 and the `li a3,-33`
  rematerialisation (an unallocated constant pseudo reloaded into a3). Without `m800` there: 20.
- `{ s32 one = 1; gMissionState.numLives[0] = one; }` in the cheat block (`li a3,1`); the literal gives 6.
- The max-level clamp as `lv = ms->maxUnlockedLevel; if (lv < n) lv = n; ms->maxUnlockedLevel = lv;` (unconditional
  `sb` in the `loadOverlay` delay slot); the `if (...) max = ...` form is one instruction short (10).
- The case0Continue / idleCycle blocks after the `if (flags & 0x400)` body, reached by `goto checkCheat` around them
  (fork order), and the `if (lvl < 0x10) { if (...) {...} else lvl++; } goto nextOuter;` nesting in case 1.

Last difference (score 4): the target hoists the jump table address and THEN `D_main_bss_80130B1C` into s0/s1 in the
mission-loop preheader. A user init before the loop always lands before loop.c's hoisted invariants; the address
written inside case 1 is either folded into `a0` by cse (`cine = D; f(cine)`: the copy is merged and nothing is left
to hoist) or, as a user variable set in a conditional block, is not a movable at all (loop.c condition: a user
variable must be used only in its own basic block). The fork gets a second use in the block from
`x = y + (s32)cin; y = x;` with `y` never set, which is not allowed. Initialising the accumulator
(`s32 deadSum = 0;`) matches the same way: the two-variable cycle survives cse's `delete_trivially_dead_insns` (a
single `acc += cine` does not: a register's use in its own set is not counted), loop.c then sees `cine` used only in
its block and hoists it after the jump table (it records `deadSum` as a biv it cannot eliminate), and flow deletes
the dead cycle, so it costs no code. It is commented in the source as needed to match. No uninitialised read and no
`__asm__`; it is in the same class as the dead block-scoped computation kept in `runScriptedCraftCinematicEvent`
(115E00), but the orchestrator may want the owner to look at it.

Tried and not needed: the fork's `{ s32 f0 = ...; }` top statement (the draft's chained `% 2` form matches too), its
`m200` block and `t1` block (plain `&=` statements match), and `m800` in the 0x400 block (the literal matches).
No permuter.

## Owner decision (2026-12-03)

The owner rejected the `deadSum` accumulator. The function is back in `INCLUDE_ASM` with the trick-free draft beneath it
(score 9); the section above records what the trick did. A match needs a form that reads like real code.
