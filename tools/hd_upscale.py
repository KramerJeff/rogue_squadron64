#!/usr/bin/env python3
"""Batch upscale assets/png/ into hd_src/ for an HD texture pack.

Every output is an exact integer multiple (2x, 4x or 8x) of its source's size, so the game's texture coordinates,
aspect ratios and wrap/mirror tiling still line up. Textures are grouped by what they are:

  model     HMT textures (ships, buildings, props)     ESRGAN, alpha-safe
  terrain   level/tex terrain tiles                      ESRGAN, alpha-safe
  sprite    full-header image files (effects, sprites)   ESRGAN, alpha-safe
  backdrop  menu/cutscene backdrops, JFIF JPEGs          ESRGAN
  ui        fonts, medals, icons, debug font             crisp resampling (no neural net)
  layer     extra I4/I8 glow layers                      smooth resampling (follows its main image's scale)

The wrap/mirror/clamp mode of each axis comes from assets/png/manifest.json (written by convert_images.py), and the
image is padded that way before upscaling, so a texture that tiles in the game still tiles seamlessly afterwards.
Colour is bled into transparent pixels before and after upscaling, so bilinear filtering and mipmaps do not pull
dark fringes into cut-out edges.

Needs numpy and Pillow. The neural categories also need torch and spandrel plus a 4x ESRGAN checkpoint
(--model); without them use --method lanczos for a quick preview.
"""
import argparse
import hashlib
import json
import math
import os
import sys

import numpy as np
from PIL import Image

NEURAL = "esrgan"
CATEGORIES = ("model", "terrain", "sprite", "ui", "backdrop", "layer")
DEFAULT_SCALES = {"model": 4, "terrain": 4, "sprite": 4, "ui": 4, "backdrop": 4, "layer": 4}
ALLOWED_SCALES = (2, 4, 8)
METHOD_FOR = {"model": NEURAL, "terrain": NEURAL, "sprite": NEURAL, "backdrop": NEURAL, "ui": "crisp", "layer": "smooth"}
PAD = 16
RECIPE_VERSION = "1"


def wrap_modes(ft):
    """(s, t) edge modes from a texture's flags: 'wrap', 'mirror' or 'clamp' (see loadTextureTile)."""
    def axis(wrap_bit, mirror_bit):
        if ft & wrap_bit:
            return "mirror" if ft & mirror_bit else "wrap"
        return "clamp"
    return axis(0x200, 0x80), axis(0x100, 0x40)


def layer_parent(rel):
    return rel[:-len("_layer.png")] + ".png" if rel.endswith("_layer.png") else None


def classify(rel, manifest):
    """Category of a file under assets/png (rel uses '/')."""
    entry = manifest.get(rel)
    if rel.endswith(".jpg"):
        return "backdrop"
    parent = layer_parent(rel)
    if parent is not None or (entry and entry["kind"] == "layer"):
        return "layer"
    if rel.startswith(("data/fonts/", "dbg_data/")):
        return "ui"
    if rel.startswith("data/backdrop/"):
        return "backdrop"
    kind = entry["kind"] if entry else "hmt_textures"
    if kind == "terrain_textures":
        return "terrain"
    if kind == "full_images":
        return "sprite"
    return "model"


def edge_modes(rel, manifest, terrain_pad):
    parent = layer_parent(rel)
    entry = manifest.get(parent if parent else rel)
    modes = wrap_modes(entry["ft"] if entry else 0)
    if entry and entry["kind"] == "terrain_textures" and terrain_pad != "game":
        return terrain_pad, terrain_pad
    return modes


def pad_array(a, p, modes):
    """Pad an HxWxC array by p pixels, rows by the t mode and columns by the s mode."""
    names = {"wrap": "wrap", "mirror": "symmetric", "clamp": "edge"}
    mode_s, mode_t = modes
    a = np.pad(a, ((p, p), (0, 0), (0, 0)), mode=names[mode_t])
    return np.pad(a, ((0, 0), (p, p), (0, 0)), mode=names[mode_s])


def _shift(a, dy, dx):
    out = np.zeros_like(a)
    h, w = a.shape[:2]
    ys, yd = (slice(0, h - dy), slice(dy, h)) if dy >= 0 else (slice(-dy, h), slice(0, h + dy))
    xs, xd = (slice(0, w - dx), slice(dx, w)) if dx >= 0 else (slice(-dx, w), slice(0, w + dx))
    out[yd, xd] = a[ys, xs]
    return out


