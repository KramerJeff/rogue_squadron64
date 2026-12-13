import importlib.util
import os
import pathlib
import struct
import tempfile
import unittest

TOOLS = pathlib.Path(__file__).resolve().parent
REPO = TOOLS.parent

spec = importlib.util.spec_from_file_location("convert_images", TOOLS / "convert_images.py")
ci = importlib.util.module_from_spec(spec)
spec.loader.exec_module(ci)


def w5(v):
    return (v << 3) | (v >> 2)


def build(ft, w, h, pixels, palette=b"", trans=b"\0\0\0\0", layer=None, lod=0):
    data = pixels + palette + (layer or b"")
    offs = [0] * 8
    if layer is not None:
        offs[1] = len(pixels) + len(palette)
    img = {"name": "t", "width": w, "height": h, "ft": ft, "levels": 1, "lod": lod, "trans": trans,
           "pixels": offs, "palette": len(pixels) if palette else 0}
    return data, img


def rgb_palette(n, entries):
    out = bytearray(n * 3)
    for i, (r, g, b) in entries.items():
        out[i * 3:i * 3 + 3] = bytes([r, g, b])
    return bytes(out)


class DecodeTest(unittest.TestCase):
    def test_ci4_plain(self):
        data, img = build(0, 2, 1, b"\x01", rgb_palette(16, {1: (10, 20, 30)}))
        self.assertEqual(ci.decode_image(data, img), bytes([0, 0, 0, 255, 10, 20, 30, 255]))

    def test_ci4_key_clears_matching_palette_entry(self):
        data, img = build(0x4000, 2, 1, b"\x01", rgb_palette(16, {1: (10, 20, 30)}), trans=b"\x0a\x14\x1e\x00")
        self.assertEqual(ci.decode_image(data, img), bytes([0, 0, 0, 255, 10, 20, 30, 0]))

    def test_ci4_embedded_alpha_palette(self):
        pal = bytes([1, 2, 3, 0, 4, 5, 6, 9]) + bytes(14 * 4)
        data, img = build(0x8000, 2, 1, b"\x01", pal)
        self.assertEqual(ci.decode_image(data, img), bytes([1, 2, 3, 0, 4, 5, 6, 255]))

    def test_ci8_plain(self):
        data, img = build(1, 2, 1, b"\x00\xff", rgb_palette(256, {255: (7, 8, 9)}))
        self.assertEqual(ci.decode_image(data, img), bytes([0, 0, 0, 255, 7, 8, 9, 255]))

    def test_ci8_key(self):
        data, img = build(1 | 0x4000, 2, 1, b"\x00\xff", rgb_palette(256, {255: (7, 8, 9)}), trans=b"\x07\x08\x09\xff")
        self.assertEqual(ci.decode_image(data, img), bytes([0, 0, 0, 255, 7, 8, 9, 0]))

    def test_rgba5551_embedded_alpha(self):
        data, img = build(0x8000 | 2, 2, 1, struct.pack(">HH", 0x8000 | (31 << 10), 31 << 10))
        self.assertEqual(ci.decode_image(data, img), bytes([255, 0, 0, 255, 255, 0, 0, 0]))

    def test_rgb555_plain_ignores_top_bit(self):
        data, img = build(2, 2, 1, struct.pack(">HH", 31 << 5, 0x8000 | (31 << 5)))
        self.assertEqual(ci.decode_image(data, img), bytes([0, 255, 0, 255, 0, 255, 0, 255]))

    def test_rgb555_key_compares_five_bit_colour(self):
        data, img = build(2 | 0x4000, 2, 1, struct.pack(">HH", 31, 30), trans=b"\x00\x00\xfc\x00")
        self.assertEqual(ci.decode_image(data, img), bytes([0, 0, 255, 0, 0, 0, w5(30), 255]))

    def test_rgba8888_embedded(self):
        data, img = build(3 | 0x8000, 1, 1, bytes([1, 2, 3, 4]))
        self.assertEqual(ci.decode_image(data, img), bytes([1, 2, 3, 4]))

    def test_rgb888_plain(self):
        data, img = build(3, 1, 1, bytes([1, 2, 3]))
        self.assertEqual(ci.decode_image(data, img), bytes([1, 2, 3, 255]))

    def test_rgb888_key(self):
        data, img = build(3 | 0x4000, 2, 1, bytes([1, 2, 3, 4, 5, 6]), trans=b"\x01\x02\x03\x00")
        self.assertEqual(ci.decode_image(data, img), bytes([1, 2, 3, 0, 4, 5, 6, 255]))

    def test_i4a4_embedded(self):
        data, img = build(4 | 0x8000, 1, 1, b"\xf3")
        self.assertEqual(ci.decode_image(data, img), bytes([255, 255, 255, 51]))

    def test_i4_key(self):
        data, img = build(4 | 0x4000, 2, 1, b"\x81", trans=b"\x80\x00\x00\x00")
        self.assertEqual(ci.decode_image(data, img), bytes([136, 136, 136, 0, 17, 17, 17, 255]))

    def test_i4_odd_width_rows(self):
        data, img = build(4, 3, 2, bytes([0xF0, 0x80, 0x12, 0x30]))
        out = ci.decode_image(data, img)
        self.assertEqual(out[0::4], bytes([255, 0, 136, 17, 34, 51]))
        self.assertEqual(out[3::4], bytes([255] * 6))

    def test_i8a8_embedded(self):
        data, img = build(5 | 0x8000, 1, 1, bytes([100, 50]))
        self.assertEqual(ci.decode_image(data, img), bytes([100, 100, 100, 50]))

    def test_i8_key(self):
        data, img = build(5 | 0x4000, 2, 1, bytes([7, 8]), trans=b"\x07\x00\x00\x00")
        self.assertEqual(ci.decode_image(data, img), bytes([7, 7, 7, 0, 8, 8, 8, 255]))

    def test_i8_plain(self):
        data, img = build(5, 1, 1, bytes([200]))
        self.assertEqual(ci.decode_image(data, img), bytes([200, 200, 200, 255]))

    def test_extra_layer_i4(self):
        data, img = build(3 | 0x8000 | 0x0800, 4, 2, bytes(32), layer=b"\xf0", lod=1)
        self.assertEqual(ci.decode_image(data, img, layer=True), bytes([255, 255, 255, 255, 0, 0, 0, 255]))

    def test_extra_layer_i8(self):
        data, img = build(2 | 0x0400, 2, 2, bytes(8), layer=b"\x40", lod=1)
        self.assertEqual(ci.decode_image(data, img, layer=True), bytes([64, 64, 64, 255]))

    def test_out_of_range_raises(self):
        data, img = build(3 | 0x8000, 4, 4, b"\x00" * 8)
        with self.assertRaises(ci.ImageError):
            ci.decode_image(data, img)

    def test_unknown_type_raises(self):
        data, img = build(6, 1, 1, b"\x00" * 8)
        with self.assertRaises(ci.ImageError):
            ci.decode_image(data, img)

    def test_png_round_trip(self):
        rgba = bytes(range(24))
        with tempfile.TemporaryDirectory() as d:
            path = os.path.join(d, "x.png")
            ci.write_png(path, 3, 2, rgba)
            self.assertEqual(ci.read_png(path), (3, 2, rgba))


if __name__ == "__main__":
    unittest.main()
