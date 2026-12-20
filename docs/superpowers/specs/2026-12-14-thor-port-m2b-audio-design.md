# Thor port milestone 2b: audio

Updates the Audio and hand-written-assembly sections of `2026-12-13-ayn-thor-native-port-design.md` with what the
2026-12-14 research found. The owner asked for the milestones in order without stopping except for major decisions;
the calls below are the builder's, recorded so they can be reviewed.

## Intent

The native build plays the game's sound: the title music on the desktop through SDL audio, and the same output on
the Thor once the app exists (milestone 5). Done means the title screen boot plays its music, the output matches the
original microcode's output on recorded tasks, and nothing derived from the ROM's microcode ships.

## What the research found

- **The game side.** `sndInit` calls `initAudioSubsystem` (hand-written, `main/8F970`), which sets the AI rate
  (22050 Hz on the title), starts an AI thread that keeps a ring of 16 buffers of 192 stereo frames (0x300 bytes)
  queued with `osAiSetNextBuffer`, and registers `musyxSynthFrame` to run on the VI thread after each buffer swap.
  Each tick renders two blocks of 192 frames: it updates voices, queues ROM-to-RDRAM sample DMA through a block
  cache, builds one 0xA10-byte parameter block per output block, and submits an `M_AUDTASK`.
- **The microcode.** Factor 5's own mixer ("N64 RSP mixer V1.0"), not libultra's ABI: no command list, but per block a
  0x10-byte header (record count, echo position, flags, work and echo buffer addresses) and up to 32 voice records
  of 0x50 bytes (volume ramps, pitch, sample and loop addresses, format, output address). Text is 0xF80 bytes at ROM
  0x9ABE0, data 0x320 bytes at 0xA5A00. It keeps 0x198 bytes of state in RDRAM between tasks.
- **A CPU spec inside the game.** `main/8F970` holds an unreferenced CPU mixer: a 4-bit ADPCM decoder
  (`decodeAdpcmSampleBlock`, 16-byte blocks, table at 0x800A1990) and several resamplers. It shows the sample format
  and interpolation the microcode implements.
- **Hand-written code to rewrite.** About 60 functions in `main/8F970` (thread, init, mutex, voice API, synth frame,
  block builder, stream cache), 9 pitch and pan functions in `main/94A80`, and the GSM 06.10 speech decoder in
  `main/9E3D0` (3 entry points, 6 internal). `port/src/audio_stub.c` stubs 22 of them today.
- **Data byte order.** `proj`, `pool`, `sdir` and `SNG` files are parsed in place with mixed 32-, 16- and 8-bit
  reads, so a blanket swap is wrong; pool ADSR tables are little-endian in the file and the game swaps them itself.
  The speech file header is big-endian; `loadSpeechFile` tells ROM from RAM by `0x80000000`. Samples are a byte
  stream (no swap); CPU-written PCM (streams, speech) is host order.
- **Tools already here.** AxioDL's MusyX decompilation (CC0) with a PC mixer (`~/rs64_work/musyx_ref`): a guide to
  MusyX behaviour, not to the N64 format. A built N64Recomp: `RSPRecomp` turns the audio microcode into C++ that
  runs (verified: it translates cleanly, 45 return-address jumps, no overlays), and `N64Recomp` turns MIPS functions
  from `build/tyler.elf` into C.

## Approaches

1. **Reimplement the mixer in C from the disassembly and the CPU mixer, checked against the original microcode run
   through RSPRecomp on recorded tasks (chosen).** It is what the port design asks for: nothing translated from the
   ROM ships, and every difference is measured.
2. **Ship RSPRecomp's output.** Sound at once, but it is code derived from the ROM; the design rules it out.
3. **Base the mixer on the PC MusyX backend.** Wrong format (GameCube DSP-ADPCM, 5 ms cycles at 32 kHz) and no
   way to show it matches the N64.

## Design

- **AI layer** (`port/src/os/ai.c`): `osAiSetFrequency`, `osAiSetNextBuffer`, `osAiGetLength`, `osAiGetStatus`. A
  host audio clock consumes queued buffers at the set rate and posts `OS_EVENT_AI` per buffer. The sink is SDL
  audio when a window or `--audio` is used, a null sink that keeps time otherwise, and `--audio-dump out.wav`
  writes every consumed buffer.
- **The synth in C** (`port/src/audio/`): every hand-written function of `main/8F970` and `main/94A80` the game
  reaches, replacing `audio_stub.c`, written from the assembly with the GameCube MusyX as a guide to intent. Pure
  functions get differential tests against N64Recomp output of the original MIPS from the developer's own
  `build/tyler.elf` (local-only, skipped without it).
- **Sound data**: native byte-order fixes for `proj`, `pool`, `sdir`, `SNG` and the speech header as patches or
  converters, each with a test on synthetic data, the ADSR double swap undone, and the speech ROM/RAM test fixed.
- **The mixer HLE** (`port/src/audio/mixer.c`): one C function per audio task, reading the 0xA10 blocks and the
  0x198-byte state from RDRAM in N64 order and writing the ring slots, called from `osSpTaskStartGo` for
  `M_AUDTASK`. ROM sample bytes are read as bytes; host-order PCM written by the CPU is read as host order.
- **The microcode check** (local only): `RS64_AUDIO_CAPTURE=dir` records each audio task (task, ucode data and an
  RDRAM snapshot); a harness built from RSPRecomp's output replays them and the C mixer's output is compared with
  its output byte for byte. The generated code, captures and harness binary live under ignored `build/` and never
  enter git; the CTest skips without them.
- **GSM speech** in C from the GSM 06.10 description and the assembly, with N64Recomp differential tests.

## Goals, non-goals, anti-goals

- Goal: the title music on the desktop, matching the original microcode on recorded tasks; every audio function the
  title and the menus reach is C.
- Non-goal: missions (milestone 3), Thor output (needs the app, milestone 5), latency tuning beyond the game's ring.
- Anti-goal: shipping or committing anything generated from the ROM's microcode or code; a mixer that "sounds
  right" but was never compared with the original.

## Left to the builder

The order of the hand-written functions, how each data format is swapped, the exact capture format, and what the
mixer does where the disassembly and the CPU mixer disagree (each such call is a ruling and an open guess).
