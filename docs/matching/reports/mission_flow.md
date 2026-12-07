# src/mission_overlay/mission_flow.c

Compiler: the default (gcc 2.8.1 -O2, as built). Final check_func: `16 matched in C, 2 still asm, 0 not matching` / `OBJECT MATCH`
(the 2 asm are fake_func_800FBE14, which is padding, and the draft below).

## Matched (9)
func_mission_overlay_800FBC4C (63), flashMissionAlertObjectsAndPrint (72), endMissionEndTransition (77),
beginMissionEndTransition (84), requestMissionTransitionMode (90), setupMissionTransitionScreenOverlay (110),
tickMissionTransitionAndTeardown (132), choosePlayerCraftAssets (201), func_mission_overlay_800FA6A4 (466, main mission frame loop, switch/jump table).

## Draft (1)
- func_mission_overlay_800FA250 (277, mission init): score 2. The .text is identical. The only difference: the target loads
  `D_8009EC44` (listed in symbol_files/ignored_symbols.txt as `ignore:true`) as a raw `lui 0x800A / addiu -0x13BC` with no
  relocation. The C needs `extern u8 D_8009EC44[]` (declared just above the INCLUDE_ASM), which creates a HI16/LO16 reloc,
  and the symbol is not defined in any linked symbol file. Fix: define `D_8009EC44 = 0x8009EC44;` in a linked symbol file
  (or give it a real name in main's data) and stop ignoring it, then re-split. The draft should then match as written.
  I checked that the draft compiles when enabled.

## Local declarations added (all in the .c file)
- View structs: `D_main_bss_80138268_view` (stride 0x5D0: unk0 u16, unk2 u16, unk74 ptr), `D_main_bss_80138D18_view`
  (stride 0x144 camera node, with fields 0x0 active, 0x4, 0x8 list head, 0x10/0x14, 0x64-0x78, 0x9C list node, 0xA4-0xB0,
  0xB8 frame, 0xE8-0x108), `CamListNode`, `D_main_bss_80138D20_view` (unk14 s32, unk20 f32), `D_main_bss_80136DC0_view`
  (f32 at 0x20/0x24/0x2C/0x30), `Vec3Copy` (3-word struct copy into gCameraItemReferencePos), `TimeSnapshot` (0x28 bytes,
  f32 at 0x1C/0x20), `CamDispatchArgs` (6 ptrs + 12 floats + ptr, passed to slotDispatcherIter mode 4), and
  `MissionTickEntry` (D_mission_overlay_8010B350: {u8 id; s32 (*fn)(u8, f32);}, terminated by id 0xFF).
- Externs: D_main_bss_80137DBC as `struct inner_player_struct` (= gPlayers[0].inner, but the asm uses this separate symbol),
  D_main_bss_80137F3C (u32), D_main_bss_80130B41 (u8, = gGameSettings.vehicleId, separate symbol), D_main_bss_80130B14,
  gNpcCategoryHeads (u16 slot-id table), plus many prototypes.
- **Header conflicts:** `D_mission_overlay_8010C9E4` is f32 (objective_tracking.c agrees). `stageSoundCueRequestByIdAndParam` is called
  with 4 args here (0x1D, 0x37, 0, 1), but song_slots_cues.c defines it with 2. `setScreenColorOverlay` is called as
  (s32,s32,s32,s32,u16,u8,u8,u8) with `(u16)` cast on arg2. `load_hmt_and_hob` is declared locally as
  (char*, u32, u32, u32): the header has a Vec3f second argument, but it is passed the naboo cheat hash.
- func_mission_overlay_800FBBA0, requestSpeechResponseMode1/2 and flashMissionAlertObjectsAndPrint are all called with the
  dt float in $f12 from the FA6A4 switch. These calls are made through a `(void (*)(f32))` cast.

## Tricks that mattered
- Reversed counted loops and giv order: a block-local pointer `p = &arr[i]` as the first statement of the loop body moved
  that giv's init and increment to match (choosePlayerCraftAssets). Reordering which array is touched first in the body
  fixed giv order in FA250.
- Signed byte decrement test (`sll 24` instead of `andi 0xff`): `--((s8 *)ms->numLives)[idx] == 0` with a local
  `struct MissionState *ms = &gMissionState`. The local pointer also fixed the lui order.
- Unfolded `and -5; and -257`: write two separate `x &= ~4; x &= ~0x100;` statements.
- Inlined `strcpy(path, "pl_crafts/rmobil")` gives the 17-byte lw/sw/lb/sb copy.
- An f32 0.0 kept in a callee-saved register across the main loop: `f32 zero = 0.0f;` assigned inside `if (!cond) { ... do { } while (!cond); }`.
  Use `zero` in the comparisons and a literal 0.0f elsewhere.
- A table loop whose first test reads the symbol directly and then reloads the base: index loop `for (j = 0; tbl[j].id != 0xFF; j++)`.
- Frame size: an unused `u8 unused[0x50]` plus `crafts[2]` reproduced the 0x80 frame in FA250. A `f32 pos[8]` gave the 0xA8 frame in choosePlayerCraftAssets.

## Legitimacy fixes

Declarations of the shared functions called here now agree with their definitions (owning header where it can be included, else one matching local prototype); pointer arguments that no longer convert implicitly have explicit casts. Object match.

`D_main_bss_80137DBC` is gone from the C: every use is now `gPlayers[i].inner` with the real `struct inner_player_struct` (the local views of it are deleted), and the store that indexed before the array is `gPlayers[i].unk002`. The only differences left are relocation names (same address). The flag test uses `unk180.word`. `resetMeshFrameStamp` has a matching prototype.

`reloc_addrs.txt` lines needed (check_func shows a name-only DIFF until they are added):

```
rom:0xFC1A4 reloc:MIPS_HI16 symbol:gPlayers addend:+0x4
rom:0xFC1A8 reloc:MIPS_LO16 symbol:gPlayers addend:+0x4
```

## Symbol fix applied (2026-12-01)

`D_8009EC44` moved from `ignored_symbols.txt` to `main_overlay.txt` (12 zero bytes in main data). The
`func_mission_overlay_800FA250` draft then matched as written: **MATCH**. The file is all C.
