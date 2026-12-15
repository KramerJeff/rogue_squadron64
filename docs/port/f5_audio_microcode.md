# Factor 5 audio microcode (`aspMain`)

The game's audio microcode is Factor 5's MusyX N64 mixer, linked under libultra's name `aspMain`. Text is 0xF80
bytes at ROM 0x9ABE0 (IMEM 0x1080), data 0x320 bytes at ROM 0xA5A00. This page is read from a local RSPRecomp
translation, which `tools/port/rsp_replay.py` writes into ignored `build/rsp_replay/gen/` (RSPRecomp finds every
indirect jump target itself) and builds into `build/rsp_replay/replay`, which runs a recorded task and reports what
the microcode wrote. `test_rsp_replay` checks that every output slot is written; the field meanings below are not
tested until Task 9 compares the C mixer with the replay. Offsets marked *guess* are names for what the code does with a value, not
confirmed meanings.

## The task

`OSTask.data_ptr` points at `data_size` blocks of 0xA10 bytes, built on the CPU by `musyxBuildVoiceCommandList`
and `musyxKeyOnVoice` (`port/src/audio/`). Each block is one mixing step of 192 stereo frames. The microcode
reads the task at DMEM 0xFC0 (`data_ptr` at +0x30, `data_size` at +0x34), loops over the blocks, and ends with
`break`. Every address in the blocks is a 32-bit RDRAM address; natively they are low-arena heap addresses. The RSP cuts DMA addresses to 24 bits, so a replay of the original microcode maps them into one 16 MiB window, while the C mixer uses them whole.

### Block header (0x10 bytes, DMA'd to DMEM 0x340)

| Offset | Size | Meaning |
|---|---|---|
| 0x0 | u16 | number of voice records; the microcode never reads it (it stops at the record whose 0x44 is non-zero) |
| 0x2 | u16 | echo write position, in units of 192 frames |
| 0x4 | u32 | mask of finished voice channels (bit per channel; *guess*: clears their filter history) |
| 0x8 | u32 | address of the persistent render state (0x298 bytes: 0x100 of channel history, then 0x198 of mixer state) |
| 0xC | u32 | address of the echo state (0x48 bytes), 0 without echo |

### Voice record (0x50 bytes, from block + 0x10, double-buffered at DMEM 0x350 / 0x3A0)

| Offset | Size | Meaning |
|---|---|---|
| 0x00-0x0C | 4 × s32 | start volume of the four mixing buses, 16.16 |
| 0x10-0x1C | 4 × s32 | volume step per 8 frames for each bus (`(target - start) << 16 / time`) |
| 0x20 | u16 | start position fraction |
| 0x22 | u16 | pitch step (shifted left 4 by the microcode) |
| 0x24 | 4+4+2+2 | sample source A: two (address, length) pieces, so a ring or loop wrap is two DMAs |
| 0x30 | 4+4+2+2 | sample source B (the loop part when A runs out) |
| 0x3C | u8 | ADPCM frames in A; 0 means A is 16-bit PCM |
| 0x3D | u8 | ADPCM frames in B; 0 means B is 16-bit PCM |
| 0x3E | u8 | low 5 bits: sample offset into A; high 3 bits: ADPCM start skip |
| 0x3F | u8 | the same for B |
| 0x40 | u32 or 2 × u16 | ADPCM codebook address (0x100 bytes, to DMEM 0x220) when A is ADPCM; else the PCM sample counts of A and B |
| 0x44 | u32 | non-zero only on the last record of a step: the AI buffer (0x300 bytes) the step's output goes to |
| 0x48 | u16 | *guess*: first sample index in the decode buffer |
| 0x4A | u16 | loop start index; bit 15 set means the loop starts in the second half (+0x378) |
| 0x4C | s16 | end position (start fraction + frames × pitch) |
| 0x4E | u16 | base offset added to the read position |

A record whose `0x2C` (A's second length) is 0 and whose sources are empty only carries 0x44: the step's output.

## DMEM map

| Address | Size | Use |
|---|---|---|
| 0x000 | 0x10 | bit masks (nibble selectors for ADPCM) |
| 0x010 | 0x10 | lane indices 0-7 |
| 0x020 | 0x200 | resampling filter, 4 taps per phase |
| 0x220 | 0x100 | ADPCM codebook of the current voice |
| 0x320 | 0x20 | per-lane read addresses |
| 0x340 | 0x10 | block header |
| 0x350, 0x3A0 | 0x50 each | voice records, double-buffered |
| 0x3F0, 0x570 | 0x180 each | dry left and right buses (192 s16) |
| 0x6F0 | 0x100 | channel histories, then the echo state |
| 0x740 | 0x180 | echo work buffer |
| 0x8C0 | 0x180 | echo tap read buffer |
| 0xAF0 (down) | | decoded samples of the current voice, ending at 0xAF0 |
| 0xC30 | 0x80 | per-channel filter history (16 channels × 8 bytes) |
| 0xCB0 | 0x198 | mixer state: master volumes and filter memory |
| 0xCC0, 0xE50 | 0x180 each | the two effect buses |
| 0xE48 | u8 | voice counter within the step |
| 0xE49 | u8 | which record buffer is current |
| 0xE4A | u16 | start of the decoded sample buffer |
| 0xE4C | u32 | address of the current block |

## What one block does

1. Wait for the RDP to finish if it is busy, DMA the header, then the mixer state (render state + 0x100, 0x198
   bytes, to 0xCB0).
2. Load the channel histories (render state, 0x100 bytes, to 0x6F0) and fold the finished-channel mask into the
   mixer state (IMEM 0x1924).
3. Clear the effect bus and seed it from the mixer state (0x1CDC).
4. For each voice record: fetch source A (PCM by DMA, or ADPCM decoded by 0x1A40 with the record's codebook),
   then source B if A runs out, into DMEM ending at 0xAF0. Resample with the 4-tap filter at the record's pitch,
   multiply by each bus's volume ramp and add into the four buses (the inner loop at 0x146C works 8 frames at a
   time). Save the voice's last four filtered samples to its channel history.
5. On the last record (0x44 non-zero): run the echo (0x1D68: read the taps from the ring in RDRAM, filter, write
   the new 192 frames back at the header's echo position), add it into the dry buses, interleave left and right
   with the master volume and saturation (0x1830), and DMA 0x300 bytes to the AI buffer.
6. Next block (+0xA10). After the last block, write the mixer state back, set `SP_STATUS` taskdone and `break`.

## Echo state (0x48 bytes, from `configureEchoDelayLine`)

| Offset | Size | Meaning |
|---|---|---|
| 0x0 | u32 | echo ring address in RDRAM (s16 samples) |
| 0x4 | u32 | ring length in samples (a multiple of 192, plus 192) |
| 0x8 | u16 | number of taps (up to 8) |
| 0xA | u16 | feedback level (config byte × 256) |
| 0xC | 8 × u32 | tap delays in samples (rounded up to 4) |
| 0x2C | 8 × u16 | tap levels (config byte × 256) |
| 0x40 | 4 × u16 | filter coefficients; 0, 0, 0, 0x7FFF is no filtering |