def bleed(rgb, known, max_iter=64):
    """Fill the colour of pixels where `known` is False from their nearest known neighbours (alpha dilation)."""
    rgb = rgb.astype(np.float32).copy()
    known = known.copy()
    if not known.any():
        return rgb
    for _ in range(max_iter):
        if known.all():
            break
        k = known[..., None].astype(np.float32)
        acc = np.zeros_like(rgb)
        cnt = np.zeros(known.shape + (1,), np.float32)
        for dy in (-1, 0, 1):
            for dx in (-1, 0, 1):
                if dy == 0 and dx == 0:
                    continue
                acc += _shift(rgb * k, dy, dx)
                cnt += _shift(k, dy, dx)
        fill = (~known) & (cnt[..., 0] > 0)
        rgb[fill] = acc[fill] / cnt[fill]
        known |= fill
    if not known.all():
        rgb[~known] = rgb[known].mean(axis=0)
    return rgb


def smoothstep_alpha(a, scale):
    """Re-sharpen an upscaled binary alpha so cut-out edges stay about one output pixel wide."""
    hw = 0.5 / scale
    x = a.astype(np.float32) / 255.0
    t = np.clip((x - (0.5 - hw)) / (2 * hw), 0.0, 1.0)
    return (t * t * (3.0 - 2.0 * t)) * 255.0


def resize(a, size, method=Image.LANCZOS):
    """Resize an HxWxC uint8/float array to (w, h) with Pillow, channel by channel for float input."""
    w, h = size
    if a.dtype == np.uint8 and a.shape[2] in (1, 3, 4):
        mode = {1: "L", 3: "RGB", 4: "RGBA"}[a.shape[2]]
        img = Image.fromarray(a[..., 0] if a.shape[2] == 1 else a, mode)
        out = np.asarray(img.resize((w, h), method))
        return out[..., None] if out.ndim == 2 else out
    chans = [np.asarray(Image.fromarray(a[..., c].astype(np.float32), "F").resize((w, h), method)) for c in range(a.shape[2])]
    return np.stack(chans, axis=2)


class Engine:
    """Runs a 4x ESRGAN checkpoint (through spandrel) on RGB arrays, tiled so large images fit in memory."""

    def __init__(self, path, device):
        import torch
        from spandrel import ModelLoader
        self.torch = torch
        self.device = device
        self.model = ModelLoader().load_from_file(path)
        self.native = int(self.model.scale)
        self.model.to(device).eval()
        self.half = device.startswith("cuda")
        if self.half:
            self.model.model.half()

    def _run(self, tile):
        torch = self.torch
        t = torch.from_numpy(tile.astype(np.float32) / 255.0).permute(2, 0, 1)[None].to(self.device)
        if self.half:
            t = t.half()
        with torch.no_grad():
            out = self.model(t)
        return out.float().clamp(0, 1)[0].permute(1, 2, 0).cpu().numpy() * 255.0

    def once(self, rgb, tile=160, overlap=16):
        h, w = rgb.shape[:2]
        s = self.native
        if h <= tile and w <= tile:
            return self._run(rgb)
        out = np.zeros((h * s, w * s, 3), np.float32)
        step = tile - 2 * overlap
        for y in range(0, h, step):
            for x in range(0, w, step):
                y0, x0 = max(y - overlap, 0), max(x - overlap, 0)
                y1, x1 = min(y + step + overlap, h), min(x + step + overlap, w)
                res = self._run(rgb[y0:y1, x0:x1])
                cy0, cx0 = (y - y0) * s, (x - x0) * s
                cy1, cx1 = min(y + step, h) - y0, min(x + step, w) - x0
                out[y * s:min(y + step, h) * s, x * s:min(x + step, w) * s] = res[cy0:cy1 * s, cx0:cx1 * s]
        return out

    def upscale(self, rgb, scale):
        """RGB float array scaled to exactly scale x its size (model passes, then a Lanczos resize to the target)."""
        h, w = rgb.shape[:2]
        cur = rgb.astype(np.uint8) if rgb.dtype != np.uint8 else rgb
        factor = 1
        while factor < scale:
            cur = np.clip(self.once(cur), 0, 255).astype(np.uint8)
            factor *= self.native
        if factor != scale:
            cur = resize(cur, (w * scale, h * scale))
        return cur.astype(np.float32)


