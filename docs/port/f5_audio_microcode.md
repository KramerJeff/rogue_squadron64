# Factor 5 audio microcode (`aspMain`)

The game's audio microcode is Factor 5's MusyX N64 mixer, linked under libultra's name `aspMain`. Text is 0xF80
bytes at ROM 0x9ABE0 (IMEM 0x1080), data 0x320 bytes at ROM 0xA5A00. This page is read from a local RSPRecomp
translation, which `tools/port/rsp_replay.py` writes into ignored `build/rsp_replay/gen/` (RSPRecomp finds every
indirect jump target itself) and builds into `build/rsp_replay/replay`, which runs a recorded task and reports what
the microcode wrote. `port/src/audio/mixer.c` is a C version of the microcode. CTest `audio_replay` runs every
recorded capture and 60 seeded synthetic ones (echo, finished-channel masks, ADPCM with skip and B sources, more
than 16 voices, extreme pitch and volume) through both and requires byte-identical output, so every field below is
confirmed by what the code does with it.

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
| 0x4 | u32 | mask of finished voice channels: each set bit adds that channel's last products into the mixer's DC offsets, which then decay by 0xF850/0x10000 per block |
| 0x8 | u32 | address of the persistent render state (0x298 bytes: 0x100 of channel history, then 0x198 of mixer state) |
| 0xC | u32 | address of the echo state (0x48 bytes), 0 without echo |

### Voice record (0x50 bytes, from block + 0x10, double-buffered at DMEM 0x350 / 0x3A0)

| Offset | Size | Meaning |
|---|---|---|
| 0x00-0x0C | 4 × s32 | start volume of the four mixing buses, 16.16 |
| 0x10-0x1C | 4 × s32 | volume step per frame for each bus, 16.16 (the microcode multiplies it by 8 for each 8-frame step) |
| 0x20 | u16 | start position fraction |
| 0x22 | u16 | pitch step, 4.12 (shifted left 4 into 16.16 by the microcode) |
| 0x24 | 4+4+2+2 | sample source A: two (address, length) pieces, so a ring or loop wrap is two DMAs |
| 0x30 | 4+4+2+2 | sample source B (the loop part when A runs out) |
| 0x3C | u8 | ADPCM frames in A; 0 means A is 16-bit PCM |
| 0x3D | u8 | ADPCM frames in B; 0 means B is 16-bit PCM |
| 0x3E | u8 | PCM: the whole byte is the sample offset into A. ADPCM: low 5 bits are the offset, bit 5 skips the first frame of a frame pair |
| 0x3F | u8 | the same for B |
| 0x40 | u32 or 2 × u16 | ADPCM codebook address (0x100 bytes, to DMEM 0x220) when A is ADPCM; else the PCM sample counts of A and B |
| 0x44 | u32 | non-zero only on the last record of a step: the AI buffer (0x300 bytes) the step's output goes to |
| 0x48 | u16 | loop end, in samples from the start of the decode buffer; reaching it jumps to the loop start (0x4000 never wraps) |
| 0x4A | u16 | loop start; bit 15 set means it counts from DMEM 0x6F0 (source B, index 0x378) instead of the decode buffer |
| 0x4C | s16 | end position (start fraction + frames × pitch); the microcode never reads it |
| 0x4E | u16 | base offset added to the read position (0-3: the PCM alignment skip) |

Only the first record's `0x2C` is tested: when it is 0 the block mixes no voices and goes straight to the echo and
output. Later records are mixed whatever their `0x2C`.

### Sample sources

PCM: big-endian s16. A's pieces land so that they end at DMEM 0xAF0 (`((0x40 + 0x3E + 3) & ~3) × 2` bytes); B goes
to 0x6F0 when the record's second PCM count (0x42) is non-zero.

ADPCM: 40 bytes per pair of frames: 8 bytes holding two s16 history pairs (one per frame), then two 16-byte frames.
A frame's first byte is the header: high nibble picks the predictor (0x20 bytes of the 0x100-byte codebook: 8 s16
c1 then 8 s16 c2), low nibble the scale (`shift = (hdr & 0xF) - 1`; each nibble is `(nib << 12) * (0x8000 >> shift)
>> 16` when `shift >= 0`, else `nib << 12`). The two header nibbles are decoded as samples 0 and 1 and then
replaced by the stored history pair, so each frame gives 32 samples, of which the first two are the history. The
other 30 are 4-tap IIR sums `>> 11`, saturated. A frames decode to `0xAF0 - frames × 0x40`, B frames to 0x6F0.

