# src/menu_overlay/format_text_elements.c

Final: `29 matched in C, 2 still asm, 0 not matching` / `OBJECT MATCH` (default gcc 2.8.1 -O2).
The 2 asm entries are `fake_func_800B47C4` (padding, left alone) and `updateTextOverlayLookupEntry` (draft).

## Matched this pass (9)
enqueueFormatMessage (45), createHudSpritePair (75), rasterizeFormatMessageGlyphs (82),
buildScaledFormatTextElement (93), layoutHudSpriteScreenRect (107), tickFormatMessageWorker (117),
allocTextRenderTarget (215, the old `#if 0` draft), buildFormatMessageGlyphBuffer (282),
loadNamedTextureDescriptor (361).

## Draft
- updateTextOverlayLookupEntry, score 29. The instructions are the same set, but the scheduling and registers differ: the target
  stores D_860/D_85C early, loads the 30.0f literal before 0.5f (so the .rodata literal order is swapped), and uses a1/a3 where
  mine uses t1/a1. The output did not change at all when I reordered the statements, used a local for D_864,
  used chained assignment, wrote the stores through volatile casts, or moved the body into a static inline helper.
  Its float literals live inside its own .s (INCLUDE_ASM brings them), so the draft compiles cleanly when enabled.

## Rodata changes
- Deleted the INCLUDE_RODATA lines for D_800A5C20 ("backdrop/%s"), D_800A5C2C ("P____"), D_800A5C34 ("Q_____"),
  D_800A5C58, strMenuP and D_800A5C7C. These are now compiler literals. gcc shares the identical "P____" literal
  between buildFormatMessageGlyphBuffer, loadNamedTextureDescriptor and the texture_entry template of allocTextRenderTarget,
  and that sharing is exactly what the original did (the template at 5C7C points at 5C2C). This only matched once all three
  functions were in C, because loadNamedTextureDescriptor's asm referenced the strings by symbol.
- Kept INCLUDE_RODATA for D_800A5C40 ("%03ld"); it is used through `extern char D_menu_overlay_800A5C40[]`. Kept strMenuAlpha.
- Replaced `INCLUDE_RODATA D_menu_overlay_800A5DC0` (at the end of the file) with the literal 0.5f in layoutHudSpriteScreenRect,
  plus `const u32 rodata_junk_1197D0[] = {0x4602003E, 0, 0x45000003};` for the 3 trailing junk words.

## Local declarations added and changed (all in the .c)
- Structs: FormatMsgReq (0x60 message), FormatMsgReply (0x18), FormatGlyphImage (u16 at 0x3C/0x3E = decoded width/height),
  JfifLoadParams (0x30, the second arg of loadJfifAsset), HudSpritePair (unk8 is a `struct ui_element *`, unk10/unk12 are u16),
  TextOverlayDims (used by the draft).
- UnkFormatGlyphs now has fields: char unk0[8], char unk8[8], s32 unk10, material_entry mat, texture_entry tex,
  FormatGlyphImage *unk6C, void *unk70. UnkFormatMessage gained unk8, unkC and unk14. It is really some_texture_context.
- Prototypes: buildFormatMessageGlyphBuffer(struct some_texture_context *, UnkFormatGlyphs *, char *, OSId);
  loadJfifAsset(char *, JfifLoadParams *, u8 *, OSId) returning FormatGlyphImage *; sprintf, buildDebrisMeshFromCells, zmemcpy,
  freeJfifDecodeState.

## Wrong header declarations (worked around locally)
- `findMatchingTextureRecursive` returns u16, but include/main/texture_loader.h says void. I used the
  `#define findMatchingTextureRecursive findMatchingTextureRecursive_hdr` workaround around the include, which src/main/texture_loader.c also uses.
- `spawnProjectileObject(u16,u16,u16,u32)`: buildScaledFormatTextElement only matches if it calls through an
  `(s32,s32,s32,u32)` cast (no andi on the arguments) and takes `s32 arg1`.
- `createHudSpritePair` really is `(void*, HudSpritePair*, s32, s32, s32, f32, u8)`. spawnHudReticleAtMeshBounds keeps its old
  all-s32 call through a cast function pointer type.
- `layoutHudSpriteScreenRect` has a 4th argument, an f32 in a3. positionHudSpriteOffset passes a3 through untouched, so it calls
  through a 3-arg cast.

## Reusable tricks
- `x = (cond) ? f(...) : g(*p, ...)` instead of if/else fixed an argument evaluation order (lhu a0 before addiu a2) in two functions.
- gcc's builtin `strcpy(dst, "lit")` turns into an inline lw/lh/lb block copy from the string literal.
- `if (c) v = call(); else v = 0;` gave the target's `move v0,zero` delay-slot layout, where `v = 0; if (c) v = call();` did not.
- `offs = a; offs += b; offs *= c; offs >>= 1;` kept a single pseudo (in-place mflo/srl), where `offs = (offs*c)>>1` did not.
- Reusing `s32 fmt` with `(u16)fmt == 2` reproduced the target's late `andi 0xffff`.
- Ordering the stores to the stack params struct (format, unkC, flags) fixed the register choice at the top of buildFormatMessageGlyphBuffer.