def upscale_rgb(rgb, scale, method, engine):
    h, w = rgb.shape[:2]
    if method == NEURAL and engine is not None:
        return engine.upscale(rgb, scale)
    out = resize(np.clip(rgb, 0, 255).astype(np.uint8), (w * scale, h * scale)).astype(np.float32)
    if method == "crisp":
        blur = resize(np.clip(out, 0, 255).astype(np.uint8), (w * scale // 2 or 1, h * scale // 2 or 1), Image.BOX)
        blur = resize(blur, (w * scale, h * scale), Image.BICUBIC).astype(np.float32)
        out = out + 0.6 * (out - blur)
    return out


def process(rgba, scale, method, modes, engine=None):
    """Upscale an HxWx4 uint8 image by an integer factor; returns an (h*scale)x(w*scale)x4 uint8 array."""
    h, w = rgba.shape[:2]
    alpha = rgba[..., 3]
    rgb = rgba[..., :3].astype(np.float32)
    binary = bool(np.all((alpha == 0) | (alpha == 255)))
    if (alpha < 255).any():
        rgb = bleed(rgb, alpha > 0)
    p = min(PAD, max(h, w))
    padded = pad_array(np.concatenate([rgb, alpha[..., None].astype(np.float32)], axis=2), p, modes)
    up_rgb = upscale_rgb(padded[..., :3], scale, method, engine)
    up_a = resize(np.clip(padded[..., 3:], 0, 255).astype(np.uint8), (padded.shape[1] * scale, padded.shape[0] * scale))
    crop = (slice(p * scale, (p + h) * scale), slice(p * scale, (p + w) * scale))
    up_rgb, up_a = up_rgb[crop], up_a[crop][..., 0]
    if binary and (alpha == 0).any():
        up_a = smoothstep_alpha(up_a, scale)
    up_a = np.clip(np.rint(up_a), 0, 255).astype(np.uint8)
    if (up_a < 255).any():
        up_rgb = bleed(up_rgb, up_a > 0, max_iter=2 * scale + 8)
    return np.concatenate([np.clip(np.rint(up_rgb), 0, 255).astype(np.uint8), up_a[..., None]], axis=2)


def load_rgba(path):
    with Image.open(path) as im:
        return np.asarray(im.convert("RGBA"))


def out_name(rel):
    return rel[:-4] + ".png" if rel.endswith(".jpg") else rel


def fingerprint(data, category, method, scale, modes, model):
    h = hashlib.sha1(data)
    h.update(f"|{category}|{method}|{scale}|{modes}|{model}|{RECIPE_VERSION}".encode())
    return h.hexdigest()


def collect(src):
    files = []
    for dirpath, dirnames, filenames in os.walk(src):
        dirnames.sort()
        for fn in sorted(filenames):
            if fn.endswith((".png", ".jpg")):
                rel = os.path.relpath(os.path.join(dirpath, fn), src).replace(os.sep, "/")
                files.append(rel)
    return files


def plan(src, manifest, scales, terrain_pad, only=None):
    files = [r for r in collect(src) if not only or any(o in r for o in only)]
    return plan_from_files(files, manifest, scales, terrain_pad)


def plan_from_files(files, manifest, scales, terrain_pad):
    jobs = []
    for rel in files:
        cat = classify(rel, manifest)
        scale = scales[cat]
        if cat == "layer":
            parent = layer_parent(rel)
            scale = scales[classify(parent, manifest)] if parent else scale
        jobs.append({"rel": rel, "category": cat, "scale": scale, "method": METHOD_FOR[cat],
                     "modes": edge_modes(rel, manifest, terrain_pad)})
    return jobs


def verify(src, dst):
    """Check every output is an exact 2x/4x/8x multiple of its source. Returns a list of problems."""
    problems = []
    with open(os.path.join(dst, "manifest.json")) as f:
        done = json.load(f)
    for rel in collect(src):
        out = out_name(rel)
        entry = done.get(out)
        if entry is None:
            problems.append(f"{rel}: not upscaled")
            continue
        with Image.open(os.path.join(src, rel)) as im:
            sw, sh = im.size
        try:
            with Image.open(os.path.join(dst, out)) as im:
                ow, oh = im.size
        except OSError as e:
            problems.append(f"{out}: {e}")
            continue
        s = entry["scale"]
        if s not in ALLOWED_SCALES:
            problems.append(f"{out}: scale {s} is not 2, 4 or 8")
        if (ow, oh) != (sw * s, sh * s):
            problems.append(f"{out}: {ow}x{oh}, expected {sw * s}x{sh * s}")
    return problems


def parse_scales(text, default):
    scales = dict(default)
    for part in filter(None, (text or "").split(",")):
        name, _, val = part.partition("=")
        if name == "all":
            scales = {c: int(val) for c in CATEGORIES}
        elif name in scales:
            scales[name] = int(val)
        else:
            raise SystemExit(f"unknown category {name!r}; use one of {', '.join(CATEGORIES)} or all")
    for c, s in scales.items():
        if s not in ALLOWED_SCALES:
            raise SystemExit(f"scale for {c} must be 2, 4 or 8, not {s}")
    return scales


def main(argv):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--src", default="assets/png")
    ap.add_argument("--dst", default="hd_src")
    ap.add_argument("--model", default=os.path.expanduser("~/models/RealESRGAN_x4plus.pth"),
                    help="4x ESRGAN checkpoint for the neural categories")
    ap.add_argument("--method", choices=("auto", "lanczos"), default="auto",
                    help="lanczos skips the neural network (quick preview)")
    ap.add_argument("--scales", help="per-category scales, e.g. all=2 or model=4,ui=8,backdrop=4")
    ap.add_argument("--terrain-pad", choices=("game", "wrap", "clamp", "mirror"), default="wrap",
                    help="edge mode used to pad terrain tiles ('game' uses the game's own flags: clamp)")
    ap.add_argument("--only", action="append", help="only files whose path contains this text (repeatable)")
    ap.add_argument("--limit", type=int, help="stop after this many files (for trials)")
    ap.add_argument("--device", default="cuda" if os.environ.get("CUDA_VISIBLE_DEVICES") != "" else "cpu")
    ap.add_argument("--dry-run", action="store_true", help="print the plan and exit")
    ap.add_argument("--verify", action="store_true", help="check existing outputs against sources and exit")
    args = ap.parse_args(argv[1:])

    if not os.path.isdir(args.src):
        print(f"hd_upscale: {args.src} not found; run tools/convert_images.py first", file=sys.stderr)
        return 1
    if args.verify:
        problems = verify(args.src, args.dst)
        for p in problems:
            print(p)
        print(f"{len(problems)} problem(s)")
        return 1 if problems else 0
    mpath = os.path.join(args.src, "manifest.json")
    manifest = {}
    if os.path.isfile(mpath):
        with open(mpath) as f:
            manifest = json.load(f)
    if not manifest:
        print("hd_upscale: no manifest.json in the source; re-run tools/convert_images.py. Wrap modes default to clamp.",
              file=sys.stderr)
    scales = parse_scales(args.scales, DEFAULT_SCALES)
    jobs = plan(args.src, manifest, scales, args.terrain_pad, args.only)
    if args.limit:
        jobs = jobs[:args.limit]
    if args.dry_run:
        tally = {}
        for j in jobs:
            tally[(j["category"], j["scale"], j["method"])] = tally.get((j["category"], j["scale"], j["method"]), 0) + 1
        for (cat, scale, method), n in sorted(tally.items()):
            print(f"{cat:9s} {scale}x {method:7s} {n} files")
        print(f"{len(jobs)} files")
        return 0

    engine = None
    model_name = "lanczos"
    if args.method == "auto" and any(j["method"] == NEURAL for j in jobs):
        engine = Engine(args.model, args.device)
        model_name = os.path.basename(args.model)
    os.makedirs(args.dst, exist_ok=True)
    dpath = os.path.join(args.dst, "manifest.json")
    done = {}
    if os.path.isfile(dpath):
        with open(dpath) as f:
            done = json.load(f)

    def save():
        with open(dpath + ".tmp", "w", newline="\n") as f:
            json.dump(done, f, indent=0, sort_keys=True)
        os.replace(dpath + ".tmp", dpath)

    skipped = made = 0
    for i, j in enumerate(jobs, 1):
        rel, out = j["rel"], out_name(j["rel"])
        with open(os.path.join(args.src, rel), "rb") as f:
            data = f.read()
        used = j["method"] if (j["method"] != NEURAL or engine is not None) else "lanczos"
        fp = fingerprint(data, j["category"], used, j["scale"], j["modes"], model_name if used == NEURAL else "-")
        outpath = os.path.join(args.dst, *out.split("/"))
        if done.get(out, {}).get("fingerprint") == fp and os.path.isfile(outpath):
            skipped += 1
            continue
        rgba = load_rgba(os.path.join(args.src, rel))
        res = process(rgba, j["scale"], used, j["modes"], engine)
        os.makedirs(os.path.dirname(outpath), exist_ok=True)
        Image.fromarray(res, "RGBA").save(outpath, optimize=False)
        done[out] = {"source": rel, "fingerprint": fp, "category": j["category"], "method": used, "scale": j["scale"],
                     "mode_s": j["modes"][0], "mode_t": j["modes"][1],
                     "src_size": [rgba.shape[1], rgba.shape[0]], "out_size": [res.shape[1], res.shape[0]]}
        made += 1
        if made % 25 == 0:
            save()
            print(f"[{i}/{len(jobs)}] {made} upscaled, {skipped} up to date", flush=True)
    save()
    print(f"{made} upscaled, {skipped} up to date, {len(jobs)} total; see {dpath}")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
