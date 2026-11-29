# Code audit: open issues

C in this repo that compiles to the original ROM but breaks C rules: it can behave differently under another compiler,
optimisation level or architecture, or it carries a bug from the original game. This file is a work list for
developers and agents.

**State checked:** commit `1666558` (2026-11-29). Line numbers are from that commit and will drift; search by function
name. The matching ROM proves none of these is safe.

**Source:** a read-only audit run during the tier A port pass, redone against the commit above. The compiler warnings,
static analyzer and declaration comparison were rerun, and the entries in sections 1 to 3 were then checked by reading
the code (or the assembly, where stated). Nothing here has been observed or tested in the running game.

## How to work on an item

Read [`CLAUDE.md`](../../CLAUDE.md) first. The project owner's rule for this work: **legitimate code is more important
than a match, and the ROM must still match.** In order of preference:

1. Write correct C that still matches (real types and fields, the real containing symbol, a union, a fixed prototype).
2. If the only remaining difference is relocation names, keep the correct C and add `reloc_addrs.txt` entries.
3. If no legitimate form matches, restore `INCLUDE_ASM` and keep the corrected C below it as a `NON_MATCHING` draft.
   This is likely wherever the original game has the bug. Say in a comment what behaviour you chose.

Finish with `python3 tools/check_func.py <file.c>` ending in `OBJECT MATCH`. After a header change, run the full
build, hash check and `bash tools/check_all.sh`. Do not rename functions or globals. Delete an item here when it is
done.

**Status words used below**

| Word | Meaning |
|---|---|
| **Confirmed** | The rule break is visible in the current code. This does not say the game ever triggers it. |
| **Possible** | A tool reported it, or it depends on data or callers that were not traced. Investigate first. |

## 1. Unset values (highest priority)

| ID | Where | Problem | Can the game reach it? |
|---|---|---|---|
| U1 | `spawnMultiEventNpcWrapper`, `src/main/700B0.c:1163` | Never sets `tmpl.unk04`. `multiEventTemplateNpcHandler` (asm) reads it (`lbu 0x4($s3)` at `0x80070244`) and stores it at its data `+0xB`. | **Yes, whenever this wrapper spawns** (message 1). What `data+0xB` affects was not traced. The sibling `spawnNpcChildForActivePlayerCell` does set it. |
| U2 | `spawnNamedTexturedEmitterNpc`, `src/main/7CEA0.c:683-715`, and `npcVortexUpdate`, `:2155` | `v.src` is set only when `D_main_bss_80130B39 != 0`, but message 1 always copies it: `s->unk9C = v->src`. | **Yes, when that flag is 0.** Whether `unk9C` is then used was not traced. |
| U3 | `computeNamedAttachPointTransform`, `src/main/56F50.c:986` | With `name == NULL`, `goto found` skips the loop that initialises `i`. Later `i++` and `buf[i & 1]` read it. The index stays in range, but the read is unset. | **Yes**, if the matrix chain loop runs. `spawnChildNpcWithTransform` calls it with a NULL name. |
| U4 | `src/main/98960.c:754-803` | `mix[]` is filled only if `node->unk8 & 0x20001`. `mix[0]` is read afterwards on paths that do not require those bits (`:788`, `:802`). | Possible: depends on which flag combinations occur. |
| U5 | `tryPlaySpatialSoundWithGates`, `src/mission_overlay/0AEFF0.c:1125` | `scale` is set by a `switch` on `unk0B4` that covers 0 to 8 only, then used at `:1171-1179`. | Possible: only for a value above 8. |
| U6 | `decodeRdpFormatFlags` and `decodeRdpSizeFlags`, `src/main/1EE30.c` (about `:200-316`) | `ret` is unset for a format or size the `switch` does not list, then flag bits are OR-ed into it and it is returned. | Possible: only for unlisted values. |
| U7 | `src/main/67690.c:476-478` | `getVoicePlaybackProgressByKey` (`9BB60.c:377`) returns early without writing `*out`; the caller then uses `total`. | Possible: the caller first checks that the speech slot is active. |
| U8 | `src/main/9BB60.c:697` | `if (w \|\| avail)` reads two locals that can be unset. Both branches return `n`. | **Already fixed on `origin/master`** by commit `6752ab0` (not on the audited branch). Merge it; do not redo it. |

