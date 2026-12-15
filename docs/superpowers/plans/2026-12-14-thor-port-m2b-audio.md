# Thor port milestone 2b: audio — Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** The native build plays the title music through SDL audio, from C versions of the MusyX synth and Factor 5's audio microcode, checked against the original microcode on recorded tasks.

**Architecture:** The OS layer gains an AI device with a host audio clock and sinks (SDL, null, WAV). The hand-written MusyX code (`main/8F970`, `main/94A80`) and the GSM decoder (`main/9E3D0`) become C in `port/src/audio/`, each pure function tested against N64Recomp output of the original MIPS. Sound files get native byte-order fixes. An HLE mixer runs each `M_AUDTASK`; a local-only harness built from RSPRecomp output replays recorded tasks so the C mixer is compared byte for byte.

**Tech Stack:** C (clang), CMake/Ninja in WSL, SDL2 audio, Python 3 tools, N64Recomp and RSPRecomp (already built at `~/ppl-tools/N64Recomp-build`, local-only test tooling).

**Spec:** `docs/superpowers/specs/2026-12-14-thor-port-m2b-audio-design.md`, which updates the Audio section of `docs/superpowers/specs/2026-12-13-ayn-thor-native-port-design.md`.

## Global Constraints

- Port work never edits `src/` or `include/`; game changes are patches saved with `python3 tools/port/patches.py save build/native/patched <path>`.
- Nothing generated from the ROM (RSPRecomp or N64Recomp output, captures, sample data, WAV files of game audio) is committed; it lives under ignored `build/`. Tests that need it skip (exit 77) without it.
- No code comments. LF line endings. Git on Windows through a Sonnet subagent. Build tools in WSL.
- Test first for every change; each task ends with `ctest --test-dir build/native` green.
- Every ruling goes to `docs/port/decisions.md` and the ledger; every guess no test confirms goes to `docs/port/open_guesses.md` under a new "Audio (milestone 2b)" heading.
- The matching ROM build is untouched (`git diff --stat master -- src include` stays empty).

## Review Focus

1. A voice record pointing outside RDRAM or a sample address past the sample bank: the mixer reports it once per task and outputs silence for that voice. Test in Task 9.
2. The audio clock when nothing consumes audio (headless, no SDL device): AI events still arrive at the buffer rate so the game's ring thread does not stall the boot. Test in Task 1.
3. A sound file whose sizes or offsets run past its buffer: the byte-order fixes stop at the buffer end. Test in Task 5.
4. Pitch above the mixer's maximum or a zero-length loop: the C mixer matches the original or clamps without reading out of bounds. Test in Task 9.
5. The game's audio task overlapping a graphics task (the scheduler yields graphics for audio): both complete and the frame still presents. Test in Task 2.

---

### Task 1: AI device and audio sinks

**Files:** Create `port/src/os/ai.c`, `port/src/audio/sink.c`, `port/src/audio/sink.h`, `port/src/audio/wav.c`; tests `port/tests/test_os_ai.c`, `port/tests/test_audio_wav.c`. Modify `port/src/main.c` (`--audio`, `--audio-dump <path>`), `port/CMakeLists.txt`.

**Interfaces — Produces:** `osAiSetFrequency(u32) -> s32` (returns the rate set), `osAiSetNextBuffer(void *, u32) -> s32` (−1 when two are queued), `osAiGetLength(void) -> u32`, `osAiGetStatus(void) -> u32`; `rs64_audio_sink_open(int kind, const char *dump_path)`, kinds `RS64_SINK_NULL`, `RS64_SINK_SDL`; `rs64_wav_write_header`, `rs64_wav_append`.

- [ ] Step 1: tests — `ai_events_at_buffer_rate` (22050 Hz, 0x300-byte buffers: 10 buffers take 87 ms ±10 ms and post 10 `OS_EVENT_AI` messages), `ai_rejects_third_buffer`, `ai_length_counts_down`, `wav_header_and_samples` (a dumped buffer reads back as a valid 16-bit stereo WAV with the samples swapped from N64 big-endian to little-endian).
- [ ] Step 2: run, watch them fail. Step 3: implement (a timer thread consuming the queue at the set rate). Step 4: pass, full suite green. Step 5: commit `Add the AI device and audio sinks`.

### Task 2: Audio tasks reach the port

**Files:** Modify `port/src/os/sp.c`; create `port/src/audio/task.c`; test `port/tests/test_os_services.c` (new case).

**Produces:** `void (*rs64_audio_task_hook)(OSTask *)`, called for `M_AUDTASK` before `OS_EVENT_SP` is posted.

- [ ] Steps: test `audio_task_runs_hook_then_signals` and `audio_and_gfx_tasks_both_complete` → fail → implement → pass → commit `Route audio tasks to an audio hook`.

### Task 3: Differential harness for original MIPS functions (local-only)

**Files:** Create `tools/port/recomp_funcs.py` (writes an N64Recomp TOML for named functions of `build/tyler.elf`, runs N64Recomp into `build/recomp/`), `port/tests/recomp_runtime.h` (a minimal context and RDRAM for the generated C), `port/tests/difftest.cmake` (skip with 77 when `build/recomp/` is missing); test `tools/port/test_recomp_funcs.py`.

**Produces:** `rs64_add_difftest(name SOURCES ... FUNCS ...)` in CMake; generated `recomp_<func>(uint8_t *rdram, recomp_context *ctx)`.

