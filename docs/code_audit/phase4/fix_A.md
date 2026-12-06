# Worker A: trick cleanup report (2026-12-06)

| file:line (pre-edit) | function | what it was | outcome | what was tried |
|---|---|---|---|---|
| src/main/asset_dma_manifest.c:345 | find_manifest_entry (inventory: subscribeEventHandler) | `__asm__` .rodata block defining `D_main_80000470` = "/" + `extern char[]` | replaced | literal `"/"` at both `rs_strcat` calls; gcc pools them into one word before `zlib_version`. First try matched. |
| src/main/asset_dma_manifest.c:609 | initDmaSlots / mainEventQueueWorker | `asm(".set dataBlockHeaderSize, 0x40")` | left for orchestrator (per instructions) | - |
| src/main/asset_dma_manifest.c:30 | file scope | `volatile u8 dmaSlotMutex` (legitimate) | comment added | says it is polled via getDmaSlotMutex from pi_dma_worker.c |
| src/main/font_and_player_anim.c:341 | loadFontAsset (inventory: activateAnimationKeyframe) | `__asm__` .rodata block defining `D_main_8003B730` = "fonts/%s" + extern | replaced | literal in the `sprintf`; first try matched |
| src/main/font_and_player_anim.c:1154 | end of file | anonymous `__asm__` padding word 0x19C00016 | replaced by C | `const u32 rodata_padding_font_and_player_anim[] = { 0x19C00016 };` with the standard padding comment (unique name; `rodata_junk` is already a global in vec3_matrix_utils.c) |
| src/main/font_and_player_anim.c:752 | startPlayerSlotAnimationChannelLooping | `do { } while (0);` before `goto end` (permuter) | replaced | `return ret;` instead of `goto end;` (end: is only `return ret;`) matches. Other variants: none 22, for 22, swapped compare 22, while(1)/break 68, goto loop 69, guarded do-while 11, n as counter 45 |
| src/main/model_animation.c:432/441/450 | allocateModelAnimSlot / getModelAnimChannelEntryDuration / sampleModelAnimKeyframeVec3 | three `__asm__` .rodata blocks (1.0f, 1.0f, 1/256) + externs | replaced | `1.0f`, `1.0f`, `(1.0f / 256.0f)`; first try matched |
| src/main/model_animation.c:142 | findModelAnimKeyframeByPhase | do{}while(0) around the `zero:` goto target (justify) | justified (comment improved) | rechecked: without it score 15 (t2/t3/t4 swap); comment now says so |
| src/main/streamed_voices_3d_audio.c:391/400/883/892/901/910/919 | play3DSoundEvent, play3DSoundEventVariant, two unk84 setters, the 0.08/0.15 compare fn, update3DAudioFrame | seven `__asm__` .rodata blocks (127.0f x4, 0.08f, 0.15f, 0.3f) + externs | replaced | literals in place; first try matched |
| src/main/streamed_voices_3d_audio.c:846 | update3DAudioFrame | `*(volatile s32 *)&node->unk34 != -1` (justify) | replaced (volatile removed) | plain compare: score 2 (branch targets). `+1 != 0` 11, `~x` 11, u32 compare 2, `((s32*)node)[13]` 2. Match: `s32 handle = call(); node->unk34 = handle; if (handle == -1)` in both arms, then a plain `node->unk34 != -1` |

## Proposed edits for other files
None. No relocation overrides needed (the four files' extern-to-literal changes compare as OBJECT MATCH, and no
other file, asm or symbol file references the removed symbols).

## Final check_func.py lines
- src/main/asset_dma_manifest.c: 32 matched in C, 1 still asm, 0 not matching / OBJECT MATCH
- src/main/font_and_player_anim.c: 39 matched in C, 1 still asm, 0 not matching / OBJECT MATCH
- src/main/model_animation.c: 16 matched in C, 1 still asm, 0 not matching / OBJECT MATCH
- src/main/streamed_voices_3d_audio.c: 25 matched in C, 1 still asm, 0 not matching / OBJECT MATCH

## Reusable lessons
- An `__asm__` .rodata block that defines a named float/string read through an `extern` converts directly to the
  literal in the using function: gcc 2.7.2/2.8.1 emit each function's constants at its end (strings while the
  function is compiled), so the literal lands where the asm block sat as long as no other function between them
  emits rodata. All 12 such blocks here matched on the first try.
- `*(volatile T *)&p->f` used to stop gcc 2.7.2 from jump-threading a re-test of a field just stored from a call
  result: store the result in a local, store the local to the field, and test the local. The later
  `p->f != -1` test then survives unthreaded.
- A permuter `do { } while (0);` right before `goto end` where `end:` is just `return x;` can be replaced by
  `return x;` directly.
