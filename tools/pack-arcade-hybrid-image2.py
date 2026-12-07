#!/usr/bin/env python3
"""Build repeating orthographic arcade materials in Saturn RGB555."""
import argparse
import math
from pathlib import Path
import struct

from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
WIDTH, HEIGHT = 128, 48
OUTPUT = ROOT / "assets/arcade-hybrid-image2/ARHYBRID.BIN"

# Inspired by the separately preserved Image 2 illustration.
NEON = ((4, 104, 141), (145, 20, 113), (13, 81, 176), (145, 37, 97),
        (177, 63, 17), (20, 109, 147), (154, 20, 110), (37, 34, 133))


def floor(x, y):
    col, u = divmod(x, 16)
    row, v = divmod(y, 8)
    tile = (col * 17 + row * 11) % 9
    # Upright bands suggest reflected neon. Every tile edge remains orthogonal.
    beam = max(0, 1 - abs(u - (6 + col % 3)) / 7)
    gloss = beam * (.79 + .28 * math.cos(y * math.tau / HEIGHT)
                    + .21 * math.cos((y + col * 3) * math.tau / 16))
    if u == 0 or v == 0:
        return 15, 5 + tile, 28 + tile
    glint = 15 if u == 1 or v == 1 else 0
    return tuple(int(base + tile + glint + light * max(0, gloss))
                 for base, light in zip((16, 8, 34), NEON[col]))


def ceiling(x, y):
    col, u = divmod(x, 16)
    row, v = divmod(y, 8)
    if u == 0 or v == 0:
        return 54 + 5 * (row % 2), 13, 76
    panel = 5 * math.sin(u * math.pi / 16) * math.sin(v * math.pi / 8)
    light = (col + 2 * row) % 5 == 1
    if light and 3 <= u <= 12 and 3 <= v <= 5:
        return (251, 222, 176) if v == 4 else (196, 85, 70)
    if light and 2 <= u <= 13 and 2 <= v <= 6:
        return 81, 30, 57
    return int(13 + panel), int(8 + panel), int(23 + panel + (col + row) % 4)


def pack():
    return b"".join(struct.pack(">H", 0x8000 | (b >> 3) << 10 | (g >> 3) << 5 | r >> 3)
                    for material in (floor, ceiling)
                    for y in range(HEIGHT) for x in range(WIDTH)
                    for r, g, b in (material(x, y),))


def images(bank):
    colors = [tuple(((word >> shift) & 31) * 255 // 31 for shift in (0, 5, 10))
              for word, in struct.iter_unpack(">H", bank)]
    for i in range(2):
        image = Image.new("RGB", (WIDTH, HEIGHT))
        image.putdata(colors[i * WIDTH * HEIGHT:(i + 1) * WIDTH * HEIGHT])
        yield image


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--preview-dir", type=Path)
    args = parser.parse_args()
    bank = pack()
    OUTPUT.write_bytes(bank)
    if args.preview_dir:
        args.preview_dir.mkdir(parents=True, exist_ok=True)
        for name, image in zip(("floor", "ceiling"), images(bank)):
            image.save(args.preview_dir / f"{name}.png")