- [ ] Steps: Python test for the TOML it writes → fail → implement → pass; a sample difftest on `floatToInt` (already C in `port/src/hand_asm.c`) passes → commit `Compare C rewrites with the original MIPS locally`.

### Task 4: Pitch and pan maths (`main/94A80`)

**Files:** Create `port/src/audio/pitch.c`; test `port/tests/difftest_pitch.c`. Remove the nine names from the undefined-symbol stubs.

- [ ] Steps: difftests for the 8 rate functions and `computeVoiceVolumePanCoefficients` over 10,000 random inputs and the table edges → fail (no C) → implement from the assembly → pass → `tools/port/undefined_symbols.py` → commit `Write the MusyX pitch and pan maths in C`.

### Task 5: Sound data byte order

**Files:** Patches for `src/main/snd_file_parsing.c`, `src/main/song_sequencer.c`, `src/main/musyx_synth.c` (ADSR swap), `src/main/voice_pool.c` (speech header, ROM/RAM test); or converters in `port/src/assets/snd.c` with `port/tests/test_asset_snd.c`, whichever keeps the game's reads unchanged.

- [ ] Steps: tests on synthetic `proj`/`pool`/`sdir`/`SNG`/speech files built in N64 order, including a size running past the buffer → fail → implement → pass → commit `Read the sound files in native byte order`.

### Task 6: The synth's setup, thread, lock and voice API (`main/8F970`, part 1)

**Files:** Create `port/src/audio/musyx_hw.c`; delete `port/src/audio_stub.c`; tests `port/tests/difftest_musyx_voice.c`, boot test change in `port/tests/boot_title.cmake` (no `unimplemented:` and MusyX active).

- [ ] Steps: difftests for the voice API functions on a recorded voice-slot array; boot test expects `gMusyXActiveFlag` set (printed by an `RS64_AUDIO_STATS=1` line) → fail → implement → pass → commit `Start MusyX natively`.

### Task 7: The per-frame synth and the task capture (`main/8F970`, part 2)

**Files:** Extend `port/src/audio/musyx_hw.c` (synth frame, voice mixing, sample rendering, block builder, echo, stream cache); create `port/src/audio/capture.c` (`RS64_AUDIO_CAPTURE=dir` writes task, ucode data and RDRAM per audio task); tests difftests for `musyxBuildVoiceCommandList`, `musyxKeyOnVoice`, `fillSampleStreamRange`, `advanceVolumeFadeEnvelope`; `port/tests/test_audio_capture.c`.

- [ ] Steps: tests → fail → implement → pass; boot to the title with capture on writes at least 100 tasks with non-empty voice records → commit `Run the MusyX synth frame natively and record audio tasks`.

### Task 8: Replay the original microcode (local-only)

**Files:** Create `tools/port/rsp_replay.py` (writes the RSPRecomp TOML: text 0x9ABE0, size 0xF80, address 0x04001080; builds `build/rsp_replay/replay` from the generated C++ and N64ModernRuntime's RSP headers), `port/tests/rsp_replay/main.cpp`; test `tools/port/test_rsp_replay.py`.

**Produces:** `build/rsp_replay/replay <capture> <out>` writing every RDRAM range the microcode DMAs out.

- [ ] Steps: test on one capture: exits `Broke`, writes 0x300 bytes to each output slot named in the records → fail → implement → pass → commit `Replay recorded audio tasks through the original microcode locally`.

### Task 9: The mixer in C

**Files:** Create `port/src/audio/mixer.c`, `docs/port/f5_audio_microcode.md` (header, record and state formats, per-step behaviour); tests `port/tests/test_audio_mixer.c` (synthetic tasks) and `port/tests/audio_replay.cmake` (each local capture: C output equals replay output, skip 77 without captures).

- [ ] Steps: unit tests from the documented formats (silence with no records, one voice of a known ADPCM block, loop, pitch 2x, echo, bad address reported) → fail → implement from the disassembly and the CPU mixer → replay comparison passes on every capture → commit `Mix audio tasks in C`.

### Task 10: GSM speech (`main/9E3D0`)

**Files:** Create `port/src/audio/gsm.c`; test `port/tests/difftest_gsm.c`.

- [ ] Steps: difftests for the 3 entry points over recorded and random frames → fail → implement from GSM 06.10 and the assembly → pass → commit `Decode GSM speech in C`.

### Task 11: The title music

**Files:** Modify `port/tests/boot_title.cmake` or add `port/tests/boot_audio.cmake`; `tools/port/compare_wav.py` with `tools/port/test_compare_wav.py`.

- [ ] Steps: `boot_audio` boots to the title with `--audio-dump`, expects at least 2 s of non-silent audio, and when a local reference WAV recorded from the replay harness exists, compares within a tolerance → fail → wire everything → pass; listen to it and compare by ear with a real N64 recording before accepting → commit `Play the title music natively`.

## Closing checks

- Every entry under "Audio (milestone 2b)" in `docs/port/open_guesses.md` is confirmed, fixed with a test, or carried and named in the final report.
- `git diff --stat master -- src include` prints nothing; `git ls-files | grep -i -E '\.(wav|png)$|recomp|rsp_replay/.*\.cpp'` lists no game-derived file.
- `ctest --test-dir build/native` is green with the ROM present and the audio difftests and replay comparisons ran rather than skipped.
- Record the milestone in `docs/HISTORY.md` and `docs/ROADMAP.md`, regenerate `docs/port/undefined_symbols.md`.
