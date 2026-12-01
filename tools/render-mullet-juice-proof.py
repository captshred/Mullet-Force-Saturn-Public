#!/usr/bin/env python3
"""Compose the production parking viewport with the host-tested sprite commands."""
import argparse
import struct
import subprocess
from pathlib import Path

from PIL import Image, ImageDraw

ROOT = Path(__file__).resolve().parents[1]
CAMERA_X = 2440
CAMERA_Y = 128
SCALE = 3


def key_magenta(path):
    image = Image.open(path).convert("RGBA")
    image.putdata([(r, g, b, 0 if (r, g, b) == (255, 0, 255) else a)
                   for r, g, b, a in image.getdata()])
    return image


def rgb555(word):
    return tuple((word >> shift & 31) * 255 // 31 for shift in (0, 5, 10))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    subprocess.run(["make", "test-mullet-juice"], cwd=ROOT, check=True)
    trace = subprocess.check_output(["/tmp/mf-mullet-juice", "--viewport"], text=True)
    commands = [tuple(map(int, line.split())) for line in trace.splitlines()]

    palette = (ROOT / "assets/level1-neon-strip/NSPAL.BIN").read_bytes()
    panorama = Image.frombytes("P", (3200, 368),
                              (ROOT / "assets/level1-intersection/IXPIX.BIN").read_bytes())
    panorama.putpalette([channel for word in (0, *struct.unpack(">255H", palette))
                         for channel in rgb555(word)])
    view = panorama.crop((CAMERA_X, CAMERA_Y, CAMERA_X + 320, CAMERA_Y + 240)).convert("RGBA")
    can = key_magenta(ROOT / "assets/city-cleanup/DR0.TGA")
    spark = key_magenta(ROOT / "assets/cd/HIT.TGA")
    juice = Image.new("RGBA", (24, 32))
    words = struct.unpack(">768H", (ROOT / "assets/mullet-juice/MJUICE.BIN").read_bytes())
    juice.putdata([(*rgb555(word), 255 if word else 0) for word in words])
    sprites = {17: can, 18: spark, 139: juice}

    panel = Image.new("RGB", (320 * SCALE, 2 * (240 * SCALE + 24)), "#121621")
    labels = ImageDraw.Draw(panel)
    for scene, title in enumerate(("Intact trash cans under the yellow pillar",
                                   "Both cans opened, both pickups landed")):
        frame = view.copy()
        for _, sprite, x, y, depth in sorted((c for c in commands if c[0] == scene),
                                             key=lambda c: -c[4]):
            frame.alpha_composite(sprites[sprite], (x, y))
        top = scene * (240 * SCALE + 24)
        labels.text((8, top + 6), title, fill="white")
        panel.paste(frame.resize((320 * SCALE, 240 * SCALE), Image.Resampling.NEAREST),
                    (0, top + 24))
    panel.save(args.output)


if __name__ == "__main__":
    main()
