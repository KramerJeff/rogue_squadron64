# mission_overlay/npc_phased_destruction

## Port from build-check

- Matched: `runDestructionPhaseSequence` (295), `tickCraftWithPhasedDestruction` (746). Only `fake_func_800E9AD8` stays asm.
- Their file-level asm was only the trailing rodata padding word; here it is `const u32 D_mission_overlay_800A86CC = 0x14610004`.
- `FABSF` became `fabsfAsm` (the allowed volatile form matches). `a`/`b` need `a = fabsfAsm(x); a += k;`; the third random value is written inline in the call.
- Cases 2, 3, 4 of the first switch need three identical bodies: merged labels give a compare chain instead of the 5-entry jump table.
- A `goto` into the switch in their C was replaced by a repeated destroy-and-return; still matches.
- Local types: `PhasedCraft`, `PhasedDatItem`, `PhasedCurveParams`, `PhasedCurveCtx`, `PhasedNpc`, `PhasedHitMessage`, `PhasedScriptMessage`, plus local prototypes.
- Header fix: `isNpcWithinActiveReferenceRange` (include/main/dat_file_loading.h) returns a value that this file tests; it should be `s32`.

## Legitimacy fixes

Script message and template fields that carry floats are typed `f32` (unions where a word is also read as `s32`). Declarations of the shared functions called here now agree with their definitions (owning header where it can be included, else one matching local prototype); pointer arguments that no longer convert implicitly have explicit casts. Object match.

Wrong or implicit shared declarations replaced by the owning header or a matching prototype (pointer arguments cast). Object match.
