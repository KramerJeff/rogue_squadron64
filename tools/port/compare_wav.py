import argparse
import math
import struct
import sys
import wave

LOUD = 64


def read_wav(path):
    with wave.open(str(path), "rb") as w:
        if w.getnchannels() != 2 or w.getsampwidth() != 2:
            raise ValueError(f"{path}: expected 16-bit stereo")
        rate = w.getframerate()
        data = w.readframes(w.getnframes())
    samples = struct.unpack("<%dh" % (len(data) // 2), data)
    return rate, list(zip(samples[0::2], samples[1::2]))


def audible_seconds(frames, rate):
    return sum(1 for l, r in frames if abs(l) >= LOUD or abs(r) >= LOUD) / rate


def rms_difference(a, b):
    n = min(len(a), len(b))
    if n == 0:
        return 0.0
    total = 0
    for (la, ra), (lb, rb) in zip(a[:n], b[:n]):
        total += (la - lb) ** 2 + (ra - rb) ** 2
    return math.sqrt(total / (2 * n))


def main(argv):
    ap = argparse.ArgumentParser(description="Check a 16-bit stereo WAV file, optionally against a reference")
    ap.add_argument("candidate")
    ap.add_argument("--reference")
    ap.add_argument("--max-rms", type=float, default=0.0)
    ap.add_argument("--min-audible", type=float, default=0.0)
    args = ap.parse_args(argv)
    rate, frames = read_wav(args.candidate)
    audible = audible_seconds(frames, rate)
    print(f"{args.candidate}: {len(frames) / rate:.2f} s, audible {audible:.2f} s")
    ok = audible >= args.min_audible
    if args.reference:
        ref_rate, ref = read_wav(args.reference)
        if ref_rate != rate:
            print(f"rates differ: {ref_rate} and {rate}")
            return 1
        rms = rms_difference(ref, frames)
        print(f"reference {len(ref) / ref_rate:.2f} s, rms difference {rms:.2f}")
        ok = ok and rms <= args.max_rms
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
