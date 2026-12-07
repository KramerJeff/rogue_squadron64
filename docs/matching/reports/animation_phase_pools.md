# src/main/animation_phase_pools.c

## Port from build-check

All 5 tier A functions matched (build-check commit b470215); the file has no `INCLUDE_ASM` left and is
`OBJECT MATCH`: `setPoolEntryPhaseAndMarkActive`, `tickTextureAnimSlots`, `registerTextureAnimSlot`,
`tickWrappingTimerAccumulatorList`, `loadAssetIntoNewSlot`.

What it took:
- Mapped their structs onto ours by offset. `struct UnkPoolEntry.unk0` is now `struct UnkPoolTexDesc *`, a local
  copy of `struct TextureDescriptor` (defined only inside `src/main/texture_loader.c`). `UnkTextureAnimSlot` now has two `u8`
  fields at 0x2/0x3 and a `u16` at 0x4.
- `getTextureAttrBySlot` must be declared as returning `s32` here (the target does `move v1,v0` and then masks).
  `main/texture_loader.h` and the definition say `u16`, so the header name is `#define`d away around the include. This is a
  matching artifact; do not change the header.
- `(u8)` cast on the result of `fillTextureDescriptorNoCopy`.
- Removed `INCLUDE_RODATA(D_main_8003AD14)`; its two trailing padding words are now `const u32 rodata_junk_55250[]`.
- `registerTextureAnimSlot`: their loop repeated `i++, s++` on three paths. A `for (; i < 8; i++, s++)` with `continue`
  also matches (with `i = 0` kept before the `s` assignment), so the file uses that.

## Legitimacy fixes

Removed the `#define` rename around `getTextureAttrBySlot`; `attr` in `registerTextureAnimSlot` is `u16`. Object match. Declarations of the shared functions called here now agree with their definitions (owning header where it can be included, else one matching local prototype); pointer arguments that no longer convert implicitly have explicit casts. Object match.
