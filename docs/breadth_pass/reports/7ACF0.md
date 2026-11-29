# main/7ACF0

## Port from build-check

Matched `sampleRgbBoxFilter2x2AtSubpixel` (92) and `downscaleImageHalfResBoxFilter` (387); their C matched as written.

- Cleanups that kept the match: removed two unused float locals, a redundant prototype, and a `void *` parameter that was copied into a `u8 *` local.
- `INCLUDE_RODATA` for `D_main_8003D4F4` is gone (the compiler emits the 1.0f); its two padding words are `const u32 rodata_pad_7ACF0[]`.
- Local type: `HalfImg` (data at 0x00, width/height at 0x28/0x2A, format at 0x2E). `main/56F50.c` declares the function as `void (struct texture_entry *)`; the definition returns s32.
- Matching artifact: in `downscaleImageHalfResBoxFilter`, `x`/`xi` and `y`/`yi` are separate counters, `ystep` is an `s32`, and `x`/`y` are stepped with truncation to integer (defined behaviour).
