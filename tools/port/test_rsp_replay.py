import importlib.util
import pathlib
import struct
import subprocess
import sys
import tempfile
import unittest

sys.dont_write_bytecode = True

HERE = pathlib.Path(__file__).resolve().parent
ROOT = HERE.parent.parent
spec = importlib.util.spec_from_file_location("rsp_replay", HERE / "rsp_replay.py")
rsp_replay = importlib.util.module_from_spec(spec)
spec.loader.exec_module(rsp_replay)

SKIP = 77


def make_capture(blocks, regions):
    out = bytearray(b"RS64AUD1")
    fields = [2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0x10001000, blocks, 0, 0]
    for f in fields:
        out += struct.pack(">I", f)
    out += struct.pack(">I", len(regions))
    for addr, data in regions:
        out += struct.pack(">II", addr, len(data)) + data
    return bytes(out)


def make_block(slots):
    block = bytearray(0xA10)
    struct.pack_into(">H", block, 0, len(slots))
    for i, slot in enumerate(slots):
        struct.pack_into(">I", block, 0x10 + i * 0x50 + 0x44, slot)
    return bytes(block)


class ParseTest(unittest.TestCase):
    def test_capture_header_and_regions(self):
        data = make_capture(1, [(0x10001000, make_block([0, 0x10200000])), (0x10200000, bytes(0x300))])
        cap = rsp_replay.parse_capture(data)
        self.assertEqual(cap["data_ptr"], 0x10001000)
        self.assertEqual(cap["data_size"], 1)
        self.assertEqual([r[0] for r in cap["regions"]], [0x10001000, 0x10200000])

    def test_output_slots_come_from_record_word_0x44(self):
        blocks = make_block([0, 0x10200000]) + make_block([0x10200300])
        data = make_capture(2, [(0x10001000, blocks)])
        self.assertEqual(rsp_replay.output_slots(rsp_replay.parse_capture(data)), [0x10200000, 0x10200300])

    def test_output_slot_ignores_the_header_count(self):
        block = bytearray(make_block([0, 0x10200600]))
        block[0:2] = b"\0\0"
        data = make_capture(1, [(0x10001000, bytes(block))])
        self.assertEqual(rsp_replay.output_slots(rsp_replay.parse_capture(data)), [0x10200600])

    def test_replay_output_ranges(self):
        data = b"RS64RPL1" + struct.pack(">I", 2)
        data += struct.pack(">II", 0x10200000, 4) + b"\1\2\3\4"
        data += struct.pack(">II", 0x10300000, 2) + b"\5\6"
        self.assertEqual(rsp_replay.parse_replay(data), [(0x10200000, b"\1\2\3\4"), (0x10300000, b"\5\6")])

    def test_covered(self):
        ranges = [(0x100, bytes(0x200)), (0x301, bytes(0x100))]
        self.assertTrue(rsp_replay.covered(ranges, 0x100, 0x300))
        self.assertFalse(rsp_replay.covered(ranges, 0x100, 0x301))


class ReplayTest(unittest.TestCase):
    def test_one_capture_breaks_and_writes_every_output_slot(self):
        tool = rsp_replay.build(ROOT)
        if tool is None:
            raise unittest.SkipTest("replay prerequisites missing")
        captures = rsp_replay.captures_with_voices(ROOT)
        if not captures:
            raise unittest.SkipTest("no captures with voices")
        capture = captures[0]
        slots = output_slots_of(capture)
        self.assertTrue(slots)
        with tempfile.TemporaryDirectory() as tmp:
            out = pathlib.Path(tmp) / "out.bin"
            run = subprocess.run([str(tool), str(capture), str(out)], capture_output=True, text=True)
            self.assertEqual(run.returncode, 0, run.stdout + run.stderr)
            self.assertIn("Broke", run.stdout)
            ranges = rsp_replay.parse_replay(out.read_bytes())
        for slot in slots:
            self.assertTrue(rsp_replay.covered(ranges, slot, slot + 0x300), hex(slot))


def output_slots_of(path):
    return rsp_replay.output_slots(rsp_replay.parse_capture(pathlib.Path(path).read_bytes()))


if __name__ == "__main__":
    result = unittest.main(exit=False).result
    if not result.wasSuccessful():
        sys.exit(1)
    if result.skipped and len(result.skipped) == result.testsRun - 5:
        sys.exit(SKIP)
