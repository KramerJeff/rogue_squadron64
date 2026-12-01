# menu_overlay/jfif_handling

## Legitimacy fixes

Wrong or implicit shared declarations replaced by the owning header or a matching prototype (pointer arguments cast). Object match.

## Depth pass

### buildDebrisMeshFromCells (923 insns): new draft, score 88

The JPEG output stage: decode more MCU rows when the tile runs past the decoded band (zmemcpy of the kept rows,
`rebuildDebrisCellGeometry` loop), pick the range tables (`range54` for mode 2, `range50` for mode 3, plus the
`adjust[]` offsets), then convert one `widthAlign x heightAlign` tile into `dst`: mode 4 packs 4-bit grey, mode 5
8-bit grey, mode 2 RGBA5551 (flag 8 = point-sampled chroma, flag 0x10 = 10/3/3 averaged chroma, flag 0x80 =
scaled by `height/scaleDivH`, `width/scaleDivW`), everything else 3-byte RGB with the 8/0x10 choice made per pixel.
No fork lead (INCLUDE_ASM there too). Arguments are `(JfifState *s, u8 *dst)`; callers in `1197D0` pass `void *`.

Draft state: same instruction count (923), same frame (0x48, `dst` lives in its home slot 0x4C, spill reg s6 with
slots 0x10/0x18 like the target), every block in the right order. What is left is register allocation:

- The six address temporaries of the averaging blocks get different local-alloc registers (target b0=v1 q0=a0
  b1=t0 q1=t1; mine b0=a0 q0=t1 b1=v1 q1=t0). Because q0 is computed before `p += dx`, it conflicts with `dx`, so
  `dx` (one function-level pseudo) takes t0 where the target has t1, in all three dither blocks. The same pattern
  in the generic branch leaves `cb`/`cr` in a2/t1 instead of t0/v1. Tried without change: pointer temps vs
  `cbp[p]` index loads (with and without u8 temps), all 70 interleavings of the cb/cr statements, all 720
  declaration orders of the u8 temps, block-local vs function-level `cb`/`cr`, `dx`/`dy`/`p`/`y` block-local.
- The generic preheader has `andi s8,s1` before `andi s4,s7` (target: hs first), a side effect of the tie-break
  below.

What decided the structure (in the order found):
- `cb`/`cr` in the point-sampled branches are single-assignment block temporaries (`u32 cb2 = ...`); as
  function-level variables (multi-set) the scheduler orders the Y/Cb/Cr loads differently.
- Averaging: separate statements (`cb = v0 * 10; cb += v1 * 3; ...`), `u32` so the `>> 4` is `srl`; a single
  expression folds `b1*3 + b2*3` into `(b1+b2)*3`. The six bytes go through `u8` locals: that adds RTL insns at
  loop time and pushes the 0x10 non-scaled inner loop over loop.c's hoisting threshold (between 113 and 117 real
  insns here), so the `hs` zero-extension is not hoisted there, as in the target.
- In the generic branch the Cb sum is accumulated in `cr` (`cr = b0*10; ...; cb = cr >> 4; cr = q0*10; ...;
  cr >>= 4;`). A separate temporary gives one more instruction; accumulating `cb` in place gives the wrong order.
- Dither: `if (c != 0 && c != max - 1) d = (c & 1) ? 1 : -1; else d = 0;` everywhere except `dx` in the scaled
  0x10 branch, which is `dx = 0; if (...) dx = ...;` (the other form gives a `beql`).
- 0x10 non-scaled: `y` before `p` (preheader multiply order); 0x10 scaled: `p` before `y`.
- `hs` vs the hoisted `(row >> vs) * w1` of the 0x10 non-scaled branch tie exactly in global-alloc priority
  (30/297 = 10/99). Swapping the operand order of one index expression (`(row >> vs) * w1 + (col >> hs)` in the
  generic point-sampled arm) lengthens `hs`'s life by one insn and breaks the tie the target's way: 122 -> 88.
  Every other way of adding one insn of `hs` lifetime changed the code.
- Permuter: one 15-minute run (-j 2) from score 88; nothing better than the base.
