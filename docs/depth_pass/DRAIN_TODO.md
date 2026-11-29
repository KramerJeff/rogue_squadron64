# Drain-point worker brief (sole writer)

> **Status 2026-11-29: done** (every item except `rand`, which stays `u16`: it returns `(seed >> 6) & 0x7FFF`).
> Kept as a template for the next drain pass. Lesson: splat never deletes stale `asm/nonmatchings/*.s` for
> functions already in C, and changing an `INCLUDE_ASM` `.s` does not rebuild the object that includes it, so after a
> reloc re-split delete `build/src` and `build/asm` before building and snapshotting.

You are the ONLY agent editing the repo right now, working for the orchestrator of a matching N64 decompilation
(Star Wars: Rogue Squadron). Your job: apply a list of header, relocation and symbol fixes that workers reported,
while keeping the ROM byte-identical.

Repo (Windows): `C:\Users\jeffk\projects\rogue_squadron64\.claude\worktrees\decomp-developer-readme-c1aa90`
WSL: `/mnt/c/Users/jeffk/projects/rogue_squadron64/.claude/worktrees/decomp-developer-readme-c1aa90`
Read `CLAUDE.md` first (use the worktree path above, not the main checkout path).

## Permissions for this job (wider than a normal worker)
- You may edit `include/`, any `src/` file, `reloc_addrs.txt`, `symbol_files/*.txt`.
- You may run splat, make and `check_func.py --snapshot`, in this order only: splat split, then immediately
  `git checkout -- roguesquadron.ld undefined_syms_auto.txt` (Windows side, from the worktree; this is the only git
  command that changes state you may run), then `make -j10 && sha1sum build/tyler.z64`. Snapshot ONLY after the hash
  printed `ed42eed1ee2db646ff7ef94ba8c5421d164a4f0d`.
- Never commit, never other git state changes. Never edit Makefile, yaml, linker scripts, tools/, ISSUES.md.
- `< /dev/null` on every wsl call; scripts under `~/rs64_work/drain/`.

## Method
Batch the work. After each batch: `bash tools/check_all.sh` must say `0 failing` (it compares against build/ref).
For reloc/symbol batches: re-split, restore the two files, make, hash, and if the hash matches, snapshot, then
check_all. If a change breaks a file and you cannot fix it legitimately, revert that change by hand.

reloc_addrs.txt line format (copy existing lines): `rom:0xB9620 reloc:MIPS_HI16 symbol:gPlayers addend:+0x4`.
The `rom:` value is the ROM offset printed first in each asm line comment `/* ROM VRAM INSN */`. A script that
generated lines for one symbol is at
`C:\Users\jeffk\AppData\Local\Temp\claude\6ce23c6a646f25e5\cc518189-cd68-44f8-a4b5-0677daa086a6\scratchpad\orch\gplayers_relocs.py`
— copy and adapt it (into ~/rs64_work/drain/) for other symbols.

## The list
A. Symbol merges via reloc lines (generate lines for every hi/lo site in asm/):
  1. `D_main_bss_80139574` is `D_main_bss_80139560 + 0x14` (element [10] of a u16[0x20]). After the re-split, fix
     the AUDIT sites that kept old declarations: 6C310.c (local `extern volatile u16`), 61290.c and 0EDA10.c
     (local `u16[]`), 738F0.c (`D_main_bss_80139574_s` `__asm__` alias, used by explosionEffectNpcHandler,
     npcWakeUpdate and the randomParticleWithParentNpcHandler draft). Goal: no `__asm__` alias left; real
     `D_main_bss_80139560[10]` accesses. `grep -rn 80139574 src include` should end empty or only in comments.
  2. `D_main_bss_801163DC/E0/E4/E8/EC/F0/F4/F8` are `D_main_bss_801163D8 + n` (one array). Then try the 01850.c
     drafts partitionFramebufferMemory, thread3_video_handle, runVideoFrameTick (`python3 tools/try_enable_drafts.py
     src/main/01850.c`). Check 01850.c and 02420.c, which use those names in C.
  3. Optional, only if 1-2 went smoothly: `D_main_bss_80140A17/1A/50/51/6B/90/91/93/94/95` are `D_main_bss_80140A10 + n`;
     then 84830.c resetChannelStateRecord can drop its ten field views (keep it matching).
