# mission_overlay/object_orientation_steering

## Depth pass

`stepObjectOrientationTowardTarget` (956 instructions, the file's only function): **MATCHED**, file `OBJECT MATCH`.
No fork lead (the fork has it as `INCLUDE_ASM`); written from the `.s` and the m2c draft.

Compiler: the default gcc 2.8.1 -O2. `--try-compilers` on the score-16 draft: every gcc281 setting scored 16
(-O3 and -ffast-math change nothing), `-fno-delayed-branch` 227, all gcc272 settings 585 or worse. No Makefile pin.

What the function does: it moves the craft by `velocity * dt` in up to five steps. Each step copies the craft's
0x30-byte frame (`posX` to `unk030`) into `probes[0]` and fills `probes[1..5]` from the mesh's `zt`/`zb`/`zl`/`zr`/`zf`
hardpoints (`computeAttachPointTransform`; the name table `D_mission_overlay_8010B4F0` is in this file's `.data`, still
assembly, and points at the five string `INCLUDE_RODATA` lines, which therefore stay). It probes each point against
the NPCs of the slot chains in `D_mission_overlay_8010B4EC` and then the terrain, keeps the nearest hit (by
`SegmentSphereHit.t`) and turns away from it by `idx` (yaw for 3/4, pitch for 1/2, a slide/snap test on the surface
normal for 0/5). Afterwards it clamps to the terrain height and sends a damage message (5) to the NPC it hit.

Local types (in the `.c`): `ProbeFrame` (0x30), `ProbeHit` (0x2C: type, idx, npc, `SegmentSphereHit`), the 0xB query
message, the type-6 owner message and the type-5 damage message (same shape as `SprayHitMsg` in `npc_cues_emitters`). Local
externs: `D_main_bss_80138D1C` (only `unk4` used), `D_main_bss_8013800C` (0x2A0 stride), and prototypes for
`sampleTerrainAtNpcPosition` / `wrapAngleToCyclicRange` (as in `effect_objects`).

What moved the score (first compile 425):
- 425 -> 136: the five-step outer loop is a `goto` loop. As `do { } while (++iter < 5)`, loop.c hoisted `0.0f` and a
  stack address into saved registers (frame 8 bytes too big, every zero compare off).
- 136 -> 113: the offset cases are `off[0] = off[2] = 0.0f; off[1] = K;` (chained zero), not three plain stores, which
  gave `sw zero` instead of `mtc1` + `swc1` and the wrong cross-jumped tail.
- 113 -> 104: no shared `a` variable for `dt * 180.0f` across the cases. Writing the expression twice per case
  keeps the value local to its block, so local-alloc ties the literal load and the product into `$f20`.
- 104 -> 90: separate pointers for each `&hits[best]` use (case 0/5, the final message block). One shared `rec`
  became a global pseudo in `s3`.
- 90 -> 16: `fabsfAsm` for `fabsf(side)`: the target computes `abs.s` into a new register before loading `15.0f`,
  which also put the 57.29 constant in `$f20` and `ang` in `$f26`. The float-to-u16 trunc temporary then lands in
  `$f28` as in the target, which fixed the frame size. Added the two garbage rodata words after the 2^31 literal.
- 16 -> 0: in the snap block, `hits[best].field` written out each time instead of a pointer local (the address is
  CSE'd into `v1` as in the target), and the nearest-hit test written `hits[best].hit.t > hits[j].hit.t` (the other
  operand order swaps `$f0`/`$f2`).

Other details: the NPC search is a `static inline` with its own `it` and query locals (their freed slots are
reused by the type-6 message at `sp+0x468`). The 1/2/steep paths that `goto snap` read `ang` without setting it
(uninitialised `$f26` in the original too). The `ret = 2` slide path jumps over the terrain clamp with `goto done`.
