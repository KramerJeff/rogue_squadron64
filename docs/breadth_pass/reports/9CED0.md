# main/9CED0

## Port from build-check

All three tier A functions match exactly with `check_func.py --cc 272` (gcc 2.7.2 -O2, `OBJECT MATCH`), and none match
under the current setting (gcc 2.8.1 -O2), so they are left as drafts: `computeVoicePanCoefficients` score 48,
`updateVoiceChannelParams` 24, `updateVoiceChannelParamsLarge` 244. Under 2.8.1 the epilogue puts `addiu sp` in the
`jr` delay slot, where the target has `addiu sp; jr ra; nop`. No function in this file was in C before, so adding
`build/src/main/9CED0.s: N64CC = $(GCC272SN0001)` to the Makefile does not risk any existing match. After pinning,
enable all three drafts together (replace each `INCLUDE_ASM` plus `#if 0` wrapper with the draft); this was checked
and gives `OBJECT MATCH`. `decodeAndFillVoiceBlock` (still asm) has not been tested against either compiler.

- One difference from build-check: no duplicate `static inline` helper. `updateVoiceChannelParams` is a non-static
  `inline` that `updateVoiceChannelParamsLarge` inlines. Its pointer increments must be in the `for` header.
- `Nc[j] = (p = c + j * 7)[5] >> 1;` is needed: a separate `p = ...;` statement scores 2 under 2.7.2.
- The code is a GSM 06.10 style frame unpack (LARc, Nc, bc, Mc, xmaxc, xmc).
- Local types added: `VoicePanBlock`, `VoicePanState`.
