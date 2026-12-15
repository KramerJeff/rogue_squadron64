import argparse
import pathlib
import random
import struct
import subprocess
import sys

SKIP = 77
BLOCK = 0xA10
RECORD = 0x50
BASE = 0x10000000
STATE = BASE + 0x8000
ECHO = BASE + 0x9000
BLOCKS = BASE + 0x10000
RING = BASE + 0x20000
SAMPLES = BASE + 0x40000
SAMPLES_SIZE = 0x8000
BOOKS = BASE + 0x50000
BOOKS_SIZE = 0x800
AI = BASE + 0x60000


def parse_replay(data):
    if data[:8] != b"RS64RPL1":
        raise ValueError("not an RS64RPL1 file")
    count = struct.unpack_from(">I", data, 8)[0]
    at = 12
    ranges = []
    for _ in range(count):
        addr, size = struct.unpack_from(">II", data, at)
        ranges.append((addr, data[at + 8:at + 8 + size]))
        at += 8 + size
    return ranges


def first_difference(want, got):
    if [(a, len(d)) for a, d in want] != [(a, len(d)) for a, d in got]:
        return "written ranges differ: original %s, C %s" % (
            [(hex(a), hex(len(d))) for a, d in want][:8], [(hex(a), hex(len(d))) for a, d in got][:8])
    for (addr, a), (_, b) in zip(want, got):
        if a != b:
            i = next(k for k in range(len(a)) if a[k] != b[k])
            return "byte %08X: original %02X, C %02X" % (addr + i, a[i], b[i])
    return None


def split(rng, total):
    if total <= 8 or rng.random() < 0.6:
        return total, 0
    first = rng.randrange(1, total)
    return first, total - first


def sample_addr(rng, size):
    addr = SAMPLES + rng.randrange(0, SAMPLES_SIZE - size - 8)
    if rng.random() < 0.85:
        addr &= ~7
    return addr


def pieces(rng, rec, at, total):
    a, b = split(rng, total)
    struct.pack_into(">IIHH", rec, at, sample_addr(rng, a), sample_addr(rng, max(b, 1)), a, b)


def volume(rng):
    if rng.random() < 0.3:
        return rng.randrange(-0x80000000, 0x80000000)
    return rng.randrange(-0x7FFF, 0x8000) << 16


def step(rng):
    r = rng.random()
    if r < 0.4:
        return 0
    if r < 0.8:
        return rng.randrange(-0x2000000, 0x2000000)
    return rng.randrange(-0x80000000, 0x80000000)


