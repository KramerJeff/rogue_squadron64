# src/menu_overlay/intro_crawl_handling.c

## Port from build-check

All 4 tier A functions matched (build-check commit b470215), `OBJECT MATCH`: `initModelViewer`,
`selectPostCrawlCraft`, `updateModelViewerAudioSource`, `runModelViewerSoundDemo`.
Still asm and not attempted: `loadModelViewerModels` (tier B, aliases), `buildModelViewerTextPage` and
`runModelViewerLoop` (tier D). `tickMultiPartVoiceLine`, which the hand-off lists here, belongs to `132FA0.c`.

Notes:
- `runModelViewerSoundDemo` and `updateModelViewerAudioSource` share a `static inline` copy of
  `setModelViewerObjectTransform` (the out-of-line one comes later in the file).
- `selectPostCrawlCraft`: the six strings that the `.data` tables also reference stay as `INCLUDE_RODATA` + `extern`;
  the other strings are literals and the `switch` emits the jump table. It reads `D_main_bss_80130B41`
  (`gGameSettings.vehicleId`); writing it as the struct field gives the same code but a differently named relocation
  (score 2 in `check_func.py`). The old `#ifdef NONMATCHING_DATA` version is gone.
- `runModelViewerSoundDemo` starts with `m = NULL` and reads through `m` after the loop. It would read a null
  pointer only if `gPostIntroCrawlNumCraft[craft]` were 0. `v1`-`v3` are `f32[4]` with three elements used, and
  `v2` is passed twice to `register3DAudioListenerNode`.
- Local types added: `UnkModelViewerView`, `UnkModelViewerSndCfg`; `UnkModelViewerCraft` (stride 0x90) now has the
  audio node at 0x8, volume byte at 0x4C and positions at 0x50 / 0x68.
- Header declarations that are wrong: `main/84830.h` has `void syncMusyXIfActive(void)`, but the caller here passes
  a config pointer; `main/47220.h` has `loadDatFile(s32)` where callers pass a string. Neither is included here.

## Legitimacy fixes

`runModelViewerSoundDemo` is back to INCLUDE_ASM. The target sets `m = 0` in the delay slot of the `beqz` at 800CAEC4 and reads through it at 800CB23C when the craft count is 0 (the table holds 3,4,4,4, so valid input does not reach it). The draft returns instead; score 3, the added test. Six forms tried.

Wrong or implicit shared declarations replaced by the owning header or a matching prototype (pointer arguments cast). Object match.