## 2. Reads and writes outside an object

| ID | Where | Problem | Notes |
|---|---|---|---|
| B1 | `src/main/56F50.c:834-835` and `:881-882` | `for (; lod < 4; lod++)` reads `meshdef1_prelude_offsets[lod + 1]`; the array has 4 elements (`include/hob.h`), so `lod == 3` reads index 4, which is `unknown_offsets[0]`. | **Confirmed.** Reached when elements 1 to 3 are non-null and the first three distance checks fail. |
| B2 | `loadAccountDataIntoStruct`, `src/main/6E500.c:504` | `rs_strcpy` copies from `gGameSettings.name`, which is `char[3]` with no terminator, into `acc->name[4]`. It reads into the following fields and stops at the first zero byte, so it can also write past `name`. | **Confirmed.** Overflows the destination if none of the first four source bytes is zero. |
| B3 | `updateHudHealthIndicator`, `src/mission_overlay/0C0390.c:76` and `:90-92` | `var_a1 = &advancedShieldColors` (one struct, not an array), then `var_a1[1]` is read. | **Confirmed** on the advanced shield path. Declare the real array size. |
| B4 | `src/menu_overlay/115E00.c:750-754` | `pbase = positions - 4` points before the array; `pbase[i]` then indexes back in. | **Confirmed.** Likely fix: index `positions[i - 4]`, then rematch. |
| B5 | `src/cinematic_overlay/1381D0.c:729` and `:1145` | `unk00[0x1F]` on `char unk00[28]` reads a byte of the next field, `flags`. | **Confirmed.** Use `flags` (`include/cinematic_overlay/1381D0.h`). |
| B6 | `FACE_VTXBUF`, `src/main/08510.c:391-394` | An `__asm__` symbol alias plus `[-1]` reaches the variable that precedes `D_main_bss_8011A450`. | **Confirmed.** Needs the real preceding symbol or a struct covering both. |
| B7 | `spawnNpcFormationWithRandomOrientation`, `src/main/40F10.c:331-335` | `arg1` is `&s->f150` (one `f32`) but `[1]` and `[2]` are read. Only the `[0]` read is NULL-checked. | **Confirmed** overrun into `f154` and `f158`. The NULL gap is unreachable: the only caller passes a non-null pointer. Use a 3-element array. |
| B8 | `src/main/1A410.c` (about `:450-710`) | Pointer arithmetic from one global into its neighbours, including `vs += 10` from a single object. | **Confirmed** at `:452-456`; the analyzer reports similar accesses at `:507`, `:559`, `:581`, `:676`, `:706`. Needs one struct for the block. |
| B9 | `src/mission_overlay/0AEFF0.c:212-224` | `pos = &arg0->posX; pos[2]` reaches `posZ` through the `posX` field. | **Confirmed.** Declare the position as an array or vector. This pattern probably occurs elsewhere. |

## 3. Calls and expressions that are undefined

