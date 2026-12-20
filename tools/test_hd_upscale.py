import importlib.util
import json
import os
import pathlib
import tempfile
import unittest

try:
    import numpy as np
    from PIL import Image
except ImportError:  # the repo's default python has neither; run with ~/venvs/rs64_hd
    np = None

TOOLS = pathlib.Path(__file__).resolve().parent


def load():
    spec = importlib.util.spec_from_file_location("hd_upscale", TOOLS / "hd_upscale.py")
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


@unittest.skipIf(np is None, "numpy and Pillow not installed")
class HdUpscaleTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.hd = load()

    def test_wrap_modes_follow_texture_flags(self):
        hd = self.hd
        self.assertEqual(hd.wrap_modes(0x4002), ("clamp", "clamp"))
        self.assertEqual(hd.wrap_modes(0x200), ("wrap", "clamp"))
        self.assertEqual(hd.wrap_modes(0x300), ("wrap", "wrap"))
        self.assertEqual(hd.wrap_modes(0x200 | 0x80 | 0x100), ("mirror", "wrap"))
        self.assertEqual(hd.wrap_modes(0x300 | 0x40), ("wrap", "mirror"))

    def test_classify_groups_by_type(self):
        hd = self.hd
        m = {
            "data/pl_crafts/xwing_HMT/00_a.png": {"kind": "hmt_textures", "ft": 0},
            "data/level/tex/0001.png": {"kind": "terrain_textures", "ft": 0x20},
            "data/explo2_IMGS/00_a.png": {"kind": "full_images", "ft": 0},
            "data/explo2_IMGS/00_a_layer.png": {"kind": "layer", "ft": 0},
            "data/fonts/normal10.png": {"kind": "partial_images", "ft": 4},
            "data/backdrop/nin.png": {"kind": "partial_images", "ft": 0},
        }
        self.assertEqual(hd.classify("data/pl_crafts/xwing_HMT/00_a.png", m), "model")
        self.assertEqual(hd.classify("data/level/tex/0001.png", m), "terrain")
        self.assertEqual(hd.classify("data/explo2_IMGS/00_a.png", m), "sprite")
        self.assertEqual(hd.classify("data/explo2_IMGS/00_a_layer.png", m), "layer")
        self.assertEqual(hd.classify("data/fonts/normal10.png", m), "ui")
        self.assertEqual(hd.classify("dbg_data/dbg_font.png", m), "ui")
        self.assertEqual(hd.classify("data/backdrop/nin.png", m), "backdrop")
        self.assertEqual(hd.classify("data/backdrop/back1.jpg", m), "backdrop")

    def test_layer_follows_its_main_images_scale_and_modes(self):
        hd = self.hd
        m = {"data/x_IMGS/00_a.png": {"kind": "full_images", "ft": 0x300}}
        self.assertEqual(hd.edge_modes("data/x_IMGS/00_a_layer.png", m, "game"), ("wrap", "wrap"))
        jobs = hd.plan_from_files(["data/x_IMGS/00_a.png", "data/x_IMGS/00_a_layer.png"], m,
                                  dict(hd.DEFAULT_SCALES, sprite=2), "game")
        self.assertEqual({j["rel"]: j["scale"] for j in jobs},
                         {"data/x_IMGS/00_a.png": 2, "data/x_IMGS/00_a_layer.png": 2})

    def test_bleed_fills_transparent_colour_without_touching_known(self):
        hd = self.hd
        rgb = np.zeros((4, 4, 3), np.float32)
        known = np.zeros((4, 4), bool)
        rgb[1, 1] = (200, 100, 50)
        known[1, 1] = True
        out = hd.bleed(rgb, known)
        self.assertTrue(np.allclose(out[1, 1], (200, 100, 50)))
        self.assertTrue(np.allclose(out, np.array([200, 100, 50], np.float32)))

    def test_pad_array_modes(self):
        hd = self.hd
        a = np.arange(3, dtype=np.float32).reshape(1, 3, 1).repeat(2, axis=0)
        wrap = hd.pad_array(a, 1, ("wrap", "clamp"))
        self.assertEqual(wrap[1, :, 0].tolist(), [2, 0, 1, 2, 0])
        mirror = hd.pad_array(a, 1, ("mirror", "clamp"))
        self.assertEqual(mirror[1, :, 0].tolist(), [0, 0, 1, 2, 2])
        clamp = hd.pad_array(a, 2, ("clamp", "clamp"))
        self.assertEqual(clamp[2, :, 0].tolist(), [0, 0, 0, 1, 2, 2, 2])

    def test_process_gives_exact_integer_size_for_every_scale_and_method(self):
        hd = self.hd
        rgba = np.random.RandomState(1).randint(0, 256, (6, 10, 4)).astype(np.uint8)
        for scale in hd.ALLOWED_SCALES:
            for method in ("crisp", "smooth", "esrgan"):  # esrgan without an engine falls back to Lanczos
                out = hd.process(rgba, scale, method, ("clamp", "clamp"))
                self.assertEqual(out.shape, (6 * scale, 10 * scale, 4), (scale, method))
                self.assertEqual(out.dtype, np.uint8)

    def test_wrapping_texture_stays_seamless(self):
        hd = self.hd
        x = np.arange(16)
        ramp = (np.sin(x / 16.0 * 2 * np.pi) * 100 + 128).astype(np.uint8)
        rgba = np.zeros((16, 16, 4), np.uint8)
        rgba[..., 0] = ramp[None, :]
        rgba[..., 1] = ramp[None, :]
        rgba[..., 2] = ramp[None, :]
        rgba[..., 3] = 255
        wrapped = hd.process(rgba, 4, "smooth", ("wrap", "wrap")).astype(int)
        clamped = hd.process(rgba, 4, "smooth", ("clamp", "clamp")).astype(int)
        # distance across the seam (last column to first) against the typical step between neighbours
        seam_wrap = abs(wrapped[:, -1, 0] - wrapped[:, 0, 0]).mean()
        seam_clamp = abs(clamped[:, -1, 0] - clamped[:, 0, 0]).mean()
        inner = abs(wrapped[:, 1:, 0] - wrapped[:, :-1, 0]).mean()
        self.assertLessEqual(seam_wrap, inner * 1.5 + 1)
        self.assertGreater(seam_clamp, seam_wrap)

    def test_binary_alpha_stays_binary_enough_and_colour_is_bled(self):
        hd = self.hd
        rgba = np.zeros((8, 8, 4), np.uint8)
        rgba[2:6, 2:6] = (255, 0, 0, 255)  # red square on transparent black
        out = hd.process(rgba, 4, "smooth", ("clamp", "clamp"))
        a = out[..., 3]
        self.assertTrue(((a < 16) | (a > 239)).mean() > 0.9)
        transparent = a == 0
        self.assertTrue(transparent.any())
        self.assertGreater(out[..., 0][transparent].mean(), 200)  # bled red, not black
        self.assertLess(out[..., 1][transparent].mean(), 20)

    def test_fully_transparent_image_survives(self):
        out = self.hd.process(np.zeros((4, 4, 4), np.uint8), 2, "crisp", ("clamp", "clamp"))
        self.assertEqual(out.shape, (8, 8, 4))
        self.assertTrue((out[..., 3] == 0).all())

    def test_parse_scales(self):
        hd = self.hd
        s = hd.parse_scales("model=8,ui=2", hd.DEFAULT_SCALES)
        self.assertEqual((s["model"], s["ui"], s["terrain"]), (8, 2, 4))
        self.assertEqual(set(hd.parse_scales("all=2", hd.DEFAULT_SCALES).values()), {2})
        with self.assertRaises(SystemExit):
            hd.parse_scales("model=3", hd.DEFAULT_SCALES)
        with self.assertRaises(SystemExit):
            hd.parse_scales("bogus=2", hd.DEFAULT_SCALES)

    def test_end_to_end_resume_and_verify(self):
        hd = self.hd
        with tempfile.TemporaryDirectory() as d:
            src, dst = os.path.join(d, "png"), os.path.join(d, "hd")
            os.makedirs(os.path.join(src, "data", "fonts"))
            os.makedirs(os.path.join(src, "data", "a_HMT"))
            Image.fromarray(np.full((4, 4, 4), 200, np.uint8), "RGBA").save(os.path.join(src, "data/fonts/f.png"))
            Image.fromarray(np.full((8, 4, 4), 90, np.uint8), "RGBA").save(os.path.join(src, "data/a_HMT/00_t.png"))
            Image.new("RGB", (16, 8), (10, 20, 30)).save(os.path.join(src, "data/pic.jpg"))
            json.dump({"data/a_HMT/00_t.png": {"kind": "hmt_textures", "ft": 0x300, "width": 4, "height": 8}},
                      open(os.path.join(src, "manifest.json"), "w"))
            self.assertEqual(hd.main(["x", "--src", src, "--dst", dst, "--method", "lanczos", "--scales", "model=2"]), 0)
            self.assertEqual(Image.open(os.path.join(dst, "data/a_HMT/00_t.png")).size, (8, 16))
            self.assertEqual(Image.open(os.path.join(dst, "data/fonts/f.png")).size, (16, 16))
            self.assertEqual(Image.open(os.path.join(dst, "data/pic.png")).size, (64, 32))
            self.assertEqual(hd.main(["x", "--src", src, "--dst", dst, "--verify"]), 0)
            mtime = os.path.getmtime(os.path.join(dst, "data/fonts/f.png"))
            hd.main(["x", "--src", src, "--dst", dst, "--method", "lanczos", "--scales", "model=2"])
            self.assertEqual(os.path.getmtime(os.path.join(dst, "data/fonts/f.png")), mtime)
            Image.new("RGBA", (5, 5)).save(os.path.join(dst, "data/fonts/f.png"))
            self.assertEqual(hd.main(["x", "--src", src, "--dst", dst, "--verify"]), 1)


if __name__ == "__main__":
    unittest.main()
