# Worker D: src/main/musyx_synth.c (gcc 2.7.2 -O2)

The line numbers are from the inventory, before any edit. tickAudioChannel and its draft are untouched.

| file:line | function | what it was | outcome | what was tried / done |
|---|---|---|---|---|
| musyx_synth.c:1262 | allocateSynthVoice | ALIAS `D_main_bss_8013ACF4_nv` (non-volatile view) | replaced | One `extern volatile u8 D_main_bss_8013ACF4`, with a comment: MusyX synthIdleWaitActive, set by anyAudioSlotActive (sndIsIdle, polled from menu code on the game thread) and read by the voice allocator. A plain declaration breaks initMusyXEngine/setDisplayMode/reapplyDisplayMode (the store goes into a delay slot). The volatile read in allocateSynthVoice still matches. |
| musyx_synth.c:4330 | anyAudioSlotActive etc. | VOLATILE-GLOBAL ACF4 (justify) | justified | Same single declaration, with the comment above (it was moved to :1262). |
| musyx_synth.c:1270 | allocateSynthVoice, tickAllAudioChannels | ALIAS `D_main_bss_8013D939_b` | replaced | One `extern struct UnkPoolByte D_main_bss_8013D939[]`. The duplicate `struct UnkVoiceSlotRecord` (the same layout) is deleted. Strict match. |
| musyx_synth.c:1514 | findActiveVoiceByKeyPair | ALIAS volatile `D8D5_v` | replaced | `D_main_8013D880[i].unk54` (new `u16 unk54` at +0x54 in UnkVoicePoolEntry) is passed to the `u8` parameter, and gcc narrows the MEM to an `lbu` of +0x55. |
| musyx_synth.c:1515 | findActiveVoiceByKeyPair | ALIAS volatile `D8D4_v` | replaced | `D_main_8013D880[i].unk54` read and write. |
| musyx_synth.c:1516 | findActiveVoiceByKeyPair, applyNoteEventToGroup | ALIAS volatile `D890_v` | replaced | `D_main_8013D880[x].unk10` (existing field). |
| musyx_synth.c:1517 | findActiveVoiceByKeyPair, applyNoteEventToGroup | ALIAS volatile `D894_v` | replaced | `D_main_8013D880[x].unk14` (existing field). |
| musyx_synth.c:1514-1517 (cat. 4) | (same 4) | VOLATILE-ALIAS | replaced | Same as above. One base symbol gives gcc the real overlap, so the store and load order is kept without volatile. |
| musyx_synth.c:1513 (cat. 6) | | "Volatile aliases: needed to match" comment | removed | It went with the aliases. A comment above findActiveVoiceByKeyPair now explains the one-symbol form. |
| musyx_synth.c:1549 (cat. 5 nest) | findActiveVoiceByKeyPair | WHILE0-NEST depth 6 | replaced | Removed. With the struct form, a plain `oldKey = D_main_8013D880[i].unk54;` matches. |
| musyx_synth.c:1551 (cat. 5 barrier) | findActiveVoiceByKeyPair | WHILE0-BARRIER | removed | Part of the same nest. |
| musyx_synth.c:2700 | soundMacroOpPlaySampleKeymap | ALIAS `D_main_bss_8013ACA0_u` (scalar view) | replaced | The seven UnkWordBox/UnkByteBox externs (0x8013ACA0..B8) become one `struct UnkSampleInfo D_main_bss_8013ACA0` (MusyX SAMPLE_INFO `newsmp`, the same layout as the stack record in streamed_voices_3d_audio.c). `musyxInitVoiceFromSample(slot, &D_main_bss_8013ACA0, ...)` replaces `(u8 *)&ACA8 - 8`. With the struct alone, CSE shared the `&ACA0` pseudo across the rate call (s0, score 5). The fix is a small inline `setVoicePlaybackRateInline(v, info)` (MusyX DoSetPitch): its return label ends the CSE block. |
| musyx_synth.c:2699 (cat. 6) | lookupSampleRecordInline | "Scalar view" comment | removed | It went with the alias. |
| musyx_synth.c:3158 (cat. 5 nest) | pushEffectEventInline | WHILE0-NEST depth 4 | replaced | soundMacroPushEffectEvent is rewritten in MusyX's inpAddCtrl shape (`n = arg0->count++; arg0->events[n].type/value/amount = ...`, no `ev` pointer). It matches out of line and inlined, so the `pushEffectEventInline` copy is deleted and seqCmdHandler40-46 call soundMacroPushEffectEvent. |
| musyx_synth.c:3158 (cat. 5 barrier) | pushEffectEventInline | WHILE0-BARRIER | removed | Part of the same nest. |
| musyx_synth.c:1897 | musyxQuerySequenceLocked | "Permuter fake match" duplicate branch | kept with comment | Written as `// Matching trick, no legitimate form found yet: ...`. Cause (from the `-dL` dump): the always-true `if (D_main_bss_8013D8E4)` and its second arm survive until after loop.c. They pad the loop to 123 real insns, so moving the loop-test `-1` (life 1, savings 1) is "not desirable". Without the fake the loop has 87 insns, the `-1` is hoisted into t3, and the score is 6. Tried: the MusyX synthFXSetCtrl shape with else-break (6) and else-return in an inline (28), a `for` loop (6), and the break-form loop in an inline helper called between the mutex calls (25). |
| musyx_synth.c:2123 | spreadVoiceParamLockedVariant | the same fake | kept with comment | Same mechanism (score 6 without it). The comment points to the first one. |
| musyx_synth.c:1898 (cat. 7) | musyxQuerySequenceLocked | IFELSE identical arms | justified | Covered by the trick comment above. |
| musyx_synth.c:2124 (cat. 7) | spreadVoiceParamLockedVariant | IFELSE identical arms | justified | Covered by the trick comment above. |
| musyx_synth.c:2716 (cat. 6) | soundMacroOpPlaySampleKeymap | two calls for the branchy third argument | justified | Now a `// TODO(revisit):` comment. These were tried and both score 20 (sltiu/xori, record address in s0): MusyX's one call with `(flags & 0x200) == 0`, and a flag local set by if/else. |
| musyx_synth.c:4543 | shutdownMusyXEngine, musyxNoopStub | `void *volatile D_main_bss_8013AF14` | justified | Removal test: without volatile there is one load where the target has two (score 7). No C or assembly writes the symbol, so its sharer is unknown. The comment says so, with `TODO(revisit)`. |
| musyx_synth.c:197, 1610, 1649, 1705, 1719, 1723, 1796, 3127, 4174, 3929 | (legitimate rows) | | no change | |

