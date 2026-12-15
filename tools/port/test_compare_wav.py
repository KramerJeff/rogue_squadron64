import importlib.util
import pathlib
import struct
import sys
import tempfile
import unittest
import wave

sys.dont_write_bytecode = True

HERE = pathlib.Path(__file__).resolve().parent
spec = importlib.util.spec_from_file_location("compare_wav", HERE / "compare_wav.py")
compare_wav = importlib.util.module_from_spec(spec)
spec.loader.exec_module(compare_wav)


def write_wav(path, frames, rate=22050):
    with wave.open(str(path), "wb") as w:
        w.setnchannels(2)
        w.setsampwidth(2)
        w.setframerate(rate)
        w.writeframes(b"".join(struct.pack("<hh", l, r) for l, r in frames))


class CompareWavTest(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.dir = pathlib.Path(self.tmp.name)

    def tearDown(self):
        self.tmp.cleanup()

    def test_reads_rate_and_frames(self):
        write_wav(self.dir / "a.wav", [(1, -1), (2, -2)], rate=22050)
        rate, frames = compare_wav.read_wav(self.dir / "a.wav")
        self.assertEqual(rate, 22050)
        self.assertEqual(frames, [(1, -1), (2, -2)])

    def test_audible_seconds_counts_only_loud_frames(self):
        frames = [(0, 0)] * 22050 + [(1000, -1000)] * 44100 + [(10, 10)] * 22050
        self.assertAlmostEqual(compare_wav.audible_seconds(frames, 22050), 2.0, places=2)

    def test_identical_files_match(self):
        frames = [(i % 300, -(i % 200)) for i in range(5000)]
        self.assertEqual(compare_wav.rms_difference(frames, frames), 0.0)

    def test_difference_is_rms_over_the_shorter_length(self):
        a = [(100, 100)] * 4 + [(5, 5)]
        b = [(103, 97)] * 4
        self.assertAlmostEqual(compare_wav.rms_difference(a, b), 3.0)

    def test_main_passes_within_tolerance_and_fails_outside(self):
        write_wav(self.dir / "ref.wav", [(1000, 1000)] * 100)
        write_wav(self.dir / "near.wav", [(1002, 998)] * 100)
        write_wav(self.dir / "far.wav", [(0, 0)] * 100)
        self.assertEqual(compare_wav.main([str(self.dir / "near.wav"), "--reference", str(self.dir / "ref.wav"), "--max-rms", "4"]), 0)
        self.assertEqual(compare_wav.main([str(self.dir / "far.wav"), "--reference", str(self.dir / "ref.wav"), "--max-rms", "4"]), 1)

    def test_main_checks_audible_time_without_a_reference(self):
        write_wav(self.dir / "loud.wav", [(0, 0)] * 22050 + [(500, 500)] * 44100)
        self.assertEqual(compare_wav.main([str(self.dir / "loud.wav"), "--min-audible", "2"]), 0)
        self.assertEqual(compare_wav.main([str(self.dir / "loud.wav"), "--min-audible", "2.5"]), 1)

    def test_main_rejects_different_rates(self):
        write_wav(self.dir / "a.wav", [(0, 0)] * 10, rate=22050)
        write_wav(self.dir / "b.wav", [(0, 0)] * 10, rate=44100)
        self.assertEqual(compare_wav.main([str(self.dir / "b.wav"), "--reference", str(self.dir / "a.wav")]), 1)


if __name__ == "__main__":
    unittest.main()
