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