B. Reloc lines for drafts (read the .s first; if a site is a bare offset with no %lo, the HI may need a line too):
  - menuOverlayInit (12CA40): MIPS_LO16 symbol D_menu_overlay_800CFF50 at rom 12CC88 12CC94 12CCC0 12CCDC 12CCFC
    12CD48 12CD8C 12CDA8 12CDB8 12CE00 12CE1C 12CE34 12CE44 12CE74 12CE88.
  - mainGameLoop (3EBA0): MIPS_LO16, gGameSettings at 0x3EE18 0x3EFF0 0x3F008 0x3F03C 0x3F08C 0x3F0B8 0x3F0E4
    0x3F128; gMissionState at 0x3F0BC 0x3F0CC 0x3F0FC 0x3F104.
  - runModelViewerLoop (intro_crawl_handling): `rom:0x131498 reloc:MIPS_LO16 symbol:D_menu_overlay_800D0370`.
  Then `try_enable_drafts.py` on those three files.
C. Header fixes (put one prototype in the owning header, delete local copies and `#define X X_hdr` workarounds):
  - 12CA40: `menuOverlayInit(struct GameSettings *, u8, s32)`; remove `#define menuOverlayInit menuOverlayInit_hdr`
    at 12CA40.c top; `drawRadarIcon` returns u8; add `s32 runResultsTextScreenLoop(u8, char *)`;
    `runModelViewerLoop(u8, u8)`.
  - 01850: `setVideoReadyFlag` returns u8; `initDmaSlots(s32, s32 (*)(void))` returns u8; `getGameConfig` takes one arg.
  - 0C7EB0: `dealDamagetoDatItem` damage arg is s32 (callers lv_0.c, lv_3.c).
  - 544B0: add `trackResourceListWithMappingTables` prototype.
  - 4D900.h: `void destroyEffectObjectTypeNpcSlots(f32 dt);` 3F160.h: `u16 revalidateNpcSlotIterator(struct
    findActiveNpcInSlotChain_arg1 *);` (local copies in 5D220.c, 4D900.c).
  - 1381D0.h: `noopHandler_800AEB30(struct cuts_file_constant *)`, `tickCutsceneNpcSlots(struct cuts_file_constant *,
    f32)`, `cinematicDeactivator(struct some_ui_list_root *, void *)`; drop the `#define ..._hdr` block around the
    include in 1381D0.c; add prototypes for setupCutsceneLevel(u32, u8), cinematicSlotBatchDispatch(.., u8),
    tickCutsceneCameraFromTimeline(u32, f32).
  - 84830.h: `s32 dispatchSequencerNoteEvent(u32, u8, u8, u8, u8, u8, u16, u16, u8, s16);` and delete 94F50.c's local
    prototype.
  - 6B8B0.h: getLevelConfigWordA, getLevelConfigWordB, copyLevelConfigPackedWord(struct rgba *), s16
    getLevelConfigHalfword (local copies in 5AD20.c); `extern u8 D_main_bss_80130B63;` in the right bss header.
  - intro_crawl_handling.h: `runMusyXTaskWrapper(u8)`.
  - 1197D0.h: `decrementTextTextureRefcount` takes the text element; `buildScaledFormatTextElement` arg0 is `char *`;
    `accumulateShipThrottleCharge` and `isPlayerShipActive` return u8.
  - 61FC0.h `initPlayerSlotAnimationChannelFull`: read the definition in 61FC0.c and the asm of both callers
    (11B970 initVwingHudAndSlotState, 115E00 initCraftSelectScreen); decide the real types. If the definition's
    types can change and it still matches, do so and drop both callers' casts; otherwise leave it and say why.
  - 0BE650 `tickHudInstanceTargetingAndSpawns` and 0B9600 `allocateCraftAnimationStateForSlot`: delete their local
    prototypes in favour of the headers if the files still match.
  - 738F0.c: delete the unused `maxfInline` helper.
  - `rand` (04030.h, `u16`): check the definition; callers use `(s16)rand()`. Leave it if u16 is right.

## Final report (all the orchestrator sees)
Per item: DONE / SKIPPED (why) / FAILED (what broke). The final hash line, the last line of `check_all.sh`, and
the list of every file you changed. Note any draft that `try_enable_drafts` switched on.
