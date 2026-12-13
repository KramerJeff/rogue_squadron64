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


def entry(offs, pal, name, w, h, ft, trans=b"\0\0\0\0", levels=1, lod=0):
    offs = list(offs) + [0] * (8 - len(offs))
    return struct.pack(">8IIIHHBBH4s", *offs, pal, name, w, h, levels, lod, ft, trans)


def make_hmt():
    base = 12 + 2 * 0x34
    name_a, name_b = base, base + 8
    pix_a = base + 16
    pal_a = pix_a + 1
    pix_b = pal_a + 256 * 3
    pal = bytearray(256 * 3)
    pal[5 * 3:5 * 3 + 3] = bytes([9, 8, 7])
    body = b"tex_a\0\0\0" + b"tex_b\0\0\0" + b"\x05" + bytes(pal) + b"\xf0"
    head = struct.pack(">HHI", 2, 0, 8) + struct.pack(">HH", 2, 0)
    head += entry([pix_a], pal_a, name_a, 1, 1, 1) + entry([pix_b], 0, name_b, 2, 1, 4)
    return head + body


def chain_image(name, pixel_off=None):
    pix = 0x34
    nm = pix + 3
    e = entry([pix if pixel_off is None else pixel_off], 0, nm, 1, 1, 3)
    body = e + b"\x01\x02\x03" + name + b"\0"
    out = struct.pack(">I", len(body)) + body
    return out + bytes((len(body) + 7) // 4 * 4 - len(out))


def write(root, rel, data):
    p = os.path.join(root, *rel.split("/"))
    os.makedirs(os.path.dirname(p), exist_ok=True)
    pathlib.Path(p).write_bytes(data)


def encrypt_ns(plain, key):
    out = bytearray()
    for b in plain:
        c = b ^ (key & 0xFF)
        out.append(c)
        key = (((key << 24) | (key >> 8)) + c) & 0xFFFFFFFF
    return bytes(out)


def make_ns_hmt():
    head = struct.pack(">HHI", 1, 0, 8) + struct.pack(">HH", 1, 0)
    head += entry([68], 0, 64, 1, 1, 3)
    return head + b"ns\0\0" + bytes([40, 50, 60])


class NabooTest(unittest.TestCase):
    def test_rs_crc32_matches_cheat_table(self):
        self.assertEqual(ci.rs_crc32(b"GAMEFLO!"), 0xAF6FA05C)
        self.assertEqual(ci.rs_crc32(b"HALIFAX?"), 0x8FB7A6F2)

    def test_naboo_key(self):
        self.assertEqual(ci.rs_crc32(ci.NABOO_CODE), 0x050FE09C)

    def test_decrypt_round_trip(self):
        plain = bytes(range(256)) * 3
        self.assertEqual(ci.decrypt_ns_hmt(encrypt_ns(plain, 0x12345678), 0x12345678), plain)

    def test_naboo_hmt_converted(self):
        with tempfile.TemporaryDirectory() as src, tempfile.TemporaryDirectory() as dst:
            write(src, "data/pl_crafts/koelsch_HMT", encrypt_ns(make_ns_hmt(), ci.rs_crc32(ci.NABOO_CODE)))
            r = ci.convert_tree(src, dst)
            self.assertEqual((r["hmt_textures"], r["skipped"]), (1, []))
            png = os.path.join(dst, "data", "pl_crafts", "koelsch_HMT", "00_ns.png")
            self.assertEqual(ci.read_png(png)[2], bytes([40, 50, 60, 255]))

    def test_naboo_wrong_key_skipped(self):
        with tempfile.TemporaryDirectory() as src, tempfile.TemporaryDirectory() as dst:
            write(src, "data/pl_crafts/koelsch_HMT", encrypt_ns(make_ns_hmt(), 0x1234))
            r = ci.convert_tree(src, dst)
            self.assertEqual(r["hmt_textures"], 0)
            self.assertTrue(any("koelsch_HMT" in s for s in r["skipped"]))


class ContainerTest(unittest.TestCase):
    def test_parse_hmt(self):
        imgs = ci.parse_hmt(make_hmt())
        self.assertEqual([(i["name"], i["width"], i["ft"]) for i in imgs], [("tex_a", 1, 1), ("tex_b", 2, 4)])
        self.assertEqual(ci.decode_image(make_hmt(), imgs[0]), bytes([9, 8, 7, 255]))

    def test_parse_hmt_truncated_raises(self):
        with self.assertRaises(ci.ImageError):
            ci.parse_hmt(make_hmt()[:40])

    def test_parse_full_chain_offsets_are_after_size_word(self):
        data = chain_image(b"x") + chain_image(b"x")
        imgs = ci.parse_full_chain(data)
        self.assertEqual([i["name"] for i in imgs], ["x", "x"])
        self.assertEqual(ci.decode_image(data, imgs[1]), bytes([1, 2, 3, 255]))

    def test_parse_full_chain_rejects_other_data(self):
        self.assertIsNone(ci.parse_full_chain(bytes(range(200))))
        self.assertIsNone(ci.parse_full_chain(chain_image(b"x") + b"\x01"))

    def test_chain_steps_to_four_byte_boundary(self):
        first = chain_image(b"x")
        self.assertNotEqual(struct.unpack(">I", first[:4])[0] % 4, 0)
        imgs = ci.parse_full_chain(first + chain_image(b"yy"))
        self.assertEqual([i["name"] for i in imgs], ["x", "yy"])

    def test_chain_allows_zero_tail(self):
        self.assertEqual(len(ci.parse_full_chain(chain_image(b"x") + bytes(12))), 1)
        self.assertIsNone(ci.parse_full_chain(chain_image(b"x") + b"\x05" * 12))

    def test_safe_name(self):
        self.assertEqual(ci.safe_name(b"a/b\xff\0junk"), "a_b_")
        self.assertEqual(ci.safe_name(b"\0"), "unnamed")

    def test_convert_tree(self):
        with tempfile.TemporaryDirectory() as src, tempfile.TemporaryDirectory() as dst:
            write(src, "data/a_HMT", make_hmt())
            write(src, "data/chain", chain_image(b"x") + chain_image(b"x"))
            write(src, "data/bad", chain_image(b"ok") + chain_image(b"no", pixel_off=0x400))
            write(src, "data/pic", b"\xff\xd8\xff\xe0\x00\x10JFIF\0rest")
            write(src, "data/other", b"not an image")
            write(src, "data/broken", chain_image(b"x") + b"\x05" * 40)
            r = ci.convert_tree(src, dst)
            self.assertEqual((r["hmt_textures"], r["full_images"], r["jfif"]), (2, 3, 1))
            for rel in ["data/a_HMT/00_tex_a.png", "data/a_HMT/01_tex_b.png", "data/chain/00_x.png",
                        "data/chain/01_x.png", "data/bad/00_ok.png", "data/pic.jpg", "report.txt"]:
                self.assertTrue(os.path.isfile(os.path.join(dst, *rel.split("/"))), rel)
            self.assertFalse(os.path.exists(os.path.join(dst, "data", "bad", "01_no.png")))
            self.assertTrue(any(s.startswith("data/bad") for s in r["skipped"]))
            self.assertTrue(any(s.startswith("data/broken") for s in r["skipped"]))
            self.assertFalse(any(s.startswith("data/other") for s in r["skipped"]))
            self.assertEqual(ci.read_png(os.path.join(dst, "data", "a_HMT", "01_tex_b.png"))[2],
                             bytes([255, 255, 255, 255, 0, 0, 0, 255]))

    @unittest.skipUnless((REPO / "assets" / "blob" / "files").is_dir(), "assets/blob not extracted")
    def test_real_tree(self):
        with tempfile.TemporaryDirectory() as dst:
            r = ci.convert_tree(str(REPO / "assets" / "blob" / "files"), dst)
            self.assertEqual(r["hmt_textures"], 1789)
            self.assertEqual(r["full_images"], 251)
            self.assertEqual(r["layers"], 54)
            self.assertEqual(r["jfif"], 61)
            self.assertEqual(r["skipped"], [])


if __name__ == "__main__":
    unittest.main()
