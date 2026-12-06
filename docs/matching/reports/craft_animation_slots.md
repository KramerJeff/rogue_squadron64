# mission_overlay/craft_animation_slots

## Port from build-check

Matched all four tier A functions: `despawnCraftAnimationSlotNpcs`, `despawnCraftAnimationSlotNpcsAndMarkStopping`,
`allocateCraftAnimationStateForSlot`, `tickCraftAnimationSlot`. Not attempted: `resolveCraftAnimationNodeHandles`
and `applyCraftAnimationKeyframePose` (tier B).

- `struct UnkCraftAnimationSlot` retyped (`unk00` craft pointer, `unk04` -> `CraftAnimList`, `npcs[2]` at 0x08,
  bytes 0x10-0x13). `freePlayerAuxBuffersIfActive` and `resetCraftAnimationStateForSlot` were adjusted and still match.
- `allocateCraftAnimationStateForSlot` uses a `static __inline__` copy of the body of
  `resetCraftAnimationStateForSlot`, which is defined later in the file.
- `tickCraftAnimationSlot`: the write-only counter `n` is needed (removing it gives score 30). The `goto despawn`
  into the timer branch is needed (structured form gives score 14). The `case 2:` label is needed (score 8 without).
- `spawnNpcChildForActivePlayerCell` is declared with its real definition from `main/debris_npcs.c`; the calls need
  `(u8)(u32)` on the third argument. It has no header: adding it to `include/main/debris_npcs.h` would remove the local
  declaration.
- Their file-level asm rodata word was not needed (ours is already a `const u32`).

## Depth pass

Both tier B functions compile to the target instructions on the first try (fork `build-check` C used as a map, with
its byte offsets turned into structs). Each one differs only in relocations, so each is left as a draft until the
orchestrator adds the reloc lines below. After a re-split, both drafts can be switched on (`try_enable_drafts.py`).

- New local structs: `CraftGlowVtx` (s16 x,y,z,w), `CraftGlowMesh` (faces at 0x08, faceCount at 0x0C),
  `CraftGlowNode` (flags 0x0C, mesh 0x20, verts 0x24), `CraftGlowParams` (36-byte table at
  `D_mission_overlay_8010B534`). `CraftAnimCamera` (`D_mission_overlay_8010CF38`) now has its full layout:
  `nodes[2]`, `nodeCount` 0x10, `quadCount` 0x11, `quadVerts[4][4]` 0x14, `restVerts[4][4]` 0x54,
  `centers[4][4]` 0xD4, `unkF4`, `unkF8`. The matched functions still match.
- Added `#include "main/192E0.h"` (vec3Cross) and `"main/math_vec_trig.h"` (vec3Dot, quatFromAxisAngleSafe,
  rotateVec3ByQuat). `findModelChildNodeByName` has no header; it is declared locally as `void *(void *, char *)`,
  like `main/resource_tracking.c`.
- `resolveCraftAnimationNodeHandles` (242 insns): score 4. The `default:` case's `nodeCount = 0` store goes through
  `%hi/%lo(D_mission_overlay_8010CF48)` in the target, which is `D_mission_overlay_8010CF38 + 0x10`.
- `applyCraftAnimationKeyframePose` (243 insns): score 2. The last store goes through
  `D_mission_overlay_8010D02C`, which is `D_mission_overlay_8010CF38 + 0xF4` (`unkF4`).

Reloc lines for `reloc_addrs.txt`:
```
rom:0x100A30 reloc:MIPS_HI16 symbol:D_mission_overlay_8010CF38 addend:+0x10
rom:0x100A38 reloc:MIPS_LO16 symbol:D_mission_overlay_8010CF38 addend:+0x10
rom:0x100A40 reloc:MIPS_HI16 symbol:D_mission_overlay_8010CF38 addend:+0x10
rom:0x100A48 reloc:MIPS_LO16 symbol:D_mission_overlay_8010CF38 addend:+0x10
rom:0x101150 reloc:MIPS_HI16 symbol:D_mission_overlay_8010CF38 addend:+0xF4
rom:0x101154 reloc:MIPS_LO16 symbol:D_mission_overlay_8010CF38 addend:+0xF4
```
The two labels are referenced only by these two functions and `asm/data/mission_overlay/craft_animation_slots.bss.s`.