| ID | Where | Problem | Status |
|---|---|---|---|
| C1 | `positionHudSpriteOffset`, `src/menu_overlay/1197D0.c:832-836` | Declares 3 parameters and calls the 4-parameter `layoutHudSpriteScreenRect` through a 3-parameter cast. The `f32` it needs is passed on only because `$a3` survives: both callers in `menuControllerInput` (asm) load `$a3` before the call (`0x800B5DFC`, `0x800B7C2C`). | **Confirmed.** Add the `f32` parameter and forward it. |
| C2 | `src/menu_overlay/1197D0.c:822-828` | Calls `createHudSpritePair` through a cast whose 6th parameter is `s32`; the definition takes `f32`. | **Confirmed.** |
| C3 | `spawnMinimalRandomNpc` (`738F0.c:676`, defined `61290.c:301`), `spawnStubMarkerNpc` (`738F0.c:678`, defined `6C310.c:587`), `broadcastSceneEventWithPayload` (`0FAE50.c:902`, defined `0C0390.c:288`), `setPoolEntryPhase` (`0E0790.c:395`, defined `55250.c:144`) | One side says `f32`, the other `s32`. Values arrive only because this ABI passes these arguments in integer registers. `0FAE50.c:911` passes `2.0f` to an `s32` parameter. | **Confirmed.** Read the target to decide each real type, then fix both sides. These are old code, never fixed. |
| C4 | `src/main/94F50.c:130`, `:341`, `:678` | One expression assigns `ent` and reads `ent[2]`, `ent[3]` with no order between them. | **Confirmed.** |
| C5 | `src/mission_overlay/0AEFF0.c:1286` | `D_mission_overlay_8010B780[var_v1] = var_v1 = 0;` changes and uses `var_v1` unordered (the comment calls it "Permuter magic"). | **Confirmed.** Check which element the target writes. |
| C6 | `src/menu_overlay/jfif_handling.c:784` | `-1 << t` shifts a negative number. | **Confirmed.** |
| C7 | `audioSeqMallocZero`, `src/main/84830.c:81` | Takes a pointer and passes it to `rs_malloc` as the size, then drops the result. | **Confirmed** type error. No caller was found by name; intent unknown. |
| C8 | `playerCraftUpdateFunctions`, `src/mission_overlay/0FAE50.c:799-845` | Declared as a table of `void (*)(void)` and cast to `npc_update` when used. | **Confirmed.** Give the table its real element type. |
| C9 | `soundMacroOpGosubLoopCounterFiftyFour` and `...Thirty`, `src/main/84830.c:2165-2186` | The `arg0 == NULL` branch dereferences `arg0`. A comment calls it a matching trick. | **Confirmed.** Reached only for a NULL voice. |
| C10 | `src/main/738F0.c:1021-1027` | `if (vis == NULL) vis = NULL;`, then `vis` is dereferenced. | **Confirmed.** Reached only for a NULL message. |
| C11 | `const rodata_pad_4D900[]`, `src/main/4D900.c:968` | No type specifier (implicit `int`), which current C standards reject. | **Confirmed.** Write `const u32`. |
| C12 | `acquireNpcTargetsInAimCone` | Defined with `struct UnkAimCone *` (`0F09E0.c:504`); callers declare `TrailAimQuery *` (`5FA70.c:122`) and `struct AtStAimCone *` (`0CFB20.c:659`). | **Confirmed.** Share one type. |
| C13 | `computeTurnVectorTowardTarget` (`0CFB20.c:662` and `:711`) | Declared and called with 3 arguments; defined with 4. The definition never uses the 4th. | **Confirmed.** |

## 4. Original game bugs, already moved to assembly

These eight were ported, then returned to `INCLUDE_ASM` because no legitimate C matched. The ROM keeps the original
behaviour. Each has a corrected draft next to it and a note in its file's report under
[`docs/breadth_pass/reports/`](../breadth_pass/reports/). The open work is finding legitimate C that matches. **A
draft that picks a replacement value or behaviour is a choice, not a proven fix.**

| Function | File | Draft score | Original problem and reach |
|---|---|---:|---|
| `freeTextureDataSlot` | `src/main/1EE30.c` | 87 | Reads the palette format one entry past a table. **Normal path.** |
| `emitEffectParticlesAlongPath` | `src/mission_overlay/0ADF80.c` | 8 | Unset index. The only caller passes values that avoid it. |
| `runModelViewerSoundDemo` | `src/menu_overlay/intro_crawl_handling.c` | 3 | NULL read if a craft count is 0. The counts are 3, 4, 4, 4. |
| `downscaleImageHalfResBoxFilter` | `src/main/7ACF0.c` | 1 | Stores unset width and height if `fmt & 0x8000`. Asset data not checked. |
| `spawnInheritedNpcVariantA` | `src/main/3F160.c` | 3 | Sends unset message fields that the receiver reads. |
| `spawnInheritedNpcVariantB` | `src/main/3F160.c` | 4 | Same. |
| `spawnInheritedNpcVariantC` | `src/main/3F160.c` | 17 | Ignores a failed attach point lookup. Asset data not checked. |
| `heavyAttachedAudioEmitterNpcHandler` | `src/main/7B470.c` | 99 | Passes three unset matrix values on. The draft uses zeros; intent unknown. |

