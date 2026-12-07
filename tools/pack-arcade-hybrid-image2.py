#!/usr/bin/env python3
"""Sample reusable floor and ceiling textures from the approved stitched master."""
import struct
from pathlib import Path

from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
WIDTH, HEIGHT = 160, 32
SOURCE = ROOT / "art/mega-arcade-phase2a/stitched-master.png"
OUTPUT = ROOT / "assets/arcade-hybrid-image2/ARHYBRID.BIN"


def pack():
    master = Image.open(SOURCE).convert("RGB")
    assert master.size == (4320, 720)
    # Coordinates are in runtime pixels. The trapezoids stay on the ceiling
    # and the floor reflections, clear of doors, columns, and furnishings.
    patches = (
        (1180, 1375, 165, 1104, 1439, 240),
        (1110, 1439, 1, 1182, 1439, 73),
    )
    bank = bytearray()
    for top_left, top_right, top, bottom_left, bottom_right, bottom in patches:
        for row in range(HEIGHT):
            # Match the renderer's nonlinear depth sampling so the source
            # reflections and ceiling bands are approximately rectified.
            depth = (row + .5) / HEIGHT
            if top < 100:
                depth = 1 - depth
            rise = 160 * depth / (256 - 96 * depth)
            v = 1 - rise if top < 100 else rise
            left = top_left + (bottom_left - top_left) * v
            right = top_right + (bottom_right - top_right) * v
            y = (top + (bottom - top) * v) * 3
            strip = master.resize((WIDTH, 1), Image.Resampling.BOX,
                                  box=(left * 3, y - 1, right * 3, y + 1))
            for x in range(WIDTH):
                red, green, blue = strip.getpixel((x, 0))
                bank.extend(struct.pack(">H", 0x8000 | (blue >> 3) << 10 |
                                        (green >> 3) << 5 | red >> 3))
    return bank


if __name__ == "__main__":
    OUTPUT.parent.mkdir(exist_ok=True)
    OUTPUT.write_bytes(pack())