Counts: 13 replace rows replaced (7 aliases, 4 volatile views, 2 nests), 2 kept with comments (the permuter fakes).
Of the justify rows, 2 were removed along with their construct (the 1551 and 3158 barriers), 2 comments were removed
the same way (1513, 2699), 4 got comments (ACF4, AF14, two-call, IFELSE x2 via the trick comment), and the volatile
ACF4 became a single declaration.

## Relocation names: the orchestrator must rebuild and snapshot

findActiveVoiceByKeyPair, applyNoteEventToGroup and soundMacroOpPlaySampleKeymap now emit relocations against
`D_main_8013D880+0x10/0x14/0x54/0x55` and `D_main_bss_8013ACA0+0x4..0x18`. build/ref has splat's per-address
names there (`D_main_bss_8013D890/D894/D8D4/D8D5`, `D_main_bss_8013ACA4..ACB8`). Every differing line is the same
instruction with a renamed relocation; I checked each `!` line of the strict diff. Both name sets are defined at
the same addresses in `build/tyler.elf.map` (for example `D_main_8013D880` = 0x8013d880 and `D_main_bss_8013D8D4` =
0x8013d8d4), so the linked ROM is byte-identical.

- **No `reloc_addrs.txt` change is needed.** These functions are C, and `reloc_addrs` only shapes splat's asm.
- **Needed:** a full `make`, the sha1 check, then `check_func.py --snapshot` and `check_all.sh`.
- **Address-resolving check** (a scratch script, not kept; worth adding to `check_func.py` as `--by-address`):
  It is check_func.py with one change in `normalized()`: an external symbol named `D_[main_][bss_]XXXXXXXX` is
  compared as the absolute address XXXXXXXX plus its addend. It prints `OBJECT MATCH` for the file.
- **Proposal:** add this as a `--by-address` option to `tools/check_func.py`, so struct-ifying per-field bss symbols
  can be verified without a rebuild.

No edits to other files are proposed. The header `include/main/musyx_synth.h` is unchanged, and so are the
signatures of all non-static functions.

## Final check lines

- `python3 tools/check_func.py src/main/musyx_synth.c` (strict, against the current build/ref):
  `159 matched in C, 2 still asm, 3 not matching` / `OBJECT DIFFERS`. The 3 functions differ only in relocation
  names (see above).
- The address-resolving check:
  `src/main/musyx_synth.c: 162 matched in C, 2 still asm, 0 not matching` / `OBJECT MATCH`.
