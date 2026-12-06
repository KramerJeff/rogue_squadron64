#!/usr/bin/env python3
"""List the JFIF harness runs: one line per (image, configuration), tab-separated:

    tag  image-path-relative-to-inputs/jfif  tile_w  tile_h  flags  mode  scaleDivW  scaleDivH  kind

kind says whether the configuration is one the game is known to use ("game": flags 0x50 / 0xD0 as
buildFormatMessageGlyphBuffer sets them) or a harness-only variant ("extra": flag 8, the point-sampled chroma
branch, which gives the strictest comparison with the reference decoder, and any tile width that does not divide
the image width).

usage: jfif_configs.py <inputs dir> <quick 0|1>
"""
import os
import struct
import sys


def sof0(path):
    d = open(path, "rb").read()
    i = 2
    while i + 4 <= len(d):
        if d[i] != 0xFF:
            return None
        m = d[i + 1]
        if m == 0xD8:
            i += 2
            continue
        seg_len = struct.unpack(">H", d[i + 2:i + 4])[0]
        if m == 0xC0:
            h, w, n = struct.unpack(">HHB", d[i + 5:i + 10])
            return w, h, n
        if m == 0xDA:
            return None
        i += 2 + seg_len
    return None


def main():
    inputs = sys.argv[1]
    quick = sys.argv[2] == "1"
    rows = [line.rstrip("\n").split("\t") for line in open(os.path.join(inputs, "jfif_index.tsv")) if line.strip()]
    for k, row in enumerate(rows):
        if quick and k % 6:
            continue
        rel = row[0] + ".jpg"
        info = sof0(os.path.join(inputs, "jfif", rel))
        if info is None:
            continue
        w, h, n = info
        base = row[0].replace("/", "__")
        cfgs = []
        if n == 3:
            cfgs += [
                ("m2_64x16", 64, 16, 0x50, 2, 0, 0, "game"),
                ("m3_64x16", 64, 16, 0x50, 3, 0, 0, "game"),
                ("m2_32x32", 32, 32, 0x50, 2, 0, 0, "game"),
                ("m5_64x16", 64, 16, 0x50, 5, 0, 0, "game"),
                ("m2_scaled_half", 32, 16, 0xD0, 2, w // 2, h // 2, "game"),
                ("m3_64x16_point", 64, 16, 0x48, 3, 0, 0, "extra"),
                ("m3_32x8_point", 32, 8, 0x48, 3, 0, 0, "extra"),
            ]
        else:
            cfgs += [
                ("m5_64x16", 64, 16, 0x50, 5, 0, 0, "game"),
                ("m4_64x16", 64, 16, 0x50, 4, 0, 0, "game"),
                ("m5_32x32", 32, 32, 0x50, 5, 0, 0, "game"),
                ("m4_32x8", 32, 8, 0x50, 4, 0, 0, "game"),
            ]
        for name, tw, th, flags, mode, sdw, sdh, kind in cfgs:
            out_w = sdw if flags & 0x80 else w
            if kind == "game" and out_w % tw:
                # The decoder steps across the (output) image in whole tiles and only stops when its column
                # reaches the width exactly, so a tile width that does not divide it runs off the end. The game is
                # not known to ask for one: run it as harness-only, and run the same configuration with the
                # largest tile width that divides as the game case.
                print(f"{base}__{name}\t{rel}\t{tw}\t{th}\t0x{flags:X}\t{mode}\t{sdw}\t{sdh}\textra")
                fit = next((t for t in (32, 16, 8, 4, 2, 1) if t < tw and out_w % t == 0), 1)
                name, tw = f"{name}_fit{fit}", fit
            print(f"{base}__{name}\t{rel}\t{tw}\t{th}\t0x{flags:X}\t{mode}\t{sdw}\t{sdh}\t{kind}")


if __name__ == "__main__":
    main()