## 5. Needs investigation

All **Possible**.

| ID | Where | What to find out |
|---|---|---|
| P1 | `dispatchSlotAction5IfActive`, `src/mission_overlay/0F0980.c:21` | The message leaves `pad2` and `padC[4]` unset. Check whether any receiver of message 5 reads offsets 2 or 0xC to 0xF. |
| P2 | `src/main/07800.c` (`:72`, `:85`, `:100`, `:116`, `:131`, and later) | Thread list searches dereference the result without a NULL check. Can an unknown thread id arrive? |
| P3 | `src/main/08510.c:340-350` | The display list patch loop continues while either list is non-null, then dereferences the one named by the data. |
| P4 | `src/main/08510.c:2132-2137` | The result of `allocateDisplayListBuffer` is used without a NULL check. |
| P5 | `src/main/67690.c:186` and `:356` | `D_main_800A05C8[mode]`, `voiceIdtoTextIdMap[slot->clip]` and `D_main_80139B80[D_main_80139C73 - 1]` have no bounds check here. Trace the callers. |
| P6 | `src/cinematic_overlay/1381D0.c:862`, `:956`, `:2780` | Analyzer: possible NULL dereference in the list helpers, and a vector read through the `.x` field of `D_cinematic_overlay_800B0940`. |
| P7 | `src/main/42AF0.c:227` | Analyzer: a flat walk past the end of `D_main_bss_80130C10[5]`. |
| P8 | Stack structs sent through `slotDispatcherIter` and `spawnNpcOfType` | **The largest gap.** Most handlers were not read to see which message fields they use. U1 and U2 are this kind of bug, so there may be more. |

## 6. Declarations that disagree with definitions

Calling a function through a declaration that does not match its definition is undefined, even when it happens to
work. The comparison at this commit found the groups below. Counts and every site are in the
generated list.

- **High class:** return type, parameter count or value class differs. Listed in full in
  [`declaration_mismatches.md`](declaration_mismatches.md).
- **Low class:** pointer type, pointer against 32-bit integer, signedness, narrow width, or an empty `()` list. Also
  listed there.
- **Globals** declared with different types in different files. Also listed there. Check `D_main_bss_80137F3C`
  (`u16` against `u32`: on this big-endian CPU the `u16` view reads the **upper** half),
  `D_main_bss_80139574` and `D_main_bss_80139900` (scalar or `u8` array against `u16` array) and
  `D_mission_overlay_8010BEA8` (`f32` against `s32`) first.

Suggested order:

1. C3 above (`f32` against `s32`).
2. A caller declares a **narrower or different result** than the definition returns, for example `u8` for `s32`
   (`validateActorTargetLOS`, `isPendingChildNpcActive`, `computeActorAnchorDeltaAfterLOS`) or `s16` for `u16`
   (`rand`, `getObjectNpcTypeId`). Check that the values fit.
3. A caller declares a result where the definition is `void` (`buildRotationMatrixSlot2`, `0D8450.c:450`; its calls
   there ignore the result).
4. Declared `void` but the definition returns a value, and extra or missing parameters.
5. The low class, one symbol at a time, preferably by moving each prototype into an owning header.

## 7. Portability to current compilers

These do not affect the SN compiler that builds the ROM.