def voice(rng, rec):
    for b in range(4):
        struct.pack_into(">i", rec, b * 4, volume(rng))
        struct.pack_into(">i", rec, 0x10 + b * 4, step(rng))
    r = rng.random()
    pitch = rng.choice([0xFFFF, 0, 0x1000, 0x2000]) if r < 0.15 else rng.randrange(0x200, 0x3000)
    struct.pack_into(">HH", rec, 0x20, rng.randrange(0, 0x10000), pitch)
    adpcm = rng.random() < 0.5
    if adpcm:
        frames_a = rng.randrange(1, 15)
        frames_b = rng.randrange(1, 9) if rng.random() < 0.35 else 0
        skip_a = rng.randrange(0, 2)
        skip_b = rng.randrange(0, 2)
        pieces(rng, rec, 0x24, rng.randrange(8, (frames_a + 1) // 2 * 40 + 41))
        if frames_b:
            pieces(rng, rec, 0x30, rng.randrange(8, (frames_b + 1) // 2 * 40 + 41))
        else:
            struct.pack_into(">IIHH", rec, 0x30, rng.randrange(0, 1 << 32), 0, rng.randrange(0, 0x40), 0)
        rec[0x3C] = frames_a
        rec[0x3D] = frames_b
        rec[0x3E] = (skip_a << 5) | rng.randrange(0, 0x20)
        rec[0x3F] = (skip_b << 5) | rng.randrange(0, 0x20)
        book = BOOKS + rng.randrange(0, BOOKS_SIZE - 0x100)
        struct.pack_into(">I", rec, 0x40, book & ~7 if rng.random() < 0.9 else book)
    else:
        off = rng.randrange(0, 4) if rng.random() < 0.8 else rng.randrange(0, 0x20)
        count_a = rng.randrange(1, 500 - off)
        bytes_a = ((count_a + off + 3) & 0xFFFC) * 2
        pieces(rng, rec, 0x24, bytes_a)
        count_b = rng.randrange(1, 400) if rng.random() < 0.35 else 0
        if count_b:
            pieces(rng, rec, 0x30, min(0x400, ((count_b + 3) & 0xFFFC) * 2))
        rec[0x3C] = 0
        rec[0x3D] = rng.randrange(0, 3)
        rec[0x3E] = off
        rec[0x3F] = rng.randrange(0, 4)
        struct.pack_into(">HH", rec, 0x40, count_a, count_b)
    if rng.random() < 0.3:
        loop_point = 0x4000
        loop_jump = 0
    else:
        loop_point = rng.randrange(0, 300)
        loop_jump = loop_point if rng.random() < 0.15 else rng.randrange(0, max(1, loop_point + 1))
        if rng.random() < 0.3:
            loop_jump |= 0x8000
    struct.pack_into(">HHHH", rec, 0x48, loop_point, loop_jump, rng.randrange(0, 0x10000), rng.randrange(0, 4))


def make_capture(seed):
    rng = random.Random(seed)
    nblocks = rng.randrange(1, 4)
    blocks = bytearray(nblocks * BLOCK)
    use_echo = rng.random() < 0.5
    ring_len = rng.randrange(3, 24) * 192 + 192
    for b in range(nblocks):
        base = b * BLOCK
        r = rng.random()
        voices = 0 if r < 0.1 else rng.randrange(17, 33) if r < 0.3 else rng.randrange(1, 8)
        mask = 0 if rng.random() < 0.5 else rng.randrange(0, 1 << 32)
        echo_pos = rng.randrange(0, ring_len // 192) if use_echo else 0
        struct.pack_into(">HHIII", blocks, base, voices, echo_pos, mask, STATE, ECHO if use_echo else 0)
        for v in range(max(voices, 1)):
            rec = bytearray(RECORD)
            for i in range(RECORD):
                rec[i] = rng.randrange(0, 256)
            if voices:
                voice(rng, rec)
            else:
                struct.pack_into(">H", rec, 0x2C, 0)
            struct.pack_into(">I", rec, 0x44, AI + b * 0x300 if v == max(voices, 1) - 1 else 0)
            blocks[base + 0x10 + v * RECORD:base + 0x10 + (v + 1) * RECORD] = rec
    state = bytearray(rng.randrange(0, 256) for _ in range(0x298))
    if rng.random() < 0.5:
        for i in range(0x100, 0x110):
            state[i] = rng.choice([0, 0, 0xFF, rng.randrange(0, 256)])
    regions = [(BLOCKS, bytes(blocks)), (STATE, bytes(state))]
    if use_echo:
        taps = rng.randrange(1, 9)
        echo = bytearray(0x48)
        struct.pack_into(">IIHH", echo, 0, RING, ring_len, taps, rng.randrange(0, 0x10000))
        for t in range(8):
            struct.pack_into(">I", echo, 0xC + t * 4, (rng.randrange(1, ring_len // 4)) * 4)
            struct.pack_into(">H", echo, 0x2C + t * 2, rng.randrange(0, 0x10000))
        if rng.random() < 0.5:
            struct.pack_into(">HHHH", echo, 0x40, 0, 0, 0, 0x7FFF)
        else:
            struct.pack_into(">hhhh", echo, 0x40, *(rng.randrange(-0x8000, 0x8000) for _ in range(4)))
        regions.append((ECHO, bytes(echo)))
        regions.append((RING, bytes(rng.randrange(0, 256) for _ in range(ring_len * 2))))
    loud = rng.random() < 0.3
    sample_bytes = bytearray(SAMPLES_SIZE)
    for i in range(0, SAMPLES_SIZE, 2):
        v = rng.randrange(-0x8000, 0x8000) if loud else rng.randrange(-0x2000, 0x2000)
        struct.pack_into(">h", sample_bytes, i, v)
    regions.append((SAMPLES, bytes(sample_bytes)))
    books = bytearray(BOOKS_SIZE)
    for i in range(0, BOOKS_SIZE, 2):
        v = rng.randrange(-0x8000, 0x8000) if loud else rng.randrange(-0x1800, 0x1800)
        struct.pack_into(">h", books, i, v)
    regions.append((BOOKS, bytes(books)))
    regions.append((AI, bytes(nblocks * 0x300)))
    out = bytearray(b"RS64AUD1")
    fields = [2, 0, 0, 0, 0, 0x1000, 0, 0x800, 0, 0, 0, 0, BLOCKS, nblocks, 0, 0]
    for f in fields:
        out += struct.pack(">I", f)
    out += struct.pack(">I", len(regions))
    for addr, data in regions:
        out += struct.pack(">II", addr, len(data)) + data
    return bytes(out)


def run(cmd):
    return subprocess.run([str(c) for c in cmd], capture_output=True, text=True)


def main(argv):
    ap = argparse.ArgumentParser(description="Compare the C mixer with the original audio microcode")
    ap.add_argument("--replay", required=True)
    ap.add_argument("--driver", required=True)
    ap.add_argument("--rom", required=True)
    ap.add_argument("--captures", required=True)
    ap.add_argument("--work", required=True)
    ap.add_argument("--synthetic", type=int, default=60)
    args = ap.parse_args(argv)
    replay = pathlib.Path(args.replay)
    driver = pathlib.Path(args.driver)
    rom = pathlib.Path(args.rom)
    if not replay.is_file() or not rom.is_file():
        print("SKIP: needs the ROM and build/rsp_replay/replay (python3 tools/port/rsp_replay.py)")
        return SKIP
    work = pathlib.Path(args.work)
    synth_dir = work / "synthetic"
    synth_dir.mkdir(parents=True, exist_ok=True)
    real = sorted(pathlib.Path(args.captures).glob("task_*.bin"))
    synth = []
    for seed in range(args.synthetic):
        path = synth_dir / ("synth_%03d.bin" % seed)
        path.write_bytes(make_capture(seed))
        synth.append(path)
    fails = 0
    for cap in real + synth:
        want_path = work / "original.bin"
        got_path = work / "c.bin"
        r = run([replay, cap, want_path])
        if r.returncode != 0:
            print("%s: the original microcode did not finish: %s" % (cap.name, (r.stdout + r.stderr).strip()))
            fails += 1
            continue
        g = run([driver, rom, cap, got_path])
        if g.returncode != 0:
            print("%s: the C mixer driver failed: %s" % (cap.name, g.stderr.strip()))
            fails += 1
            continue
        diff = first_difference(parse_replay(want_path.read_bytes()), parse_replay(got_path.read_bytes()))
        if diff is not None:
            print("%s: %s" % (cap.name, diff))
            fails += 1
    print("audio_replay: %d recorded and %d synthetic captures, %d differ" % (len(real), len(synth), fails))
    return 1 if fails else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
