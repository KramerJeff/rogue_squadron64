# src/main/speech_playback.c report

All 10 remaining asm functions are now in C, and they all match. `check_func.py` prints OBJECT MATCH for the whole file (20/20), using the default compiler gcc 2.8.1 -O2.

Matched: initSpeechPlaybackState, stopSpeechSlotIfActive, advanceSpeechRingAndStopHead, resetSpeechSubsystem,
applySpeechVolumeScalar, initSpeechSubsystem, enqueueSpeechClip, queueSpeechClipWithPriority, playSpeechClip,
tickSpeechSubsystem.

## Local declarations added (top of file, after data_pad_67690)
- These externs: D_main_80139B80[], subtitleSlotHead/Tail/Available, D_main_80139C73, D_main_bss_80139C78/C7C (f32),
  C80/C84/C88 (f32), C8C/C8D/C8E/C8F (u8), D_main_bss_80139B70/B74, D_main_bss_80139BA8 (s16), D_main_80139BA0[] (u8),
  D_main_bss_80130B50 (s32; this is gGameSettings+0x10, flags), D_main_bss_80139C74 (u16).
- A union view of the ring counter, which enqueueSpeechClip reads as `lbu 1(&BA8)`:
  `extern union { s16 count; u8 b[2]; } D_main_bss_80139BA8_u __asm__("D_main_bss_80139BA8");`
  BA9 is the low byte of the s16 at BA8. advanceSpeechRingAndStopHead reaches the same byte through the separate symbol D_main_bss_80139BA9.
- `typedef struct SubtitleSlot { f32 time; u16 clip; u16 flags; u8 arg1; u8 pad[3]; }` (0xC bytes), with `subtitleSlots[16]`.
- Prototypes declared locally: isVoiceHandleActive returns u8 here (voice_pool.c defines it as s32; the callers' `andi 0xFF` needs u8).
  Also stopVoiceByHandle, setVoiceMixByKey, allocAndConfigureNewVoice (u32 sample, ... matching voice_pool.c),
  initMusyXVoiceTable, load_asset, loadSpeechFile(void*, OSId), setActiveVoiceLine, clearActiveVoiceLine,
  setAudioFaderRampLocked.
- The playSpeechClip prototype is now `(s32 clip, u8, f32, u16 flags)`. Other files declare it as
  `(u32, s32, f32, s32)`, which is ABI-compatible.
- queueSpeechClipWithPriority signature: `(u32 clip, u8 arg1, f32 time, u16 flags)`.

## Static inline helpers (the original code clearly used these, because the same sequences repeat)
- `stopSpeechHandleInline(u8 idx)`: `s32 *base = D_main_80139B80; s32 *handle = &base[idx];` then stop and set -1.
  The `base` local was what fixed the base/index register order.
- `stopSpeechSlotInline(u8 slot)`: `if ((u8)(slot-1) < 8) stopSpeechHandleInline(slot-1);`
- `resetSpeechStateInline()`: tail=0, head=0, avail=16, C73=0, C78=0, C7C=0.
- `isSpeechSlotActiveInline2`: a copy of isSpeechSlotActiveInline, needed earlier in the file.
- `setSpeechSlotMixInline(u8 slot, u8 vol)`: `s32 *base = D_B80; s32 idx = slot - 1; s32 *handle = &base[idx];`

## Tricks that mattered
- `s32 *base = GLOBAL; ... &base[idx]` changes the base/index register order. It fixed 5 functions here.
- initSpeechSubsystem: write the clear loop forward, `for (i = 0; i < 8; i++)`. gcc reverses it into the target's
  count-down loop. A source loop that counts down (`i = 7..0`) misorders the `li` instructions.
- initSpeechSubsystem: call loadSpeechFile in both branches. Cross-jumping merges the call, but the per-branch load of
  its second argument stays.
- initSpeechPlaybackState: `u8 saved = C73; reset(); C8C = 1; C73 = saved; C7C = 1.0f;`
- queueSpeechClipWithPriority: use direct `subtitleSlots[head].field` stores, not a pointer. That keeps the stores ahead of the
  subtitleSlotsAvailable reload.
- playSpeechClip: use a `base` local, store three fields through `slot = &base[tail]`, then write `base[tail].time`
  separately. That reproduces the reload of tail.

No Makefile/yaml changes needed. Rodata is compiler-emitted for this file, and the floats landed in the right order.

## Legitimacy fixes

`getSpeechPlaybackElapsedTime` no longer reads `total` and passes `&total` in one expression. Still matches. Not changed: `getVoicePlaybackProgressByKey` does not write `*out` on its early-return paths.

## Audit fixes, 2026-11-29

U7 (`getSpeechPlaybackElapsedTime` uses `total` that `getVoicePlaybackProgressByKey` may not write): left as the
original, with a comment. The target never stores to `total`'s stack slot before the call; `f32 total = 0.0f;` adds a
`sw zero,16(sp)` (score 3), so no initialised form matches. The `isVoiceHandleActive` check before the call implies
`speechFileLoaded` and a found slot, so the callee's early return is reached only if `serviceVoicePoolFrame` (an SI
callback on another thread) frees the slot between the two unlocked calls: a rare race in the original. Moving the
function to a draft is not possible from a worker: the file is fully in C, so there is no
`asm/nonmatchings/main/speech_playback/getSpeechPlaybackElapsedTime.s` until a re-split. Object match.

## Original-bug reproduction (2026-12-01)

`getSpeechPlaybackElapsedTime`: **MATCH**. `total` is no longer initialised to 0.0f; the original leaves it unset if the voice slot is freed between the two calls.

## Phase 4 trick cleanup, 2026-12-06

`check_func.py`: 20 matched in C, 0 still asm, 0 not matching, OBJECT MATCH.

- The union alias of `D_main_bss_80139BA8` in `enqueueSpeechClip` is gone: the count is the existing `s16`
  declaration, and the byte reads are `((u8 *)&D_main_bss_80139BA8)[1]` (the low byte, `lbu sym+1`). Matched on the
  first try.