- Clang 18 reports **errors** (mostly integer and pointer conversions without a cast) in 20 files. Most are in
  `56F50.c`, `08510.c` and `0C7EB0.c`; the rest are in `01850`, `02420`, `033C0`, `04080`, `06170`, `24D30`, `40F10`,
  `55AF0`, `562A0`, `64EA0`, `6E500`, `84830`, `0C84A0`, `0F09E0`, `0FAE50`, `infblock` and `inflate`.
- Many calls have **no declaration in scope** (`-Wimplicit-function-declaration`), among them the zlib internals,
  most of the teardown calls in `0FAE50.c`, and `rs_strncmp`, `rs_strncpy`, `rs_memset` and `rand` in several files.
  Add the owning header.
- Raw offset access through `u8 *` casts, type punning between struct views, and assumptions of 32-bit pointers and
  big-endian layout are used throughout. They were not audited and are outside this list.

## 8. Checked and judged not a problem

Recorded so they are not reported again. The tool warns, but the code is safe as written (judged by reading it).

| Where | Why |
|---|---|
| `src/main/08510.c:1552`, `:1567` (`lut`) | `last` starts at `0xFFFF`, so the first flagged material sets `lut`. It would stay unset only for `matIdx == 0xFFFF`. |
| `src/main/56F50.c:201` (`slash`) and `:339` (`orig`) | Each is used only under the same condition that set it. |
| `src/main/1D000.c:163` (`p`) | The loop that sets it always runs 3 times. |
| `src/main/1D000.c:55` (`x`) | Judged a false positive in the first audit; not rechecked. |
| `src/mission_overlay/0C4DB0.c:566` (`bestDist`) | `best < 0 \|\|` short-circuits until it is set. |
| `src/menu_overlay/jfif_handling.c:544`, `:595` | `ncomps` is limited to 1 or 3, the array size. |
| `src/main/42AF0.c:607` | The index is guarded by `lod > 0`. |
| `src/main/5AD20.c:286`, `src/main/5FA70.c:202`, `11B970.c` `sp10` | Judged false positives in the first audit; not rechecked. |

The first audit also dismissed the unset `mm[9..11]` values in `heavyAttachedAudioEmitterNpcHandler`. **That was
wrong**; see section 4.

## 9. Fixed since the first audit

Do not reopen these: results used from `dealDamageToNpc` and `isNpcWithinActiveReferenceRange` while declared
`void`; `syncMusyXIfActive` argument forwarding; the `float`/`int` prototype group found in the ported code, including
the swapped arguments of `applyToObjectSubstructByFlag`; indexing before `D_main_bss_80137DBC` (now `gPlayers`);
`TrailAimQuery.hits` sized for 32; the `normalize_vector` return type; duplicated include guards in five headers; and the
missing declarations named in that audit (others remain, see section 7).

## 10. Coverage and how to rerun

**Not covered**

- The static analyzer did not run on `src/main/04080.c`, `src/main/6E500.c` or `src/mission_overlay/0FAE50.c`.
- Only active C was checked. `NON_MATCHING` drafts and code still in assembly were not.
- Most callees that receive stack structs or buffers, array bounds with run-time indices, general aliasing, and
  NULL dereferences that cross files.
- No GCC `-Wmaybe-uninitialized` pass, no sanitizers, no run in an emulator.

**To rerun** (in WSL, writing outputs outside the repo): preprocess each `src/**/*.c` with `mips-linux-gnu-cpp`
using the Makefile's include paths and `-D_LANGUAGE_C`; then run `clang --target=mips-linux-gnu -x cpp-output
-std=gnu89` with (a) `-fsyntax-only -Wall -Wextra -Wconditional-uninitialized -Warray-bounds-pointer-arithmetic`,
and (b) `--analyze -Xclang -analyzer-checker=core,unix,alpha.core.CastSize,alpha.security.ArrayBoundV2`. For (b), add
`-Wno-int-conversion -Wno-incompatible-function-pointer-types`, or files with those errors are skipped. The
declaration comparison used `-Xclang -ast-dump`, comparing every `FunctionDecl` and file-scope `VarDecl` by name.
Those scripts are not in the repo.