### Resampling and mixing (IMEM 0x1450-0x15F8, 0x146C loop)

Each lane holds a 16.16 read position (lane i starts at `start + i × step`). A position at or past the loop end
becomes `position - end + loopstart` (once per step, saturated). The four taps at `0x20 + (frac >> 10) × 8` (64
phases) multiply four BE samples from `position × 2` with `vmulf`; the four products are summed pairwise with
saturation. The sample address is taken mod 0x1000, so a voice whose position runs far past its data reads
whatever DMEM holds there, including the buses and the task copy at 0xFC0; the C mixer does the same.

Each output is added into four buses: bus 0 dry left (0x3F0), bus 1 dry right (0x570), bus 2 surround (0xCC0),
bus 3 echo send (0xE50). The bus volume is the high half of a 16.16 ramp. Buses 0-2 ramp with a carry from the low
half and a saturated high half. Bus 3's ramp is different (original microcode, reproduced): its low half saturates
as a signed number and never carries, and its high half wraps.

The products of the last frame (lane 7 of step 24) for buses 0-3 are the voice's channel history, saved at
`0xC30 + ((counter - 1) & 0xF) × 8`. Every 16 voices the 0x80 bytes are written to the render state; the last
record writes the rest.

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
| 0x6F0 | 0x100 | channel histories, the echo state, source B, and the interleaved output |
| 0x740 | 0x180 | echo work buffer |
| 0x8C0 | 0x180 | echo tap read buffer |
| 0xAF0 (down) | | decoded samples of the current voice, ending at 0xAF0 |
| 0xC30 | 0x80 | last products of up to 16 channels (4 × s16 each) |
| 0xCB0 | 0x10 | mixer state: DC offsets of the four buses as 32-bit values, high halves at 0xCB0, low halves at 0xCB8 |
| 0xCC0 | 0x180 | bus 2 (surround). It is part of the saved mixer state, so it is mixed into the next block |
| 0xE40 | 8 | echo filter memory (last four echo samples, saved with the mixer state) |
| 0xE50 | 0x180 | bus 3 (echo send); its last 16 bytes overlap the task copy at 0xFC0 |
| 0xE48 | u8 | voice counter within the step |
| 0xE49 | u8 | which record buffer is current |
| 0xE4A | u16 | start of the decoded sample buffer |
| 0xE4C | u32 | address of the current block |

## What one block does

1. Wait for the RDP to finish if it is busy, DMA the header, then the mixer state (render state + 0x100, 0x198
   bytes, to 0xCB0).
2. Load the channel histories (render state, 0x100 bytes, to 0x6F0) and fold the finished-channel mask into the
   mixer state (IMEM 0x1924).
3. Fill bus 3 with the saturated DC offset of bus 3 (0x1CDC). Then (0x19A4) start the dry buses from last block's
   bus 2 plus its DC offset: left = e + c, right = -e - c, and clear bus 2. Surround is therefore one block late
   and opposite in phase on the right.
4. For each voice record: fetch source A (PCM by DMA, or ADPCM decoded by 0x1A40 with the record's codebook),
   then source B if A runs out, into DMEM ending at 0xAF0. Resample with the 4-tap filter at the record's pitch,
   multiply by each bus's volume ramp and add into the four buses (the inner loop at 0x146C works 8 frames at a
   time). Save the voice's last four filtered samples to its channel history.
5. On the last record (0x44 non-zero): run the echo (0x1D68: read the taps from the ring in RDRAM, filter, write
   the new 192 frames back at the header's echo position), add it into the dry buses, interleave left and right
   adding the DC offsets of buses 0 and 1 with saturation (0x1830; there is no master volume), and DMA 0x300
   bytes to the AI buffer. The echo runs only when the header's echo address is non-zero.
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

The echo sums each tap's 192 samples × level into a work buffer, which is added to both dry buses. Bus 3 gets the
work buffer run through the 4-tap filter (coefficients × feedback, with the last four samples of the previous block
from 0xE40), and the result is written to the ring at the echo position. A tap count of 0 makes the original loop
2^32 times; the C mixer runs no taps and reports it.
