## Port from build-check

Source: `MikeSemicolonD/rogue_squadron64`, branch `build-check`, commit b470215. gcc 2.7.2 -O2 (unchanged).

Matched (all four tier A): `parseSndFiles`, `unloadLastSndFileGroup`, `playSongByIdLockCtl`, `playSongById`.

- `parseSndFiles` matched first time once the existing functions `registerSndSampleTable`, `bindMacroIdsToSoundGroup`,
  `registerSndMacroTable`, `registerSndCurveTable` and `applySndMidiSetupRecords` were marked non-static `inline`
  (their out-of-line copies still match). Only the first table walk needs a new `static inline`. Their duplicate
  helper copies were not needed.
- `unloadLastSndFileGroup`: `releaseSndMidiSetupRecords` is also `inline`; the five other walks are `static inline`.
- `D_main_bss_80152A10` is now `s16` (the target loads it with `lh`).
- `playSongById` is just `playSongByIdLockCtl(..., 0)`, with the latter marked `inline`. This replaces their
  duplicated body.
- `D_main_bss_801529D0` is declared as an array of a one-member struct `SndGroupSlot`. This gives the target's
  `lui at; addu at,at,off` indexing; a plain `u8 *[]` is strength-reduced to a pointer. Their `o = i * 4` byte
  arithmetic was not needed.
- `playSongByIdLockCtl`: the local `u32 wanted = id` inside the loop is needed to hoist the `andi` of `id`.
  Defined behaviour.

Local prototypes: `startSongSequence`, `factor5MutexAcquire`/`Release`, the `factor5*InsertEntry`/`Remove*` calls.
`gMusyXActiveFlag` comes from `main/musyx_synth.h`.
